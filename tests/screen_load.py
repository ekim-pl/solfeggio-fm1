# SPDX-License-Identifier: MPL-2.0
"""Exercise the LCD mirror, DASH and Link on the same simulated MIDI ring."""
from pathlib import Path
import subprocess
import tempfile

from PIL import Image
from screen import GET, HOST, Viewer, frame, messages


def send(data):
    return 'sysex '+data.hex(' ')+'\n'


def query(body):
    return send(bytes([240, *body, -sum(body) & 127, 247]))


def dash(seq):
    return query([125,83,79,76,68,1,seq%128])


def mirror(op):
    return send(frame(80,[op]))


def run(host, commands):
    with tempfile.TemporaryDirectory(dir=HOST) as work:
        script=Path(work)/'load.txt'
        script.write_text('''wait 600
tap EDIT
turn K3 1
turn ALGO 1
wait 100
tap HOME
turn PRESET 63
tap SEL
tap ENV
tap ENV
turn K4 100
tap GLO
sysex_log out:load.bin
'''+commands+'''wait 900
expect store_writes 0
shot final.png
sysex_log off
''')
        subprocess.run([host,script,work],check=True)
        data=(Path(work)/'load.bin').read_bytes()
        with Image.open(Path(work)/'final.png') as image:
            expected=[(r>>3)<<11|(g>>2)<<5|(b>>3) for r,g,b in image.convert('RGB').getdata()]
    return list(messages(data)),expected


def load(host, count, page=''):
    commands=['tap PLAY\n'+page]
    for i in range(count):
        # A host SysEx command advances the simulated USB clock by 1 ms.
        batch=''
        if i%20==0:
            batch+=mirror(2 if i%100==0 else 1)
        if i%100==95:
            batch+=query([125,83,79,76,49,2,13,77])
        batch+=dash(i)
        commands.append(batch+f'wait {100-batch.count("sysex ")}\n')
    commands.append('tap PLAY\n')
    packets,expected=run(host,''.join(commands))
    ids=[]
    lcd=reports=0
    view=Viewer()
    previous=0
    for msg in packets:
        if msg[1]==0:
            view.apply(msg)
            lcd+=len(msg)
        else:
            assert sum(msg[1:-1])%128==0
            if msg[5]==68:
                assert len(msg)==236 and msg[8]&11==11 and msg[20:29]==bytes([100]*9)
                ids.append(msg[7])
                if len(ids)%100==0:
                    assert view.frames>previous and view.missing==0
                    previous=view.frames
            else:
                assert len(msg)==123 and msg[7]==14
                reports+=1
    print(f'{host}: DASH {len(ids)}/{count}, LCD {view.frames} fragments, {lcd} B, RUN {reports}')
    assert view.pixels==expected
    if page=='tap SEQ\n':
        assert 0<lcd<1100*count, lcd
    assert reports==count//100
    assert ids==[i%128 for i in range(count)],len(ids)


def backpressure(host):
    # The 88-byte GET response in the stalled ring leaves too little room
    # for DASH plus RUN. Check replacement, timeout, session and permission.
    fill='usb stall\n'+send(GET)
    release='usb read\nwait 150\n'
    script=(fill+dash(0)+dash(1)+'wait 20\n'+release+
            fill+dash(2)+'wait 110\n'+release+
            fill+dash(3)+'usb unplug\nusb plug\n'+release+
            'tap EDIT\n'+fill+dash(4)+'spin ALGO -1\n'+release+
            'spin ALGO 1\nwait 100\n'+dash(5))
    packets,_=run(host,script)
    assert len([m for m in packets if len(m)==88])==4
    ids=[m[7] for m in packets if len(m)==236]
    assert ids==[1,5], ids
    print('DASH: newest request wins, expired, disconnected and revoked requests discarded')


def flasher_load(host,probe,count):
    commands=['tap PLAY\ntap SEQ\n']
    for i in range(count):
        batch=dash(i)
        if i%10==0:
            batch=send(probe[:-2]+bytes([int(i%100==0),247]))+batch
        if i%100==95:
            batch+=query([125,83,79,76,49,2,13,77])
        commands.append(batch+f'wait {100-batch.count("sysex ")}\n')
    packets,_=run(host,''.join(commands)+'tap PLAY\n')
    ids=[]
    reports=updates=0
    for m in packets:
        if m[1:4]==probe[1:4]:
            if m[4]==(3 if probe[2]==66 else 1):
                updates+=1
        else:
            assert sum(m[1:-1])%128==0
            if m[5]==68:
                assert len(m)==236 and m[8]&11==11
                ids.append(m[7])
            else:
                assert len(m)==123 and m[7]==14
                reports+=1
    assert updates>=count//10,updates
    assert ids==[i%128 for i in range(count)] and reports==count//100
    print(f'Flasher {probe[2:4].decode()}: DASH {len(ids)}/{count}, RUN {reports}, LCD packets (sync or row) {updates}')


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--long',action='store_true',help='300 seconds per animated page')
    args=parser.parse_args()
    host=HOST/'sol-1_host'
    backpressure(host)
    for page in ('tap SEQ\n','tap HOME\ntap HOME\n'):
        load(host,3000 if args.long else 300,page)
    # Mix every native Flasher format with two independent Studio services.
    for probe in (bytes.fromhex('f0 7d 42 53 00 02 01 f7'),bytes.fromhex('f0 7d 46 53 01 f7')):
        flasher_load(host,probe,3000 if args.long else 300)
