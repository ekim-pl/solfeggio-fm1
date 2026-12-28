/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

/* HOME, EDIT and GLO get a short action on release or one long action
   after 600 ms. Only local edges may start a hold. In particular a viewer
   holding HOME has the same effect as one ordinary tap. */
enum { NAV_HOLD_MS=600, NAV_KEYS=(1u<<B_HOME)|(1u<<B_EDIT)|(1u<<B_GLO) };
static const uint8_t home_pages[]={MIXER,CABIN,MOOD_PAGE,TIMELINE,PROJECT_PAGE,SETTINGS_PAGE,COMPOSER_PAGE};
static const uint8_t settings_pages[]={GLOBAL,BT_PAGE,SESSION,DEVICE_INFO};
static unsigned home_item,settings_item;
static unsigned settings_from,settings_child,bt_from;
static unsigned nav_key,nav_origin;
static uint32_t nav_start;

static void nav_cancel(void) { nav_key=0; }

static void nav_init(void) {
    nav_cancel();
    home_item=settings_item=0;
    settings_from=HOME_PAGE;
    bt_from=MIXER;
    settings_child=PAGE_COUNT;
    page=HOME_PAGE;
}

/* Transient state belongs to the page being left, including when a hold
   bypasses a page's own controls. Keep the underlying performance running. */
static void nav_open(unsigned dest,unsigned keys) {
    if (dest==COMPOSER_PAGE && !composing) {
        if (playing) { app_say("STOP BEFORE COMPOSER",""); return; }
        composer_enter(keys);
        return;
    }
    if (overdub && dest!=COMPOSER_PAGE && dest!=LIVE_KEYS) score_finish();
    if (page==COMPOSER_PAGE) key_scan(0);
    if (composing && dest==HOME_PAGE) {
        if (playing) play_toggle(0);
        composing=0;
        composer_publish();
    }
    if (page==LIVE_KEYS) {
        if (solo_keys && playing) play_toggle(0);
        else key_scan(0);
    }
    if (page==TIMELINE) { replace_mode=REC_OFF; setup=0; }
    if (page==RACK_PAGE) rack_preview=-1;
    if (page==MOOD_PAGE) capture_wave=rec_hold=0;
    if (dest==LIVE_KEYS || dest==COMPOSER_PAGE) key_mask=keys;
    if (dest==MOOD_PAGE) freeze_mode=0;
    if (dest==GLOBAL || dest==BT_PAGE || dest==SETTINGS_PAGE) viewer_release();
    page=dest;
    confirm=0;
    notice[0]=0;
    redraw=1;
}

static void nav_hold(unsigned key,unsigned keys) {
    if (composing && key!=(1u<<B_HOME)) { app_say("HOME TO EXIT",""); return; }
    if (project_run) {
        /* Playback and take capture require project_input on every tick. */
        app_say("STOP PROJECT FIRST","");
        return;
    }
    if (key==(1u<<B_HOME)) {
        home_item=0;
        nav_open(HOME_PAGE,keys);
    } else if (key==(1u<<B_EDIT)) {
        if (page!=SETTINGS_PAGE && page!=settings_child) {
            if (page!=BT_PAGE) settings_from=page;
            else if (bt_from!=SETTINGS_PAGE) settings_from=bt_from;
        }
        settings_item=0;
        nav_open(SETTINGS_PAGE,keys);
    } else if (page!=BT_PAGE) {
        bt_from=page;
        nav_open(BT_PAGE,keys);
    }
}

static void nav_back(unsigned keys) {
    if (confirm) {
        confirm=0;
        notice[0]=0;
        redraw=1;
        return;
    }
    unsigned dest=MIXER;
    if (composing) dest=page==COMPOSER_PAGE?HOME_PAGE:COMPOSER_PAGE;
    else if (page==BT_PAGE) dest=bt_from;
    else if (page==settings_child) dest=SETTINGS_PAGE;
    else if (page==SETTINGS_PAGE) dest=settings_from;
    else if (page==TIMELINE || page==SOUNDSCAPE) dest=CABIN;
    else if (page==PROJECT_PAGE || page==MIXER || page==HOME_PAGE) dest=MOOD_PAGE;
    nav_open(dest,keys);
}

