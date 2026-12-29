/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "../core/include/drums.h"
enum { KIT_VIEW, TIME_VIEW, FEEL_VIEW, STEP_VIEW, LOCK_VIEW };
static SolRhythm rhythm PLAT_POOL, drum_plan[2] PLAT_POOL;
static SolDrumEngine drums PLAT_POOL;
static volatile unsigned drum_bank,drum_only,drum_head[SOL_DRUMS],pad_press[SOL_DRUMS];
static unsigned pad_seen[SOL_DRUMS],drum_view,drum_lane,drum_cursor;

/* Single main-loop writer, single interrupt reader. The song tempo stays in
   the existing timeline snapshot, so ALGO also controls synced weather. */
static void drum_publish(void) {
    unsigned revision=drum_bank+1u, next=revision&1u;
    drum_plan[next]=rhythm;
    drum_plan[next].intensity=sol_mood_level(&mood,MOOD_BEAT,rhythm.intensity);
    if (composing) sol_composer_drums(sol_audible(&project.s),&drum_plan[next]);
    __asm__ volatile("" ::: "memory");
    drum_bank=revision;
}
static void drum_init(void) {
    sol_rhythm_init(&rhythm);
    drum_view=drum_lane=drum_cursor=0;
    for (unsigned i=0;i<SOL_DRUMS;i++) pad_press[i]=pad_seen[i]=drum_head[i]=0;
    drum_publish();
}
static void drum_prepare(const SolRhythm *r,unsigned bpm) {
    sol_drums_block(&drums,r,bpm);
    for (unsigned i=0;i<SOL_DRUMS;i++) {
        unsigned press=pad_press[i];
        if (press==pad_seen[i]) continue;
        pad_seen[i]=press;
        sol_drum_hit(&drums.voice[i],i,r->lane[i].tune,r->lane[i].decay,100,r->kit);
    }
}
