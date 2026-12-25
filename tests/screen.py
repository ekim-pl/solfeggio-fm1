# SPDX-License-Identifier: MPL-2.0
"""Decode the actual USB messages and compare every pixel with the local LCD."""
from pathlib import Path
import subprocess
from PIL import Image

HOST = Path('app/build/host')
GET = bytes.fromhex('f0 7d 53 4f 4c 31 02 01 01 60 f7')


def frame(cmd, body):
    raw = bytes([0,89,cmd,len(body),0,0,*body,255-sum(body)%256])
    bits = int.from_bytes(raw, 'little')
    return b'\xf0'+bytes((bits >> i)&127 for i in range(0,len(raw)*8,7))+b'\xf7'


def decode(message):
    assert message[0]==240 and message[-1]==247 and max(message[1:-1])<128
    bits = sum(b << (7*i) for i,b in enumerate(message[1:-1]))
    raw = bits.to_bytes((len(message)-2)*7//8, 'little')
    assert frame(raw[2],raw[6:-1])==message
    return raw[2],raw[6:-1]


class Viewer:
    def __init__(self):
        self.clear()
        self.seq = None
        self.frames = 0

    def clear(self):
        self.pixels = [-1]*57600
        self.missing = 57600

    def apply(self, message):
        cmd,b = decode(message)
        if cmd==0x50:
            assert b in (bytes([1,1,239,239]),bytes([1,0,239,239]))
            return
        if cmd==0x53:
            assert len(b)==27
            return
        assert cmd in (0x51,0x52)
        x,y,w,h,seq = b[:5]
        assert w and h==1 and x+w<=240 and y<240
        assert self.seq is None or seq==(self.seq+1)%256
        self.seq = seq
        self.frames += 1
        row = []
        if cmd==0x52:
            assert len(b)==7
            row = [int.from_bytes(b[5:],'big')]*w
        else:
            data = iter(b[5:])
            colour, cache = 0, [0]*64
            for op in data:
                if op>=192:
                    colour = next(data)*256+next(data)
                    cache[(colour*40503>>10)&63] = colour
                    op -= 192
                elif op>=128:
                    colour = cache[op&63]
                    op = 0
                row.extend([colour]*(op+1))
        assert len(row)==w
        at = y*240+x
        self.missing -= self.pixels[at:at+w].count(-1)
        self.pixels[at:at+w] = row


def messages(raw):
    at = 0
    while at<len(raw):
        end = raw.index(247,at)+1
        yield raw[at:end]
        at = end


def test():
    def send(data):
        return 'sysex '+data.hex(' ')+'\n'
    def ask(op):
        return send(frame(80,[op]))
    packet = frame(80,[2])
    invalid = ''.join(send(frame(80,[i])) for i in [3,4,5,255])
    invalid += ''.join(send(frame(84,[1,op,key,1,0])) for op,key in
                       [(1,5),(1,7),(1,1),(1,10),(2,7),(3,5),(4,1),(5,1)])
    invalid += ''.join(send(packet[:i]+bytes([packet[i]^1])+packet[i+1:]) for i in range(1,11))
    invalid += send(packet[:-2]+b'\xf7')+send(packet[:-1]+b'\x00\xf7')+send(packet[:4]+packet)
    script = 'wait 600\nsysex_log out:off.bin\n'+ask(2)+invalid+send(GET)
    script += 'wait 100\nexpect screen 0\nexpect link 0\ntap EDIT\nturn K3 1\nwait 50\nexpect screen 1\n'
    script += invalid+'wait 100\nexpect screen 1\nexpect store_writes 0\nsysex_log off\n'
    pages = ['', 'tap HOME','turn PRESET 1','tap ARP','tap SEQ','turn SELECT 1','turn SELECT 1',
             'tap SEQ','tap ENV','tap ENV','turn SELECT 1','tap FX','tap LFO']
    for i,action in enumerate(pages):
        script += f'sysex_log out:view{i}.bin\n{action}\n'
        if i==0:
            script += ask(2)+invalid+send(GET)
        elif i==5:
            script += ask(1)
        script += f'wait 650\nexpect screen 2\nexpect playing 0\nexpect link 0\nshot view{i}.png\nsysex_log off\n'
    script += 'sysex_log out:refresh.bin\n'+ask(2)+'wait 900\nsysex_log off\n'
    script += 'sysex_log out:both.bin\ntap PLAY\ntap GLO\n'+ask(2)+'wait 75\n'+send(GET)
    script += 'wait 700\nexpect screen 2\nexpect link 1\nexpect playing 1\nsysex_log off\n'
    script += 'tap EDIT\nturn K3 -1\nwait 50\nexpect screen 0\nsysex_log out:link.bin\n'
    script += ask(2)+send(GET)+'wait 200\nexpect screen 0\nexpect playing 1\nsysex_log off\n'
    script += 'tap GLO\nturn K3 1\nwait 50\n'+ask(1)+'wait 5600\n'+invalid
    script += 'wait 500\nexpect screen 1\nexpect playing 1\n'+ask(2)+'wait 50\nusb unplug\nwait 50\n'
    script += 'expect screen 1\nusb plug\n'+ask(2)+'wait 50\nexpect screen 2\n'+ask(0)
    script += 'wait 100\nexpect screen 1\nusb stall\n'+ask(2)+'wait 200\nturn K3 -1\nwait 50\n'
    script += 'expect screen 0\nusb read\nwait 80\nexpect store_writes 0\ntap PLAY\nturn K3 1\nwait 60\n'
    script += 'tap SAVE\nexpect store_writes 1\nreboot\nwait 600\nexpect screen 0\nexpect link 0\n'
    path = HOST/'screen.txt'
    path.write_text(script)
    subprocess.run([HOST/'sol-1_host',path,HOST],check=True)
    assert not (HOST/'off.bin').read_bytes()
    view = Viewer()
    for i in range(len(pages)):
        for message in messages((HOST/f'view{i}.bin').read_bytes()):
            view.apply(message)
        with Image.open(HOST/f'view{i}.png') as image:
            expected = [(r>>3)<<11|(g>>2)<<5|(b>>3) for r,g,b in image.convert('RGB').getdata()]
        assert expected==view.pixels,(i,sum(a!=b for a,b in zip(expected,view.pixels)))
    # Erase all viewer pixels as if a frame was lost. Op 2 must rebuild
    # every row, even though the device page has not changed.
    view.clear()
    for message in messages((HOST/'refresh.bin').read_bytes()):
        view.apply(message)
    assert view.pixels==expected
    replies = list(messages((HOST/'link.bin').read_bytes()))
    assert len(replies)==1 and len(replies[0])==88 and replies[0][1:8]==GET[1:7]+b'\x03'
    both = list(messages((HOST/'both.bin').read_bytes()))
    assert [m for m in both if m[1]==125]==replies
    for m in both:
        if m[1]!=125:
            view.apply(m)
    print(f'Big Screen: {view.frames} fragments, {len(pages)} matching pages, independent Studio Link')


if __name__=='__main__':
    test()
