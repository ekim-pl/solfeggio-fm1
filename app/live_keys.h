/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "../core/include/keys.h"

/* Main loop owns assignment, audio owns oscillators. Each snapshot contains
   all physical gates. Lost releases cannot accumulate in an event queue. */
static SolKeyPlan keyboard,key_buffers[2];
static volatile unsigned key_bank,solo_keys;
static SolKeyEngine key_engine;
static unsigned key_scale,key_level,key_sine,key_attack,key_release,key_mask;
static int key_octave;

static void key_publish(void) {
    unsigned next=key_bank^1u;
    keyboard.instrument=sol_mood_level(&mood,MOOD_KEYS,key_level)*.01f;
    keyboard.sine=key_sine*.01f;
    keyboard.attack=1.f/(44.1f*key_attack);
    keyboard.release=1.f-6.90776f/(44.1f*key_release);
    key_buffers[next]=keyboard;
    if (composing) sol_composer_keys(sol_audible(&project.s),&key_buffers[next]);
    __asm__ volatile("" ::: "memory");
    key_bank=next;
}

static void key_clear(void) {
    memset(keyboard.note,0,sizeof keyboard.note);
    keyboard.serial=0;
    key_publish();
}

static void key_init(void) {
    key_scale=9;
    key_octave=0;
    key_level=70;
    key_sine=25;
    key_attack=8;
    key_release=900;
    key_mask=0;
    keyboard.timbre=SOL_BOWL;
}

static void key_scan(unsigned keys) {
    unsigned changed=keys^key_mask;
    if (!changed) return;
    for (unsigned i=0;i<NKEYS;i++) if (changed&keys&(1u<<i)) last_degree=i;
    key_mask=keys;
    redraw=1;
    if (!playing) return;
    if (pressure>=4)
        for (unsigned i=2;i<SOL_POLYPHONY;i++) keyboard.note[i].held=0;
    for (unsigned i=0;i<NKEYS;i++)
        if ((changed&~keys&~external_notes)&(1u<<i)) sol_key_up(&keyboard,i);
    for (unsigned i=0;i<NKEYS;i++)
        if ((changed&keys)&(1u<<i)) sol_key_down_limited(&keyboard,i,key_scale,key_octave,pressure>=4?2:SOL_POLYPHONY);
    key_publish();
}
