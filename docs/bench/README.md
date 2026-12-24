# SOL-1 on the FM-1 • RAM test, 2026-12-24

The connected FM-1 reported Felucca on USB MIDI (`FM-1_983`). M-Flasher
0.12.1 identified the stock M-VAVE bootloader, a valid Felucca app and
JEDEC B36014 (UC25HQ80). The board silkscreen and exact Felucca release
were not inspected. We left the bootloader, app and user data intact.

## Studio Link over physical USB MIDI

The [Link trial](link.json) used a dedicated 19,896-byte image from
[bench/link.c](../../bench/link.c) on the same FM-1. It shares the 360 MHz
startup and deep capture ring with the silent renderer test. It compiles
the application's SysEx handler, scene publication, transport, diagnostics
and local input logic. The test injects GLO and PLAY button masks through
`app_input_only`. It substitutes an empty, read-only store and sends
zeroes to USB capture. No code in this image can save preferences or a bank.
Build 52414D31 identifies the RAM fixture. Its JEDEC is null because it
does not probe flash. Never install this image as firmware.

Two Chromium tabs ran the built Studio UI at the same origin. A Playwright
adapter replaced browser port discovery and delivered the same response
to both inputs. Node sent each request through the Linux raw MIDI port to
the FM-1. The board produced every protocol response. This checks the
application and the physical USB path through ALSA. It excludes browser
Web MIDI permissions, actual panel switches, the production MIDI queues,
analog audio, XIP execution and physical I2S interrupts.

An initial trial routed replies only to their senders. A shared-input
regression test then reproduced two outstanding requests from two tabs.
Studio now uses a Web Lock for each request through reply, timeout or
cancellation. The lock is scoped to the same origin and browser profile.
The repeated hardware run delayed forwarding the first SET by 350 ms to
force competing edits based on the same revision. The following times
come from the host trace after MIDI open, rounded to milliseconds.

| Sent at | Request | ID | Device response | Round trip |
| ---: | --- | ---: | --- | ---: |
| 9058 ms | SET revision 1 | 4 | STATE, revision 2 | 5 ms |
| 9068 ms | SET revision 1 | 4 | CONFLICT, revision 2 | 8 ms |

The two editors kept their own Random and Evolve changes. A GET confirmed
the winning scene. An invalid checksum left the revision unchanged. Link
OFF suppressed two requests at startup and three during playback, including
an attempted edit at the current revision. GLO re-enabled Link after 800
active blocks. The returned scene was still F32 with nine layers.

The next phase used Studio's codec and a scripted 50 ms interval for 990
reads and 110 reversible level edits over 55 s. Every returned scene and
revision matched. The final mix matched F32. Two stopped RUN reports agreed.

| Measurement | Result |
| --- | ---: |
| Active blocks, nine layers, all effects and USB capture | 11,136 |
| Blocks with Link ON | 10,336 |
| Blocks within 172 blocks of a valid scene request | 9,660 |
| Peak render, 60,464 ticks rounded up | 2,520 µs |
| Over budget / missed synthetic slots / USB capture errors | 0 / 0 / 0 |
| Maximum observed host MIDI round trip, excluding injected wait | 9 ms |
| Silent bytes received in 93 s, including pre-roll and post-roll | 16,405,200 |

Two more complete flash reads before and after the Link trials agreed
with the preceding six. Felucca returned after each RAM run and after
the last backup. The complete package was never installed.

### Repeat the Link trial

1. Follow the backup, identification and power checks below. Use the same
   three sibling repositories with Studio 8b0d798 or compatible. Build
   Studio with `npm test` and check `npm run test:link` in its directory.
   Run `make bench` in SOL-1. Node 24, Playwright Chromium, ALSA utilities
   and access to the dedicated raw MIDI and capture ports are required.
2. Run `node bench/link.mjs` from SOL-1. It waits up to 90 seconds for a
   single SOL-1 LINK RAM MIDI port and verifies the USB capture identity.
   The script only sends scene and diagnostic frames. Do not rebuild during
   the trial or open another MIDI client.
3. In a separate terminal, enter download mode on the identified FM-1.
   Use `m-flasher run-ram app/build/bench/link.bin --addr 0x01C30000 --device DEVICE`
   with its actual path. The jump ends the ROM USB session. Allow about
   100 seconds for the whole run and automatic reset, even if a test fails.
4. Check the printed directory under app/build/bench for result.json and
   trace.json. The latter records request timing and codes only. Verify
   the installed MIDI name and compare a fresh backup with earlier reads.
   Restart into the installed firmware after backup.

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

Run `make bench` with the provisioned JieLi toolchain. This compiles all three RAM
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
