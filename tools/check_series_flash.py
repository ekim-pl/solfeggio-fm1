# SPDX-License-Identifier: MPL-2.0
"""Offline checks for a first SLP1 upgrade or a return to a known app image."""
import argparse
import json
from pathlib import Path

from check_backups import check_reads
from check_mvp_flash import APP_START, APP_END, blank, compare

PROJECT_START, PROJECT_END = 0xA4000, 0xC4000
BT_START, BT_END = 0xC4000, 0xC6000


def identity(path):
    meta = json.loads(path.with_suffix('.json').read_text())
    return meta['unit id'].lower(), meta['flash'], meta['bootloader']


def verify(before, after=None, reference=None):
    check_reads(before)
    unit = identity(before[0])
    original = before[0].read_bytes()
    if reference is None and not blank(original[PROJECT_START:PROJECT_END]):
        raise ValueError('Project area occupied. First-use check failed. Preserve the original image.')
    if reference is None and not blank(original[BT_START:BT_END]):
        raise ValueError('Bluetooth area occupied. First-use check failed. Preserve the original image.')
    result = dict(bluetoothAreaBlank=blank(original[BT_START:BT_END]), flash=unit[1], paired=True, projectAreaBlank=blank(original[PROJECT_START:PROJECT_END]))
    if reference:
        check_reads(reference)
        if identity(reference[0]) != unit:
            raise ValueError('Return image belongs to a different device or bootloader')
    if after:
        check_reads(after)
        if identity(after[0]) != unit:
            raise ValueError('Device changed')
        image = after[0].read_bytes()
        result.update(compare(original, image))
        if image[:APP_START]!=original[:APP_START] or image[APP_END:]!=original[APP_END:]:
            raise ValueError('Non-application data changed')
        if reference:
            if image[APP_START:APP_END]!=reference[0].read_bytes()[APP_START:APP_END]:
                raise ValueError('Application area differs from return reference')
            result['returnImageMatched']=True
    return result


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before', nargs=2, type=Path)
    parser.add_argument('--after', nargs=2, type=Path)
    parser.add_argument('--return-reference', nargs=2, type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(verify(args.before, args.after, args.return_reference), indent=2))
    except (ValueError, OSError) as exc:
        parser.exit(1, f'Verification failed: {exc}\n')
