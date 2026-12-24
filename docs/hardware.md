# FM-1 developer build and hardware handoff

The complete development package has run in emulation. The
[physical RAM test](bench/README.md) exercised its renderer on one FM-1,
with no installation. M-Flasher identified Felucca, the stock bootloader
and JEDEC B36014. Twelve flash reads agreed. At 360 MHz the two deep-ring
trials each completed 10,336 blocks of F32 with USB capture active, no late
blocks and no capture errors. The separate [Link test](bench/link.json)
exercised two Studio tabs with real USB MIDI and 11,136 active blocks.
The [panel trial](bench/README.md#physical-results) checked LCD transfers
on all 11 pages and 12,408 I²S DMA halves without a detected gap.
The [screen trial](bench/README.md#big-screen-over-physical-usb-midi)
then transmitted 4,221 display fragments with no sequence gaps.
Neither recorded manual input. All USB audio samples were zeroes. Felucca returned
after reset. No restore was tried.

The development product is `FM-1_52700`. The old `FM-1_000` matched the
installer's stock check. The new short ID `FM-1_527` did not collide with any
of 779 distinct numeric FM-1 products in the
[local catalog snapshot](https://github.com/ekim-pl/awesome-fm1/blob/b32287b/catalog.json).
This is a point-in-time comparison. Check the current catalog and coordinate
the prefix before distribution. The release manifest still needs repo,
install and a real screen-reader URL. Retain the MPL-2.0 notices, check
base/LICENSING.md for bundled SDK components and confirm licensing of the
shared library beyond the Studio attribution in core/NOTICE.

## Build record

SOL-1 9b0cbe9, core b2656f3, Studio 452d2d5. The platform is fm1-base
6701f09 with felucca-bsp c29b169. The platform's tools/toolchain.lock pins
JieLi Linux 20260730.1 (Clang 4.0.1, pi32v2) and the AC79 SDK d179b448.
From the initialized SOL-1 checkout on Linux run the following.

```sh
sh base/tools/setup_toolchain.sh --only jieli,ac79-sdk
make target
python3 tools/check_package.py --catalog /path/to/awesome-fm1/catalog.json
(cd app/build && sha256sum -c sol-1.fwsc.sha256)
```

The generated package is app/build/sol-1.fwsc, 616895 bytes. The local
artifact has build ID ABB94591 and SHA-256
`215907246ff75e461a1580059822a1e445173410e20694a535efa48487a2e4f0`.
Recompute the digest for each build. The compiler reports an unused supply_t
in the upstream main loop and the packager warns about missing release metadata.

| Resource | Bytes used | Budget |
|---|---:|---:|
| Application flash | 109560 | 581564 |
| RAM code | 3408 | 32768 |
| Data and BSS | 30452 | 98304 |
| Pool, including stereo space | 138580 | 344064 |
| Main stack, static estimate | 14664 | 24320 |
| Nested interrupts, static estimate | 1252 | 7936 |

The USB capture ring now holds 1,024 frames in the pool. An extra
256 frames of priming add about 5.8 ms to capture latency. The optimized
IR check verifies the 4 KiB ring and its section before packaging checks.

The bank occupies one 2696-byte object with A/B sectors at 0xFC000 and
0xFD000. Preferences use the pair starting at 0xDE000. The panel object
retains 0xDC000. The platform map check passed. A recognized A/B object containing foreign or malformed preference data
locks preference writes independently of the scene bank. Never infer remaining flash
space from the package size.

The pinned base accepts USB control of panel inputs before calling the
application. SOL-1 disables this function through the base ir_pass hook in
app/tools/panel.py. The build rejects an unexpected function signature.
The platform mirror has a separate remote path. app/app.h rejects
FM1B_MIRROR at compile time. tests/panel_target.py checks optimized
output during make target. Keep platform mirroring, Companion, Bluetooth
and Wi-Fi off. SOL-1's display-only path in app/screen.h uses the application
SysEx hook with a 16 KiB compressed queue in the pool and a local K3 gate.
Re-review all panel input paths before updating the platform. This check covers the compiled application,
not the bootloader, physical wiring or all platform services.

## Emulator run

fm1-emu 0.6.0 (6aa022580) loaded the package separately with uc25hq80 and p25q80.
Use a fresh output directory with a work subdirectory per profile.

```sh
fm1-emu --fwsc /path/to/sol-1.fwsc --flash-chip uc25hq80 --ms 4500 \
  --snap 1200,2490,2840,3250,3640,4000,4420 \
  --keys '720-810:n7,720-810:n9,720-810:n11,720-810:n12,720-810:n16,720-810:n18,720-810:n19,720-810:n21,890-970:ARP,1020:enc2:+3,1100-1180:HOME,1230-1310:PLAY,1430-1510:LFO,1540:enc5:+10,1700-1780:FX,1820:enc2:+20,2020:enc4:+20,2250-2330:SEQ,2570:enc0:+1,2930:enc0:+1,3320-3400:SEQ,3720-3800:EDIT,3850:enc5:+1,4200:enc5:-1'
```

Repeat with p25q80. Both runs reported 148 display frames and 773 audio
half-buffers. Captures up to 3250 ms matched across the emulated chips.
At 3640 ms each showed 399 active blocks, build ABB94591 and the correct
JEDEC. The nine-layer Random run started dry and enabled noise, delay and
reverb in sequence with Link OFF. At 3250 ms the measured peaks were
1555 µs dry, 1599 µs with noise, 1599 µs with noise and delay, and 1599 µs
with all three. No block crossed the 4640 µs threshold on the 2490 ms screen.

GLOBAL stayed OFF when turning K4 (raw enc5). A second run on both chips
with `--ms 1800 --snap 1050,1390,1750` and
`--keys '710-780:PLAY,860-930:EDIT,1150:enc4:+1,1510:enc4:-1'`
exercised K3. Snapshots matched across chips and showed OFF, READY, OFF
with PLAY and Link OFF throughout. Both reported 19 frames and 308 audio
halves. LIVE was checked separately using the host and the RAM fixture.

These are short emulated render intervals. The delay and reverb buffers
continue updating even at zero wet level. Peaks by mix setting do not isolate
the cost of each processing routine. The timing window excludes the final
counter updates and platform work outside the renderer. USB audio was inactive
in the emulator. The separate RAM trial exercised silent capture on USB.
The separate 30-minute host stress tests include a simulated capture run.
The emulator reported 46 unmodeled MMIO accesses at three addresses in each run.
This demonstrates startup and input handling only. Audio quality, production
interrupt timing, full-package USB enumeration and physical flash writes
remain unverified.

![P25Q80](images/p25q80.png) ![UC25HQ80](images/uc25hq80.png)

## Recovery preparation for an authorized bench session

The [Android flasher guide](https://github.com/ekim-pl/android-fm1-flasher/blob/ae268e6/docs/user-guide.md#full-flash-backups)
describes an experimental, separate **Back up** action under Devices →
Instrument tools. A MIDI installation does not make this copy. Use the
backup action on a single identified unit with stable power. It requires a
transition to ROM mode or an existing ROM connection. Do not start a write
to obtain a backup.

Export the verified ZIP through Devices → MIDI and backups. Retain a second
private copy. Check that the two reads agreed, the uncompressed image is
1,048,576 bytes, its SHA-256 matches the metadata, and the device identity
and flash part agree with the intended unit. Preserve the metadata and
calibration privately. Stop on any uncertainty. A backup of custom firmware
restores the previous state. Returning to factory firmware also requires a
verified matching factory image.

Before a trial, review Restore backup for that same device. The tool can
include the bootloader by default. Keep the current bootloader for an
application-only rollback and stop if factory or protected ranges differ
unexpectedly. A successful reconnect alone does not verify a restore.
Confirm flash verification, calibration, boot, audio, panel, presets and USB
separately. No recovery procedure has been exercised on the connected unit.

## Before installing on a physical unit

1. Record the board revision, chip marking, installed firmware version,
   calibration state and available recovery interface. The B36014 part was
   verified electronically. Board markings and the exact installed version
   remain unconfirmed. Both variants still need a full firmware test.
2. Obtain and verify the matching original package and recovery procedure
   for that exact unit. Back up user data and calibration through supported
   tools, retain an independent copy and verify it can be read. A .solbank
   contains only SOL-1 user scenes. It cannot restore original firmware.
3. Establish an authorized test and recovery path before installation. If the
   device fails to boot, use the verified recovery interface for that unit,
   reinstall its matching known-good package, restore the saved data and
   recheck the panel, calibration and USB. No recovery was attempted here.
4. On both revisions confirm silent startup, local-only GLO, USB MIDI names,
   optional Sync, Link OFF, unplug during transfer, full-bank saves, atomic
   recovery, power cycles and persistent preferences.
5. Exercise nine layers with maximum modulation, effects, USB audio and Live
   Sync for at least 30 minutes. Record worst block time, underruns, output
   peaks and stack high-water marks. Target zero underruns and <4.64 ms per
   256 frames at 44100 Hz. Repeat at low and high MASTER levels and verify
   fade-out and stop. Check rollback before considering a release.
