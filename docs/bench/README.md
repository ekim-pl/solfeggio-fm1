# SOL-1 on the FM-1 • RAM test, 2026-12-24

The connected FM-1 reported Felucca on USB MIDI (`FM-1_983`). M-Flasher
0.12.1 identified the stock M-VAVE bootloader, a valid Felucca app and
JEDEC B36014 (UC25HQ80). The board silkscreen and exact Felucca release
were not inspected. We left the bootloader, app and user data intact.

## Stock clock and USB capture

SOL-1 ba068d3 adds a second RAM image for this measurement. It starts at
0x01C30000, takes USB away from the ROM, runs the normal fm1-base supply
and 360 MHz clock setup and enumerates as SOL-1 RAM. It never returns to
the ROM callback. See the [clock constraint in section 10](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md).
The watchdog is armed for two seconds. The program detaches and resets
itself after the test, even without a USB client. The normal application,
its flash driver, update service and codec are absent from this image.

Each trial scheduled 10,336 blocks of F32, nine layers throughout, with
USB capture active. The first 800 use the same fingerprint schedule as the
ROM trials. The rest keep all three effects enabled. The inner peaks include
the first block and interrupts. The outer timer includes slot start latency,
render, the fingerprint when taken, counters and the USB capture tap.
It excludes startup, the pre-roll of 1,200 silent blocks and the final
860 blocks of silence used to deliver telemetry. The USB poll runs at 2 kHz.
A separate zero buffer feeds capture. No rendered samples reach the host.

| Trial | Block cadence | Ring frames | Peak render | USB packets | Underruns |
| --- | --- | ---: | ---: | ---: | ---: |
| [Nominal rate](nominal.json) | 44,100 Hz | 512 | 2.479 ms | 59,999 | 33 |
| [BSP cadence](shallow.json) | 544 ticks/frame | 512 | 2.479 ms | 59,975 | 1 |
| [Deep ring](deep.json) | 544 ticks/frame | 1,024 | 2.479 ms | 59,974 | 0 |
| [Repeat](repeat.json) | 544 ticks/frame | 1,024 | 2.479 ms | 59,974 | 0 |

All four trials matched 800/800 fingerprints, with zero late blocks,
overruns, missed packets or stalls. The nominal-rate scheduler supplied
fewer frames than the BSP expects. Its I2S model uses 24 MHz divided by
544, about 44,117.65 frames/s. The corrected schedule uses the BSP's
`UA_TPF` for exactly 139,264 ticks per block. The descriptor and DSP plan
still use 44,100 Hz. The first two reports are retained as failed controls.

The firmware and RAM image now share `FM1B_UAC_DEEP=1`. The BSP primes
384 frames instead of 128, adding about 5.8 ms to USB **recording** latency.
The target stores a 4 KiB ring in the pool and frees the previous 2 KiB
in main RAM. The two corrected deep-ring trials each lasted 59.976 s
plus pre/post-roll. The worst outer time was 60,669 ticks (2.528 ms).
Each host capture delivered 11,995,200 zero bytes over 68 s. Each run
returned ten identical copies of its report. The first successful
[raw capture](../../tests/fixtures/ram360.hex) is an offline decoder fixture.

