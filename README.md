# CHROMA — Hybrid Web Synthesizer

A zero-dependency, single-file browser synthesizer inspired by modern hybrid wavetable synths. Powered by a custom stereo **AudioWorklet** DSP engine with selectable **2× / 4× FIR oversampling**.

![CHROMA preview](og.png)

🎹 **Live demo:** https://thechurchofzacidriver.github.io/Hybrid-Web-Synthesizer/

> Drop `index.html` into any GitHub Pages repository and it runs immediately over HTTPS—no build step, no bundler, no external libraries.

## Features

- **Dual Hybrid Engines + Utility**
  - **Engine A (FM):** 6-operator phase modulation with 12 algorithms, operator feedback, envelopes, and per-engine pan.
  - **Engine B:** Switchable **Modal** (8-partial physical resonator with draggable partial bars), **Wavetable** (band-limited mipmapped dual banks, morph, wavefold & stereo width), and **Virtual Analog** (PolyBLEP oscillators, PWM, hard sync, sub & stereo width).
  - **Utility Engine:** White/pink noise + sub oscillator with independent pan and filter routing.
  - **Key Modes:** Layer or Split keyboard routing.
- **Dual Filters & Live Visualizer**
  - `SVF`, `LADDER`, `SEM`, and `MS20` models with drive, resonance, dedicated ADSR envelopes, parallel/serial routing, and a real-time overlaid frequency-response curve.
- **Deep Modulation System**
  - 4 Macros, 3 LFOs (free/sync/retrig), 3 drawable **Function Generators** (ENV/LFO modes with live DSP playhead), **tempo-synced Random S&H**, click-source-to-destination quick assign, live slider modulation dots, and a 16-slot modulation matrix with curve shaping.
  - Routable **FX targets** (`FX DIST`, `FX DELAY`, `FX REVERB`).
- **Polyrhythmic 32-Step Sequencer & Arpeggiator**
  - Pitch, Gate, Velocity, Tie, Probability, Ratchet, Swing, and Scale Lock.
  - 3 modulation lanes with **independent step lengths** (`1–32` or `ALL`).
- **Drum Kit (Roast Edition)**
  - A 5-voice synthesized drum machine with a 16-step pattern grid, its own volume and a `🎲 BEAT` randomizer; it has a dedicated `DRUMS` tab.
- **Stereo FX Chain**
  - Distortion (`TANH` / `FOLD` / `BIT`), Stereo Chorus, 4-stage Phaser, damped Ping-Pong Tape Delay with wow, and Convolution Reverb (post-FX master volume + ceiling limiter).
- **Expression, Presets & Recording**
  - 23 factory presets with tag filtering and live search, JSON patch import/export (with v1–v7 migration), `localStorage` user bank, **undo / redo** (`Ctrl+Z`), a **SHARE** button that copies a link to your current patch, live **WebM/M4A** take recorder, **Web MIDI**, **MPE**, and vertical-drag poly aftertouch on the on-screen keyboard.
- **Tabbed Pigments-Inspired Layout**
  - High-contrast `SYNTH` / `MOD` / `SEQ` / `DRUMS` / `FX` / `ALL` workspace tabs with live waveform and filter previews.

## Keyboard Shortcuts

| Key | Action |
|---|---|
| `A W S E D F T G Y H U J K` | Play notes |
| `Shift` + key | Accent velocity |
| `Z` / `X` | Octave down / up |
| `Space` | Sequencer play / stop |
| `1` – `5` | Switch tabs (`SYNTH`, `MOD`, `SEQ`, `DRUMS`, `FX`) |
| `Ctrl` + `Z` | Undo (redo is also on the toolbar) |
| `Esc` | Cancel quick-assign mode |

## MIDI & MPE

- **CC1:** Mod Wheel
- **CC64:** Sustain Pedal
- **CC74:** Slide (per-channel in MPE mode)
- **Pitch Bend:** Global or per-note in MPE mode
- **Poly / Channel Aftertouch:** Routable via `AT` in the matrix

## Deploy on GitHub Pages

1. Create a new GitHub repository and upload `index.html` and `README.md` to the root.
2. Go to **Settings → Pages**.
3. Under **Build and deployment**, set **Source** to `Deploy from a branch`, choose `main` and `/ (root)`, then click **Save**.
4. Open the generated HTTPS URL (required by browsers for `AudioWorklet` and `Web MIDI`).

## Browser Notes

- Uses `AudioContext({ latencyHint: "playback" })` for smooth, crackle-free playback in desktop browsers and over Bluetooth audio.
- Start with **2×** oversampling on mobile/older devices; switch to **4× HQ** on faster desktops.
- On **iOS Safari**, make sure hardware Silent Mode is off and tap **START AUDIO** to unlock audio.


---

## DAW plugin status / وضعیت پلاگین DAW

- **Pre-release (alpha):** the VST3 / Standalone build comes from the C++ audio engine in `Source/` (FM, Modal, Wavetable, Analog, SVF filter, Tape Delay, `.scl` tuning). The web UI inside the plugin is **not yet wired** to that engine, and web-only features (Song Mode, Stem Render, drum kit, reverb/chorus, sequencer, MIDI Learn, wavetable editor) are **not in the plugin yet**. The web app is the complete version.
- نسخهٔ DAW هنوز آلفاست: موتور صدای C++ جداست و رابط وب به آن وصل نشده؛ نسخهٔ کامل فعلاً همان وب است.
- **Windows:** copy `CHROMA Hybrid Synth.vst3` to `C:\Program Files\Common Files\VST3\`, then rescan in your DAW.
- **macOS (unsigned build):** copy to `/Library/Audio/Plug-Ins/VST3/`, then once run `xattr -cr "/Library/Audio/Plug-Ins/VST3/CHROMA Hybrid Synth.vst3"` (or right-click → Open) to clear Gatekeeper quarantine. macOS/Linux builds are untested.

## License / مجوز

- Web app (`index.html` etc.): **PolyForm Noncommercial 1.0.0** — free for noncommercial use; commercial use needs a separate license.
- Plugin (`Source/`, `CMakeLists.txt`, `web/`): **AGPL-3.0-or-later** (required by JUCE 8's open-source terms).
- See [`LICENSE`](LICENSE) and [`LICENSES/`](LICENSES/).
