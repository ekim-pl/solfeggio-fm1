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
python3 -B tests/test_bench.py
