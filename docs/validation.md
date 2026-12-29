# SOL-1 hardware validation

[Player guide](player.md) · [Earlier hardware work](hardware.md)

## Composer 0.6.0 · build 3D1A6C96

On 2026-12-29 the physical B36014 FM-1 was upgraded from AE2674D9 directly to 0.6.0. Firmware 5094a43, Core 096f733, Studio and PWA 66bcaa9. The 616,895-byte package reports FM-1_529000600 and has SHA-256 `910f4f483793a336cf4b7dee25d495cfbb3253898105c8cf21d955b3eea80349`.

| Check | Result |
| --- | --- |
| Before flash | Two verified reads of the stopped RAM project matched the private recording. Two independent 1 MiB reads agreed on identity and SHA-256 and matched the previous post-install image. |
| Installation | Chip CRC32 passed. A third read found 67 changed application sectors. Bootloader, staging, banks, preferences and all remaining data were unchanged. |
| Restart | USB identity and version passed, Link and screen disabled. Three seconds of stereo 44.1 kHz S16_LE produced 529,200 silent bytes. |
| Duplex in STOP | 12 seconds of silent USB playback and capture, 2,116,800 zero bytes, five matching identity replies, no ALSA errors. |
| Build checks | RAM code 8,124 of 32,768 bytes, data 94,884 of 98,304 bytes, pool 334,192 of 344,064 bytes. The linker found all three DSP kernels in RAM with no calls out. |

The native fixed-tone tests compared stereo samples and oscillator state across phase wraps and effects transitions. The drum tests compared clocks and sample values against the scalar scheduler. The separate host PCM test measured a maximum absolute error of 0.00003099 over 65,536 phases per waveform. Native/WASM parity, firmware integration, Studio tests (75 passed, one skipped), Link, UI and offline PWA checks passed.

The **host simulator** rendered 1,800 seconds with nine tones, six drums and four held notes. Of 310,093 active blocks, 310,078 contained the held chord. The 59 scalar blocks matched the number of unaligned 30-second phase resets. No voice restriction was observed on the host.

### Full load on the physical FM-1

**The 30-minute test passed the 4.640 ms deadline with all four keyboard voices available.** The worst block took 3.964 ms, leaving 0.676 ms (14.6%) of the application budget. This missed the 3.900 ms optimization target by 0.064 ms. Build AE2674D9 had exceeded the deadline on 418 of 545 blocks in the corresponding four-note test and stopped early.

The test used Drone, nine fixed tones, six programmed drum rows, looping patterns A/B at 120 BPM and live USB MIDI notes. It captured stereo S16_LE at 44.1 kHz while streaming silence to the FM-1 and polling Link. The sustained run used no global effects or track inserts. Each temporary project was checked after upload and the original RAM project was restored and compared after playback. See the [test procedure and project export](bench/0.6.0.md).

| Test | Active blocks | Peak render | Observed result |
| --- | ---: | ---: | --- |
| Player’s REC project at 60 BPM | 2,154 | 3.289 ms | Three consecutive four-second windows contained audio. Silence after STOP. |
| Nine tones, six drums, one note, 15 s | 2,621 | 2.441 ms | 570 Hz and the backing tones present on both channels. |
| Four notes, 65 s | 11,241 | 3.718 ms | 11,095 blocks with all four keys held. Two phase resets used the scalar mixer. |
| Four notes, 1,800 s | 310,457 | 3.964 ms | 310,311 blocks with all four keys held, including over 30 minutes between key press and release. Nine layers and USB capture active throughout. |
| Four distinct notes, 20 s | 3,687 | 2.810 ms | 570, 696, 792 and 834 Hz plus all nine mixer frequencies in every measured second on both channels. |
| Same distinct notes with noise 4, delay 17 and reverb 13, 65 s | 11,442 | 4.182 ms | All three effects active throughout. All 13 frequencies present in 64 windows per channel. |
| A/B mix, 60 s | 10,377 | 3.500 ms | Two tones, three drums, a recorded keyboard part, four live notes and global effects. 696 and 741 Hz present in all 59 windows per channel. |
| Four-part arrangement A–D | 1,379 | 1.611 ms | Four gated 528 Hz pulses with silent gaps, drums, a recorded 528 Hz key, then a 396 Hz mix. Automatic STOP at 353,024 frames (8.005 s), followed by silence. |

