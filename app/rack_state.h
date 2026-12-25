/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static SolRack rack PLAT_POOL;
static SolRackPlan rack_plans[2];
static volatile unsigned rack_index,pressure,dsp_ticks;
static unsigned rack_bus,rack_slot,hot_blocks;
static int rack_preview;

/* The platform measures the entire half, including the SBC encoder
   after app_render. Feed a late half into the next protection decision
   without adding codec time to the independent render measurements. */
static unsigned codec_hot;
#if FM1B_BT_AUDIO
void app_overload(void) {
    if (playing && plat_bta_streams()) codec_hot=1;
}
#endif

static void rack_init(void) {
    codec_hot=0;
    memset(rack_plans,0,sizeof rack_plans);
    rack_preview=-1;
    rack_index=rack_bus=rack_slot=hot_blocks=pressure=dsp_ticks=0;
}

/* Latch protection until next PLAY. First reduce display traffic, then
   bypass expensive inserts, then all inserts, finally restrict live keys. */
static void rack_monitor(unsigned ticks) {
    dsp_ticks=ticks;
    unsigned busy=codec_hot;
    codec_hot=0;
    if (!busy && ticks<100224u) { hot_blocks=0; return; }
    if (pressure>=4 || ++hot_blocks<(pressure?32u:4u)) return;
    hot_blocks=0;
    pressure++;
    if (pressure==2) rack.limit=2;
    if (pressure==3) rack.limit=0;
}
