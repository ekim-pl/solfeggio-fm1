"""Check the real optimized target, including the platform that precedes app_sysex."""
from pathlib import Path
import re
import sys

ir = Path(sys.argv[1]).read_text()
if not re.search(r"^define i32 @app_sysex\(", ir, re.M):
    raise SystemExit("Missing SOL-1 MIDI handler")
if "@remote_frame" in ir:
    raise SystemExit("The platform USB panel emulator is still present")
for line in ir.splitlines():
    if "store " in line and "@remote," in line and "store volatile i32 0," not in line:
        raise SystemExit("Unexpected write to emulated controls: " + line.strip())
print("Verified SOL-1 MIDI handler and disabled platform panel emulation")
