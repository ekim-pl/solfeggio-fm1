# Verification • 2026-12-24

## Standalone scenes and optional Studio Link v2

The tested code is SOL-1 8c0663b, solfeggio-core a585767 and Studio 4f4b745.
See [hardware notes](hardware.md) for target checks and remaining bench tests.

- C11 tests and UBSan passed. A 300 s native/WASM comparison of the shared
  renderer with nine layers at 500 ms intervals checked 103362 points.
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
- All 50 Node tests passed with Node 24, including stereo WAV and MP3, JSON
  v1/v2, switching effects off, and an exact-length delayed WAV loop boundary.
  The landing page built. Three Playwright scripts exercised Chromium playback,
  layout, presets and downloads, denied or absent MIDI, simulated v1/v2 ports,
  bidirectional sync without echo, and .solbank download and re-upload.
  Hardware port selection and timeouts were tested with doubles.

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
