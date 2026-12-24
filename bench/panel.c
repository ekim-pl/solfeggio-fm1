/* SPDX-License-Identifier: MPL-2.0
 * RAM-only panel and I2S trial. Rendered data stays in scratch memory.
 * The actual DMA buffer stays zero throughout. No flash or remote keys. */
#include <stdint.h>
#ifdef SOL_COMBINED_TRIAL
#define SOL_SCREEN_TRIAL
#endif
#ifndef SOL_SCREEN_TRIAL
#define SOL_NO_SCREEN
#endif
#include "../app/app.h"
#ifdef SOL_COMBINED_TRIAL
#define FELUCCA_ID "SOL-1 MVP RAM"
#define FM1B_BUILD 0x52414D34u
#elif defined(SOL_SCREEN_TRIAL)
#define FELUCCA_ID "SOL-1 SCREEN RAM"
#define FM1B_BUILD 0x52414D33u
#else
#define FELUCCA_ID "SOL-1 PANEL RAM"
#define FM1B_BUILD 0x52414D32u
#endif
#define SOL_PANEL_TRIAL 1
#ifdef PLAT_HOST
#include <stdio.h>
#include <string.h>
static void lcd_sync(void) {}
#else
#define RAMFN __attribute__((noinline))
#include "memory.h"
#include "fm1_input.h"
#include "fm1_audio.h"
#include "fm1_lcd_hw.h"
#define FM1B_LCD_PANEL 1
#include "../base/device/lcd.c"
#endif

/* Validate strip positions and hash the start screen in transmission order.
 * This observes the DMA source, not a readback from the glass. */
static uint32_t digest=2166136261u,rows,bad_layout,frames;
static void panel_blit(uint32_t x,uint32_t y,uint32_t w,uint32_t h,const uint16_t *px) {
    if (x || y!=rows || w!=240 || !h || y+h>240) { bad_layout++; return; }
    if (!frames)
        for (unsigned i=0;i<w*h;i++) digest=(digest^px[i])*16777619u;
#ifndef PLAT_HOST
    lcd_blit(x,y,w,h,px);
#endif
    rows+=h;
    if (rows==240) { frames++; rows=0; }
}
#define lcd_blit panel_blit
#include "../base/device/gfx.c"
#undef lcd_blit
#include "../app/app.c"

#ifdef PLAT_HOST
uint32_t plat_ms(void) { return 0; }
uint32_t plat_ticks24(void) { return 0; }
uint32_t plat_cpu_pct(void) { return 0; }
uint32_t plat_xruns(void) { return 0; }
uint32_t plat_buttons(void) { return 0; }
uint32_t plat_keys(void) { return 0; }
int32_t plat_enc(int role) { return 0; }
int plat_store_size(uint32_t obj) { return -1; }
int plat_store_load(uint32_t obj,void *dst,uint32_t len) { return -1; }
int plat_store_save(uint32_t obj,const void *src,uint32_t len) { return -1; }
int plat_midi_in(uint32_t *pkt,int *port) { return 0; }
void plat_usb_audio_stats(plat_usb_audio_stats_t *s) { memset(s,0,sizeof *s); }
void plat_leds(uint32_t b,uint32_t k) {}
void plat_glow(int on) {}
int main(void) {
    app_init();
    app_ui_init();
    for (page=0;page<PAGE_COUNT;page++) {
        redraw=1;
        app_frame();
        if (frames!=page+1 || rows || bad_layout || cv_cuts) return 1;
    }
    printf("%u\n",digest);
    return 0;
}
#else
static volatile uint32_t scan_ticks;
static void start_silent_dma(void);
static void stop_silent_dma(void);
#define FELUCCA_USB_PRODUCT FELUCCA_ID
#include "io.h"

enum { START=5000, HANDS=START+PAGE_COUNT*2000, FINISH=HANDS+45000, END=FINISH+5000 };
#ifdef SOL_SCREEN_TRIAL
uint32_t plat_sysex_room(void) { return 3u*midi_out_room(); }
uint32_t plat_usb_session(void) { return usb.config ? usb.resets+1u : 0u; }
int plat_usb_alive(void) { return usb.config && !usb.suspended; }

/* Only this dedicated RAM test grants display permission automatically.
 * Discard host requests when the scripted demo ends. */
