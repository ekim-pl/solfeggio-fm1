# SPDX-License-Identifier: MPL-2.0
"""Host stress run across all 0.2 subsystems. No device I/O."""
import os
from pathlib import Path
import subprocess
import tempfile

host = Path('app/build/host')
script = '''wait 600
turn PRESET 63
tap SEL
expect mask 511
tap OCT-
spin PRESET 19
'''
# All four memory banks and all 24 points, on master, cabin and both ambient buses.
for i in range(4):
    script += 'spin K1 8\ntap SEL\nspin K2 65\nspin PRESET -1\n'
script += '''expect rack_cost 24
tap HOME
tap OCT+
tap SEQ
'''
for i in range(6):
    script += 'tap SEL\nexpect drum_on 1\nturn PRESET 1\n'
script += '''tap HOME
tap ENV
tap ENV
spin K1 100
spin K2 100
spin K3 100
spin K4 100
turn SELECT 1
spin K1 100
spin K2 100
spin K3 100
spin K4 100
spin ALGO 100
tap SEL
spin K1 100
spin K2 100
tap ENV
tap SEQ
tap EDIT
key 19 down
wait 100
key 19 up
expect point 20
tap EDIT
tap PLAY
tap HOME
tap HOME
tap GLO
midi TRS 90 35 64
wait 50
midi TRS 90 39 64
wait 50
midi TRS 90 40 64
wait 50
midi TRS 90 47 64
wait 100
expect held_notes 4
expect cabin_playing 1
usb unplug
wait 1000
expect held_notes 4
expect playing 1
usb plug
wait 500
usb_rec sink
tap HOME
expect mood_home 1
'''
for i in range(60):
    script += ('turn SELECT 1\n' if i%5 else 'spin SELECT -4\n')
    script += 'sysex f0 7d 53 4f 4c 31 02 01 01 60 f7\nwait 30000\nexpect playing 1\n'
script += '''expect held_notes 4
expect mask 511
expect nine_blocks >310078
expect fx_blocks >310078
expect peak_db_min -50
expect usb_rec_frames >79379999
usb_recstop
midi TRS B0 7B 00
wait 100
expect held_notes 0
tap PLAY
wait 500
peakreset
wait 200
expect peak_db_max -90
expect store_writes 0
reboot
wait 600
expect playing 0
expect link 0
expect screen 0
expect rack_cost 0
'''
with tempfile.TemporaryDirectory() as work:
    path = Path(work)/'series.txt'
    path.write_text(script)
    (Path(work)/'sink').symlink_to(os.devnull)
    subprocess.run([host/'sol-1_host', path, work],check=True)
