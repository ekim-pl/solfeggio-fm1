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

static void draw_soundscape(void) {
    cv_begin(240,136,SOL_BG);
    sol_title("SOUNDSCAPE","A / B    RAM");
    sol_level_row(30,"K1",source_names[landscape.source[0]],landscape.level[0]);
    sol_level_row(57,"K2",source_names[landscape.source[1]],landscape.level[1]);
    sol_level_row(84,"K3","COZY CABIN",landscape.cabin);
    sol_level_row(111,"K4","SOLFEGGIO",playing && !cabin_requested?100:cabin_tone_level);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    sol_level_row(2,"ALGO","INTERACTION",landscape.interaction);
    sol_footer("PRESET  A     SELECT  B     SEL  CABIN");
    sol_blit(0,176);
}
