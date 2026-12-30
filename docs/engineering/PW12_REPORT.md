# PW.12 - corrections and additions after the PW.11 studio test (29 December 2026)

Brief: docs/tasks/PW12_OWNER_ACCEPTANCE_AND_CORRECTIONS_2026-12-29.md. Branch `pw/pw12`. Walkthrough: PW12_OWNER_CHECKLIST.md. **Delivered as a studio beta on 29 December 2026 (s6), not a validated release.** Nothing is closed without his confirmation.

## 1. PW.11 studio result (owner, 29 Dec 2026; 1.01.0-beta.3.1-pw.11, `7584661`)
18 PASS, 2 FAIL (test 03, keyboard in the SEQUENCE list; test 18, animated logo). **Accepted by the owner:** Serum AU preset loading (PB-034); master and toolbar metering; duplicating, saving and restoring modulated instruments; instrument replacement and navigation; Drum Lab sample loading, patterns, dragging and export, lane effects and modulation; note export; bounce and stems; saving kits, patterns and projects; delayed note volume (NEW-103); micro-timing collision (NEW-102); existing projects; colour schemes; audio stability. He doesn't repeat them.

## 2. Correction register
| Brief | ID | What it was | Now | Check |
|---|---|---|---|---|
| s2 | PB-035 | The list never had arrow keys: it took them and did nothing | Up, Down, Page, Home, End pick the position, whichever block it plays; Shift highlights | `pw12Keys`: his six positions, clicks and keys through the real window, stopped / SONG / FOLLOW / BLOCK |
| s3 | PB-036 | The blue line was painted over the tooltip | The line leaves the tooltip's place out | `pw12Seen`: 16 tooltips, pixel by pixel |
| s4 | PB-037 | The keys went to the pattern, which takes none while another part has the keyboard | They play the instrument; no note written or left hanging; Cmd+C / X / V with the existing copy, question and UNDO | `pw12Keys`: a sample, a built-in synth, a real VST3 |
| s5 | PB-038 | Rings were drawn moving only while the song played | They show the engine's own value whenever it runs | `pw12Seen` |
| s6 | PF-076 | 11 places, no common one | FILE LOCATIONS: a DEFAULT FOLDER, Drum Lab kits and patterns, tables, colour schemes added; MOD export and diagnostics follow it; a folder that can't be used is named and another one opened | `pw12Lab`, project tests |
| s7 | PF-077 | Four fixed keys | A named list; the four taken over once | `pw12Lab` |
| s8 | PF-078 | - | Double-click a lane's name or its empty waveform | `pw12Lab` |
| s9 | PF-079 | 2 / 4 / 8 bars | 1 bar; asks before steps are lost | `engine.drumlab` 12, `pw12Lab` |
| s10 | PB-039 | See s3 | A roll can run over 2 or 4 steps | `engine.drumlab` 12, 13 |
| s11 | PF-080 | - | KICK + SNARE export; a lane's role; unchanged instruments used again | `engine.drumlab` 13, `pw12Lab` |
| s12 | PB-040 | The list grew past the window | It scrolls (wheel, trackpad, bar, keys) and narrows as you type; CANCEL always in sight. The wheel over a Drum Lab knob scrolls the page and no longer turns the knob | `pw12Lab`: 400 plug-ins, 720 high |
| s13 | PB-041 | A pale band, 8 s, on a mark 20 px high; a window over the app's could also hold it | Strong colours on both strands, 4 s; the window in use is never held; the menu says why it rests | `pw12Seen`: the window's own timer, the picture itself. **The Mac cause is likely, not proven** |

