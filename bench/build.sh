#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Build only. No device I/O.
set -eu
cd "$(dirname "$0")/.."
tc=${JIELI_TOOLCHAIN:-base/.toolchain/jieli/toolchain}
out=app/build/bench
mkdir -p "$out"
set -- -std=c11 -Os -ffp-contract=off -ffunction-sections -fdata-sections -Wall -Wno-unused-function -Ibase/include -Ibase/bsp/chip
"${CC:-cc}" "$@" -DPLAT_HOST bench/probe.c -Wl,--gc-sections -o "$out/reference"
"$tc/pi32v2/bin/clang" -target pi32v2 -mcpu=r3 -mfprev1 -fno-builtin "$@" -c bench/probe.c -o "$out/probe.o"
"$tc/pi32v2/bin/ld" --gc-sections -e probe_entry -T bench/probe.ld "$out/probe.o" -o "$out/probe.elf"
"$tc/common/bin/objcopy" -O binary -j .text "$out/probe.elf" "$out/probe.bin"
"$tc/common/bin/objdump" -h -t -d -mcpu=r3 "$out/probe.elf" >"$out/probe.list"
wc -c "$out/probe.bin"
sed 's/^/0x/;s/$/u,/' tests/fixtures/f32-checksums.txt >"$out/expected.inc"
for src in crt0 fm1_vec fm1_isr; do
    "$tc/pi32v2/bin/clang" -target pi32v2 -c "base/bsp/chip/$src.S" -o "$out/$src.o"
done
FM1_FONT_FULL= FM1_FONT_TRIM= FM1_FONT_PACK= python3 base/tools/gen_font.py "$out/felucca_font.h" >/dev/null
set -- "$@" -Ibase/bsp/boards/fm1 -I"$out"
"${CC:-cc}" "$@" -DPLAT_HOST bench/panel.c -Wl,--gc-sections -o "$out/panel-reference"
"$out/panel-reference" >"$out/panel-hash.txt"
for name in standalone link panel screen combined; do
    src=$name
    extra=
    if [ "$name" = screen ]; then src=panel; extra=-DSOL_SCREEN_TRIAL; fi
    if [ "$name" = combined ]; then src=panel; extra=-DSOL_COMBINED_TRIAL; fi
    "$tc/pi32v2/bin/clang" -target pi32v2 -mcpu=r3 -mfprev1 -fno-builtin "$@" $extra -c "bench/$src.c" -o "$out/$name.o"
    "$tc/pi32v2/bin/ld" --gc-sections -e _start -T bench/standalone.ld "$out/crt0.o" "$out/fm1_vec.o" "$out/fm1_isr.o" "$out/$name.o" -o "$out/$name.elf"
    "$tc/common/bin/objcopy" -O binary -j .text "$out/$name.elf" "$out/$name.bin"
    "$tc/common/bin/objdump" -h -t -d -mcpu=r3 "$out/$name.elf" >"$out/$name.list"
    wc -c "$out/$name.bin"
done
python3 -B tests/test_bench.py
