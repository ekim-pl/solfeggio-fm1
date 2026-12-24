# SPDX-License-Identifier: MPL-2.0
"""Offline regressions. No USB or M-Flasher required."""
import gzip
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from bench import combined, display, panel
from bench.compare import BUILD, compare, native, replies, schedule
from bench.standalone import BLOCKS, HEADER, PERIOD, decode, passed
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


class StandaloneTest(unittest.TestCase):
    def test_image(self):
        for name in ('standalone', 'link', 'panel', 'screen', 'combined'):
            with self.subTest(name=name):
                self.check_ram_image(name)

    def check_ram_image(self, image_name):
        image = (BUILD / (image_name+'.bin')).read_bytes()
        listing = (BUILD / (image_name+'.list')).read_text()
        self.assertTrue(0 < len(image) <= 65536)
        self.assertRegex(listing, r'(?m)^\w+ l\s+\.bss\s+00001000 ua_ring$')
        self.assertRegex(listing, r'_start:\s+1c30000:')
        self.assertNotRegex(listing, r'(?m)^\w+\s+.*\sF\s+.*\s(?:fl_|plat_store_|fm1_flash_|ota_|fm1_audio_)[\w]+$')
        for name in ('app_render', 'fm1_clock_set_stock_ram', 'fm1_reboot', 'uac_tap'):
            self.assertIn(name+':', listing)

        self.assertEqual('app_sysex:' in listing, image_name in ('link', 'panel', 'combined'))
        for name in ('sol_input', 'plat_sysex_send'):
            self.assertEqual(name+':' in listing, image_name!='standalone')
        for name in ('app_loop', 'screen_request'):
            self.assertEqual(name+':' in listing, image_name in ('screen','combined'))

        for name in ('app_frame', 'plat_leds', 'fm1_lcd_wait', 'isr_alnk0'):
            self.assertEqual(name+':' in listing, image_name in ('panel', 'screen', 'combined'))
        if image_name in ('panel', 'screen', 'combined'):
            self.assertRegex(listing, r'(?m)^\w+ l\s+\.bss\s+00001000 dma$')
            self.assertRegex(listing, r'(?m)^\w+ l\s+\.bss\s+00000800 scratch$')

    def test_combined_schedule(self):
        events = combined.schedule()
        self.assertEqual(len(events), combined.COUNT+combined.HELLOS)
        self.assertTrue(all(b[0]-a[0]>.07 for a,b in zip(events,events[1:])))
        ids = []
        for _,msg in events:
            if msg[1]==0:
                self.assertIn(msg, (display.frame(80,[1]),display.frame(80,[2])))
            else:
                self.assertEqual(msg[:8],b'\xf0\x7dSOL1\x02\x01')
                self.assertEqual(len(msg),11)
                self.assertEqual(sum(msg[1:-1])%128,0)
                ids.append(msg[8])
        self.assertEqual(ids,[i%128 for i in range(combined.COUNT)])

    def test_combined_capture(self):
        saved = json.loads((ROOT/'docs/bench/combined.json').read_text())
        report = bytes.fromhex((ROOT/'tests/fixtures/combined.hex').read_text())*10
        with self.assertRaises(ValueError):
            panel.decode(report)  # manual range is absent in this automated trial
        for key,value in panel.decode(report,manual=False).items():
            self.assertEqual(value,saved[key],key)
        self.assertTrue(combined.check(saved))
        for key,value in (('elapsedMs',26044),('overBudget',1),('renderPeakTicks',4640*24),
                          ('dmaGaps',1),('hello',96),('stableReads',1319),('silentBytes',0)):
            self.assertFalse(combined.check({**saved,key:value}),key)

    def test_screen_capture(self):
        saved = json.loads((ROOT/'docs/bench/screen.json').read_text())
        raw = gzip.decompress((ROOT/'tests/fixtures/screen.syx.gz').read_bytes())
        with tempfile.TemporaryDirectory() as work:
            out = Path(work)
            (out/'capture.syx').write_bytes(raw)
            (out/'image.bin').write_bytes((BUILD/'screen.bin').read_bytes())
            result = display.verify(out)
            # A later binary may differ from the image used for this recording.
            self.assertTrue(result['passed'])
            for k in result.keys()-{'imageSHA256'}:
                self.assertEqual(result[k], saved[k], k)
            # Simulate one missing rectangle. No silent acceptance of a gap.
            start = raw.index(247)+1
            (out/'capture.syx').write_bytes(raw[:start]+raw[raw.index(247,start)+1:])
            with self.assertRaises((AssertionError,ValueError)):
                display.verify(out)

    def test_panel_clock_refusal(self):
        r = json.loads((ROOT/'docs/bench/panel-rom.json').read_text())
        self.assertEqual((r['audioInitError'], r['dmaHalves']), (5, 0))
        self.assertFalse(panel.check(r, r['mixerHash']))
        self.assertTrue(r['panelPassed'])
        self.assertFalse(r['audioPassed'])

    def test_panel_capture(self):
        saved = json.loads((ROOT/'docs/bench/panel.json').read_text())
        raw = bytes.fromhex((ROOT/'tests/fixtures/panel.hex').read_text())
        report = panel.decode(raw*10)
        self.assertTrue(panel.check(report, int((BUILD/'panel-hash.txt').read_text())))
        self.assertEqual(report, {k: v for k, v in saved.items()
                                  if k not in ('imageSHA256', 'passed')})

    def test_panel_report(self):
        expected = int((BUILD/'panel-hash.txt').read_text())
        values = [360000,72001,720000,222,0,0,0,expected,2047,
                  3791,3791,3791,3791,62000,0,0,12408,0,0,64000,
                  71000,0,0,0,0,0,0,0,0,1,0,550,551]

        def encode(words):
            data = bytes((x >> k) & 127 for x in words for k in range(0,32,7))
            return panel.HEADER + data + bytes([-sum(data) & 127, 247])

        raw = encode(values)
        report = panel.decode(raw*10)
        self.assertTrue(panel.check(report, expected))
        self.assertEqual(report['reports'], 10)
        for k in ('canvasCuts','layoutErrors','spiTimeouts','adcTimeouts','demoPages','mixerHash',
                  'audioInitError','dmaGaps','lateHalves','underruns','captureBlocks','overBudget'):
            bad = dict(report)
            bad[k] ^= 1
            self.assertFalse(panel.check(bad, expected), k)
        for invalid in (raw[:-1],raw[:8]+bytes([raw[8]^1])+raw[9:],
                        encode(values[:-1]+[1024]),encode(values[:-1]+[500])):
            with self.assertRaises(ValueError):
                panel.decode(invalid)

    def test_recorded_report(self):
        raw = bytes.fromhex((ROOT/'tests/fixtures/ram360.hex').read_text())
        actual = decode(raw)
        saved = json.loads((ROOT/'docs/bench/deep.json').read_text())
        self.assertEqual(passed(actual), saved.pop('passed'))
        saved.pop('imageSHA256')
        self.assertEqual(actual, saved)
        self.assertTrue(passed(actual))

    def test_report(self):
        words = [360000, BLOCKS, BLOCKS, BLOCKS-672, BLOCKS, 800,
                 0, 0, 0, 63000, PERIOD*BLOCKS, 59976,
                 0, 0, 0, 0] + [62000]*8
        def encode(values):
            data = bytes((x >> k) & 127 for x in values for k in range(0, 32, 7))
            return HEADER + data + bytes([-sum(data) & 127, 247])

        raw = encode(words)
        self.assertTrue(passed(decode(raw*10)))
        for i in (4, 6, 7, 8, 10, 11, 12, 13, 14, 15):
            changed = words.copy()
            changed[i] += 30000
            self.assertFalse(passed(decode(encode(changed))))
        for idx, value in ((9, PERIOD), (16, 4640*24)):
            changed = words.copy()
            changed[idx] = value
            changed[9] = max(changed[9], value)
            self.assertFalse(passed(decode(encode(changed))))
        for bad in (b'', raw[:-1], raw[1:], raw[:-2]+b'\x80\xf7',
                    raw[:8]+bytes([raw[8]^1])+raw[9:], raw+encode(changed),
                    encode([96000]+words[1:]), encode([2**32+360000]+words[1:])):
            with self.assertRaises(ValueError):
                decode(bad)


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
