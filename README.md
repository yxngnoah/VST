# Kerbline

Kerbline is a small monophonic UK garage bass instrument, built separately from WAVE. It uses a sine fundamental and a short harmonic accent, with last-note priority so overlapping notes slide and return to the held note. No samples or external services are used.

| Control | What it does |
| --- | --- |
| Bite | Adds upper harmonics, especially at the front of a note. |
| Sub | Shifts the mix toward the centered fundamental. |
| Release | Sets approximately how long the sound takes to decay by 52 dB after note-off. |
| Glide | Sets the glide time constant between overlapping notes; zero means instant retuning. |
| Level | Sets the output level. |

## Build on Windows

Install Visual Studio Build Tools 2022 with Desktop development with C++, a Windows SDK, and CMake 3.25+. Then, in PowerShell:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

CMake retrieves the pinned JUCE source. An offline build can pass `-DFETCHCONTENT_SOURCE_DIR_JUCE=C:/path/to/checkout`. To test just the C++ engine without JUCE, configure with `-DKERBLINE_VST3=OFF`. JUCE is a separate dependency subject to its own terms. This repo does not distribute JUCE or a plugin binary.

## Try it in FL Studio

1. With FL Studio closed, copy the entire `build/Kerbline_artefacts/Release/VST3/Kerbline.vst3` folder into the Windows VST3 directory you use (normally `C:/Program Files/Common Files/VST3`).
2. In FL Studio, open **Options → Manage plugins**, enable **Verify plugins**, and scan. Add Kerbline as an instrument; start at low monitoring volume.
3. Set 132 BPM. Import `demo/Kerbline-132.mid` in the piano roll (Ctrl+M), or use MIDI pitches 45, 48, 43, 45 for a low bass phrase. Leave a gap after the first note; overlap the second and third just slightly. With Glide up, hear the pitch slide only across the overlap. Release both and check for silence. With Bite up, hear the upper tone change; the bass should stay centered.
4. Change Bite and Sub, save the project, reopen it, and confirm both values and the sound return.

## Scope

One monophonic bass voice, dual-mono output, basic editor, no samples, effects, presets, MIDI pitch bend, or sustain pedal. Use short versus overlapping piano-roll notes to shape the groove. Latency is zero. Native FL Studio verification is separate from automated tests.

## Verification

Windows x64 Release compiled with MSVC 19.44. Both CTest suites passed. The engine tests verify pitch, last-note fallback, note release, velocity, output bounds at 44.1/48/96 kHz, and that Bite changes the third harmonic without changing the fundamental. The wrapper tests sample-offset MIDI, stereo consistency, hard stop, and saved parameter recall. The VST3 passed pluginval strictness 8 with GUI tests skipped. The FL Studio listening test above has not yet been run.

The transition regression compares the first retargeted sample to a held-note reference, checks maximum sample steps during glide and release, and confirms 32 consecutive zero samples at cutoff. Tested at three sample rates, three glide settings, four event offsets, and both extremes of Bite. The glide is observed for 900 ms (five time constants at the slowest setting), with a sample-rate-adjusted maximum-step limit. Maximum cutoff step was below 0.000001 full scale.
