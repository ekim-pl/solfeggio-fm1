/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
/* Both input protocols share the physical CONTROL gate and local-only
 * actions. Never inject events into the platform or bank confirmations. */
static int viewer_action(unsigned op,unsigned a,unsigned v) {
    if (!op) { viewer_release(); return 1; }
    if (parts || page==GLOBAL || page==BT_PAGE || page==SETTINGS_PAGE) return 0;
    if (op==1 && v<=1 && a<NB && a!=B_GLO && a!=B_SAVE && a!=B_EDIT && a!=B_REC && a!=B_SEL) {
        if (v) viewer_taps|=1u<<a;
        viewer_buttons=v?viewer_buttons|(1u<<a):viewer_buttons&~(1u<<a);
    } else if (op==2 && v<=1 && a<NKEYS) {
        if (v) viewer_strikes|=1u<<a;
        viewer_keys=v?viewer_keys|(1u<<a):viewer_keys&~(1u<<a);
    } else if (op==3 && a<NE) {
        int value=viewer_delta[a]+(int8_t)v;
        viewer_delta[a]=value>127?127:value< -127?-127:value;
    } else return 0;
    return 1;
}

static int viewer_request(const uint8_t *p,unsigned n) {
    if (!control || screen_status!=SCREEN_LIVE) return 0;
    screen_expire();
    if (screen_status!=SCREEN_LIVE) return 0;
    if (screen.protocol==LCD_FS) {
        if (n!=6 || p[0]!=125 || p[1]!='F' || p[2]!='S') return 0;
        /* FS encoders use the physical order and signed seven-bit steps.
           Buttons start at OCT-, followed by OCT+, FX, SEL, ... REC. */
        static const uint8_t enc[]={EN_SELECT,EN_ALGO,EN_K1,EN_K2,EN_K3,EN_K4,EN_PRESET};
        unsigned id=p[4],v=p[5];
        if (p[3]==4 && id<NE) viewer_action(3,enc[id],v&64?v-128:v);
        else if (p[3]==7 && id<14+NKEYS)
            viewer_action(id<14?1:2,id<14?(id+12)%14:id-14,v);
        else return 0;
        return 1;
    }
    if (screen.protocol!=LCD_BASE || n!=14 || p[0]!=0) return 0;
    unsigned bits=0,acc=0,j=0;
    uint8_t raw[12],wire[18];
    for (unsigned i=0;i<n;i++) {
        acc|=(unsigned)p[i]<<bits;
        bits+=7;
        if (bits>=8) { raw[j++]=acc; acc>>=8; bits-=8; }
    }
    if (screen_pack(wire,0x54,raw+6,5)!=n+2 || memcmp(wire+1,p,n)) return 0;
    unsigned seq=raw[6],op=raw[7],ok;
    if (viewer_seen && seq==viewer_seq) ok=viewer_seen==1;
    else {
        ok=!raw[10] && viewer_action(op,raw[8],raw[9]);
        viewer_seen=ok?1:2; viewer_seq=seq;
    }
    if (ok) screen.heard=plat_ms();
    uint8_t ack[]={seq,op,ok};
    plat_sysex_send(wire,screen_pack(wire,0x54,ack,3));
    return 1;
}
