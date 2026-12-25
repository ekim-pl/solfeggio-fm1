# SPDX-License-Identifier: MPL-2.0
import io
import json
from types import SimpleNamespace
from unittest.mock import patch
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from cabin_load import check_run, check_audio, measure


def report(blocks):
    return dict(source='target', jedec='B36014', linkBlocks=blocks, build='AE73800F', playing=True, playNumber=4,
                activeBlocks=blocks, nineLayerBlocks=blocks, allFxBlocks=blocks,
                captureBlocks=blocks, saturated=False, overBudget=0, xruns=0,
                usbInErrors=0, usbOutErrors=0, fxPeaks=[dict(peakTicks=50000)])


class Load(unittest.TestCase):
    def test_complete(self):
        self.assertEqual(check_run(report(100), report(10438), 'AE73800F', 60), 50000)
        check_audio(bytes.fromhex('01000200') * 44100)

    def test_invalid(self):
        for key, value in dict(source='host', build='OTHER', playing=False, playNumber=5,
                               saturated=True, jedec='856014', linkBlocks=10437, overBudget=1, xruns=1, usbInErrors=1,
                               usbOutErrors=1, captureBlocks=500, nineLayerBlocks=10437,
                               allFxBlocks=10437, fxPeaks=[dict(peakTicks=111360)]).items():
            with self.subTest(key=key), self.assertRaises(ValueError):
                check_run(report(100), dict(report(10438), **{key:value}), 'AE73800F', 60)
        with self.assertRaises(ValueError):
            check_run(report(100), report(10438), 'AE73800F', 1800)
        with self.assertRaises(ValueError):
            check_run(dict(report(100), playing=False), report(10438), 'AE73800F', 60)

    def test_audio(self):
        for data in (b'', bytes(176400), b'\x00\x80'*88200, b'\xff\x7f'*88200):
            with self.assertRaises(ValueError):
                check_audio(data)


    def test_short_stream_never_completes(self):
        args = SimpleNamespace(seconds=60, build='AE73800F')
        output = io.StringIO()
        with patch('cabin_load.capture', return_value=iter([10])), \
             patch('cabin_load.report', side_effect=[report(100), report(10438)]), \
             self.assertRaises(ValueError):
            measure(None, None, args, output)
        self.assertNotIn('complete', output.getvalue())

    def test_offline_protocol(self):
        # Synthetic device frames, decoded by the actual Studio module.
        def packet(n):
            values = [0xAE73800F, 0xB36014, 4, n, n*256, 0, n, n, n, n,
                      0, 0, 0, 0] + [0]*7 + [50000]
            payload = bytes.fromhex('7d534f4c31020e4d0101') + bytes(
                (v >> shift) & 127 for v in values for shift in range(0, 32, 7))
            return bytes([240]) + payload + bytes([-sum(payload) & 127, 247])

        output = io.StringIO()
        args = SimpleNamespace(seconds=11, build='AE73800F')
        with patch('cabin_load.capture', return_value=iter([25]*11)), \
             patch('cabin_load.request', side_effect=[packet(100), packet(1823), packet(1995)]), \
             patch('sys.stdout', io.StringIO()):
            measure(None, None, args, output)
        rows = [json.loads(row) for row in output.getvalue().splitlines()]
        self.assertTrue(rows[-1]['complete'])
        self.assertEqual(rows[1]['second'], 10)
        self.assertEqual(rows[-2]['pcmPeak'], 25)


if __name__ == '__main__':
    unittest.main()
