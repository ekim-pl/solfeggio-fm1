/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static void mood_checkpoint(void) {
    undo_mood=mood;
    undo_auto=auto_mood;
}
static void mood_publish(void) {
    publish_mix(0,0);
    drum_publish();
    key_publish();
}
static void mood_generate(unsigned variant) {
    mood_checkpoint();
    undo_ready=1;
    gesture=0;
    last_evolve=plat_ms();
    sol_generate(&mood,variant);
    mood_publish();
    if (!playing) play_toggle(1);
    else cabin_requested=1;
}
static void mood_tick(void) {
    if (!playing) evolve=0;
    if (evolve && replace_mode==REC_OFF && !rec_hold && !parts &&
        plat_ms()-last_evolve>=30000u-250u*mood.macro[3]) mood_generate(1);
}
static void mood_input(unsigned btn,unsigned hit,unsigned down,int preset,int select,
                       int a,int b,int c,int d) {
    uint32_t now=plat_ms();
    if (hit) redraw=1;
    if (hit&(1u<<B_GLO)) {
        linked=!linked;
        if (!linked) traffic_left=0;
    }
    if (hit&(1u<<B_PLAY)) {
        play_toggle(1);
        if (!playing) evolve=rec_hold=0;
    }
    if (hit&(1u<<B_ARP)) { evolve=playing && !evolve; last_evolve=now; }
    if (hit&(1u<<B_REC)) { rec_hold=1; rec_start=now; }
    if (rec_hold && !(btn&(1u<<B_REC))) {
        rec_hold=0;
        mood_generate(playing && now-rec_start<700u);
    }
    if ((hit&(1u<<B_SAVE)) && undo_ready) {
        mood=undo_mood;
        auto_mood=undo_auto;
        undo_ready=gesture=evolve=0;
        mood_publish();
    }
    if (hit&(1u<<B_EDIT)) freeze_mode^=1;
    theme=sol_limit((int)theme+preset,0,2);
    if (freeze_mode) {
        focus_lane=sol_limit((int)focus_lane+select,0,SOL_MOOD_LANES-1);
        for (unsigned i=0;i<SOL_MOOD_LANES;i++) if (down&(1u<<i)) focus_lane=i;
        if (hit&(1u<<B_SEL)) {
            mood_checkpoint();
            undo_ready=1;
            gesture=0;
            if (focus_lane==MOOD_AUTO && !mood.lock[MOOD_AUTO]) auto_mood=mood;
            sol_mood_lock(&mood,focus_lane,(mood.lock[focus_lane]+1)%3);
            mood_publish();
        }
    } else view=sol_limit((int)view+select,0,4);
    int delta[]={a,b,c,d};
    for (unsigned j=0;j<4;j++) if (delta[j]) {
        unsigned value=sol_limit(mood.macro[j]+delta[j],0,100);
        if (value==mood.macro[j]) continue;
        if (gesture!=j+1 || now-last_change>400u) mood_checkpoint();
        gesture=j+1;
        undo_ready=1;
        last_change=now;
        mood.macro[j]=value;
        mood_publish();
    }
}

