/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
/* UI owns the editable project. The interrupt reads a complete score and
   publishes only cursor values. Note recording never writes from the ISR. */
static SolScorePlayer score_player;
static volatile unsigned score_bank,score_tick,score_pattern,score_part,score_head[9];
static unsigned overdub,record_keys,note_start[27],score_cursor,part_cursor;
static unsigned undo_notes[64],undo_pattern,notes_saved;
static SolScore *score_data(void) { return &project.seq.score; }
static SolPattern *edit_pattern(void) {
    SolScore *s=score_data();
    return &s->pattern[s->selected];
}
static void score_publish(void) {
    unsigned revision=score_bank+1u, next=revision&1u;
    work.score_plan[next]=*score_data();
    __asm__ volatile("" ::: "memory");
    score_bank=revision;
    redraw=1;
}
static void score_snapshot(void) {
    memcpy(undo_notes,edit_pattern()->notes,sizeof undo_notes);
    undo_pattern=score_data()->selected;
    notes_saved=1;
}
static void score_notes(unsigned keys) {
    if (!overdub || keys==record_keys) return;
    unsigned now=score_tick;
    for (unsigned i=0;i<27;i++) if ((keys^record_keys)>>i&1) {
        if (keys>>i&1) note_start[i]=now;
        else sol_score_record(edit_pattern(),i,note_start[i],now,score_data()->quant);
    }
    if (record_keys&~keys) score_publish();
    record_keys=keys;
}
static void score_finish(void) {
    score_notes(0);
    overdub=record_keys=0;
    redraw=1;
}
static unsigned score_drum_on(unsigned lane,unsigned step) {
    if (composing && project.s.mode==PR_SCORE) {
        SolPattern *a=edit_pattern();
        if (a->custom>>lane&1) return (a->hits[lane][step/8]>>(step%8))&1;
    }
    return rhythm.lane[lane].beat[step].on;
}
static void score_drum_toggle(unsigned lane,unsigned step) {
    if (!composing || project.s.mode!=PR_SCORE) {
        rhythm.lane[lane].beat[step].on^=1;
        return;
    }
    SolPattern *a=edit_pattern();
    if (!(a->custom>>lane&1)) {
        memset(a->hits[lane],0,8);
        for (unsigned i=0;i<64;i++)
            if (rhythm.lane[lane].beat[i].on) a->hits[lane][i/8]|=1u<<(i%8);
        a->custom|=1u<<lane;
    }
    a->hits[lane][step/8]^=1u<<(step%8);
    score_publish();
}
