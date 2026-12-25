# SOL-1 for M-VAVE FM-1

[Project page](https://ekim-pl.github.io/solfeggio-fm1/) · [Player guide](docs/player.md) · [Hardware results](docs/validation.md) · [Open Studio](https://ekim-pl.github.io/solfeggio-studio/app/)

SOL-1 turns the FM-1 into a standalone instrument for layered tones, weather, percussion and evolving sessions. Play the 27 keys over a rain bed, automate the weather mix or arrange four variations into a repeating piece. USB and a computer are optional during performance.

![Nine-tone mixer](docs/images/nine.png) ![Motion profile](docs/images/evolve.png) ![Session timer](docs/images/session.png)

**Development version 0.3.0a-dev · build BFA20006.** The [Big Screen throughput update](docs/bench/0.3.0a.md) delivered all 3,000 dashboard replies in each of two simulated five-minute runs with the LCD mirror active. Hardware verification is pending. Open `site/display/index.html` and select Demo to try the receiver. For live use, [enable VIEW and DASH](docs/bench/0.3.0.md#start-the-receiver) on the FM-1.

**Earlier build 0.2.9a-dev · D93C5310.** One B36014 unit passed a five-minute nine-tone run with zero deadline misses. The [test record](docs/validation.md) describes the exact mix and remaining hardware checks. This repository publishes development sources and documentation. No production installer is included.

## First session

1. On a device already running SOL-1, start with MASTER low. Press PLAY to hear the current scene. Press PLAY again to stop.
2. From the mixer press ENV twice. Raise K1 for window rain, K3 for fire and K4 for the tone mix. Start PLAY from Cozy Cabin.
3. Press HOME to return to the mixer. SEL opens SOL KEYS for playing over the bed. Press HOME to leave the keyboard.
4. Save a tone scene to a user slot or use the project page to retain the wider arrangement. [Learn the difference](docs/player.md#projects-and-recording).

## Explore the instrument

| Area | What to try |
| --- | --- |
| Tone mixer | Nine layers from 174 to 963 Hz with individual pitch drift and pan |
| Soundscapes | Seven Cabin sources, room reverb, two ambience buses and 64-step automation |
| Performance | Microtonal SOL KEYS, six SOL-808 voices, effect chains and Mood variations |
| Projects | Two local slots, four variants per arrangement and event recording |
| Connections | USB audio, MIDI, optional Studio Link and local Big Screen permissions |

[Studio](https://github.com/ekim-pl/solfeggio-studio) can open the bundled example project without hardware. For real transfers, enable GLO on the instrument and read the current state before sending edits. Keep a separate backup of your bank and projects.

## Build and test

The public checkout includes the FM-1 application. The **Core submodule is private**. Running Studio uses a bundled renderer. Building the firmware requires authorized access to Core and the pinned fm1-base and BSP toolchains.

```sh
git clone --recurse-submodules https://github.com/ekim-pl/solfeggio-fm1.git
git clone https://github.com/ekim-pl/solfeggio-studio.git
cd solfeggio-fm1
sh base/tools/setup_toolchain.sh --only jieli,ac79-sdk
make -C core test
make target bench
(cd ../solfeggio-studio && npm ci && npm test && npx playwright install chromium && npm run test:link)
make integration long soak link-soak
```

Use a C11 compiler, Make, Python 3.11+ with Pillow, Node 24, FFmpeg and ffprobe. For reproducibility run `python3 -B tools/verify_clean.py` with Clang and wasm-ld 18, a populated npm cache and the local builds above. The verifier checks the committed revisions, six RAM probes, firmware, the WASM module and the example project. It uses simulated MIDI.

Read the [hardware checklist](docs/hardware.md#before-installing-on-a-physical-unit) and [current validation notes](docs/validation.md) before considering an installation. Keep two independent flash reads and their metadata outside Git. Verify the device, project storage and recovery path before writing anything.

## Project history and credits

The [0.2 roadmap](docs/roadmap-0.2.md) and [earlier field notes](docs/bench/0.2.9a.md) are preserved in Polish. The [MVP hardware log](docs/hardware.md) records earlier builds.

SOL-1 adapts Charles Vestal’s fm1-base template. See the [MPL-2.0 license](LICENSE), [fm1-base licensing](https://github.com/charlesvestal/fm1-base/blob/6701f09/LICENSING.md) and the Core notice in the authorized checkout.

## GitHub Actions firmware builds

Open [Firmware](https://github.com/ekim-pl/solfeggio-fm1/actions/workflows/firmware.yml) and select a successful **main** run. Download the artifact named after the commit and extract it. Run `sha256sum --check sol-1.fwsc.sha256` in the extracted directory. The package is a development build. An automated build does not verify physical compatibility or install firmware.

The workflow runs on firmware changes to main. Maintainers can also select **Run workflow → main**. It checks out the exact Core revision with the read-only deploy key stored in the Actions secret `CORE_DEPLOY_KEY`. It never runs for pull requests. Only the FWSC package and checksum are retained for 30 days. To rotate access, install a fresh read-only deploy key on Core, update the secret, verify a build and remove the previous key.
