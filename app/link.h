/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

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
        if (a->depth!=b->depth || a->seed!=b->seed || a->step!=b->step) return 1;
    }
    return 0;
}

int app_sysex(const uint8_t *p,uint32_t n) {
    if (!linked || n<9) return 0;
    if (p[5]==2 && (p[6]==8 || p[6]==9)) return bank_request(p,n);
    if (parts) return 0;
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
