/* SPDX-License-Identifier: MPL-2.0 */
#include <assert.h>
#include <string.h>
#define FM1B_BT_AUDIO 1
#define PLAT_POOL
typedef struct { unsigned limit; } SolRack;
typedef struct { unsigned mask; } SolRackPlan;
static unsigned playing,streaming;
static int plat_bta_streams(void) { return streaming; }
#include "../app/rack_state.h"

int main(void) {
    rack_init();
    for (unsigned i=0;i<8;i++) { app_overload(); rack_monitor(1); }
    assert(!pressure);
    playing=1;
    for (unsigned i=0;i<8;i++) { app_overload(); rack_monitor(1); }
    assert(!pressure);
    streaming=1;
    for (unsigned i=0;i<3;i++) { app_overload(); rack_monitor(1); }
    rack_monitor(1);
    assert(!pressure);
    for (unsigned i=0;i<4;i++) { app_overload(); rack_monitor(1); }
    assert(pressure==1 && dsp_ticks==1);
    for (unsigned i=0;i<32;i++) { app_overload(); rack_monitor(1); }
    assert(pressure==2 && rack.limit==2);
    for (unsigned i=0;i<32;i++) rack_monitor(100224);
    assert(pressure==3 && !rack.limit);
    for (unsigned i=0;i<64;i++) { app_overload(); rack_monitor(1); }
    assert(pressure==4);
}
