/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stddef.h>
int memcmp(const void *,const void *,size_t);
#include "fm1_time.h"
#include "fm1_clock.h"
uint32_t plat_ticks24(void) { return fm1_ticks(); }
void *memset(void *dst,int c,size_t n) {
    uint8_t *d=dst;
    while (n--) *d++=(uint8_t)c;
    return dst;
}
void *memcpy(void *dst,const void *src,size_t n) {
    uint8_t *d=dst;
    const uint8_t *s=src;
    while (n--) *d++=*s++;
    return dst;
}
