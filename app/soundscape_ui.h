/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static const char *const source_names[SOL_SOURCE_COUNT]={
    "STREAM","RAIN","SURF","LEAVES","BONFIRE","WOODS",
    "VINYL","TAPE HISS","WHITE","PINK","BROWN","ORBIT"
};

static void soundscape_input(int a,int b,int gain_a,int gain_b,int cabin,int tones,int interact) {
    if (!(a || b || gain_a || gain_b || cabin || tones || interact)) return;
    landscape.source[0]=sol_limit(landscape.source[0]+a,0,SOL_SOURCE_COUNT-1);
    landscape.source[1]=sol_limit(landscape.source[1]+b,0,SOL_SOURCE_COUNT-1);
    landscape.level[0]=sol_limit(landscape.level[0]+gain_a,0,100);
    landscape.level[1]=sol_limit(landscape.level[1]+gain_b,0,100);
    landscape.cabin=sol_limit(landscape.cabin+cabin,0,100);
    landscape.interaction=sol_limit(landscape.interaction+interact,0,100);
    unsigned current=playing && !cabin_requested?100:cabin_tone_level;
    cabin_tone_level=sol_limit((int)current+tones,0,100);
    publish_mix(0,0);
    if (playing) cabin_requested=1;
}

static void soundscape_row(int y,const char *knob,const char *label,unsigned level) {
    char buf[12];
    cv_text(9,y,&FONT_B,knob,SOL_DIM);
    cv_text(43,y,&FONT_B,label,SOL_INK);
    int end=cv_text(194,y,&FONT_B,sol_num(level,buf+12),SOL_INK);
    cv_text(end+2,y,&FONT_XS,"%",SOL_DIM);
    cv_rect(9,y+19,220,3,SOL_TILE);
    if (level) cv_rect(9,y+19,220*level/100,3,SOL_MINT);
}

static void draw_soundscape(void) {
    cv_begin(240,136,SOL_BG);
    cv_text(9,3,&FONT_M,"SOUNDSCAPE",SOL_MINT);
    cv_text(166,9,&FONT_XS,"RAM ONLY",SOL_DIM);
    soundscape_row(32,"K1",source_names[landscape.source[0]],landscape.level[0]);
    soundscape_row(58,"K2",source_names[landscape.source[1]],landscape.level[1]);
    soundscape_row(84,"K3","COZY CABIN",landscape.cabin);
    soundscape_row(110,"K4","SOLFEGGIO",playing && !cabin_requested?100:cabin_tone_level);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    soundscape_row(4,"ALG","INTERACTION",landscape.interaction);
    cv_text(9,34,&FONT_XS,notice[0]?notice:"PRESET A   SELECT B   SEL CABIN",SOL_DIM);
    sol_blit(0,176);
}
