# SOL-1 • FM-1 standalone soundscape prototype

Development source for the M-VAVE FM-1. Runs in the **fm1-base host simulator**.
No hardware package has been built or validated. Do not treat this checkout as
an installer. The development identity, screen reader URL and release metadata
must be replaced before distribution.

[Implementation plan (PL)](docs/superpowers/plans/2026-12-24-sol-1.md) ·
[Specification (PL)](docs/superpowers/specs/2026-12-24-sol-1.md) ·
[Link protocol](core/PROTOCOL.md)

## Play locally

Boot is silent with Link OFF. A saved scene loads first, otherwise 528 Hz.
Use PLAY to start or stop. The same signal goes to both output channels.

| Control | Prototype |
|---|---|
| White keys C4 through D5 | Toggle 174, 285, 396, 417, 528, 639, 741, 852, 963 Hz and select the edited layer. Keep at least one selected. Level zero is allowed. |
| SELECT | Select without toggling |
| K1 / K2 | Level 0–100 / pitch drift 0–100 in tenths of a Hz |
| K3 / K4 | Modulation step in ms / seed 1–9999 |
| PRESET | Loop length 10, 30, 60 or 300 s, until banks are added |
| MASTER | Playback level |
| SAVE | Replace the single saved scene while stopped |
| GLO | Toggle Studio Link. Never saved. |

Changing drift or duration, starting PLAY and receiving a new scene restart
the phase clock. Level and layer switches keep it running. The application
stores the same validated STATE body used on the wire. Link OFF ignores
both read and write requests. Disabling Link leaves playback running.
A connected client with access to SysEx can edit RAM while Link is ON.
The prototype uses the platform's APP_SYSEX hook with a custom opt-in
protocol. The generic Companion file service is disabled.

## Build and test

Keep sol-1, solfeggio-core and solfeggio-studio side by side for development.
The existing checkout has its submodules initialized. For a fresh clone,
initialize the submodules recursively. The core URL is relative to the parent
remote and requires the sibling core repository to be available.
Use a C11 compiler, Make, Python 3.11+ with Pillow and Node 24 for integration.

```sh
make -C core test
make test
# Only needed for cross-repository tests, with the Studio Link branch checked out
(cd ../solfeggio-studio && npm ci && npm test && node scripts/link-smoke.mjs)
make integration
```

The browser smoke test requires Playwright Chromium. Screen captures from the
host test are in app/build/host/start.png and mix.png. Integration uses Studio's
compiled TypeScript and the real host binary. It checks Link OFF, read/write,
corrupt packets, flash recovery and drift phase at 44100 and 48000 Hz.
See [initial verification](docs/verification.md).

## Scope

Current functionality covers fixed tones, their mixer and seeded drift.
Effects, Live Sync, bank management, session scheduling, MIDI CC mapping,
and WASM parity are planned. Test the target's flash layout, USB port names,
CPU budget, output quality and recovery on hardware before a release.

The firmware app adapts Charles Vestal's fm1-base template under MPL-2.0.
See LICENSE, base/LICENSING.md and core/NOTICE for upstream attributions.
