# FM-1 developer build and hardware handoff

Do not install this build. No physical board was connected or modified.
The development identity FM-1_000 is a placeholder. Before distribution,
verify a unique id_prefix, replace the screen-reader URL, complete release
metadata and review the platform and SDK licensing terms.

## Build record

SOL-1 8c0663b, core a585767, Studio 4f4b745. The platform is fm1-base
6701f09 with felucca-bsp c29b169. The platform's tools/toolchain.lock pins
JieLi Linux 20260730.1 (Clang 4.0.1, pi32v2) and the AC79 SDK d179b448.
From the initialized SOL-1 checkout on Linux run the following.

```sh
sh base/tools/setup_toolchain.sh --only jieli,ac79-sdk
make target
(cd app/build && sha256sum -c sol-1.fwsc.sha256)
```

The generated package is app/build/sol-1.fwsc, 616895 bytes. The local
artifact has build ID 248D29FD and SHA-256
`dc477a0a31d07060381f3ce61d4349c30eaa76528f53d3debeeec014a7bd8cb8`.
Recompute the digest for each build. The compiler reports an unused supply_t
in the upstream main loop and the packager warns about missing release metadata.

| Resource | Bytes used | Budget |
|---|---:|---:|
| Application flash | 102120 | 581564 |
| RAM code | 3408 | 32768 |
| Data and BSS | 31396 | 98304 |
| Pool, including stereo space | 117980 | 344064 |
| Main stack, static estimate | 14728 | 24320 |
| Nested interrupts, static estimate | 1212 | 7936 |

The bank occupies one 2696-byte object with A/B sectors at 0xFC000 and
0xFD000. Preferences use the pair starting at 0xDE000. The panel object
retains 0xDC000. The platform map check passed. Never infer remaining flash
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
fm1-emu --fwsc /path/to/sol-1.fwsc --flash-chip uc25hq80 --ms 1350 \
  --snap 700,1300 --keys '830-960:PLAY,1050-1160:FX'
```

Repeat with p25q80. Both runs reported 13 display frames and 230 audio
half-buffers. The 1300 ms capture showed PLAY, SPACE and LINK OFF. The
emulator reported 46 unmodeled MMIO accesses at three addresses in each run.
This demonstrates startup and input handling only. Audio quality, execution
deadlines, USB enumeration and physical flash writes remain unverified.

## Before any physical trial

1. Record the board revision, chip marking, installed firmware version,
   calibration state and available recovery interface. Both board revisions
   and actual flash IDs are currently unknown.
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
