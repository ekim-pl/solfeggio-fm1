# Prototype verification • 2026-12-24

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