All eight runs reported zero late blocks, xruns and USB input/output errors. The DSP profiles for runs 2–8 showed zero blocks restricted to two voices. These measurements cover the tested projects on one FM-1. The effects run was shorter and left 0.458 ms of headroom. Bluetooth streaming, other timbres, modulation and insert chains were outside the sustained test.

During the 30-minute run the optimized tone path handled 310,398 blocks. The other 59 matched the phase resets inside blocks. Stage maxima were 181 µs for setup, 787 µs for fixed tones, 988 µs for drums, 669 µs for keys and 2,316 µs for output including scalar work. These separate maxima cannot be summed to calculate the total peak.

The 318,402,000-byte capture contained all 11 distinct target frequencies in each of 1,799 one-second windows per channel. The longest run of simultaneous zeros during analysis was seven frames. The last second was silent. MIDI 72–75 shared 639 and 741 Hz with the backing, so two additional tests used MIDI 72, 74, 76 and 77 to make all four keyboard frequencies independently measurable.

Studio and the PWA both accepted the exported 14,956-byte backing unchanged and rendered 204,800 stereo frames each. The private recording was restored to RAM. Two final reads matched the pre-flash backup byte for byte. The LCD showed COMPOSER A, 60 BPM, STOP, LINK and CTRL on. No project or bank was saved to flash.

## Composer 0.5.3 · installation and startup

On 2026-12-29 a B36014 FM-1 was upgraded directly from E17166CF to SOL-1 0.5.3 (firmware source 27705ab, Core a544c75, Studio and PWA b28cd30). No intermediate package was installed. The release package identifies as FM-1_529000503, build 98DEFDFA, SHA-256 `9af78df48eb1fbe903d31fa06a78310235cec0ddb2349648e1b88e42b1dedb71`.

| Physical check | Observed result |
| --- | --- |
| Before installation | Captured the RAM project with its checksum. Verified two matching 1 MiB reads, including device identity and SHA-256. |
| M-Flasher write | Chip CRC32 verified. A third read found 65 changed application sectors. Bootloader, staging and all other data matched the original. |
| USB startup | MIDI reported FM-1_529000503 and SOL-1 0.5.3. Link and screen commands received no response with permissions off. Three seconds of stereo S16_LE at 44.1 kHz gave 529,200 zero bytes. |
| USB duplex in STOP | 12 seconds with silent playback, 2,116,800 zero capture bytes, five matching identity replies during capture, no ALSA errors. |

The host simulator covered step editing, MIDI and panel overdub, undo, two parts with automatic stop, reboot, flash recovery and a byte-exact Studio Link round trip. Studio passed 75 automated tests with one Web Locks skip, plus browser, Link and offline tests. The native and WASM suites passed.

### Playback and recording on 98DEFDFA

The unit was in Composer with Link and CTRL enabled. Project transfers used RAM only. For each run, the host read the stopped project, uploaded the test project, checked its readback, captured stereo USB audio at 44.1 kHz, then restored and verified the original project. No bank or project was saved to flash. See the [panel procedure](bench/0.5.3.md).

| Physical check | Observed result |
| --- | --- |
| Four one-bar patterns at 120 BPM | Byte-exact 14,956-byte project exchange. A produced four gated 528 Hz pulses with silent gaps, B drums, C a recorded 528 Hz key and D a mix including 396 Hz. Automatic STOP after 353,024 frames (8.005 s), then silence. Peak 3.604 ms over 1,379 blocks. |
| 60 s USB duplex, one live note | A/B loop with sustained 396 Hz, pulsed 528 Hz, kick, snare, hat, a recorded key, noise, delay and reverb. The 570 Hz live note was present in every complete second. Peak 3.941 ms over 10,371 blocks. Silent after STOP. |
| 60 s duplex, four live notes | Same backing, MIDI 72–75. Peak 4.491 ms over 10,371 blocks. The backing continued but the held chord faded out after about four seconds. |
| Chord reproduction | FX RACK displayed 2 KEYS. At second 8 all four components were down to 0.11 or less in 16-bit amplitude units. Releasing the upper two restored 570 and 639 Hz. Peak 4.473 ms over 2,498 blocks. |
| Local REC, physical keys, REC, STOP | Player confirmed audible repetition. Two checksum-verified reads agreed on 11 populated steps, including two chords. Peak 3.734 ms over 2,834 blocks. |

