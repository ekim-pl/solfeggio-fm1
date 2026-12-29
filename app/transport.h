/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static SolSpace space PLAT_POOL;
static SolPair previous;
static SolTimer timer;
static SolCabinState cabin_state PLAT_POOL;
static volatile unsigned cabin_requested,cabin_running;
static float tone_gain,master_gain;
static volatile unsigned start_count, remaining;
static unsigned seen_start;
#include "run.h"
#ifdef SOL_AUTOMATION
#include "composer_dsp.h"
static unsigned display_allowed,display_sent;
static volatile unsigned meter_request,meter_run;
static volatile uint8_t meter_bins[16];

/* Sample one output block per accepted poll. Keep PCM and the sample loop
   untouched. The main loop reads only after the interrupt clears the flag. */
static void display_meter(const int32_t *lr,unsigned n) {
    for (unsigned b=0;b<16;b++) {
        unsigned peak=0;
        for (unsigned i=b*n/16;i<(b+1)*n/16;i+=4) {
            for (unsigned c=0;c<2;c++) {
                int32_t x=lr[2*i+c];
                unsigned a=x<0?0u-(unsigned)x:(unsigned)x;
                if (a>peak) peak=a;
            }
        }
        peak>>=7;
        meter_bins[b]=127u*peak/(peak+512u);
    }
    meter_run=start_count;
    meter_request=0;
}
#endif

static void reset_transport(void) {
    playing=0;
#ifdef SOL_AUTOMATION
    solo_keys=drum_only=pressure=hot_blocks=dsp_ticks=0;
    memset(&key_engine,0,sizeof key_engine);
    key_clear();
#endif
    cabin_requested=cabin_running=0;
    remaining=0;
    tone_gain=master_gain=0;
    previous=(SolPair){0};
    memset(&synth,0,sizeof synth);
    sol_space_reset(&space);
    timer=(SolTimer){0};
    seen_start=start_count;
    clear_run();
}

/* 0 mixer, 1 soundscape, 2 solo keyboard, 3 rhythm only. */
static void play_toggle(unsigned mode) {
    if (!playing) {
        start_run();
#ifdef SOL_AUTOMATION
        key_clear();
        if (composing) {
            mode=resume_pending=score_tick=score_part=0;
            if (project.s.mode==PR_SCORE) score_publish();
            score_pattern=project.s.mode==PR_SCORE?score_data()->selected:0;
        }
        solo_keys=mode==2;
        drum_only=mode==3;
        for (unsigned i=0;i<SOL_DRUMS;i++) pad_seen[i]=pad_press[i];
#endif
        cabin_requested=mode==1;
        start_count++;
        __asm__ volatile("" ::: "memory");
        playing=1;
    } else {
        playing=0;
#ifdef SOL_AUTOMATION
        if (overdub) score_finish();
        key_clear();
#endif
        freeze_errors();
    }
}

