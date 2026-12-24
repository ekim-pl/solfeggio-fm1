# SOL-1 on the FM-1 • RAM test, 2026-12-24

The connected FM-1 reported Felucca on USB MIDI (`FM-1_983`). M-Flasher
0.12.1 identified the stock M-VAVE bootloader, a valid Felucca app and
JEDEC B36014 (UC25HQ80). The board silkscreen and exact Felucca release
were not inspected. We left the bootloader, app and user data intact.

## What ran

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

Run `make bench` with the provisioned JieLi toolchain. This compiles the RAM
image and the native reference and checks the latter against the 800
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

## Repeating a RAM trial on the bench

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
