/* SPDX-License-Identifier: MPL-2.0
 * RAM-only USB Link trial. Scripted local inputs, no persistent storage,
 * no codec. Only the diagnostic build has this timed GLO/PLAY sequence. */
#include <stdint.h>
#include "../app/app.h"
#define RAMFN __attribute__((noinline))
#include "memory.h"
#define FELUCCA_ID "SOL-1 LINK RAM"
#define FM1B_BUILD 0x52414D31u /* RAM1, distinct from any release */
/* Drawing is unreachable. Leave these undefined so linking UI code fails. */
extern const int FONT_B,FONT_XS,FONT_M;
int RGB(int,int,int);
void cv_begin(int,int,int);
void cv_blit(int,int);
void cv_rect(int,int,int,int,int);
int cv_text(int,int,const int *,const char *,int);
#include "../app/app.c"

static void receive_byte(uint8_t b);
#define FELUCCA_SYSEX_BYTE(b) receive_byte(b)
#define FELUCCA_USB_PRODUCT "SOL-1 LINK RAM"
#include "board.h"

int memcmp(const void *x,const void *y,size_t n) {
    const uint8_t *a=x,*b=y;
    for (size_t i=0;i<n;i++) if (a[i]!=b[i]) return a[i]-b[i];
    return 0;
}
int plat_store_size(uint32_t obj) { return -1; }
int plat_store_load(uint32_t obj,void *dst,uint32_t len) { return -1; }
int plat_store_save(uint32_t obj,const void *src,uint32_t len) { return -1; }
int plat_midi_in(uint32_t *pkt,int *port) { return 0; }
static uint32_t buttons,late;
uint32_t plat_buttons(void) { return buttons; }
uint32_t plat_keys(void) { return 0; }
int32_t plat_enc(int role) { return 0; }
uint32_t plat_ms(void) { return fm1_ms; }
uint32_t plat_xruns(void) { return late; } /* simulated slot misses, no DAC */
void plat_usb_audio_stats(plat_usb_audio_stats_t *s) {
    uint32_t f=irq_save();
    *s=(plat_usb_audio_stats_t){
        .in_packets=uac.pkts,.in_underruns=uac.underruns,.in_overruns=uac.overruns,
        .in_missed=uac.missed,.in_stalls=uac.stalls,.in_alt=uac.alt
    };
    irq_restore(f);
}

/* ISR assembles one bounded request. Publish only complete SysEx bodies.
 * No pending input crosses either GLO transition. */
static uint8_t body[100];
static unsigned used,collecting;
static volatile unsigned pending;
static void receive_byte(uint8_t b) {
    if (pending) return;
    if (b==0xf0) { collecting=1; used=0; return; }
    if (!collecting) return;
    if (b==0xf7) {
        collecting=0;
        RING_PUBLISH();
        pending=used;
    } else if (b>=128 || used==sizeof body) collecting=0;
    else body[used++]=b;
}

int plat_sysex_send(const uint8_t *bytes,uint32_t n) {
    uint32_t f=irq_save();
    int ok=midi_out_room()>=(n+2)/3;
    if (ok) {
        for (unsigned i=0;i<n;i+=3) {
            unsigned left=n-i;
            uint32_t pkt=left>3?4:4+left;
            for (unsigned k=0;k<3 && k<left;k++)
                pkt|=(uint32_t)bytes[i+k]<<(8+8*k);
            midi_out_event(pkt);
        }
    }
    irq_restore(f);
    return ok?0:-1;
}

static void tap(unsigned button) {
    buttons=1u<<button;
    app_input_only();
    buttons=0;
    app_input_only();
    if (button==B_GLO) {
        uint32_t f=irq_save();
        collecting=pending=0;
        irq_restore(f);
    }
}
static void prepare(void) { app_init(); }

enum { EDIT=1200, PLAY=4600, ONLINE=PLAY+800, STOP=ONLINE+10336, END=STOP+1400 };
static int32_t block[APP_BLOCK*2];
static const int32_t silence[APP_BLOCK*2]={0};
static void trial(void) {
    uint32_t start=fm1_ticks(),next=start;
    for (unsigned i=0;i<END;i++) {
        while ((int32_t)(fm1_ticks()-next)<0) {}
        next+=UA_TPF*APP_BLOCK;
        fm1_wdt_feed();
        uint32_t elapsed=fm1_ticks()-start;
        if (elapsed>110u*24000000u) break;
        fm1_ms=elapsed/24000u;
        usb_retry(fm1_ms);
        if (i==EDIT || i==ONLINE) tap(B_GLO);
        if (i==PLAY) {
            tap(B_GLO);
            factory_scene(N_FACTORY-1,&scene,&fx);
            publish_scene(1);
            tap(B_PLAY);
        }
        if (i==STOP) tap(B_PLAY);
        uac_render_start();
        if (i>=PLAY && i<STOP) app_render(block,APP_BLOCK,4096);
        uac_tap(silence,APP_BLOCK);
        unsigned n=pending;
        if (n) {
            RING_PUBLISH();
            app_sysex(body,n);
            RING_PUBLISH();
            pending=0;
        }
        if ((int32_t)(fm1_ticks()-next)>=0) late++;
    }
}
