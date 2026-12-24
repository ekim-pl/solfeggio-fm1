/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>
#include "../app/app.h"
#include "fastmath.h"
#define SOL_SINE(t) fm_sin_turns(t)
#include "../core/include/effects.h"
#include "../core/include/cabin_render.h"

#ifdef PLAT_HOST
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <time.h>
uint32_t plat_ticks24(void) {
    return (uint32_t)((uint64_t)clock()*24000000u/CLOCKS_PER_SEC);
}
#else
#include "memory.h"
#endif

/* Only the app's F32 factory preset and render path are linked. */
static SolScene scene;
static SolFx fx,controls[2];
static SolCabinConfig cabin_controls[2];
static unsigned cabin_tones[2];
static SolPlan plans[2];
static SolEngine synth;
static volatile unsigned playing,published,linked;
static unsigned rendered_revision,nine_layers[2];
static int sol_flash_allowed;
#include "../app/store.h"
#ifndef SOL_BENCH_UAC
int plat_usb_audio_rec(void) { return 0; }
#endif
void plat_usb_audio_stats(plat_usb_audio_stats_t *s) { memset(s,0,sizeof *s); }
uint32_t plat_xruns(void) { return 0; }
#include "../app/transport.h"

static int32_t block[APP_BLOCK*2];
static unsigned ready;
static void prepare(void) {
    reset_transport();
    factory_scene(N_FACTORY-1,&scene,&fx);
    sol_prepare_fx(&plans[0],&scene,&fx,44100);
    controls[0]=fx;
    nine_layers[0]=1;
    published=2;
    play_toggle(0);
    ready=1;
}

static uint32_t fingerprint(void) {
    uint32_t sum=0;
    for (unsigned i=0;i<APP_BLOCK*2;i++)
        sum=((sum<<5)|(sum>>27))^(uint32_t)block[i];
    return sum;
}

static void mix_mask(unsigned mask) {
    controls[0].noise=mask&1?fx.noise:0;
    controls[0].delay=mask&2?fx.delay:0;
    controls[0].reverb=mask&4?fx.reverb:0;
}
