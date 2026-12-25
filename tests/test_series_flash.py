# SPDX-License-Identifier: MPL-2.0
from hashlib import sha256
import json
from pathlib import Path
import tempfile
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from check_series_flash import verify, PROJECT_START, PROJECT_END


class Series(unittest.TestCase):
    def test_roundtrip(self):
        for chip in ('0x856014','0xB36014'):
            with self.subTest(chip=chip), tempfile.TemporaryDirectory() as work:
                def pair(name,data,uid='1234567890abcdef'):
                    paths=[Path(work)/(name+i+'.bin') for i in 'ab']
                    for p in paths:
                        p.write_bytes(data)
                        p.with_suffix('.json').write_text(json.dumps({
                            'unit id':uid,'flash':chip,'model':'FM-1','app':'OK','bootloader':'test',
                            'firmware':name,'sha256':sha256(data).hexdigest()}))
                    return paths
                original=bytearray([255])*1048576
                original[0xc8000]=7
                before=pair('original',original)
                new=original.copy()
                new[0x4000]=1
                installed=pair('new',new)
                self.assertEqual(verify(before,installed)['appSectorsChanged'],1)
                for pos in (0,PROJECT_START,PROJECT_END-1,0xC8000,0xE0000):
                    corrupt=new.copy()
                    corrupt[pos]=0
                    with self.assertRaises(ValueError):
                        verify(before,pair('damaged',corrupt))
                for addr in (PROJECT_END, 0xc5fff):
                    occupied=original.copy()
                    occupied[addr]=1
                    with self.assertRaisesRegex(ValueError,'Bluetooth'):
                        verify(pair('bonded',occupied))
                new[PROJECT_START]=3
                used=pair('used',new)
                with self.assertRaises(ValueError):
                    verify(used)
                new[0x4000]=255
                returned=pair('returned',new)
                self.assertTrue(verify(used,returned,before)['returnImageMatched'])
                with self.assertRaises(ValueError):
                    verify(used,returned,pair('foreign',original,'0123456789abcdef'))


if __name__=='__main__':
    unittest.main()
