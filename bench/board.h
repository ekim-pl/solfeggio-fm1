/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "fm1_sys.h"
#include "fm1_timer.h"

#define HALF_FRAMES APP_BLOCK
#define FELUCCA_OTA 0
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
#ifndef SOL_PANEL_TRIAL
void fm1_alnk0_irq(void) {}
#endif
extern void isr_timer5(void);
void fm1_timer5_irq(void) {
    static unsigned sub;
    fm1_timer5_ack();
#ifdef SOL_PANEL_TRIAL
    fm1_input_tick();
    scan_ticks++;
#endif
    if (++sub==5) { sub=0; usb_poll(); }
}

static void prepare(void);
static void trial(void);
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
#ifdef SOL_PANEL_TRIAL
    start_silent_dma();
#endif
    fm1_irq_enable_all();
    trial();
    fm1_irq_off();
#ifdef SOL_PANEL_TRIAL
    stop_silent_dma();
#endif
    usb_detach();
    fm1_delay_ms(200);
    fm1_reboot();
}
