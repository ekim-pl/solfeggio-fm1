/* SPDX-License-Identifier: MPL-2.0
 * RAM-only USB Link trial. Scripted local inputs, no persistent storage,
 * no codec. Only the diagnostic build has this timed GLO/PLAY sequence. */
#include <stdint.h>
#define SOL_NO_SCREEN
#define SOL_LINK_TRIAL 1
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

#define FELUCCA_USB_PRODUCT "SOL-1 LINK RAM"
#include "io.h"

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
