/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

static void draw_status(void) {
    cv_begin(240,40,SOL_BG);
    cv_text(8,5,&FONT_M,"SOL-1",SOL_INK);
    if (dirty) cv_text(63,6,&FONT_B,"*",SOL_MINT);
    cv_rect(78,9,38,19,playing?SOL_MINT:SOL_TILE);
    cv_text(84,11,&FONT_XS,playing?"PLAY":"STOP",playing?SOL_BG:SOL_INK);
    cv_text(126,11,&FONT_XS,"LINK",linked?SOL_MINT:SOL_DIM);
    cv_rect(126,27,22,2,linked?SOL_MINT:SOL_TILE);
    cv_text(158,11,&FONT_XS,control?"CTRL":screen_status?"VIEW":"LCD",screen_status?SOL_MINT:SOL_DIM);
    cv_rect(158,27,22,2,display_allowed?SOL_MINT:SOL_TILE);
    const char *bt=bt_badge();
    cv_line(194,11,194,27,SOL_DIM);
    cv_line(194,11,199,16,SOL_DIM);
    cv_line(199,16,190,24,SOL_DIM);
    cv_line(194,27,199,22,SOL_DIM);
    cv_line(199,22,190,14,SOL_DIM);
    cv_text(204,11,&FONT_XS,bt,bt_powered()?SOL_MINT:SOL_DIM);
    cv_rect(8,36,224,1,SOL_TILE);
    sol_blit(0,0);
}

/* Small line marks keep all six destinations legible on a 240 px LCD.
   Each tile is drawn entirely in one strip, even on a partial refresh. */
static void home_symbol(unsigned which,int x,int y,uint16_t c) {
    switch (which) {
    case 0:
        for (int i=0;i<5;i++) {
            int h=2+(i*7)%9;
            cv_rect(x+i*4,y+9-h,2,h*2,c);
        }
        break;
    case 1:
        cv_line(x,y+9,x+9,y,c);
        cv_line(x+9,y,x+18,y+9,c);
        cv_rect(x+3,y+9,2,9,c); cv_rect(x+14,y+9,2,9,c);
        cv_rect(x+3,y+16,13,2,c); cv_rect(x+8,y+10,3,7,c);
        break;
    case 2:
        for (int i=0;i<3;i++) {
            cv_line(x,y+5*i+5,x+6,y+5*i+1,c);
            cv_line(x+6,y+5*i+1,x+12,y+5*i+5,c);
            cv_line(x+12,y+5*i+5,x+18,y+5*i+1,c);
        }
        break;
    case 3:
        for (int i=0;i<9;i++)
            cv_rect(x+7*(i%3),y+7*(i/3),4,(i==1 || i==5 || i==6)?4:1,c);
        break;
    case 4:
        cv_rect(x,y+2,8,2,c); cv_rect(x,y+4,18,2,c);
        cv_rect(x,y+6,2,10,c); cv_rect(x+16,y+6,2,10,c);
        cv_rect(x,y+16,18,2,c);
        break;
    default:
        for (int i=0;i<3;i++) {
            cv_rect(x+1+i*7,y+1,1,17,c);
            cv_rect(x-1+i*7,y+(i==1?10:4),5,4,c);
        }
    }
}

static void draw_home(void) {
    static const char *const labels[]={"SOLFEGGIO","COZY CABIN","MOOD","SEQUENCER","PROJECTS","SETTINGS"};
    for (unsigned row=0;row<3;row++) {
        cv_begin(240,58,SOL_BG);
        for (unsigned col=0;col<2;col++) {
            unsigned i=2*row+col;
            int x=8+114*col;
            int active=i==home_item;
            uint16_t ink=active?SOL_BG:SOL_INK, accent=active?SOL_BG:SOL_MINT;
            cv_rect(x,2,110,53,active?SOL_MINT:SOL_TILE);
            home_symbol(i,x+9,9,accent);
            cv_text(x+8,31,&FONT_B,labels[i],ink);
            if (active) {
                cv_line(x+94,11,x+99,16,ink);
                cv_line(x+99,16,x+94,21,ink);
            }
        }
        sol_blit(0,40+58*row);
    }
    cv_begin(240,26,SOL_BG);
    int active=home_item==6;
    cv_rect(8,0,224,24,active?SOL_MINT:SOL_TILE);
    cv_text(15,4,&FONT_B,notice[0]?notice:"COMPOSER",active?SOL_BG:SOL_INK);
    if (!notice[0]) sol_right(224,5,&FONT_XS,active?"SEL  OPEN":"SELECT   /   SEL",active?SOL_BG:SOL_MINT);
    sol_blit(0,214);
}

