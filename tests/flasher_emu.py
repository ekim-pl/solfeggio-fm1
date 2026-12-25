# SPDX-License-Identifier: MPL-2.0
"""Optional headless fm1-live check of the built FWSC. Uses only emulated USB."""
import argparse
from pathlib import Path
import os
import subprocess
import tempfile

from PIL import Image
from screen import HOST, frame, decode

args=argparse.ArgumentParser(description=__doc__)
args.add_argument('package',type=Path)
args.add_argument('--emulator',default='fm1-live')
opt=args.parse_args()
HOST.mkdir(exist_ok=True,parents=True)
play=[frame(84,[seq,1,10,2-seq,0]).hex() for seq in (1,2)]
cases={
    'bs':'700:f07d4253000201f7;1700:f07d4253000201f7',
    'fs':'1700:f07d465301f7;2550:f07d4653070c01f7;2650:f07d4653070c00f7;2700:f07d465300f7',
    'base':f'1700:{frame(80,[2]).hex()};2400:{play[0]};2500:{play[1]}',
}
for mode,requests in cases.items():
    keys='900:EDIT,1020:EDIT^,1200:e4:+1,'
    if mode!='bs':
        keys+='1320:e4:+1,'
    keys+='1440:HOME,1550:HOME^'
    with tempfile.TemporaryDirectory() as work:
        (Path(work)/'work').mkdir()
        log=subprocess.check_output([opt.emulator,'--midi','none','--map','none','--usb',
            '--fwsc',str(opt.package.resolve()),'--shot','3200','--lcd-only'],cwd=work,
            env=dict(os.environ,FM1_BENCH_KEYS=keys,FM1_USB_SEND=requests,FM1_NO_PLAY='1'),
            timeout=120,text=True)
        with Image.open(Path(work)/'work/lcd.ppm') as image:
            image.save(HOST/f'emu{mode}.png')
    incoming=[(int(line.split()[1]),bytes.fromhex(line.split('usb in:')[1]))
              for line in log.splitlines() if 'usb in:' in line]
    assert incoming and incoming[0][0]>=1700
    data=[msg for t,msg in incoming]
    if mode=='bs':
        assert data[-1]==bytes.fromhex('f0 7d 42 53 03 f7')
    elif mode=='base':
        assert [list(b) for c,b in map(decode,data) if c==84]==[[1,1,1],[2,1,1]]
    (HOST/f'emu{mode}.bin').write_bytes(b''.join(data))
    print(mode,len(data),'packets, first and last at',incoming[0][0],incoming[-1][0],'ms')
