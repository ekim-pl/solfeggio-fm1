/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
/* Only this staging copy is writable over MIDI. Flash commit needs two keys. */
static SolBank incoming;
static unsigned parts, armed;
static uint32_t upload_crc, last_part;

static uint32_t bank_crc(const SolBank *b) {
    const uint8_t *p=(const uint8_t*)b;
    uint32_t c=0xffffffffu;
    for (unsigned i=0;i<sizeof *b;i++) {
        c^=p[i];
        for (int j=0;j<8;j++) c=(c>>1)^((0u-(c&1u))&0xedb88320u);
    }
    return ~c;
}

static int receive_part(const uint8_t *p,unsigned index,uint32_t crc) {
    if (playing || p[9]>=N_USER || p[14]>15 || parts==N_USER) return 0;
    if (!index) {
        incoming=(SolBank){.tag={'S','L','B',2},.last=p[9]};
        parts=armed=confirm=0;
        upload_crc=crc;
    }
    if (index!=parts || upload_crc!=crc || p[9]!=incoming.last || !record_ok(p+15)) return 0;
    memcpy(incoming.records[index],p+15,RECORD_BYTES);
    last_part=plat_ms();
    if (++parts==N_USER) {
        if (bank_crc(&incoming)!=crc) { parts=0; return 0; }
    }
    return 1;
}

static int bank_request(const uint8_t *p,unsigned n) {
    if ((p[6]==8?n!=10:n!=100) || memcmp(p,sol_header,5) ||
        p[8]>=N_USER || sol_check(p,n)) return 0;
    for (unsigned i=0;i<n;i++) if (p[i]>127) return 0;
    unsigned index=p[8], write=p[6]==9;
    uint32_t crc=0;
    int ok=!bank_locked;
    if (write) {
        for (unsigned i=0;i<5;i++) crc|=(uint32_t)p[10+i]<<(7*i);
        ok=ok && receive_part(p,index,crc);
        if (!ok && parts<N_USER) parts=0;
        redraw=1;
    } else crc=bank_crc(&bank);
    uint8_t out[102]={0xf0,0x7d,'S','O','L','1',2};
    out[7]=ok?(write?11:10):12;
    out[8]=p[7]; out[9]=index; out[10]=write?p[9]:bank.last;
    for (unsigned i=0;i<5;i++) out[11+i]=(crc>>(7*i))&127u;
    unsigned len=16;
    if (ok && !write) {
        memcpy(out+len,bank.records[index],RECORD_BYTES);
        len+=RECORD_BYTES;
    }
    out[len]=sol_check(out+1,len-1);
    out[len+1]=0xf7;
    plat_sysex_send(out,len+2);
    return 1;
}

static int restore_keys(unsigned hit) {
    if (!parts) return 0;
    if (!linked || playing || plat_ms()-last_part>20000 ||
        (hit&((1u<<B_HOME)|(1u<<B_GLO)|(1u<<B_PLAY)))) {
        parts=armed=confirm=0; redraw=1;
        app_say("RESTORE CANCELLED","");
        return (hit&(1u<<B_SAVE))!=0;
    }
    if (parts<N_USER) return 1;
    if (hit==(1u<<B_SEL)) { armed=1; redraw=1; }
    else if (armed && hit==(1u<<B_SAVE)) {
        int ok=!plat_store_save(OBJ_SETTINGS,&incoming,sizeof incoming);
        if (ok) { bank=incoming; slot=bank.last; dirty=1; }
        parts=armed=confirm=0;
        page=MIXER;
        app_say(ok?"BANK RESTORED":"RESTORE FAILED","");
    }
    return 1;
}

static void draw_restore(void) {
    cv_begin(240,136,SOL_BG);
    sol_title("RESTORE BANK",parts<N_USER?"RECEIVING":"CONFIRM");
    if (parts<N_USER) {
        char buf[12];
        int x=cv_text(8,47,&FONT_M,sol_num(parts,buf+12),SOL_INK);
        cv_text(x+8,53,&FONT_B,"/ 32 SLOTS",SOL_DIM);
        cv_rect(8,90,224,6,SOL_TILE);
        cv_rect(8,90,224*parts/N_USER,6,SOL_MINT);
    } else {
        cv_text(8,45,&FONT_B,"REPLACE ALL 32 SLOTS?",SOL_INK);
        cv_text(8,88,&FONT_B,armed?"SAVE TO CONFIRM":"SEL TO CONTINUE",SOL_MINT);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(8,10,&FONT_XS,"THE CURRENT MIX STAYS IN RAM",SOL_DIM);
    sol_footer("HOME  CANCEL RESTORE");
    sol_blit(0,176);
}
