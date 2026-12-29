# SPDX-License-Identifier: MPL-2.0
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, 'tools')
from dsp_profile import decode, query

cmd = 'sysex ' + query().hex(' ')
with tempfile.TemporaryDirectory() as work:
    script = Path(work) / 'profile.txt'
    script.write_text(f'''wait 600
turn SELECT 6
tap SEL
tap ENV
sysex_log out:profile.bin
{cmd}
tap GLO
tap PLAY
wait 400
{cmd}
tap PLAY
{cmd}
expect store_writes 0
sysex_log off
''')
    subprocess.run(['app/build/host/sol-1_host', script, work], check=True)
    data = (Path(work) / 'profile.bin').read_bytes()
    assert len(data) == 126
    live, stopped = decode(data[:63]), decode(data[63:])
    assert live['playing'] and not stopped['playing']
    assert live['run'] == stopped['run'] and stopped['blocks'] >= live['blocks'] > 0
    assert stopped['fixedToneBlocks'] > 0
    print(stopped)
