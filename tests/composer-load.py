# SPDX-License-Identifier: MPL-2.0
"""Exercise all nine tones, six drum rows and four keys on the host renderer."""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile
sys.path.insert(0, 'tools')
from dsp_profile import decode, query


def dense():
    # The shipped Nine Solo project has six configured drums but three empty grids.
    b = bytearray(Path('site/banks/Nine-Solo-120.slp').read_bytes())
    assert len(b) == 14956 and b[16] == 5 and b[10866:10868] == bytes((2, 1))
    for lane in range(3, 6):
        for step in range(16):
            if (step + lane) % 4 and step % 4:
                continue
            b[2992 + lane*458 + step*7] = 1
            for pattern in (10924, 11844):
                b[pattern + 868 + 8*lane + step//8] |= 1 << (step % 8)
    checksum = 2166136261
    for byte in b[:12] + b[16:]:
        checksum = (checksum ^ byte)*16777619 & 0xffffffff
    b[12:16] = checksum.to_bytes(4, 'little')
    return bytes(b)


def wire(cmd, body):
    b = bytes([125, 83, 79, 76, 49, 3, cmd, 1]) + bytes(body)
    return 'sysex ' + (bytes([240])+b+bytes([-sum(b) & 127, 247])).hex(' ') + '\nwait 25\n'


def host(work, commands):
    script = Path(work) / 'load.txt'
    script.write_text('wait 600\nsysex_log out:load.bin\ntap GLO\n' + commands +
                      'wait 100\nexpect store_writes 0\nsysex_log off\n')
    subprocess.run(['app/build/host/sol-1_host', script, work], check=True)
    return (Path(work) / 'load.bin').read_bytes()


def exercise(work, seconds):
    token = host(work, wire(10, bytes(7)))[12:17]
    setup = ''
    b = dense()
    assert b == Path('site/banks/Nine-Six-120.slp').read_bytes()
    for i, off in enumerate(range(0, len(b), 96)):
        payload = [n for x in b[off:off+96] for n in (x & 15, x >> 4)]
        setup += wire(11, [i & 127, i >> 7, *token, *payload])
    notes = ''.join(f'midi USB 90 {k:02x} 55\n' for k in range(72, 76))
    data = host(work, setup + 'expect project_mode 5\nturn SELECT 6\ntap SEL\ntap PLAY\n' +
                notes + f'wait {1000*seconds}\nexpect playing 1\ntap PLAY\nsysex ' + query().hex(' ') + '\n')
    packets = data[:-63].split(bytes([247]))
    assert len(packets) == 157 and all(b[11] == 0 for b in packets[:-1])
    profile = decode(data[-63:])
    print(profile)
    assert profile['blocks'] >= seconds*44100//256
    # A block straddling a phase reset deliberately uses sol_pair_rack.
    # Check the precise number, including wraps on a block boundary.
    loop = (10, 30, 60, 300)[b[138]] * 44100
    crossings = sum(1 for frame in range(loop, profile['blocks']*256, loop) if frame % 256)
    assert profile['blocks'] - profile['fixedToneBlocks'] == crossings, crossings
    assert profile['fourHeldBlocks'] >= seconds*44100//256 - 1


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--seconds', default=4, type=int)
    parser.add_argument('--export', type=Path, help='write the backing project without running the host')
    args = parser.parse_args()
    if args.export:
        project = dense()
        with args.export.open('xb') as f:
            f.write(project)
        sys.exit(0)
    with tempfile.TemporaryDirectory() as work:
        exercise(work, args.seconds)
