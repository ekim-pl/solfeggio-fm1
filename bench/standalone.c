/* SPDX-License-Identifier: MPL-2.0
 * Non-returning RAM trial. USB goes down before the clock changes. No
 * codec, panel, storage, updater, Link or ROM services in this program. */
#define SOL_BENCH_UAC 1
/* Everything is already in RAM. Permit dead stripping of the flash driver. */
#define RAMFN __attribute__((noinline))
#include "render.h"
#include "fm1_sys.h"
#include "fm1_timer.h"

#define HALF_FRAMES APP_BLOCK
#define FELUCCA_OTA 0
#define FELUCCA_USB_PRODUCT "SOL-1 RAM"
#define FELUCCA_USB_MANUFACTURER "ekim-pl"
#define FELUCCA_UAC 1
#define FELUCCA_UAC_DEEP FM1B_UAC_DEEP
#define FELUCCA_UAC_RING_ATTR PLAT_POOL
#define FELUCCA_UAC_48K 0
#define FELUCCA_UAC_OUT 0
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#include "usb.c"

int plat_usb_audio_rec(void) { return uac_capturing(); }
static void fm1_fault(const fm1_crash_t *c) { (void)c; fm1_reboot(); }
void fm1_alnk0_irq(void) {}
extern void isr_timer5(void);
void fm1_timer5_irq(void) {
    static unsigned sub;
    fm1_timer5_ack();
    if (++sub==5) { sub=0; usb_poll(); }
}

enum { PRE=1200, BLOCKS=10336, POST=860 };
static const uint32_t expected[]={
#include "expected.inc"
};
_Static_assert(sizeof expected/sizeof *expected==800,"bad fixture");
static const int32_t silence[APP_BLOCK*2]={0};
static uint32_t mismatch,late,outer_peak,checked;
typedef struct { uint32_t packets,under,over,missed,stalls; } Usb;
static Usb counters(void) {
    uint32_t flags=irq_save();
    Usb v={uac.pkts,uac.underruns,uac.overruns,uac.missed,uac.stalls};
    irq_restore(flags);
    return v;
}

/* Bench-only outbound SysEx. Unsigned 32-bit words, low septet first. */
static void report(Usb before,Usb after,uint32_t elapsed) {
    uint32_t data[]={
        fm1_clock_khz(),active_blocks,run_stats.nine,run_stats.all_fx,run_stats.capture,
        checked,mismatch,over_budget,late,outer_peak,elapsed,
        after.packets-before.packets,after.under-before.under,after.over-before.over,
        after.missed-before.missed,after.stalls-before.stalls,
        run_stats.peak[0],run_stats.peak[1],run_stats.peak[2],run_stats.peak[3],
        run_stats.peak[4],run_stats.peak[5],run_stats.peak[6],run_stats.peak[7]
    };
    uint8_t bytes[7+5*(sizeof data/sizeof *data)+2]={0xf0,0x7d,'S','O','L','B',1};
    _Static_assert(sizeof bytes<=3*MQ,"message too long");
    unsigned n=7,sum=0;
    for (unsigned i=0;i<sizeof data/sizeof *data;i++)
        for (unsigned shift=0;shift<32;shift+=7) {
            bytes[n]=(data[i]>>shift)&127;
            sum+=bytes[n++];
        }
    bytes[n++]=(-sum)&127;
    bytes[n++]=0xf7;
    uint32_t flags=irq_save();
    if (midi_out_room()>=(n+2)/3) {
        for (unsigned i=0;i<n;i+=3) {
            unsigned left=n-i;
            uint32_t pkt=left>3?4:4+left;
            for (unsigned k=0;k<3 && k<left;k++)
                pkt|=(uint32_t)bytes[i+k]<<(8+8*k);
            midi_out_event(pkt);
        }
    }
    irq_restore(flags);
}

static void trial(void) {
    Usb before={0},after={0};
    uint32_t start=0,elapsed=0,next=fm1_ticks();
    /* Match the BSP I2S cadence, not the nominal USB sample rate. */
    const uint32_t period=UA_TPF*APP_BLOCK;
    for (unsigned i=0;i<PRE+BLOCKS+POST;i++) {
        while ((int32_t)(fm1_ticks()-next)<0) {}
        uint32_t slot=next;
        next+=period;
        fm1_wdt_feed();
        fm1_ms=fm1_ticks()/24000u;
        usb_retry(fm1_ms);
        if (i==PRE) { before=counters(); start=slot; }
        if (i==PRE+BLOCKS) { after=counters(); elapsed=fm1_ticks()-start; }
        uac_render_start();
        if (i>=PRE && i<PRE+BLOCKS) {
            unsigned b=i-PRE;
            mix_mask(b<32 || b>=800 ? 7 : (b-32)/96);
            app_render(block,APP_BLOCK,4096);
            if (b<800) {
                checked++;
                if (fingerprint()!=expected[b]) mismatch++;
            }
        }
        uac_tap(silence,APP_BLOCK);
        if (i>=PRE && i<PRE+BLOCKS) {
            uint32_t duration=fm1_ticks()-slot;
            if (duration>outer_peak) outer_peak=duration;
            if (duration>=next-slot) late++;
        }
        if (i>=PRE+BLOCKS && (i-PRE-BLOCKS)%86==0)
            report(before,after,elapsed);
        /* Bound the run even if a block takes much longer than expected. */
        if (i>=PRE && fm1_ticks()-start>70000000u*24u) break;
    }
}

extern uint8_t _work_begin[],_work_end[];
void fm1_cstart(void) {
    fm1_time_init();
    fm1_usb_off();
    fm1_mailbox_clear();
    fm1_wdt_arm(0x0b);
    memset(_work_begin,0,(uintptr_t)_work_end-(uintptr_t)_work_begin);
    fm1_irq_init();
    fm1_delay_ms(200);
    fm1_vdc14_raise(7);
    fm1_sysvdd_raise(15);
    if (fm1_vdc14()!=7u || fm1_sysvdd()!=15u) fm1_reboot();
    fm1_power_stock();
    if (fm1_clock_stock()<0 || fm1_clock_khz()!=360000u) fm1_reboot();
    prepare();
    usb_start();
    fm1_timer5_start(isr_timer5,4);
    fm1_irq_enable_all();
    trial();
    fm1_irq_off();
    usb_detach();
    fm1_delay_ms(200);
    fm1_reboot();
}
