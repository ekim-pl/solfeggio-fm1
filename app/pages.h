/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
enum { MIXER, BANK, GLOBAL, MODES, METERS, RUN_METERS, FX_METERS, DEVICE_INFO, SESSION, SPACE, TEXTURE, CABIN,
#ifdef SOL_AUTOMATION
       TIMELINE, SOUNDSCAPE, LIVE_KEYS, DRUM_PAGE, RACK_PAGE, MOOD_PAGE, PROJECT_PAGE, HOME_PAGE, SETTINGS_PAGE, BT_PAGE, COMPOSER_PAGE, TONE_SEQ, SONG_PAGE,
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
        save_prefs(0);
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
/* Every body uses two canvas strips (136 + 64). Keep the action hint
 * at the same baseline, with notices taking precedence over shortcuts. */
#ifdef SOL_LINK_TRIAL
/* bench/link.c deliberately leaves graphics calls unresolved. */
typedef int felucca_font_t;
int text_w(const int *,const char *);
#endif
static void sol_right(int right,int y,const felucca_font_t *font,const char *label,uint16_t ink) {
    cv_text(right-text_w(font,label),y,font,label,ink);
}

static void sol_title(const char *title,const char *detail) {
    cv_text(8,3,&FONT_B,title,SOL_INK);
    sol_right(232,4,&FONT_XS,detail,SOL_MINT);
    cv_rect(8,24,224,1,SOL_TILE);
    cv_rect(8,24,22,1,SOL_MINT);
}

static void sol_footer(const char *hint) {
    cv_rect(0,40,240,24,notice[0]?SOL_MINT:SOL_TILE);
    cv_rect(0,40,3,24,SOL_MINT);
    cv_text(8,44,&FONT_XS,notice[0]?notice:hint,notice[0]?SOL_BG:SOL_INK);
}

static void sol_level_row(int y,const char *knob,const char *label,unsigned value) {
    char buf[12];
    cv_rect(8,y,32,17,SOL_TILE);
    cv_text(24-text_w(&FONT_XS,knob)/2,y+1,&FONT_XS,knob,SOL_MINT);
    cv_text(47,y,&FONT_B,label,SOL_INK);
    sol_right(217,y,&FONT_B,sol_num(value,buf+12),value?SOL_INK:SOL_DIM);
    sol_right(232,y+1,&FONT_XS,"%",SOL_DIM);
    cv_rect(8,y+20,224,3,SOL_TILE);
    if (value) cv_rect(8,y+20,224*value/100,3,SOL_MINT);
}

static void draw_cabin(void) {
    static const char *const names[2][4]={
        {"WINDOW RAIN","ROOF RAIN","FIREPLACE","SOLFEGGIO"},
        {"WIND","THUNDER","VINYL","TAPE"}
    };
    static const char *const knobs[]={"K1","K2","K3","K4"};
    cv_begin(240,136,SOL_BG);
    sol_title("COZY CABIN",cabin_bank?"SELECT   2 / 2":"SELECT   1 / 2");
    unsigned tones=playing && !cabin_requested ? 100 : cabin_tone_level;
    for (unsigned i=0;i<4;i++) {
        unsigned value=cabin_bank ? cabin_config.levels[SOL_CABIN_WIND+i] :
                       i==3 ? tones : cabin_config.levels[i];
        sol_level_row(30+27*i,knobs[i],names[cabin_bank][i],value);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    sol_level_row(2,"ALGO","ROOM",cabin_config.levels[SOL_CABIN_ROOM]);
    sol_footer("SEL  MIX A/B     SEQ  AUTOMATION     RAM");
    sol_blit(0,176);
}

static void draw_page(void) {
    char buf[12];
    cv_begin(240,136,SOL_BG);
    if (page==BANK) {
        unsigned factory=slot>=N_USER;
        sol_title(factory?"FACTORY":"USER BANK",factory?"READ ONLY":"32 SLOTS");
        for (unsigned i=0;i<32;i++) {
            int x=9+28*(i%8), y=31+26*(i/8);
            int focus=i==slot%32;
            unsigned occupied=factory || bank.records[i][0];
            cv_rect(x,y,26,23,focus?SOL_MINT:SOL_TILE);
            const char *n=sol_num(i+1,buf+12);
            cv_text(x+13-text_w(&FONT_B,n)/2,y+3,&FONT_B,n,focus?SOL_BG:
                    occupied?SOL_INK:SOL_DIM);
            if (!factory && occupied) cv_rect(x+8,y+20,10,2,focus?SOL_BG:SOL_MINT);
        }
        sol_blit(0,40);
        cv_begin(240,64,SOL_BG);
        int x=cv_text(8,9,&FONT_B,factory?"F":"U",SOL_MINT);
        x=cv_text(x,9,&FONT_B,sol_num(1+slot%32,buf+12),SOL_MINT)+12;
        if (factory) {
            unsigned index=slot-N_USER;
            if (index==N_FACTORY-1) cv_text(x,9,&FONT_B,"LOAD TEST   9 LAYERS",SOL_INK);
            else {
                x=cv_text(x,9,&FONT_B,profile_names[index/9],SOL_INK);
                x=cv_text(x+10,9,&FONT_B,sol_num(sol_hz[index%9],buf+12),SOL_MINT);
                cv_text(x+4,9,&FONT_B,"Hz",SOL_DIM);
            }
        } else {
            cv_text(x,9,&FONT_B,bank.records[slot][0]?"SAVED":"EMPTY",SOL_INK);
            x=cv_text(147,10,&FONT_XS,sol_num(user_count(),buf+12),SOL_MINT);
            cv_text(x+3,10,&FONT_XS,"/ 32 USED",SOL_DIM);
        }
        sol_footer(factory?"PRESET  BROWSE     SEL  LOAD":"PRESET  BROWSE    SEL  LOAD    SAVE  WRITE");
    } else {
        sol_title("GLOBAL",linked?"GLO   LINK ON":"GLO   LINK OFF");
        const char *names[]={"K1","K2","K3","K4","ALGO"};
        const char *labels[]={"AUTO RESTORE","MIDI","BIG SCREEN","CLOCK","DASH"};
        const char *off="OFF";
        const char *vals[]={restore_on?"ON":off,midi_on?"ON":off,0,0,0};
#ifndef SOL_NO_SCREEN
        if (screen_status) vals[2]=screen_status==SCREEN_LIVE?"LIVE":"READY";
        else vals[2]=off;
#endif
#ifdef SOL_AUTOMATION
        if (screen_status) vals[2]=control?"CONTROL":"VIEW";
        vals[3]=clock_send?"OUT":"IN";
        vals[4]=screen_status?(display_allowed?"ON":off):"NEEDS VIEW";
#endif
        for (int i=0;i<5;i++) if (vals[i]) {
            int y=30+21*i;
            cv_rect(8,y,32,17,SOL_TILE);
            cv_text(24-text_w(&FONT_XS,names[i])/2,y+1,&FONT_XS,names[i],SOL_MINT);
            cv_text(47,y+1,&FONT_XS,labels[i],SOL_INK);
            int dim=(i==4 && !screen_status) || vals[i]==off;
            sol_right(232,y,&FONT_B,vals[i],dim?SOL_DIM:SOL_MINT);
        }
        sol_blit(0,40);
        cv_begin(240,64,SOL_BG);
#ifdef SOL_AUTOMATION
        cv_text(8,10,&FONT_XS,learn?"MOVE CC TO LEARN":midi_on?"SEL  LEARN":"ENABLE MIDI TO LEARN",SOL_DIM);
#endif
        sol_footer("SAVE  K1 + K2     HOME  BACK");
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
    static const char *const names[3][4]={{"K1  MINUTES","K2  FADE SEC","LEFT SEC","LOOP SEC"},
        {"K1  DELAY","K2  FEEDBACK","K3  REVERB","K4  DECAY"},
        {"K1  PAN","K2  MOTION","K3  SPEED","K4  NOISE"}};
    unsigned vals[3][4]={{sol_minutes[fx.session],fx.fade,remaining,sol_seconds[scene.duration]},
        {fx.delay,fx.feedback,fx.reverb,fx.decay},{fx.pan[selected],fx.motion,fx.speed,fx.noise}};
    unsigned row=page-SESSION;
    cv_begin(240,136,SOL_BG);
    sol_title(page==SESSION?"SESSION":page==SPACE?"SPACE":"TEXTURE",
              page==SESSION?(playing?"PLAYING":"TIMER"):page==SPACE?"EFFECTS":"SELECT   LAYER");
    for (int i=0;i<4;i++) {
        int x=8+i%2*114, y=30+i/2*54;
        cv_rect(x,y,110,50,SOL_TILE);
        cv_text(x+7,y+3,&FONT_XS,names[row][i],SOL_DIM);
        cv_text(x+7,y+18,&FONT_M,(page==SESSION && !i && !fx.session)?
                "OFF":sol_num(vals[row][i],buf+12),page==SESSION && i>1?SOL_DIM:SOL_INK);
        if (page!=SESSION && vals[row][i]) cv_rect(x+5,y+46,vals[row][i],2,SOL_MINT);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    if (page==TEXTURE) {
        int x=cv_text(8,10,&FONT_B,sol_num(sol_hz[selected],buf+12),SOL_MINT);
        cv_text(x+4,10,&FONT_B,"Hz",SOL_DIM);
        cv_text(100,10,&FONT_XS,"ALGO   COLOR",SOL_DIM);
        sol_right(232,9,&FONT_B,sol_num(fx.color,buf+12),SOL_INK);
    } else cv_text(8,10,&FONT_XS,page==SPACE?"K1 + K2   DELAY       K3 + K4   REVERB":
                   playing?"STOP TO EDIT THE TIMER":"FADE APPLIES AT START AND END",SOL_DIM);
    sol_footer(page==SESSION?"ENV  COZY CABIN      HOME  BACK":"PRESET  BANK      HOME  BACK");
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
    sol_title("MOTION","K1   PROFILE");
    for (unsigned i=0;i<4;i++) {
        int x=8+(i%2)*114, y=30+36*(i/2);
        cv_rect(x,y,110,32,mode==i?SOL_MINT:SOL_TILE);
        cv_text(x+55-text_w(&FONT_B,profile_names[i])/2,y+8,&FONT_B,profile_names[i],
                mode==i?SOL_BG:SOL_INK);
    }
    cv_text(8,108,&FONT_XS,info[mode],SOL_DIM);
    int end=cv_text(174,107,&FONT_B,sol_num(sol_hz[selected],buf+12),SOL_INK);
    cv_text(end+4,108,&FONT_XS,"Hz",SOL_DIM);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    const char *const labels[]={"K2 MOTION","K3 SPEED","K4 SEED"};
    unsigned values[]={fx.motion,fx.speed,scene.ch[selected].seed};
    for (int i=0;i<3;i++) {
        cv_text(8+76*i,0,&FONT_XS,labels[i],SOL_DIM);
        cv_text(8+76*i,16,&FONT_B,sol_num(values[i],buf+12),
                mode==1 && i<2 ? SOL_DIM : SOL_MINT);
    }
    sol_footer("SEL  TUNING      HOME  BACK");
    sol_blit(0,176);
}

static uint16_t sol_alert(void) {
#ifdef SOL_AUTOMATION
    if (theme==1) return RGB(168,45,20);
#endif
    return RGB(255,168,108);
}

static void sol_stat(int y,const char *label,const char *value,unsigned warn) {
    cv_text(8,y,&FONT_XS,label,SOL_DIM);
    sol_right(232,y,&FONT_B,value,warn?sol_alert():SOL_INK);
}

static void draw_meters(void) {
    plat_usb_audio_stats_t usb;
    plat_usb_audio_stats(&usb);
    char buf[12];
    static const char *const names[]={"PEAK US","BLOCKS >= 4640 US","CPU %","XRUNS","USB IN UNDERRUN","USB OUT UNDERRUN"};
    const unsigned values[]={peak_us(peak_ticks),over_budget,
                             plat_cpu_pct(),plat_xruns(),usb.in_underruns,usb.out_underruns};
    cv_begin(240,136,SOL_BG);
    sol_title("AUDIO MONITOR","1 / 3");
    for (int i=0;i<6;i++) {
        unsigned warn=i==0?values[i]>=4640:i!=2 && values[i];
        sol_stat(27+18*i,names[i],sol_num(values[i],buf+12),warn);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(8,1,&FONT_XS,"PEAK + BLOCKS SINCE PLAY",SOL_DIM);
    cv_text(8,18,&FONT_XS,"XRUNS + USB SINCE BOOT",SOL_DIM);
    sol_footer("SELECT  RUN / FX     SEQ  DEVICE INFO");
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
    sol_title("DEVICE INFO",APP_VERSION);
#ifdef PLAT_HOST
    sol_stat(33,"PRODUCT","SIMULATOR",0);
    sol_stat(85,"JEDEC","HOST",0);
#else
    sol_stat(33,"PRODUCT",FELUCCA_ID,0);
    sol_stat(85,"JEDEC",sol_hex(sol_jedec,6,buf),0);
#endif
    sol_stat(59,"BUILD",sol_hex(FM1B_BUILD,8,buf),0);
    sol_stat(111,"BLOCKS",sol_num(active_blocks,buf+12),0);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(8,10,&FONT_XS,bank_locked?"BANK READ ONLY":"BANK UNLOCKED",bank_locked?sol_alert():SOL_DIM);
    sol_right(232,10,&FONT_XS,prefs_locked?"PREFS READ ONLY":"PREFS UNLOCKED",prefs_locked?sol_alert():SOL_DIM);
    sol_footer("HOME  BACK");
    sol_blit(0,176);
}

static void draw_run(void) {
    SolErrors e=run_errors();
    char buf[12];
    static const char *const labels[]={"BLOCKS","9 LAYERS","ALL FX","USB CAPTURE","LINK ON","V2 RECENT"};
    const uint32_t values[]={active_blocks,run_stats.nine,run_stats.all_fx,
                             run_stats.capture,run_stats.link,run_stats.traffic};
    cv_begin(240,136,SOL_BG);
    sol_title("LAST PLAY","2 / 3");
    sol_right(155,4,&FONT_XS,sol_num(run_stats.frames/44100u,buf+12),SOL_INK);
    cv_text(159,4,&FONT_XS,"SEC",SOL_DIM);
    for (unsigned i=0;i<6;i++) sol_stat(27+18*i,labels[i],sol_num(values[i],buf+12),0);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(8,0,&FONT_XS,"XRUNS",SOL_DIM);
    cv_text(84,0,&FONT_XS,"USB IN ERR",SOL_DIM);
    cv_text(160,0,&FONT_XS,"USB OUT ERR",SOL_DIM);
    const uint32_t errors[]={e.xruns,e.in_errors,e.out_errors};
    for (unsigned i=0;i<3;i++)
        cv_text(8+76*i,17,&FONT_XS,sol_num(errors[i],buf+12),errors[i]?sol_alert():SOL_INK);
    sol_footer(run_stats.saturated?"FRAME LIMIT":"SELECT  MONITOR / FX    SEQ  INFO");
    sol_blit(0,176);
}

static void draw_fx_peaks(void) {
    static const char *const labels[]={"DRY","N","D","N+D","R","N+R","D+R","N+D+R"};
    char buf[12];
    cv_begin(240,136,SOL_BG);
    sol_title("FX PEAKS   US","3 / 3");
    for (unsigned i=0;i<8;i++) {
        int y=30+(i%4)*27, x=8+(i/4)*114;
        uint32_t ticks=run_stats.peak[i];
        cv_rect(x,y,110,24,SOL_TILE);
        cv_text(x+5,y+4,&FONT_XS,labels[i],SOL_DIM);
        sol_right(x+105,y+4,&FONT_XS,ticks?sol_num(peak_us(ticks),buf+12):"--",
                  ticks>=4640u*PLAT_TICKS_PER_US?sol_alert():SOL_INK);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(8,1,&FONT_XS,"N  NOISE    D  DELAY    R  REVERB",SOL_DIM);
    cv_text(8,18,&FONT_XS,"PEAK SINCE PLAY    LIMIT 4640 US",SOL_DIM);
    sol_footer("SELECT  BACK     SEQ  DEVICE INFO");
    sol_blit(0,176);
}
