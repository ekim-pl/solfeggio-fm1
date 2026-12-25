# SOL-1 player guide

[Overview](../README.md) · [Hardware test results](validation.md) · [Studio](https://ekim-pl.github.io/solfeggio-studio/app/)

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
| HOME | Return to the mixer from the bank. Press HOME in the mixer to open Mood |
| SAVE | With playback stopped, write to the selected user slot. Press twice within 3 s to replace a saved scene. |
| EDIT | Global settings. K1 controls Auto Restore and K2 allows MIDI CC. K3 switches Big Screen. SAVE stores only K1 and K2. |
| GLO | Toggle Studio Link. Never saved. |

![Space](images/space.png) ![Texture](images/texture.png)

Levels and layer switches keep the clock running. Timing changes restart the
oscillators. Effects continue across loop boundaries. MIDI CC 20–28 adjust levels,
29–37 adjust drift in frequency order. These standard controls work independently
of Link and are enabled by default. USB audio in and out are compiled in.

## Optional Big Screen

Open EDIT → GLOBAL. Turn K3 one step right for VIEW. A second step right permits CONTROL. Turn left to switch it off. Both permissions reset at boot. The viewer can see all displayed information, including DEVICE INFO. A disconnected viewer may retain its last picture.

[FM-1 Big Screen](https://github.com/pfkellogg/fm1-big-screen) uses a separate connection from Studio Link. CONTROL accepts keys, encoders, navigation and PLAY. Permissions, MASTER, SAVE, GLO, EDIT, SEL and REC stay local. If a client holds the MIDI port exclusively, disconnect it before opening another.

### Extended display in 0.3.0 and later

Open **EDIT → GLOBAL** on the instrument. Set **K3** to VIEW, then turn **ALGO** right to show **DASH ON**. Launch the [separate dashboard](../site/display/index.html) from the extracted package or a local web server. Choose **Connect FM-1** and allow SysEx. The dashboard reads mixer levels, patterns, playheads, timer, DSP usage and a reduced output envelope. It cannot change the scene. Studio and GLO are optional.

The [0.3.0a receiver](bench/0.3.0a.md) shows the recent DASH update rate and the number of valid replies over requests since connection. For example, `10.0 Hz · 300/300` means every request received a valid reply. This measures MIDI updates, independent of the animation frame rate.

Use **Orbit** or **Horizon** to change the visualizer. Press **F** to expand or **Esc** to exit. Demo uses simulated activity. Turn ALGO left to revoke dashboard access while keeping the legacy viewer available. K3 left revokes both. Read the [setup and test guide](bench/0.3.0.md) for troubleshooting.

## Motion profiles

![Modes](images/random.png) ![Factory](images/factory.png) ![Emulated monitor](images/monitor.png)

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
Link OFF. For a diagnostic JSON report use the current Studio app. Enable Link, connect and select Download diagnostics while
Live Sync is off. No scene transfer is required. Older v2 builds can time out.

Download session report captures one PLAY interval. PLAY resets the counters,
STOP retains them. The file includes duration, nine-layer, effects, Link and
USB capture activity, error deltas and eight FX peaks. Get it before the next
PLAY. The same measurements are available on the panel without Studio.

![Last Play](images/last-play.png) ![FX peaks](images/fx-peaks.png)

Backup bank saves the 32 user slots in a .solbank file. Restore bank requires
stopped playback. Check the FM-1 display. After all 32 parts are received,
press SEL then SAVE within 20 s to replace the entire bank. HOME cancels.
The current mix stays in RAM with unsaved changes. Choose PRESET and SEL to
load a restored scene. Auto Restore recalls the saved slot on reboot.

![Receiving](images/progress.png) ![Confirmation](images/restore.png)

## Soundscapes and automation

From the mixer press ENV twice to open Cozy Cabin. Set levels on both pages with SELECT and the four knobs. Turning ALGO changes room reverb. Start with one audible source to hear the effect.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| 1 | Window rain | Roof rain | Fireplace | Solfeggio mix |
| 2 | Wind | Thunder | Vinyl | Tape |

If only rain is audible, check K4 on page 1 and the active layers in the mixer. The tone mix preserves the scene's individual switches. Raising K4 alone cannot enable missing tones. Thunder can have long quiet gaps.

Press SEL in Cozy to open Soundscape A/B. PRESET and SELECT choose the two sources. K1 and K2 set their levels. Crossfade between Surf and Woods with these controls. ALGO sets interaction. SEL returns to Cozy.

Press SEQ in Cozy to open automation. Choose a lane with PRESET. During playback press REC, set the first step with SELECT and the last with K1, then press REC again to arm. Move K2 inside the range to replace points. A partial range finishes while playback continues. A full loop keeps recording until REC, STOP or exit.

## Playing over a background

- **Keys** — press SEL in the mixer. Start PLAY here for solo keys or enter while the background is already running. HOME releases the keys. PLAY during performance stops the session.
- **Drums** — press OCT+ in the mixer. Keys 1–6 select kick, snare, hat, clap, tom and bell. Press SEQ and toggle steps with keys 1–16. OCT− and OCT+ move between four pages. Start from Cozy first for a combined performance.
- **FX Rack** — press OCT− in the mixer. PRESET chooses the bus and SELECT chooses a slot. Browse with K1 and confirm with SEL. Check the displayed cost before adding another effect.
- **Mood** — press HOME in the mixer. REC generates a variation. ARP toggles evolution during playback. EDIT opens Freeze to protect selected lanes.

## Projects and recording

A user scene stores tone and effect settings. A project retains the wider arrangement, automation and performance data. Stop playback before saving or loading. Loading a project replaces the unsaved working state.

1. In the mixer press HOME then LFO. PRESET selects project 1 or 2. SEL loads the chosen project.
2. SELECT chooses one of four variants. EDIT captures the current scene. The first four keys recall variants.
3. K1 chooses LIVE, SONG, SESSION or INFINITE. K2 sets a scene length of 1–120 seconds. SONG plays occupied variants once. INFINITE repeats. SESSION replays the event log.
4. REC in STOP begins a new recording. REC or PLAY finishes it in RAM. Press SAVE while stopped to commit the project. Confirm a replacement with a second SAVE within three seconds.
5. For a portable copy use [Studio project transfer](https://github.com/ekim-pl/solfeggio-studio/blob/main/docs/sol-1.md). Download the .slp file before changing devices.

## MIDI reference

GLOBAL K2 enables MIDI. CC 20–28 set levels and 29–37 set drift. Program Change 0–31 selects user scenes and 32–63 selects factory scenes when no edits or transfers block a change. Notes 53–79 play SOL KEYS during playback. K4 chooses clock input or output. The clock synchronizes tempo at 24 pulses per quarter note. Start and stop playback locally.
