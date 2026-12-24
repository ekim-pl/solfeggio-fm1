/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "../core/include/diagnostics.h"

/* Main loop resets the counters before publishing PLAY. Only the single-core
   render interrupt updates them while playing. STOP retains the last run. */
typedef struct {
    uint32_t frames,nine,all_fx,capture,link,traffic;
    uint32_t peak[8];
    unsigned ended,saturated;
} SolRun;
typedef struct { uint32_t xruns,in_errors,out_errors; } SolErrors;
static volatile SolRun run_stats;
static volatile uint32_t active_blocks,peak_ticks,over_budget,traffic_left;
static uint32_t run_number;
static SolErrors baseline,frozen;
static int sampling;

static SolErrors read_errors(void) {
    plat_usb_audio_stats_t u;
    plat_usb_audio_stats(&u);
    return (SolErrors){plat_xruns(),
        u.in_underruns+u.in_overruns+u.in_missed+u.in_stalls,
        u.out_underruns+u.out_overruns};
}

/* Sample platform counters in the main loop, never in the sample loop. */
static void freeze_errors(void) {
    if (sampling && !playing) {
        frozen=read_errors();
        sampling=0;
    }
}

static SolErrors run_errors(void) {
    freeze_errors();
    SolErrors end=sampling?read_errors():frozen;
    return (SolErrors){end.xruns-baseline.xruns,end.in_errors-baseline.in_errors,
                       end.out_errors-baseline.out_errors};
}

static void clear_run(void) {
    run_stats=(SolRun){0};
    peak_ticks=over_budget=active_blocks=traffic_left=0;
    baseline=frozen=(SolErrors){0};
    sampling=0;
}

static void start_run(void) {
    clear_run();
    baseline=read_errors();
    sampling=1;
    run_number++;
}

static void measure_block(uint32_t frames,unsigned nine,unsigned mask,
                          unsigned recording,uint32_t ticks) {
    if (UINT32_MAX-run_stats.frames<frames) {
        run_stats.frames=UINT32_MAX;
        run_stats.saturated=1;
    } else run_stats.frames+=frames;
    if (ticks>peak_ticks) peak_ticks=ticks;
    if (ticks>run_stats.peak[mask]) run_stats.peak[mask]=ticks;
    if (ticks>=4640u*PLAT_TICKS_PER_US) over_budget++;
    if (nine) run_stats.nine++;
    if (mask==7) run_stats.all_fx++;
    if (recording) run_stats.capture++;
    if (linked) {
        run_stats.link++;
        if (traffic_left) { run_stats.traffic++; traffic_left--; }
    }
    active_blocks++;
}

static uint32_t peak_us(uint32_t ticks) {
    return ticks/PLAT_TICKS_PER_US+(ticks%PLAT_TICKS_PER_US!=0);
}