static void mood_graph(void) {
    if (pressure && playing) { cv_text(12,48,&FONT_B,"DSP PRIORITY",SOL_DIM); return; }
    if (view==0) {
        for (int i=0;i<112;i++) {
            int y=playing?sol_limit(53-(int)(wave[i]*330),27,82):53;
            cv_rect(8+2*i,y,2,3,SOL_MINT);
        }
    } else if (view==1) {
        for (int k=1;k<=14;k++) {
            float re=0,im=0;
            for (int i=0;i<112 && playing;i++) {
                float t=sol_frac(i*k*(1.f/112)),v=wave[i];
                re+=v*SOL_SINE(t);
                im+=v*SOL_SINE(sol_frac(t+.25f));
            }
            int h=sol_limit((int)((re*re+im*im)*32.f),1,54);
            cv_rect(10+16*(k-1),81-h,12,h,SOL_MINT);
        }
    } else if (view==2 || view==3) {
        float phase=playing?(plat_ms()%8000)*.000125f:0;
        for (int i=0;i<9;i++) {
            float t=i/9.f;
            int x=view==2?118+(int)(74*SOL_SINE(t)):15+26*i;
            int y=view==2?54+(int)(21*SOL_SINE(sol_frac(t+.25f))):48;
            for (int j=0;j<32;j++) {
                float u=j/32.f;
                float r=6+2*SOL_SINE(sol_frac(5*u+phase+t));
                cv_rect(x+(int)(r*SOL_SINE(u)),y+(int)(r*SOL_SINE(sol_frac(u+.25f))),2,2,
                        scene.ch[i].on?SOL_MINT:SOL_TILE);
            }
            if (view==3) {
                char hz[4]={bus_names[i][0],bus_names[i][1],bus_names[i][2],0};
                cv_text(x-8,67,&FONT_XS,hz,SOL_DIM);
            }
        }
    } else {
        for (unsigned i=0;i<SOL_DRUMS;i++) {
            unsigned base=drum_head[i]&~15u;
            for (unsigned j=0;j<16;j++)
                cv_rect(8+14*j,27+8*i,11,6,playing && base+j==drum_head[i]?SOL_INK:
                        rhythm.lane[i].beat[base+j].on?SOL_MINT:SOL_TILE);
        }
        cv_text(9,74,&FONT_XS,kit_names[rhythm.kit],SOL_DIM);
        cv_text(120,74,&FONT_XS,timbre_names[keyboard.timbre],SOL_DIM);
    }
}
static void draw_mood(unsigned buttons) {
    static const char *const labels[]={"MOOD","ENERGY","DENSITY","EVOLVE"};
    static const char *const lanes[]={"GLASS","ROOF","FIRE","WIND","THUNDER","VINYL","TAPE",
        "ROOM","SOL","ENV A","ENV B","RHYTHM","KEYS","AUTO"};
    static const char *const modes[]={"OPEN","HARD","ADAPTIVE"};
    static const char *const views[]={"MOOD   WAVE","MOOD   SPECTRUM","MOOD   ORGANIC","MOOD   TONES","MOOD   RHYTHM"};
    char buf[12];
    unsigned lit=0;
    cv_begin(240,136,SOL_BG);
    sol_title(freeze_mode?"MOOD   FREEZE":views[view],evolve?"EVOLVE":mood.proposal?
              mood.variant?"VARIANT":"NEW":"MANUAL");
    if (freeze_mode) {
        cv_text(9,30,&FONT_M,lanes[focus_lane],SOL_INK);
        cv_text(119,30,&FONT_B,modes[mood.lock[focus_lane]],SOL_MINT);
        for (unsigned j=0;j<SOL_MOOD_LANES;j++) {
            if (mood.lock[j]) lit|=1u<<j;
            cv_rect(9+j*16,60,12,12,mood.lock[j]==SOL_HARD?SOL_INK:mood.lock[j]?SOL_MINT:SOL_TILE);
        }
        cv_rect(9+focus_lane*16,76,12,3,SOL_MINT);
    } else mood_graph();
    for (int j=0;j<4;j++) {
        int x=8+57*j;
        cv_text(x,90,&FONT_XS,labels[j],SOL_DIM);
        char knob[]={'K',(char)('1'+j),0};
        cv_text(x,106,&FONT_XS,knob,SOL_MINT);
        sol_right(x+52,105,&FONT_B,sol_num(mood.macro[j],buf+12),SOL_INK);
        cv_rect(x,125,52,3,SOL_TILE);
        if (mood.macro[j]) cv_rect(x,125,(52*mood.macro[j]+99)/100,3,SOL_MINT);
    }
    plat_lights(buttons|(evolve<<B_ARP)|(rec_hold<<B_REC),freeze_mode?1u<<focus_lane:0,0,lit,1);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(8,0,&FONT_XS,freeze_mode?"KEYS 1-14  TRACK    SEL  LOCK":"SELECT  VIEW    PRESET  THEME",SOL_DIM);
    cv_text(8,18,&FONT_XS,"REC  GENERATE    ARP  EVOLVE",SOL_MINT);
    sol_footer(freeze_mode?
               undo_ready?"EDIT  BACK    SAVE  UNDO    LFO  PROJECT":"EDIT  BACK    LFO  PROJECT":
               undo_ready?"EDIT  FREEZE   SAVE  UNDO   LFO  PROJECT":"EDIT  FREEZE    LFO  PROJECT");
    sol_blit(0,176);
}
