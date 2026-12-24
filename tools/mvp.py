# SPDX-License-Identifier: MPL-2.0
"""Build a deterministic, private MVP handoff from the verified checkout."""
from hashlib import sha256
import json
from pathlib import Path
import zipfile

VERSION = '0.1.0-mvp'
NAME = 'SOL-1-'+VERSION
DIGEST = '2b28a51d2094fa603151ca75f05e55405eef7b12f333cd091779984d7326e764'


def bundle(firmware, revisions, output):
    package = (firmware/'app/build/sol-1.fwsc').read_bytes()
    if sha256(package).hexdigest()!=DIGEST:
        raise ValueError('This binary is not the reviewed 0.1 MVP')
    files = {NAME+'.fwsc':package}
    for path in ('LICENSE','base/NOTICE','base/LICENSING.md','base/bsp/NOTICE',
                 'base/bsp/LICENSING.md','core/NOTICE','docs/mvp.md','docs/tryby.md',
                 'docs/hardware.md','docs/verification.md','docs/bench/README.md',
                 'docs/bench/combined.json','docs/bench/screen.json',
                 'docs/bench/panel.json','docs/bench/panel-rom.json','docs/bench/link.json'):
        files[path] = (firmware/path).read_bytes()
    for folder,pattern in (('docs/images','*.png'),('base/LICENSES','*.txt'),('base/bsp/LICENSES','*.txt')):
        for p in (firmware/folder).glob(pattern):
            files[p.relative_to(firmware).as_posix()] = p.read_bytes()
    manifest = dict(name='SOL-1',version=VERSION,product='FM-1_52700',build='8A30C319',
                    status='private prototype',guide='docs/mvp.md',revisions=revisions,
                    package=NAME+'.fwsc',sha256=DIGEST)
    files['manifest.json'] = (json.dumps(manifest,indent=2,sort_keys=True)+'\n').encode()
    files['SHA256SUMS'] = ''.join(f'{sha256(files[k]).hexdigest()}  {k}\n' for k in sorted(files)).encode()
    output.mkdir(parents=True,exist_ok=True)
    target = output/(NAME+'.zip')
    tmp = target.with_suffix('.zip.tmp')
    with zipfile.ZipFile(tmp,'w') as archive:
        for path,data in sorted(files.items()):
            info = zipfile.ZipInfo(path)
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            archive.writestr(info,data,compress_type=zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(tmp) as archive:
        if set(archive.namelist())!=set(files) or any(archive.read(k)!=v for k,v in files.items()):
            raise ValueError('Archive mismatch')
    tmp.replace(target)
    digest = sha256(target.read_bytes()).hexdigest()
    target.with_suffix('.zip.sha256').write_text(f'{digest}  {target.name}\n')
    print('MVP bundle',target,digest)
