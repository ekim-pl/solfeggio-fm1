/* Report phase offsets only, in turns, for comparison with Studio drift(). */
#include <stdio.h>
static float observed;
#define SOL_SINE(t) (observed=(t),0.f)
#include "../core/include/dsp.h"

int main(void) {
    for (unsigned r=0;r<2;r++) for (unsigned j=0;j<4;j++) {
        unsigned rate=r ? 48000 : 44100;
        SolScene s=sol_default();
        s.duration=j==3 ? 0 : 3;
        s.ch[4]=(SolChannel){1,0,100,100,j,0,9999};
        SolEngine e={0};
        SolPlan p;
        sol_prepare(&p,&s,rate);
        for (unsigned i=0;i<p.length;i++) {
            sol_render(&e,&p,1);
            if (!(i%7919) || i==p.length-1)
                printf("%u %u %u %u %.9g\n",rate,sol_seconds[s.duration],sol_ms[j],i,observed);
        }
    }
}
