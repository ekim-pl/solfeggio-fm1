/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "../core/include/diagnostics.h"

#ifdef SOL_AUTOMATION
/* v2 GET_OUTPUT and OUTPUT are read-only and available only with Link on.
   A route snapshot carries no speaker names, addresses or pairing data. */
static int send_output(const uint8_t *p,unsigned n) {
    if (!sol_diag_request(p,n,15)) return 0;
    uint8_t reply[14]={0xf0,125,'S','O','L','1',2,16,p[7],1,0,0,0,0xf7};
    reply[10]=playing | ((screen_status!=SCREEN_OFF)<<3) |
              (display_allowed<<4) | (control<<5);
#if FM1B_BT_AUDIO
    reply[11]=plat_bta_state();
    unsigned remote=reply[11]==PLAT_BTA_STREAMING && plat_bta_out_device();
    reply[10]|=(remote<<1) | (bt_auto<<2);
#endif
    reply[12]=sol_check(reply+1,12);
    plat_sysex_send(reply,sizeof reply);
    return 1;
}
#endif

static int send_run(const uint8_t *p,unsigned n) {
    if (!sol_run_request(p,n)) return 0;
    uint32_t v[SOL_RUN_FIELDS]={FM1B_BUILD,sol_jedec,run_number};
    unsigned flags;
    /* The main loop cannot interrupt the render ISR. Retry if an entire
       active block finished while copying the per-run counters. */
    do {
        v[SOL_RUN_BLOCKS]=active_blocks;
        flags=(playing?SOL_RUNNING:0) | (run_stats.ended?SOL_TIMER_ENDED:0)
              | (run_stats.saturated?SOL_FRAME_LIMIT:0);
        v[SOL_RUN_FRAMES]=run_stats.frames;
        v[SOL_RUN_LATE]=over_budget;
        v[SOL_RUN_NINE]=run_stats.nine;
        v[SOL_RUN_ALL_FX]=run_stats.all_fx;
        v[SOL_RUN_CAPTURE]=run_stats.capture;
        v[SOL_RUN_LINK]=run_stats.link;
        v[SOL_RUN_TRAFFIC]=run_stats.traffic;
        SolErrors e=run_errors();
        v[SOL_RUN_XRUNS]=e.xruns;
        v[SOL_RUN_IN_ERRORS]=e.in_errors;
        v[SOL_RUN_OUT_ERRORS]=e.out_errors;
        for (unsigned i=0;i<8;i++) v[SOL_RUN_PEAKS+i]=run_stats.peak[i];
    } while (active_blocks!=v[SOL_RUN_BLOCKS]);
#ifdef PLAT_HOST
    flags|=SOL_HOST;
#endif
    uint8_t reply[SOL_RUN_SIZE+2];
    reply[0]=0xf0;
    sol_run_encode(reply+1,p[7],flags,v);
    reply[sizeof reply-1]=0xf7;
    plat_sysex_send(reply,sizeof reply);
    return 1;
}

static int send_info(const uint8_t *p,unsigned n) {
    if (!sol_info_request(p,n)) return 0;
    plat_usb_audio_stats_t usb;
    plat_usb_audio_stats(&usb);
    unsigned flags=(bank_locked?SOL_BANK_LOCKED:0) | (prefs_locked?SOL_PREFS_LOCKED:0)
                  | (usb.in_alt?SOL_USB_IN:0) | (usb.out_alt?SOL_USB_OUT:0);
#ifdef PLAT_HOST
    flags|=SOL_HOST;
#endif
    /* The audio ISR increments active_blocks after updating both counters. */
    uint32_t blocks,peak,late,running;
    do {
        blocks=active_blocks;
        peak=peak_ticks;
        late=over_budget;
        running=playing;
    } while (blocks!=active_blocks);
    const uint32_t values[SOL_INFO_FIELDS]={
        FM1B_BUILD,sol_jedec,plat_ms(),blocks,peak,late,plat_xruns(),
        usb.in_packets,usb.in_underruns,usb.in_overruns,usb.in_missed,usb.in_stalls,
        usb.out_packets,usb.out_underruns,usb.out_overruns,scene_revision
    };
    uint8_t reply[SOL_INFO_SIZE+2];
    reply[0]=0xf0;
    sol_info_encode(reply+1,p[7],flags|(running?SOL_RUNNING:0),values);
    reply[sizeof reply-1]=0xf7;
    plat_sysex_send(reply,sizeof reply);
    return 1;
}

