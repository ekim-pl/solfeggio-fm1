# SPDX-License-Identifier: MPL-2.0
"""Linux smoke check immediately after boot. Only query SOL-1, no scene or flash writes."""
import argparse
import json
import os
from pathlib import Path
import re
import select
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'base/tools'))
import fm1_install
from check_package import product_id


def request(fd, msg, seconds=.4):
    if os.write(fd,msg)!=len(msg):
        raise RuntimeError('Short write')
    end = time.monotonic()+seconds
    reply = bytearray()
    while (left:=end-time.monotonic())>0:
        if not select.select([fd],[],[],left)[0]:
            break
        chunk = os.read(fd,65536)
        if not chunk:
            raise RuntimeError('MIDI device disconnected')
        reply.extend(chunk)
    return bytes(reply)


def test(version="0.1.0-mvp"):
    ports = subprocess.check_output(['amidi','-l'],text=True)
    ids = re.findall(r'^IO\s+hw:(\d+),0,0\s+SOL-1 FM-1 MIDI 1\s*$',ports,re.M)
    if len(ids)!=1 or 'ekim-pl SOL-1 FM-1 at ' not in Path(f'/proc/asound/card{ids[0]}/stream0').read_text():
        raise RuntimeError('Expected exactly one SOL-1 FM-1 with USB Audio')
    card = ids[0]
    fd = os.open(f'/dev/snd/midiC{card}D0',os.O_RDWR|os.O_NONBLOCK)
    try:
        product = fm1_install.parse_identity(request(fd,fm1_install.HS_FULL))
        # Both the original and the repackaged development builds report 0.3.4-dev.
        if version.endswith(('-dev', '-mvp')):
            expected_ids = {'FM-1_52700', 'FM-1_52900'}
        else:
            expected_ids = {product_id('FM-1_529', version)}
        if not product or product.text not in expected_ids:
            raise RuntimeError('Unexpected product')
        hello = request(fd,bytes.fromhex('f0 7d 53 52 01 01 f7'))
        request(fd,bytes.fromhex('f0 7d 53 52 02 f7'))
        expected = b'\xf0\x7dSR\x01\x01' + f'SOL-1 {version}'.encode('ascii') + b'\0'
        if not hello.startswith(expected):
            raise RuntimeError('Wrong application version')
        if request(fd,bytes.fromhex('f0 7d 53 4f 4c 31 02 01 01 60 f7')):
            raise RuntimeError('Unexpected response with Studio Link OFF')
        if request(fd,bytes.fromhex('f0 00 32 41 0a 00 00 00 01 7d 01 f7')):
            raise RuntimeError('Unexpected response with Big Screen OFF')
    finally:
        os.close(fd)
    audio = subprocess.run(['arecord','-q','-D',f'hw:{card},0','-t','raw','-d','3','-f','S16_LE',
                            '-c2','-r','44100'],stdout=subprocess.PIPE,timeout=8,check=True)
    if len(audio.stdout)!=3*44100*4 or audio.stdout.strip(b'\0'):
        raise RuntimeError('Incomplete or non-silent USB capture')
    return {'product':product.text,'version':version,'linkResponse':False,
            'screenResponse':False,'silentBytes':len(audio.stdout)}


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--version', default='0.1.0-mvp', help='expected application version')
    args = parser.parse_args()
    print(json.dumps(test(args.version),indent=2))
