# SPDX-License-Identifier: MPL-2.0
from hashlib import sha256
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import release_02


class Package(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.raw = b'fixture'
        self.digest = sha256(self.raw).digest()
        (self.root / 'sol-1.fwsc').write_bytes(self.raw)
        (self.root / 'sol-1.bin').write_bytes(b'app\x000.2.9a-dev\x00')
        self.sumfile = self.root / 'sol-1.fwsc.sha256'
        self.sumfile.write_text(f'{self.digest.hex()}  sol-1.fwsc\n')

    def validate(self, product='FM-1_52700'):
        with patch.object(release_02.fm1_install, 'load_package', return_value=(product, b'', self.digest)):
            return release_02.validate(self.root)

    def test_valid(self):
        self.assertEqual(self.validate(), self.raw)

    def test_wrong_device(self):
        with self.assertRaisesRegex(ValueError, 'identity'):
            self.validate('FM-1_52800')

    def test_wrong_version(self):
        (self.root / 'sol-1.bin').write_bytes(b'0.1.0-mvp\x00')
        with self.assertRaisesRegex(ValueError, 'version'):
            self.validate()

    def test_wrong_checksum(self):
        self.sumfile.write_text(f'{"0" * 64}  sol-1.fwsc\n')
        with self.assertRaisesRegex(ValueError, 'SHA-256'):
            self.validate()

    def test_archive_has_an_allowlist(self):
        for name in ('bench/combined.bin', 'flash-read.bin', 'app/build/sol-1.bin'):
            with self.assertRaisesRegex(ValueError, 'Unexpected archive entry'):
                release_02.write_archive(self.root / 'trial.zip', {name: b'private'})

    def test_archive_round_trip(self):
        archive = self.root / 'trial.zip'
        release_02.write_archive(archive, {'SOL-1-0.2.9a-dev.fwsc': self.raw})
        with zipfile.ZipFile(archive) as check:
            self.assertEqual(check.namelist(), ['SOL-1-0.2.9a-dev.fwsc'])
            self.assertEqual(check.read(check.namelist()[0]), self.raw)


if __name__ == '__main__':
    unittest.main()