/* Process the physical hold before the mixed button stream enters each
   page. Do not delay PLAY or pause the input clocks while a key is down. */
static int nav_input(unsigned physical,unsigned btn,unsigned *hit,unsigned keys,
                     unsigned down,int browse,int d,int knob_movement) {
    if (parts) { nav_cancel(); return 1; }
    if (page!=settings_child && page!=BT_PAGE) settings_child=PAGE_COUNT;
    /* A second button cancels the gesture. Do not let a chord turn into
       a bank write, project load, recording or pairing confirmation. */
    if ((physical&NAV_KEYS) && (physical&(physical-1))) {
        nav_cancel();
        *hit&=~((1u<<B_SEL)|(1u<<B_SAVE)|(1u<<B_REC));
        confirm=0;
    }
    unsigned edge=*hit&physical&NAV_KEYS;
    if (edge) {
        *hit&=~edge;
        if (physical==edge && !(edge&(edge-1))) {
            nav_key=edge;
            nav_start=plat_ms();
            nav_origin=page;
        }
    }
    if (nav_key) {
        if (page!=nav_origin || (btn && btn!=nav_key)) nav_cancel();
        else if (plat_ms()-nav_start>=NAV_HOLD_MS) {
            nav_hold(nav_key,keys);
            nav_cancel();
            if (!project_run) return 1;
        } else if (!physical) {
            *hit|=nav_key;
            nav_cancel();
        }
    }
    if (*hit&(1u<<B_HOME)) {
        if (project_run) {
            app_say("STOP PROJECT FIRST","");
            *hit&=~(1u<<B_HOME);
        } else {
            nav_back(keys);
            return 1;
        }
    }
    if (page!=HOME_PAGE && page!=SETTINGS_PAGE) return 0;
    /* The launcher accepts familiar direct shortcuts. SELECT alone belongs
       to the menu, so browsing tiles never changes a mixer channel. */
    if (page==HOME_PAGE && (browse || knob_movement || down ||
        (*hit&~((1u<<B_SEL)|(1u<<B_GLO))))) {
        nav_open(MIXER,keys);
        return 0;
    }
    mood_tick();
    unsigned *item=page==HOME_PAGE?&home_item:&settings_item;
    if (d) {
        *item=sol_limit((int)*item+d,0,page==HOME_PAGE?6:3);
        redraw=1;
    }
    if (*hit==(1u<<B_SEL) && physical==*hit) {
        unsigned dest;
        if (page==HOME_PAGE) {
            dest=home_pages[home_item];
            if (dest==CABIN || dest==TIMELINE) cabin_bank=0;
            if (dest==SETTINGS_PAGE) { settings_from=HOME_PAGE; settings_item=0; }
        } else {
            dest=settings_pages[settings_item];
            if (dest==BT_PAGE) bt_from=SETTINGS_PAGE;
            else settings_child=dest;
        }
        nav_open(dest,keys);
    }
    if (*hit&(1u<<B_PLAY)) { play_toggle(0); redraw=1; }
    if (*hit&(1u<<B_GLO)) {
        linked=!linked;
        if (!linked) traffic_left=0;
        redraw=1;
    }
    return 1;
}

#ifdef PLAT_HOST
static int nav_expect(const char *what,int *got) {
    if (!strcmp(what,"launcher")) *got=page==HOME_PAGE;
    else if (!strcmp(what,"home_item")) *got=home_item;
    else if (!strcmp(what,"settings_page")) *got=page==SETTINGS_PAGE;
    else if (!strcmp(what,"settings_item")) *got=settings_item;
    else if (!strcmp(what,"mixer_page")) *got=page==MIXER;
    else if (!strcmp(what,"global_page")) *got=page==GLOBAL;
    else if (!strcmp(what,"session_page")) *got=page==SESSION;
    else if (!strcmp(what,"soundscape_page")) *got=page==SOUNDSCAPE;
    else if (!strcmp(what,"timeline_setup")) *got=setup;
    else return 0;
    return 1;
}
#endif
