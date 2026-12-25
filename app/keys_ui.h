/* SPDX-License-Identifier: MPL-2.0 */
static const char *const timbre_names[]={"PURE","BOWL","KALIMBA","PAD","BASS","FLUTE"};
#pragma once
static void key_input(unsigned hit,unsigned keys,int timbre,int sine,int scale,
                      int level,int attack,int release) {
    if (hit&(1u<<B_HOME)) {
        if (solo_keys && playing) play_toggle(0);
        else {
            for (unsigned i=0;i<SOL_POLYPHONY;i++) keyboard.note[i].held=0;
            key_publish();
        }
        page=MIXER;
        return;
    }
    if (hit&(1u<<B_PLAY)) {
        key_mask=keys;
        play_toggle(2);
    }
    if (hit&(1u<<B_SAVE)) app_say("KEYS IN RAM","");
    if (hit&(1u<<B_GLO)) {
        linked=!linked;
        if (!linked) traffic_left=0;
    }
    if ((hit&(1u<<B_OCTDN)) && key_octave> -1) key_octave--;
    if ((hit&(1u<<B_OCTUP)) && key_octave<1) key_octave++;
    if (scale) key_scale=scale>0?6:9;
    if (level || attack || release || timbre || sine) {
        keyboard.timbre=sol_limit((int)keyboard.timbre+timbre,0,SOL_TIMBRES-1);
        key_level=sol_limit((int)key_level+level,0,100);
        key_sine=sol_limit((int)key_sine+sine,0,100);
        key_attack=sol_limit((int)key_attack+attack*5,3,2000);
        key_release=sol_limit((int)key_release+release*25,25,5000);
        key_publish();
    }
    key_scan(keys);
}

/* Exact decimal Hz from the sixteenth-Hz accumulator, including 39.9375. */
static void draw_pitch(unsigned units) {
    char buf[16];
    int end=cv_text(9,43,&FONT_M,sol_num(units/16,buf+16),SOL_INK);
    unsigned fraction=(units%16)*625;
    if (fraction) {
        buf[0]='.';
        unsigned i=1;
        for (unsigned div=1000;div;div/=10) buf[i++]='0'+fraction/div%10;
        while (buf[i-1]=='0') --i;
        buf[i]=0;
        end=cv_text(end,43,&FONT_M,buf,SOL_INK);
    }
    cv_text(end+4,49,&FONT_B,"Hz",SOL_DIM);
}

static void draw_keys(void) {
    char buf[12];
    cv_begin(240,136,SOL_BG);
    cv_text(9,3,&FONT_M,"SOL KEYS",SOL_MINT);
    cv_text(116,9,&FONT_B,key_scale==9?"SOL-9":"SOL-6",SOL_INK);
    cv_text(178,9,&FONT_B,key_octave<0?"OCT -1":key_octave?"OCT +1":"OCT 0",SOL_DIM);
    cv_text(9,29,&FONT_XS,timbre_names[keyboard.timbre],SOL_DIM);
    cv_text(153,29,&FONT_XS,playing && !solo_keys?"WITH MIX":"SOLO",SOL_DIM);
    const SolKeyNote *latest=NULL;
    for (unsigned i=0;i<SOL_POLYPHONY;i++) {
        const SolKeyNote *n=&keyboard.note[i];
        if (playing && n->held && (!latest || keyboard.serial-n->serial<keyboard.serial-latest->serial))
            latest=n;
    }
    if (latest) draw_pitch(latest->increment);
    else cv_text(9,48,&FONT_B,playing?"PRESS A KEY":"PLAY TO START",SOL_INK);
    for (unsigned i=0;i<NKEYS;i++) {
        int x=12+i*8;
        cv_rect(x,78,6,22,key_mask&(1u<<i)?SOL_MINT:SOL_TILE);
        if (!(i%key_scale)) cv_rect(x,102,6,3,SOL_INK);
    }
    cv_text(9,112,&FONT_B,"K2 INST",SOL_DIM);
    cv_text(71,112,&FONT_B,sol_num(key_level,buf+12),SOL_INK);
    cv_text(121,112,&FONT_B,"ALG SIN",SOL_DIM);
    cv_text(195,112,&FONT_B,sol_num(key_sine,buf+12),SOL_INK);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(9,4,&FONT_B,"K3 ATK",SOL_DIM);
    cv_text(71,4,&FONT_B,sol_num(key_attack,buf+12),SOL_INK);
    cv_text(121,4,&FONT_B,"K4 REL",SOL_DIM);
    cv_text(190,4,&FONT_B,sol_num(key_release,buf+12),SOL_INK);
    cv_text(9,33,&FONT_XS,notice[0]?notice:"K1 SCALE   PRESET VOICE   TIME MS",SOL_DIM);
    sol_blit(0,176);
}
