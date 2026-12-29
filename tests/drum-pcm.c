/* SPDX-License-Identifier: MPL-2.0 */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#define PLAT_HOST 1
#define PLAT_SPARE
#define SOL_AUTOMATION 1
#include "../base/include/fastmath.h"
#include "../app/oscillator.h"
#include "../core/include/drums.h"

int main(void) {
    init_drum_wave();
    float peak=0;
    for (unsigned j=0;j<65536;j++) {
        float t=j/65536.f;
        float a=sinf(t*FM_TWO_PI),b=sinf(2*t*FM_TWO_PI);
        float ref[]={.32f*(a+b),.84f*a+.16f*b,
                     .55f*a+.28f*sinf(3*t*FM_TWO_PI)+.17f*sinf(5*t*FM_TWO_PI)};
        const unsigned id[]={SOL_HAT,SOL_TOM,SOL_BELL};
        for (unsigned i=0;i<3;i++) {
            SolDrumVoice v={.phase=t,.env=1,.decay=1,.kit=SOL_KIT_CLASSIC};
            float err=fabsf(sol_drum_sample(&v,id[i])-ref[i]);
            assert(err<.00004f);
            if (err>peak) peak=err;
        }
    }
    printf("Classic PCM maximum waveform error %.8f\n",peak);
}
