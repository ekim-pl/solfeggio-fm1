#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# Linux, receive only. Start before run-ram in a separate terminal.
set -euo pipefail
cd "$(dirname "$0")/.."
out=app/build/bench
case ${1:-standalone} in
    standalone) trial=standalone; product='SOL-1 RAM'; duration=68 ;;
    panel) trial=panel; product='SOL-1 PANEL RAM'; duration=73 ;;
    *) echo "Usage: bash bench/receive.sh [standalone|panel]" >&2; exit 2 ;;
esac
test -s "$out/$trial.bin"
capture=$(mktemp -d "$out/usb-XXXXXX")
cp "$out/$trial.bin" "$capture/image.bin"
if [[ $trial == panel ]]; then cp "$out/panel-hash.txt" "$capture/"; fi
echo "Waiting up to 90 seconds for $product. Results in $capture"
for ((i=0;i<450;i++)); do
    mapfile -t ports < <(amidi -l 2>/dev/null | awk -v product="$product" '$1=="IO" && substr($0,index($0,$3))==product " MIDI 1" {print $2}')
    if ((${#ports[@]})); then break; fi
    sleep 0.2
done
if ((${#ports[@]}!=1)) || [[ ! ${ports[0]} =~ ^hw:([0-9]+),0,0$ ]]; then
    echo "Expected exactly one $product device" >&2
    exit 1
fi
card=${BASH_REMATCH[1]}
grep -F "ekim-pl $product at " "/proc/asound/card$card/stream0"
amidi -p "${ports[0]}" -r "$capture/report.syx" -t 84 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
timeout 80 arecord -q -D "hw:$card,0" -t raw -d "$duration" -f S16_LE -c2 -r 44100 |
    python3 -c 'import sys
n=0
while chunk:=sys.stdin.buffer.read(65536):
    if chunk.strip(b"\0"):
        sys.exit("Non-silent USB capture")
    n+=len(chunk)
if n!=int(sys.argv[1])*44100*4:
    sys.exit("Short USB capture")
print(n, "bytes of silence")' "$duration"
# ALSA can report disconnection when the trial reboots. Check the actual
# frames below, including truncation and agreement of all repeated reports.
wait "$pid" || echo "MIDI port closed, checking report" >&2
trap - EXIT
python3 -B "bench/$trial.py" "$capture/report.syx" "$capture/image.bin" | tee "$capture/result.json"
