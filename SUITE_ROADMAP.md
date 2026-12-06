# EDM Plugin Suite Roadmap

This repository is the home of an FL Studio-first suite of EDM instruments and effects. Kerbline is the first product, not the name or scope of the suite. WAVE remains a separate project.

## Product direction

Build small tools around musical outcomes: make a bassline move, make room for the kick, build toward a drop. Default settings and presets should get users an audible result without knowing studio terminology. Keep deliberate choices editable and explain what's happening visually. Use original graphics and aim for a polished, interactive interface that feels at home in FL Studio without copying Image-Line branding.

## Now: turn Kerbline into an instrument worth reaching for

**Status: working prototype, not close to feature-complete.** v0.1 passed automated checks and live FL Studio playback, including Bite over the sub, glide, clean release, and save/reopen. The [v0.2 Motion branch](https://github.com/yxngnoah/VST/tree/v02-motion) adds an eighth-note pulse to the upper harmonics. Automated and legacy-state tests passed; Motion at zero matched v0.1 bit for bit in the tested renders. In FL Studio the rhythm was audible, but full depth still felt too subtle. The current generic editor is temporary.

1. **Sound first.** Prototype a tempo-synced filter sweep on the upper layer with the sub kept separate. Compare it with the current amplitude pulse on a held low note and then in a 132 BPM garage loop with drums, at matched output levels. Try zero, half, and full depth. Keep a useful range of movement rather than simply making the sound louder or adding effects indiscriminately.
2. **Make three genuinely different starting sounds.** A clean sub that fits under a kick, a punchy garage pluck with clear articulation, and a rolling bass with obvious tempo-locked movement. Let listening tests determine which controls are worth exposing.
3. **Give it a purpose-built editor.** Group tone, movement, and note feel; use original visual styling; show the motion shape and sub/upper-layer split without turning the UI into a dashboard. Provide readable labels, value readouts, and usable preset selection. Modulation feedback should help the user hear what a control does. Keep ordinary transport shortcuts working after a knob is clicked. In the current FL Studio wrapper, turning off **Allow the plugin to handle keystrokes before the host does** restored Space transport.
4. **Exit check before expanding the suite.** Build a bassline from each starting sound in FL Studio. Verify clean note overlap, release, and tempo changes; stable low end; no jumps when automating controls; Space playback from a focused knob; and state recall after save/reopen. Keep old projects sounding the same at neutral settings. Automated verification is necessary but does not replace listening.

## Later: independent plugins, not features piled into Kerbline

| Tool | Job to be done | First practical test |
| --- | --- | --- |
| Kick/bass ducker | Make room for the kick in an 808 or bass track without copying automation clips. Route a real kick once and expose depth, hold, and recovery. | In a kick-and-808 loop, handle offbeat and double hits without losing the 808's weight. |
| Transition builder | Make a two-, four-, or eight-bar rise, sweep, or drum buildup leading to a user-defined drop. Provide editable presets by musical job. | Place one build in the Playlist and check that it lands exactly where marked, including after moving or looping it. |
| Drum and oscillator tools | Add only when a specific production job isn't covered well by Kerbline or the DAW. | Demonstrate a repeatable task they make faster or a sound they make easier to reach. |
| Specialty EQ | Consider a focused frequency-space tool, such as conditional ducking in one band. Don't clone FL Studio's parametric EQ. | Show a track-level problem that the dedicated workflow solves faster than stock tools. |

Host tempo and playback position are useful inputs. A normal plugin should not assume it can inspect arbitrary Playlist clips, detect a drop automatically, or hear a kick that has not been routed to it. Use host sync plus explicit sidechain, MIDI, or automation as appropriate, and show when no trigger is connected.

## Repository layout

Keep the working build and plugin identity intact while Kerbline is the only target. When a second plugin actually enters development, consider a small layout migration in its own commit: one folder per plugin under `plugins/`, a top-level build entry point, and shared code/assets only once two products need them. Before and after the move, build the Kerbline VST3 and run tests at the same settings. Verify FL Studio still loads existing projects; retain plugin and parameter IDs. Do not mix a folder move with sound changes.
