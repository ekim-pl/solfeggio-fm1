# SPDX-License-Identifier: MPL-2.0
"""Rebuild committed local sources and compare them to the developer artifacts."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def run(path, *cmd, env=None):
    print('+', path.name, *cmd, flush=True)
    subprocess.run(cmd, check=True, cwd=path, env=env)


def git(path, *cmd):
    return subprocess.check_output(['git', *cmd], cwd=path, text=True).strip()


def has_file(path, name):
    return (path / name).is_file()


def is_checkout(path):
    if not path.is_dir():
        return False
    result = subprocess.run(
        ['git', 'rev-parse', '--show-toplevel'], cwd=path,
        capture_output=True, text=True,
    )
    return result.returncode == 0 and Path(result.stdout.strip()).resolve() == path


def studio_source(root):
    override = os.environ.get('SOL_STUDIO_DIR')
    path = Path(override).resolve() if override is not None else root.parent / 'solfeggio-studio'
    if override == '' or not has_file(path, 'package.json'):
        raise SystemExit(f'SOL_STUDIO_DIR must point to a Studio checkout with package.json: {path}')
    return path


def core_source(root, revision):
    override = os.environ.get('SOL_CORE_DIR')
    if override == '':
        raise SystemExit('SOL_CORE_DIR must point to a Core checkout')
    candidates = ([Path(override).resolve()] if override is not None
                  else [root / 'core', root.parent / 'solfeggio-core'])
    for path in candidates:
        if is_checkout(path) and has_file(path, 'Makefile'):
            result = subprocess.run(
                ['git', 'cat-file', '-e', revision + '^{commit}'], cwd=path,
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
            )
            if result.returncode == 0:
                return path
    raise SystemExit(
        f'SOL_CORE_DIR: cannot find pinned Core commit {revision} in '
        + ', '.join(map(str, candidates))
    )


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
    core = firmware / 'core'
    rev = git(ROOT, 'rev-parse', 'HEAD')
    core_rev = git(ROOT, 'rev-parse', rev + ':core')
    base_rev = git(ROOT, 'rev-parse', rev + ':base')
    bsp_rev = git(ROOT / 'base', 'rev-parse', base_rev + ':bsp')
    studio_repo = studio_source(ROOT)
    if not is_checkout(studio_repo):
        raise SystemExit(f'SOL_STUDIO_DIR must point to a Git checkout: {studio_repo}')
    core_repo = core_source(ROOT, core_rev)
    studio_rev = git(studio_repo, 'rev-parse', 'HEAD')
    checkout(ROOT, firmware, rev)
    checkout(studio_repo, studio, studio_rev)
    checkout(core_repo, core, core_rev)
    checkout(ROOT / 'base', firmware / 'base', base_rev)
    checkout(ROOT / 'base/bsp', firmware / 'base/bsp', bsp_rev)
    # Reuse only the provisioned toolchains. Avoid copying any generated sources.
    shutil.copytree(ROOT / 'base/.toolchain', firmware / 'base/.toolchain', symlinks=True)
    run(core, 'make', 'parity', 'CFLAGS=-fsanitize=undefined -fno-sanitize-recover=all')
    compare(core / 'build/sol.wasm', studio / 'public/sol.wasm')
    compare(core / 'build/project.slp', studio / 'public/example.slp')
    run(firmware, 'make', 'target', 'bench')
    for name in ('sol-1.bin', 'sol-1.fwsc', 'bench/probe.bin', 'bench/standalone.bin',
                 'bench/link.bin', 'bench/panel.bin', 'bench/screen.bin', 'bench/combined.bin'):
        compare(firmware / 'app/build' / name, ROOT / 'app/build' / name)
    run(studio, 'npm', 'ci', '--offline', '--no-audit', '--no-fund')
    run(studio, 'npm', 'test')
    run(studio, 'npm', 'run', 'build:pages')
    run(studio, 'npm', 'run', 'test:link')
    run(firmware, 'make', 'integration', 'long', 'soak', 'link-soak',
        env={**os.environ, 'SOL_STUDIO_DIR': str(studio), 'SOL_CORE_DIR': str(core)})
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
