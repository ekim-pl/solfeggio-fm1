/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static const char *const drum_names[]={"KICK","SNARE","HAT","CLAP","TOM","BELL"};
static const char *const kit_names[]={"CLASSIC","LO-FI","ORGANIC"};
static const char *const directions[]={"FWD","REV","PING","RND"};

static void drum_input(unsigned hit,unsigned down,int preset,int tempo,int select,
                       int a,int b,int c,int d) {
    if (down || hit) redraw=1;
    if (hit&(1u<<B_HOME)) { page=MIXER; return; }
    if (hit&(1u<<B_PLAY)) play_toggle(3);
    if (hit&(1u<<B_SAVE)) app_say("RHYTHM IN RAM","");
    if (hit&(1u<<B_GLO)) {
        linked=!linked;
        if (!linked) traffic_left=0;
    }
    if (hit&(1u<<B_SEQ)) drum_view=drum_view>=STEP_VIEW?KIT_VIEW:STEP_VIEW;
    if (hit&(1u<<B_EDIT)) {
        if (drum_view>=STEP_VIEW) drum_view=drum_view==STEP_VIEW?LOCK_VIEW:STEP_VIEW;
        else drum_view=(drum_view+1)%3;
    }
    if (tempo) {
        timeline.bpm=sol_limit((int)timeline.bpm+tempo,30,240);
        publish_mix(0,0);
    }
    unsigned grid=drum_view>=STEP_VIEW;
    drum_lane=sol_limit((int)drum_lane+(grid?preset:select),0,SOL_DRUMS-1);
    if (!grid) {
        rhythm.kit=sol_limit(rhythm.kit+preset,0,SOL_ORGANIC);
        for (unsigned i=0;i<SOL_DRUMS;i++) if (down&(1u<<i)) {
            drum_lane=i;
            if (playing) pad_press[i]++;
        }
    }
    SolRhythmLane *l=&rhythm.lane[drum_lane];
    if (grid) {
        drum_cursor=sol_limit((int)drum_cursor+select,0,SOL_STEPS-1);
        if (hit&(1u<<B_OCTDN)) drum_cursor=sol_limit((int)drum_cursor-16,0,63);
        if (hit&(1u<<B_OCTUP)) drum_cursor=sol_limit((int)drum_cursor+16,0,63);
        for (unsigned k=0;k<16;k++) if (down&(1u<<k)) {
            drum_cursor=(drum_cursor&~15u)+k;
            score_drum_toggle(drum_lane,drum_cursor);
        }
        SolBeat *v=&l->beat[drum_cursor];
        if (hit&(1u<<B_SEL)) { score_drum_toggle(drum_lane,drum_cursor); redraw=1; }
        if (drum_view==STEP_VIEW) {
            v->velocity=sol_limit(v->velocity+a,1,100);
            v->chance=sol_limit(v->chance+b,0,100);
            v->hits=sol_limit(v->hits+c,1,8);
            v->protect=sol_limit(v->protect+d,0,1);
        } else {
            v->tune=sol_limit(v->tune+a,0,9);
            v->decay=sol_limit(v->decay+b,0,101);
            v->protect=sol_limit(v->protect+c,0,1);
            if (d<0) v->tune=v->decay=0;
        }
    } else if (drum_view==KIT_VIEW) {
        l->tune=sol_limit(l->tune+a,0,8);
        l->level=sol_limit(l->level+b,0,100);
        l->decay=sol_limit(l->decay+c,0,100);
        rhythm.intensity=sol_limit(rhythm.intensity+d,0,100);
    } else if (drum_view==TIME_VIEW) {
        l->length=sol_limit(l->length+a,1,SOL_STEPS);
        l->division=sol_limit(l->division+b,0,5);
        l->direction=sol_limit(l->direction+c,0,SOL_BEAT_RANDOM);
        l->free_time=sol_limit(l->free_time+d,0,1);
    } else {
        l->swing=sol_limit(l->swing+a,0,50);
        l->human=sol_limit(l->human+b,0,100);
        l->mutation=sol_limit(l->mutation+c,0,100);
        rhythm.intensity=sol_limit(rhythm.intensity+d,0,100);
    }
    if (a || b || c || d || preset || down || (hit&(1u<<B_SEL))) drum_publish();
}

