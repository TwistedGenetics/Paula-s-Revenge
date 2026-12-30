# PW.14: release-candidate preparation
30 December 2026 · `pw/pw14` from `pw/pw13` · 1.01.0-beta.3.1-pw.14 · Brief: docs/tasks/PW14_RELEASE_CANDIDATE_PREPARATION_2026-12-30.md. **Linux only. No Mac run was made or is authorised.**

## 1. Corrected
| | What was wrong | Now |
|---|---|---|
| **NEW-106, high** | **CHOPPAGE was silent in every export**: RENDER WAV, stems, MP3, the archive's preview, bounces | The export waits for the breaks, up to 30 s, and names any it had to leave out |
| **NEW-107, high** | A song saved while a break was missing, or still loading, lost that break's chops, patterns and memories | They stay in the song word for word. Chops lost by an earlier save can't come back |
| **NEW-079** | A missing break was silence, unexplained | CHOPPAGE's page names it, with FIND IT... and USE THE ONE FOUND |
| Drum Lab direct audition | Skips the track's effects; nothing on the page said so | It says so while it applies. A test proves that trying a drum changes neither the song nor its export |
| Drum Lab marker index | Bounded forwards | Bounded both ways, with a check at the first and last sample and beyond both |
| Help and tips | Two tips named DETACH / ATTACH, which are gone. Three Drum Lab keys were missing. README still described the old instrument panels | Corrected; manual and PDFs made again |

**For ChatGPT's review:** NEW-106 and NEW-107 changed CHOPPAGE's `Session.cpp` and `Session.h`, which are protected. A song whose breaks are all present plays as before.
**PB-046:** nothing new from Jamie yet.

## 2. What still blocks a release
1. The whole native test hasn't run since PW.9. Studio builds run only their own checks. Intel isn't in them.
2. PW.13 and PW.14 used in the studio.
3. PB-008: on, or left off for 1.0.
4. NEW-108 (s4): correct it, or say it in the manual.
5. Jamie's largest project on his own Mac with DIAGNOSTIC open (PR-AUD-001).
6. Freeze, then the last pictures and the manual.

The same list with whose it is and the hours: ROADMAP.md. 97 finished features wait only for Jamie's word: ACCEPTANCE_REGISTER.md.

## 3. PB-008, the anti-click
**Switched off.** The package is PB_008_REVIEW_PACKAGE.md, with 25 listening files.
- Clicks where a note is cut are gone, 26 to 28 dB down on bass. New notes' attacks are untouched, and the Amiga and Akai machines play the same bits.
- The price: up to 2.9 dB more at the loudest moment when drums land on a sub. 1 ms gives less than 2 ms.
- Not built: the fade when another song is opened, and the switch itself. About 4 h after the decision.

## 4. Audio reliability, measured
| | Result (Linux, 48 kHz / 256) |
|---|---|
| A large song played while notes, UNDO, instruments, effects, routing, SAVE and OPEN happen | 1 late buffer in 18,619, with nothing being done; no silent buffer; no lock wait recorded |
| Longest hold of the window | 29.6 ms, by SAVE |
| Studio song, 16 tracks and 43 effects | 29 % of a core; 34 % with 28 modulation banks; no allocation on the audio thread |
| Soak, 12 minutes with edits and autosaves | No failure, bad number or lock wait. 36 late buffers in 270,006, and 52 when repeated idle. They come at different places each time, and a fixed calculation beside them slows too: this virtual machine, as far as Linux can show. His Mac has to confirm it (RELIABILITY_BETA2.md) |
| Changing latency, compensation, AU / VST hosting | The existing engine and processor tests: s5 |

**NEW-108, found here: an export isn't always what you hear.** Exports work in buffers of 1024 samples, playing in your sound card's. Without moving controls they are the same. With automation or synths at 256 the difference is 33 to 35 dB under the song; with 28 modulation banks only 5 dB under, so audibly different. At 1024 or more they match.
Nothing was changed. **Claude's view:** let an export use the buffer size you play at. Songs already exported would then export slightly differently, so it needs review.

**NEW-065, 8CH GRIT through a closed group:** -48 dB. A correction is built, off. Songs in which every track is heard play the same bits.

PR-AUD-001 stays outstanding. Nothing measured asks for a new architecture.

## 5. Compatibility and tests
| | Linux |
|---|---|
| Whole interface test | 2383 of 2383. First run 2382: the test that presses every listed shortcut couldn't reach the Drum Lab's three new lines. The test was taught that page; the app wasn't changed |
| Engine, format, hosting, project and export suites (GCC) | 50 of 50, the 152 heritage renders among them |
| Clang with FMA, as Apple's compiler does | 26 of 26 |
| 300 random old songs, engine before and after | The same bits |
| The changed and layout-heavy sections on displays 681 and 743 high | 17 of 17 at each height |

No song-format change: PW.13 and PW.14 open each other's songs.

## 6. The old skins
**Pending.** The archive is complete: 13 instruments pictured, 8 source files identical to `0e20fec`. The other condition, PW.8's studio acceptance, was never recorded. Four features need Jamie's word; they are first in ACCEPTANCE_REGISTER.md. Then 4 to 6 h. It doesn't hold a release: nothing of the old skins can be reached.

## 7. Research, kept apart
| | Evidence | Recommendation |
|---|---|---|
| Exact modulation timing (`pw/pw10-modtiming-study`) | Group, send, return and master moves are exact at any buffer size. Track pan and an instrument's own volume, pan, filter and envelopes are still one buffer late | After 1.0. It changes the order the engine works in and how songs sound, so a choice per song. It would also settle NEW-108 fully |
| PF-023 OctaMED | PAL rates settled: 15,625 and 28,604 Hz. Which tracks pair, and the rounding, are open | DSP-Lab first. Claim nothing until then |
| PF-009 shared MUTATOR core | Nothing new; it belongs with the MUTATOR work | Not for 1.0 |

Per-track grids stay withdrawn.

## 8. Roadmap
ROADMAP.md, "The way to a release candidate": 171 of 173 wanted features implemented, 74 accepted, 97 waiting for Jamie's word. Left: PB-008, and PF-023 with DSP-Lab.

## 9. Build readiness
**Ready for ChatGPT's review.** After it, one Apple Silicon studio build, GitHub-hosted, by the PW.13 route: **about 25 to 30 minutes**, no separate preflight. It needs Jamie's authorisation.
A release needs the full route besides: preflight, the whole native test, universal build: about 1.5 to 2 hours, plus whatever it finds.

## 10. Studio checklist
PW14_OWNER_CHECKLIST.md: six lines, only what changed.
