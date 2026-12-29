/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
/* Restrict the AC79 instruction to the periodic oscillators. Other platform
   maths and the portable renderer retain their original implementations. */
#ifdef PLAT_HOST
#define SOL_SINE(t) fm_sin_turns(t)
#else
#include "../base/bsp/chip/fm1_copex.h"
static inline __attribute__((always_inline)) float tone_sin(float phase) {
    return fm1_cx_sincos(phase+phase).f.hi;
}
#define SOL_SINE(t) tone_sin(t)
#endif
#define SOL_HOT static inline __attribute__((always_inline))

#ifdef SOL_AUTOMATION
/* Single-cycle PCM of the classic kit's additive partials. Noise, velocity,
   decay, bend and retrigger tails stay independent for every live hit. */
enum { DRUM_WAVE_SIZE=1024 };
static float drum_wave[3][DRUM_WAVE_SIZE+1] PLAT_SPARE;
static void init_drum_wave(void) {
    for (unsigned j=0;j<DRUM_WAVE_SIZE;j++) {
        float t=j*(1.f/DRUM_WAVE_SIZE);
        float a=SOL_SINE(t),b=SOL_SINE(2*t-(int)(2*t));
        drum_wave[0][j]=.32f*(a+b);
        drum_wave[1][j]=.84f*a+.16f*b;
        drum_wave[2][j]=.55f*a+.28f*SOL_SINE(3*t-(int)(3*t))+.17f*SOL_SINE(5*t-(int)(5*t));
    }
    for (unsigned j=0;j<3;j++) drum_wave[j][DRUM_WAVE_SIZE]=drum_wave[j][0];
}
SOL_HOT float drum_lookup(unsigned row,float phase) {
    float x=phase*DRUM_WAVE_SIZE;
    unsigned i=(unsigned)x;
    float a=drum_wave[row][i];
    return a+(x-i)*(drum_wave[row][i+1]-a);
}
#define SOL_DRUM_WAVE(id,t) drum_lookup((id)==SOL_HAT?0:(id)==SOL_TOM?1:2,t)
#endif
