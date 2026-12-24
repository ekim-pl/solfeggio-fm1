# SPDX-License-Identifier: MPL-2.0
"""Compare a recorded M-Flasher run-ram transcript to the native SOL-1 renderer."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from statistics import median
import struct
import subprocess

BUILD = Path(__file__).resolve().parents[1] / 'app/build/bench'
INIT, CLOCK, DRY = 0xfc60, 0xfc69, 0xfc61
LABELS = ['dry', 'noise', 'delay', 'noise_delay', 'reverb', 'noise_reverb',
          'delay_reverb', 'noise_delay_reverb']


def schedule(repeats):
    # Exercise filled delay lines (8192 frames) before collecting statistics.
    return ([INIT, CLOCK] + [DRY+7]*32 +
            [DRY+mask for mask in range(8) for _ in range(repeats)] + [CLOCK])


def native(ops):
    result = subprocess.run([BUILD/'reference'], input='\n'.join(f'{op:x}' for op in ops),
                            text=True, capture_output=True, check=True)
    return [bytes.fromhex(line) for line in result.stdout.splitlines()]


def replies(text):
    rows = []
    for line in text.splitlines():
        if line.startswith('0x'):
            prefix, payload = line.split(':', 1)
            packet = bytes.fromhex(payload)
            if len(packet) != 16 or int(prefix, 16) != int.from_bytes(packet[:2], 'big'):
                raise ValueError('Bad reply length or echoed opcode')
            rows.append(packet)
    return rows


def compare(rows, repeats):
    ops = schedule(repeats)
    if len(ops) != len(rows):
        raise ValueError(f'Expected {len(ops)} replies, received {len(rows)}')
    reference = native(ops)
    if len(reference) != len(ops) or rows[0] != reference[0]:
        raise ValueError('Invalid SOL-1 header')
    if rows[1] != rows[-1]:
        raise ValueError('CPU clock changed during trial')
    sys, mux, stock = struct.unpack('>III', rows[1][4:])
    samples = [[] for _ in LABELS]
    mismatches = []
    for i, (op, row, expected) in enumerate(zip(ops, rows, reference)):
        code, schema, status, number, ticks, digest = struct.unpack('>HBBIII', row)
        if code != op or schema != 1 or status:
            raise ValueError(f'Unexpected reply at {i}')
        if op in (INIT, CLOCK):
            continue
        if number != i-1 or not ticks:
            raise ValueError(f'Invalid block number or timer at {i}')
        if row[12:] != expected[12:]:
            mismatches.append(number)
        if number > 32:
            samples[op-DRY].append(ticks)
    return {
        'scope': 'SOL-1 F32 RAM renderer under USB ROM, no audio I/O',
        'probeSha256': sha256((BUILD/'probe.bin').read_bytes()).hexdigest(),
        'clock': {'sys': sys, 'mux': mux, 'stockConfiguration': bool(stock)},
        'framesPerBlock': 256, 'warmupBlocks': 32, 'blocksCompared': len(ops)-3,
        'mismatches': len(mismatches), 'firstMismatch': mismatches[0] if mismatches else None,
        'blocksPerMask': repeats, 'timerHz': 24000000,
        'ticks': {label: {'min': min(s), 'median': median(s), 'max': max(s)}
                  for label, s in zip(LABELS, samples)},
    }


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', type=Path)
    parser.add_argument('--repeats', type=int, default=96, choices=range(1, 257), metavar='1..256')
    args = parser.parse_args()
    report = compare(replies(args.log.read_text()), args.repeats)
    print(json.dumps(report, indent=2))
    if report['mismatches']:
        raise SystemExit('One or more block fingerprints differ')