Two additional 1 MiB flash reads, before and after the four stock-clock
trials, matched all four original reads including the unit ID and file
digests. Felucca returned after each trial and after the final verification.
No firmware was installed. We did not confirm an independent recovery path
on this stock-bootloader device. See [FM-1 recovery options](https://fm1-dev.github.io/wiki/Recovery.html).

This test uses TIMER4 scheduling in RAM. It does not exercise XIP fetches,
actual I2S interrupts, analog output, playback from a computer, the LCD,
physical controls or Studio Link. The two short runs do not establish the
30-minute production acceptance result.

### Repeating the stock-clock test on Linux

1. Build with `make bench` before touching the device. Follow the backup
   and identity checks below. Restart into the installed firmware after
   backup. Use one FM-1 with stable power and stopped audio clients.
2. Run `bash bench/receive.sh` in one terminal. It waits for the dedicated
   SOL-1 RAM port, saves a copy of the image and receives only. Leave the
   build unchanged. ALSA utilities, GNU timeout and Python 3 are required.
3. In a second terminal, use `m-flasher download-mode` and the actual
   download-mode path of that FM-1. From the repository root run
   `m-flasher run-ram app/build/bench/standalone.bin --addr 0x01C30000 --device DEVICE`.
   A jump without confirmation is expected. Confirm enumeration as SOL-1 RAM.
   Never send ROM probe commands to this standalone program.
4. Allow about 73 s for the automatic reset. The receiver checks the byte
   count and silence, then validates the complete SysEx records and prints
   JSON. On failure check the logs, USB client ownership and device state.
   The JSON image hash identifies the local file, not a readback. Confirm
   the original MIDI name and compare a new backup with the initial one.
   Restart after backup. Keep all per-device records private.

The test-only SysEx header is F0 7D 53 4F 4C 42 01. The 24 unsigned words
use five low-first 7-bit groups each. A negative sum of the payload modulo
128 and F7 follow. See [the decoder](../../bench/standalone.py) for field
order and thresholds. The production Studio protocol is unchanged.

## Earlier ROM callback tests

The probe links the same F32 factory scene, `app_render`, fast sine and
transport headers as the firmware. It runs in RAM on the FM-1 processor.
It renders to scratch RAM and returns fixed-size counters and a rotating XOR
of the 512 interleaved integer values per block. It has no audio device,
panel, flash storage or MIDI services. The ROM supplies the USB callbacks.
The fingerprint detects regressions and is not a proof of sample equality.

Each run starts with 32 full-effect blocks to fill the delay lines. Then
each mix mask runs for 96 consecutive blocks, changing only the wet levels
for noise, delay and reverb. The timer measures the renderer body in
24 MHz ticks. The reported maxima exclude the warm-up. USB transactions,
fingerprinting and the final counter updates are outside the timing window.

| Measurement | [Direct ROM](rom.json) | [After M-Flasher loader](loader.json) |
| --- | ---: | ---: |
| Clock source register, low byte | 0x80 | 0x40 |
| Clock mux | 0x1C1 | 0x1C1 |
| Matches normal fm1-base clock configuration | No | No |
| Block fingerprints matching native C | 800/800 | 800/800 |
| Peak with all wet levels zero | 18.164 ms | 9.082 ms |
| Peak with all three effects | 18.442 ms | 9.221 ms |

Both paths exceeded 4.64 ms for 256 frames. The loader reports 96 MHz in
the second path. The probe reads clock configuration without changing it.
These measurements do not establish the running firmware's deadline. RAM
execution, flash fetches, audio interrupts and clock configuration differ.
No production clock estimate or reverb resizing is justified by this test.

Four complete flash reads matched byte for byte, including one after both
runs. M-Flasher checked the device CRC32. We compared unit IDs and verified
SHA-256 against each sidecar. A further private copy of the first BIN/JSON
pair is in the user's M-Flasher backup directory on the same computer.
No backups, per-unit IDs or calibration data are tracked in this repository.
After restart, Felucca answered the same MIDI query. A two-second ALSA
capture at 44100 Hz stereo S16_LE delivered 352800 bytes to a byte counter,
then stopped. This checked the existing Felucca USB path only.

## Offline checks

Run `make bench` with the provisioned JieLi toolchain. This compiles both RAM
images and the native reference and checks the latter against the 800
[fingerprints](../../tests/fixtures/f32-checksums.txt) shared by both trials.
The tests also check the image entry point, malformed or missing replies,
fingerprint changes, and synthetic backup pairs. No device is opened.
Changing DSP intentionally may require a new, independently verified
hardware vector. Never substitute host output for a physical measurement.

For local backups, keep each BIN together with its original JSON.
`python3 tools/check_backups.py FIRST.bin SECOND.bin` compares two or more
reads. It checks lengths, SHA-256, unit ID, model, flash and application
metadata. A copied file cannot establish an independent read. A verified
backup is not a restore test.

## Repeating a ROM callback trial on the bench

Use one identified FM-1, stable power, no active audio clients and verified
backups. Save any unsaved edits first. See the [M-Flasher command line](https://github.com/jvitkauskas/m-flasher/blob/main/docs/usage.md)
and [ROM callback contract, section 10](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md).
Use the actual device path from M-Flasher. Do not select an arbitrary disk.

1. Check `m-flasher find`. After entering download mode use
   `m-flasher backup DIR` twice with separate private directories. Verify
   both pairs. This path leaves the M-Flasher loader running. For direct ROM,
   restart the unit, confirm its identity and re-enter download mode without
   invoking info or backup before the probe.
2. Run `bash bench/run.sh DEVICE 96` from SOL-1. It builds and tests before
   uploading. The RAM image begins at 0x01C28000 and workspace at 0x01C30000.
   If a slot is occupied, respect M-Flasher's refusal. FC60 initializes F32,
   FC69 reads clock context, FC61 through FC68 render one block each. These
   commands accept no host-supplied memory ranges or samples.
3. Save app/build/bench/trial.log and result.json privately before another
   run replaces them. Check for zero mismatches. Compare the flash again
   with the initial backup. Finish with `m-flasher restart --device DEVICE`
   and verify the original MIDI name. A RAM-only probe disappears on restart.
   The script does not restart the unit automatically.
4. Keep installation separate. This unit's stock bootloader does not supply
   m-bootloader's recovery menu. Verify recovery independent of a working
   application before considering a flash trial.