static void draw_drums(void) {
    static const char *const view_names[]={"DRUM","TIME","FEEL","STEP","LOCK"};
    static const char *const labels[][4]={
        {"TUNE","LEVEL","DECAY","BEAT"},{"LEN","DIV","DIR","SYNC"},
        {"SWING","HUMAN","MUT","BEAT"},{"VEL","PROB","HITS","SAFE"},
        {"TUNE","DECAY","SAFE","RESET"}
    };
    SolRhythmLane *l=&rhythm.lane[drum_lane];
    SolBeat *s=&l->beat[drum_cursor];
    unsigned grid=drum_view>=STEP_VIEW,head=drum_head[drum_lane];
    unsigned pos=grid?drum_cursor:playing?head:0, first=pos&~15u;
    unsigned values[][4]={{sol_hz[l->tune],l->level,l->decay,rhythm.intensity},
        {l->length,sol_divisions[l->division],0,0},
        {l->swing,l->human,l->mutation,rhythm.intensity},
        {s->velocity,s->chance,s->hits,s->protect},
        {s->tune?sol_hz[s->tune-1]:0,s->decay?s->decay-1u:0,s->protect,0}};
    char buf[12];
    cv_begin(240,136,SOL_BG);
    sol_title("SOL-808",drum_names[drum_lane]);
    cv_text(110,4,&FONT_XS,view_names[drum_view],SOL_DIM);
    cv_text(8,35,&FONT_B,kit_names[rhythm.kit],SOL_DIM);
    int end=cv_text(92,35,&FONT_B,sol_num(timeline.bpm,buf+12),SOL_INK);
    cv_text(end+3,37,&FONT_XS,"BPM",SOL_DIM);
    end=cv_text(173,35,&FONT_B,sol_num(pos+1,buf+12),SOL_INK);
    cv_text(end,35,&FONT_B,"/",SOL_DIM);
    cv_text(end+8,35,&FONT_B,sol_num(l->length,buf+12),SOL_DIM);
    for (unsigned k=0;k<16;k++) {
        unsigned j=first+k;
        int x=8+14*k;
        const SolBeat *v=&l->beat[j];
        cv_rect(x,60,12,30,grid && j==pos?SOL_INK:SOL_TILE);
        cv_rect(x+1,61,10,28,SOL_BG);
        if (score_drum_on(drum_lane,j)) {
            int h=3+v->velocity/5;
            cv_rect(x+2,87-h,8,h,j<l->length?SOL_MINT:SOL_DIM);
        }
        if (v->protect) cv_rect(x+3,56,6,2,SOL_INK);
        if (playing && j==head) cv_rect(x,92,12,3,SOL_MINT);
    }
    for (unsigned k=0;k<4;k++) {
        int x=8+57*k;
        char knob[]={'K',(char)('1'+k),0};
        cv_text(x,98,&FONT_XS,knob,SOL_MINT);
        cv_text(x+16,98,&FONT_XS,labels[drum_view][k],SOL_DIM);
        const char *value=sol_num(values[drum_view][k],buf+12);
        if (drum_view==TIME_VIEW && k==2) value=directions[l->direction];
        if (drum_view==TIME_VIEW && k==3) value=l->free_time?"FREE":"SYNC";
        if (drum_view==LOCK_VIEW && ((!k && !s->tune) || (k==1 && !s->decay))) value="AUTO";
        if (drum_view==LOCK_VIEW && k==3) value="LEFT";
        cv_text(x,115,&FONT_B,value,SOL_INK);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(8,0,&FONT_XS,grid?"OCT  PAGE    SELECT  STEP    SEL  ON/OFF":"KEYS 1-6  HIT     PRESET  KIT",SOL_DIM);
    cv_text(8,18,&FONT_XS,"ALGO  BPM",SOL_DIM);
    sol_right(232,18,&FONT_XS,grid?"KEYS 1-16  TOGGLE":"",SOL_DIM);
    sol_footer(grid?"PRESET  TRACK    EDIT  MODE    SEQ  KIT":"SELECT  TRACK    EDIT  MODE    SEQ  STEP");
    sol_blit(0,176);
}
