/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static const char *const tracks[TRACKS]={
    "WINDOW","ROOF","FIRE","WIND","THUNDER","VINYL","TAPE","ROOM","TONES"
};

/* Install only into empty weather lanes. Leave the user's other lanes alone. */
static void storm_example(void) {
    static const unsigned index[]={SOL_CABIN_WINDOW,SOL_CABIN_ROOF,SOL_CABIN_WIND,SOL_CABIN_THUNDER};
    static const uint8_t level[][4]={{20,60,90,35},{12,45,95,20},{5,40,85,12},{0,25,90,0}};
    for (unsigned i=0;i<4;i++) {
        const SolLane *l=&timeline.lane[index[i]];
        for (unsigned j=0;j<SOL_STEPS;j++) if (l->point[j].level) {
            app_say("WEATHER NOT EMPTY","");
            return;
        }
        if (l->length!=64 || l->span!=1 || l->sync) {
            app_say("CUSTOM WEATHER CLOCK","");
            return;
        }
    }
    for (unsigned i=0;i<4;i++) for (unsigned j=0;j<4;j++)
        timeline.lane[index[i]].point[j*16]=(SolPoint){level[i][j]+1,SOL_SMOOTH};
    cursor=0;
    publish_mix(0,0);
    if (playing) cabin_requested=1;
    app_say("STORM IN RAM","");
}

static void timeline_input(unsigned hit,unsigned down,int browse,int tempo,int select,
                           int move,int value,int curve,int scale) {
    static uint32_t last_edit;
    SolLane *l=&timeline.lane[track];
    if (!playing) replace_mode=writing=0;
    if (setup && (down&(1u<<19))) { storm_example(); return; }
    if (hit&(1u<<B_REC)) {
        if (!playing) { app_say("PLAY FIRST",""); return; }
        if (!cabin_requested) { app_say("START PLAY IN COZY",""); return; }
        replace_mode=(replace_mode+1)%3;
        writing=setup=0;
        redraw=1;
        return;
    }
    if (replace_mode==1) return;
    if (replace_mode==2) {
        unsigned now=playhead[track];
        if (!writing && !value) { cursor=now; return; }
        if (!writing) record_value=automated[track];
        if (writing && now==cursor && !value) return;
        writing=1;
        cursor=now;
        record_value=sol_limit((int)record_value+value,0,100);
        l->point[cursor]=(SolPoint){record_value+1,SOL_LINEAR};
        publish_mix(0,0);
        return;
    }
    if (playing && !setup && !browse && !select && !move && !value && !curve && !down &&
        !scale && !hit && !tempo && plat_ms()-last_edit>2500u) cursor=playhead[track];
    else if (browse || select || move || value || curve || down || scale || hit || tempo)
        last_edit=plat_ms();
    if (browse) {
        track=sol_limit((int)track+browse,0,TRACKS-1);
        l=&timeline.lane[track];
    }
    if (hit&(1u<<B_EDIT)) setup=!setup;
    if (hit&(1u<<B_SEL)) l->sync=!l->sync;
    timeline.bpm=sol_limit((int)timeline.bpm+tempo,30,240);
    if (setup) {
        l->length=sol_limit(l->length+move,1,SOL_STEPS);
        l->span=sol_limit(l->span+value,1,60);
    } else {
        cursor=sol_limit((int)cursor+select,0,l->length-1);
        if (down&(1u<<16)) cursor=cursor>=16?cursor-16:0;
        if (down&(1u<<17)) cursor=sol_limit(cursor+16,0,l->length-1);
        for (unsigned k=0;k<16;k++) if (down&(1u<<k))
            cursor=sol_limit((cursor/16)*16+k,0,l->length-1);
        SolPoint *p=&l->point[cursor];
        if (down&(1u<<18)) *p=(SolPoint){0};
        if (move) {
            unsigned to=sol_limit((int)cursor+move,0,l->length-1);
            if (to!=cursor && p->level && l->point[to].level) {
                app_say("POINT OCCUPIED","");
                return;
            }
            if (to!=cursor && p->level) { l->point[to]=*p; *p=(SolPoint){0}; }
            cursor=to;
            p=&l->point[to];
        }
        if (value || curve) {
            p->level=1+sol_limit((p->level?p->level-1:0)+value,0,100);
            p->curve=sol_limit(p->curve+curve,SOL_STEP,SOL_LOG);
        }
        zoom=sol_limit((int)zoom+scale,0,2);
    }
    if (cursor>=l->length) cursor=l->length-1;
    if (value || move || curve || tempo || (hit&(1u<<B_SEL)) || (down&(1u<<18))) {
        publish_mix(0,0);
        if (playing) cabin_requested=1;
    }
}

static void draw_timeline(void) {
    static const char *const curves[]={"STEP","LINEAR","SMOOTH","EXP","LOG"};
    SolLane *l=&timeline.lane[track];
    SolPoint p=l->point[cursor];
    char buf[12];
    cv_begin(240,136,SOL_BG);
    cv_text(8,3,&FONT_B,tracks[track],SOL_MINT);
    cv_text(104,3,&FONT_B,l->sync?"SYNC":"FREE",SOL_INK);
    int end=cv_text(164,3,&FONT_B,sol_num(timeline.bpm,buf+12),SOL_INK);
    cv_text(end+3,5,&FONT_XS,"BPM",SOL_DIM);
    unsigned count=16>>zoom,first=cursor/count*count;
    int width=224/count;
    for (unsigned i=0;i<count && first+i<l->length;i++) {
        int x=8+i*width;
        unsigned pos=first+i,v=l->point[pos].level;
        cv_rect(x,32,width-2,58,pos==cursor?SOL_INK:SOL_TILE);
        cv_rect(x+1,33,width-4,56,SOL_BG);
        if (v) {
            int h=2+(v-1)*50/100;
            cv_rect(x+2,87-h,width-6,h,SOL_MINT);
        }
        if (playing && playhead[track]==pos) cv_rect(x,92,width-2,3,SOL_MINT);
    }
    cv_text(8,104,&FONT_B,setup?"LEN":"STEP",SOL_DIM);
    cv_text(54,104,&FONT_B,sol_num(setup?l->length:cursor+1,buf+12),SOL_INK);
    cv_text(87,104,&FONT_B,setup?"SPAN":"VAL",SOL_DIM);
    cv_text(137,104,&FONT_B,setup?sol_num(l->span,buf+12):p.level?sol_num(p.level-1,buf+12):"--",SOL_INK);
    cv_text(173,104,&FONT_XS,setup?(l->sync?"BEATS":"SEC"):curves[p.curve],SOL_MINT);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    if (replace_mode) {
        int x=cv_text(8,4,&FONT_B,replace_mode==1?"REPLACE 1 -":"REC 1 -",SOL_MINT);
        cv_text(x+4,4,&FONT_B,sol_num(l->length,buf+12),SOL_INK);
        cv_text(8,32,&FONT_XS,replace_mode==1?"REC AGAIN TO ARM K2 / HOME EXIT":"K2 RECORD   REC END   RAM ONLY",SOL_INK);
    } else {
        cv_text(8,4,&FONT_XS,setup?"K1 LENGTH    K2 SPAN    EDIT BACK":"K1 TIME   K2 VALUE   K3 CURVE   K4 ZOOM",SOL_INK);
        cv_text(8,32,&FONT_XS,notice[0]?notice:setup?"KEY 20 STORM   RAM ONLY":"PRESET TRACK    SEL MODE    ALGO BPM",SOL_DIM);
    }
    sol_blit(0,176);
}
