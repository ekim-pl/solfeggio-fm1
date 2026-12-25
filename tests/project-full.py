# SPDX-License-Identifier: MPL-2.0
"""A new take that overflows must not overwrite the previous session."""
from pathlib import Path
import subprocess
import tempfile

host = Path('app/build/host')
with tempfile.TemporaryDirectory() as work:
    script = Path(work) / 'full.txt'
    script.write_text('''wait 600
tap HOME
tap LFO
tap REC
spin K1 1
wait 100
tap PLAY
expect events 1
tap REC
''' + 'spin K1 1\nwait 30\nspin K1 -1\nwait 30\n' * 513 + '''expect logging 0
expect playing 0
expect events 1
expect store_writes 0
''')
    subprocess.run([host / 'sol-1_host', script, work], check=True)
