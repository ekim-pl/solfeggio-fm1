/* SPDX-License-Identifier: MPL-2.0
 * RAM-only render test. M-Flasher run-ram and m-bootloader SPEC section 10.
 * No flash driver, audio device, clock switching, MIDI or memory commands.
 * Every accepted request returns exactly 16 bytes of results. */
#include "render.h"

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
        mix_mask(mask);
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
