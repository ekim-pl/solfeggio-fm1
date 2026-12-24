# SPDX-License-Identifier: MPL-2.0
"""Compare private pre/post M-Flasher reads. Never open a device or print identifiers."""
import argparse
import hashlib
import json
from pathlib import Path
from check_backups import check_reads

SECTOR = 4096
APP_START, APP_END = 0x4000, 0x93000
STORE_START, STORE_END = 0xC8000, 0xCE000
STAGING_START, STAGING_END = 0xE0000, 0xE5000


def blank(data):
    return data.count(255)==len(data)


def preflight(paths):
    check_reads(paths)
    data = paths[0].read_bytes()
    if not blank(data[STORE_START:STORE_END]):
        raise ValueError('MVP storage is occupied. Inspect existing records before first install.')
    return data


def compare(before, after):
    if len(before)!=1048576 or len(after)!=len(before):
        raise ValueError('Invalid flash length')
    changed = [i for i in range(0,len(before),SECTOR)
               if before[i:i+SECTOR]!=after[i:i+SECTOR]]
    app = [i for i in changed if APP_START<=i<APP_END]
    if not app:
        raise ValueError('No application change detected')
    staging = [i for i in changed if STAGING_START<=i<STAGING_END]
    if staging and not blank(after[STAGING_START:STAGING_END]):
        raise ValueError('Unexpected write in platform staging area')
    other = sorted(set(changed)-set(app)-set(staging))
    if other:
        raise ValueError('Unexpected sector changes outside app and staging: '+', '.join(map(hex,other)))
    return {'appSectorsChanged':len(app),'clearedStagingSectors':len(staging),
            'bootAreaUnchanged':True,'remainingDataUnchanged':True}


def postflight(paths, installed):
    before = preflight(paths)
    old = json.loads(paths[0].with_suffix('.json').read_text())
    new = json.loads(installed.with_suffix('.json').read_text())
    after = installed.read_bytes()
    if (new.get('app')!='OK' or new.get('sha256')!=hashlib.sha256(after).hexdigest()
        or any(old[k]!=new.get(k) for k in ('unit id','model','bootloader','flash'))):
        raise ValueError('Unit, bootloader, application or checksum mismatch')
    return compare(before,after)


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before',nargs='+',type=Path)
    parser.add_argument('--installed',type=Path)
    args = parser.parse_args()
    if args.installed:
        print(json.dumps(postflight(args.before,args.installed),indent=2))
    else:
        original = preflight(args.before)
        print('Matching backups, 6 blank storage sectors. Occupied OTA staging sectors:',
              sum(not blank(original[i:i+SECTOR]) for i in range(STAGING_START,STAGING_END,SECTOR)))
