/* SPDX-License-Identifier: MPL-2.0
 * LCD mirror for fm1-base and FM-1 Flasher.
 * Called only from the main loop. Never borrow the LCD DMA buffer after blit. */
#pragma once
#include "../core/include/diagnostics.h"

enum { SCREEN_OFF, SCREEN_READY, SCREEN_LIVE };
static unsigned screen_status;
enum { LCD_BASE, LCD_FS, LCD_BS };
#ifdef SOL_NO_SCREEN
#define sol_blit cv_blit
#else
/* Queue a batch of compressed row fragments, not a second framebuffer.
 * Base records contain length, command, x, y, width, height, seq, colour data.
 * Native FS/BS records contain length and a complete SysEx message.
 * Reserve space for Link replies in the shared SysEx ring. */
#ifdef SOL_AUTOMATION
enum { SCREEN_CAP=20480, SCREEN_TILES=8 };
/* One outstanding DASH request. This is separate from the LCD session,
   which may reset its row cache without revoking DASH permission. */
static struct { uint32_t session,at; unsigned pending,id; } dash;
static int display_flush(void);
#else
/* The stand-alone RAM probe has no extended control pages. */
enum { SCREEN_CAP=16384, SCREEN_TILES=1 };
#endif
enum { SCREEN_CODE=128, SCREEN_ROW_MAX=800, FLASHER_ROW_MAX=1100 };
static uint8_t screen_q[SCREEN_CAP] PLAT_POOL;
static struct {
    uint32_t session,heard,read,used,hash[240][SCREEN_TILES];
    uint8_t seq,again,hello,protocol,sync,lamps_valid,lamps_dirty;
    unsigned lamps[4];
} screen;

static void screen_reset(unsigned state) {
#ifdef SOL_AUTOMATION
    viewer_release();
    viewer_seen=0;
    if (state==SCREEN_OFF) dash.pending=display_allowed=display_sent=meter_request=0;
#endif
    memset(&screen,0,sizeof screen);
    screen_status=state;
    redraw=1;
}
static void screen_expire(void) {
    unsigned timeout=screen.protocol==LCD_BASE?6000u:3000u;
    if (screen_status==SCREEN_LIVE &&
        (!plat_usb_alive() || screen.session!=plat_usb_session() || plat_ms()-screen.heard>=timeout))
        screen_reset(SCREEN_READY);
}

/* fm1-base packs the header, payload and checksum together, LSB first. */
static unsigned screen_pack(uint8_t *wire,unsigned cmd,const uint8_t *body,unsigned n) {
    uint32_t acc=0,bits=0,sum=0,w=0;
    uint8_t header[]={0,89,cmd,n,0,0};
    wire[w++]=0xf0;
    for (unsigned i=0;i<n+7;i++) {
        unsigned b;
        if (i<6) b=header[i];
        else if (i==n+6) b=(uint8_t)~sum;
        else { b=body[i-6]; sum+=b; }
        acc|=b<<bits;
        bits+=8;
        while (bits>=7) {
            wire[w++]=acc&127;
            acc>>=7;
            bits-=7;
        }
    }
    if (bits) wire[w++]=acc;
    wire[w++]=0xf7;
    return w;
}

#ifdef SOL_AUTOMATION
#include "flasher.h"
#endif
static int screen_request(const uint8_t *p,unsigned n) {
#ifdef SOL_AUTOMATION
    if (flasher_request(p,n)) return 1;
#endif
    if (n!=10 || p[0]!=0 || screen_status==SCREEN_OFF) return 0;
    uint8_t wire[12],op;
    for (op=0;op<=2;op++) {
        screen_pack(wire,0x50,&op,1);
        if (!memcmp(wire+1,p,n)) break;
    }
    if (op>2 || !plat_usb_alive()) return 0;
    screen_expire();
    if (screen.protocol!=LCD_BASE && op!=2) return 1;
    if (!op) screen_reset(SCREEN_READY);
    else {
        if (screen_status!=SCREEN_LIVE || op==2) {
            uint8_t seq=screen.seq;
            screen_reset(SCREEN_LIVE);
            screen.seq=seq;
            screen.session=plat_usb_session();
        }
        screen.heard=plat_ms();
    }
    screen.hello=1;
    return 1;
}

/* Literal runs of up to 64 and repeats of up to 128. Each fragment
 * restarts its colour. Worst case 720 data bytes plus six headers. */
