# SPDX-License-Identifier: MPL-2.0
"""Decode only complete, consistent SOL-1 RAM reports from amidi -r."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

HEADER = b'\xf0\x7dSOLB\x01'
FIELDS = ('clockKHz', 'blocks', 'nineLayers', 'allEffects', 'captureBlocks',
          'checked', 'mismatches', 'overBudget', 'late', 'outerPeakTicks',
          'elapsedTicks', 'packets', 'underruns', 'overruns', 'missed', 'stalls')
SIZE = len(HEADER) + 5*(len(FIELDS)+8) + 2
BLOCKS = 10336
TICKS = 24_000_000
PERIOD = 544*256  # UA_TPF TIMER4 ticks per I2S frame


def words_from_reports(raw, header, size):
    if not raw or len(raw) % size:
        raise ValueError('Missing or truncated RAM report')
    frame = raw[:size]
    if raw != frame * (len(raw)//size):
        raise ValueError('Inconsistent repeated reports')
    if not frame.startswith(header) or frame[-1] != 0xf7:
        raise ValueError('Unexpected SysEx header, version or terminator')
    payload = frame[len(header):-1]
    if max(payload) > 127 or sum(payload) % 128:
        raise ValueError('Bad SysEx data or checksum')
    words = [sum(b << (7*k) for k, b in enumerate(payload[i:i+5]))
             for i in range(0, len(payload)-1, 5)]
    if max(words) > 0xffffffff:
        raise ValueError('Field exceeds uint32')
    return words


def decode(raw):
    words = words_from_reports(raw, HEADER, SIZE)
    r = dict(zip(FIELDS, words))
    peaks = words[-8:]
    if (r['clockKHz'] != 360000 or r['blocks'] != BLOCKS or
            r['nineLayers'] != BLOCKS or r['allEffects'] != BLOCKS-7*96 or
            r['checked'] != 800 or not min(peaks) or max(peaks) > r['outerPeakTicks']):
        raise ValueError('Unexpected clock, workload or render counters')
    r['peakTicksByMask'] = peaks
    r['reports'] = len(raw)//SIZE
    return r


def passed(r):
    expected = PERIOD*BLOCKS
    return (abs(r['elapsedTicks']-expected) < TICKS//1000 and
            r['captureBlocks'] == BLOCKS and abs(r['packets']-expected*1000//TICKS) <= 20 and
            max(r['peakTicksByMask']) < 4640*24 and
            r['outerPeakTicks'] < PERIOD and
            not any(r[k] for k in ('mismatches', 'overBudget', 'late',
                                   'underruns', 'overruns', 'missed', 'stalls')))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('image', type=Path, help='Exact RAM binary used for the trial')
    args = parser.parse_args()
    try:
        result = decode(args.capture.read_bytes())
    except ValueError as exc:
        parser.error(str(exc))
    result['imageSHA256'] = sha256(args.image.read_bytes()).hexdigest()
    result['passed'] = passed(result)
    print(json.dumps(result, indent=2))
    raise SystemExit(0 if result['passed'] else 1)
