#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# For an FM-1 already identified and placed in download mode by the operator.
set -euo pipefail
cd "$(dirname "$0")/.."
out=app/build/bench
device=${1:?pass the download-mode FM-1 device path}
repeats=${2:-96}
[[ "$repeats" =~ ^[1-9][0-9]{0,2}$ ]] && (( repeats <= 256 )) || exit 2
sh bench/build.sh
mapfile -t calls < <(python3 -B -c 'from bench.compare import schedule
import sys
for op in schedule(int(sys.argv[1])): print("--call",f"{op:04X}",sep="\n")' "$repeats")
(( ${#calls[@]} == (35+8*repeats)*2 )) || exit 2
m-flasher run-ram "$out/probe.bin" --addr 0x01C28000 --device "$device" "${calls[@]}" >"$out/trial.log"
python3 -B bench/compare.py "$out/trial.log" --repeats "$repeats" | tee "$out/result.json"
