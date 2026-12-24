#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# Linux, receive only. Start before run-ram in a separate terminal.
set -euo pipefail
cd "$(dirname "$0")/.."
out=app/build/bench
test -s "$out/standalone.bin"
capture=$(mktemp -d "$out/usb-XXXXXX")
cp "$out/standalone.bin" "$capture/image.bin"
echo "Waiting up to 90 seconds for SOL-1 RAM. Results in $capture"
for ((i=0;i<450;i++)); do
    mapfile -t ports < <(amidi -l 2>/dev/null | awk '$3=="SOL-1" && $4=="RAM" {print $2}')
    if ((${#ports[@]})); then break; fi
    sleep 0.2
done
if ((${#ports[@]}!=1)) || [[ ! ${ports[0]} =~ ^hw:([0-9]+),0,0$ ]]; then
    echo "Expected exactly one SOL-1 RAM device" >&2
    exit 1
fi
card=${BASH_REMATCH[1]}
grep -F 'ekim-pl SOL-1 RAM at ' "/proc/asound/card$card/stream0"
amidi -p "${ports[0]}" -r "$capture/report.syx" -t 78 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
timeout 75 arecord -q -D "hw:$card,0" -t raw -d 68 -f S16_LE -c2 -r 44100 |
    python3 -c 'import sys
n=0
while chunk:=sys.stdin.buffer.read(65536):
    if chunk.strip(b"\0"):
        sys.exit("Non-silent USB capture")
    n+=len(chunk)
if n!=68*44100*4:
    sys.exit("Short USB capture")
print(n, "bytes of silence")'
# ALSA can report disconnection when the trial reboots. Check the actual
# frames below, including truncation and agreement of all repeated reports.
wait "$pid" || echo "MIDI port closed, checking report" >&2
trap - EXIT
python3 -B bench/standalone.py "$capture/report.syx" "$capture/image.bin" | tee "$capture/result.json"
