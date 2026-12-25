"""Disable fm1-base USB panel emulation in the target unity build.

The pinned base merges remote input with physical buttons before the app
can distinguish them. Its ir_pass hook runs before optimization and also
enables static stack analysis. Refuse an unfamiliar platform layout.
"""
import re
import sys
from pathlib import Path

src, dst, *unit = sys.argv[1:]
ir = Path(src).read_text()
if not unit:
    definition = r"^define internal i32 @remote_frame\(i8\*, i32\) #\d+ \{\n"
    ir, count = re.subn("(" + definition + r").*?^\}", r"\1  ret i32 0\n}",
                        ir, flags=re.MULTILINE | re.DOTALL)
    if count != 1 or "define i32 @app_sysex(" not in ir:
        raise SystemExit("Unrecognized FM-1 input path. Review the platform before building.")
    # The base also accepts commands for pairing and forgetting speakers.
    # SOL-1 reserves these for the physical panel, independently of VIEW.
    if "@bta_frame(" in ir:
        signature = r"^define internal i32 @bta_frame\(i8\*, i32\) #\d+ \{\n"
        ir, count = re.subn("(" + signature + r").*?^\}", r"\1  ret i32 0\n}",
                            ir, flags=re.MULTILINE | re.DOTALL)
        if count != 1:
            raise SystemExit("Unrecognized Bluetooth audio input path")
Path(dst).write_text(ir)
