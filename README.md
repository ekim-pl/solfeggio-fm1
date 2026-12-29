# SOL-1 for M-VAVE FM-1

[Project page](https://ekim-pl.github.io/solfeggio-fm1/) · [Player guide](docs/player.md) · [Hardware results](docs/validation.md) · [Open Studio](https://ekim-pl.github.io/solfeggio-studio/app/)

Play a nine-tone scene, add rain and fire, or turn a weather mix into a sequence on the M-VAVE FM-1. Choose one of seven destinations on the Home screen. The instrument runs standalone and can send stereo audio directly to a Bluetooth speaker or headphones.

**[Stable release 0.6.0](https://github.com/ekim-pl/solfeggio-fm1/releases/tag/v0.6.0)** · [Download FWSC](https://github.com/ekim-pl/solfeggio-fm1/releases/download/v0.6.0/sol-1-0.6.0.fwsc) · [SHA-256](https://github.com/ekim-pl/solfeggio-fm1/releases/download/v0.6.0/sol-1-0.6.0.fwsc.sha256)

Check the [installation checklist](docs/hardware.md#before-installing-on-a-physical-unit) and back up your FM-1 first. The stable package reports `FM-1_529000600`. Earlier development units reported `FM-1_52700`. Your computer may ask you to select the USB MIDI port again. Composer, screen mirroring and USB audio were checked on a B36014 FM-1 running build `3D1A6C96`. Bluetooth streaming still needs a receiver test.

[Composer guide](docs/player.md#composer-053) · [Hardware validation](docs/validation.md) · [Big Screen demo](https://ekim-pl.github.io/solfeggio-fm1/display/)

Hold **HOME**, select **COMPOSER** and press **SEL**. Mix tones, add a beat, record a keyboard loop and chain patterns A–D. In Studio, try [Nine Six](site/banks/Nine-Six-120.slp) with all six drum tracks or [Nine Solo](site/banks/Nine-Solo-120.slp) with three. Both run at 120 BPM. The [30-minute FM-1 test](docs/validation.md#full-load-on-the-physical-fm-1) covered nine fixed tones, six drums and four held notes in Drone without effects.

![Home menu](docs/images/home.png) ![Nine-tone mixer](docs/images/nine.png) ![Bluetooth setup](docs/images/bluetooth.png)

## Install or return to stock

SOL-1 uses its own storage format. It cannot open projects or samples from other firmware. Switching firmware can overwrite data. [Hardware tests](docs/validation.md) confirmed installation and USB playback of stable 0.6.0 on one B36014 FM-1. Rollback remains untested.

1. Follow the [backup and recovery checklist](docs/hardware.md#before-installing-on-a-physical-unit). Keep your original FM-1 package and verified backups off the device. Close Studio and other MIDI clients and connect only one FM-1 by USB.
2. Download both files linked above. In their directory run `sha256sum -c sol-1-0.6.0.fwsc.sha256`. Continue only on OK.
3. For a compatible USB MIDI updater, use [fm1-base](https://github.com/charlesvestal/fm1-base/tree/6701f09b64f5ae2ec0f1a79f69b8b72af5f19bd5) with Python, mido and python-rtmidi. From its directory run `python3 tools/fm1_install.py --info`. Check the device, then run `python3 tools/fm1_install.py /path/to/sol-1-0.6.0.fwsc` and review the prompt. Stop on any compatibility warning. Keep power and USB connected through restart. Check for SOL-1 0.6.0 and test at low volume.
4. To return to stock, back up SOL-1 first. Use [Back to the official firmware](https://thefirmwarehub.com/#official) and follow the FM-1 prompts. Check the original version, panel and USB after restart before restoring compatible data. If the device cannot start, follow the recovery procedure verified for your unit.

## First session

1. Start with MASTER low. On Home turn **SELECT** to **Cozy Cabin** and press **SEL**. Turn K1 for rain on glass, K3 for fire and K4 for the tones. Press **PLAY**.
2. Turn **SELECT** to reach wind, thunder, vinyl and tape. **ALGO** adjusts room reverb on both pages. Tap **HOME** for the mixer and **SEL** for the keyboard.
3. Hold **HOME** for the six destinations or hold **EDIT** for settings. A hold takes 0.6 seconds. Tap **PLAY** to stop.

## Show the FM-1 screen in Flasher

On the FM-1, open **EDIT → GLOBAL** from the mixer and turn **K3** right once for **VIEW**. On Android, open **Devices → Touch panel** in FM-1 Flasher, select both SOL-1 MIDI ports and choose **Auto → Connect**. For remote performance, turn K3 right a second time for **CONTROL**, return to the mixer and choose **FM-1 Remote Panel**. [Supported modes and local controls](docs/bench/0.3.5.md#connect)

## Listen over Bluetooth

With playback stopped, put the speaker or headphones in pairing mode. Hold **GLO** on the FM-1, turn **K2** right, choose a device with **SELECT** and press **SEL**. Once connected, K3 switches between local and Bluetooth audio. Start low on both devices. A lost wireless link can bring the local output back. Use a wired output for timing-sensitive keys and drums. [Pairing and reconnection](docs/player.md#bluetooth-audio)

## Check the audio route in Studio

Tap **GLO** to allow Studio Link over USB MIDI. In [Solfeggio Studio](https://ekim-pl.github.io/solfeggio-studio/app/), open **SOL-1 → Connect**. With Live Sync off, choose **FM-1 output → Refresh status**. The snapshot reports the current route, radio state, playback, auto-connect, VIEW and DASH. Pairing stays on the instrument.

## Explore the instrument

| Area | What to try |
| --- | --- |
| Tone mixer | Nine layers from 174 to 963 Hz with individual pitch drift and pan |
| Soundscapes | Seven Cabin sources, room reverb, two ambience buses and 64-step automation |
| Performance | Microtonal SOL KEYS, six SOL-808 voices, effect chains and Mood variations |
| Projects | Two local slots, four variants per arrangement and event recording |
| Connections | Bluetooth audio out, USB audio, MIDI, Studio Link and Big Screen |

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

Run `make release` from the v0.6.0 tag to build `app/build/sol-1-0.6.0.fwsc`, its SHA-256 file and license notices. The stable target overrides the development version in the application header. Run the two targets separately because they share intermediate files.

Use a C11 compiler, Make, Python 3.11+ with Pillow, Node 24, FFmpeg and ffprobe. For reproducibility run `python3 -B tools/verify_clean.py` with Clang and wasm-ld 18, a populated npm cache and the local builds above. The verifier checks the committed revisions, six RAM probes, firmware, the WASM module and the example project. It uses simulated MIDI.

Read the [hardware checklist](docs/hardware.md#before-installing-on-a-physical-unit) and [current validation notes](docs/validation.md) before considering an installation. Keep two independent flash reads and their metadata outside Git. Verify the device, project storage and recovery path before writing anything.

## Project history and credits

The [0.2 roadmap](docs/roadmap-0.2.md) and [earlier field notes](docs/bench/0.2.9a.md) are preserved in Polish. The [MVP hardware log](docs/hardware.md) records earlier builds.

SOL-1 adapts Charles Vestal’s fm1-base template. See the [MPL-2.0 license](LICENSE), [fm1-base licensing](https://github.com/charlesvestal/fm1-base/blob/6701f09/LICENSING.md) and the Core notice in the authorized checkout.

## GitHub Actions firmware builds

Open [Firmware](https://github.com/ekim-pl/solfeggio-fm1/actions/workflows/firmware.yml) and select a successful **main** run. Download the artifact named after the commit and extract it. Run `sha256sum --check sol-1.fwsc.sha256` in the extracted directory. The package is a development build. An automated build does not verify physical compatibility or install firmware.

The workflow runs on firmware changes to main. Maintainers can also select **Run workflow → main**. It checks out the exact Core revision with the read-only deploy key stored in the Actions secret `CORE_DEPLOY_KEY`. It never runs for pull requests. Only the FWSC package and checksum are retained for 30 days. To rotate access, install a fresh read-only deploy key on Core, update the secret, verify a build and remove the previous key.
