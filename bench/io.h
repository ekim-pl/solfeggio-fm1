/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static void receive_byte(uint8_t b);
#define FELUCCA_SYSEX_BYTE(b) receive_byte(b)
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
#ifndef SOL_PANEL_TRIAL
static uint32_t buttons,late;
uint32_t plat_buttons(void) { return buttons; }
uint32_t plat_keys(void) { return 0; }
int32_t plat_enc(int role) { return 0; }
#endif
uint32_t plat_ms(void) { return fm1_ms; }
#ifndef SOL_PANEL_TRIAL
uint32_t plat_xruns(void) { return late; } /* simulated slot misses, no DAC */
#endif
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
