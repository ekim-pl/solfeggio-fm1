# SOL-1 0.1.0-mvp • standalone FM-1 prototype

[Instrukcja MVP (PL)](docs/mvp.md) · Build 8A30C319 · Private hardware prototype

Developer firmware for the M-VAVE FM-1. Runs without USB, network or Studio.
The full package booted twice on one FM-1 (B36014) and was tested in
emulation on both flash variants. See the [installation record](docs/hardware.md#installed-mvp).
Before installation, the [RAM renderer trial](docs/bench/README.md),
[silent I²S and LCD transfer checks](docs/bench/README.md#physical-results)
and [two-tab Studio Link trial](docs/bench/README.md#studio-link-over-physical-usb-midi)
ran from RAM on that FM-1. Run `make bench` for
offline checks. See the [hardware checklist](docs/hardware.md) before installation.

[Tryby i diagnostyka (PL)](docs/tryby.md) · [Implementation plan (PL)](docs/superpowers/plans/2026-12-24-sol-1.md) ·
[Specification (PL)](docs/superpowers/specs/2026-12-24-sol-1.md) ·
[Link protocol](core/PROTOCOL.md) · [Verification](docs/verification.md)

[Big Screen](#optional-big-screen) is available in the developer build.
See the [physical display test](docs/bench/README.md#big-screen-over-physical-usb-midi)
and [remaining checks (PL)](docs/superpowers/plans/2026-12-24-sol-1-big-screen.md).

![Mixer](docs/images/start.png) ![User bank](docs/images/bank.png) ![Session](docs/images/session.png)

## Play locally

Boot is silent with Link OFF. Auto Restore recalls the last saved user slot.
Otherwise the starting scene is 528 Hz. PLAY starts and stops playback.

| Control | Action |
|---|---|
| White keys C4 through D5 | Toggle 174, 285, 396, 417, 528, 639, 741, 852, 963 Hz and select the edited layer. Keep at least one enabled. |
| SELECT | Select a layer without toggling it |
| K1 / K2 | Level 0–100 / pitch drift 0–100 in tenths of a Hz |
| K3 / K4 | Modulation step in ms / seed 1–9999 |
| ALGO / REC | Loop 10, 30, 60 or 300 s / change selected layer's seed |
| MASTER | Playback level |
| ARP | K1 selects Classic, Drone, Evolve or Random. K2 sets motion, K3 speed, K4 the seed for the layer chosen with SELECT. |
| SEQ | Open the monitor. Turn SELECT for Last Play and FX Peaks. SEQ again shows device info. HOME returns directly. |
| FX | K1–4 adjust delay, feedback, reverb and decay |
| LFO | K1–4 adjust selected pan, motion, speed and noise. ALGO changes colour. |
| ENV | With playback stopped, K1 sets session length (off, 1, 5, 15, 30, 60 min), K2 sets fade in and out (0–30 s). The timer starts on the next PLAY. |
| PRESET | Choose a destination or source. 1–32 are user slots, 33–64 are read-only factory slots. F32 is the nine-layer load test. |
| SEL | Load the chosen scene in the bank. Press twice within 3 s to discard changes. |
| HOME | Return to the mixer, retaining the selected slot |
| SAVE | With playback stopped, write to the selected user slot. Press twice within 3 s to replace a saved scene. |
| EDIT | Global settings. K1 controls Auto Restore and K2 allows MIDI CC. K3 switches Big Screen. SAVE stores only K1 and K2. |
| GLO | Toggle Studio Link. Never saved. |

![Space](docs/images/space.png) ![Texture](docs/images/texture.png)

Levels and layer switches keep the clock running. Timing changes restart the
oscillators. Effects continue across loop boundaries. MIDI CC 20–28 adjust levels,
29–37 adjust drift in frequency order. These standard controls work independently
of Link and are enabled by default. USB audio in and out are compiled in.

## Optional Big Screen

![GLOBAL with display active](docs/images/big-screen.png)

Press EDIT and turn K3 right **before** connecting
[FM-1 Big Screen](https://github.com/pfkellogg/fm1-big-screen). READY
means permission is granted. LIVE means a client has requested the
screen. Reopen the MIDI connection if the client's initial probes have
already ended. The display includes DEVICE INFO. K3 left stops further
updates. A disconnected viewer may retain its last picture. Loss of USB
or six seconds without requests returns LIVE to READY. Boot always starts
OFF. GLO, Studio Link and MIDI CC are independent.

This feature sends the SOL-1 screen only. The firmware ignores Big Screen
panel commands even if the viewer offers controls. If another program
owns the MIDI port exclusively, disconnect it before opening the viewer.
The desktop decoder replayed a physical capture with simultaneous Studio GET requests. End-to-end GUI and shared MIDI
port compatibility still need verification.

## Motion profiles

![Modes](docs/images/random.png) ![Factory](docs/images/factory.png) ![Emulated monitor](docs/images/monitor.png)

Classic keeps the old modulation. Drone holds pitch and pan steady. Evolve
moves layer levels and stereo positions periodically. Random follows seeded
targets. Motion at zero is initialized to 45 on entering a moving profile.
Hard-panned layers stay pinned. An asterisk on the mixer means unsaved edits.
The first 31 factory slots demonstrate parameters for individual tones.
The last slot exercises nine layers with drift and effects. Start at low volume.

## Optional Studio Link

Use the matching Studio build for new profiles. Back up slots before upgrading.
Older firmware cannot load banks containing new profiles. With one device connected, turn Link on locally with GLO. In Studio choose
SOL-1 → Connect, then Read or Send. With v2 an additional Live Sync switch
allows continuous editing. It starts off. A stale revision stops synchronization.
GLO disables scene and bank transfers without interrupting playback. Any
connected SysEx client can read user slots and edit RAM while Link is enabled.

Press SEQ twice from the mixer to see the product, build ID, flash JEDEC,
active block count and independent bank and preferences locks, even with
Link OFF. For optional diagnostic JSON use Studio 452d2d5 with build 8A30C319
(core b2656f3). Enable Link, connect and select Download diagnostics while
Live Sync is off. No scene transfer is required. Older v2 builds can time out.

Download session report captures one PLAY interval. PLAY resets the counters,
STOP retains them. The file includes duration, nine-layer, effects, Link and
USB capture activity, error deltas and eight FX peaks. Get it before the next
PLAY. The same measurements are available on the panel without Studio.

![Last Play](docs/images/last-play.png) ![FX peaks](docs/images/fx-peaks.png)

Backup bank saves the 32 user slots in a .solbank file. Restore bank requires
stopped playback. Check the FM-1 display. After all 32 parts are received,
press SEL then SAVE within 20 s to replace the entire bank. HOME cancels.
The current mix stays in RAM with unsaved changes. Choose PRESET and SEL to
load a restored scene. Auto Restore recalls the saved slot on reboot.

![Receiving](docs/images/progress.png) ![Confirmation](docs/images/restore.png)

## Build and test

Keep sol-1, solfeggio-core and solfeggio-studio side by side for integration.
Initialize submodules recursively. The core URL is relative to the parent
remote and requires the sibling core repository to be available. Local commits
must be available when checking out unpublished versions. Use a C11 compiler,
Make, Python 3.11+ with Pillow and Node 24.

```sh
make -C core test
make test
make long soak
(cd ../solfeggio-studio && npm ci && npm test && npm run test:link)
make integration link-soak
```

The browser smoke test requires Playwright Chromium. See the hardware checklist
for the separate target build. The app adapts Charles Vestal's fm1-base template
under MPL-2.0. See LICENSE, base/LICENSING.md and core/NOTICE for attributions.

For a clean local verification, run `make target bench` then
`python3 tools/verify_clean.py`. This uses the committed SOL-1 and Studio
heads, pinned core, base and BSP revisions, the installed base/.toolchain,
Clang and wasm-ld 18, a populated npm cache and Playwright Chromium.
Changes outside those commits are excluded. The script compares the target
binary, package and all six RAM images against app/build, and the WASM
against Studio's committed module. It uses temporary clones and simulated MIDI. It never installs firmware.

Run `make mvp` with the same prerequisites to bundle the reviewed firmware,
Polish quick start, notices, measurement reports and checksums from clean
checkouts in app/build/mvp. The target refuses another firmware digest.
No upload, installation or publishing is part of this target.
