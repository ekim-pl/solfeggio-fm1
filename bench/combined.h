/* SPDX-License-Identifier: MPL-2.0
 * RAM-only concurrency trial. Both permissions scripted here only. No
 * scene writes, bank transfers, storage, analog playback or remote keys. */
#pragma once
enum { COMBINED_STOP=START+200000, COMBINED_END=COMBINED_STOP+5000 };

static void combined_usb(void) {
    unsigned n=pending;
    if (n) {
        RING_PUBLISH();
        if (n==9 && body[5]==2 && body[6]==SOL_GET) {
            /* The small test MIDI ring may still contain screen data. */
            if (plat_sysex_room()<88) return;
            app_sysex(body,n);
        } else if (n==10) screen_request(body,n);
        RING_PUBLISH();
        pending=0;
    }
    app_loop();
}

static void trial(void) {
    uint32_t previous=fm1_ticks(),rest=0,next=START,send=COMBINED_STOP;
    screen_reset(SCREEN_READY);
    fm1_ms=0;
    while (fm1_ms<COMBINED_END) {
        /* 24 MHz TIMER4 wraps after ~179 seconds. Preserve sub-ms ticks. */
        uint32_t now=fm1_ticks();
        rest+=now-previous;
        previous=now;
        if (rest>=24000u) { fm1_ms+=rest/24000u; rest%=24000u; }
        fm1_wdt_feed();
        usb_retry(fm1_ms);
        if (fm1_ms>=COMBINED_STOP) {
            if (linked) {
                linked=0;
                screen_reset(SCREEN_OFF);
                if (playing) play_toggle(0);
                demo_blocks=active_blocks;
                demo_nine=run_stats.nine;
                demo_fx=run_stats.all_fx;
                demo_capture=run_stats.capture;
                demo_peak=peak_ticks;
                demo_late=over_budget;
                lcd_sync();
                snapshot();
                page=MIXER;
                app_say("TEST DONE - REBOOT","");
                app_frame();
            }
            if (fm1_ms>=send) { send+=500; send_report(); }
            continue;
        }
        combined_usb();
        if (fm1_ms<next) {
            if (fm1_ms<START && redraw) app_frame();
            continue;
        }
        if (!linked) {
            factory_scene(N_FACTORY-1,&scene,&fx);
            publish_scene(1);
            linked=1;
            if (!audio_error) play_toggle(0);
        }
        page=((fm1_ms-START)/2000u)%PAGE_COUNT;
        demo_pages|=1u<<page;
        redraw=1;
        app_frame();
        next+=100;
    }
}
