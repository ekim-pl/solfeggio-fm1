# SPDX-License-Identifier: MPL-2.0
"""Build a private SOL-1 development handoff from committed sources."""
from hashlib import sha256
import json
from pathlib import Path
import shutil
import tempfile
import zipfile

from check_package import fm1_install, validate_identity
from verify_clean import ROOT, checkout, core_source, git, run, studio_source

VERSION = '0.6.0-dev'
NAME = 'SOL-1-' + VERSION
PACKAGE = NAME + '.fwsc'
FILES = (
    'docs/bench/0.6.0.md', 'docs/bench/0.5.3.md', 'docs/bench/0.3.5.md', 'docs/bench/0.3.4.md', 'docs/bench/0.3.0a.md', 'docs/bench/0.3.0.md', 'site/display/index.html', 'site/display/display.css', 'site/display/display.js', 'docs/player.md', 'docs/validation.md',
    'README.md', 'docs/hardware.md',
    *('docs/images/'+n+'.png' for n in ('home','bluetooth','settings','cabin','timeline','nine','evolve','session','space','texture','random','factory',
                                     'monitor','last-play','fx-peaks','progress','restore')),
    'LICENSE', 'core/NOTICE', 'base/NOTICE', 'base/LICENSING.md',
    'base/LICENSES/Apache-2.0.txt', 'base/LICENSES/BSD-2-Clause-micro-ecc.txt',
    'base/LICENSES/GPL-3.0.txt', 'base/bsp/NOTICE', 'base/bsp/LICENSING.md',
    'base/bsp/LICENSES/Apache-2.0.txt', 'base/bsp/LICENSES/GPL-3.0-only.txt',
    'docs/bench/0.2.9a.md', 'docs/bench/0.2.9.md', 'docs/bench/0.2.8.md', 'docs/bench/0.2.7.md', 'docs/bench/0.2.6.md', 'docs/bench/0.2.5.md', 'docs/bench/0.2.4.md', 'docs/bench/0.2.3.md', 'docs/bench/0.2.2.md', 'docs/bench/0.2.1.md',
)
ALLOWED = {*FILES, PACKAGE, 'manifest.json', 'SHA256SUMS'}


def validate(build):
    package = build / 'sol-1.fwsc'
    product, _, digest = fm1_install.load_package(package, False)
    validate_identity('FM-1_529', product)
    raw = package.read_bytes()
    if (digest != sha256(raw).digest() or
            (build / 'sol-1.fwsc.sha256').read_text().split() != [digest.hex(), package.name]):
        raise ValueError('Package SHA-256 disagrees with the build checksum')
    if VERSION.encode() + b'\0' not in (build / 'sol-1.bin').read_bytes():
        raise ValueError(f'Application version must be {VERSION}')
    return raw


def write_archive(target, files):
    if unexpected := files.keys() - ALLOWED:
        raise ValueError(f'Unexpected archive entry: {sorted(unexpected)}')
    with tempfile.TemporaryDirectory(prefix='.bundle-', dir=target.parent) as work:
        staging = Path(work) / target.name
        with zipfile.ZipFile(staging, 'w') as archive:
            for name, data in sorted(files.items()):
                entry = zipfile.ZipInfo(name)
                entry.create_system = 3
                entry.external_attr = 0o100644 << 16
                archive.writestr(entry, data, compress_type=zipfile.ZIP_DEFLATED)
        with zipfile.ZipFile(staging) as archive:
            if archive.testzip() or sorted(archive.namelist()) != sorted(files):
                raise ValueError('Archive verification failed')
            if any(archive.read(name) != data for name, data in files.items()):
                raise ValueError('Archive contents differ from the verified inputs')
        staging.replace(target)


def bundle(temp):
    firmware = temp / 'sol-1'
    revisions = {
        'sol-1': git(ROOT, 'rev-parse', 'HEAD'),
        'solfeggio-studio': git(studio_source(ROOT), 'rev-parse', 'HEAD'),
        'solfeggio-core': git(ROOT, 'rev-parse', 'HEAD:core'),
        'fm1-base': git(ROOT, 'rev-parse', 'HEAD:base'),
    }
    revisions['felucca-bsp'] = git(ROOT / 'base', 'rev-parse', revisions['fm1-base'] + ':bsp')
    checkout(ROOT, firmware, revisions['sol-1'])
    checkout(core_source(ROOT, revisions['solfeggio-core']), firmware / 'core', revisions['solfeggio-core'])
    checkout(ROOT / 'base', firmware / 'base', revisions['fm1-base'])
    checkout(ROOT / 'base/bsp', firmware / 'base/bsp', revisions['felucca-bsp'])
    shutil.copytree(ROOT / 'base/.toolchain', firmware / 'base/.toolchain', symlinks=True)
    run(firmware, 'make', 'target')
    build = firmware / 'app/build'
    raw = validate(build)
    files = {path: (firmware / path).read_bytes() for path in FILES}
    files[PACKAGE] = raw
    manifest = {
        'version': VERSION, 'product': 'FM-1_52900', 'revisions': revisions,
        'memoryBytes': json.loads((build / 'sizes.json').read_text()),
        'status': 'development build, FM-1 Flasher panel support, see validation notes',
        'guide': 'docs/bench/0.6.0.md', 'package': PACKAGE, 'sha256': sha256(raw).hexdigest(),
    }
    files['manifest.json'] = (json.dumps(manifest, indent=2, sort_keys=True) + '\n').encode()
    files['SHA256SUMS'] = ''.join(
        f'{sha256(data).hexdigest()}  {name}\n' for name, data in sorted(files.items())
    ).encode()
    output = ROOT / 'app/build/releases' / VERSION
    output.mkdir(parents=True, exist_ok=True)
    target = output / (NAME + '.zip')
    write_archive(target, files)
    digest = sha256(target.read_bytes()).hexdigest()
    target.with_suffix('.zip.sha256').write_text(f'{digest}  {target.name}\n')
    print(target, digest, flush=True)


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(prefix='sol-1-release-02-') as work:
        bundle(Path(work))
