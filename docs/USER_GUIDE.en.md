# CHROMA User Guide (short)

A nicer in-app version is behind the GUIDE button (`guide.html`). Full guide in Persian: [USER_GUIDE.fa.md](USER_GUIDE.fa.md).

- **Start:** press POWER, play with keys `A W S E D F T G Y H U J K` (`Z`/`X` octave, `Space` sequencer). Tabs: `1` SYNTH, `2` MOD, `3` SEQ, `4` DRUMS, `5` FX.
- **Sound design:** Engine A is 6-op FM with 12 algorithms. Engine B is Modal, Wavetable (draw or import a WAV, morph and wavefold) or Analog. Two filters (SVF/Ladder/SEM/MS20), mod matrix, LFOs, macros, FX chain. `🎲 RAND` for a quick start, `SNAP A` / `SNAP B` + the MORPH slider to blend two sounds.
- **Eastern modes and microtonal tuning:** use the **TUNING · MAQAM** panel (bottom of tabs 1, 2 and 3) or click the TUNING chip in the header. Presets include Dastgah Shur, Maqam Rast, Dastgah Segah (approximate), 24-TET, Just, Pythagorean. Set ROOT and A4. In non-12 tunings every consecutive key is one scale degree. Import any Scala `.scl` file for other maqams/dastgahs. The KEY SCALE menu is western-only.
- **Beats:** DRUM KIT (5 voices, 16 steps, `🎲 BEAT`), sequencer with velocity, gate, probability, ratchet, tie and 3 mod lanes, arpeggiator, Song Mode (save P1–P4 slots, `+ CHAIN`, `SONG: ON`).
- **Export:** `REC` (webm/m4a), `RENDER WAV` (16-bit stereo, 1–8 bars), `RENDER STEMS (3×)` (web only), `EXPORT .MID`, patch `EXPORT` (JSON).
- **Plugin:** audio comes from the C++ engine and goes through the DAW mixer; SHARE, stems, MIDI Learn and WebMIDI are hidden in the plugin. The plugin is experimental; see `TESTING_CHECKLIST.md`.
