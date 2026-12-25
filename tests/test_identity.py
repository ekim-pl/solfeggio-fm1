# SPDX-License-Identifier: MPL-2.0
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from check_package import validate_identity


class IdentityTests(unittest.TestCase):
    def test_reserved_and_wrong_package(self):
        for prefix, product in [('FM-1_0', 'FM-1_000'), ('FM-1_099', 'FM-1_09900'),
                                ('FM-1_527', 'FM-1_52701')]:
            with self.assertRaises(ValueError):
                validate_identity(prefix, product)

    def test_release_identity(self):
        validate_identity('FM-1_529', 'FM-1_529000304', release='0.3.4')
        for product, version in [('FM-1_52900', '0.3.4'), ('FM-1_529000303', '0.3.4'),
                                 ('FM-1_529000304', '0.3.4-dev'), ('FM-1_529000304', '0.3.104')]:
            with self.assertRaises(ValueError):
                validate_identity('FM-1_529', product, release=version)

    def test_short_handshake_collision(self):
        for product in ('FM-1_527', 'FM-1_52700', 'FM-1_527010000', 'SMK-37_123'):
            with self.assertRaises(ValueError):
                validate_identity('FM-1_527', 'FM-1_52700', {'firmwares': [{'product': product}]})
        validate_identity('FM-1_527', 'FM-1_52700', {'firmwares': [{'product': 'FM-1_528'}]})


if __name__ == '__main__':
    unittest.main()