None of those runs exceeded the 4.640 ms render budget. Two additional duplex stress runs with all nine tone lanes (Drone profile, which suspends drift) and six drum lanes exceeded that budget and were stopped early. One held key peaked at 4.886 ms (180 of 544 blocks over budget), four held keys at 5.503 ms (416 of 543). The 256-frame buffer lasts 5.805 ms. The device reported zero xruns and zero USB input/output errors throughout.

### Superseded 0.5.3 build 32540155 · failed load test

Firmware 98e9bc8, Core c3c3fe6, Studio and PWA 7d82164. Package SHA-256 `5b89287b84290a8a203d45e21229dd0fbeeb9f5bb6f4a6257d39bffbfe020bde`. The updated allocator selects the newest live notes before filling free voices from the loop. A regression test holds four notes through a reduction to two voices for 800 blocks. Block mixing for centred tones and dry drums matches the scalar audio and final engine state in native tests. Firmware RAM and pool usage are unchanged.

On the same unit, the recorded project was copied off-device and verified before restart. Two identical 1 MiB reads also matched the previous post-install image. M-Flasher verified chip CRC32. A third read verified 65 changed application sectors and no other changes. Startup reported FM-1_529000503, 0.5.3, Link and screen disabled and 529,200 silent capture bytes in three seconds. Native/WASM parity, firmware integration and package checks, Studio unit (75 passed, one skipped), UI, Link and offline PWA checks passed.

The project from the physical REC pass on 98DEFDFA opened in both updated WASM engines. Three 16-step loops at 60 BPM rendered identically across all 529,200 stereo frames in Studio and the PWA. The recording, device identifiers, private flash images and USB captures are excluded from the repository.

After enabling Link and CTRL, two reads of the stopped project matched. The physical REC project was restored and verified byte for byte before testing. The same check was repeated after each test.

| Physical check | Peak render | Blocks at or above 4.640 ms | Result |
| --- | ---: | ---: | --- |
| Four-pattern arrangement | 4.083 ms | 0 / 1,379 | Exact transfer, four pulses, drum and keyboard sections, 396 Hz mix, automatic STOP at 353,024 frames and silence |
| Four live keys, then release the upper pair | 4.917 ms | 32 / 2,521 | FX RACK showed 2 KEYS. At second 8 the newer notes at 696 and 741 Hz measured 15.62 and 15.65 in 16-bit amplitude units. At second 12 the older notes at 570 and 639 Hz measured 15.74 and 15.61. |
| Nine tones, six drums, one live note | 5.239 ms | 538 / 547 | Stopped early |
| Nine tones, six drums, four live notes | 5.887 ms | 518 / 525 | Stopped early with 23 xruns, 127 USB input errors and 102 USB output errors |
| A/B mix, four live notes, duplex | 4.952 ms | 52 / 546 | Stopped early |
| A/B mix, one live note | 4.387 ms | 0 / 13,657 | Host capture terminated before cleanup. Stopped via Link, verified the fixture with updated drum clocks and restored the recording. Excluded from completed duplex tests. |
| Physical REC project played back from RAM | 4.256 ms | 0 / 2,155 | Three four-second windows contained audio, followed by silence after STOP. |

All rows except the four-note nine-tone stress run had zero xruns and zero USB input/output errors. The voice fix passed its audible check. The batch mixer failed the hardware timing check. The next build removes the batch paths. Absolute signal levels vary with the physical MASTER setting.

### 0.5.3 build AE2674D9 · scalar mixer and corrected live voices

Firmware 3196bb2, Core 0663229, Studio and PWA 993ecf8. Package SHA-256 `875e97a562dbc38c90792b877bff5e898a3c640b79ff5cbdd00565778d310e76`. The mixer uses the original scalar path. The sequencer and audio renderer now share one voice limit sampled at the start of each block.

Before the update the recording matched its backup and two independent 1 MiB flash reads agreed. Relative to the prior installation, five bytes had changed in the preferences sector at 0xCC000. Both reads were taken before writing the new build. M-Flasher verified chip CRC32. Comparing the immediate pre- and post-install reads showed changes in 65 application sectors only, preserving preferences, bootloader, staging, banks and projects.

