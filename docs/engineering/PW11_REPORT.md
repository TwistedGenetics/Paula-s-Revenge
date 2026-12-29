# PW.11 - development report (29 December 2026)

Brief: docs/tasks/PW11_CONTINUOUS_DEVELOPMENT_2026-12-29.md. Branch `pw/pw11` (PW.10 with the Twisted Drum Lab). **No Mac build made; none authorised.**

## 1. In `pw/pw11`
| What | Where to look | State |
|---|---|---|
| **Twisted Drum Lab** (item 34), the approved POLAR design: 16 lanes, 8 patterns, one tracker track; samples from the browser, Finder or an instrument; kit and pattern files; export to separate tracks or one track; bounce, WAV, stems; undo, saved with the song | `DrumLab.*`, `DrumLabOps.*`, `ui/DrumLabPage.*` | Complete on Linux |
| Every lane knob (SOUND, LOOP, EQ, EFFECTS) under the song's own modulation and automation | `DrumLabSynth::setParameter`, `MixerEngine::OuterMoves` | Complete on Linux |
| AU / VST3 effects on a lane, held for renders; five learned dials each, modulated and automated | `PaulaProcessor::lanePlugins`, `drumLaneDial`, `PluginParamList::setLane` | Complete on Linux |
| NEW-104: the animated logo between passages is drawn as the still one | `LogoMark::paint` | The Mac to confirm |
| PR-AUD-001 ranks 3-5: no sample copied or freed inside the audio lock by GET SAMPLE, CHOPPAGE, MIDI OUT, STRETCH off | `loadClearingSettings` and the four callers | Done; the shared lock itself is unchanged |

No second modulation system, timing clock or interface was added: a lane's knobs are the lab instrument's own parameters, and the plug-in dials are the panel every plug-in's page has.

**Limits.** A plug-in parameter has to be on one of the five dials to be modulated. A song with a Drum Lab needs this version (level 45; the older file is kept beside it).

## 2. Kept apart for review: `pw/note-timing`
NEW-102 (a late note before an early one was lost) and NEW-103 (a delayed note ignored its Cxx). New songs play them as written. A saved song that has such notes keeps its old sound until its owner turns the correction on (right-click SONG). 300 random songs on the old timing: the same as PW.10. **Not in `pw/pw11`** until ChatGPT has reviewed it; `pw/pw11-trial` shows the two together.

## 3. Research: `pw/pw10-modtiming-study` (off, not in any build)
Exact modulation is the same at every buffer size made of whole 32-sample steps for volume, sends, built-in effects and now a mixer EQ. Uneven buffers still differ for FILTER (0.05) and EQ (0.11 sine, 0.65 square). Not covered yet: pan, group and return levels, instrument shapes, synth parameters, automation.

## 4. Checks (Linux; nothing native)
On `5ddc4b5` (all of `pw/pw11`'s code):
- whole interface test 2374 / 2374; ctest 32 / 32 (heritage 152 / 152); engine suites with Clang / FMA 23 / 23;
- 300 random songs play exactly as in PW.10.

On `pw/pw11-trial` (with the note timing correction): engine tests only - `drumlab` 6 / 6, `notetiming` 8 / 8, the 300 songs on the old timing the same. Its interface and file suites have **not** been run.

ASan / UBSan on the Drum Lab passed before the plug-in dials were added; not repeated since.

## 5. For ChatGPT's review
1. The Drum Lab's engine and its place in the player and mixer (`innerTick`, `stepRow`, `OuterMoves`, `updateSynths`).
2. `pw/note-timing`: the compatibility rule and the NTIM chunk.
3. The Drum Lab's DLAB chunk and level 45.
4. A Drum Lab's own patterns have no old-timing switch: one made before the correction goes in, with a late step then an early one (Mxx) on a lane, would play the early one as well afterwards. Putting both in the same build avoids it.

## 6. The next studio build
The Drum Lab, the logo correction, the shorter lock holds, and PW.10's studio feedback. The note timing correction joins it if the review passes it.
