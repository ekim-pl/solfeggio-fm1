/* SPDX-License-Identifier: MPL-2.0
 * Adapted from fm1-base/template, Copyright (C) 2026 Charles Vestal */
#pragma once
#include "plat.h"
/* The pinned mirror accepts remote panel events before app_sysex.
 * SOL-1 handles gated input separately in remote_ui.h. */
#if defined(FM1B_MIRROR) && FM1B_MIRROR
#error "SOL-1 handles local permission checks. Disable FM1B_MIRROR."
#endif
#define APP_NAME "SOL-1"
#ifndef APP_VERSION
#define APP_VERSION "0.4.0-dev"
#endif
#define APP_SPLASH_RGB RGB(96,227,190)
#define APP_BLOCK 256u
/* Keep one additional render in reserve for USB capture (docs/bench). */
#define FM1B_UAC_DEEP 1
#define APP_SYSEX
#ifndef SOL_NO_SCREEN
#define APP_LOOP
void app_loop(void);
#endif
#define APP_USB_STATS
#if FM1B_BT_AUDIO
#define APP_OVERLOAD
void app_overload(void);
#endif
extern unsigned bt_auto;
#define APP_BLE_AT_BOOT (bt_auto != 0)
#define APP_HOST_EXPECT
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_PREFS, OBJ_PROJECT, OBJ_BLE=OBJ_PROJECT+16, OBJ_NOBJ };
/* Keep the original three A/B pairs clear of Felucca settings and legacy panel
 * records on the MVP test unit. See docs/hardware.md before installation. */
#define APP_STORE_MAP {0xC8000u, 0xCA000u, 0xCC000u, 0xa4000u, 0xa6000u, 0xa8000u, 0xaa000u, 0xac000u, 0xae000u, 0xb0000u, 0xb2000u, 0xb4000u, 0xb6000u, 0xb8000u, 0xba000u, 0xbc000u, 0xbe000u, 0xc0000u, 0xc2000u, 0xc4000u}
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
int app_sysex(const uint8_t *p, uint32_t n);
int app_expect(const char *what, int *got);
