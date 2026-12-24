/* SPDX-License-Identifier: MPL-2.0 */
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#define PLAT_TICKS_PER_US 24u
typedef struct {
    uint32_t in_underruns,in_overruns,in_missed,in_stalls,out_underruns,out_overruns;
} plat_usb_audio_stats_t;
static unsigned playing,linked;
static uint32_t xruns;
static plat_usb_audio_stats_t usb;
static uint32_t plat_xruns(void) { return xruns; }
static void plat_usb_audio_stats(plat_usb_audio_stats_t *u) { *u=usb; }
#include "../app/run.h"

int main(void) {
    xruns=UINT32_MAX;
    usb.in_missed=UINT32_MAX;
    start_run();
    playing=linked=1;
    traffic_left=172;
    for (unsigned i=0;i<200;i++)
        measure_block(256,i<190,i%8,i<150,4640*24-1+(i==10));
    assert(run_number==1 && active_blocks==200 && run_stats.frames==51200);
    assert(run_stats.nine==190 && run_stats.all_fx==25);
    assert(run_stats.capture==150 && run_stats.link==200 && run_stats.traffic==172);
    assert(over_budget==1 && run_stats.peak[2]==peak_ticks && peak_ticks==4640*24);
    assert(peak_us(peak_ticks-1)==4640 && peak_us(peak_ticks)==4640);
    xruns=1;
    usb.in_missed=1;
    usb.in_stalls=2;
    usb.out_overruns=3;
    SolErrors e=run_errors();
    assert(e.xruns==2 && e.in_errors==4 && e.out_errors==3);
    playing=0;
    freeze_errors();
    xruns++;
    usb.out_overruns++;
    assert(run_errors().xruns==2 && run_errors().out_errors==3);
    start_run();
    assert(run_number==2 && !run_stats.peak[2] && !active_blocks && !run_stats.capture);
    assert(!run_errors().xruns && !run_errors().out_errors);
    run_stats.frames=UINT32_MAX-10;
    measure_block(11,0,0,0,1);
    assert(run_stats.frames==UINT32_MAX && run_stats.saturated);
    puts("Session counters, USB coverage, threshold, wrap and STOP retention OK");
}