static void screen_row(const uint16_t *px,unsigned y) {
    /* Send a single span bounded by the first and last changed tile.
       Keep the old hashes until the queue can accept the whole span. */
    enum { WIDTH=240/SCREEN_TILES };
    uint32_t next[SCREEN_TILES];
    unsigned x=240,limit=0;
    for (unsigned tile=0;tile<SCREEN_TILES;tile++) {
        uint32_t hash=2166136261u;
        for (unsigned i=0;i<WIDTH;i++) hash=(hash^px[tile*WIDTH+i])*16777619u;
        next[tile]=hash?hash:1;
        if (screen.hash[y][tile]!=next[tile]) {
            if (!limit) x=tile*WIDTH;
            limit=(tile+1)*WIDTH;
        }
    }
    if (!limit) return;
    if (SCREEN_CAP-screen.used<(screen.protocol==LCD_BASE?SCREEN_ROW_MAX:FLASHER_ROW_MAX)) { screen.again=1; return; }
    memcpy(screen.hash[y],next,sizeof next);
#ifdef SOL_AUTOMATION
    if (screen.protocol!=LCD_BASE) { flasher_row(px,y,x,limit); return; }
#endif
    const unsigned span=limit-x;
    while (x<limit) {
        uint8_t *r=screen_q+screen.used;
        unsigned start=x,k=7;
#ifdef SOL_AUTOMATION
        /* The standard viewer resets its 64-entry RGB565 dictionary at
           every rectangle, so each fragment is independently decodable. */
        uint16_t cache[64]={0};
#endif
        r[1]=0x51; r[2]=x; r[3]=y; r[5]=1;
        while (x<limit && k+5<=7+SCREEN_CODE) {
            unsigned c=px[x],end=x+1;
            while (end<limit && px[end]==c) end++;
            unsigned count=end-x;
            unsigned extra=0;
#ifdef SOL_AUTOMATION
            unsigned rgb=((c&255u)<<8)|(c>>8);
            unsigned index=(rgb*40503u>>10)&63u;
            if (count!=span && cache[index]==c) {
                r[k++]=0x80u|index;
                extra=count-1;
            } else
#endif
            {
                if (count==span) r[1]=0x52;
                else {
                    unsigned run=count>64?64:count;
                    r[k++]=0xc0u|(run-1);
                    extra=count-run;
#ifdef SOL_AUTOMATION
                    cache[index]=c;
#endif
                }
                r[k++]=c&255; r[k++]=c>>8;
            }
            if (extra>128) { r[k++]=127; extra-=128; }
            if (extra) r[k++]=extra-1;
            x=end;
        }
        r[4]=x-start;
        r[0]=k;
        screen.used+=k;
    }
}

static void sol_blit(unsigned x,unsigned y) {
    if (screen_status==SCREEN_LIVE && !x && cv_w==240 && y+cv_h<=240)
        for (unsigned i=0;i<cv_h;i++) screen_row(cv_px+240*i,y+i);
    cv_blit(x,y);
}

static int screen_send(void) {
    if (!screen.hello && !screen.sync && !screen.lamps_dirty && screen.read==screen.used) return 0;
    /* Keep a full Link reply free. The RAM trial has a smaller, dedicated
     * MIDI queue and never accepts Studio requests during its demo. */
    unsigned room=plat_sysex_room();
#ifndef SOL_SCREEN_TRIAL
    if (room<SOL_RUN_SIZE+2) return 0;
    room-=SOL_RUN_SIZE+2;
#endif
    if (room<15) return 0;
    uint8_t wire[164];
    uint8_t hello[]={1,screen_status==SCREEN_LIVE,239,239};
    uint8_t *r=screen_q+screen.read;
    unsigned n;
#ifdef SOL_AUTOMATION
    if (screen.protocol==LCD_BS) {
        static const uint8_t info[]={0xf0,125,'B','S',1,2,112,1,112,1,0,0xf7};
        static const uint8_t sync[]={0xf0,125,'B','S',3,0xf7};
        if (screen.hello) {
            if (plat_sysex_send(info,sizeof info)) return 0;
            screen.hello=0;
            return 1;
        }
        if (screen.sync) {
            if (plat_sysex_send(sync,sizeof sync)) return 0;
            screen.sync=0;
            return 1;
        }
    }
    /* Mirror v1 grants pixels only. Advertise remote input and dim LEDs
       (v4) exclusively after the second physical K3 step. */
    if (control) hello[0]=4;
    if (!screen.hello && screen.lamps_dirty) {
        n=flasher_lamps(wire);
        if (room<n || plat_sysex_send(wire,n)) return 0;
        screen.lamps_dirty=0;
        return 1;
    }
    if (screen.protocol!=LCD_BASE) {
        n=r[0]-1;
        if (room<n || plat_sysex_send(r+1,n)) return 0;
    } else
#endif
    {
        if (screen.hello) n=screen_pack(wire,0x50,hello,sizeof hello);
        else {
            r[6]=screen.seq;
            n=screen_pack(wire,r[1],r+2,r[0]-2);
        }
        if (room<n || plat_sysex_send(wire,n)) return 0;
        if (screen.hello) { screen.hello=0; return 1; }
        screen.seq++;
    }
    screen.read+=r[0];
    if (screen.read==screen.used) {
        screen.read=screen.used=0;
        /* A full image can take multiple batches. BS publishes the pending
           pixels on SYNC, so finish the skipped rows before committing. */
        if (screen.protocol==LCD_BS && !screen.again) screen.sync=1;
        if (screen.again) { screen.again=0; redraw=1; }
    }
    return 1;
}

void app_loop(void) {
#ifdef SOL_AUTOMATION
    poll_live_keys();
#endif
    if (!screen_status) return;
    screen_expire();
#ifdef SOL_AUTOMATION
    if (dash.pending && display_flush()) return;
    /* Short solid runs can share a USB frame. Bound the work on a busy
       loop and recheck room for a full Link reply before each fragment. */
    for (unsigned i=0;i<3 && screen_send();i++) {}
#else
    screen_send();
#endif
}
#endif


static void sol_leds(unsigned b,unsigned k) {
#ifdef SOL_AUTOMATION
    screen_lamps(b,k,0,0);
#endif
    plat_leds(b,k);
}
#ifdef SOL_AUTOMATION
static void sol_lights(unsigned b,unsigned k,unsigned db,unsigned dk,int glow) {
    screen_lamps(b,k,db,dk);
    plat_lights(b,k,db,dk,glow);
}
#endif
