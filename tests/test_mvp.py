# SPDX-License-Identifier: MPL-2.0
import sys
import unittest
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from check_mvp_flash import compare


class MvpFlashTest(unittest.TestCase):
    def setUp(self):
        self.before = bytearray([255])*1048576
        self.before[0xe0000] = 1
        self.after = self.before.copy()
        self.after[0xe0000] = 255
        self.after[0x4000] = 0

    def test_application_only(self):
        result = compare(self.before,self.after)
        self.assertEqual(result['appSectorsChanged'],1)
        self.assertEqual(result['clearedStagingSectors'],1)

    def test_other_changes_rejected(self):
        for offset in (0,0x3fff,0x93000,0xc8000,0xe0000,0xe5000,0xfffff):
            image = self.after.copy()
            image[offset] = 0
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                compare(self.before,image)
        for image in (self.before,self.after[:-1]):
            with self.assertRaises(ValueError):
                compare(self.before,image)


if __name__=='__main__':
    unittest.main()
