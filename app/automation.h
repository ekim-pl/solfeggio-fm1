/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "../core/include/timeline.h"
enum { TRACKS=SOL_CABIN_LAYER_COUNT+1 };
typedef struct { SolLane lane[TRACKS]; unsigned bpm; } Timeline;
/* Keep both render plans in data RAM to reserve the pool for USB and A2DP. */
static Timeline timeline PLAT_POOL, timeline_plan[2];
static unsigned programmed[2];
static SolClock clocks[TRACKS];
static unsigned previous_span[TRACKS];
static volatile unsigned playhead[TRACKS], automated[TRACKS],raw_level[TRACKS];
static unsigned track,cursor,zoom,setup;
enum { REC_OFF, REC_RANGE, REC_ARMED, REC_WRITING };
static unsigned replace_mode,record_first,record_last,record_value;

static void timeline_init(void) {
    memset(&timeline,0,sizeof timeline);
    timeline.bpm=60;
    for (unsigned i=0;i<TRACKS;i++) {
        timeline.lane[i].length=SOL_STEPS;
        timeline.lane[i].span=1;
    }
    track=cursor=zoom=setup=0;
    replace_mode=REC_OFF;
    record_first=record_value=0;
    record_last=SOL_STEPS-1;
    memset(clocks,0,sizeof clocks);
    for (unsigned i=0;i<TRACKS;i++) playhead[i]=raw_level[i]=automated[i]=0;
}

/* Called once per block with the same published snapshot as the manual mix. */
static unsigned automate(unsigned bank,unsigned frames,SolCabinConfig *mix,unsigned tones) {
    const Timeline *t=&timeline_plan[bank];
    for (unsigned i=0;i<TRACKS;i++) {
        const SolLane *lane=&t->lane[i];
        SolClock *clock=&clocks[i];
        /* A shorter span must not skip several steps in one interrupt. */
        if (previous_span[i]!=lane->span) {
            if (previous_span[i])
                clock->phase=clock->phase/previous_span[i]*lane->span;
            previous_span[i]=lane->span;
        }
        if (clock->step>=lane->length) clock->step=0;
        playhead[i]=clock->step;
        unsigned level=i==TRACKS-1?tones:mix->levels[i];
        if (programmed[bank]&(1u<<i)) level=sol_lane_value(lane,clock,level);
        raw_level[i]=level;
        level=sol_mood_level(&mood_plan[bank],i,level);
        automated[i]=level;
        if (i==TRACKS-1) tones=level;
        else mix->levels[i]=level;
        sol_tick(clock,lane,t->bpm,frames);
    }
    return tones;
}
