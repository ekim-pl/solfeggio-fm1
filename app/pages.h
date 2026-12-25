/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
enum { MIXER, BANK, GLOBAL, MODES, METERS, RUN_METERS, FX_METERS, DEVICE_INFO, SESSION, SPACE, TEXTURE, CABIN,
#ifdef SOL_AUTOMATION
       TIMELINE, SOUNDSCAPE, LIVE_KEYS, DRUM_PAGE, RACK_PAGE, MOOD_PAGE, PROJECT_PAGE,
#endif
       PAGE_COUNT };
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
    if (page==CABIN) { app_say("CABIN SETTINGS IN RAM",""); return; }
    if (playing) { app_say("STOP TO SAVE",""); return; }
    if (page==GLOBAL) {
        if (prefs_locked) { app_say("PREFS READ ONLY",""); return; }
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
#ifndef SOL_AUTOMATION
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

#endif
static void draw_cabin(void) {
    static const char *const names[2][4]={
        {"K1  WINDOW RAIN","K2  ROOF RAIN","K3  FIREPLACE","K4  SOLFEGGIO"},
        {"K1  WIND","K2  THUNDER","K3  VINYL","K4  TAPE"}
    };
    char buf[12];
    cv_begin(240,136,SOL_BG);
    cv_text(10,4,&FONT_M,"COZY CABIN",SOL_MINT);
    cv_text(153,9,&FONT_B,cabin_bank?"SELECT 2/2":"SELECT 1/2",SOL_INK);
    unsigned tones=playing && !cabin_requested ? 100 : cabin_tone_level;
    for (unsigned i=0;i<4;i++) {
        unsigned value=cabin_bank ? cabin_config.levels[SOL_CABIN_WIND+i] :
                       i==3 ? tones : cabin_config.levels[i];
        int y=32+26*i;
        cv_text(10,y,&FONT_B,names[cabin_bank][i],SOL_INK);
        int x=cv_text(194,y,&FONT_B,sol_num(value,buf+12),SOL_INK);
        cv_text(x+2,y,&FONT_XS,"%",SOL_DIM);
        cv_rect(10,y+19,220,3,SOL_TILE);
        if (value) cv_rect(10,y+19,220*value/100,3,SOL_MINT);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(10,5,&FONT_B,"ALGO  ROOM",SOL_MINT);
    int end=cv_text(194,5,&FONT_B,sol_num(cabin_config.levels[SOL_CABIN_ROOM],buf+12),SOL_INK);
    cv_text(end+2,5,&FONT_XS,"%",SOL_DIM);
    cv_text(10,33,&FONT_XS,notice[0]?notice:"SEL MIX   SEQ EDIT   PLAY / STOP   RAM",SOL_DIM);
    sol_blit(0,176);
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
        sol_blit(0,40);
        cv_begin(240,64,SOL_BG);
        if (factory) {
            unsigned index=slot-N_USER;
            if (index==N_FACTORY-1) cv_text(10,4,&FONT_B,"LOAD TEST   9 LAYERS",SOL_INK);
            else {
                int x=cv_text(10,4,&FONT_B,profile_names[index/9],SOL_INK);
                x=cv_text(x+10,4,&FONT_B,sol_num(sol_hz[index%9],buf+12),SOL_MINT);
                cv_text(x+4,4,&FONT_B,"Hz",SOL_DIM);
            }
        } else cv_text(10,4,&FONT_B,bank.records[slot][0]?"SAVED":"EMPTY",SOL_INK);
        cv_text(10,35,&FONT_XS,notice[0]?notice:factory?"READ ONLY   SEL LOAD   HOME EXIT":"SEL LOAD   SAVE WRITE   HOME EXIT",SOL_MINT);
    } else {
        cv_text(10,5,&FONT_M,"GLOBAL",SOL_MINT);
        const char *names[]={"K1  AUTO RESTORE","K2  MIDI","GLO  STUDIO LINK","K3  BIG SCREEN"};
        unsigned vals[]={restore_on,midi_on,linked,screen_status};
#ifdef SOL_NO_SCREEN
        const int rows=3;
#else
        const int rows=4;
#endif
        for (int i=0;i<rows;i++) {
            const char *value=!vals[i]?"OFF":i!=3?"ON":screen_status==SCREEN_LIVE?"LIVE":"READY";
            cv_text(10,34+i*25,&FONT_B,names[i],SOL_INK);
#ifdef SOL_AUTOMATION
            if (i==3 && vals[i]) value=control?"CONTROL":"VIEW";
#endif
            cv_text(176,34+i*25,&FONT_B,value,vals[i]?SOL_MINT:SOL_DIM);
        }
        sol_blit(0,40);
        cv_begin(240,64,SOL_BG);
#ifdef SOL_AUTOMATION
        cv_text(10,9,&FONT_XS,learn?"MOVE CC TO LEARN":clock_send?"SEL LEARN  K4 CLOCK OUT":"SEL LEARN  K4 CLOCK IN",SOL_MINT);
#endif
        cv_text(10,35,&FONT_XS,notice[0]?notice:
#ifdef SOL_AUTOMATION
            screen_status?(display_allowed?"ALGO  DASH ON":"ALGO  DASH OFF"):
#endif
            "SAVE K1+K2",SOL_MINT);
    }
    sol_blit(0,176);
}

static void edit_space(int k1,int k2,int k3,int k4,int algo) {
    if (page==SPACE) {
        fx.delay=clamp(fx.delay+k1,0,100);
        fx.feedback=clamp(fx.feedback+k2,0,100);
        fx.reverb=clamp(fx.reverb+k3,0,100);
        fx.decay=clamp(fx.decay+k4,0,100);
    } else if (page==TEXTURE) {
        fx.pan[selected]=clamp(fx.pan[selected]+k1,0,100);
        fx.motion=clamp(fx.motion+k2,0,100);
        fx.speed=clamp(fx.speed+k3,0,100);
        fx.noise=clamp(fx.noise+k4,0,100);
        fx.color=clamp(fx.color+algo,0,100);
    } else {
        if (playing) { app_say("STOP TO SET TIMER",""); return; }
        fx.session=clamp(fx.session+k1,0,5);
        fx.fade=clamp(fx.fade+k2,0,30);
    }
    publish_scene(0);
}

static void draw_space(void) {
    char buf[12];
    const char *names[3][4]={{"MINUTES","FADE S","LEFT S","LOOP S"},
        {"DELAY","FEEDBACK","REVERB","DECAY"},{"PAN","MOTION","SPEED","NOISE"}};
    unsigned vals[3][4]={{sol_minutes[fx.session],fx.fade,remaining,sol_seconds[scene.duration]},
        {fx.delay,fx.feedback,fx.reverb,fx.decay},{fx.pan[selected],fx.motion,fx.speed,fx.noise}};
    unsigned row=page-SESSION;
    cv_begin(240,136,SOL_BG);
    cv_text(10,4,&FONT_M,page==SESSION?"SESSION":page==SPACE?"SPACE":"TEXTURE",SOL_MINT);
    if (page==TEXTURE) {
        int x=cv_text(160,8,&FONT_B,sol_num(sol_hz[selected],buf+12),SOL_INK);
        cv_text(x+4,8,&FONT_B,"Hz",SOL_DIM);
    }
    for (int i=0;i<4;i++) {
        int x=9+i%2*114, y=40+i/2*48;
        cv_rect(x,y,108,44,SOL_TILE);
        cv_text(x+6,y+2,&FONT_XS,names[row][i],SOL_DIM);
        cv_text(x+6,y+15,&FONT_M,(page==SESSION && !i && !fx.session)?
                "OFF":sol_num(vals[row][i],buf+12),SOL_INK);
        if (page!=SESSION) cv_rect(x+4,y+41,vals[row][i],2,SOL_MINT);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    if (page==TEXTURE) {
        cv_text(10,8,&FONT_B,"ALGO   COLOR",SOL_DIM);
        cv_text(146,8,&FONT_B,sol_num(fx.color,buf+12),SOL_MINT);
    } else cv_text(10,8,&FONT_B,page==SPACE?"K1 - K4    SPACE":"K1 TIMER    K2 FADE",SOL_DIM);
    cv_text(10,36,&FONT_XS,notice[0]?notice:"HOME MIXER   PRESET BANK",SOL_MINT);
    sol_blit(0,176);
}

static void edit_profile(int mode,int motion,int speed,int seed) {
    unsigned old=fx.profile;
    fx.profile=SOL_CLASSIC+8*clamp((int)(old>>3)+mode,0,3);
    if (old!=fx.profile && fx.profile>=SOL_EVOLVE && !fx.motion) fx.motion=45;
    fx.motion=clamp(fx.motion+motion,0,100);
    fx.speed=clamp(fx.speed+speed,0,100);
    SolChannel *c=&scene.ch[selected];
    c->seed=clamp(c->seed+seed,1,9999);
    publish_scene(old!=fx.profile || seed);
}

static void draw_profile(void) {
    static const char *const info[]={"ORIGINAL MOTION","FIXED PITCH AND PAN",
        "SMOOTH PAN AND LEVEL","SEEDED PAN AND LEVEL"};
    char buf[12];
    unsigned mode=fx.profile>>3;
    cv_begin(240,136,SOL_BG);
    cv_text(10,5,&FONT_B,"K1   MODE",SOL_DIM);
    int end=cv_text(157,5,&FONT_B,sol_num(sol_hz[selected],buf+12),SOL_INK);
    cv_text(end+4,5,&FONT_B,"Hz",SOL_DIM);
    for (unsigned i=0;i<4;i++) {
        int x=10+(i%2)*112, y=31+36*(i/2);
        cv_rect(x,y,106,31,mode==i?SOL_MINT:SOL_TILE);
        cv_text(x+9,y+3,&FONT_M,profile_names[i],mode==i?SOL_BG:SOL_INK);
    }
    cv_text(10,109,&FONT_B,info[mode],SOL_INK);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    const char *const labels[]={"K2 MOTION","K3 SPEED","K4 SEED"};
    unsigned values[]={fx.motion,fx.speed,scene.ch[selected].seed};
    for (int i=0;i<3;i++) {
        cv_text(10+76*i,2,&FONT_XS,labels[i],SOL_DIM);
        cv_text(10+76*i,19,&FONT_M,sol_num(values[i],buf+12),
                mode==1 && i<2 ? SOL_DIM : SOL_MINT);
    }
    cv_text(10,46,&FONT_XS,notice[0]?notice:"SELECT LAYER     HOME MIXER",SOL_DIM);
    sol_blit(0,176);
}

static void draw_meters(void) {
    plat_usb_audio_stats_t usb;
    plat_usb_audio_stats(&usb);
    char buf[12];
    const char *const names[]={"PEAK US","BLOCKS >= 4640 US","CPU %","XRUNS","USB IN UNDERRUN","USB OUT UNDERRUN"};
    const unsigned values[]={peak_us(peak_ticks),over_budget,
                             plat_cpu_pct(),plat_xruns(),usb.in_underruns,usb.out_underruns};
    cv_begin(240,136,SOL_BG);
    cv_text(10,5,&FONT_B,"AUDIO MONITOR",SOL_MINT);
    for (int i=0;i<6;i++) {
        int y=24+18*i;
        cv_text(10,y,&FONT_B,names[i],SOL_DIM);
        cv_text(149,y,&FONT_B,sol_num(values[i],buf+12),SOL_INK);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(10,4,&FONT_XS,"PEAK + BLOCKS SINCE PLAY",SOL_DIM);
    cv_text(10,22,&FONT_XS,"XRUNS + USB SINCE BOOT",SOL_DIM);
    cv_text(10,41,&FONT_XS,notice[0]?notice:"SELECT RUN / FX     SEQ INFO",SOL_MINT);
    sol_blit(0,176);
}

static char *sol_hex(uint32_t value,unsigned digits,char *buf) {
    buf[digits]=0;
    while (digits) {
        buf[--digits]="0123456789ABCDEF"[value&15];
        value>>=4;
    }
    return buf;
}

static void draw_info(void) {
    char buf[12];
    cv_begin(240,136,SOL_BG);
    cv_text(10,5,&FONT_B,"DEVICE INFO",SOL_MINT);
    cv_text(130,5,&FONT_B,APP_VERSION,SOL_MINT);
    cv_text(10,30,&FONT_B,"PRODUCT",SOL_DIM);
#ifdef PLAT_HOST
    cv_text(95,30,&FONT_B,"SIMULATOR",SOL_INK);
#else
    cv_text(95,30,&FONT_B,FELUCCA_ID,SOL_INK);
#endif
    cv_text(10,54,&FONT_B,"BUILD",SOL_DIM);
    cv_text(95,54,&FONT_B,sol_hex(FM1B_BUILD,8,buf),SOL_INK);
    cv_text(10,78,&FONT_B,"JEDEC",SOL_DIM);
#ifdef PLAT_HOST
    cv_text(95,78,&FONT_B,"HOST",SOL_INK);
#else
    cv_text(95,78,&FONT_B,sol_hex(sol_jedec,6,buf),SOL_INK);
#endif
    cv_text(10,102,&FONT_B,"BLOCKS",SOL_DIM);
    cv_text(95,102,&FONT_B,sol_num(active_blocks,buf+12),SOL_INK);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(10,4,&FONT_XS,bank_locked?"BANK READ ONLY":"BANK UNLOCKED",SOL_DIM);
    cv_text(10,22,&FONT_XS,prefs_locked?"PREFS READ ONLY":"PREFS UNLOCKED",SOL_DIM);
    cv_text(10,41,&FONT_XS,notice[0]?notice:"SEQ / HOME MIXER",SOL_MINT);
    sol_blit(0,176);
}

static void draw_run(void) {
    SolErrors e=run_errors();
    char buf[12];
    const char *const labels[]={"BLOCKS","9 LAYERS","ALL FX","USB CAPTURE","LINK ON","V2 RECENT"};
    const uint32_t values[]={active_blocks,run_stats.nine,run_stats.all_fx,
                             run_stats.capture,run_stats.link,run_stats.traffic};
    cv_begin(240,136,SOL_BG);
    cv_text(10,4,&FONT_B,"LAST PLAY",SOL_MINT);
    int x=cv_text(146,4,&FONT_B,sol_num(run_stats.frames/44100u,buf+12),SOL_INK);
    cv_text(x+4,4,&FONT_B,"S",SOL_DIM);
    for (unsigned i=0;i<6;i++) {
        cv_text(10,24+18*i,&FONT_B,labels[i],SOL_DIM);
        cv_text(146,24+18*i,&FONT_B,sol_num(values[i],buf+12),SOL_INK);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(10,3,&FONT_XS,"XRUNS",SOL_DIM);
    cv_text(84,3,&FONT_XS,"USB IN ERR",SOL_DIM);
    cv_text(158,3,&FONT_XS,"USB OUT ERR",SOL_DIM);
    const uint32_t errors[]={e.xruns,e.in_errors,e.out_errors};
    for (unsigned i=0;i<3;i++)
        cv_text(10+74*i,19,&FONT_B,sol_num(errors[i],buf+12),errors[i]?RGB(255,168,108):SOL_INK);
    cv_text(10,42,&FONT_XS,notice[0]?notice:run_stats.saturated?"FRAME LIMIT":"SELECT MONITOR / FX    SEQ INFO",SOL_MINT);
    sol_blit(0,176);
}

static void draw_fx_peaks(void) {
    const char *const labels[]={"DRY","N","D","N + D","R","N + R","D + R","N + D + R"};
    char buf[12];
    cv_begin(240,136,SOL_BG);
    cv_text(10,4,&FONT_B,"FX PEAKS",SOL_MINT);
    cv_text(183,4,&FONT_XS,"US",SOL_DIM);
    for (unsigned i=0;i<8;i++) {
        int y=25+(i%4)*26, x=8+(i/4)*114;
        uint32_t ticks=run_stats.peak[i];
        cv_rect(x,y,110,24,SOL_TILE);
        cv_text(x+4,y+5,&FONT_XS,labels[i],SOL_DIM);
        cv_text(x+61,y+5,&FONT_XS,ticks?sol_num(peak_us(ticks),buf+12):"--",
                ticks>=4640u*PLAT_TICKS_PER_US?RGB(255,168,108):SOL_INK);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(10,3,&FONT_XS,"N NOISE    D DELAY    R REVERB",SOL_DIM);
    cv_text(10,21,&FONT_XS,"PEAK SINCE PLAY    LIMIT 4640 US",SOL_DIM);
    cv_text(10,42,&FONT_XS,notice[0]?notice:"SELECT BACK    SEQ INFO",SOL_MINT);
    sol_blit(0,176);
}