static void screen_step(void) {
    unsigned n=pending;
    if (n) {
        RING_PUBLISH();
        if (fm1_ms<HANDS) screen_request(body,n);
        RING_PUBLISH();
        pending=0;
    }
    app_loop();
}
#endif

static volatile uint32_t halves,late,outer_peak,cpu_pct,gaps;
static int32_t dma[APP_BLOCK*4],scratch[APP_BLOCK*2];
static int audio_error;
extern void isr_alnk0(void);
static void start_silent_dma(void) {
    audio_error=fm1_audio_init_checked(dma,APP_BLOCK*4,APP_BLOCK*2,44100,isr_alnk0,3);
}
static void stop_silent_dma(void) {
    if (!audio_error) fm1_audio_stop();
}
uint32_t plat_cpu_pct(void) { return cpu_pct; }
uint32_t plat_xruns(void) { return late; }
void fm1_alnk0_irq(void) {
    static uint32_t previous_tick;
    uint8_t p=fm1_audio_pending();
    fm1_audio_ack_aux(p);
    if (!(p&FM1_AUDIO_HALF)) return;
    uint32_t half=fm1_audio_free_half(),start=fm1_ticks();
    const uint32_t period=APP_BLOCK*FM1_AUDIO_RATE_DEN;
    if (halves && start-previous_tick>period+period/2) gaps++;
    previous_tick=start;
    uac_render_start();
    app_render(scratch,APP_BLOCK,4096);
    uac_tap(dma,APP_BLOCK);
    fm1_audio_ack_half();
    uint32_t ticks=fm1_ticks()-start;
    if (fm1_audio_free_half()!=half || ticks>=period) late++;
    if (ticks>outer_peak) outer_peak=ticks;
    cpu_pct=(ticks*100u)/period;
    halves++;
}

/* fm1-base panel.c PANEL_DEFAULT, without loading any stored calibration. */
static const uint8_t button_map[NB]={2,3,4,5,6,7,8,9,10,11,12,13,0,1};
static const uint8_t encoder_map[NE]={0,1,6,2,3,4,5};
static uint32_t manual,seen_btn,seen_key,seen_pos,seen_neg,seen_pages;
uint32_t plat_buttons(void) {
    if (!manual) return 0;
    uint32_t raw=fm1_in.buttons,out=0;
    for (unsigned i=0;i<NB;i++) if (raw&(1u<<button_map[i])) out|=1u<<i;
    seen_btn|=out;
    return out;
}
uint32_t plat_keys(void) {
    if (!manual) return 0;
    uint32_t k=fm1_in.notes&((1u<<NKEYS)-1);
    seen_key|=k;
    return k;
}
int32_t plat_enc(int role) {
    if (!manual || (unsigned)role>=NE) return 0;
    int32_t d=fm1_enc_take(encoder_map[role]);
    if (d>0) seen_pos|=1u<<role;
    if (d<0) seen_neg|=1u<<role;
    return d;
}
void plat_glow(int on) { (void)on; }
void plat_leds(uint32_t buttons,uint32_t keys) {
    for (unsigned i=0;i<NB;i++) fm1_led_key(button_map[i],(buttons>>i)&1);
    for (unsigned i=0;i<NKEYS;i++) fm1_led_key(14+i,(keys>>i)&1);
}

/* ROM run-ram skips the normal bootloader's PLL0 setup. SPEC §3.2 step 3
 * (jvitkauskas/m-bootloader). Only here, after ROM USB is off and the CPU
 * is on PLL1, before starting any peripheral. Never touch a live stream.
 * fm1_audio_init_checked independently verifies both registers before DMA. */
