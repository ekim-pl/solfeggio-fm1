# SPDX-License-Identifier: MPL-2.0
"""Read the current or most recent SOL-1 DSP profile over Linux USB MIDI."""
import json
import os
import re
import subprocess
from check_installed import request

HEADER = b'\xf0\x7dSOL1\x02'
FIELDS = ('run', 'blocks', 'fixedToneBlocks', 'limitedBlocks', 'fourHeldBlocks')
STAGES = ('setup', 'tones', 'drums', 'keys', 'output')


def query():
    body = HEADER[1:] + bytes((17, 1))
    return bytes([240]) + body + bytes((-sum(body) & 127, 247))


def decode(data):
    if (len(data) != 63 or data[:10] != HEADER + bytes((18, 1, 1))
            or data[-1] != 247 or max(data[1:-1]) > 127 or sum(data[1:-1]) % 128):
        raise ValueError('Missing or invalid DSP report. Check Studio Link and firmware 0.6.0.')
    values = [sum(x << (7*j) for j, x in enumerate(data[i:i+5])) for i in range(11, 61, 5)]
    report = dict(zip(FIELDS, values[:5]))
    report['playing'] = bool(data[10] & 1)
    report['peakUs'] = {k: round(v / 24, 3) for k, v in zip(STAGES, values[5:])}
    return report


if __name__ == '__main__':
    ports = subprocess.check_output(['amidi', '-l'], text=True)
    ids = re.findall(r'^IO\s+hw:(\d+),0,0\s+SOL-1 FM-1 MIDI 1\s*$', ports, re.M)
    if len(ids) != 1:
        raise SystemExit('Connect one SOL-1 FM-1.')
    fd = os.open(f'/dev/snd/midiC{ids[0]}D0', os.O_RDWR | os.O_NONBLOCK)
    try:
        print(json.dumps(decode(request(fd, query())), indent=2))
    finally:
        os.close(fd)
