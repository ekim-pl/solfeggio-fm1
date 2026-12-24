# SPDX-License-Identifier: MPL-2.0
"""Exercise display, v2 GET and silent capture together, on SOL-1 MVP RAM only."""
import hashlib
import json
import tempfile
from pathlib import Path

if __package__:
    from . import display, panel
else:
    import display, panel

COUNT = 1320
HELLOS = 97
DURATION = 206


def schedule():
    # Keep one request at a time on the small RAM test transport. Offset
    # viewer keep-alives halfway between the adjacent 150 ms scene polls.
    events = [(1.575+2.1*i,display.frame(80,[2 if i%20==0 else 1])) for i in range(HELLOS)]
    for i in range(COUNT):
        body = b'\x7dSOL1\x02\x01'+bytes([i%128])
        events.append((6+.15*i,b'\xf0'+body+bytes([-sum(body)&127,247])))
    return sorted(events)


def check(r):
    blocks = r['demoBlocks']
    return (r['clockKHz']==360000 and 205000<=r['elapsedMs']<205100
            and 2020000<r['scanTicks']<2060000 and r['frames']>=2000
            and r['demoPages']==2047 and r['reports']==10 and r['hello']==HELLOS
            and r['fragments']>=10000 and r['stableReads']==COUNT
            and 34440<=blocks<=34490 and blocks==r['nineLayers']==r['allFx']==r['captureBlocks']
            and 35300<=r['dmaHalves']<=35355 and 202000<=r['usbPackets']<=205100
            and 0<r['renderPeakTicks']<4640*24
            and r['renderPeakTicks']<=r['isrPeakTicks']<544*256
            and r['silentBytes']==DURATION*44100*4
            and not any(r[k] for k in ('canvasCuts','layoutErrors','spiTimeouts','adcTimeouts',
                    'audioInitError','lateHalves','dmaGaps','overBudget','underruns','overruns','missed','stalls')))


def verify(out, total):
    viewer = display.Viewer()
    reports = bytearray()
    replies = hello = 0
    scene = None
    with (out/'view.bin').open('wb') as stream:
        for msg in display.messages((out/'capture.syx').read_bytes()):
            if msg.startswith(panel.HEADER):
                reports.extend(msg)
            elif msg.startswith(b'\xf0\x7dSOL1'):
                if (len(msg)!=88 or msg[6:9]!=bytes([2,3,replies%128]) or
                    sum(msg[1:-1])%128 or max(msg[1:-1])>127):
                    raise ValueError(f'Unexpected Link reply at {replies}')
                if scene is None:
                    scene = msg[9:86]
                if scene!=msg[9:86]:
                    raise ValueError('Scene or revision changed')
                replies += 1
            else:
                before = viewer.frames
                viewer.apply(msg)
                hello += viewer.frames==before
                stream.write(msg)
    r = panel.decode(reports,manual=False)
    r.update(hello=hello, fragments=viewer.frames, stableReads=replies, silentBytes=total,
             imageSHA256=hashlib.sha256((out/'image.bin').read_bytes()).hexdigest())
    r['passed'] = check(r) and r['mixerHash']==int((display.BUILD/'panel-hash.txt').read_text())
    return r


if __name__=='__main__':
    out = Path(tempfile.mkdtemp(dir=display.BUILD,prefix='combined-'))
    (out/'image.bin').write_bytes((display.BUILD/'combined.bin').read_bytes())
    print(out,flush=True)
    total = display.capture(out,display.find_card('SOL-1 MVP RAM'),schedule(),DURATION)
    (out/'silent-bytes.txt').write_text(str(total))
    r = verify(out,total)
    result = json.dumps(r,indent=2)+'\n'
    (out/'result.json').write_text(result)
    print(result)
    raise SystemExit(0 if r['passed'] else 1)
