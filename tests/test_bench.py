# SPDX-License-Identifier: MPL-2.0
"""Offline regressions. No USB or M-Flasher required."""
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from bench.compare import BUILD, compare, native, replies, schedule
from tools.check_backups import check_reads


class ProbeTest(unittest.TestCase):
    def test_device_vector(self):
        actual = native(schedule(96))
        expected = (ROOT / 'tests/fixtures/f32-checksums.txt').read_text().splitlines()
        self.assertEqual(len(expected), 800)
        self.assertEqual([row[12:].hex() for row in actual[2:-1]], expected)

    def test_image(self):
        image = (BUILD / 'probe.bin').read_bytes()
        listing = (BUILD / 'probe.list').read_text()
        self.assertTrue(0 < len(image) <= 32768)
        self.assertRegex(listing, r'probe_entry:\s+1c28000:')
        self.assertNotRegex(listing, r'(?m)^\w+\s+.*\s(?:fl_|plat_store_|fm1_clock_set|fm1_flash_)[a-zA-Z0-9_]+$')
        self.assertIn('app_render:', listing)

    def test_strict_transcript(self):
        rows = native(schedule(2))
        # Host clocks may be coarse. Use synthetic one-tick timing in parser tests.
        for i in range(2, len(rows)-1):
            rows[i] = rows[i][:8] + bytes.fromhex('00000001') + rows[i][12:]
        log = '\n'.join(f'0x{r[:2].hex().upper()}: {r.hex(" ")}' for r in rows)
        self.assertEqual(compare(replies(log), 2)['mismatches'], 0)
        with self.assertRaises(ValueError):
            replies('0xFC60: fc 61 01')
        for bad in (rows[:-1], rows[:3]+[rows[2]]+rows[4:], rows[:-1]+[rows[0]]):
            with self.assertRaises(ValueError):
                compare(bad, 2)
        rows[2] = rows[2][:-1] + bytes([rows[2][-1] ^ 1])
        self.assertEqual(compare(rows, 2)['firstMismatch'], 1)


class BackupTest(unittest.TestCase):
    def test_reject_unknown_changed_or_duplicate(self):
        with tempfile.TemporaryDirectory() as work:
            a, b = [Path(work)/name for name in ('a.bin', 'b.bin')]
            def save(path, data, **changes):
                path.write_bytes(data)
                meta = {'model':'FM-1', 'flash':'0xB36014', 'app':'OK',
                        'unit id':'1234567812345678', 'firmware':'test', 'bootloader':'test',
                        'sha256':hashlib.sha256(data).hexdigest(), **changes}
                path.with_suffix('.json').write_text(json.dumps(meta))
            data = bytes(1048576)
            save(a, data)
            save(b, data)
            self.assertEqual(check_reads([a,b]), 2)
            for paths in ([a], [a,a]):
                with self.assertRaises(ValueError):
                    check_reads(paths)
            for bad in ({'flash':'0x000000'}, {'unit id':'1234567812345679'},
                        {'unit id':'f'*16}, {'model':'other'}, {'app':'bad'}, {'sha256':'0'*64}):
                save(b, data, **bad)
                with self.assertRaises(ValueError):
                    check_reads([a,b])
            for bad in (data[:-1], data[:-1]+b'x'):
                save(b, bad)
                with self.assertRaises(ValueError):
                    check_reads([a,b])


if __name__ == '__main__':
    unittest.main()