static void draw_settings(void) {
    static const char *const labels[]={"GLOBAL","BT AUDIO","SESSION","DEVICE INFO"};
    static const char *const details[]={"MIDI / DISPLAY","HEADPHONES","TIMER / FADE","SYSTEM"};
    cv_begin(240,136,SOL_BG);
    sol_title("SETTINGS","HOLD GLO   BT AUDIO");
    for (unsigned i=0;i<4;i++) {
        int y=29+27*i,active=i==settings_item;
        cv_rect(8,y,224,24,active?SOL_MINT:SOL_TILE);
        cv_text(15,y+4,&FONT_B,labels[i],active?SOL_BG:SOL_INK);
        sol_right(224,y+5,&FONT_XS,details[i],active?SOL_BG:SOL_DIM);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(8,12,&FONT_XS,"HOLD HOME   MAIN MENU",SOL_DIM);
    sol_footer("SELECT  BROWSE      SEL  OPEN      HOME  BACK");
    sol_blit(0,176);
}

static void draw_mixer(void) {
    char buf[12];
    cv_begin(240,136,SOL_BG);
    for (unsigned i=0;i<9;i++) {
        int x=8+(i%3)*76, y=2+(i/3)*36;
        SolChannel c=scene.ch[i];
        unsigned focus=selected==i;
        uint16_t box=focus?SOL_MINT:SOL_TILE;
        cv_rect(x,y,72,32,box);
        if (focus) cv_rect(x+2,y+2,68,28,SOL_BG);
        if (c.tuning || c.shape) {
            cv_text(x+4,y+7,&FONT_XS,pitch_label(sol_pitch(&c,i,0),buf+12),c.on?SOL_INK:SOL_DIM);
            if (c.tuning==1 || c.tuning==2) cv_text(x+48,y+7,&FONT_XS,"+",SOL_MINT);
        } else {
            cv_text(x+7,y+5,&FONT_B,sol_num(sol_hz[i],buf+12),c.on?SOL_INK:SOL_DIM);
            cv_text(x+35,y+7,&FONT_XS,"Hz",SOL_DIM);
        }
        cv_rect(x+58,y+10,6,6,c.on?SOL_MINT:SOL_DIM);
        if (!c.on) cv_rect(x+59,y+11,4,4,focus?SOL_BG:SOL_TILE);
        if (c.on && c.level) cv_rect(x+6,y+24,(c.level*60+99)/100,2,SOL_MINT);
    }
    const char *labels[]={"K1  LEVEL","K2  0.1 Hz","K3  MS","K4  SEED"};
    for (int k=0;k<4;k++) cv_text(8+k*57,115,&FONT_XS,labels[k],SOL_DIM);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    SolChannel c=scene.ch[selected];
    unsigned vals[]={c.level,c.depth,sol_ms[c.step],c.seed};
    for (int k=0;k<4;k++) cv_text(8+k*57,1,&FONT_M,sol_num(vals[k],buf+12),SOL_INK);
    sol_footer("");
    if (!notice[0]) {
        int x=cv_text(8,44,&FONT_XS,"ALGO",SOL_DIM);
        x=cv_text(x+5,44,&FONT_XS,sol_num(sol_seconds[scene.duration],buf+12),SOL_INK);
        cv_text(x+2,44,&FONT_XS,"s",SOL_INK);
        x=cv_text(82,44,&FONT_XS,slot<N_USER?"U":"F",SOL_MINT);
        cv_text(x+1,44,&FONT_XS,sol_num(slot%32+1,buf+12),SOL_MINT);
        sol_right(232,44,&FONT_XS,profile_names[fx.profile>>3],SOL_INK);
        cv_text(120,44,&FONT_XS,"SEL  KEYS",SOL_DIM);
    }
    sol_blit(0,176);
}
