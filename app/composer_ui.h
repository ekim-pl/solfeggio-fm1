/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static void nav_open(unsigned dest,unsigned keys);

static void composer_publish(void) {
    publish_mix(0,0);
    drum_publish();
    key_publish();
}
static void composer_enter(unsigned keys) {
    if (project.s.mode<PR_COMPOSER) {
        project.s.mode=PR_COMPOSER;
        project.s.muted=project.s.soloed=0;
    }
    if (sol_score_enable(&project)) score_publish();
    composing=1;
    page=COMPOSER_PAGE;
    key_mask=keys;
    evolve=confirm=0;
    notice[0]=0;
    composer_track=selected;
    composer_publish();
}
static void composer_beat(void) {
    if (project.s.mode==PR_SCORE) for (unsigned i=0;i<4;i++)
        if (score_data()->pattern[i].custom) { app_say("USE SEQ TO EDIT",""); return; }
    for (unsigned i=0;i<SOL_DRUMS;i++)
        for (unsigned j=0;j<SOL_STEPS;j++)
            if (rhythm.lane[i].beat[j].on) { app_say("USE SEQ TO EDIT",""); return; }
    for (unsigned i=0;i<3;i++) rhythm.lane[i].length=16;
    for (unsigned j=0;j<16;j++) {
        rhythm.lane[0].beat[j].on=j%4==0;
        rhythm.lane[1].beat[j].on=j%8==4;
        rhythm.lane[2].beat[j].on=j%2==0;
    }
    drum_publish();
    app_say("BEAT ADDED","");
}
static void composer_input(unsigned hit,unsigned keys,int preset,int select,int bpm,
                           int level,int second,int beat,int slot_delta) {
    if (hit&(1u<<B_PLAY)) play_toggle(0);
    if (hit&(1u<<B_GLO)) { linked=!linked; if (!linked) traffic_left=0; }
    if (hit&(1u<<B_ENV)) composer_beat();
    if (hit==(1u<<B_REC) && plat_buttons()==hit) score_rec();
    if (hit || select || preset || bpm || level || second || beat || slot_delta) redraw=1;
    composer_track=sol_limit((int)composer_track+select,0,SOL_TRACK_COUNT-1);
    unsigned t=composer_track,bit=1u<<t;
    project_slot=sol_limit((int)project_slot+slot_delta,0,PR_BANK-1);
    if (t<SOL_FIRST_DRUM) selected=t;
    else if (t<SOL_LIVE_TRACK) drum_lane=t-SOL_FIRST_DRUM;
    if (hit&(1u<<B_OCTDN)) project.s.muted^=bit;
    if (hit&(1u<<B_OCTUP)) project.s.soloed^=bit;
    if (hit&((1u<<B_OCTDN)|(1u<<B_OCTUP))) composer_publish();
    if (preset) {
        keyboard.timbre=sol_limit((int)keyboard.timbre+preset,0,SOL_TIMBRES-1);
        key_publish();
    }
    if (beat) {
        rhythm.intensity=sol_limit(rhythm.intensity+beat,0,100);
        drum_publish();
    }
    if (bpm) {
        timeline.bpm=sol_limit((int)timeline.bpm+bpm,30,240);
        publish_mix(0,0);
    }
    if (t<SOL_FIRST_DRUM && (level || second || (hit&(1u<<B_EDIT)))) {
        SolChannel *c=&scene.ch[t];
        if (hit&(1u<<B_EDIT)) {
            if (sol_mask()==bit) app_say("LAST TONE - USE MUTE","");
            else c->on^=1;
        }
        if (level>0) c->on=1;
        c->level=sol_limit(c->level+level,0,100);
        fx.pan[t]=sol_limit(fx.pan[t]+second,0,100);
        publish_scene(0);
    } else if (t==SOL_LIVE_TRACK && (level || second)) {
        key_level=sol_limit((int)key_level+level,0,100);
        key_sine=sol_limit((int)key_sine+second,0,100);
        key_publish();
    } else if (t>=SOL_FIRST_DRUM && t<SOL_LIVE_TRACK && (level || second)) {
        SolRhythmLane *l=&rhythm.lane[drum_lane];
        l->level=sol_limit(l->level+level,0,100);
        l->decay=sol_limit(l->decay+second,0,100);
        drum_publish();
    }
    key_scan(keys);
    if (hit&(1u<<B_FX)) { rack_bus=t; nav_open(RACK_PAGE,keys); }
    else if (hit&(1u<<B_LFO)) {
        if (project.s.mode==PR_SCORE) nav_open(SONG_PAGE,keys);
        else app_say("TAKE TOO LONG","");
    } else if (hit&(1u<<B_SEQ)) {
        if (t>=9 && t<15) { drum_view=STEP_VIEW; nav_open(DRUM_PAGE,keys); }
        else if (project.s.mode==PR_SCORE) nav_open(TONE_SEQ,keys);
        else app_say("TAKE TOO LONG","");
    }
    else if (hit&(1u<<B_ARP)) nav_open(LIVE_KEYS,keys);
    else if (hit==(1u<<B_SEL)) {
        if (t<SOL_FIRST_DRUM) { tuning_open=1; nav_open(MODES,keys); }
        else if (t<SOL_LIVE_TRACK) { drum_view=KIT_VIEW; nav_open(DRUM_PAGE,keys); }
        else nav_open(LIVE_KEYS,keys);
    } else if (hit==(1u<<B_SAVE) && plat_buttons()==hit) {
        if (playing) app_say("STOP TO SAVE","");
        else project_store(1);
    }
}

