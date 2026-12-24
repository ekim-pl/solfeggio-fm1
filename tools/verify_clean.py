# SPDX-License-Identifier: MPL-2.0
"""Rebuild committed local sources and compare them to the developer artifacts."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
STUDIO = ROOT.parent / 'solfeggio-studio'
CORE = ROOT.parent / 'solfeggio-core'


def run(path, *cmd):
    print('+', path.name, *cmd, flush=True)
    subprocess.run(cmd, check=True, cwd=path)


def git(path, *cmd):
    return subprocess.check_output(['git', *cmd], cwd=path, text=True).strip()


def checkout(source, dest, revision):
    print(dest.name, revision, flush=True)
    run(dest.parent, 'git', 'clone', '--quiet', '--no-checkout', '--no-hardlinks',
        str(source), str(dest))
    run(dest, 'git', 'checkout', '--quiet', '--detach', revision)


def compare(a, b):
    if a.read_bytes() != b.read_bytes():
        raise SystemExit(f'Artifact mismatch: {a} and {b}')
    print('Byte-identical', a.name, hashlib.sha256(a.read_bytes()).hexdigest(), flush=True)


def verify(temp, mvp=False):
    firmware = temp / 'sol-1'
    studio = temp / 'solfeggio-studio'
    core = temp / 'solfeggio-core'
    rev = git(ROOT, 'rev-parse', 'HEAD')
    core_rev = git(ROOT, 'rev-parse', rev + ':core')
    base_rev = git(ROOT, 'rev-parse', rev + ':base')
    bsp_rev = git(ROOT / 'base', 'rev-parse', base_rev + ':bsp')
    checkout(ROOT, firmware, rev)
    studio_rev = git(STUDIO, 'rev-parse', 'HEAD')
    checkout(STUDIO, studio, studio_rev)
    checkout(CORE, core, core_rev)
    checkout(CORE, firmware / 'core', core_rev)
    checkout(ROOT / 'base', firmware / 'base', base_rev)
    checkout(ROOT / 'base/bsp', firmware / 'base/bsp', bsp_rev)
    # Reuse only the provisioned toolchains. Avoid copying any generated sources.
    shutil.copytree(ROOT / 'base/.toolchain', firmware / 'base/.toolchain', symlinks=True)
    run(core, 'make', 'parity', 'CFLAGS=-fsanitize=undefined -fno-sanitize-recover=all')
    compare(core / 'build/sol.wasm', studio / 'public/sol.wasm')
    run(firmware, 'make', 'target', 'bench')
    for name in ('sol-1.bin', 'sol-1.fwsc', 'bench/probe.bin', 'bench/standalone.bin',
                 'bench/link.bin', 'bench/panel.bin', 'bench/screen.bin', 'bench/combined.bin'):
        compare(firmware / 'app/build' / name, ROOT / 'app/build' / name)
    run(studio, 'npm', 'ci', '--offline', '--no-audit', '--no-fund')
    run(studio, 'npm', 'test')
    run(studio, 'npm', 'run', 'build:pages')
    run(studio, 'npm', 'run', 'test:link')
    run(firmware, 'make', 'integration', 'long', 'soak', 'link-soak')
    if mvp:
        from mvp import bundle
        revisions = {'sol-1':rev, 'solfeggio-studio':studio_rev, 'solfeggio-core':core_rev,
                     'fm1-base':base_rev, 'felucca-bsp':bsp_rev}
        bundle(firmware,revisions,ROOT/'app/build/mvp')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mvp',action='store_true',help='bundle the verified private prototype')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='sol-1-verify-') as work:
        verify(Path(work),args.mvp)
    print('Clean verification passed')
