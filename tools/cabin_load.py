# SPDX-License-Identifier: MPL-2.0
"""Read-only FM-1 mixed load monitor. Requires GLO, F32 and active Cabin PLAY."""
import argparse
from array import array
import json
import os
from pathlib import Path
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

from check_installed import request, ROOT


def check_run(start, end, build, seconds):
    for status in (start, end):
        if not status or status['source'] != 'target' or status['build'] != build:
            raise ValueError('Missing target report or wrong build. Check GLO.')
        if not status['playing'] or status['saturated']:
            raise ValueError('Need uninterrupted PLAY and unsaturated counters')
        for field in ('overBudget', 'xruns', 'usbInErrors', 'usbOutErrors'):
            if status[field]:
                raise ValueError(f"{field} since PLAY: {status[field]}")
    if start.get('jedec') not in ('856014', 'B36014') or end.get('jedec')!=start['jedec']:
        raise ValueError('Unknown or changed FM-1 flash')
    if start['playNumber'] != end['playNumber']:
        raise ValueError('PLAY session changed')
    blocks = end['activeBlocks'] - start['activeBlocks']
    if blocks<0 or (seconds and blocks==0):
        raise ValueError('Non-monotonic block count')
    for key in ('nineLayerBlocks', 'allFxBlocks', 'linkBlocks'):
        if end[key] - start[key] != blocks:
            raise ValueError(f'Incomplete F32 mix: {key}')
    # A capture may begin and end partway through a device block.
    minimum = seconds * 44100 // 256 - 1
    if blocks < minimum or end['captureBlocks'] - start['captureBlocks'] < minimum:
        raise ValueError('Incomplete device capture')
    peak = max(p['peakTicks'] or 0 for p in end['fxPeaks'])
    if not 0 < peak < 111360:
        raise ValueError(f'Invalid render peak: {peak}')
    return peak


def check_audio(data):
    if len(data) != 44100 * 4:
        raise ValueError('Short stereo capture')
    samples = array('h', data)
    if sys.byteorder != 'little':
        samples.byteswap()
    peak = max(map(abs, samples))
    if not 0 < peak < 32767:
        raise ValueError(f'Silent or full-scale second: {peak}')
    return peak


def report(fd):
    payload = bytes.fromhex('7d 53 4f 4c 31 02 0d 4d')
    raw = request(fd, b'\xf0' + payload + bytes([-sum(payload) & 127, 247]), .25)
    script = """import {studioModule} from './tests/studio.mjs';
        const {parseSessionReport} = await studioModule('link');
        console.log(JSON.stringify(parseSessionReport(Buffer.from(process.argv[1],'hex'),77)))"""
    return json.loads(subprocess.check_output(
        ['node', '--input-type=module', '-e', script, raw.hex()], cwd=ROOT, timeout=5))


def capture(card, duration):
    command = ['arecord', '--fatal-errors', '-q', '-D', f'hw:{card},0', '-t', 'raw',
               '-d', str(duration), '-f', 'S16_LE', '-c2', '-r44100']
    with subprocess.Popen(command, stdout=subprocess.PIPE) as audio:
        try:
            for _ in range(duration):
                yield check_audio(audio.stdout.read(44100 * 4))
            if audio.wait(timeout=5):
                raise ValueError('ALSA capture failed')
        finally:
            if audio.poll() is None:
                audio.terminate()


def measure(fd, card, args, output):
    start = report(fd)
    check_run(start, start, args.build, 0)
    def log(**row):
        print(json.dumps(row), file=output, flush=True)
    log(start=start, seconds=args.seconds)
    peak = sec = 0
    # Keep draining ALSA while the Studio decoder handles MIDI snapshots.
    with ThreadPoolExecutor(max_workers=1) as pool:
        pending = None
        for sec, level in enumerate(capture(card, args.seconds), 1):
            peak = max(peak, level)
            if pending and pending.done():
                status = pending.result()
                log(second=at, report=status)
                check_run(start, status, args.build, at)
                pending = None
            if sec % 10 == 0 and sec < args.seconds and pending is None:
                at = sec
                pending = pool.submit(report, fd)
        if pending:
            status = pending.result()
            log(second=at, report=status)
            check_run(start, status, args.build, at)
    if sec != args.seconds:
        raise ValueError(f"Only {sec} complete seconds of audio")
    end = report(fd)
    log(end=end, pcmPeak=peak)
    ticks = check_run(start, end, args.build, args.seconds)
    log(complete=True, peakTicksSincePlay=ticks, peakUs=ticks/24, marginUs=(111360-ticks)/24,
        jedec=end['jedec'], build=end['build'], seconds=sec)
    print(f'{args.seconds} s, peak since PLAY {ticks}/111360 ticks, PCM {peak}/32768')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', help='eight-digit build ID from target build log')
    parser.add_argument('output', type=Path, help='new private JSONL report')
    parser.add_argument('--seconds', type=int, choices=(60, 300, 1800), default=1800)
    args = parser.parse_args()
    ports = subprocess.check_output(['amidi', '-l'], text=True)
    cards = re.findall(r'^IO\s+hw:(\d+),0,0\s+SOL-1 FM-1 MIDI 1\s*$', ports, re.M)
    if len(cards) != 1:
        raise SystemExit('Expected one SOL-1 FM-1')
    fd = os.open(f'/dev/snd/midiC{cards[0]}D0', os.O_RDWR | os.O_NONBLOCK)
    try:
        with args.output.open('x') as output:
            measure(fd, cards[0], args, output)
    finally:
        os.close(fd)


if __name__ == '__main__':
    main()