USB reported FM-1_529000503, 0.5.3 and AE2674D9. The startup script stopped at its Link-off assertion because Link was already responding when checked. VIEW and CTRL were off. A separate three-second stereo capture in STOP returned 529,200 silent bytes. The recording was restored over Link and all 14,956 bytes matched its private backup.

Native/WASM parity, firmware integration and package checks, Studio unit (75 passed, one skipped), UI, Link and offline PWA checks passed. Both updated WASM engines rendered the physical REC project identically for 529,200 stereo frames, also matching the prior 16-bit WAV.

#### Final FM-1 playback checks on AE2674D9

On 2026-12-29 the physical B36014 unit reported AE2674D9 and displayed COMPOSER in STOP with LINK and CTRL on. All checks used stereo S16_LE USB capture at 44.1 kHz. Duplex tests also sent silence to the FM-1. The render budget is 4.640 ms per 256-frame block. Peaks are measured by the device at 24 MHz. The full audio buffer lasts 5.805 ms.

| Check | Peak render | Blocks at or above budget | Observations |
| --- | ---: | ---: | --- |
| Restored REC project at 60 BPM | 3.742 ms | 0 / 2,162 | Three consecutive four-second windows contained signal. Silent after STOP. |
| Four one-bar patterns at 120 BPM | 3.627 ms | 0 / 1,379 | Exact project readback. Four 528 Hz pulses with silent gaps, drums, a recorded 528 Hz key, then a mix including 396 Hz. Automatic STOP at 353,024 frames (8.005 s) followed by silence. |
| Four live notes, then release the upper pair | 4.471 ms | 0 / 2,497 | All four components present initially. FX RACK displayed 2 KEYS. At second 8 the newer notes at 696 and 741 Hz were audible. At second 12 the older notes at 570 and 639 Hz had returned. |
| A/B mix, four held notes, 60 s duplex | 4.503 ms | 0 / 10,373 | The two newest notes remained audible in all 59 complete one-second windows on both channels. |
| A/B mix, one held note, 60 s duplex | 3.938 ms | 0 / 10,373 | 570 Hz present in all 59 complete one-second windows on both channels. Both minute-long captures ended in silence. |
| Nine tones, kick, snare, hat and one live note, 20 s duplex | 4.062 ms | 0 / 3,480 | All nine lanes active throughout. The test project also loaded and rendered in Studio and the PWA. |
| Nine tones, six drums and one live note, duplex | 4.871 ms | 179 / 543 | Over budget. Stopped early after 139,008 frames. |
| Nine tones, six drums and four live notes, duplex | 5.509 ms | 418 / 545 | Over budget. Stopped early after 139,520 frames. |

The two minute-long runs used the A/B backing described above with noise, delay and reverb. The nine-tone tests used the Drone profile and no effects. For the three-drum test the last three drum patterns were cleared. The stress tests stopped on the first diagnostic poll reporting more than 12 over-budget blocks. Neither six-drum run establishes sustained operation. For live solo playing over all nine tones, the tested three-drum setup left about 0.58 ms of render margin.

All completed checks reported zero xruns and zero USB input and output errors. The host interrupted an earlier arrangement capture. The unit stopped automatically and the operator verified the test project against the fixture, allowing only the checksum and running drum clocks to differ, before restoring the original. The table uses the complete repeat. Two final reads matched the original 14,956-byte recording byte for byte. The FM-1 was left in COMPOSER, pattern A, 60 BPM, STOP. No project or bank was saved to flash. Local REC was exercised on 98DEFDFA. Slot writes and recall after reboot were only tested on the simulator.

## SOL KEYS development build E17166CF

