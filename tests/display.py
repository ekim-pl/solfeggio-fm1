# SPDX-License-Identifier: MPL-2.0
from screen import HOST, messages
import subprocess

def poll(seq, bad=0):
    body = bytes([125,83,79,76,68,1,seq])
    return 'sysex f0 '+body.hex(' ')+f' {(-sum(body)+bad)&127:02x} f7\n'

script = 'wait 600\nsysex_log out:display.bin\n'+poll(0)+'''tap EDIT
turn K3 1
wait 100
'''+poll(1)+'''turn ALGO 1
wait 100
'''+poll(2,1)+poll(3)+'''tap HOME
turn PRESET 63
tap SEL
tap ENV
tap ENV
turn K4 100
tap SEQ
turn SELECT 63
turn K2 100
tap PLAY
wait 450
'''+poll(4)+'wait 130\n'+poll(5)+'''wait 300
tap PLAY
wait 200
'''+poll(6)+'''tap HOME
tap EDIT
turn K3 -1
wait 120
'''+poll(7)+'''turn K3 1
wait 120
'''+poll(8)+'''wait 120
expect link 0
expect store_writes 0
sysex_log off
'''
path=HOST/'display.txt'
path.write_text(script)
subprocess.run([HOST/'sol-1_host',path,HOST],check=True)
frames=list(messages((HOST/'display.bin').read_bytes()))
assert [m[7] for m in frames]==[3,4,5,6], [m.hex()[:18] for m in frames]
for m in frames:
    assert len(m)==236 and sum(m[1:-1])%128==0 and max(m[1:-1])<128
stop,first,live,end=frames
assert not stop[8]&1 and not end[8]&1 and not any(end[218:234])
assert live[8]&3==3 and live[9]==60 and live[20:29]==bytes([100]*9)
assert live[38]==64 and live[49]==1 and any(live[218:234])
print('Extended display: permission, checksum, F32, step 64, output envelope and STOP OK')

# Compare deterministic captures with identical traffic and local access off/on.
for allowed in (0,1):
    run = f'''wait 600
tap EDIT
turn K3 1
turn ALGO {1 if allowed else -1}
tap HOME
turn PRESET 63
tap SEL
tap ENV
tap ENV
turn K4 100
tap GLO
usb_rec meter{allowed}.wav
tap PLAY
sysex_log out:meter{allowed}.bin
'''
    for i in range(300):
        run += poll(i%128)+'wait 99\n'
    run += '''sysex_log off
tap PLAY
usb_recstop
expect link 1
expect store_writes 0
'''
    path.write_text(run)
    subprocess.run([HOST/'sol-1_host',path,HOST],check=True)
    stream=list(messages((HOST/f'meter{allowed}.bin').read_bytes()))
    assert len(stream)==300*allowed, len(stream)
    assert all(m[8]&11==11 for m in stream)
audio=(HOST/'meter0.wav').read_bytes()
assert len(audio)>5000000 and any(audio[44:]) and audio==(HOST/'meter1.wav').read_bytes()
print('300 display polls with Studio Link on: unchanged PCM')