static void prepare_audio_clock(void) {
    if (!fm1_clock_is_stock() || (FM1_ALNK_CON0 & 0x800u)) return;
    if (FM1_AUDIO_PLL_CON0==FM1_AUDIO_PLL_STOCK0 &&
        !((FM1_AUDIO_PLL_CON1^FM1_AUDIO_PLL_STOCK1)&FM1_AUDIO_PLL_CON1_MASK)) return;
    FM1_AUDIO_PLL_CON0=FM1_AUDIO_PLL_STOCK0 & ~3u;
    FM1_AUDIO_PLL_CON1=FM1_AUDIO_PLL_STOCK1;
    FM1_AUDIO_PLL_CON0|=1u;
    fm1_delay_us(100);
    FM1_AUDIO_PLL_CON0|=2u;
    fm1_delay_ms(1);
}
static void prepare(void) {
    prepare_audio_clock();
    lcd_init();
    fm1_input_init();
    fm1_adc_init();
    app_init();
    app_ui_init();
    app_frame();
    lcd_sync();
}
static uint32_t demo_pages,demo_blocks,demo_nine,demo_fx,demo_capture,demo_peak,demo_late;
static uint32_t master_min=1023,master_max;
static uint32_t report[33];
static void snapshot(void) {
    uint32_t f=irq_save();
    uint32_t data[]={
        fm1_clock_khz(),fm1_ms,scan_ticks,frames,cv_cuts,bad_layout+rows,fm1_lcd_timeouts,digest,
        demo_pages,demo_blocks,demo_nine,demo_fx,demo_capture,demo_peak,demo_late,
        -audio_error,halves,late,gaps,outer_peak,
        uac.pkts,uac.underruns,uac.overruns,uac.missed,uac.stalls,
        seen_btn,seen_key,seen_pos,seen_neg,seen_pages,
        fm1_an.timeouts,master_min,master_max
    };
    _Static_assert(sizeof report==sizeof data,"panel report size");
    memcpy(report,data,sizeof data);
    irq_restore(f);
}
static void send_report(void) {
    uint8_t bytes[9+5*(sizeof report/sizeof *report)]={0xf0,0x7d,'S','O','L','P',1};
    _Static_assert(sizeof bytes<=3*MQ,"message too long");
    unsigned n=7,sum=0;
    for (unsigned i=0;i<sizeof report/sizeof *report;i++)
        for (unsigned shift=0;shift<32;shift+=7) {
            bytes[n]=(report[i]>>shift)&127;
            sum+=bytes[n++];
        }
    bytes[n++]=(-sum)&127;
    bytes[n++]=0xf7;
    plat_sysex_send(bytes,n);
}
#ifdef SOL_COMBINED_TRIAL
#include "combined.h"
#else
static void trial(void) {
    uint32_t start=fm1_ticks(),next=START,send=FINISH;
#ifdef SOL_SCREEN_TRIAL
    screen_reset(SCREEN_READY);
#endif
    while ((fm1_ms=(fm1_ticks()-start)/24000u)<END) {
        fm1_wdt_feed();
        usb_retry(fm1_ms);
        if (fm1_ms>=FINISH) {
            if (manual) {
                manual=linked=0;
                if (playing) play_toggle(0);
                lcd_sync();
                snapshot();
                page=MIXER;
                app_say("TEST DONE - REBOOT","");
                app_frame();
            }
            if (fm1_ms>=send) { send+=500; send_report(); }
            continue;
        }
#ifdef SOL_SCREEN_TRIAL
        screen_step();
        if (fm1_ms<START && redraw) app_frame();
#endif
        if (fm1_ms<next) continue;
        if (fm1_ms<HANDS) {
            if (!demo_pages) {
                factory_scene(N_FACTORY-1,&scene,&fx);
                publish_scene(1);
                if (!audio_error) play_toggle(0);
            }
            page=(fm1_ms-START)/2000u;
            demo_pages|=1u<<page;
            redraw=1;
            next+=100;
        } else {
            if (!manual) {
                if (playing) play_toggle(0);
                demo_blocks=active_blocks;
                demo_nine=run_stats.nine;
                demo_fx=run_stats.all_fx;
                demo_capture=run_stats.capture;
                demo_peak=peak_ticks;
                demo_late=over_budget;
                for (unsigned i=0;i<NE;i++) fm1_enc_take(i);
#ifdef SOL_SCREEN_TRIAL
                screen_reset(SCREEN_OFF);
#endif
                manual=1;
                page=MIXER;
                app_say("TEST KEYS AND KNOBS","");
            }
            unsigned v=fm1_an.master;
            if (v<master_min) master_min=v;
            if (v>master_max) master_max=v;
            next=fm1_ms+5;
        }
        unsigned was=linked;
        app_frame();
        if (manual) seen_pages|=1u<<page;
        if (linked!=was) {
            uint32_t f=irq_save();
            collecting=pending=0;
            irq_restore(f);
        }
#ifndef SOL_SCREEN_TRIAL
        unsigned n=pending;
        if (n) {
            RING_PUBLISH();
            if (linked) app_sysex(body,n);
            RING_PUBLISH();
            pending=0;
        }
#endif
    }
}
#endif
#endif
