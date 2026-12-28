/* SPDX-License-Identifier: MPL-2.0 */
static const char *const timbre_names[]={"PURE","BOWL","KALIMBA","PAD","BASS","FLUTE"};
#pragma once
static const struct { unsigned id; const char *label; } key_scales[]={
    {SOL_KEYS_9,"K1  SOL-9"},{SOL_KEYS_6,"K1  SOL-6"},{SOL_KEYS_COSMIC,"K1  COS-20"},
    {SOL_KEYS_HYB9,"K1  HYB-9"},{SOL_KEYS_HAR9,"K1  HAR-9"},
    {SOL_KEYS_HYB6,"K1  HYB-6"},{SOL_KEYS_HAR6,"K1  HAR-6"}
};
enum { KEY_SCALE_COUNT=sizeof key_scales/sizeof *key_scales };
static unsigned key_scale_index(void) {
    for (unsigned i=0;i<KEY_SCALE_COUNT;i++) if (key_scales[i].id==key_scale) return i;
    return 0;
}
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
    if (scale) {
        int next=(int)key_scale_index()+scale;
        key_scale=key_scales[sol_limit(next,0,KEY_SCALE_COUNT-1)].id;
    }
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

/* Keep all four decimal places when an octave shift needs them. */
static const char *key_pitch_label(unsigned units,char *end) {
    unsigned fraction=units%SOL_KEY_UNITS;
    *--end=0;
    if (fraction) {
        unsigned digits=4;
        while (!(fraction%10)) { fraction/=10; --digits; }
        while (digits--) { *--end='0'+fraction%10; fraction/=10; }
        *--end='.';
    }
    units/=SOL_KEY_UNITS;
    do { *--end='0'+units%10; units/=10; } while (units);
    return end;
}
static const SolKeyNote *latest_key(void) {
    const SolKeyNote *latest=NULL;
    for (unsigned i=0;i<SOL_POLYPHONY;i++) {
        const SolKeyNote *n=&keyboard.note[i];
        if (playing && n->held && (!latest || keyboard.serial-n->serial<keyboard.serial-latest->serial))
            latest=n;
    }
    return latest;
}
static void draw_key_pitch(const SolKeyNote *n) {
    char buf[16];
    const char *first=key_pitch_label(n->pitch.first,buf+16);
    if (n->pitch.second) {
        int x=cv_text(9,49,&FONT_B,first,SOL_INK);
        x=cv_text(x+5,49,&FONT_B,"+",SOL_DIM);
        x=cv_text(x+5,49,&FONT_B,key_pitch_label(n->pitch.second,buf+16),SOL_INK);
        cv_text(x+4,51,&FONT_XS,"Hz",SOL_DIM);
    } else {
        int x=cv_text(9,43,&FONT_M,first,SOL_INK);
        cv_text(x+4,49,&FONT_B,"Hz",SOL_DIM);
        if (key_scale==SOL_KEYS_COSMIC && n->pitch.first==sol_key_pitch(n->key,key_scale,key_octave).first)
            sol_right(232,51,&FONT_XS,fork_names[sol_cosmic_degree(n->key)],SOL_MINT);
    }
}

static void draw_keys(void) {
    char buf[12];
    cv_begin(240,136,SOL_BG);
    sol_title("SOL KEYS",playing && !solo_keys?"WITH MIX":"SOLO");
    cv_text(8,29,&FONT_XS,timbre_names[keyboard.timbre],SOL_MINT);
    cv_text(89,29,&FONT_XS,key_scales[key_scale_index()].label,SOL_DIM);
    sol_right(232,29,&FONT_XS,key_octave<0?"OCT -1":key_octave?"OCT +1":"OCT 0",SOL_DIM);
    const SolKeyNote *latest=latest_key();
    if (latest) draw_key_pitch(latest);
    else cv_text(9,48,&FONT_B,playing?"PRESS A KEY":"PLAY TO START",SOL_INK);
    for (unsigned i=0;i<NKEYS;i++) {
        int x=12+i*8;
        cv_rect(x,78,6,22,key_mask&(1u<<i)?SOL_MINT:SOL_TILE);
        if (!(i%sol_key_period(key_scale))) cv_rect(x,102,6,3,SOL_INK);
    }
    cv_text(8,112,&FONT_XS,"K2   LEVEL",SOL_DIM);
    sol_right(110,111,&FONT_B,sol_num(key_level,buf+12),SOL_INK);
    cv_text(126,112,&FONT_XS,"ALGO   SIN",SOL_DIM);
    sol_right(232,111,&FONT_B,sol_num(key_sine,buf+12),SOL_INK);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(8,4,&FONT_XS,"K3   ATK",SOL_DIM);
    sol_right(110,3,&FONT_B,sol_num(key_attack,buf+12),SOL_INK);
    cv_text(126,4,&FONT_XS,"K4   REL",SOL_DIM);
    sol_right(232,3,&FONT_B,sol_num(key_release,buf+12),SOL_INK);
    sol_footer("PRESET  VOICE     K1  SCALE     TIME  MS");
    sol_blit(0,176);
}
