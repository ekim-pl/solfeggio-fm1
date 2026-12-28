/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static unsigned input_notes[NPORTS],output_notes,learn_cc,learn_target;
static unsigned clock_ticks,clock_base,clock_port,clock_fraction,clock_last,midi_session;
/* USB down and up can arrive between two panel polls. Retain the edge
   for one poll, then fall back to the held state. */
static unsigned viewer_keys,viewer_buttons,viewer_taps,viewer_strikes;
static int viewer_delta[NE];
static void viewer_release(void) {
    viewer_keys=viewer_buttons=viewer_taps=viewer_strikes=0;
    memset(viewer_delta,0,sizeof viewer_delta);
}
static void performance_reset(void) {
    memset(input_notes,0,sizeof input_notes);
    external_notes=output_notes=learn=clock_send=clock_ticks=clock_fraction=control=0;
    learn_cc=128;
    clock_last=plat_ms();
    midi_session=plat_usb_session();
    viewer_release();
}
static void midi_send3(unsigned status,unsigned a,unsigned b) {
    plat_midi_out((status>>4)|(status<<8)|(a<<16)|(b<<24));
}
static void midi_clock(void) {
    unsigned now=plat_ms(),dt=now-clock_last;
    clock_last=now;
    if (playing && clock_send && midi_on && dt<100) {
        clock_fraction+=dt*timeline.bpm*24u;
        while (clock_fraction>=60000) {
            plat_midi_out(0xf80f);
            clock_fraction-=60000;
        }
    } else clock_fraction=0;
}
static void performance_poll(void) {
    unsigned session=plat_usb_session();
    if (session!=midi_session || !plat_usb_alive()) {
        input_notes[PORT_USB]=output_notes=0;
        if (clock_port==PORT_USB) clock_ticks=0;
        midi_session=session;
        viewer_release();
    }
    if (!playing || !midi_on) memset(input_notes,0,sizeof input_notes);
    unsigned notes=playing?(viewer_keys|viewer_strikes):0;
    viewer_strikes=0;
    for (unsigned i=0;i<NPORTS;i++) notes|=input_notes[i];
    unsigned local=playing && (page==LIVE_KEYS || page==COMPOSER_PAGE || (page==PROJECT_PAGE && project_run &&
        (logging || project.s.mode==PR_LIVE)))?plat_keys():0;
    unsigned send=midi_on && plat_usb_alive()?local:0;
    if (send==output_notes && notes==external_notes) { midi_clock(); return; }
    for (unsigned i=0;i<27;i++) {
        unsigned bit=1u<<i;
        if ((send^output_notes)&bit) midi_send3(send&bit?0x90:0x80,i+53,send&bit?100:0);
        if (!((notes^external_notes)&bit) || (local&bit)) continue;
        if (notes&bit) sol_key_down_limited(&keyboard,i,key_scale,key_octave,pressure>=4?2:SOL_POLYPHONY);
        else sol_key_up(&keyboard,i);
        project_event(PR_NOTE,i,(notes&bit)!=0);
    }
    if (notes!=external_notes) key_publish();
    external_notes=notes;
    output_notes=send;
    midi_clock();
}
static void midi_receive(void) {
    uint32_t pkt;
    int port,changed=0,timing=0;
    for (unsigned i=0;i<32 && plat_midi_in(&pkt,&port);i++) {
        if (!midi_on || (unsigned)port>=NPORTS) continue;
        unsigned status=(pkt>>8)&255,op=status&240,a=(pkt>>16)&127,b=pkt>>24;
        if (status==0xf8 && !clock_send) {
            unsigned now=plat_ms();
            if (!clock_ticks || now-clock_base>2200) {
                clock_port=port; clock_ticks=1; clock_base=now;
            } else if (clock_port!=(unsigned)port) continue;
            else if (++clock_ticks==25) {
                unsigned dt=now-clock_base;
                if (dt>=250 && dt<=2000) { timeline.bpm=(60000+dt/2)/dt; publish_mix(0,0); }
                clock_ticks=1; clock_base=now;
            }
        } else if ((op==0x90 || op==0x80) && a>=53 && a<=79 && playing) {
            unsigned bit=1u<<(a-53);
            if (op==0x90 && b) input_notes[port]|=bit;
            else input_notes[port]&=~bit;
        } else if (op==0xc0 && a<N_USER+N_FACTORY && !dirty && !parts && !project_run) {
            unsigned old=slot;
            slot=a;
            if (load_slot()) { publish_scene(1); dirty=0; }
            else slot=old;
        } else if (op==0xb0 && b<=127) {
            if (a==123 || a==120) { input_notes[port]=0; continue; }
            if (learn) { learn=0; learn_cc=a; learn_target=selected; app_say("CC LEARNED",""); }
            unsigned cc=a==learn_cc?20+learn_target:a;
            if (cc<20 || cc>37) continue;
            unsigned val=(b*100+63)/127;
            project_event(PR_CC,cc-20,val);
            if (cc<29) scene.ch[cc-20].level=val;
            else { scene.ch[cc-29].depth=val; timing=1; }
            changed=1;
        }
    }
    if (changed) { confirm=0; publish_scene(timing); }
    performance_poll();
}
