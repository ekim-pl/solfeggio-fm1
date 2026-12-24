# SOL-1 on the FM-1 • RAM test, 2026-12-24

The connected FM-1 reported Felucca on USB MIDI (`FM-1_983`). M-Flasher
0.12.1 identified the stock M-VAVE bootloader, a valid Felucca app and
JEDEC B36014 (UC25HQ80). The board silkscreen and exact Felucca release
were not inspected. The RAM trials left flash intact. The subsequently
authorized [MVP installation](../hardware.md#installed-mvp) replaced the app.

## Combined MVP test

The [combined result](combined.json) is from a **separate RAM diagnostic**
before installation. Its test harness grants temporary display permission,
selects F32 and starts silent processing after five seconds. It allows v2
GET only while running, alongside the display protocol. No SET, bank
transfer or physical input is accepted. It rotates through all 11 pages
at two seconds per page. The same USB MIDI port carries both protocols
and one host process sequences the two types of requests. This does not
test simultaneous ownership of the MIDI port by two native applications.

| Measurement | Result |
|---|---|
| Time | 200 s of F32, snapshot at 205 s, automatic restart at 210 s |
| Rendered blocks | 34,467 with nine layers, all effects and USB capture |
| Peak render / measured handler | 62,980 / 63,746 ticks at 24 MHz (2.625 / 2.656 ms) |
| DMA | 35,329 halves, no gap, late block or budget violation |
| USB | 204,570 audio packets, no recorded errors |
| Studio Link | 1,320 ordered v2 replies with stable scene and revision |
| Big Screen | 97 hello replies, 31,704 fragments, no sequence gaps |

The 24 MHz counter wraps in about 179 s. The harness accumulates
unsigned deltas and retains partial milliseconds. The separate USB capture
check completed before decoding the MIDI log. It requires exactly
36,338,400 zero bytes over 206 s. The first client process stopped during
analysis. We rechecked its saved stream offline. The initial panel parser
expected measured MASTER extrema, but the scripted test has no manual
window. The automated decoder now requires the untouched sentinel pair
1023/0 and empty input masks, reporting the extrema as null. The normal
panel decoder still rejects those extrema. All ten reports agreed.
The Big Screen 1.4.2 decoder matched the independent decoder on replay.
The [fixture](../../tests/fixtures/combined.hex) stores one of the ten
device reports. Counts for incoming messages derive from the full local
capture, not from that fixture.

To repeat after the same preparation as the panel test, use
`python3 -B bench/combined.py`, then in a second terminal
`m-flasher run-ram app/build/bench/combined.bin --addr 0x01C30000 --device DEVICE`
with the actual path. The receiver checks the exact SOL-1 MVP RAM name.
Allow time for a restart before checking flash. Never install combined.bin.

## Big Screen over physical USB MIDI

The [screen trial](screen.json) used a dedicated 57,884-byte image on the
same FM-1. It reuses the panel test below with a separate product name,
automatic permission during the first 27 seconds and **no Studio handler**.
The regular build requires local K3 permission. The RAM test uses its own
64-packet MIDI ring and excludes persistent storage. The production build
reserves space in the platform's shared SysEx queue for a 123-byte RUN reply.

The bench client sent a request every two seconds from t=1 s through t=25 s
after detecting the test port. It requested full refreshes at 1, 3 and 15 s.
The 13 replies and 4,221 display fragments had valid framing, checksums and
continuous sequence numbers. Both complete initial mixer frames matched
the LCD source and host reference (3266940304). The first analysis sampled
at the next keep-alive, by which point the third request overlapped a page
transition. Replaying the same capture at the completion of each refresh
confirmed both matches at fragments 355 and 710. The regression fixture
retains that transition. The report lists display fragments across the run,
including partial updates, independently of local LCD frame count.

| Physical measurement | Result |
|---|---|
| Local LCD and scanner | 228 frames, 11 pages, 718,803 scans, no timeouts |
| F32 with USB capture and all effects | 3,791 nine-layer blocks over 22 s |
| Render / interrupt service peak | 2.556 ms / 2.585 ms |
| I²S DMA | 12,408 halves, zero late halves or detected gaps |
| USB audio | 71,539 packets, no errors, 12,877,200 zero bytes |
| Flash | 12 identical private reads to date, Felucca back on USB |

No manual movement was recorded. The [Big Screen 1.4.2 decoder](https://github.com/pfkellogg/fm1-big-screen/blob/43e5822477058d6af9f700f6061cd9051457b8b9/src/fm1base.rs)
replayed the captured stream without gaps and produced the same final
pixels as the independent Python decoder. The physical run did not use
the desktop GUI or Android. All 11 page comparisons against the original
source pixels ran separately on the host.

### Repeating the screen test

Follow the same identification, backup and recovery precautions as the
panel procedure. With Studio and other clients closed, run `make bench`,
then `python3 -B bench/display.py` from SOL-1. In a separate terminal run
`m-flasher run-ram app/build/bench/screen.bin --addr 0x01C30000 --device DEVICE`
with the actual download-mode path. Only the single matching SCREEN RAM
port receives requests. The client stores a private capture and a JSON
report under app/build/bench. Avoid turning any controls during the
automated cycle. Allow the device to restart and recheck flash before
resuming use. Never install this image.

For offline verification, `make bench` replays the compressed SysEx
fixture and tests rejection of a lost rectangle. `make test` exercises
the application and checks every pixel of the 11 simulated screens.
With Rust 1.89 and a local checkout of pfkellogg/fm1-big-screen containing
commit 43e5822, run the following optional checks after those tests.

```sh
python3 -B tests/bigscreen-client.py /path/to/fm1-big-screen
python3 -B tests/bigscreen-client.py /path/to/fm1-big-screen app/build/bench/display-REPLACE/view.bin
```

The adapter uses the pinned client's request encoder and display decoder
without building its GUI. The bench and production images share the
display encoder. The dedicated test never enables the platform mirror.

## Display, scanning and silent I²S

The dedicated panel image links SOL-1's application, fm1-base LCD driver,
canvas and fonts, the board scanner and the checked ALNK0 driver. It uses
the default button and encoder map. It ignores any saved calibration and
substitutes an empty read-only store. The SPI and canvas checks detect
transfer timeouts, truncated or misplaced strips. The mixer checksum covers
the first 57,600 RGB565 values in transmission order, before SPI. It cannot
establish the visible colours, backlight or legibility of the physical LCD.

The first five seconds show the stopped mixer. Then the program exercises
F32 and cycles through all 11 pages for two seconds each, requesting a redraw
every 100 ms. Local events are ignored during that phase. TIMER5 runs the
matrix scanner at 10 kHz and polls USB at 2 kHz. The renderer writes only to
a separate scratch buffer. The I²S DMA and USB capture paths use zeroes.
A refused audio start is reported separately from panel checks.

The last 45 seconds before the report are for manual input. PLAY starts
and stops silent processing, GLO toggles optional Link, HOME returns to
the mixer. Do not rely on SAVE. The report records masks of observed
buttons, note keys, encoder directions and pages, plus the range of MASTER.
A pass of the automated checks does not imply any physical movement.
After the message TEST DONE the device repeats the report for five seconds
and resets itself.

### Physical results

In the [first run](panel-rom.json), the LCD checks passed but the checked
driver rejected the audio clock (FM1_AUDIO_ERR_CLOCK, −5). DMA never
started. Both trials delivered 12,877,200 zero bytes in 73 s to ALSA,
so a successful capture alone cannot establish that I²S ran.

The ROM entry omits normal PLL0 setup. The RAM fixture now checks for stock
CPU clocks and inactive ALNK, then applies the BSP stock PLL0 sequence if
needed, before peripheral startup. See [the boot specification, §3.2](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md)
and [clock initialization](https://github.com/jvitkauskas/m-bootloader/blob/6e6aeaa62cda3bcb8dc6487d684b00c6f480379f/rust/src/platform.rs#L236-L265).
The driver still verifies the clock before starting DMA. This startup
change is confined to the RAM fixture.

The [second run](panel.json) used a 58,748-byte image at 360 MHz.
All ten received reports agreed on the snapshot at 72 s.

| Measurement | Result |
|---|---|
| Scanner | 718,803 ticks, zero ADC timeouts |
| LCD | 223 full frames, 11 pages, zero layout, canvas or SPI errors |
| Initial mixer | 3266940304, identical to the native reference |
| F32 over 22 s | 3,791 blocks, nine layers, all effects and USB capture throughout |
| Render peak | 60,987 ticks at 24 MHz (2.541 ms), zero over budget |
| I²S DMA | 12,408 halves, zero late halves or detected gaps |
| Interrupt service peak inside the handler | 61,689 ticks (2.570 ms) |
| USB | 71,492 packets, zero underruns, overruns, misses or stalls |

No button, note or encoder motion was recorded during the manual window.
MASTER stayed at zero and the manual page mask only included the mixer.
Physical actuation, LCD appearance and analog output remain unverified.
The two additional private flash reads bring the total to ten matching
reads. Felucca returned on USB after reset.

### Repeating the panel test

Use the backup and identification checks below first. Keep studio clients
closed and audio monitoring muted. Run `make bench` with the JieLi toolchain
and fm1-base font dependencies. In one terminal run
`bash bench/receive.sh panel`. In another terminal, with the identified
FM-1 in download mode, run
`m-flasher run-ram app/build/bench/panel.bin --addr 0x01C30000 --device DEVICE`
using its actual path. Do not send ROM callback commands to this program.
The receiver uses one matching ALSA MIDI port and the corresponding capture
card. It counts and checks 73 seconds of zeroes and rejects incomplete or
inconsistent reports. Allow about 78 seconds for reset. Recheck the
installed device and compare a new private flash read with the originals.

When TEST KEYS AND KNOBS appears, try SEQ, HOME, a note key, SELECT one
detent in each direction and PLAY. Release the controls before restart.
The masks in result.json are in the order of the B_* and EN_* enums in
fm1-base's plat.h. A bit only shows at least one observation. The repeated
SOLP v1 diagnostic frame uses the same packing as SOLB below with its own
33 fields, listed in [the decoder](../../bench/panel.py). Only this RAM
image sends the aggregate panel report. Production Studio Link is unchanged.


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

Run `make bench` with the provisioned JieLi toolchain and Python Pillow.
This compiles six RAM images and two native references. It checks the
[panel capture](../../tests/fixtures/panel.hex) against the mixer checksum
and the native renderer against the 800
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
