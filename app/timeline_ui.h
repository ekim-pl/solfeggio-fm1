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

static unsigned lane_fallback(void) {
    return track==TRACKS-1 ? cabin_tone_level : cabin_config.levels[track];
}

static int in_record_range(unsigned pos) {
    return pos>=record_first && pos<=record_last;
}

/* Freeze the selected lane and its clock settings from preview to disarm.
   A partial take stops on exit. The default full loop keeps replacing visited points. */
static void record_input(SolLane *l,int select,int move,int value) {
    if (replace_mode==REC_RANGE) {
        record_first=sol_limit((int)record_first+select,0,record_last);
        record_last=sol_limit((int)record_last+move,record_first,l->length-1);
        if (select) cursor=record_first;
        if (move) cursor=record_last;
        return;
    }
    unsigned now=playhead[track];
    if (now>=l->length) return;
    if (!in_record_range(now)) {
        if (replace_mode==REC_WRITING) {
            replace_mode=REC_OFF;
            app_say("TAKE COMPLETE","");
        } else cursor=now;
        return;
    }
    if (replace_mode==REC_ARMED) {
        cursor=now;
        if (!value) return;
        record_value=raw_level[track];
        replace_mode=REC_WRITING;
    } else if (now==cursor && !value) return;
    cursor=now;
    record_value=sol_limit((int)record_value+value,0,100);
    l->point[now]=(SolPoint){record_value+1,SOL_LINEAR};
    publish_mix(0,0);
}

static void timeline_input(unsigned hit,unsigned down,int browse,int tempo,int select,
                           int move,int value,int curve,int scale) {
    static uint32_t last_edit;
    SolLane *l=&timeline.lane[track];
    if (!playing) replace_mode=REC_OFF;
    if (setup && (down&(1u<<19))) { storm_example(); return; }
    if (hit&(1u<<B_REC)) {
        if (!playing) { app_say("PLAY FIRST",""); return; }
        if (!cabin_requested) { app_say("START PLAY IN COZY",""); return; }
        if (replace_mode==REC_OFF) {
            record_first=0;
            record_last=l->length-1;
            replace_mode=REC_RANGE;
        } else if (replace_mode==REC_RANGE) replace_mode=REC_ARMED;
        else replace_mode=REC_OFF;
        setup=0;
        redraw=1;
        return;
    }
    if (replace_mode!=REC_OFF) {
        record_input(l,select,move,value);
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
            /* A curve-only edit should not insert an unexpected mute. */
            if (!p->level && !value) {
                SolClock at={cursor,0};
                p->level=1+sol_lane_value(l,&at,lane_fallback());
            }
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
    sol_title(tracks[track],"BPM");
    cv_text(94,4,&FONT_XS,l->sync?"SEQ   SYNC":"SEQ   FREE",SOL_MINT);
    sol_right(202,3,&FONT_B,sol_num(timeline.bpm,buf+12),SOL_INK);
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
        if (!v) {
            SolClock at={pos,0};
            unsigned level=sol_lane_value(l,&at,lane_fallback());
            cv_rect(x+width/2-3,85-(int)level*50/100,4,2,SOL_DIM);
        }
        if (replace_mode && in_record_range(pos)) cv_rect(x,26,width-2,3,SOL_INK);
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
        const char *state=replace_mode==REC_RANGE?"REPLACE":
                          replace_mode==REC_WRITING?"REC":
                          in_record_range(playhead[track])?"ARMED":"WAIT";
        cv_text(8,4,&FONT_B,state,SOL_MINT);
        int x=cv_text(94,4,&FONT_B,sol_num(record_first+1,buf+12),SOL_INK);
        x=cv_text(x+4,4,&FONT_B,"-",SOL_DIM);
        cv_text(x+4,4,&FONT_B,sol_num(record_last+1,buf+12),SOL_INK);
        sol_footer(replace_mode==REC_RANGE?"SELECT  IN    K1  OUT    REC  ARM":
                   replace_mode==REC_WRITING?"K2  VALUE     REC  END     RAM ONLY":
                   "K2  START IN RANGE     REC  CANCEL");
    } else {
        cv_text(8,0,&FONT_XS,setup?"K1  LENGTH    K2  SPAN    EDIT  BACK":
                "K1 MOVE   K2 VALUE   K3 CURVE   K4 ZOOM",SOL_INK);
        cv_text(8,18,&FONT_XS,setup?"KEY 20  STORM    SEL  SYNC / FREE":
                "SELECT  STEP    EDIT  SETUP    SEL  SYNC",SOL_DIM);
        sol_footer("PRESET  TRACK    ALGO  BPM    RAM");
    }
    sol_blit(0,176);
}
