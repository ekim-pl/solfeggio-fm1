/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static const char *const bus_names[SOL_BUS_COUNT]={
    "174 Hz","285 Hz","396 Hz","417 Hz","528 Hz","639 Hz","741 Hz","852 Hz","963 Hz",
    "KICK","SNARE","HAT","CLAP","TOM","BELL","KEYS","ENV A","ENV B","CABIN","MASTER"
};
static const char *const insert_names[RACK_TYPES]={
    "OFF","FILTER","TAPE","COMP","SIDECHAIN","PAN","DELAY","REVERB",
    "SHIMMER","CHORUS","WOW","FREEZE"
};
static void rack_input(unsigned hit,int bus,int slot,int type,int mix,int amount,int bypass) {
    if (hit&((1u<<B_HOME)|(1u<<B_OCTDN))) { rack_preview=-1; page=MIXER; return; }
    if (hit&(1u<<B_PLAY)) play_toggle(0);
    if (hit&(1u<<B_SAVE)) app_say("FX RACK IN RAM","");
    if (hit&(1u<<B_GLO)) {
        linked=!linked;
        if (!linked) traffic_left=0;
    }
    if (bus || slot) rack_preview=-1;
    rack_bus=sol_limit((int)rack_bus+bus,0,SOL_BUS_COUNT-1);
    rack_slot=sol_limit((int)rack_slot+slot,0,RACK_SLOTS-1);
    if (!(type || mix || amount || bypass || (hit&(1u<<B_SEL)))) return;
    SolInsert old=rack_plans[rack_index].slot[rack_bus][rack_slot];
    if (type) {
        rack_preview=sol_limit((rack_preview<0?old.type:rack_preview)+type,0,RACK_TYPES-1);
        if (rack_preview==old.type) rack_preview=-1;
        return;
    }
    if (rack_preview>=0 && !(hit&(1u<<B_SEL))) return;
    unsigned next=rack_index^1u;
    SolRackPlan *p=&rack_plans[next];
    *p=rack_plans[rack_index];
    unsigned kind=rack_preview<0?old.type:rack_preview;
    unsigned off=rack_preview>=0?0:(hit&(1u<<B_SEL))?!old.bypass:sol_limit(old.bypass+bypass,0,1);
    unsigned result=sol_rack_edit(p,rack_bus,rack_slot,kind,
        sol_limit((old.type?old.mix:35)+mix,0,100),
        sol_limit((old.type?old.amount:50)+amount,0,100),kind?off:0);
    if (result) {
        app_say(result==RACK_NO_MEMORY?"NO FX MEMORY":"FX COST LIMIT","");
        return;
    }
    __asm__ volatile("" ::: "memory");
    rack_index=next;
    rack_preview=-1;
    notice[0]=0;
    redraw=1;
}

static void draw_rack(void) {
    static const char *const protect[]={"LIVE","SLOW LCD","LIGHT FX","FX OFF","2 KEYS"};
    const SolRackPlan *p=&rack_plans[rack_index];
    char b[12];
    unsigned used=0;
    for (unsigned i=0;i<RACK_BANKS;i++) used+=(p->banks>>i)&1u;
    cv_begin(240,136,SOL_BG);
    cv_text(8,3,&FONT_M,"FX RACK",SOL_MINT);
    cv_text(108,9,&FONT_B,bus_names[rack_bus],SOL_INK);
    cv_text(201,9,&FONT_XS,"RAM",SOL_DIM);
    cv_text(11,30,&FONT_XS,"K1 TYPE",SOL_DIM);
    cv_text(125,30,&FONT_XS,"MIX",SOL_DIM);
    cv_text(170,30,&FONT_XS,"AMT",SOL_DIM);
    for (unsigned j=0;j<RACK_SLOTS;j++) {
        const SolInsert *s=&p->slot[rack_bus][j];
        int y=46+j*29;
        cv_rect(7,y,225,26,j==rack_slot?SOL_MINT:SOL_TILE);
        cv_rect(9,y+2,221,22,SOL_BG);
        if (j==rack_slot && rack_preview>=0) {
            cv_text(13,y+4,&FONT_B,insert_names[rack_preview],SOL_MINT);
            cv_text(125,y+4,&FONT_B,"COST",SOL_DIM);
            cv_text(170,y+4,&FONT_B,sol_num(sol_rack_cost[rack_preview],b+12),SOL_INK);
            continue;
        }
        cv_text(13,y+4,&FONT_B,insert_names[s->type],SOL_INK);
        if (!s->type) continue;
        cv_text(125,y+4,&FONT_B,sol_num(s->mix,b+12),SOL_INK);
        cv_text(170,y+4,&FONT_B,sol_num(s->amount,b+12),SOL_INK);
        if (s->bypass || (playing && pressure>=2 && (pressure>=3 || sol_rack_cost[s->type]>2)))
            cv_text(207,y+5,&FONT_XS,"BY",SOL_DIM);
    }
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    cv_text(8,2,&FONT_XS,"DSP",SOL_DIM);
    int end=cv_text(34,2,&FONT_XS,sol_num(playing?(dsp_ticks/24u)*100u/4640u:0,b+12),SOL_MINT);
    cv_text(end+1,2,&FONT_XS,"%",SOL_DIM);
    cv_text(77,2,&FONT_XS,"COST",SOL_DIM);
    end=cv_text(111,2,&FONT_XS,sol_num(p->cost,b+12),SOL_INK);
    cv_text(end,2,&FONT_XS,"/24",SOL_DIM);
    cv_text(165,2,&FONT_XS,"MEM",SOL_DIM);
    end=cv_text(198,2,&FONT_XS,sol_num(used,b+12),SOL_INK);
    cv_text(end,2,&FONT_XS,"/4",SOL_DIM);
    cv_text(8,21,&FONT_XS,notice[0]?notice:rack_preview>=0?"SEL APPLY   SELECT CANCEL":"PRESET BUS   SELECT SLOT   SEL BYPASS",SOL_INK);
    cv_text(8,41,&FONT_XS,playing?protect[pressure]:"STOP",SOL_MINT);
    cv_text(88,41,&FONT_XS,"K2 MIX   K3 AMT   K4 BY",SOL_DIM);
    sol_blit(0,176);
}
