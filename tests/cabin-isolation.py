# SPDX-License-Identifier: MPL-2.0
"""Render one minute per Cabin control through the FM-1 host panel and USB path."""
from array import array
from hashlib import sha256
from math import log10, sqrt
from pathlib import Path
import subprocess
import sys
import tempfile
import wave

HOST = Path(__file__).resolve().parents[1] / 'app/build/host'
RATE = 44100
FRAMES = RATE * 60
NAMES = ('cabin_window', 'cabin_roof', 'cabin_fire', 'cabin_tones',
         'wind', 'thunder', 'vinyl', 'tape', 'room')


def record(work, active):
    script = ['wait 600', 'master 4096', 'tap ENV', 'tap ENV']
    for i, name in enumerate(NAMES):
        if i == 4:
            script.extend(['turn SELECT 1', 'wait 60'])
        control = 'ALGO' if name == 'room' else f'K{i % 4 + 1}'
        value = 100 if name in active else 0
        script.extend([f'spin {control} {100 if value else -100}', 'wait 50',
                       f'expect {name} {value}'])
    script.extend(['tap PLAY', 'expect cabin_playing 1', 'usb_rec test.wav',
                   'wait 60050', 'usb_recstop', 'expect cabin_playing 1',
                   'tap PLAY', 'wait 400', 'peakreset', 'wait 100',
                   'expect peak_db_max -90', 'expect store_writes 0'])
    path = work / 'panel.txt'
    path.write_text('\n'.join(script) + '\n')
    result = subprocess.run([HOST / 'sol-1_host', path, work], capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError(result.stdout + result.stderr)
    with wave.open(str(work / 'test.wav'), 'rb') as wav:
        assert (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) == (RATE, 2, 2)
        data = wav.readframes(FRAMES)
        assert len(data) == FRAMES * 4
        return data


def measure(name, data):
    samples = array('h', data)
    if sys.byteorder != 'little':
        samples.byteswap()
    peak = max(map(abs, samples))
    rms = sqrt(sum(x * x for x in samples) / len(samples))
    assert 0 < peak < 32767, name
    print(f'{name:14s} peak {20*log10(peak/32768):6.2f} dBFS   '
          f'RMS {20*log10(rms/32768):6.2f} dBFS', flush=True)


with tempfile.TemporaryDirectory(dir=HOST) as folder:
    work = Path(folder)
    assert not any(record(work, set()))
    seen = set()
    for name in NAMES:
        # A room needs excitation. Apply the same roof input to check both effects.
        active = {name, 'cabin_roof'} if name == 'room' else {name}
        data = record(work, active)
        digest = sha256(data).digest()
        assert digest not in seen, name
        seen.add(digest)
        measure(name, data)
        if name == 'cabin_roof':
            dry = data
            assert dry[::4] == dry[2::4] and dry[1::4] == dry[3::4]
        if name == 'room':
            # Different left/right reflection times spread a mono input.
            assert data[::4] != data[2::4]
        if name == 'tape':
            hiss = data
    assert not any(record(work, {'room'}))
    wet = record(work, {'tape', 'cabin_roof'})
    # The tape must alter timing even after removing the isolated hiss.
    residual = max(abs(w - d - h) for w, d, h in zip(
        array('h', wet), array('h', dry), array('h', hiss)))
    assert residual > 100, 'Tape added only noise'
    measure('tape + roof', wet)