static void draw_composer(unsigned buttons) {
    unsigned t=composer_track,mask=sol_audible(&project.s);
    int tone=t<SOL_FIRST_DRUM,live=t==SOL_LIVE_TRACK;
    SolRhythmLane *l=&rhythm.lane[drum_lane];
    unsigned level=tone?scene.ch[t].level:live?key_level:l->level;
    unsigned second=tone?fx.pan[t]:live?key_sine:l->decay;
    char buf[16];
    sol_lights(buttons|(playing?LED_PLAY_GREEN:0),key_mask,0,0,1);
    cv_begin(240,136,SOL_BG);
    sol_title("COMPOSER",project_slot?"P2":"P1");
    if (project.s.mode==PR_SCORE)
        cv_text(102,4,&FONT_XS,overdub?"REC":letters[playing?score_pattern:score_data()->selected],overdub?sol_alert():SOL_MINT);
    sol_right(166,4,&FONT_XS,sol_num(timeline.bpm,buf+12),SOL_MINT);
    cv_text(170,4,&FONT_XS,"BPM",SOL_DIM);
    for (unsigned i=0;i<SOL_TRACK_COUNT;i++) {
        int x=8+(i%8)*28,y=27+(i/8)*28;
        int on=(mask>>i&1) && (i>=9 || scene.ch[i].on);
        uint16_t ink=t==i?SOL_BG:on?SOL_INK:SOL_DIM;
        cv_rect(x,y,26,24,t==i?SOL_MINT:SOL_TILE);
        const char *name=i==15?"KY":sol_num(i+1,buf+12);
        cv_text(x+(i<9?10:6),y+3,&FONT_XS,name,ink);
        if (project.s.muted>>i&1) cv_rect(x+3,y+20,9,3,sol_alert());
        if (project.s.soloed>>i&1) cv_rect(x+14,y+20,9,3,t==i?SOL_BG:SOL_MINT);
    }
    int x=cv_text(8,85,&FONT_B,tone?pitch_label(sol_pitch(&scene.ch[t],t,0),buf+12):
        live?"LIVE KEYS":drum_names[drum_lane],SOL_INK);
    if (tone) cv_text(x+4,86,&FONT_XS,"Hz",SOL_DIM);
    sol_right(232,86,&FONT_XS,(project.s.muted>>t&1)?"MUTE":(project.s.soloed>>t&1)?"SOLO":
        !(mask>>t&1)?"OUT":tone&&!scene.ch[t].on?"OFF":"ON",SOL_MINT);
    cv_text(8,109,&FONT_XS,"K1 LVL",SOL_DIM);
    sol_right(76,109,&FONT_XS,sol_num(level,buf+12),SOL_INK);
    cv_text(85,109,&FONT_XS,tone?"PAN":live?"SINE":"DECAY",SOL_DIM);
    sol_right(150,109,&FONT_XS,sol_num(second,buf+12),SOL_INK);
    cv_text(160,109,&FONT_XS,"BEAT",SOL_DIM);
    sol_right(232,109,&FONT_XS,sol_num(rhythm.intensity,buf+12),SOL_INK);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    unsigned head=drum_head[drum_lane];
    for (unsigned i=0;i<16;i++)
        cv_rect(8+14*i,0,12,7,playing && (head&15)==i?SOL_INK:
            score_drum_on(drum_lane,(head&48)+i)?SOL_MINT:SOL_TILE);
    cv_text(8,14,&FONT_XS,key_scales[key_scale_index()].label+4,SOL_MINT);
    cv_text(68,14,&FONT_XS,timbre_names[keyboard.timbre],SOL_INK);
    sol_right(232,14,&FONT_XS,"OCT- M   OCT+ S",SOL_DIM);
    sol_footer(overdub?"REC FINISH   PLAY STOP":"ENV BEAT    SEQ    REC    LFO SONG");
    sol_blit(0,176);
}
