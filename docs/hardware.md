# FM-1 developer build and hardware handoff

## Stable release 0.6.0

[Download the firmware and checksum](https://github.com/ekim-pl/solfeggio-fm1/releases/tag/v0.6.0). Run `sha256sum -c sol-1-0.6.0.fwsc.sha256`. The tested build `3D1A6C96` reports `FM-1_529000600`. Read the [installation checklist](#before-installing-on-a-physical-unit) and [hardware results](validation.md). Back up your projects before converting them. Sequenced Composer projects require firmware 0.5.3 or later.

## Previous stable release 0.4.0

[Download the firmware and checksum](https://github.com/ekim-pl/solfeggio-fm1/releases/tag/v0.4.0). Run `sha256sum -c sol-1-0.4.0.fwsc.sha256`. The package reports `FM-1_529000400`. Read the [installation checklist](#before-installing-on-a-physical-unit) and [test record](validation.md). Back up the original bank before saving tuned scenes. Older firmware cannot read them.

## Previous stable release 0.3.5

[Download the firmware and checksum](https://github.com/ekim-pl/solfeggio-fm1/releases/tag/v0.3.5). Verify them with `sha256sum -c sol-1-0.3.5.fwsc.sha256`. Review the [installation checklist](#before-installing-on-a-physical-unit) and [hardware test record](validation.md) before updating.

The stable build `1D02D5AD` reports `FM-1_529000305`. The [release-time catalog](https://github.com/ekim-pl/awesome-fm1/blob/f228f38d781811820158abf26b80608f48e34abc/catalog.json) only listed SOL-1 0.3.4 under the same short ID. On Linux, immediately after boot in STOP with other MIDI clients closed, run `python3 tools/check_installed.py --version 0.3.5`.

## Previous stable release 0.3.4

[Download the firmware and checksum](https://github.com/ekim-pl/solfeggio-fm1/releases/tag/v0.3.4). Run `sha256sum -c sol-1-0.3.4.fwsc.sha256` in the download directory. Follow the [pre-installation checklist](#before-installing-on-a-physical-unit) before using an FM-1 updater.

The stable package reports `FM-1_529000304` and build `3FB98CF0`. The short ID changed because two other firmwares used the old prefix. None of the 963 numeric FM-1 identities in the [catalog checked for this release](https://github.com/ekim-pl/awesome-fm1/blob/414efe09236d9e46c272b5eaf7dea547f08f94f9/catalog.json) started with `FM-1_529`. This is a snapshot, not a reservation. The USB serial number also depends on the prefix. Re-select SOL-1 in Studio if needed. On Linux, immediately after boot in STOP with other MIDI clients closed, run `python3 tools/check_installed.py --version 0.3.4` to check the identity, permissions and silent USB audio.

The following notes describe the earlier MVP and general recovery checks.

## Installed MVP

SOL-1 0.1.0-mvp (8A30C319) replaced Felucca on one FM-1 with JEDEC
B36014 after authorization. Before installation 14 separate reads agreed.
The 1 MiB BIN and JSON and a verified private ZIP are outside this repository.
The six new store sectors were erased in the baseline. The [200-second
RAM test](bench/README.md#combined-mvp-test) passed before installation.

M-Flasher 0.12.1 verified 100 changed sectors by CRC32. A full read
before restart showed changes only at 0x04000–0x67FFF, the boot area
unchanged and the application marked OK. After the first boot, the only
additional changes were two cleared update staging sectors at 0xE0000
and 0xE1000, consistent with ota_boot_cleanup in base/bsp/chip/ota.c.
The rest of the flash, including the previous settings areas, matched.

On two separate restarts USB MIDI reported FM-1_52700 and SOL-1
0.1.0-mvp. Neither a Link GET nor a display request received a response
after boot. ALSA delivered 529,200 zero bytes each time (3 s, stereo,
44.1 kHz, S16_LE). M-Flasher entered download mode from the installed
app between those starts. The device was left running SOL-1.

Use `tools/check_mvp_flash.py` with two matching pre-install BIN paths
for a first-install storage check. Add `--installed AFTER.bin` for the
comparison immediately after installation and before any saves.
`python3 tools/check_installed.py` checks startup on Linux with only
one SOL-1 attached and other clients closed. It does not change settings.

The stock M-VAVE bootloader remains in place. The running firmware's
USB service mode is tested. Independent access after a failed boot,
a full backup restore, analog output and front-panel operation remain
unverified. See [M-Flasher recovery options](https://github.com/jvitkauskas/m-flasher#Getting-started).
Keep both files from the same unit together. A future return to Felucca
requires a deliberate restore, not an ordinary firmware upgrade.

The original development product was `FM-1_52700`. The old `FM-1_000` matched the
installer's stock check. The new short ID `FM-1_527` did not collide with any
of 779 distinct numeric FM-1 products in the
[local catalog snapshot](https://github.com/ekim-pl/awesome-fm1/blob/b32287b/catalog.json).
That snapshot is now obsolete. See the stable release above for the new prefix.

## Build record

SOL-1 2266ccd, core b2656f3, Studio 452d2d5. The platform is fm1-base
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
artifact has build ID 8A30C319 and SHA-256
`2b28a51d2094fa603151ca75f05e55405eef7b12f333cd091779984d7326e764`.
Recompute the digest for each build. The compiler reports an unused supply_t
in the upstream main loop and the packager warns about missing release metadata.

| Resource | Bytes used | Budget |
|---|---:|---:|
| Application flash | 109580 | 581564 |
| RAM code | 3408 | 32768 |
| Data and BSS | 30452 | 98304 |
| Pool, including stereo space | 138580 | 344064 |
| Main stack, static estimate | 14664 | 24320 |
| Nested interrupts, static estimate | 1252 | 7936 |

The USB capture ring now holds 1,024 frames in the pool. An extra
256 frames of priming add about 5.8 ms to capture latency. The optimized
IR check verifies the 4 KiB ring and its section before packaging checks.

For 0.1.0-mvp, the 2696-byte bank uses 0xC8000 and 0xC9000, panel
calibration 0xCA000 and 0xCB000, preferences 0xCC000 and 0xCD000.
All six sectors were erased in the verified Felucca backup. The original
prototype pairs at 0xFC000, 0xDC000 and 0xDE000 contained other data.
No automatic import from those addresses is performed. Back up the bank
before moving from an earlier prototype. The map check passed.
A recognized A/B object containing foreign or malformed preference data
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
At 3640 ms each showed 399 active blocks, build 8A30C319 and the correct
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
interrupt timing, sustained USB operation under load and physical scene saves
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
separately. No restore was performed on the connected unit.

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
