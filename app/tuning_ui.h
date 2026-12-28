/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static const char *const fork_names[]={
    "SUN","EARTH YEAR","PLUTO","MERCURY","MARS","SATURN","PRECESSION",
    "JUPITER","EARTH DAY","URANUS","MOON","NEPTUNE","VENUS","STAR DAY",
    "STAR MONTH","LUNAR DAY","METONIC","SAROS","APSIDES","NODES"
};

static void tune_layer(int mode,int fork,int oct,int trim,int warm) {
    SolChannel *c=&scene.ch[selected];
    unsigned t=c->tuning;
    if (mode) {
        static const uint8_t ids[]={0,3,1,2};
        int m=t>=3?1:t?t+1:0;
        int next=sol_limit(m+mode,0,3);
        if (next!=m) t=ids[next];
    }
    if (fork) t=sol_limit((int)(t>=3?t:3)+fork,3,22);
    int o=sol_limit(sol_octave(c->shape)+oct,-2,2);
    int k=sol_limit((int)((c->shape/5+2)%5)+trim,0,4);
    int w=warm?warm>0:c->shape>=25;
    c->shape=(o+5)%5+5*((k+3)%5)+25*w;
    c->tuning=t;
    publish_scene(1);
}

static const char *pitch_label(unsigned units,char *end) {
    unsigned n=(units+50)/100;
    *--end=0;
    *--end='0'+n%10;
    *--end='0'+n/10%10;
    *--end='.';
    n/=100;
    do { *--end='0'+n%10; n/=10; } while (n);
    return end;
}
static void draw_tuning(void) {
    SolChannel c=scene.ch[selected];
    unsigned t=c.tuning;
    char buf[12];
    cv_begin(240,136,SOL_BG);
    sol_title("TUNING","SELECT   LAYER");
    int x=cv_text(8,32,&FONT_B,sol_num(selected+1,buf+12),SOL_DIM);
    cv_text(x+10,32,&FONT_B,t>=3?"COSMIC":t==1?"HYBRID":t==2?"HARMONIC":"SOLFEGGIO",SOL_MINT);
    sol_right(232,33,&FONT_XS,c.on?"ON":"OFF",SOL_DIM);
    x=cv_text(8,59,&FONT_B,pitch_label(sol_pitch(&c,selected,0),buf+12),SOL_INK);
    if (t==1 || t==2) {
        x=cv_text(x+5,59,&FONT_B,"+",SOL_DIM);
        x=cv_text(x+5,59,&FONT_B,pitch_label(sol_pitch(&c,selected,1),buf+12),SOL_INK);
    }
    cv_text(x+4,60,&FONT_XS,"Hz",SOL_DIM);
    cv_text(8,85,&FONT_XS,"K1  MODE     K2  FORK",SOL_DIM);
    sol_right(232,85,&FONT_XS,t?fork_names[sol_fork(t,selected)]:"-",SOL_MINT);
    cv_text(8,110,&FONT_XS,"K3  OCTAVE",SOL_DIM);
    cv_text(100,110,&FONT_XS,"K4  CENTS",SOL_DIM);
    cv_text(182,110,&FONT_XS,"ALGO",SOL_DIM);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    int val[]={sol_octave(c.shape),sol_cents(c.shape)};
    for (int j=0;j<2;j++) {
        x=cv_text(8+j*92,2,&FONT_B,val[j]<0?"-":val[j]?"+":"",SOL_MINT);
        cv_text(x,2,&FONT_B,sol_num(val[j]<0?-val[j]:val[j],buf+12),SOL_MINT);
    }
    cv_text(182,2,&FONT_B,c.shape>=25?"WARM":"SINE",SOL_INK);
    #ifdef SOL_AUTOMATION
    if (composing) sol_footer("HOME  COMPOSER");
    else
#endif
    sol_footer("SEL  MOTION      ARP  MIXER");
    sol_blit(0,176);
}
