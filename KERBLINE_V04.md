# Kerbline 0.4: Garage + Jump-Up preview

![Kerbline v0.4 actual editor render](docs/kerbline-v04.png)

The 0.3 build sounded functional but too similar from patch to patch. The goal of this pass is real tonal range, not more settings for the same oscillator. Kerbline still specializes in bass, with garage plucks and a jump-up drum-and-bass direction informed by Original Sin and Hedex. The private sample references suggested a short, rapidly changing upper hit and a wider sustained layer over a separate sub. No reference audio is included or used as an oscillator.

## New sound and workflow

| Voice | What it adds | Where to start |
| --- | --- | --- |
| **Classic** | The original bass, filter and pluck engine. | Garage Pluck, Clean Sub, Rolling Bass |
| **Reese** | Two detuned additive saw-type banks, with pitch-aware harmonic tapering. | Wide Reese for a held bass, Backroom Reese for darker triplet movement |
| **Vowel** | Two moving resonance peaks across the upper harmonics. | Rubber Talk for held vowels, Jump Stab for short syncopated hits, Glass Pluck for lighter playing |
| **Ripper** | A different, odd-weighted resonant bank with sharper bright peaks. | Steel Ripper for sixteenth-note character, Room Ripper for width and slower movement |

Edge moves the alternate upper voice between tonal shapes; Grit changes harmonic weighting; Width applies only to the upper voice. The sub fundamental is centered. The alternate engines are additive, not sample playback or a claim to recreate a producer's signal chain. Attack controls the note onset; Pluck and Decay still shape how the note darkens. Motion offers quarter, eighth, sixteenth, and eighth-triplet rates, locked to host tempo with a 120 BPM fallback. Classic keeps the v0.3 behavior at default settings.

The resizable editor has all ten factory sounds, a voice selector, a rate selector, and **Open patch / Save patch** for local .kerbline files. The host still saves the current settings in FL projects. Unlike an audio visualizer, the Motion trace shows the control cycle, not measured spectrum. MIDI now handles per-channel sustain, pitch bend up to two semitones, and channel-specific all-sound-off. It stays monophonic with last-note priority.

## What was verified

- Windows x64 Release built successfully. Both CTest suites passed, including distinct upper harmonics after subtracting the shared sub, stereo width and mono collapse, bounded sample output across sample rates and extreme notes, MIDI pedal/bend behavior, preset selection, host state recall, and editor drawing.
- Loaded an actual state saved by the original v0.3 processor, including its nonzero Motion, Pluck, and Sweep. v0.4 restored the original ten parameter values and matched **393,216 channel samples bit for bit** across 44.1, 48, and 96 kHz with new parameters at neutral defaults.
- The built VST3 passed headless **pluginval strictness 10**. The included screenshot is produced by the actual editor, not a mockup. FL Studio playback, the Save/Open file dialogs, perceived sound quality in a mix, and focus behavior still need the manual pass.

## Three-minute FL Studio audition

1. Keep an older bundle backed up, install the new Windows VST3 bundle, and rescan. Use the same installation path and plugin name as the earlier build.
2. At **174 BPM**, import `demo/Kerbline-JumpUp-174.mid` into Kerbline's Piano Roll (Ctrl+M). Play it with **Jump Stab** and **Steel Ripper** at matched listening levels. The first part has short hits; the second has a hold and overlap. Choose which has a better front edge and which sounds too harsh.
3. Try **Wide Reese** on the same phrase, then vary Width from zero to full. Check stereo headphones and in mono. The upper layer should change, but the sub should not wander. For garage, the original `demo/Kerbline-132.mid` and **Garage Pluck** are still there.
4. Save a preset, change one control, open the saved preset, and check that it restores. Click a knob and press Space; if intercepted, turn off **Allow the plugin to handle keystrokes before the host does** in the FL wrapper.

## One focused review for Sonnet

Review only the v0.3-to-v0.4 diff. Look at new note-off/pedal/bend handling, alternate-voice crossfades and low-end stability, and preset-file/state compatibility. Report reproducible correctness issues first; don't propose more features or treat headless validation as a listening test. Keep the next EDM suite plugin out of scope until Kerbline is useful in an actual track.