On 2026-12-29 one B36014 FM-1 running **0.4.0-dev** (firmware `91a1192`, Core `f6a6ef3`) passed the [keyboard](player.md#play-cosmic-octave-on-the-keyboard) audio checks. The published 0.4.0 package predates these five additional scales.

The host sent USB MIDI notes 53–79 to SOL KEYS and captured stereo 16-bit USB audio at 44.1 kHz. At OCT 0, all 189 combinations of 27 keys and seven scales contained the expected components. The 297 component checks used the device sample clock. Physical key contacts and absolute clock calibration were outside the test.

| Scale | Keys passed | B4 at OCT 0 (Hz) |
| --- | --- | --- |
| SOL-9, SOL-6 | 27 each | 528 |
| COS-20 | 27 | 241.56 |
| HYB-9, HYB-6 | 27 each | 528 + 544.4 |
| HAR-9, HAR-6 | 27 each | 528 + 422.88 |

Four Hybrid pairs less than 1 Hz apart were checked again over five to seven seconds. The closest pair was 104.25 + 103.68 Hz. The HAR-6 octave check on MIDI 58 produced 53.25 + 35.3175 Hz at −1 and 213 + 141.27 Hz at +1. The remote panel displayed the expected scale and pitch values. On COS-20 a fifth note replaced the oldest of four held notes.

Two 60-second duplex runs held four notes on COS-20 and four paired notes on HAR-9 respectively. Each run covered 10,343 active blocks. All four and all eight components were detected in the respective opening three-second windows. Every second had signal. Both post-release captures were silent. Across the two PLAY sessions, the highest render time was 49,131 ticks at 24 MHz (2.047 ms against a 4.640 ms budget). The instrument reported zero late blocks, xruns and USB errors. These measurements cover solo keyboard performance.

### SLP1 project round trips

All seven scales survived RAM transfer and readback with valid checksums and matching settings. **Binary comparison found a variation** in padding bytes 178–179 between the soundscape and mood fields, plus checksum bytes 12–15. Studio accepted every readback and produced identical samples to the corresponding input project for a one-second B4 preview. A read during a state change also returned a revision conflict. The original COS-20 settings were restored, playback stopped and all 32 user slots matched the pre-install bank. No project or bank was saved to flash during live testing.

## SOL-1 0.4.0

On 2026-12-28 one B36014 FM-1 passed an upgrade from 0.3.6 to the [stable 0.4.0 package](https://github.com/ekim-pl/solfeggio-fm1/releases/tag/v0.4.0). The FWSC matched the release SHA-256. The instrument reported `FM-1_529000400` and build `DBEA7C7F`.

Three independent 1 MiB reads agreed before installation. M-Flasher verified the write by CRC32. Only 62 application sectors changed. The bootloader and every byte outside the application area were unchanged. Two reads after installation and a third after playback matched exactly.

Both restarts passed `python3 -B tools/check_installed.py --version 0.4.0`. Studio Link and Big Screen stayed silent with local permissions off. In STOP each three-second stereo USB capture returned 529,200 zero bytes at 44.1 kHz, 16-bit.

### Cosmic playback and bank export

After local GLO and PLAY taps, the host sent a 528 Hz reference and each of the ten [Cosmic presets](../site/banks/Cosmic.solbank) to RAM over Studio Link. Each scene matched its readback. Three-second stereo recordings contained the reference and all 23 expected frequency components across the ten presets. The check measured energy at nominal frequencies, without independently calibrating the sample clock.

The original scene was restored and read back. All 32 user slots matched the initial export byte for byte, including the bank CRC. Studio parsed and re-exported the backup unchanged. No bank was written to the instrument.

### Paired playback under load

A custom mix alternated Hybrid and Harmonic tuning across nine Warm layers with drift, noise, delay and reverb. Link remained enabled. The first run used twelve five-second captures. The second recorded continuously while the host also sent silence over USB. Every second of the continuous capture contained signal.

| Measurement | Result |
| --- | --- |
| Nine layers, all three effects and Link, segmented capture | 10,402 of 10,402 active blocks |
| Same settings, continuous 60 s duplex test | 10,344 of 10,344 active blocks |
| Total active blocks at the final PLAY reading, including scene tests | 35,414 |
| Peak render time at 24 MHz | 91,182 ticks or 3.799 ms |
| Application budget and remaining margin at peak | 4.640 ms and 0.841 ms |
| Over-budget blocks, xruns, USB IN and USB OUT errors | 0 each |

The host integration suite passed, including simulated bank restore and restart. Physical bank restore, rollback, analog output, Bluetooth streaming, extended F32 testing and the 856014 revision remain unverified for 0.4.0.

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
