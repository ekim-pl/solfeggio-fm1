/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
/* Extended receiver, independent of both LCD mirror sessions and Studio Link.
   Only the local GLOBAL panel may grant this read-only permission. */
static void display_number(uint8_t *p,unsigned v,unsigned count) {
    for (unsigned i=0;i<count;i++,v>>=7) p[i]=v&127;
}

static int display_request(const uint8_t *p,unsigned n) {
    static const uint8_t prefix[]={125,'S','O','L','D',1};
    if (n!=8 || memcmp(p,prefix,6) || p[6]>127 || p[7]>127) return 0;
    unsigned sum=0;
    for (unsigned i=0;i<n;i++) sum+=p[i];
    if (sum&127) return 0;
    if (!display_allowed || !screen_status || !plat_usb_alive()) return 1;
    dash.id=p[6];
    dash.at=plat_ms();
    dash.session=plat_usb_session();
    dash.pending=1;
    display_flush();
    return 1;
}

/* Return true to pause LCD fragments only while making room for a due
   reply. Do not spin, block Link, or let a stale request reach a new host. */
static int display_flush(void) {
    unsigned now=plat_ms();
    if (!display_allowed || !screen_status || !plat_usb_alive() ||
        dash.session!=plat_usb_session() || now-dash.at>=90u || parts ||
        (transfer_next && now-transfer_time<=3000)) {
        dash.pending=0;
        return 0;
    }
    if (now-display_sent<60u) return 0;
    /* USB MIDI carries three bytes per packet. Leave a RUN reply free. */
    enum { DASH_BYTES=236, DASH_ROOM=((DASH_BYTES+2)/3)*3 };
    if (plat_sysex_room()<DASH_ROOM+SOL_RUN_SIZE+2) return 1;
    uint8_t msg[DASH_BYTES]={0xf0,125,'S','O','L','D',1};
    msg[7]=dash.id;
    msg[8]=playing | (cabin_running<<1) | (control<<2) | (linked<<3) |
           (solo_keys<<4) | (drum_only<<5) | (project_run<<6);
    display_number(msg+9,timeline.bpm,2);
    display_number(msg+11,run_stats.frames/44100,3);
    display_number(msg+14,remaining,2);
    display_number(msg+16,peak_us(peak_ticks),2);
    unsigned late=over_budget;
    display_number(msg+18,late>16383?16383:late,2);
    for (unsigned i=0;i<9;i++) msg[20+i]=scene.ch[i].on?scene.ch[i].level:0;
    for (unsigned i=0;i<TRACKS;i++) {
        unsigned base=i==TRACKS-1?cabin_tone_level:cabin_config.levels[i];
        msg[29+i]=playing && cabin_running?automated[i]:base;
    }
    for (unsigned i=0;i<TRACKS+SOL_DRUMS;i++) {
        uint8_t *lane=msg+38+12*i;
        if (i<TRACKS) {
            lane[0]=timeline.lane[i].length;
            lane[1]=playhead[i];
            for (unsigned j=0;j<lane[0];j++)
                if (timeline.lane[i].point[j].level) lane[2+j/7]|=1u<<(j%7);
        } else {
            unsigned k=i-TRACKS;
            lane[0]=rhythm.lane[k].length;
            lane[1]=drum_head[k];
            for (unsigned j=0;j<lane[0];j++)
                if (rhythm.lane[k].beat[j].on) lane[2+j/7]|=1u<<(j%7);
        }
    }
    if (playing && !meter_request && meter_run==start_count && now-display_sent<500)
        for (unsigned i=0;i<16;i++) msg[218+i]=meter_bins[i];
    unsigned sum=0;
    for (unsigned i=1;i<234;i++) sum+=msg[i];
    msg[234]=(-sum)&127;
    msg[235]=0xf7;
    if (!plat_sysex_send(msg,sizeof msg)) {
        dash.pending=0;
        display_sent=now;
        meter_request=playing;
    }
    return 1;
}
