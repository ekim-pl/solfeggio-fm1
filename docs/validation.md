# SOL-1 hardware validation

[Player guide](player.md) · [Earlier hardware work](hardware.md)

## SOL-1 0.4.0

The host simulator passed the new tuning, scene transfer and bank restore tests. The ten-scene Cosmic bank loaded after a simulated restart. Physical installation, playback load with paired tones and rollback still need verification on a real FM-1.

## SOL-1 0.3.5

The [stable package](https://github.com/ekim-pl/solfeggio-fm1/releases/tag/v0.3.5) reports `FM-1_529000305` and build `1D02D5AD`. With emulated USB, the three FM-1 Flasher decoders reconstructed the final LCD images exactly. Big Screen v2 delivered its first full image 465 ms after the request in emulated time. [Protocol checks and instructions](bench/0.3.5.md)

The physical test used **0.3.5-dev** (`F6319084`, `FM-1_52900`) on one B36014 instrument. Two independent 1 MiB backups and the installer's backup matched. M-Flasher verified 61 changed sectors at `0x04000–0x40FFF` by CRC32. Two post-install reads agreed. The bootloader and all data outside the application area were unchanged, including the Bluetooth records.

After restart the device reported the expected version over USB MIDI. With local permissions off, Studio Link and all three display probes received no response. Stereo USB recording in STOP returned 529,200 zero bytes in three seconds at 44.1 kHz. A separate simultaneous playback and capture test with silence reported no buffer overruns or underruns. The player subsequently confirmed that Big Screen worked. The stable binary has not been installed on this unit.

## Stable 0.3.4 package

The [release](https://github.com/ekim-pl/solfeggio-fm1/releases/tag/v0.3.4) reports `FM-1_529000304` and build `3FB98CF0`. The package passed identity, metadata, checksum, optimized panel and audio buffer checks. Studio Link integration tests covered output status, permissions and link loss.

In fm1-emu 0.6.0 the release FWSC booted on both uc25hq80 and p25q80 profiles. Both showed Home in STOP at 1.1 seconds and the 528 Hz mixer in PLAY at 1.75 seconds after a simulated PLAY tap. The two profiles produced byte-identical LCD captures at each point. Both runs reported 308 audio half-buffers and the same three unmodelled peripheral addresses. This checks startup and panel behavior only.

The physical unit below ran the earlier development image. The final package changes the version, USB identity and screen-reader URL. A hardware run of the stable image, physical A2DP streaming, sustained full-load playback and rollback remain open.

## 0.3.4-dev on one B36014 FM-1

The service installation upgraded 0.3.0a-dev to **0.3.4-dev** (FBEB0D4C) on an FM-1_52700. Two independent 1 MiB reads and the installer's own backup agreed before the write. Project storage and the new Bluetooth record area were blank. The installer verified CRC32 on 60 changed sectors at `0x04000–0x3FFFF`. Two independent post-install reads agreed. Every byte outside the application area matched the pre-install copy, including the bootloader, user bank and preferences.

The instrument restarted, reappeared on USB MIDI and reported the expected model and version. Three seconds of stereo USB capture at 44.1 kHz in STOP produced 529,200 zero bytes. Studio Link GET, output status, LCD and DASH requests received no response with their local permissions off.

After a local GLO tap, the Studio decoder read build FBEB0D4C and a local audio route. With playback stopped, the hardware reported Bluetooth OFF → SCANNING → FOUND → OFF via USB MIDI. No receiver was paired. Wireless audio quality, latency, route changes during a real stream and automatic reconnection remain unverified.

The player confirmed local Cozy Cabin playback. Each of 60 consecutive one-second stereo USB capture windows contained a signal. At the final read, Link had been active for all 13,288 playback blocks. There were zero over-budget blocks, xruns, USB input errors or USB output errors. The highest render time was 78,826 ticks at 24 MHz (3.284 ms), below the 4.640 ms application budget. The nine-tone counter was zero. This session covers local playback with Link, leaving the full F32 stress test open.

[Release notes](bench/0.3.4.md) describe the paired host tests. The host can simulate a connection, route change, loss and reconnection. Only a listening test with a physical receiver can confirm radio playback.

## Previous Big Screen builds

On 0.3.0-dev, one five-minute run delivered 1,371 of 3,000 DASH replies alongside the LCD stream. No USB errors, xruns or over-budget blocks were reported. The [0.3.0a report](bench/0.3.0a.md) records the mix and follow-up simulations. The 0.3.0a service update passed the paired flash checks, restart and silent USB capture on this unit before the 0.3.4 upgrade.

## 0.2.9a-dev on one B36014 FM-1

The service installer verified CRC32 after changing 40 application sectors at `0x04000–0x2BFFF`. Two independent reads before installation and two afterwards agreed within each pair. The boot area and all non-application bytes were unchanged. After restart the device reported FM-1_52700 and 0.2.9a-dev. Three seconds of stereo USB capture were silent in STOP. Link and screen probes received no response.

| Measurement | Result |
| --- | --- |
| Build | D93C5310 |
| Full nine-tone capture | 300 seconds, 44.1 kHz stereo |
| Active blocks with nine tones, all three effects and Link | 51,743 of 51,743 |
| USB capture blocks | 51,685 |
| Highest render time since PLAY | 88,081 ticks at 24 MHz, about 3,670 µs |
| Budget and margin | 4,640 µs and about 970 µs |
| Over-budget blocks, audio underruns and USB errors | 0 |

The user confirmed Cozy Cabin by ear. The scene readback showed nine enabled tones with 528 Hz at 100% and the other eight at 70%. Only 528 Hz had pitch modulation enabled. The start and end scenes matched. This was a custom mix. The factory F32 stress preset applies stronger modulation. Session telemetry does not certify individual ambience levels or every DSP protection state.

The previous 0.2.9 run recorded 783 over-budget blocks with about 215 seconds of nine-tone activity. Different durations and control settings preclude a controlled benchmark. The new scheduler skips silent drum steps and avoids scanning empty automation lanes. The audio tests compare the old and new scheduler state and samples.

## Repeat the short test

On an installed device, lower MASTER, stop playback, select F32 with PRESET and confirm SEL. If prompted to discard unsaved changes, preserve them first. Verify all nine tones on the mixer. Open ENV twice, raise K1–K4 on both pages and ALGO, enable GLO and press PLAY once. Keep the device connected. In a Linux checkout with ALSA tools and Studio built, run the following command with a fresh private output path.

```sh
python3 -B tools/cabin_load.py FBEB0D4C ../session.jsonl --seconds 300
```

Check for uninterrupted playback, continuous USB capture, zero errors and a peak below 111,360 ticks. Record the exact scene separately. Download the session report before starting another PLAY. Turn GLO off when finished.

## Remaining checks

Full factory stress testing, extended runs with additional buses, cold starts, recovery and equivalent physical tests on the 856014 revision remain open for this build. Never share raw device backups. The first upgrade to project storage requires checking the region at 0xA4000–0xC3FFF before use. For the first Bluetooth installation, also check that 0xC4000–0xC5FFF is unused. Back up existing projects separately. See the [pre-installation checklist](hardware.md#before-installing-on-a-physical-unit).
