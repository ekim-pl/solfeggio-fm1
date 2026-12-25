/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

#if FM1B_BT_AUDIO
/* The platform owns the A2DP link, codec and bonds. Only physical controls
   on this page change routes or edit the list. Never advertise BLE MIDI. */
static struct {
    unsigned startup, nearby, cursor, forgetting, attempted;
    unsigned state, remote, lost;
    uint32_t confirm_at;
} audio_bt;

static void bt_init(void) {
    plat_ble_enable(0);
    memset(&audio_bt,0,sizeof audio_bt);
    audio_bt.startup=bt_auto;
}

static int bt_powered(void) { return plat_bta_state()!=PLAT_BTA_OFF; }

static int bt_active(unsigned state) {
    return state>=PLAT_BTA_PAGING && state<=PLAT_BTA_STREAMING;
}

static int bt_item(int index,char *name) {
    return audio_bt.nearby?plat_bta_found(index,name):plat_bta_known(index,name);
}

static void bt_tick(void) {
    /* The platform suppresses a radio boot after a radio crash. Never
       override that decision. Manual start is still available in STOP. */
    if (audio_bt.startup && plat_ble_radio()!=BLE_STARTING) {
        audio_bt.startup=0;
        if (!playing && plat_ble_radio()==BLE_READY) {
            plat_bta_on(1);
            if (plat_bta_known(0,NULL)) {
                audio_bt.attempted=1;
                plat_bta_reconnect(0);
            }
        }
    }
    unsigned state=plat_bta_state();
    unsigned remote=state==PLAT_BTA_STREAMING && plat_bta_out_device();
    if (audio_bt.state!=state || audio_bt.remote!=remote) {
        audio_bt.state=state;
        audio_bt.remote=remote;
        audio_bt.forgetting=0;
        if (state==PLAT_BTA_STREAMING) audio_bt.lost=0;
        redraw=1;
    }
    if (audio_bt.forgetting && (page!=BT_PAGE || playing ||
            plat_ms()-audio_bt.confirm_at>=3000u)) {
        audio_bt.forgetting=0;
        redraw=1;
    }
    if (state!=PLAT_BTA_OFF && !bt_active(state)) {
        int lost=plat_bta_lost();
        if (lost && audio_bt.attempted) {
            audio_bt.lost=lost;
            redraw=1;
        }
    }
}

static const char *bt_badge(void) {
    if (audio_bt.state==PLAT_BTA_OFF) return "OFF";
    if (audio_bt.state==PLAT_BTA_SCANNING) return "SCAN";
    if (audio_bt.state==PLAT_BTA_STREAMING) return audio_bt.remote?"BT":"LOC";
    if (bt_active(audio_bt.state)) return "PAIR";
    return audio_bt.lost || audio_bt.attempted?"ERR":"ON";
}

static void bt_input(unsigned hit,int select,int k1,int k2,int k3,int k4) {
    if (!(hit || select || k1 || k2 || k3 || k4)) return;
    unsigned state=plat_bta_state();
    unsigned forget=audio_bt.forgetting;
    audio_bt.forgetting=0;
    redraw=1;
    if (k4) {
        bt_auto=k4>0;
        if (!bt_auto) audio_bt.startup=0;
    }
    if (k1<0) {
        audio_bt.startup=audio_bt.nearby=audio_bt.cursor=0;
        audio_bt.lost=audio_bt.attempted=0;
        plat_bta_on(0);
        return;
    }
    if (bt_active(state)) {
        if (hit==(1u<<B_SEL)) {
            audio_bt.lost=audio_bt.attempted=0;
            plat_bta_hangup();
        } else if (k3 && state==PLAT_BTA_STREAMING) {
            plat_bta_output(k3>0);
        } else if (k2 || (hit&(1u<<B_EDIT))) app_say("SEL TO DISCONNECT","");
        return;
    }
    if (k1>0 || k2) {
        /* Radio calibration briefly silences playback. Pairing also
           updates flash, so set up new links while stopped. */
        if (playing) { app_say("STOP FOR BT SETUP",""); return; }
        audio_bt.startup=audio_bt.lost=audio_bt.attempted=0;
        if (state==PLAT_BTA_OFF) plat_bta_on(1);
        if (plat_bta_state()==PLAT_BTA_OFF) { app_say("RADIO UNAVAILABLE",""); return; }
        if (k2) {
            audio_bt.nearby=k2>0;
            audio_bt.cursor=0;
            if (state!=PLAT_BTA_SCANNING || k2<0) plat_bta_scan(k2>0);
        }
        return;
    }
    if (state==PLAT_BTA_OFF || state==PLAT_BTA_SCANNING) return;
    if (select) {
        int index=(int)audio_bt.cursor+select;
        if (index<0) index=0;
        if (index>7) index=7;
        while (index && !bt_item(index,NULL)) index--;
        audio_bt.cursor=index;
        return;
    }
    if (hit!=(1u<<B_SEL) && hit!=(1u<<B_EDIT)) return;
    if (playing) { app_say("STOP FOR BT SETUP",""); return; }
    if (!bt_item(audio_bt.cursor,NULL)) { app_say("K2 RIGHT TO SCAN",""); return; }
    if (hit==(1u<<B_EDIT)) {
        if (!audio_bt.nearby) {
            audio_bt.forgetting=1;
            audio_bt.confirm_at=plat_ms();
        }
        return;
    }
    audio_bt.lost=audio_bt.attempted=0;
    if (forget) {
        plat_bta_forget(audio_bt.cursor);
        audio_bt.cursor=0;
        app_say("DEVICE REMOVED","");
        return;
    }
    audio_bt.attempted=1;
    if (audio_bt.nearby) plat_bta_pick(audio_bt.cursor);
    else if (plat_bta_reconnect(audio_bt.cursor)) app_say("CONNECT FAILED","");
    audio_bt.nearby=audio_bt.cursor=0;
}

