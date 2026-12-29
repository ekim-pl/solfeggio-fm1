# SOL-1 player guide

[Overview](../README.md) · [Hardware test results](validation.md) · [Studio](https://ekim-pl.github.io/solfeggio-studio/app/)

## Home and navigation

SOL-1 opens on Home in STOP, with Studio Link, VIEW and DASH off. Auto Restore recalls a saved user scene when available. The initial scene otherwise uses 528 Hz. Keep MASTER low when starting or changing outputs.

![Six destinations](images/home.png) ![Settings menu](images/settings.png)

Turn **SELECT** to browse the seven destinations and press **SEL** to open the highlighted one. **Solfeggio** opens the tone mixer. **Cozy Cabin** opens weather levels. **Mood** generates variations. **Sequencer** opens Cabin automation. **Projects** opens the arrangement and recorder. **Settings** groups Global, BT Audio, Session and Device Info.

| Button | Tap | Hold for 0.6 seconds |
| --- | --- | --- |
| HOME | Back from a detail page. From the mixer or Home, open Mood. | Return to Home |
| EDIT | Edit the current page. From the mixer, open Global. | Open Settings |
| GLO | Toggle Studio Link | Open BT Audio without changing Link |

A short action happens on release. HOME cancels pending confirmations. From the sequencer and A/B soundscapes it returns to Cozy. Stop an active project take before leaving it. The launcher also accepts direct mixer shortcuts such as PRESET, ENV twice and OCT+. The status bar shows PLAY or STOP, Link, the display permission and Bluetooth. A star marks an edited scene.

## Bluetooth audio

![Bluetooth audio page in STOP](images/bluetooth.png)

1. Stop playback, lower MASTER and put a speaker or headphones into pairing mode. Hold **GLO** to open BT Audio. The same controls are available under Settings.
2. Turn **K2** right to power up and scan. Wait for the list. Turn **SELECT** to browse and press **SEL** to connect. If the device is missing, verify that it has disconnected from your phone, then scan again.
3. Once connected, turn **K3** left for LOCAL or right for BT. The connection stays available while you listen locally. With BT selected the local output is muted. A lost connection can return audio to the FM-1, so keep its volume low.
4. To reconnect, turn **K2** left for saved devices, select one and press **SEL**. Up to four devices are kept. K4 enables or disables automatic reconnection to the last device. In STOP, press **SAVE** on the BT page to keep that preference. Reconnection is off by default.
5. Press **SEL** to disconnect, or turn **K1** left to switch off Bluetooth Audio. To remove a saved device, disconnect first, highlight it in the saved list and tap **EDIT**, then **SEL** within three seconds. HOME cancels. Pairing and removal require STOP.

A2DP uses SBC. The platform estimates a delay of around 150–300 ms, depending on the receiver. Use local audio for live playing. The FM-1 is the transmitter. This menu does not accept a phone's audio or set up Bluetooth MIDI. When VIEW is active, the mirrored LCD can show device names.

## Tune individual layers

From the mixer tap **ARP**, then **SEL**. Turn SELECT to choose the layer.
K1 selects Solfeggio, Cosmic, Hybrid or Harmonic. K2 selects one of 20
Cosmic Octave pitches. K3 shifts the layer by up to two octaves and K4
uses −5, −1, 0, +1 or +5 cents. ALGO switches between Sine and Warm.
Press SEL for motion or ARP to return to the mixer. Toggle layers there.

Hybrid adds the nearest octave of a planetary tone. Harmonic chooses
the closest third, fourth, fifth or sixth. Both oscillators share gain,
pan and modulation. For example, layer 5 in Harmonic plays 528 and
422.88 Hz. Tuned layers keep their settings in user scenes and SLP1
projects. Keys and drum tuning remain independent.

Use updated Studio Link to send a single preset or back up a complete
bank. In Studio, Presets → Import file also opens a .solbank offline
as separate U01–U32 presets. Restoring a bank to the device replaces
all 32 user slots. Back up first and confirm with SEL then SAVE in STOP.

## Play locally

These shortcuts start in the Solfeggio mixer. Press SEL on the first Home tile to reach it.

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

## Play Cosmic Octave on the keyboard

In this development build, open **Solfeggio** on Home, then press
**SEL** in the mixer to open **SOL KEYS**. Turn **K1** to choose a
scale. Press **PLAY** here for solo, or start playback in the mixer
before opening SOL KEYS to play over it. Use all 27 keys, including
the black keys. **HOME** leaves the keyboard.

| K1 scale | Layout at OCT 0 |
| --- | --- |
| SOL-9 / SOL-6 | Original nine or six steps per octave, B4 = 528 Hz |
| COS-20 | 20 ascending Cosmic Octave pitches from F3 (Sun, 126.22 Hz) to C5 (Apsides, 246.04 Hz). C♯5 starts the next octave at 252.44 Hz. |
| HYB-9 / HYB-6 | SOL-9 or SOL-6 with the closest Cosmic octave. B4 plays 528 + 544.4 Hz. |
| HAR-9 / HAR-6 | SOL-9 or SOL-6 with a harmonic partner. B4 plays 528 + 422.88 Hz. |

**OCT− / OCT+** shift by one octave. Scale and octave changes apply to
the next note. The display shows the last held note. A pair uses one
voice. PRESET selects the instrument, K2 controls its level, K3 and K4
adjust attack and release, and ALGO sets the sine level. USB MIDI notes
53–79 follow the same mapping when MIDI is enabled.

Save the scale in a **Project**. Ordinary presets and banks contain the
mixer layers only. Studio uses **Projects → Keys → Scale** for preview
and rendering. Firmware 0.4.0 and older cannot load projects using the
five new scales. Choose SOL-9 or SOL-6 before exporting to older devices.

## Optional Big Screen

**FM-1 Flasher on 0.3.5** — For a picture, choose VIEW on the FM-1, then **Devices → Touch panel → Auto** in Flasher. For remote performance choose CONTROL locally, leave Global with HOME and select **FM-1 Remote Panel**. Use both SOL-1 USB MIDI directions. The status strip shows CTRL when remote access is enabled. See the [mode table and test procedure](bench/0.3.5.md) for v1, v2 and fm1-base / FRASIL.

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

After connecting via USB MIDI, leave Live Sync off and choose **FM-1 output → Refresh status**. This sends one read-only request. Refresh after changing routes. The snapshot contains playback, output, Bluetooth and display status. Device names, addresses and pairing keys are excluded. [Studio Link guide](https://github.com/ekim-pl/solfeggio-studio/blob/main/docs/sol-1.md#check-the-fm-1-audio-output)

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

Choose Cozy Cabin on Home or press ENV twice in the mixer. Set levels on both pages with SELECT and the four knobs. Turning ALGO changes room reverb. Start with one audible source to hear the effect.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| 1 | Window rain | Roof rain | Fireplace | Solfeggio mix |
| 2 | Wind | Thunder | Vinyl | Tape |

![Cozy Cabin levels](images/cabin.png) ![Sequencer](images/timeline.png)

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

1. Select Projects on Home or press HOME then LFO in the mixer. PRESET selects project 1 or 2. SEL loads the chosen project.
2. SELECT chooses one of four variants. EDIT captures the current scene. The first four keys recall variants.
3. K1 chooses LIVE, SONG, SESSION or INFINITE. K2 sets a scene length of 1–120 seconds. SONG plays occupied variants once. INFINITE repeats. SESSION replays the event log.
4. REC in STOP begins a new recording. REC or PLAY finishes it in RAM. Press SAVE while stopped to commit the project. Confirm a replacement with a second SAVE within three seconds.
5. For a portable copy use [Studio project transfer](https://github.com/ekim-pl/solfeggio-studio/blob/main/docs/sol-1.md). Download the .slp file before changing devices.

## MIDI reference

GLOBAL K2 enables MIDI. CC 20–28 set levels and 29–37 set drift. Program Change 0–31 selects user scenes and 32–63 selects factory scenes when no edits or transfers block a change. Notes 53–79 play SOL KEYS during playback. K4 chooses clock input or output. The clock synchronizes tempo at 24 pulses per quarter note. Start and stop playback locally.

## Composer 0.5.0

Stop playback and hold HOME. Select **COMPOSER** below Settings and press **SEL**. This switches the current project in RAM to Composer, replacing the Live evolution and elapsed-time fields with mute and solo flags. Save a copy first to retain the old project mode. Composer starts from step one on each PLAY. Cabin, scene arrangement, the session recorder and weather automation are inactive.

- **SELECT** selects tracks 1–9 (tones), 10–15 (drums) or KY (live keys). **EDIT** enables or disables a tone. Use **OCT−** to mute even the last tone. **OCT+** toggles solo. Multiple solos play together and mute takes priority.
- **ENV** adds a 16-step starter beat to empty lanes. **SEQ** opens the drum sequencer. PRESET selects a lane, keys 1–16 toggle steps and OCT− / OCT+ change pages. Each percussion lane has its own length and timing.
- **PLAY** starts or stops the full mix. Play the keyboard directly from Composer or use **ARP** for tunings. **SEL** opens the selected instrument, **FX** its rack. **HOME** returns to the mix. HOME on the mix stops and exits.
- **ALGO** sets tempo. **K1** controls level. **K2** controls tone pan, drum decay or the independent keyboard sine layer. **K3** sets beat intensity. **PRESET** selects keyboard timbre.
- **K4** selects P1 or P2. Stop and press **SAVE**. Confirm replacement with SAVE if prompted. Recall from **Projects** with PRESET, SEL, then PLAY. Studio 0.5.0 can exchange the same SLP1 file. A project stores settings and drum steps, not live keystrokes. Older firmware cannot load Composer files.

## Composer 0.5.3

**0.5.1 · Tone sequencers.** Select any tone in Composer and press SEQ. Enable the tone first with EDIT. The first step you enter starts sequencing. Keys 1–16 toggle steps, OCT− / OCT+ change pages and SELECT moves the cursor. SEL toggles the current step. K1 sets length (1–64), K2 steps per beat, K3 direction and K4 relative level. ENV changes gate duration and EDIT switches between sequencing and a continuous tone. PRESET selects another tone. HOME returns to Composer. Select a drum before pressing SEQ for the existing drum editor.

**0.5.2 · Keyboard loops.** On track KY, SEQ opens the note grid. K1 sets length and K2 sets recording quantization (1/16, 1/8, 1/4). SELECT chooses a step and the keyboard toggles notes in that chord. Adjacent held notes are tied. SEL clears the step, ENV clears the loop and EDIT undoes the last note edit or recording pass. From the main Composer screen, REC starts playback and overdub. Play and release the notes, then press REC again to finish. PLAY also ends a take. Use manual pattern mode for recording. The loop and live keyboard share four voices. If FX RACK shows **2 KEYS**, the two most recent live notes have priority. Spare voices play the lowest remaining notes of the recorded chord. The original loop stays intact.

**0.5.3 · Arrangement.** LFO opens the arrangement. PRESET selects the pattern to edit, A through D. With zero parts it launches at the next bar while playing. EDIT toggles the mixer's selected track for that pattern. Each pattern has its own tones, note loop and drum triggers. A drum follows the base rhythm until edited. Drum settings, mixer and timbres are shared. Stop to edit the chain. SELECT picks a part, K1 sets the number of parts (0–16), K2 assigns the pattern, K3 sets bars (1–16) and K4 chooses once or loop. SEL assigns the selected pattern and extends the chain as needed. HOME returns to Composer. Save in STOP. Back up legacy projects before conversion. Takes longer than 512 events retain the original mixer without score editing.

## Playing all six drums in 0.6.0

For a four-note solo with all nine tones, start with the [Nine Six backing project](../site/banks/Nine-Six-120.slp). In Studio choose **SOL-1 → Projects · SLP1 → Open Nine Six**. Back up the current project before sending it to the FM-1. In COMPOSER press PLAY and play over the repeating A/B beat. The keyboard track is free for live playing. Recording a loop shares the same four voices.

For the most headroom use Drone with fixed pans, no drift and empty insert racks. Motion and layered timbres use the general mixer. Watch FX RACK for **2 KEYS** when adding effects. After a long bypass, delay and reverb restart without their old tails. See the [measured limits](validation.md#full-load-on-the-physical-fm-1).