**The final brief (docs/tasks/PW12_FINAL_CORRECTIONS_AND_DELIVERY_2026-12-29.md; ChatGPT's review of `f7f7644`)**
| Brief | ID | Now | Check |
|---|---|---|---|
| s2 | PB-042 | The presets' copy only ever replaces a file the app wrote itself and nobody changed since. The same words: taken as the copy. Anything else stays, and the copy goes beside it as (2) | `files.project` |
| s3 | PF-081 | A longer pattern repeats what is there; MORE > EXTEND WITH EMPTY BARS; shortening asks as before | `engine.drumlab` 14, `pw12Lab` |
| s4 | PF-082 | COPY BAR, PASTE BAR (asks when the bar has steps), CLEAR BAR beside the BAR keys; the whole pattern's keys now say COPY PATTERN, PASTE PATTERN, CLEAR PATTERN and keep their own clipboard | the same; three window sizes |

## 3. Rolls: what was measured (s10)
From rendered audio, 174 BPM, SPD 6 (a line is 86 ms), a sharp attack with a 480 ms tail:

| | Hits heard | Apart | Sounds until |
|---|---|---|---|
| Drum Lab, one hit | 1 | - | 483 ms |
| ROLL 2 / 3 / 6 inside its step | 2 / 3 / 6 | 43 / 28 / 14 ms | 526 / 540 / 555 ms |
| ROLL 4 over 4 steps (new) | 4 | 86 ms | about 740 ms |
| `E9x` | repeats from the sample's start, **envelopes not restarted** | x ticks | with a short decay the repeats are nearly silent |
| `Rxy` | the whole note again, envelopes too | x ticks | goes on until the next note |

So nothing failed to retrigger: every Drum Lab hit is the whole drum. But all of them sat inside one 1/16 step, so six hits last hardly longer than one and sound like a buzz. `E9x` and `Rxy` are unchanged: `Rxy` already is the tracker's full-note retrigger, so no new command was made. Live, bounced and exported to tracks are the same samples.

## 4. Limits
- KICK + SNARE and ALL ON one track refuse whatever would sound different and say where: hits at the same moment, a tail cut short, a roll inside a step on a drum with an envelope (`E9x` can't restart it).
- A plug-in parameter in the Drum Lab still has to be on one of five dials to be modulated.
- Instruments with a plug-in effect are not reused by a second export: their state can't be compared.
- There is no save of single blocks or phrases as files in the app, so FILE LOCATIONS has no place for them. Synth, effect and EQ presets share PRESETS.
- A song using one bar, a long roll or roles needs PW.12 (`DLB2`, level 46; the older file is kept). Every other song is written exactly as by PW.11.

## 5. Checks on Linux
- Whole interface test 2378 / 2378. The first run failed one check, the side-section sweep: it took the SEQUENCE list's new arrows for a leak; it now knows a step to another position. After the whole run only `pw12Keys`' own fixture changed.
- `pw12Keys`, `pw12Seen`, `pw12Lab`, `drumLab` also at the Mac's display heights 681 and 743. `pw12Keys` failed there on the hosted instrument: a trace showed the app's own look at the real keyboard letting the simulated key go before any sound was asked for. A test fault; that look is held off in the check now, 9 runs of 9.
- ctest 33 / 33 (g++), 24 / 24 (Clang, FMA). 300 random songs play bit for bit as before.
- After the final brief's additions (`2b935ed`): whole interface test 2378 / 2378; `files.project`, `files.robustness`, `engine.drumlab`, `engine.drumlabfile`, `engine.notetiming` passed. The other engine suites were not run again: nothing they cover changed after the 33 / 33.

Exact modulation timing stays research (`pw/pw10-modtiming-study`); track grids stay cancelled.

## 6. Studio delivery (owner's authorisation, 29 December 2026, 17:53)
| | |
|---|---|
| Version | 1.01.0-beta.3.1-pw.12, Apple Silicon |
| Source | `pw/pw12` `2b935ed`; build commit `48feb75` on `integration/pw9-mac` (never merged) |
| Run | 52587576742: passed first time, 22 minutes, no retry |
| DMG | https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/52587576742/artifacts/18174508040 |
| SHA-256 of the DMG | `e32108e31a24312756246049b7bbd0641dc6931b49d309ee092958bb89727d63` |

The PW.11 delivery line was kept: against the source, the build commit differs only in `build.yml` (names, sections), `launch_check.sh` (PW.11's correction) and the request file.

**Passed on the Mac:** compilation; project-file and installer checks 3 / 3 and the signed-app check; `pw12Keys`, `pw12Seen`, `pw12Lab`, `drumLab`, `pw10Instruments` 5 / 5; `engine.drumlab` and `engine.notetiming` 2 / 2; signature; the app started and still running after 25 s, before packing and again from the disk image; the image verified.
**NOT RUN on the Mac:** the whole interface test and the other engine suites. `pw12Seen` saw the logo's picture change by the window's own timer there; whether it is plain to the eye is for Jamie.

## 7. Studio result (owner, 29 December 2026, 23:38)
**17 PASS, 0 FAIL**, build 1.01.0-beta.3.1-pw.12 / `48feb75`. All 17 tests are accepted and aren't to be repeated unless a later change touches them. His further observations are in docs/tasks/PW13_ADDITIONAL_FEEDBACK_2026-12-29.md and were taken into PW.13: Drum Lab latency (PB-046), rolls (PF-083), lane colours (PB-047), the logo's name (PF-084).
