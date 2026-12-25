"""Check the real optimized target, including the platform that precedes app_sysex."""
from pathlib import Path
import re
import sys

ir = Path(sys.argv[1]).read_text()
if not re.search(r"^define i32 @app_sysex\(", ir, re.M):
    raise SystemExit("Missing SOL-1 MIDI handler")
if any(symbol in ir for symbol in ("@mirror_on", "@mirror_cmd", "@mirror_remote")):
    raise SystemExit("Unexpected platform mirror with remote controls")
if "@remote_frame" in ir:
    raise SystemExit("The platform USB panel emulator is still present")
for line in ir.splitlines():
    if "store " in line and "@remote," in line and "store volatile i32 0," not in line:
        raise SystemExit("Unexpected write to emulated controls: " + line.strip())
print("Verified SOL-1 MIDI handler and disabled platform panel emulation")
if not re.search(r'^@ua_ring = .*global \[1024 x i32\].*section "\.pool"', ir, re.M):
    raise SystemExit("Missing deep USB capture ring in pool")
print("Verified 1024-frame USB capture ring in pool")
if not re.search(r'^@screen_q = .*global \[20480 x i8\].*section "\.pool"', ir, re.M):
    raise SystemExit("Missing compressed Big Screen queue in pool")
if not re.search(r"call void @app_loop\(", ir):
    raise SystemExit("Missing main-loop display sender")
print("Verified isolated screen queue and main loop")
if "@bta_streamed" not in ir or "@own_bta_attached" not in ir:
    raise SystemExit("Missing Bluetooth audio route")
if "@bta_frame" in ir:
    raise SystemExit("Bluetooth controls must stay local")
print("Verified Bluetooth audio route and local-only controls")