/* Version 2 extends the v1 mix with FX and a 14-bit compare-and-set revision.
   The platform passes the body without the outer F0 and F7. */
static int extended_request(const uint8_t *p,unsigned n,unsigned *cmd,unsigned *id,
                            SolScene *tmp,SolFx *next) {
    if ((n!=9 && n!=86) || sol_check(p,n)) return 0;
    for (unsigned i=0;i<n;i++) if (p[i]>127) return 0;
    unsigned base=n==9?9:64;
    uint8_t raw[64];
    memcpy(raw,p,base-1);
    raw[5]=1;
    raw[base-1]=sol_check(raw,base-1);
    if (!sol_decode(raw,base,cmd,id,tmp)) return 0;
    if (*cmd==SOL_SET) {
        memcpy(next,p+63,sizeof *next);
        if (!sol_fx_valid(next)) return 0;
    }
    return 1;
}

static int timing_changed(const SolScene *s) {
    if (scene.duration!=s->duration) return 1;
    for (int i=0;i<9;i++) {
        const SolChannel *a=&scene.ch[i],*b=&s->ch[i];
        if (a->shape!=b->shape || a->tuning!=b->tuning || a->depth!=b->depth || a->seed!=b->seed || a->step!=b->step) return 1;
    }
    return 0;
}

int app_sysex(const uint8_t *p,uint32_t n) {
#ifndef SOL_NO_SCREEN
    if (screen_request(p,n)) return 1;
#ifdef SOL_AUTOMATION
    if (display_request(p,n)) return 1;
    if (viewer_request(p,n)) return 1;
#endif
#endif
    if (!linked || n<9) return 0;
#ifdef SOL_AUTOMATION
    if (p[5]==3) return project_request(p,n);
#endif
    if (p[5]==2 && (p[6]==8 || p[6]==9)) return bank_request(p,n);
    if (parts) return 0;
#ifdef SOL_AUTOMATION
    if (p[6]==15) return send_output(p,n);
    if (sol_diag_request(p,n,17)) {
        enum { COUNT=5+DSP_STAGES };
        uint32_t values[COUNT];
        do {
            values[0]=run_number; values[1]=active_blocks;
            values[2]=dsp_fast; values[3]=dsp_reduced; values[4]=dsp_four;
            for (unsigned i=0;i<DSP_STAGES;i++) values[5+i]=dsp_peak[i];
        } while (active_blocks!=values[1]);
        uint8_t msg[13+5*COUNT]={0xf0};
        sol_diag_encode(msg+1,p[7],playing?1:0,18,1,values,COUNT);
        msg[sizeof msg-1]=0xf7;
        plat_sysex_send(msg,sizeof msg);
        return 1;
    }
#endif
    if (p[6]==SOL_GET_RUN) return send_run(p,n);
    if (p[6]==SOL_GET_INFO) return send_info(p,n);
    unsigned cmd,id;
    SolScene tmp;
    SolFx next=fx;
    int extended=p[5]==2;
    if (extended) {
        if (!extended_request(p,n,&cmd,&id,&tmp,&next)) return 0;
    } else if (!sol_decode(p,n,&cmd,&id,&tmp)) return 0;
    if (cmd==SOL_STATE) return 0;
    unsigned conflict=0;
    if (cmd==SOL_SET) {
        conflict=extended && (p[83]+128u*p[84]!=scene_revision);
        if (!conflict) {
            int restart=timing_changed(&tmp) || fx.profile!=next.profile;
            scene=tmp;
            fx=next;
            confirm=0;
            publish_scene(restart);
        }
    }
    if (extended && !conflict && playing) traffic_left=172;
    uint8_t reply[88];
    reply[0]=0xf0;
    unsigned len=sol_encode(reply+1,SOL_STATE,id,&scene);
    if (extended) {
        reply[6]=2;
        if (conflict) reply[7]=4;
        memcpy(reply+64,&fx,sizeof fx);
        reply[84]=scene_revision&127u;
        reply[85]=scene_revision>>7;
        reply[86]=sol_check(reply+1,85);
        len=86;
    }
    reply[len+1]=0xf7;
    plat_sysex_send(reply,len+2);
    return 1;
}
