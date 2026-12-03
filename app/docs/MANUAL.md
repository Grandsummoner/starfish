# STARFISH Manual

STARFISH turns the M-VAVE FM-1 into an 8-voice VA synth + 8-track EDM drum sequencer with 288 built-in presets across Banks A-I and 128 flash user slots in Bank X.

![STARFISH OLED](img/screen.png "STARFISH OLED")

## Navigation & Panel Map

- **SELECT**: Browse presets `0–31` inside the active bank (or `000–127` in Bank X); select drum voice (`BD..RS`) in `SEQ`.
- **PRESET**: Switch Banks `A` through `I` and `X` on Home; cycle the 12 EDM Drum Kits (`EDM BIG ROOM` .. `DNB / BREAK`) in `SEQ`.
- **ALGO**: Cycle synth oscillator engine (`HYPERSAW`, `SAW`, `PULSE`, `WAVETABLE`, `SYNC`, `TRIANGLE`) on synth pages; select Drum Bus (`6 modes`) in `SEQ`.
- **FX**: Cycle `FX 1/3` (Shimmer / Cloud / Delay / Reverb), `FX 2/3` (Delay Mix / Delay Feedback / 5 Space Eras `PLATE/HALL/COSMOS/ARENA/FREEZE` / Saturation), and `FX 3/3` (Trance Gate).
- **K1 - K4**: Direct tactile control of the 4 shown parameters on any page.
- **OCT- / OCT+**: Shift keyboard octave `-2 .. +2` (or Confirm/Discard when prompted for an `UNSAVED RANDOM` patch); press `OCT- + OCT+` together for the **About App** page.
- **ARP**: Short press opens `ARP 1/3–3/3` (`ARP SETUP`, `ARP GROOVE`, `PROGRESSIONS`); hold `0.42 s` to toggle ARP + Latch (or Progressions on `ARP 3/3`). `ARP` and `PROGRESSIONS` are mutually exclusive.
- **SEQ**: Opens `SEQ 1/4–4/4` (`DRUM VOX`, `EUCLID & GRV`, `DRUM LOOP`, `SIDECHAIN`). Top black keys `0–7` select drum voices (`BD..RS`); bottom 16 white keys toggle steps `1–16`; extreme top-right black key toggles Mute (hold `0.6 s` to Clear).
- **GLO**: Cycles Scale/Root/Chord/Tempo (`1/4`), Theme/Voice/Poly/AT (`2/4`), Randomizer (`3/4`), and MIDI & BT I/O (`4/4`). Hold `GLO + HOME` to scan Bluetooth MIDI devices.
- **SAVE**: Press once to save to Bank X (hold `1.5 s` to Reset); press `HOME + SAVE` once (`MEMORISED`) and again (`RECALLED`) for quick live snap-back while preserving latched ARP. Hold `HOME + Black Keys 1–4` for live `SYNTH / ARP / PROG / DRUMS` mutes.
- **REC**: Opens the **REC LOOPER** (`REC BARS`, `REC SYNC`, `COUNT-IN`, `METRO`) and starts recording; press `REC` again to stop, or hold `1.5 s` to clear loops.
- **USB Screen Mirroring**: Built with `mirror = true` + `APP_REDRAW` (`fm1-mirror` / `fm1-base` USB-MIDI screen & LED mirror protocol) and `audio_aside` / `audio_ahead` DMA buffering for spike-free playback while mirroring.
