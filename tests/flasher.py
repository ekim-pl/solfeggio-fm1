# SPDX-License-Identifier: MPL-2.0
"""Replay the three Android panel handshakes, including Auto's first probe."""
from screen import HOST, frame, messages, decode
from PIL import Image
import subprocess


def send(data):
    return 'sysex '+data.hex(' ')+'\n'


def fs(*body):
    return send(bytes([240, 125, 70, 83, *body, 247]))


def bs(full):
    return send(bytes([240, 125, 66, 83, 0, 2, full, 247]))


def base(op):
    return send(frame(80, [op]))


def remote(seq, op, role, value):
    return send(frame(84, [seq, op, role, value, 0]))


def run(script):
    path = HOST/'flasher.txt'
    path.write_text('wait 600\n'+script+'expect store_writes 0\n')
    subprocess.run([HOST/'sol-1_host', path, HOST], check=True)


def capture(name, actions, wait=850):
    return f'sysex_log out:{name}.bin\n{actions}wait {wait}\nshot {name}.png\nsysex_log off\n'


def packets(name):
    for msg in messages((HOST/(name+'.bin')).read_bytes()):
        assert msg[0]==240 and msg[-1]==247 and max(msg[1:-1])<128
        yield msg


def check(mode):
    # Independent reference decoder. Keep the previous frame for dirty updates.
    pixels = [-1]*57600
    lit = False
    for suffix in ('start','delta','refresh'):
        name = mode+suffix
        synced = informed = False
        if suffix=='refresh':
            pixels = [-1]*57600
        for m in packets(name):
            assert m[1:4] == (b'\x7dBS' if mode=='bs' else b'\x7dFS')
            if mode=='fs':
                if m[4]==5:
                    assert len(m)==18
                    lit |= any(m[5:11])
                    continue
                assert m[4]==1 and (len(m)-10)%4==0
                y,x = [m[i]+128*m[i+1] for i in (5,7)]
                row = []
                for i in range(9,len(m)-1,4):
                    assert 0<m[i]<128 and m[i+3]<4
                    row += [m[i+1]+128*m[i+2]+16384*m[i+3]]*m[i]
            else:
                assert len(m)<=256
                if m[4]==1:
                    assert m[5:-1]==bytes([2,112,1,112,1,0])
                    informed=True
                    continue
                if m[4]==3:
                    assert len(m)==6
                    synced=True
                    continue
                synced=False
                assert m[4]==2
                x,y,w,h = [m[i]+128*m[i+1] for i in (5,7,9,11)]
                assert h==1
                row,cache,c = [],[0]*64,0
                data=iter(m[13:-1])
                for op in data:
                    count=1
                    if op<64: c=cache[op]
                    elif op<96: count=op-63
                    elif op<112: count=(op-96)*128+next(data)+33
                    else:
                        assert op<116
                        c=(op-112)*16384+next(data)*128+next(data)
                        cache[((c>>11)*3+((c>>5)&63)*5+(c&31)*7)&63]=c
                    row.extend([c]*count)
                assert len(row)==w
            assert y<240 and row and x+len(row)<=240
            at=y*240+x
            pixels[at:at+len(row)]=row
        if mode=='bs':
            assert synced and (informed or suffix=='delta'),name
        with Image.open(HOST/(name+'.png')) as im:
            expected=[(r>>3)<<11|(g>>2)<<5|(b>>3) for r,g,b in im.convert('RGB').getdata()]
        assert pixels==expected,(name,sum(a!=b for a,b in zip(pixels,expected)))
    assert mode=='bs' or lit


enable='tap EDIT\nturn K3 1\n'
back='tap HOME\n'
run(capture('disabled',bs(1)+fs(1)+base(2))+'expect screen 0\n'+enable+
    capture('invalid',bs(2)+fs(2)+fs(7,12,1))+'expect screen 1\n')
assert not list(packets('disabled')) and not list(packets('invalid'))
for mode,ask in [('bs',bs),('fs',fs)]:
    run(enable+back+capture(mode+'start',ask(1))+'expect screen 2\n'+
        capture(mode+'delta',ask(0)+'turn SELECT 1\n')+
        capture(mode+'refresh',ask(1))+
        fs(7,12,1)+remote(1,1,10,1)+'wait 60\nexpect playing 0\nwait 3000\nexpect screen 1\n')
    check(mode)
print('Flasher v2 and v1: exact LCD at start, delta and full refresh')

# Auto/v2 is always read-only. Select the matching remote transport explicitly.
control=enable+'turn K3 1\n'+back
run(control+bs(1)+fs(7,12,1)+remote(1,1,10,1)+'wait 60\nexpect playing 0\n'+
    fs(1)+'wait 100\n'+fs(7,12,1)+fs(7,12,0)+'wait 80\nexpect playing 1\n'+
    fs(4,0,1)+'wait 60\nexpect channel 5\n'+fs(4,0,127)+'wait 60\nexpect channel 4\n'+
    fs(7,7,1)+fs(7,9,1)+fs(7,15,1)+'wait 60\nexpect link 0\nexpect external 2\n'+
    'usb unplug\nwait 60\nexpect external 0\nexpect screen 1\n')
run(control+capture('basecontrol',base(2))+
    capture('baseack',remote(1,3,0,1)*2+'wait 60\nexpect channel 5\n'+
            remote(2,1,10,1)+remote(3,1,10,0)+'wait 60\nexpect playing 1\n'+
            remote(4,2,26,1)+'wait 60\nexpect external 67108864\n'+
            remote(5,2,26,0)+'wait 60\nexpect external 0\n')+
    remote(6,2,0,1)+'wait 60\nexpect external 1\n'+bs(1)+
    'wait 60\nexpect external 0\n'+base(2)+'wait 60\ntap EDIT\nturn K3 -1\n'+
    'expect screen 0\nexpect control 0\n')
assert decode(next(packets('basecontrol')))==(80,bytes([4,1,239,239]))
acks=[tuple(b) for cmd,b in map(decode,packets('baseack')) if cmd==84]
assert acks==[(1,3,1),(1,3,1),(2,1,1),(3,1,1),(4,2,1),(5,2,1)],acks
run(enable+back+capture('baseview',base(2))+
    remote(1,1,10,1)+'wait 60\nexpect playing 0\n')
assert decode(next(packets('baseview')))==(80,bytes([1,1,239,239]))
print('Flasher control: permissions, fast tap, encoders, retry, keys and disconnect OK')

# A stalled USB host cannot refresh its own lease. A partial batch must
# disappear on revocation, and a fresh client must start with its own header.
run(enable+back+'usb stall\n'+bs(1)+'wait 3100\nexpect screen 1\nusb read\nwait 100\n'+
    capture('reconnect',fs(1))+'expect screen 2\n'+
    'tap EDIT\nturn K3 -1\n'+capture('revoked',bs(0)+fs(0)+base(1))+'expect screen 0\n')
assert not list(packets('revoked'))
assert all(m[1:4]==b'\x7dFS' for m in packets('reconnect'))
for name in ('bsstart','bsrefresh'):
    assert sum(m[4]==3 for m in packets(name))==1, name
print('Flasher: stalled USB, session switch, revocation and single complete v2 sync OK')
