/* SPDX-License-Identifier: MPL-2.0
 * FM-1 Flasher uses BS (Auto's first probe) and FS, both native 7-bit
 * SysEx. Queue complete packets in the same row arena as fm1-base.
 * The length byte includes itself. Keep packets below the Link reserve. */
#pragma once

static int flasher_request(const uint8_t *p,unsigned n) {
    if (!screen_status || (n!=4 && n!=6) || p[0]!=125 || p[2]!='S') return 0;
    unsigned protocol;
    if (n==6 && p[1]=='B' && p[3]==0 && p[4]==2) protocol=LCD_BS;
    else if (n==4 && p[1]=='F') protocol=LCD_FS;
    else return 0;
    if (p[n-1]>1 || !plat_usb_alive()) return 0;
    screen_expire();
    if (screen_status!=SCREEN_LIVE || p[n-1]) {
        screen_reset(SCREEN_LIVE);
        screen.protocol=protocol;
        screen.session=plat_usb_session();
    }
    if (screen.protocol==protocol) {
        screen.heard=plat_ms();
        screen.hello=protocol==LCD_BS;
    }
    return 1;
}

/* Each BS rectangle starts with a fresh palette. A literal or palette
 * index paints the first pixel. Run lengths describe the remaining ones. */
static unsigned bs_run(uint8_t *out,uint16_t *palette,unsigned rgb,unsigned count) {
    unsigned hash=((rgb>>11)*3+((rgb>>5)&63)*5+(rgb&31)*7)&63;
    unsigned n=0;
    if (palette[hash]==rgb) out[n++]=hash;
    else {
        palette[hash]=rgb;
        out[n++]=112+(rgb>>14);
        out[n++]=(rgb>>7)&127;
        out[n++]=rgb&127;
    }
    if (count>33) {
        out[n++]=96+((count-34)>>7);
        out[n++]=(count-34)&127;
    } else if (count>1) out[n++]=64+count-2;
    return n;
}

static void flasher_row(const uint16_t *px,unsigned y,unsigned x,unsigned limit) {
    /* Worst case is FS: 240 one-pixel runs and eight 11-byte envelopes.
       BS needs at most 3 bytes per pixel and eight 15-byte envelopes. */
    const int bs=screen.protocol==LCD_BS;
    while (x<limit) {
        uint8_t *r=screen_q+screen.used;
        uint16_t palette[64]={0};
        unsigned start=x,k=bs?14:10;
        r[1]=0xf0; r[2]=125; r[3]=bs?'B':'F'; r[4]='S'; r[5]=bs?2:1;
        r[6]=(bs?x:y)&127; r[7]=(bs?x:y)>>7;
        r[8]=(bs?y:x)&127; r[9]=(bs?y:x)>>7;
        while (x<limit && k+5<144) {
            unsigned c=px[x],end=x+1;
            while (end<limit && px[end]==c && (bs || end-x<127)) end++;
            unsigned rgb=((c&255)<<8)|(c>>8);
            if (bs) k+=bs_run(r+k,palette,rgb,end-x);
            else {
                r[k++]=end-x;
                r[k++]=rgb&127; r[k++]=(rgb>>7)&127; r[k++]=rgb>>14;
            }
            x=end;
        }
        if (bs) {
            r[10]=(x-start)&127; r[11]=(x-start)>>7; r[12]=1; r[13]=0;
        }
        r[k++]=0xf7;
        r[0]=k;
        screen.used+=k;
    }
}

static void screen_lamps(unsigned buttons,unsigned keys,unsigned dim_b,unsigned dim_k) {
    if (screen_status!=SCREEN_LIVE || screen.protocol==LCD_BS) return;
    if (buttons&LED_PLAY_GREEN) buttons|=1u<<B_PLAY;
    unsigned next[]={buttons&0x3fff,keys,dim_b&~buttons&0x3fff,dim_k&~keys};
    if (!screen.lamps_valid || memcmp(screen.lamps,next,sizeof next)) {
        memcpy(screen.lamps,next,sizeof next);
        screen.lamps_valid=screen.lamps_dirty=1;
    }
}

static unsigned flasher_lamps(uint8_t *wire) {
    uint8_t body[27]={0};
    for (unsigned i=0;i<2;i++) {
        unsigned b=screen.lamps[2*i],keys=screen.lamps[2*i+1];
        if (screen.protocol==LCD_FS) {
            /* FS numbers OCT- and OCT+ before FX. */
            b=((b<<2)|(b>>12))&0x3fff;
            for (unsigned j=0;j<4;j++) wire[5+6*i+j]=(keys>>(7*j))&127;
            wire[9+6*i]=b&127; wire[10+6*i]=b>>7;
        } else {
            uint8_t *p=body+15+6*i;
            p[0]=b; p[1]=b>>8;
            for (unsigned j=0;j<4;j++) p[2+j]=keys>>(8*j);
        }
    }
    if (screen.protocol==LCD_BASE) return screen_pack(wire,0x53,body,sizeof body);
    wire[0]=0xf0; wire[1]=125; wire[2]='F'; wire[3]='S'; wire[4]=5; wire[17]=0xf7;
    return 18;
}
