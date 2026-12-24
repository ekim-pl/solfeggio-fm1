# SPDX-License-Identifier: MPL-2.0
"""Linux bench client for SOL-1 SCREEN RAM only. Run before run-ram.
No firmware installer. Captured bytes go under ignored app/build/bench.
"""
import hashlib
import json
import os
from pathlib import Path
import re
import select
import subprocess
import sys
import tempfile
import time
if __package__:
    from . import panel
else:
    import panel

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tests'))
from screen import Viewer, frame, messages

BUILD = Path('app/build/bench')


def find_card(product="SOL-1 SCREEN RAM"):
    for _ in range(450):
        ports = subprocess.check_output(['amidi','-l'],text=True)
        ids = re.findall(rf'^IO\s+hw:(\d+),0,0\s+{re.escape(product)} MIDI 1\s*$',ports,re.M)
        if ids:
            if len(ids)!=1 or f'ekim-pl {product} at ' not in Path(f'/proc/asound/card{ids[0]}/stream0').read_text():
                raise RuntimeError('Ambiguous or unexpected device')
            return ids[0]
        time.sleep(.2)
    raise RuntimeError(f'No {product} card')


def capture(out,card,schedule=None,duration=73):
    fd = os.open(f'/dev/snd/midiC{card}D0',os.O_RDWR|os.O_NONBLOCK)
    audio = subprocess.Popen(['arecord','-q','-D',f'hw:{card},0','-t','raw','-d',str(duration),
                              '-f','S16_LE','-c2','-r','44100'],stdout=subprocess.PIPE)
    start = time.monotonic()
    nr = 0
    if schedule is None:
        schedule = [(1+2*i,frame(80,[2 if i in (0,1,7) else 1])) for i in range(13)]
    data = bytearray()
    try:
        while time.monotonic()-start < duration+7:
            dt = time.monotonic()-start
            if schedule and dt>=schedule[0][0]:
                _,msg = schedule.pop(0)
                if os.write(fd,msg)!=len(msg):
                    raise RuntimeError('Incomplete MIDI write')
            ready,_,_ = select.select([fd]+([audio.stdout] if audio.stdout else []),[],[],.05)
            if fd in ready:
                try:
                    chunk = os.read(fd,65536)
                except OSError:
                    if dt<duration+1: raise
                    break
                if not chunk: break
                data.extend(chunk)
            if audio.stdout in ready:
                chunk = os.read(audio.stdout.fileno(),65536)
                if chunk.strip(b'\0'):
                    raise RuntimeError('Unexpected nonzero USB sample')
                nr += len(chunk)
                if not chunk:
                    audio.stdout.close()
                    audio.stdout = None
    finally:
        os.close(fd)
        if audio.poll() is None: audio.terminate()
        audio.wait()
        (out/'capture.syx').write_bytes(data)
    if nr!=duration*44100*4 or audio.returncode:
        raise RuntimeError(f'Incomplete USB recording ({nr} bytes)')
    return nr


def verify(out):
    view = Viewer()
    reports = bytearray()
    hello = 0
    hashes = []
    with (out/'view.bin').open('wb') as stream:
        for msg in messages((out/'capture.syx').read_bytes()):
            if msg.startswith(panel.HEADER):
                reports.extend(msg)
                continue
            stream.write(msg)
            count = view.frames
            view.apply(msg)
            if count==view.frames:
                if hello in (1,2) and len(hashes)!=hello:
                    raise ValueError('Incomplete mixer refresh')
                hello += 1
                if hello in (1,2):
                    view.clear()
            # Latch the first complete frame of each mixer refresh. The next
            # keep-alive may arrive while the first automated page is drawing.
            elif hello in (1,2) and len(hashes)<hello and not view.missing:
                h = 2166136261
                for pixel in view.pixels:
                    h = ((h ^ ((pixel>>8)|(pixel&255)<<8))*16777619)&0xffffffff
                hashes.append(h)
    r = panel.decode(reports)
    expected = int((BUILD/'panel-hash.txt').read_text())
    r.update(hello=hello, fragments=view.frames, mixerChecks=hashes,
             imageSHA256=hashlib.sha256((out/'image.bin').read_bytes()).hexdigest())
    r['passed'] = panel.check(r,expected) and hello==13 and hashes==[expected,expected] and view.frames>=1000
    return r


if __name__=='__main__':
    out = Path(tempfile.mkdtemp(dir=BUILD,prefix='display-'))
    (out/'image.bin').write_bytes((BUILD/'screen.bin').read_bytes())
    print(out,flush=True)
    total = capture(out,find_card())
    r = verify(out)
    r['silentBytes'] = total
    result = json.dumps(r,indent=2)+'\n'
    (out/'result.json').write_text(result)
    print(result)
    sys.exit(0 if r['passed'] else 1)
