/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static SolSpace space PLAT_POOL;
static SolPair previous;
static SolTimer timer;
static float master_gain;
static volatile unsigned start_count, remaining;
static unsigned seen_start;
#include "run.h"

static void reset_transport(void) {
    playing=0;
    remaining=0;
    master_gain=0;
    previous=(SolPair){0};
    memset(&synth,0,sizeof synth);
    sol_space_reset(&space);
    timer=(SolTimer){0};
    seen_start=start_count;
    clear_run();
}

static void play_toggle(void) {
    if (!playing) {
        start_run();
        start_count++;
        __asm__ volatile("" ::: "memory");
        playing=1;
    } else { playing=0; freeze_errors(); }
}

/* The audio interrupt owns the timer. Changing a mix must never extend it. */
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12) {
    uint32_t t0=plat_ticks24();
    unsigned active=playing;
    unsigned token=published;
    __asm__ volatile("" ::: "memory");
    const SolPlan *p=&plans[token&1u];
    const SolFx *f=&controls[token&1u];
    int restart=rendered_revision!=(token>>1);
    SolPair before=previous;
    if (playing && seen_start!=start_count) {
        timer=sol_timer(f,44100);
        seen_start=start_count;
        sol_space_reset(&space);
        memset(&synth,0,sizeof synth);
        restart=1;
    }
    unsigned recording=active && plat_usb_audio_rec();
    uint32_t frames=timer.total && timer.left<n ? timer.left : n;
    if (restart) {
        synth.frame=0;
        rendered_revision=token>>1;
    }
    for (uint32_t i=0;i<n;i++) {
        float target=playing ? (float)master_q12/4096.f : 0;
        master_gain+=(target-master_gain)*.004f;
        if (!playing && master_gain<1e-7f) {
            master_gain=0;
            previous=(SolPair){0};
            lr[2*i]=lr[2*i+1]=0;
            continue;
        }
        SolPair y=sol_pair(&space,&synth,p,f);
        if (restart && i<128) {
            float w=(128u-i)*(1.f/128.f);
            y.l+=(before.l-y.l)*w;
            y.r+=(before.r-y.r)*w;
        }
        previous=y;
        float gain=8300000.f*master_gain*sol_envelope(&timer);
        lr[i*2]=(int32_t)(y.l*gain);
        lr[i*2+1]=(int32_t)(y.r*gain);
        if (active && timer.total && !timer.left) {
            run_stats.ended=1;
            playing=0;
            master_gain=0;
        }
    }
    if (active) {
        unsigned mask=(f->noise!=0)+2*(f->delay!=0)+4*(f->reverb!=0);
        measure_block(frames,nine_layers[token&1u],mask,recording,plat_ticks24()-t0);
    }
    remaining=playing ? (timer.left+44099u)/44100u : 0;
}
void app_panic(void) { reset_transport(); }
