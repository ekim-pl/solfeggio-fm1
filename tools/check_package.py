"""Read-only validation of the development or stable package. No MIDI operations."""
# SPDX-License-Identifier: MPL-2.0
import argparse
import json
from pathlib import Path
import re
import sys
import tomllib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'base/tools'))
import fm1_install
import firmware_json


def product_id(prefix, release=None):
    if release is None:
        return prefix + '00'
    if not re.fullmatch(r'[0-9]{1,2}\.[0-9]{1,2}\.[0-9]{1,2}', release):
        raise ValueError('Expected stable version X.Y.Z')
    return prefix + ''.join(part.zfill(2) for part in release.split('.'))


def validate_identity(prefix, product, catalog=None, release=None):
    if not re.fullmatch(r'FM-1_[1-9][0-9]{2}', prefix):
        raise ValueError('Use a distinct three-digit SOL-1 prefix outside the stock range')
    if product != product_id(prefix, release) or fm1_install.is_stock(product):
        raise ValueError(f'Unexpected package identity {product}')
    if catalog is not None:
        products = {p.get('product') for p in catalog['firmwares']}
        ids = {p for p in products if p and re.fullmatch(r'FM-1_[0-9]+', p)}
        if not ids:
            raise ValueError('Catalog has no FM-1 product identities')
        conflicts = sorted(p for p in ids if p.startswith(prefix))
        if conflicts:
            raise ValueError('Short handshake conflicts with ' + ', '.join(conflicts))
        print(f'{len(ids)} unique numeric FM-1 IDs checked, no prefix conflict in this catalog')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--catalog', type=Path, help='local awesome-fm1 catalog.json')
    parser.add_argument('--release', help='stable version X.Y.Z')
    args = parser.parse_args()
    conf = tomllib.loads((ROOT / 'app/fm1.toml').read_text())
    out = ROOT / 'app/build'
    pkg = out / 'sol-1.fwsc'
    if args.release is not None:
        product_id(conf['id_prefix'], args.release)
        pkg = out / f'sol-1-{args.release}.fwsc'
        if args.release.encode() + b'\0' not in (out / 'sol-1.bin').read_bytes():
            raise ValueError('Wrong application version')
    product, _, digest = fm1_install.load_package(pkg, False)
    validate_identity(conf['id_prefix'], product, json.loads(args.catalog.read_text()) if args.catalog else None, args.release)
    if fm1_install.LOADER_MARK not in pkg.read_bytes():
        raise ValueError('Missing loader marker')
    meta = json.loads((out / 'firmware.json').read_text())
    if meta['name'] != 'SOL-1' or meta['id'] != 'sol-1' or meta['hardware']['models'] != ['FM-1']:
        raise ValueError('Unexpected hub metadata')
    if set(meta['hardware']['flash']) != set(firmware_json.flash_ids()):
        raise ValueError('Flash compatibility differs from the platform')
    if set(meta['hardware']['features']) != {'bluetooth-midi', 'bluetooth-audio', 'usb-audio-in', 'usb-audio-out', 'screen-reader'}:
        raise ValueError('Unexpected hardware features')
    checksum = pkg.with_suffix('.fwsc.sha256').read_text().split()
    if checksum != [digest.hex(), pkg.name]:
        raise ValueError('Incorrect local package checksum')
    print(f'{product}, short {conf["id_prefix"]}, {pkg.stat().st_size} B, SHA-256 {digest.hex()}')
    missing = [k for k in firmware_json.REQUIRED if not conf.get(k)]
    if '.invalid/' in (ROOT / 'app/words.tsv').read_text():
        missing.append('published reader URL')
    if args.release:
        if missing:
            raise ValueError('Missing publication metadata: ' + ', '.join(missing))
        return
    print('Development only. Outstanding publication metadata:', ', '.join(missing) or 'none')


if __name__ == '__main__':
    main()
