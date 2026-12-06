# Kerbline 0.3 — playable preview

![Kerbline custom editor](docs/kerbline-v03.png)

This is the next reviewable build of the UK garage bass instrument, not a claim of a finished release. The original plugin ID, original parameter IDs, and default sound are retained. It remains a focused monophonic synth; the rest of the EDM suite and WAVE are unchanged.

## What changed

| Patch | What to try |
| --- | --- |
| **Garage Pluck** | Start here. Play short offbeat notes under a kick. Turn up Pluck, then shorten Decay to hear the bright attack fall off faster. |
| **Clean Sub** | Hold a low note under a drum loop. It starts with the octave and Bite harmonics off, so the centered sine has room to sit underneath. |
| **Rolling Bass** | Hold a note at 132 BPM. Compare Sweep at zero and full with Motion up: zero is the v0.2 volume pulse, full is the more pronounced filter sweep. The fundamental is not pulsed. |

The custom resizable editor groups tone and movement above articulation and output. Factory buttons load named starting settings; subsequent edits are yours to save with the FL project. The Motion display shows eighth-note phase and depth, not an analyzer or measured filter response. The warm markers distinguish motion from the other controls.

Sweep blends the original upper-harmonic volume pulse into a two-pole low-pass magnitude response applied to the generated harmonics above the sub fundamental. The octave is included in the new sweep, which gives it more audible reach than v0.2. Pluck adds a smoothed note-triggered decay to brightness and level. None of the new sound controls affect earlier projects at neutral settings.

## Verification and listening check

- Windows x64 Release built successfully. Both CTest suites passed, including preset loading through the editor, minimum-size rendering, legacy parameter defaults, an upper-layer modulation test, and a timed pluck-decay test.
- The original v0.2 processor saved an actual state with Motion engaged. Loading it into this build retained the original six settings and rendered the same audio bit for bit across tested sample rates.
- The build passed pluginval at strictness 8 with GUI checks skipped. Separately, the editor rendered in the processor test and the rendered preview was visually inspected. FL Studio behavior for this version, especially keyboard focus and musical feel, still needs a human check.
- **First FL Studio pass:** close the DAW, preserve the currently installed bundle outside the VST3 scan folders, and install the new bundle. Rescan previously verified plugins. At 132 BPM, play the existing demo MIDI or a garage loop; audition **Garage Pluck** first, then compare **Rolling Bass** at Sweep zero and full at a comparable loudness. Click a knob and press Space. Save and reopen and check a changed value. If Space is intercepted, verify the FL wrapper's **Allow the plugin to handle keystrokes before the host does** option is off, then retest.

## Ready for a focused review

Review the upper-layer filter's blend and the new-parameter fallback for old projects. Check for a concrete edge case in note release, hold, or tempo changes before proposing more features. Do not begin the next suite plugin based on this preview alone.
