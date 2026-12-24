# Verification • 2026-12-24

## Firmware 0.1.0-mvp

The [installation record](hardware.md#installed-mvp) covers two real
starts, USB identity, default-off integrations, service mode and flash
comparisons. The [combined RAM trial](bench/README.md#combined-mvp-test)
exercised both protocols and silent USB capture across a timer wrap.

## Physical RAM renderer

SOL-1 b0e678a adds a developer probe and offline regression tests. Two
800-block runs on the same physical FM-1 matched the host fingerprints.
Both download-mode timings exceeded the render budget. A separate
standalone RAM image at 360 MHz exposed USB capture underruns. Matching
the BSP clock reduced them from 33 to one. The deeper capture ring passed
twice with zero underruns and a worst render of 2.479 ms. See the
[conditions and results](bench/README.md). The dedicated [Link trial](bench/README.md#studio-link-over-physical-usb-midi)
then ran two Studio tabs against the same physical FM-1, including a stale
write, Link OFF during PLAY, 1,100 scripted transactions and silent capture.
The [panel image](bench/README.md#physical-results) checked the mixer
checksum and all 11 LCD pages, the scanner and silent I²S DMA. The first
attempt reported a missing clock. The repeat passed with a peak render
of 2.541 ms. The production package's scheduling, physical controls, native browser
MIDI access and analog playback remain unverified.

## Standalone scenes and optional Studio Link v2

The tested code is SOL-1 2266ccd (application), solfeggio-core b2656f3 and Studio 452d2d5.
See [hardware notes](hardware.md) for target checks and remaining bench tests.

- `python3 tools/verify_clean.py` completed from clean local clones. The
  provisioned compiler and SDK were copied into the temporary build. npm ci
  used its offline cache. Studio built both sites. The host, full integration,
  60-minute timer and 30-minute F32 simulation passed. The application
  binary, FWSC package, six RAM images and WASM matched their references
  byte for byte.
  The static page and application bundles were built and tested separately
  from those nine byte comparisons.
- [Display-only Big Screen](bench/README.md#big-screen-over-physical-usb-midi)
  ran separately from the platform mirror. The host compared all 11 pages
  pixel by pixel, forced a full refresh, checked OFF/READY/LIVE, a stalled
  reader, unplug, timeout, reboot and simultaneous Link traffic. Studio
  received foreign display messages during the Chromium smoke tests.
  The original Rust decoder also replayed the physical USB recording.
- With FM1B_MIRROR=1 an isolated build stopped before packaging. The
  optimized IR check also rejected a previously compiled mirror-enabled
  control sample. See the [Big Screen plan](superpowers/plans/2026-12-24-sol-1-big-screen.md).
- `make link-soak` exercised a separate 30-minute F32 simulation with
  host USB capture routed to the null device. A script used the Studio codec
  to send 12000 v2 GETs, one every 150 simulated ms. All replies decoded with
  matching request IDs and unchanged scene bytes and revision. The RUN report
  counted 79380000 active frames in 310079 blocks. All blocks had nine
  positive gains, noise, delay, reverb, Link and simulated capture. 310066
  blocks had recent traffic. The first 13 preceded the first GET. STOP
  retained the report, playback reached silence and there were no writes.
  Inspect app/build/host/link-soak.json after a local run. The host does
  not model USB packet errors or physical execution time. This uses scripted
  polling. The React Live Sync loop runs separately against simulated ports.
- A 60-second run exercised RUN and INFO independently, including Link OFF,
  malformed or staged requests, expiry of the traffic window, exact timer
  completion and manual STOP. Reading the same stopped run twice gave
  identical data. A C fixture covered USB error deltas, rollover, saturation
  and the exact budget threshold. The host checked all eight effects masks.
  Chromium downloaded the report while connected with Live Sync off.
- Both emulated flash variants showed the expected JEDEC from the platform
  boot probe. The host displayed HOST. The tests tried foreign preference
  records of different lengths and invalid flags. SAVE made zero writes.
- The Studio parser consumed four diagnostic responses from the C host.
  Link OFF, corrupt requests, wrong protocol, extra bytes and a partial bank
  upload yielded no report. PLAY restarted the counters, STOP retained
  them, the scene revision was unchanged and flash writes stayed at zero.
  Chromium tested a JSON download with a simulated port, Live Sync exclusion,
  v1 hiding and bank transfer afterwards. Only the dedicated Link image
  exercises Studio Link on the device.
- C11 tests and UBSan passed. A 300 s native/WASM comparison of the shared
  renderer in Random with nine layers at 500 ms intervals checked 103362 points.
  Maximum absolute error was below 5.1e-10. The packaged Studio WASM matched
  the parity build byte for byte. The FM-1 uses its own sine implementation.
- The Studio reference phase comparison at 44100 and 48000 Hz covered 10595
  points with maximum observed error 0.000037 cycles.
- Host scripts exercised the panel, preference persistence, MIDI CC with Link
  disabled, A/B recovery, legacy migration and unknown bank protection.
  Simulated 1 and 60 minute sessions stopped on time. The short run also
  checked silence after the fade.
- Integration used real Studio codecs against the host. Tests covered Link
  OFF, invalid frames, stale revisions, a complete upload, 32 acknowledgments,
  readback, reboot, invalid records, partial upload, cancel plus SAVE, timeout
  and refusal while playing. Host flash files are synthetic.
- All 56 Node tests passed with Node 24, including stereo WAV and MP3, JSON
  v1/v2, switching effects off, and an exact-length delayed WAV loop boundary.
  The landing page built. The clean run repeated the two Playwright Link
  scenarios covering denied or absent MIDI, simulated v1/v2 ports,
  bidirectional sync without echo, and .solbank download and re-upload.
  Two independent Chromium pages sent conflicting Evolve and Random edits
  against one simulated device revision. Both tabs received the same MIDI
  replies. One write succeeded and both local edits were retained. A separate
  C host test checked stale writes with the actual firmware. Hardware port
  selection and timeouts were tested with doubles.
- The full bank test uploaded 32 populated slots across all four modes. It
  required local confirmation, rebooted into U32 and checked every record
  and CRC on readback. The data format remains 2696 bytes plus the file CRC.
- The panel test exercised ARP, motion and seed edits, mode switching during
  playback and the SEQ page. The 30-minute host stress run used F32 with nine
  layers, maximum drift, 500 ms intervals, Random, noise, delay and reverb.
  It toggled Link during playback, stopped on time, reached silence and made
  zero flash writes. This simulation did not stream USB audio or run Live Sync.
- Level-only updates now reuse the timing plan. A native test compared the
  result with full preparation after each of nine edits at a 300 s loop length.

## Earlier prototype

The tested combination uses fm1-base 6701f09, felucca-bsp c29b169,
solfeggio-core 550fe51 and solfeggio-studio a0deb4a on feat/sol-1-link.
Tests run on Linux, not on the target processor.

- Core compiled with GCC, including a separate undefined-behavior sanitizer run.
  The host reports 256 B for SolEngine and 264 B per SolPlan. The app uses two
  plans. These numbers exclude platform RAM, UI, stack and audio buffers.
- Host panel tests cover silent start, PLAY, editing and LEDs' underlying mask,
  SAVE while playing, successful restore and simulated write failure.
- The Studio client sent valid and corrupt SysEx through the simulator.
  Exactly two valid replies came back, one SET response and one GET response.
  Link OFF yielded none and playback stayed active. An intentionally damaged
  simulator flash image recovered to the default scene, stopped, with Link OFF.
- Phase comparison sampled 10,595 positions at 528 Hz, seed 9999, ±10 Hz.
  The 500/1000/2000 ms steps used 300 s and 5000 ms used 10 s to exercise
  the minimum of four segments. Max observed deviation was 0.000037 cycles.
  This compares phase math, not analog sound, all seeds or actual device timing.
- Studio passed 41 Node tests, the static landing build and three Chromium
  scenarios (no Web MIDI, denied permission, simulated transfer). No physical
  USB transport, hardware flashing, CPU headroom or target audio were tested.

Host builds print unused-variable warnings in upstream plat_host.c and a warning
about incomplete release metadata. The host binary is for development only.
