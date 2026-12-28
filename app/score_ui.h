/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static const char *const letters[]={"A","B","C","D"};
static void score_rec(void) {
    if (overdub) { score_finish(); app_say("LOOP IN RAM",""); return; }
    if (project.s.mode!=PR_SCORE) { app_say("TAKE TOO LONG",""); return; }
    if (score_data()->parts) { app_say("SET PARTS TO ZERO",""); return; }
    if (playing && score_pattern!=score_data()->selected) { app_say("WAIT FOR NEXT BAR",""); return; }
    score_snapshot();
    if (!playing) play_toggle(0);
    overdub=1;
    app_say("REC  KEYS OVERDUB","");
}
static void score_input(unsigned hit,unsigned down,int preset,int select,int bpm,int a,int b,int c,int d) {
    SolScore *s=score_data();
    if (hit&(1u<<B_PLAY)) play_toggle(0);
    if (bpm) { timeline.bpm=sol_limit((int)timeline.bpm+bpm,30,240); publish_mix(0,0); }
    if (!(hit || down || preset || select || a || b || c || d)) return;
    if (page==SONG_PAGE) {
        part_cursor=sol_limit((int)part_cursor+select,0,15);
        s->selected=sol_limit(s->selected+preset,0,3);
        if (hit&(1u<<B_EDIT)) edit_pattern()->mute^=1u<<composer_track;
        if (playing && (a || b || c || d || (hit&(1u<<B_SEL)))) app_say("STOP TO EDIT CHAIN","");
        if (!playing) {
            SolPart *part=&s->part[part_cursor];
            s->parts=sol_limit(s->parts+a,0,16);
            part->pattern=sol_limit(part->pattern+b,0,3);
            part->bars=sol_limit(part->bars+c,1,16);
            s->loop=sol_limit(s->loop+d,0,1);
            if (hit&(1u<<B_SEL)) {
                part->pattern=s->selected;
                if (part_cursor>=s->parts) s->parts=part_cursor+1;
            }
        }
    } else {
        score_cursor=sol_limit((int)score_cursor+select,0,63);
        if (hit&(1u<<B_OCTDN)) score_cursor=sol_limit((int)score_cursor-16,0,63);
        if (hit&(1u<<B_OCTUP)) score_cursor=sol_limit((int)score_cursor+16,0,63);
        SolPattern *p=edit_pattern();
        if (composer_track==SOL_LIVE_TRACK) {
            p->key_length=sol_limit(p->key_length+a,1,64);
            int q=s->quant==4?2:s->quant==2?1:0;
            s->quant=1u<<sol_limit(q+b,0,2);
            if (hit&(1u<<B_EDIT)) {
                if (notes_saved && undo_pattern==s->selected) {
                    memcpy(p->notes,undo_notes,sizeof undo_notes);
                    notes_saved=0; app_say("LOOP RESTORED","");
                } else app_say("NO UNDO","");
            } else if (down || (hit&((1u<<B_SEL)|(1u<<B_ENV)))) {
                score_snapshot();
                if (hit&(1u<<B_ENV)) memset(p->notes,0,sizeof p->notes);
                else if (hit&(1u<<B_SEL)) p->notes[score_cursor]=0;
                else p->notes[score_cursor]^=down&0x7ffffffu;
            }
        } else {
            selected=composer_track=sol_limit((int)composer_track+preset,0,8);
            SolToneSteps *l=&p->tone[selected];
            l->length=sol_limit(l->length+a,1,64);
            l->division=sol_limit(l->division+b,0,5);
            l->direction=sol_limit(l->direction+c,0,3);
            if (hit&(1u<<B_EDIT)) l->gate=l->gate?0:85;
            for (unsigned k=0;k<16;k++) if (down>>k&1) {
                score_cursor=(score_cursor&48)+k;
                l->level[score_cursor]=l->level[score_cursor]?0:100;
                if (!l->gate) l->gate=85;
            }
            uint8_t *level=&l->level[score_cursor];
            if (hit&(1u<<B_SEL)) { *level=*level?0:100; if (!l->gate) l->gate=85; }
            if (d) *level=sol_limit(*level+d,0,100);
            if (hit&(1u<<B_ENV)) l->gate=l->gate>=100?25:l->gate>=75?100:l->gate>=50?75:50;
        }
    }
    score_publish();
}
static void draw_score(unsigned buttons) {
    SolScore *s=score_data();
    SolPattern *a=edit_pattern();
    unsigned song_mode=page==SONG_PAGE,live=composer_track==SOL_LIVE_TRACK;
    SolToneSteps *l=&a->tone[selected];
    unsigned at=song_mode?part_cursor:score_cursor,base=at&48;
    unsigned head=song_mode?score_part:live?score_tick/24%a->key_length:score_head[selected];
    unsigned len=song_mode?s->parts:live?a->key_length:l->length;
    char buf[12];
    cv_begin(240,136,SOL_BG);
    sol_title(song_mode?"ARRANGE":live?"KEY LOOP":"TONE SEQ",letters[s->selected]);
    cv_text(8,31,&FONT_XS,song_mode?"PART":live?"STEP":bus_names[selected],SOL_INK);
    cv_text(65,31,&FONT_XS,sol_num(at+1,buf+12),SOL_MINT);
    cv_text(100,31,&FONT_XS,song_mode?s->parts?"CHAIN":"MANUAL":live?"QUANT":l->gate?"GATE":"BYPASS",SOL_DIM);
    if (!song_mode) cv_text(149,31,&FONT_XS,live?s->quant==1?"1/16":s->quant==2?"1/8":"1/4":sol_num(l->gate,buf+12),SOL_MINT);
    sol_right(230,31,&FONT_XS,playing?letters[score_pattern]:"STOP",SOL_MINT);
    unsigned leds=0;
    for (unsigned k=0;k<16;k++) {
        unsigned j=base+k,x=8+14*k;
        unsigned level=song_mode?100:live?(a->notes[j]?100:0):l->level[j];
        cv_rect(x,55,12,34,j==at?SOL_INK:SOL_TILE);
        cv_rect(x+1,56,10,32,SOL_BG);
        if (song_mode) cv_text(x+3,64,&FONT_XS,letters[s->part[j].pattern],j<len?SOL_MINT:SOL_DIM);
        else if (level) {
            cv_rect(x+2,85-level/4,8,1+level/4,j<len?SOL_MINT:SOL_DIM);
            leds|=1u<<k;
        }
        if (playing && j==head) cv_rect(x,91,12,3,SOL_MINT);
    }
    sol_leds(buttons,song_mode?0:live?a->notes[at]:leds);
    cv_text(8,103,&FONT_XS,song_mode?"K1 PARTS   K2 PAT   K3 BARS   K4 LOOP":
        live?"K1 LENGTH     K2 GRID      KEYS CHORD":"K1 LEN    K2 DIV    K3 DIR     K4 LVL",SOL_DIM);
    cv_text(8,120,&FONT_XS,sol_num(len,buf+12),SOL_INK);
    if (song_mode) {
        cv_text(73,120,&FONT_XS,letters[s->part[at].pattern],SOL_MINT);
        cv_text(124,120,&FONT_XS,sol_num(s->part[at].bars,buf+12),SOL_INK);
        cv_text(187,120,&FONT_XS,s->loop?"ON":"OFF",SOL_INK);
    } else if (!live) {
        cv_text(67,120,&FONT_XS,sol_num(sol_divisions[l->division],buf+12),SOL_INK);
        cv_text(121,120,&FONT_XS,directions[l->direction],SOL_INK);
        cv_text(182,120,&FONT_XS,sol_num(l->level[at],buf+12),SOL_MINT);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(8,6,&FONT_XS,song_mode?bus_names[composer_track]:live?"SEL CLEAR STEP     ENV CLEAR LOOP":"ENV GATE     EDIT BYPASS",SOL_DIM);
    if (song_mode) sol_right(230,6,&FONT_XS,a->mute>>composer_track&1?"EDIT UNMUTE":"EDIT MUTE",SOL_MINT);
    sol_footer(song_mode?"PRESET A-D   SEL SET   HOME BACK":live?"EDIT UNDO    OCT PAGE    HOME BACK":"KEYS 1-16    OCT PAGE    HOME BACK");
    sol_blit(0,176);
}
