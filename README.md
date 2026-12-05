# STARFISH for M-VAVE FM-1

**8-Voice Virtual Analog & Hypersaw Synthesizer · Dual Multimode Filters · 4-Icon FX Rack · 12-Kit EDM Drum Sequencer · 288 Curated Presets + 128 Bank X Flash Slots**

STARFISH turns the **M-VAVE FM-1** into a complete portable groovebox built on [`fm1-base`](https://github.com/charlesvestal/fm1-base) and [`felucca-bsp`](https://github.com/hugelton/felucca-bsp).

---

## Web Installer & User Guide (GitHub Pages)

> **Primary README link:** [`https://grandsummoner.github.io/starfish/`](https://grandsummoner.github.io/starfish/) (`index.html` — Web MIDI Firmware Installer)

- **[`index.html`](https://grandsummoner.github.io/starfish/)** (and `web-installer/index.html`) — **Web MIDI Firmware Installer** *(Main Landing Page)*. Open in Chrome or Edge to install `starfish.fwsc` directly over USB-MIDI, restore M-VAVE stock firmware, or read device crash reports.
- **[`guide.html`](https://grandsummoner.github.io/starfish/guide.html)** — **Interactive HTML User Guide**. Explore all hardware buttons and live 240×240 OLED visualizations (including the 4-box FX icons), test the 27-key drum sequencer layout, search all **288 ROM presets**, and review USB/Bluetooth MIDI routing.
- **[`emulator.html`](https://grandsummoner.github.io/starfish/emulator.html)** — **Standalone Emulator + Unified Tabs**. Complete single-file synthesizer simulator with **Guide**, **Install**, and **Emulator** tabs plus external MIDI keyboard support (Notes, Velocity, Pitch Bend, Mod Wheel, Aftertouch, Sustain Pedal). Works online on GitHub Pages or opened locally from disk.

All three pages share the **Guide | Install | Emulator** pill switcher. With **Settings → Pages → Source: GitHub Actions** enabled, `.github/workflows/release.yml` automatically compiles `starfish.fwsc` and publishes `index.html`, `guide.html`, and `emulator.html` together.

---

## Synth, Effects & Sequencer Architecture

### Sound Engine (`app/dsp.c`, `app/presets.h`, `app/presets_rom.h`)
- **Dual Oscillators (8 Voices):** `HYPERSAW`, `SAW`, `PULSE`, `TRIANGLE`, `HARD SYNC`, and `WAVETABLE`, plus Sub-Oscillator (`SQUARE/SINE/SAWTOOTH`), Noise, Ring Modulation, FM cross-mod, and up to 5-voice Unison spread.
- **Dual Resonant Filters:** `LP`, `BP`, `HP`, `NOTCH` arranged in **Serial**, **Parallel**, or **Split** routing with real-time OLED frequency-response plotting.
- **Per-Patch Stage (`HOME 2/3`):** Auto-saved `PATCH GAIN` (`-12..+12 dB`), pivoting `TILT EQ` (`-7..+7`), Mid/Side `M/S WIDTH` (`0..200%`), and transient `PUNCH` (`0..100%`).
- **4-Icon FX Rack (`FX 1/3`, `FX 2/3` & `FX 3/3`):** Horizontal row of 4 calm animated OLED boxes for post-gate **+12st Octave Shimmer (`SHM`)**, diffuse stereo **Cloud (`CLD`)**, BPM-synced **Stereo Delay**, **5 Space Eras** (`PLATE`, `HALL`, `COSMOS`, `ARENA`, `FREEZE`), **Reverb** (with ~255–260 Hz wet-return high-pass filtering to keep sub-bass clean), and **Analog Saturation** (`SOFT / TUBE / HARD / OFF`), plus an EDM-style **Trance Gate (`FX 3/3`)** with 12 preset gate patterns, Rate, Depth, and Smoothness.
- **Dual ADSR Envelopes, LFOs & Aftertouch:** Dedicated Amp + Filter ADSR curves with live trigger tracer, 2 independent LFOs (`CUT1`, `CUT2`, `RESO`, `PITCH`, `PAN`, `SPREAD`, `AMP`, `SHIMMER`, `CLOUD`, `DELAY`, `REVERB`, `PW/WT`, `OSC2 DET`, `FM AMT`, `RING MOD`, `DRIVE`), assignable polyphonic keybed Aftertouch (`AT DEST`: `CUTOFF`, `VIBRATO`, `RESO`, `DRIVE`, `AMP`, `OFF`), and adaptive polyphony with speaker/amp headroom protection.

### Preset Memory & Read-Only ROM Protection
- **ROM Banks `A–I` (288 Curated Presets):** Organized by role (`A` Pads, `B` Leads, `C` Bass, `D` Plucks, `E` Keys/Organs, `F` Arps, `G` Wobbles, `H` FX/Drones, `I` Starfish Originals). Factory ROM banks stay read-only when saving (`SAVE` routes edits into User `BANK X`).
- **User Flash Bank `X` (`X000–X127`):** Stores custom patches, randomized patches, and sequence edits on flash.
- **Per-Patch Stage (`HOME 2/3`):** Bank `X` `PATCH GAIN` (`-12..+12 dB`) auto-saves per user slot (ROM Banks `A–I` never write back — save edits into Bank `X`), alongside pivoting `TILT EQ` (`-7..+7`), Mid/Side `M/S WIDTH` (`0..200%`), and transient `PUNCH` (`0..100%`).

### 8-Track Drum Machine, Sequencer, Combos & Boot/About (`SEQ`, `ARP`, `HOME 3/3`)
- **STARFISH Bootup & `OCT- + OCT+` About App:** Features a **STARFISH** OLED banner across 6 boot scenes; pressing `OCT-` and `OCT+` together plays a shimmery 3-voice Hypersaw Cmaj9 bloom (`sf_dsp_start_easter_egg`) and opens the **About App** overview page.
- **12 EDM Drum Kits:** `EDM BIG ROOM`, `UPLIFT TRANCE`, `HOUSE CLASSIC`, `TECHNO DRIVING`, `FUTURE RAVE`, `PSYTRANCE`, `PROGRESSIVE`, `ACID RAVE`, `MELODIC TECH`, `DUBSTEP / BASS`, `HARDSTYLE`, and `DNB / BREAK`.
- **27-Key Touch Interface & Looper (`SEQ 1/4–4/4`, `REC`):** In `SEQ` mode, upper black keys `0–7` select drum voices (`BD..RS`), bottom 16 white keys toggle steps `1–16` across `1–4` bars, and the top-right key mutes/clears tracks. `SEQ 3/4 (DRUM LOOP)` controls drum bar view (`VIEW BAR`), independent loop length (`DRM LOOP`: `1–4 BAR / SYNC SEQ`), playback auto-follow (`BAR VIEW`: `FOLLOW / PINNED`), and turnaround fills (`AUTO FILL`: `OFF / LAST BAR / EVERY 4B / EVERY 8B`), while `SEQ 4/4 (SIDECHAIN)` provides `DUCK AMT`, `DUCK SRC` (`BD..RS`), `DUCK REL` (`60–480ms`), and `DRM BUS` (`6 modes`). Tapping `REC` in Synth mode opens **REC LOOPER** (`K1: REC BARS` `1–16 BAR`, `K2: REC SYNC` `QUANT/FREE`, `K3: COUNT-IN` `AUTO/1 BAR/OFF`, `K4: METRO` `OFF/REC/ON`), runs optional 4-beat count-in, and starts overdub recording (tap `REC` again to stop and return; hold `REC + Knob/SELECT` to adjust looper parameters from any screen; long-press `REC` to clear loops). In Synth mode, recorded notes illuminate corresponding capsule keys during playback.
- **Arpeggiator & EDM Progressions (`ARP 1/3–3/3` — Either-Or):** `ARP 1/3` & `2/3` provide BPM-synced arpeggio patterns, `LATCH` (`ARP + OCT+/-` or hold `ARP`), octave span, density, gate, and accent. `ARP 3/3 (PROGRESSIONS)` runs 16 EDM/Trance chord progression sets (`4–16` bars with dynamic section variations, 4 voicings, and `KEY TRIG / AUTO OVR / AUTO LEAD` modes) locked to Global Root, Scale, and `1–380 BPM` (`GLO 1/4`). **Mutually exclusive:** `ARP` / `ARP LATCH` and `PROGRESSIONS` cannot be used at the same time — enabling either one automatically turns the other OFF.
- **Live Mutes, Fills, Transitions & Quick Memory Recall:** Hold `HOME + Top Leftmost 4 Black Keys` (`F#3`, `G#3`, `A#3`, `C#4`) for non-destructive 1-button live mutes of `SYNTH`, `ARP`, `PROG`, and `DRUMS` (muting `ARP` leaves live synth playing open). Hold `SEQ + Black Keys 1–8` for beat-synced multi-track drum fills and `SEQ + Black Keys 9–10` for BPM-synced Noise **Riser** and **Wash** transitions. Press `HOME + SAVE` once to capture live parameters (`MEMORISED`), tweak freely, and press `HOME + SAVE` a second time to restore (`RECALLED`) while keeping latched ARP running (`SAVE` alone always opens Bank X Save).
- **Global Mix (`HOME 3/3`):** Mini-mixer with `SYNTH LVL`, `PROG LVL`, `ARP LVL`, and `DRM LVL` (sidechain `DUCK AMT` / `DUCK SRC` / `DUCK REL` live on `SEQ 4/4`).
- **Audio, Mirroring & Bluetooth I/O (`GLO 4/4` & `GLO+HOME`):** USB Audio outputs full 44.1 kHz signal independently from hardware `OUT LEVEL` (`AUTO 0dB`, `LINE -6dB`, `BOOST +3dB`), backed by double-buffered `audio_aside` + `audio_ahead` DMA commits to prevent audio clicks or chord-onset spikes. USB-MIDI **Screen & Panel Mirroring** (`mirror = true`, compatible with `fm1-mirror` / `fm1-base` mirror viewers) streams live 240×240 OLED updates and hardware/LED states in the main loop (zero audio interrupt overhead) with remote host input support. Synth, Arp & Progression Note-On/Off output to both USB MIDI and Bluetooth MIDI on the selected `SYNTH CH` (`GLO 4/4 → K1`). Hold `GLO + HOME` to open BLE MIDI device scan; toggle BT MIDI role or OFF on `GLO 4/4`.

---

## Building the `.fwsc` Package

### Option 1 — Automated GitHub Actions Build (Recommended)
1. Push this directory to a GitHub repository (`main` or `master`, or tag `git tag v1.0 && git push origin v1.0`).
2. **Build and Release** compiles `starfish.fwsc`, runs `tests/run_tests.sh`, publishes the release binary, and deploys `index.html` + `guide.html` to GitHub Pages.

### Option 2 — Local Linux / macOS Build
Clone `fm1-base` into `base/` with the JieLi `pi32v2` toolchain and AC79 SDK configured:

```bash
bash ./build.sh --release 1.0
# Output: app/build/starfish-1.0.fwsc
```

Host simulator check (uses local GCC/Clang without embedded SDK):

```bash
bash ./build.sh --host
./app/build/host/starfish_host tests/basic.txt app/build/host
```

---

## License

Licensed under **MPL-2.0** (see `LICENSE`). Built on `fm1-base` and `felucca-bsp`.
