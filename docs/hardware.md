# FM-1 developer build and hardware handoff

This is a development package for simulation. On 2026-12-24 the connected
Felucca MIDI 1 port answered a read-only identity request with `FM-1_983`.
No JEDEC was available. A short reply does not establish a version, board
revision or stock status. No mode change, backup, installation or flash
write was performed. SOL-1 cannot report this board's chip until it runs on it.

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

SOL-1 960de76, core 16f6a16, Studio 0883a13. The platform is fm1-base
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
artifact has build ID 92F1CF3D and SHA-256
`d5a90e007cd3a0b1fe4bd8406d5862559895a620e0b8c4204d6fe004ae461d2e`.
Recompute the digest for each build. The compiler reports an unused supply_t
in the upstream main loop and the packager warns about missing release metadata.

| Resource | Bytes used | Budget |
|---|---:|---:|
| Application flash | 105824 | 581564 |
| RAM code | 3408 | 32768 |
| Data and BSS | 31428 | 98304 |
| Pool, including stereo space | 118100 | 344064 |
| Main stack, static estimate | 14668 | 24320 |
| Nested interrupts, static estimate | 1224 | 7936 |

The bank occupies one 2696-byte object with A/B sectors at 0xFC000 and
0xFD000. Preferences use the pair starting at 0xDE000. The panel object
retains 0xDC000. The platform map check passed. A recognized A/B object containing foreign or malformed preference data
locks preference writes independently of the scene bank. Never infer remaining flash
space from the package size.

The pinned base accepts USB control of panel inputs before calling the
application. SOL-1 disables this function through the base ir_pass hook in
app/tools/panel.py. The build rejects an unexpected function signature.
tests/panel_target.py checks optimized output during make target. Keep
mirroring, Companion, Bluetooth and Wi-Fi off. Re-review all panel input
paths before updating the platform. This check covers the compiled application,
not the bootloader, physical wiring or all platform services.

## Emulator run

fm1-emu ae268e6 loaded the package separately with uc25hq80 and p25q80.
Use a fresh output directory with a work subdirectory per profile.

```sh
fm1-emu --fwsc /path/to/sol-1.fwsc --flash-chip uc25hq80 --ms 2800 \
  --snap 700,1070,1410,1920,2390,2750 \
  --keys '720-810:n7,720-810:n9,720-810:n11,720-810:n12,720-810:n16,720-810:n18,720-810:n19,720-810:n21,890-970:ARP,1020:enc2:+3,1100-1180:FX,1240:enc2:+20,1240:enc4:+20,1430-1510:HOME,1680-1770:PLAY,2020-2110:SEQ,2460-2550:SEQ'
```

Repeat with p25q80. Both runs reported 73 display frames and 480 audio
half-buffers. The mixer and meter images matched. The next SEQ screen
showed 150 active blocks and the expected JEDEC for each profile at 2750 ms. Nine layers were on
with Random, motion 45, delay and reverb 19, Link OFF. At 2390 ms the monitor
reported a 1582 µs peak and zero blocks at or above 4640 µs. Emulated clock
and xrun readings are preliminary. USB audio was not streaming. The short
emulator run is separate from the 30-minute host simulation using F32. The
emulator reported 46 unmodeled MMIO accesses at three addresses in each run.
This demonstrates startup and input handling only. Audio quality, execution
deadlines, USB enumeration and physical flash writes remain unverified.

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

## Before any physical trial

1. Record the board revision, chip marking, installed firmware version,
   calibration state and available recovery interface. Both board revisions
   still need physical testing. The connected unit’s flash ID remains unknown.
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
