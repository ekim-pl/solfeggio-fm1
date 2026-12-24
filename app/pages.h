/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
enum { MIXER, BANK, GLOBAL, SESSION, SPACE, TEXTURE, PAGE_COUNT };
static unsigned page, confirm, confirm_at;
enum { REPLACE=1, DISCARD=2 };

static int confirmed(unsigned action) {
    if (confirm==action && plat_ms()-confirm_at<3000u) {
        confirm=0;
        return 1;
    }
    confirm=action;
    confirm_at=plat_ms();
    app_say(action==REPLACE?"SAVE AGAIN TO REPLACE":"SEL AGAIN TO DISCARD","");
    return 0;
}
static void save_action(void) {
    if (playing) { app_say("STOP TO SAVE",""); return; }
    if (page==GLOBAL) {
        uint8_t pref[]={'S','L','P','1',restore_on,midi_on};
        app_say(plat_store_save(OBJ_PREFS,pref,sizeof pref)?"SAVE FAILED":"PREFERENCES SAVED","");
        return;
    }
    if (bank_locked) { app_say("BANK READ ONLY",""); return; }
    if (slot>=N_USER) { app_say("CHOOSE USER SLOT",""); return; }
    if (bank.records[slot][0] && !confirmed(REPLACE)) return;
    if (!write_slot()) { app_say("SAVE FAILED",""); return; }
    dirty=0;
    page=MIXER;
    app_say("SCENE SAVED","");
}

/* Application MIDI controls remain independent of Studio Link. */
static void midi_controls(void) {
    uint32_t pkt;
    int changed=0, timing=0;
    for (int i=0;i<32 && plat_midi_in(&pkt,NULL);i++) {
        if (!midi_on || ((pkt>>8)&0xf0u)!=0xb0u) continue;
        unsigned cc=(pkt>>16)&127u, val=((pkt>>24)*100u+63u)/127u;
        if (cc<20 || cc>37 || val>100) continue;
        if (cc<29) scene.ch[cc-20].level=val;
        else { scene.ch[cc-29].depth=val; timing=1; }
        changed=1;
    }
    if (changed) { confirm=0; publish_scene(timing); }
}

static void draw_page(void) {
    char buf[12];
    cv_begin(240,136,SOL_BG);
    if (page==BANK) {
        unsigned factory=slot>=N_USER;
        cv_text(10,6,&FONT_B,factory?"FACTORY":"USER BANK",SOL_MINT);
        int x=cv_text(148,5,&FONT_B,sol_num(user_count(),buf+12),SOL_INK);
        cv_text(x+3,5,&FONT_B,"/ 32",SOL_DIM);
        for (unsigned i=0;i<32;i++) {
            int x=9+28*(i%8), y=36+24*(i/8);
            int focus=i==slot%32;
            cv_rect(x,y,25,21,focus?SOL_MINT:SOL_TILE);
            cv_text(x+5,y+3,&FONT_XS,sol_num(i+1,buf+12),focus?SOL_BG:
                    (factory || bank.records[i][0])?SOL_INK:SOL_DIM);
        }
        cv_blit(0,40);
        cv_begin(240,64,SOL_BG);
        cv_text(10,4,&FONT_B,factory?"READ ONLY":bank.records[slot][0]?"SAVED":"EMPTY",SOL_INK);
        cv_text(10,35,&FONT_XS,notice[0]?notice:factory?"SEL LOAD   HOME EXIT":"SEL LOAD   SAVE WRITE   HOME EXIT",SOL_MINT);
    } else {
        cv_text(10,5,&FONT_M,"GLOBAL",SOL_MINT);
        const char *names[]={"K1  AUTO RESTORE","K2  MIDI CC","GLO  STUDIO LINK"};
        unsigned vals[]={restore_on,midi_on,linked};
        for (int i=0;i<3;i++) {
            cv_text(10,48+i*34,&FONT_B,names[i],SOL_INK);
            cv_text(185,48+i*34,&FONT_B,vals[i]?"ON":"OFF",vals[i]?SOL_MINT:SOL_DIM);
        }
        cv_blit(0,40);
        cv_begin(240,64,SOL_BG);
        cv_text(10,35,&FONT_XS,notice[0]?notice:"SAVE K1 + K2   HOME EXIT",SOL_MINT);
    }
    cv_blit(0,176);
}
