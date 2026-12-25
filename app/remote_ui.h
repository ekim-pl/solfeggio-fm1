/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
/* Only locally enabled CONTROL. Do not feed remote input into the platform,
   bank confirmations, global settings or persistent writes. */
static int viewer_request(const uint8_t *p,unsigned n) {
    if (!control || screen_status!=SCREEN_LIVE || n!=14 || p[0]!=0) return 0;
    screen_expire();
    if (screen_status!=SCREEN_LIVE) return 0;
    unsigned bits=0,acc=0,j=0;
    uint8_t raw[12],wire[18];
    for (unsigned i=0;i<n;i++) {
        acc|=(unsigned)p[i]<<bits;
        bits+=7;
        if (bits>=8) { raw[j++]=acc; acc>>=8; bits-=8; }
    }
    if (screen_pack(wire,0x54,raw+6,5)!=n+2 || memcmp(wire+1,p,n)) return 0;
    unsigned seq=raw[6],op=raw[7],a=raw[8],v=raw[9],ok=1;
    if (op && viewer_seen && seq==viewer_seq) ok=viewer_seen==1;
    else {
        if (!op) viewer_release();
        else if (parts || page==GLOBAL || page==BT_PAGE || page==SETTINGS_PAGE) ok=0;
        else if (op==1 && a<NB && a!=B_GLO && a!=B_SAVE && a!=B_EDIT && a!=B_REC && a!=B_SEL)
            viewer_buttons=v?viewer_buttons|(1u<<a):viewer_buttons&~(1u<<a);
        else if (op==2 && a<NKEYS) viewer_keys=v?viewer_keys|(1u<<a):viewer_keys&~(1u<<a);
        else if (op==3 && a<NE) {
            int value=viewer_delta[a]+(int8_t)v;
            viewer_delta[a]=value>127?127:value< -127?-127:value;
        } else ok=0;
        viewer_seen=ok?1:2; viewer_seq=seq;
    }
    if (ok) screen.heard=plat_ms();
    uint8_t ack[]={seq,op,ok};
    plat_sysex_send(wire,screen_pack(wire,0x54,ack,3));
    return 1;
}