/* The audio interrupt owns the timer. Changing a mix must never extend it. */
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12) {
    uint32_t t0=plat_ticks24();
    unsigned active=playing;
    /* Preserve the STOP fade. Once silent there are no voices, clocks
       or level meters to advance, including during Bluetooth setup. */
    if (!active && !master_gain) {
        previous=(SolPair){0};
        memset(lr,0,2*n*sizeof *lr);
        remaining=0;
        return;
    }
    unsigned token=published;
    __asm__ volatile("" ::: "memory");
    const SolPlan *p=&plans[token&1u];
    const SolFx *f=&controls[token&1u];
    const SolCabinConfig *c=&cabin_controls[token&1u];
#ifdef SOL_AUTOMATION
    unsigned keys_index=key_bank,drum_index=drum_bank,chain=rack_index;
    __asm__ volatile("" ::: "memory");
    const SolRackPlan *fx_plan=rack_plans[chain].mask?&rack_plans[chain]:NULL;
    const SolKeyPlan *live=&key_buffers[keys_index];
    unsigned solo=solo_keys || drum_only;
    const SolRhythm *beat=&drum_plan[drum_index&1u];
    unsigned rhythm_active=active && !solo_keys;
    const SolSoundscape *env=&landscape_plan[token&1u];
#else
    const unsigned solo=0;
#endif
    int restart=!solo && rendered_revision!=(token>>1);
    SolPair before=previous;
    if (playing && seen_start!=start_count) {
#ifdef SOL_AUTOMATION
        memset(&key_engine,0,sizeof key_engine);
        if (composing) memset(&score_player,0,sizeof score_player);
        dsp_reset();
        sol_rack_reset(&rack);
        codec_hot=hot_blocks=pressure=dsp_ticks=0;
        sol_drums_reset(&drums);
        memset(clocks,0,sizeof clocks);
        if (resume_pending) {
            memcpy(clocks,project.s.clock,sizeof clocks);
            memcpy(drums.clock,project.s.beat,sizeof drums.clock);
            for (unsigned i=0;i<TRACKS;i++) previous_span[i]=timeline_plan[token&1u].lane[i].span;
            resume_pending=0;
        }
        sol_landscape_reset(&ambience,env,c->seed);
#endif
        cabin_running=cabin_requested;
        timer=(cabin_running || solo) ? (SolTimer){0} : sol_timer(f,44100);
#ifdef SOL_AUTOMATION
        if (composing) timer=(SolTimer){0};
#endif
        tone_gain=cabin_running ? 0.f : 1.f;
        if (cabin_running) sol_cabin_reset(&cabin_state,c,44100);
        seen_start=start_count;
        sol_space_reset(&space);
        memset(&synth,0,sizeof synth);
        if (solo) previous=before=(SolPair){0};
        restart=1;
    }
    /* Adding Cabin during a timed session preserves the existing deadline. */
    if (active && cabin_requested && !cabin_running) {
        sol_cabin_reset(&cabin_state,c,44100);
        cabin_running=1;
    }
    unsigned tone_level=cabin_tones[token&1u];
    if (cabin_running) {
        SolCabinConfig mix=*c;
#ifdef SOL_AUTOMATION
        if (active) tone_level=automate(token&1u,n,&mix,tone_level);
        if (env->cabin!=100) {
            for (unsigned j=0;j<SOL_CABIN_LAYER_COUNT;j++)
                mix.levels[j]=(mix.levels[j]*env->cabin+50u)/100u;
        }
        sol_landscape_block(&ambience,env);
#endif
        sol_cabin_update(&cabin_state,&mix);
    }
    float tone_target=cabin_running ? tone_level*.01f : 1.f;
    int render_tones=!solo && (tone_target>0 || tone_gain>0);
#ifdef SOL_AUTOMATION
    /* Keep advancing fades, weather modulation and FX tails even at zero input. */
    int render_env=fx_plan || env->interaction || ambience.coupling;
    for (unsigned j=0;j<2;j++) {
        const SolAmbienceBus *bus=&ambience.bus[j];
        render_env|=env->level[j] || bus->gain || bus->fade || bus->motion;
    }
    /* Allocate and render the same voices for the entire audio block. */
    unsigned key_limit=pressure>=4?2:SOL_POLYPHONY;
    if (active && composing && project.s.mode==PR_SCORE) {
        unsigned bank=score_bank;
        __asm__ volatile("" ::: "memory");
        static unsigned last_score,last_rhythm;
        if (bank!=last_score || drum_index!=last_rhythm) {
            score_player.beat_valid=0;
            last_score=bank; last_rhythm=drum_index;
        }
        sol_score_block(&score_player,&work.score_plan[bank&1u],timeline_plan[token&1u].bpm,n,p,f,beat,live,
                        key_scale,key_octave,key_limit);
        p=&score_player.plan; f=&score_player.fx;
        live=&score_player.keys; beat=&score_player.beat;
        score_tick=score_player.tick; score_pattern=score_player.pattern; score_part=score_player.part;
        for (unsigned i=0;i<9;i++) score_head[i]=score_player.head[i];
        if (score_player.ended) playing=0;
    }
    if (rhythm_active) {
        drum_prepare(beat,timeline_plan[token&1u].bpm);
        sol_drums_schedule(&drums,beat,n);
    }
    if (active && live->serial) sol_keys_begin(&key_engine,live);
#endif
    unsigned recording=active && plat_usb_audio_rec();
    uint32_t frames=timer.total && timer.left<n ? timer.left : n;
    if (restart) {
        synth.frame=0;
        rendered_revision=token>>1;
    }
#ifdef SOL_AUTOMATION
    unsigned stamp=active?dsp_mark(DSP_SETUP,t0):t0;
    int fast=active && composing && !fx_plan && !cabin_running && n<=APP_BLOCK;
    int fixed=fast && render_tones && n<=p->length-synth.frame && sol_fixed_mix(&space,p,f);
    if (fixed) {
        memset(tone_out,0,n*sizeof *tone_out);
        sol_fixed_prepare(&space,&synth,p,f,n);
        PLAT_FAR(fixed_block)(&space,&synth,p,tone_out,n);
        for (unsigned i=0;i<n;i++)
            tone_out[i]=sol_space_post(&space,p,f,tone_out[i].l,tone_out[i].r);
        dsp_fast++;
    }
    if (active) stamp=dsp_mark(DSP_TONES,stamp);
    if (fast && rhythm_active && drums.count) mix_drums(&drums,beat,n);
    if (active) stamp=dsp_mark(DSP_DRUMS,stamp);
    if (fast && live->serial)
        PLAT_FAR(key_block)(&key_engine,live,key_limit,key_out,n);
    if (active) {
        if (key_limit<4) dsp_reduced++;
        else if (live->note[0].held && live->note[1].held && live->note[2].held && live->note[3].held)
            dsp_four++;
        stamp=dsp_mark(DSP_KEYS,stamp);
    }
#endif
    for (uint32_t i=0;i<n;i++) {
        float target=playing ? (float)master_q12/4096.f : 0;
        master_gain+=(target-master_gain)*.004f;
        if (!playing && master_gain<1e-7f) {
            master_gain=0;
            previous=(SolPair){0};
            lr[2*i]=lr[2*i+1]=0;
            continue;
        }
        SolPair y={0};
#ifdef SOL_AUTOMATION
        SolPair beat_out={0,0};
        if (fx_plan && rhythm_active)
            beat_out=sol_drums_rack(&drums,beat,&rack,fx_plan);
        else if (rhythm_active && drums.count) {
            float v=fast?beat_out_mono[i]*.122f:sol_drums_sample(&drums,beat);
            beat_out=(SolPair){v,v};
        }
        if (fixed) y=tone_out[i];
        else if (render_tones) y=sol_pair_rack(&space,&synth,p,f,&rack,fx_plan);
#else
        if (render_tones) y=sol_pair(&space,&synth,p,f);
#endif
        if (cabin_running) {
            tone_gain+=(tone_target-tone_gain)*.004f;
            if (tone_gain<1e-7f) tone_gain=0;
            SolCabinSample tones={y.l*tone_gain,y.r*tone_gain};
#ifdef SOL_AUTOMATION
            if (render_env) sol_landscape_rack(&ambience,env,&tones,&rack,fx_plan);
            SolCabinSample sample=sol_cabin_rack(&cabin_state,tones,&rack,fx_plan);
#else
            SolCabinSample sample=sol_cabin_mix(&cabin_state,tones);
#endif
            y.l=sol_bound(sample.l);
            y.r=sol_bound(sample.r);
        }
#ifdef SOL_AUTOMATION
        y.l=sol_bound(y.l+beat_out.l);
        y.r=sol_bound(y.r+beat_out.r);
        if (active && live->serial) {
            float note=fast?key_out[i]:sol_keys_limited(&key_engine,live,key_limit);
            SolPair keys=sol_rack_bus(&rack,fx_plan,SOL_BUS_KEYS,(SolPair){note,note});
            y.l=sol_bound(y.l+keys.l);
            y.r=sol_bound(y.r+keys.r);
        } else if (!active && i<128) {
            /* Preserve a short tail when STOP clears the keyboard snapshot. */
            float w=(128u-i)*(1.f/128.f);
            y.l+=(before.l-y.l)*w;
            y.r+=(before.r-y.r)*w;
        }
        if (fx_plan) y=sol_rack_bus(&rack,fx_plan,SOL_BUS_MASTER,y);
#endif
        if (restart && i<128) {
            float w=(128u-i)*(1.f/128.f);
            y.l+=(before.l-y.l)*w;
            y.r+=(before.r-y.r)*w;
        }
        previous=y;
        float gain=8300000.f*master_gain*sol_envelope(&timer);
        lr[i*2]=(int32_t)(y.l*gain);
        lr[i*2+1]=(int32_t)(y.r*gain);
#ifdef SOL_AUTOMATION
        if (capture_wave && i<112) {
            wave[i]=y.l;
            if (i==111) capture_wave=0;
        }
#endif
        if (active && timer.total && !timer.left) {
            run_stats.ended=1;
            playing=0;
            master_gain=0;
        }
    }
#ifdef SOL_AUTOMATION
    if (active && meter_request) display_meter(lr,n);
    if (rhythm_active)
        for (unsigned j=0;j<SOL_DRUMS;j++) drum_head[j]=drums.clock[j].step;
#endif
    if (active) {
        unsigned mask=!render_tones?0:(f->noise!=0)+2*(f->delay!=0)+4*(f->reverb!=0);
#ifdef SOL_AUTOMATION
        unsigned ticks=dsp_mark(DSP_OUTPUT,stamp)-t0;
#else
        unsigned ticks=plat_ticks24()-t0;
#endif
        measure_block(frames,render_tones && nine_layers[token&1u],mask,recording,ticks);
#ifdef SOL_AUTOMATION
        rack_monitor(ticks);
#endif
    }
    remaining=playing ? (timer.left+44099u)/44100u : 0;
}
void app_panic(void) { reset_transport(); }
