# PW.11 - development report (29 December 2026)

Brief: docs/tasks/PW11_CONTINUOUS_DEVELOPMENT_2026-12-29.md. Branch `pw/pw11` (PW.10 with the Twisted Drum Lab). Review and delivery: docs/tasks/PW11_REVIEW_AND_DELIVERY_2026-12-29.md. Walkthrough: PW11_OWNER_CHECKLIST.md.

## 1. In `pw/pw11`
| What | Where to look | State |
|---|---|---|
| **Twisted Drum Lab** (item 34), the approved POLAR design: 16 lanes, 8 patterns, one tracker track; samples from the browser, Finder or an instrument; kit and pattern files; export to separate tracks or one track; bounce, WAV, stems; undo, saved with the song | `DrumLab.*`, `DrumLabOps.*`, `ui/DrumLabPage.*` | Complete on Linux |
| Every lane knob (SOUND, LOOP, EQ, EFFECTS) under the song's own modulation and automation | `DrumLabSynth::setParameter`, `MixerEngine::OuterMoves` | Complete on Linux |
| AU / VST3 effects on a lane, held for renders; five learned dials each, modulated and automated | `PaulaProcessor::lanePlugins`, `drumLaneDial`, `PluginParamList::setLane` | Complete on Linux |
| NEW-104: the animated logo between passages is drawn as the still one | `LogoMark::paint` | The Mac to confirm |
| PR-AUD-001 ranks 3-5: no sample copied or freed inside the audio lock by GET SAMPLE, CHOPPAGE, MIDI OUT, STRETCH off | `loadClearingSettings` and the four callers | Done; the shared lock itself is unchanged |

No second modulation system, timing clock or interface was added: a lane's knobs are the lab instrument's own parameters, and the plug-in dials are the panel every plug-in's page has.

**The review's corrections (docs/tasks/PW11_REVIEW_AND_DELIVERY_2026-12-29.md s1)**
| Finding | Now | Check |
|---|---|---|
| A lab whose kit isn't in the file | Refused, naming the instrument | `engine.drumlabfile` 2: a file written without the chunk; a planted whole one opens |
| A lab inside a lab | Refused before any of the inner one is read, in songs and kit files | the same |
| "Nearly the same" on one track | Never written, agreed to or not; AGREE is not offered there. Also refused: a command that would reach the next drum, a TABLE or pitch modulation (its length can't be told), envelopes on the lab's knobs, a LAYER or modulator following the track, the next note cutting the last drum | `engine.drumlabfile` 4: 44 commands x 5 values; what is written is the live lab's sound to 0.00001 |
| Tracks and numbers that only look empty | Left alone: fader, EQ, insert, send, group, name, pan, duck, AUTO knob, envelope, route, layer; numbers used by leftover notes, TABLEs, envelopes, modulators. Old notes past a block's end or on a hidden track stop the export | `engine.drumlabfile` 5 |
| A lane's VOLUME at 0 | Raised to the level asked for and back to silence without a step; ordinary instruments' code path unchanged | `engine.drumlab` 7; 300 songs the same as PW.10 |

**Limits.** A plug-in parameter has to be on one of the five dials to be modulated. A song with a Drum Lab needs this version (level 45; the older file is kept beside it).

## 2. NEW-102 and NEW-103: approved, in `pw/pw11`
A late note before an early one plays, and a delayed note takes its Cxx: right in new songs. A saved song that has such notes keeps its old sound until its owner turns the correction on (right-click SONG; one undo step). A hosted synth is given the velocity, a built-in one is quieter (`engine.notetiming` 12 / 12). The Drum Lab is on the corrected timing from the start, so the migration question of the first report is gone. DLAB and NTIM together: with and without a lab, corrected and legacy, with and without such notes - each comes back as saved, byte for byte, and plays the same.

## 3. Research: `pw/pw10-modtiming-study` (off, not in any build)
Exact modulation is the same at every buffer size made of whole 32-sample steps for volume, sends, built-in effects and now a mixer EQ. Uneven buffers still differ for FILTER (0.05) and EQ (0.11 sine, 0.65 square). Not covered yet: pan, group and return levels, instrument shapes, synth parameters, automation.

## 4. Checks (Linux)
- Whole interface test 2375 / 2375 (`c8f1c77`). After it one change to how the export finds used numbers, and the version label (`ed3636e`): the Drum Lab, note timing, logo and instrument sections again 4 / 4, and at the Mac's small display heights (681, 743) 4 / 4 on `c8f1c77`.
- On `ed3636e`: ctest 33 / 33 (heritage 152 / 152); engine suites with Clang / FMA 24 / 24; ASan / UBSan on the Drum Lab's engine tests 7 / 7, nothing found. 300 random songs on the old timing play exactly as in PW.10 (engine as in `c8f1c77`).
- The changed app and test sources compile with Clang (Apple's compiler refuses some things GCC takes).

## 5. The studio build
Run 52502560001, `integration/pw9-mac` `7584661`, source `pw/pw11` `ed3636e`: **delivered 29 Dec 2026**, first run, no retry. Version 1.01.0-beta.3.1-pw.11, Apple Silicon. DMG 41,354,816 bytes, SHA-256 `b685fdca8696acf29931bc8d6a1f4ec1a08df39d9caa3a6e41c52cbb620798ed`, https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/52502560001/artifacts/18138771433

On the Mac: compiled; project files, robustness and the Drum Lab's files 3 / 3; the signed project test passed; the sections `drumLab`, `pw11NoteTiming`, `pw10Logo` (**NEW-104 confirmed there**) and `pw10Instruments` 4 / 4; engine tests of the Drum Lab and the note timing 2 / 2; signature, disk image and start-up from the disk image passed. **Not run on a Mac:** the whole interface test and the other engine suites. A studio beta, not a validated release. Waits for the owner's studio test. PW.10 kept as the fallback.