static const char *bt_status(unsigned state) {
    switch (state) {
        case PLAT_BTA_OFF: return "OFF";
        case PLAT_BTA_SCANNING: return "SCANNING";
        case PLAT_BTA_PAGING: return "CONNECTING";
        case PLAT_BTA_LINKED: return "PAIRING";
        case PLAT_BTA_SETUP: return "AUDIO SETUP";
        case PLAT_BTA_STREAMING: return "CONNECTED";
        case PLAT_BTA_REFUSED: return plat_bta_timed_out()?"TIMED OUT":"REFUSED";
    }
    if (audio_bt.lost==PLAT_BTA_LOST_STREAMING) return "LINK LOST";
    if (audio_bt.lost==PLAT_BTA_LOST_PAIRING) return "PAIR FAILED";
    if (audio_bt.lost==PLAT_BTA_LOST_REFUSED) return "REFUSED";
    return audio_bt.attempted?"FAILED":"READY";
}

static void draw_bluetooth(void) {
    unsigned state=plat_bta_state(),active=bt_active(state);
    unsigned off=state==PLAT_BTA_OFF,scanning=state==PLAT_BTA_SCANNING;
    int count=0;
    char name[17]={0},num[12];
    if (!off && !scanning) {
        while (count<8 && bt_item(count,NULL)) count++;
        if (count) bt_item(audio_bt.cursor,name);
    }
    /* Device names can contain non-ASCII and non-printing characters. */
    name[16]=0;
    for (unsigned i=0;name[i];i++) if (name[i]<' ' || name[i]>'~') name[i]='?';
    cv_begin(240,136,SOL_BG);
    sol_title("BT AUDIO",bt_status(state));
    cv_rect(8,30,224,61,SOL_TILE);
    cv_rect(8,30,3,61,SOL_MINT);
    cv_text(18,36,&FONT_XS,active?"DEVICE":audio_bt.nearby?"NEARBY":"REMEMBERED",SOL_DIM);
    if (count && !active) {
        int x=cv_text(194,36,&FONT_XS,sol_num(audio_bt.cursor+1,num+12),SOL_DIM);
        x=cv_text(x+2,36,&FONT_XS,"/",SOL_DIM);
        cv_text(x+2,36,&FONT_XS,sol_num(count,num+12),SOL_DIM);
    }
    cv_text(18,59,&FONT_B,off?"K2 RIGHT TO SCAN":scanning?"SEARCHING...":
        count?(name[0]?name:"DEVICE"):audio_bt.nearby?"NONE FOUND":"NO SAVED DEVICES",SOL_INK);
    cv_text(8,96,&FONT_XS,"K1 POWER",SOL_DIM);
    sol_right(109,96,&FONT_B,off?"OFF":"ON",SOL_INK);
    cv_text(123,96,&FONT_XS,"K2 LIST",SOL_DIM);
    sol_right(232,96,&FONT_B,audio_bt.nearby?"SCAN":"SAVED",SOL_INK);
    cv_text(8,118,&FONT_XS,"K3 OUT",SOL_DIM);
    sol_right(109,118,&FONT_B,state==PLAT_BTA_STREAMING && plat_bta_out_device()?"BT":"LOCAL",SOL_INK);
    cv_text(123,118,&FONT_XS,"K4 AUTO",SOL_DIM);
    sol_right(232,118,&FONT_B,bt_auto?"ON":"OFF",SOL_INK);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_rect(8,5,224,1,SOL_TILE);
    cv_text(8,14,&FONT_XS,bt_auto!=saved_auto?"SAVE TO KEEP AUTO SETTING":
        active?"SBC   ALLOW 150-300 MS LATENCY":"K4 AUTO RECONNECT   SAVE TO KEEP",SOL_DIM);
    sol_footer(audio_bt.forgetting?"SEL FORGET DEVICE   HOME CANCEL":
        active?"SEL DISCONNECT   K3 LOCAL / BT":
        scanning?"K2 LEFT TO CANCEL":off?"K1 ON   K2 SAVED / SCAN":
        !count?"K2 RIGHT TO SCAN":audio_bt.nearby?"SELECT DEVICE   SEL PAIR":
        "SELECT DEVICE   SEL CONNECT   EDIT FORGET");
    sol_blit(0,176);
}

#else
static void bt_init(void) {}
static int bt_powered(void) { return 0; }
static void bt_tick(void) {}
static const char *bt_badge(void) { return "OFF"; }
static void bt_input(unsigned hit,int select,int k1,int k2,int k3,int k4) {
    (void)hit; (void)select; (void)k1; (void)k2; (void)k3; (void)k4;
}
static void draw_bluetooth(void) {
    for (unsigned y=40;y<240;y+=100) {
        cv_begin(240,100,SOL_BG);
        if (y==40) cv_text(8,20,&FONT_B,"BT AUDIO UNAVAILABLE",SOL_DIM);
        sol_blit(0,y);
    }
}
#endif

#ifdef PLAT_HOST
static int bt_expect(const char *what,int *got) {
    if (!strcmp(what,"bt_page")) *got=page==BT_PAGE;
#if FM1B_BT_AUDIO
    else if (!strcmp(what,"bt_auto")) *got=bt_auto;
    else if (!strcmp(what,"bt_out")) *got=plat_bta_streams();
    else if (!strcmp(what,"bt_forget")) *got=audio_bt.forgetting;
    else if (!strcmp(what,"bt_row")) *got=audio_bt.cursor;
    else if (!strcmp(what,"bt_loss")) *got=audio_bt.lost;
#endif
    else return 0;
    return 1;
}
#endif
