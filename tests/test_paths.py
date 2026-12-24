# SPDX-License-Identifier: MPL-2.0
"""Exercise source discovery without relying on the workspace layout."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import verify_clean


class Paths(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory(prefix='sol layout ')
        self.addCleanup(work.cleanup)
        self.root = Path(work.name) / 'firmware' / 'sol-1'
        self.core = self.root / 'core'
        self.core.mkdir(parents=True)
        for args in (
            ('init', '-q'),
            ('commit', '--allow-empty', '-qm', 'fixture'),
        ):
            subprocess.run(
                ['git', '-c', 'user.name=Fixture', '-c', 'user.email=fixture@example.test', *args],
                cwd=self.core, check=True,
            )
        (self.core / 'Makefile').touch()
        self.studio = Path(work.name) / 'another project' / 'Studio #1'
        (self.studio / 'dist').mkdir(parents=True)
        (self.studio / 'package.json').write_text('{"type":"module"}')
        (self.studio / 'dist/link.js').write_text('export const marker = 27')
        env = patch.dict(os.environ)
        env.start()
        self.addCleanup(env.stop)
        os.environ.pop('SOL_CORE_DIR', None)
        os.environ['SOL_STUDIO_DIR'] = str(self.studio)

    def test_core_without_a_sibling(self):
        revision = verify_clean.git(self.core, 'rev-parse', 'HEAD')
        self.assertEqual(verify_clean.core_source(self.root, revision), self.core)

    def test_explicit_core_must_contain_pinned_commit(self):
        os.environ['SOL_CORE_DIR'] = str(self.core)
        with self.assertRaisesRegex(SystemExit, 'SOL_CORE_DIR.*' + '1' * 40):
            verify_clean.core_source(self.root, '1' * 40)

    def test_explicit_studio_path_with_space_and_hash(self):
        self.assertEqual(verify_clean.studio_source(self.root), self.studio)
        helper = ROOT / 'tests/studio.mjs'
        command = f'import {{ studioModule }} from {helper.as_uri()!r}; console.log((await studioModule("link")).marker)'
        output = subprocess.check_output(['node', '--input-type=module', '-e', command], text=True)
        self.assertEqual(output.strip(), '27')

    def test_bad_studio_override_does_not_fall_back(self):
        os.environ['SOL_STUDIO_DIR'] = str(self.studio / 'absent')
        with self.assertRaisesRegex(SystemExit, 'SOL_STUDIO_DIR'):
            verify_clean.studio_source(self.root)

    def test_integration_uses_override_before_default(self):
        tests_dir = self.root / 'tests'
        tests_dir.mkdir()
        shutil.copy(ROOT / 'tests/integration.mjs', tests_dir)
        helper = ROOT / 'tests/studio.mjs'
        if helper.exists():
            shutil.copy(helper, tests_dir)
        result = subprocess.run(
            ['node', 'tests/integration.mjs'], cwd=self.root, capture_output=True, text=True,
        )
        self.assertIn(str(self.studio / 'dist/presets.js'), result.stderr)
        self.assertNotIn('solfeggio-studio/dist/link.js', result.stderr)


if __name__ == '__main__':
    unittest.main()
