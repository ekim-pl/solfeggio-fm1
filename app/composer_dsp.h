/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "../core/include/fast_mix.h"

/* Kept in internal data RAM. Each kernel is called once per block or
   drum event span, never through an indirect call in the sample loop. */
static SolPair tone_out[APP_BLOCK];
static float beat_out_mono[APP_BLOCK],key_out[APP_BLOCK];
static PLAT_RAM_CODE void fixed_block(SolSpace *s,SolEngine *e,const SolPlan *p,
                                      SolPair *out,unsigned n) {
    sol_fixed_sum(s,e,p,out,n);
}
static PLAT_RAM_CODE void drum_span(SolDrumEngine *e,unsigned i,float *out,unsigned n) {
    sol_drum_sum(e,i,out,n);
}
static PLAT_RAM_CODE void key_block(SolKeyEngine *e,const SolKeyPlan *p,unsigned limit,
                                    float *out,unsigned n) {
    for (unsigned i=0;i<n;i++) out[i]=sol_keys_limited(e,p,limit);
}

static void mix_drums(SolDrumEngine *e,const SolRhythm *beat,unsigned n) {
    memset(beat_out_mono,0,n*sizeof *beat_out_mono);
    for (unsigned k=0;k<e->count;k++) {
        unsigned i=e->audible[k];
        for (unsigned j=0;j<n;) {
            unsigned span=sol_drum_span(e,beat,i,n-j);
            PLAT_FAR(drum_span)(e,i,beat_out_mono+j,span);
            j+=span;
        }
    }
}

/* Per-PLAY high-water marks in 24 MHz ticks. The fifth bucket includes
   output, inserts and any work left on the general-purpose path. */
enum { DSP_SETUP,DSP_TONES,DSP_DRUMS,DSP_KEYS,DSP_OUTPUT,DSP_STAGES };
static volatile unsigned dsp_peak[DSP_STAGES],dsp_fast,dsp_reduced,dsp_four;
static void dsp_reset(void) {
    for (unsigned i=0;i<DSP_STAGES;i++) dsp_peak[i]=0;
    dsp_fast=dsp_reduced=dsp_four=0;
}
static inline unsigned dsp_mark(unsigned stage,unsigned start) {
    unsigned end=plat_ticks24();
    if (end-start>dsp_peak[stage]) dsp_peak[stage]=end-start;
    return end;
}
