# SPDX-License-Identifier: MPL-2.0
"""Offline verification of paired M-Flasher FM-1 BIN/JSON reads. Never open USB."""
import argparse
import hashlib
import json
from pathlib import Path
import re


def check_reads(files):
    first = None
    seen = set()
    for path in files:
        if path.suffix != '.bin':
            raise ValueError('Select the .bin file of each backup')
        stat = path.stat()
        key = stat.st_dev, stat.st_ino
        if key in seen or stat.st_size != 1048576:
            raise ValueError('Need distinct 1 MiB FM-1 reads')
        seen.add(key)
        meta = json.loads(path.with_suffix('.json').read_text())
        if not isinstance(meta, dict) or meta.get('model') != 'FM-1' or meta.get('app') != 'OK':
            raise ValueError('Missing FM-1 identity or app check')
        if meta.get('flash') not in ('0x856014', '0xB36014'):
            raise ValueError('Unknown FM-1 flash')
        uid = meta.get('unit id')
        if (not isinstance(uid, str) or not re.fullmatch('[a-fA-F0-9]{16}', uid)
                or uid.lower() in ('0'*16, 'f'*16)):
            raise ValueError('Missing or invalid unit ID')
        data = path.read_bytes()
        if len(data) != 1048576 or hashlib.sha256(data).hexdigest() != meta.get('sha256'):
            raise ValueError('Image length or SHA-256 mismatch')
        if not all(isinstance(meta.get(k), str) and meta[k].strip() for k in ('bootloader', 'firmware')):
            raise ValueError('Missing firmware or bootloader identity')
        identity = uid.lower(), meta['flash'], meta.get('bootloader'), meta.get('firmware')
        if first is None:
            first = identity, data
        elif identity != first[0] or data != first[1]:
            raise ValueError('Unit, metadata or flash contents changed')
    if len(seen) < 2:
        raise ValueError('Supply at least two separate reads')
    return len(seen)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('images', type=Path, nargs='+')
    try:
        count = check_reads(parser.parse_args().images)
    except (OSError, ValueError) as error:
        parser.exit(1, f'Backup verification failed: {error}\n')
    print(f'{count} matching FM-1 images, 1048576 bytes each. Unit IDs and SHA-256 verified.')
