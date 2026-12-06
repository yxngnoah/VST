# Kerbline: Tone Shaping preview

This preview extends the record-sleeve editor and Talk build. It has the same plugin identity and installs as Kerbline; keep the earlier installed bundle backed up before replacing it.

- **Tone Map:** left/right moves Edge; up/down moves Talk. It controls parameters, not samples. The knobs, pad and host automation refer to the same settings. Vowel and Ripper respond to both axes, Reese to Edge, and Classic to neither.
- **Factory browser:** choose a family to narrow the list, then choose a sound or use the previous/next controls. The filter does not itself change the sound. There are 20 factory sounds; the original 12 are retained. Open and Save still handle your own local patches.
- **Drive:** a parallel band-limited saturation layer. It adds harmonic products above the fundamental and attenuates the existing upper layer at high settings to keep headroom. This is separate from Grit, which alters the original alternate voice's harmonic weighting. Drive is zero for old projects and presets.
- **Compatibility:** with Drive at zero, the new engine matched the preceding Talk build bit for bit over 786,432 stereo channel samples, covering all four voices at 44.1, 48 and 96 kHz. The engine regression also tests sub isolation, presence of new upper harmonics, and output headroom.

## Quick check in FL Studio

1. Start from Gutter Bark. Hold a low note and drag the Tone Map left/right and up/down. Edge and Talk should move with the pointer; turn either knob and the marker should follow. The up/down effect is easiest to hear across separate fresh notes versus a note held for a beat.
2. Change the factory category. The list should narrow without replacing the current sound. Use the arrows, then select a sound directly. Open and Save should still work.
3. Compare Drive at zero and full on the same held note with a kick. Listen for added grit up top, not a louder sub. Save the project, reopen it, and check that Edge, Talk and Drive come back. Clicking the graph should not take Space away from FL Studio.
