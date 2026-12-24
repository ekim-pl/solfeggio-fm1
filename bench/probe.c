/* SPDX-License-Identifier: MPL-2.0
 * RAM-only render test. M-Flasher run-ram and m-bootloader SPEC section 10.
 * No flash driver, audio device, clock switching, MIDI or memory commands.
 * Every accepted request returns exactly 16 bytes of results. */
#include <stdint.h>
#include "../app/app.h"
#include "fastmath.h"
#define SOL_SINE(t) fm_sin_turns(t)
#include "../core/include/effects.h"

#ifdef PLAT_HOST
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <time.h>
uint32_t plat_ticks24(void) {
    return (uint32_t)((uint64_t)clock()*24000000u/CLOCKS_PER_SEC);
}
#else
#include <stddef.h>
int memcmp(const void *,const void *,size_t);
#include "fm1_time.h"
#include "fm1_clock.h"
uint32_t plat_ticks24(void) { return fm1_ticks(); }
void *memset(void *dst,int c,size_t n) {
    uint8_t *d=dst;
    while (n--) *d++=(uint8_t)c;
    return dst;
}
void *memcpy(void *dst,const void *src,size_t n) {
    uint8_t *d=dst;
    const uint8_t *s=src;
    while (n--) *d++=*s++;
    return dst;
}
#endif

/* Only the app's F32 factory preset and render path are linked. */
static SolScene scene;
static SolFx fx,controls[2];
static SolPlan plans[2];
static SolEngine synth;
static volatile unsigned playing,published,linked;
static unsigned rendered_revision,nine_layers[2];
static int sol_flash_allowed;
#include "../app/store.h"
int plat_usb_audio_rec(void) { return 0; }
void plat_usb_audio_stats(plat_usb_audio_stats_t *s) { memset(s,0,sizeof *s); }
uint32_t plat_xruns(void) { return 0; }
#include "../app/transport.h"

static int32_t block[APP_BLOCK*2];
static unsigned ready;
static void prepare(void) {
    reset_transport();
    factory_scene(N_FACTORY-1,&scene,&fx);
    sol_prepare_fx(&plans[0],&scene,&fx,44100);
    controls[0]=fx;
    nine_layers[0]=1;
    published=2;
    play_toggle();
    ready=1;
}

static uint32_t fingerprint(void) {
    uint32_t sum=0;
    for (unsigned i=0;i<APP_BLOCK*2;i++)
        sum=((sum<<5)|(sum>>27))^(uint32_t)block[i];
    return sum;
}

static void put32(uint8_t *p,uint32_t v) {
    for (int i=3;i>=0;i--) { p[i]=(uint8_t)v; v>>=8; }
}
typedef int (*Send)(void *,unsigned);
typedef int (*Handler)(const uint8_t *,uint8_t *);
typedef struct { Send send,receive; Handler *install; } Rom;
static Send reply;

static int handle(const uint8_t *cmd,uint8_t *answer) {
    const uint8_t *c=cmd+15;
    if (cmd[8]!=16 || cmd[9] || cmd[10] || cmd[11] || !(cmd[12]&128) ||
        c[0]!=0xfc || c[1]<0x60 || c[1]>0x69) return 0;
    memset(answer,0,16);
    answer[0]=0xfc;
    answer[1]=c[1];
    answer[2]=1;
    if (c[1]==0x60) {
        prepare();
        put32(answer+4,0x534f4c31u);
        put32(answer+8,APP_BLOCK);
        put32(answer+12,plans[0].length);
    } else if (c[1]==0x69) {
#ifndef PLAT_HOST
        /* Read-only clock context. Never change CPU speed under USB ROM. */
        put32(answer+4,CLK_SYS_CON & 255);
        put32(answer+8,CLK_MUX_CON);
        put32(answer+12,fm1_clock_is_stock());
#endif
    } else if (ready) {
        unsigned mask=c[1]-0x61;
        controls[0].noise=mask&1?fx.noise:0;
        controls[0].delay=mask&2?fx.delay:0;
        controls[0].reverb=mask&4?fx.reverb:0;
        run_stats.peak[mask]=0;
        app_render(block,APP_BLOCK,4096);
        put32(answer+4,active_blocks);
        put32(answer+8,run_stats.peak[mask]);
        put32(answer+12,fingerprint());
    } else answer[3]=1;
    reply(answer,16);
    return 1;
}

#ifdef PLAT_HOST
static int print_reply(void *p,unsigned n) {
    for (unsigned i=0;i<n;i++) printf("%02x",((uint8_t*)p)[i]);
    puts("");
    return 0;
}
int main(void) {
    uint8_t cmd[31]={[8]=16,[12]=128,[14]=16,[15]=0xfc},a[16];
    reply=print_reply;
    unsigned op;
    while (scanf("%x",&op)==1) {
        if (op<0xfc60 || op>0xfc69) return 1;
        cmd[16]=(uint8_t)op;
        if (!handle(cmd,a)) return 1;
    }
    return 0;
}
#else
extern uint8_t _work_begin[],_work_end[];
__attribute__((section(".entry"),used))
int probe_entry(Rom *api) {
    memset(_work_begin,0,(uintptr_t)_work_end-(uintptr_t)_work_begin);
    fm1_time_init();
    reply=api->send;
    *api->install=handle;
    return 0;
}
#endif
