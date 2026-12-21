# CHROMA Plugin — Pre-Push & FL Studio Testing Checklist

## 1. Local / Pre-Push Verification Commands
```bash
python3 scripts/gen_params.py
python3 scripts/test_params_parity.py
node scripts/test_bridge_smoke.js
```

## 2. Automated CI Checks (on `git push`)
- **`verify-params` job**: confirms `Source/GeneratedParams.h`, `web/index.html`, and `index.html` match `params.json` and runs `test_params_parity.py` + `test_bridge_smoke.js`.
- **`build` matrix** (`windows-latest`, `macos-latest`, `ubuntu-latest`): builds VST3 / AU / Standalone, runs `pluginval --strictness-level 5`, and runs `ChromaRenderTest` + `scripts/test_audio_parity.py` on Linux.

## 3. Manual FL Studio / Windows Verification
1. Copy `CHROMA Hybrid Synth.vst3` into `C:\Program Files\Common Files\VST3\`.
2. In FL Studio: **Options → Manage plugins → Find installed plugins**.
3. Open **CHROMA Hybrid Synth** and verify:
   - Status badge reads `PLUGIN · C++ DSP` and `SHARE`, `STEMS`, and `MIDI LEARN & OUT` are hidden.
   - Playing MIDI notes (and the on-screen keyboard) produces sound through the FL Studio mixer.
   - Moving `cutoff`, `reso`, `chorusOn`/`chorusMix`, `reverbOn`/`reverbMix`, `glide`, and `LFO 1` routes updates the sound and automates cleanly in FL Studio.
   - Drawing automation for `cutoff` in FL Studio moves the UI slider in real time (bidirectional sync).
   - Drum pads / sequencer trigger the C++ drum kit; **MIDI Channel 10** notes `36` (Kick), `38` (Snare), `39` (Clap), `42` (Closed Hat), `46` (Open Hat) also trigger drums directly.
   - Saving and reopening an `.flp` project restores all 47 parameters cleanly.

## 4. Adding a New Parameter (Single Source of Truth)
1. Add the entry to `params.json`.
2. Run `python3 scripts/gen_params.py`.
3. Read it in `Source/PluginProcessor.cpp` via `apvts.getRawParameterValue("<id>")`.
4. Run `python3 scripts/test_params_parity.py && node scripts/test_bridge_smoke.js`.
