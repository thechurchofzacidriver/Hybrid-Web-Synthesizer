# CHROMA — Hybrid Web Synthesizer

[![Windows and Linux plugin CI](https://github.com/thechurchofzacidriver/Hybrid-Web-Synthesizer/actions/workflows/build-vst3.yml/badge.svg?branch=main)](https://github.com/thechurchofzacidriver/Hybrid-Web-Synthesizer/actions/workflows/build-vst3.yml)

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

- **v4 (experimental):** the web UI is wired to the C++ engine through a shared `params.json` (47 parameters), so the plugin's sound comes from the C++ engine and goes through the DAW mixer. CI builds and validates (pluginval) on Windows and Linux. It has **not yet been verified inside a DAW** — see [`TESTING_CHECKLIST.md`](TESTING_CHECKLIST.md). The web app is still the reference version.
- نسخهٔ DAW آزمایشی است: رابط وب به موتور C++ وصل شده، ولی هنوز داخل DAW به‌طور کامل آزموده نشده است.
- **VST3 / Standalone:** CI builds Windows and Linux packages; tagged `v*` releases publish platform ZIPs on GitHub Releases.
- **Windows:** copy `CHROMA Hybrid Synth.vst3` to `C:\Program Files\Common Files\VST3\`, then rescan in your DAW.
- **User guide / راهنمای کاربر:** [in-app guide](guide.html) · [فارسی](docs/USER_GUIDE.fa.md) · [English](docs/USER_GUIDE.en.md)

### Latest release

[GitHub Release v0.1.0](https://github.com/thechurchofzacidriver/Hybrid-Web-Synthesizer/releases/tag/v0.1.0) includes:

- [Windows VST3 ZIP](https://github.com/thechurchofzacidriver/Hybrid-Web-Synthesizer/releases/download/v0.1.0/Hybrid-Web-Synthesizer-VST3-Windows.zip)
- [Linux VST3 ZIP](https://github.com/thechurchofzacidriver/Hybrid-Web-Synthesizer/releases/download/v0.1.0/Hybrid-Web-Synthesizer-VST3-Linux.zip)

### Release process

1. Create a new version tag (for example, `v0.1.1`) on the commit to release.
2. Push the tag with `git push origin v0.1.1`.
3. The `.github/workflows/release.yml` workflow runs on `v*` tags, builds the Windows and Linux packages, and publishes the ZIPs as a GitHub Release.

## License / مجوز

- Web app (`index.html` etc.): **PolyForm Noncommercial 1.0.0** — free for noncommercial use; commercial use needs a separate license.
- Plugin (`Source/`, `CMakeLists.txt`, `web/`): **AGPL-3.0-or-later** (required by JUCE 8's open-source terms).
- See [`LICENSE`](LICENSE) and [`LICENSES/`](LICENSES/).
