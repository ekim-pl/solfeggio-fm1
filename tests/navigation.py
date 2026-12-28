# SPDX-License-Identifier: MPL-2.0
"""Navigation and physical access checks on the host FM-1."""
from pathlib import Path
import subprocess
import tempfile

from screen import HOST, decode, frame, messages


def hold(key):
    return f'press {key}\nwait 700\nrelease {key}\nwait 100\n'


def send(cmd, data):
    return 'sysex ' + frame(cmd, data).hex(' ') + '\nwait 80\n'


def run(commands):
    with tempfile.TemporaryDirectory(dir=HOST) as work:
        script = Path(work) / 'navigation.txt'
        script.write_text('wait 600\n' + commands + 'expect store_writes 0\n')
        subprocess.run([HOST/'sol-1_host', script, work], check=True)
        log = Path(work) / 'viewer.bin'
        return list(messages(log.read_bytes())) if log.exists() else []


# Every launch tile is reachable, including controls that now have a parent.
for i, target in enumerate(('mixer_page', 'cabin_page', 'mood_home', 'timeline',
                            'project_page', 'settings_page', 'composer')):
    run(f'''expect launcher 1
turn SELECT {i}
expect home_item {i}
expect channel 4
tap SEL
expect {target} 1
''' + hold('HOME') + '''expect launcher 1
expect home_item 0
expect playing 0
''')

run('''turn SELECT 5
tap SEL
expect settings_page 1
tap SEL
expect global_page 1
tap HOME
expect settings_page 1
turn SELECT 1
tap SEL
expect bt_page 1
tap HOME
expect settings_page 1
expect settings_item 1
turn SELECT 1
tap SEL
expect session_page 1
tap HOME
expect settings_page 1
turn SELECT 1
tap SEL
expect info 1
tap HOME
expect settings_page 1
tap HOME
expect launcher 1
''')

# A hold has no short action on press or on release. In particular opening
# Bluetooth preserves the Studio link and an EDIT hold cannot capture a scene.
run('''tap HOME
expect mood_home 1
tap LFO
expect project_page 1
press EDIT
wait 490
expect project_page 1
expect variant_mask 0
wait 230
expect settings_page 1
release EDIT
wait 100
tap HOME
expect project_page 1
expect variant_mask 0
tap GLO
expect link 1
''' + hold('GLO') + '''expect bt_page 1
expect link 1
tap HOME
expect project_page 1
tap REC
expect logging 1
''' + hold('HOME') + hold('EDIT') + hold('GLO') + '''expect project_page 1
expect logging 1
expect link 1
expect playing 1
tap PLAY
expect logging 0
tap HOME
expect mood_home 1
tap HOME
expect mixer_page 1
''')

# A second physical button cancels navigation. In particular, SEL must
# not load a highlighted preset if HOME has not been released yet.
run('''turn PRESET 63
expect mask 16
press HOME
wait 100
tap SEL
wait 690
release HOME
wait 80
expect mask 16
expect launcher 0
tap SEL
expect mask 511
''')

# Release held local notes, and disarm the timeline when leaving it.
run('''tap ENV
tap ENV
tap SEL
expect soundscape_page 1
tap HOME
expect cabin_page 1
tap SEQ
tap PLAY
tap REC
expect replace 1
tap HOME
expect replace 0
expect cabin_page 1
tap SEQ
tap EDIT
expect timeline_setup 1
''' + hold('HOME') + '''expect timeline_setup 0
expect launcher 1
expect playing 1
tap SEL
tap SEL
key 2 down
wait 100
expect held_notes 1
''' + hold('EDIT') + '''expect held_notes 0
expect settings_page 1
expect cabin_playing 1
key 2 up
tap HOME
expect keys_page 1
tap PLAY
tap PLAY
expect keys_solo 1
''' + hold('HOME') + '''expect playing 0
expect launcher 1
''')

# Even a CONTROL viewer can send only a short HOME. On the local-only
# settings and Bluetooth pages, check refusals on the actual SysEx wire.
packets = run('''tap EDIT
turn K3 1
turn K3 1
tap HOME
expect control 1
''' + send(80, [2]) + '''wait 850
expect screen 2
sysex_log out:viewer.bin
''' + send(84, [1, 1, 6, 1, 0]) + '''wait 740
expect mood_home 1
''' + send(84, [2, 1, 6, 0, 0]) + send(84, [3, 1, 4, 1, 0])
    + send(84, [4, 1, 5, 1, 0]) + '''wait 740
expect mood_home 1
expect link 0
''' + hold('EDIT') + send(84, [5, 3, 0, 1, 0]) + '''expect settings_page 1
expect settings_item 0
''' + hold('GLO') + send(84, [6, 3, 3, 1, 0]) + '''expect bt_page 1
expect link 0
sysex_log off
''')
acks = [tuple(body) for cmd, body in map(decode, packets) if cmd == 0x54]
assert acks == [(1, 1, 1), (2, 1, 1), (3, 1, 0), (4, 1, 0), (5, 3, 0), (6, 3, 0)], acks
print('Navigation: 6 tiles, 4 settings, holds, project, key release and remote permissions OK')
