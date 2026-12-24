# SPDX-License-Identifier: MPL-2.0
"""Check the panel RAM trial. Report human input separately from the automated pass."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

if __package__:
    from .standalone import words_from_reports
else:
    from standalone import words_from_reports

HEADER = b'\xf0\x7dSOLP\x01'
FIELDS = ('clockKHz elapsedMs scanTicks frames canvasCuts layoutErrors spiTimeouts mixerHash '
          'demoPages demoBlocks nineLayers allFx captureBlocks renderPeakTicks overBudget '
          'audioInitError dmaHalves lateHalves dmaGaps isrPeakTicks '
          'usbPackets underruns overruns missed stalls '
          'buttons keys clockwise anticlockwise manualPages adcTimeouts masterMin masterMax').split()
SIZE = len(HEADER) + 5*len(FIELDS) + 2


def decode(raw, *, manual=True):
    r = dict(zip(FIELDS, words_from_reports(raw, HEADER, SIZE), strict=True))
    r['reports'] = len(raw)//SIZE
    # In the automated-only trial the ADC extrema are untouched sentinels.
    if not manual:
        if (r['masterMin'],r['masterMax'])!=(1023,0) or any(
                r[k] for k in ('buttons','keys','clockwise','anticlockwise','manualPages')):
            raise ValueError('Unexpected manual input in automatic trial')
        r['masterMin']=r['masterMax']=None
    if (r['buttons'] >= 1 << 14 or r['keys'] >= 1 << 27 or
            max(r['clockwise'], r['anticlockwise']) >= 128 or
            max(r['demoPages'], r['manualPages']) >= 1 << 11 or
            (manual and not 0 <= r['masterMin'] <= r['masterMax'] <= 1023)):
        raise ValueError('Impossible panel counters')
    return r


def check(r, expected_hash):
    blocks = r['demoBlocks']
    r['panelPassed'] = (r['clockKHz'] == 360000 and 72000 <= r['elapsedMs'] < 73000
                        and 710000 <= r['scanTicks'] <= 730000 and r['frames'] >= 220
                        and r['demoPages'] == 2047 and r['mixerHash'] == expected_hash
                        and not any(r[k] for k in ('canvasCuts', 'layoutErrors', 'spiTimeouts', 'adcTimeouts')))
    r['audioPassed'] = (not any(r[k] for k in ('audioInitError', 'lateHalves', 'dmaGaps',
                         'overBudget', 'underruns', 'overruns', 'missed', 'stalls'))
                        and 12390 <= r['dmaHalves'] <= 12440 and 69000 <= r['usbPackets'] <= 72500
                        and 3780 <= blocks <= 3800 and blocks == r['nineLayers'] == r['allFx'] == r['captureBlocks']
                        and 0 < r['renderPeakTicks'] < 4640*24
                        and r['renderPeakTicks'] <= r['isrPeakTicks'] < 544*256)
    return r['panelPassed'] and r['audioPassed']


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('image', type=Path)
    args = parser.parse_args()
    try:
        result = decode(args.capture.read_bytes())
    except ValueError as exc:
        parser.error(str(exc))
    result['imageSHA256'] = sha256(args.image.read_bytes()).hexdigest()
    result['passed'] = check(result, int((args.image.parent/'panel-hash.txt').read_text()))
    print(json.dumps(result, indent=2))
    raise SystemExit(0 if result['passed'] else 1)
