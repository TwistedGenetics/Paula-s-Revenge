# 1.01.0 RC1: readiness
31 December 2026, PW.18. `pw/pw18`. Private use, macOS first. The way there step by step: [RELEASE_CANDIDATE_CHECKLIST.md](RELEASE_CANDIDATE_CHECKLIST.md). The Mac test: [NATIVE_REGRESSION_TEST_PLAN.md](NATIVE_REGRESSION_TEST_PLAN.md).

## 1. Verdict
**The source, the manual and the build are ready but for one decision about sound.** Nothing known loses work or stops the music. **Nothing of PW.16 to PW.18 has run on a Mac yet:** that is what the RC1 run is for.

## 2. What still blocks it
| | What | Whose | Takes |
|---|---|---|---|
| 1 | ANTI-CLICK in new songs: OFF, 1 or 2 ms (PB-008) | Jamie, by ear | Listening |
| 2 | NEW-117, repeats without clicks (`pw/new-117`): in or out | ChatGPT's review, then Jamie | Claude: 1 h to bring in, tests about 1 h of machine time |
| 3 | Review of PW.17 (accepted in direction) and PW.18 | ChatGPT | - |
| 4 | **The RC1 Mac run** | **Jamie's explicit word** | 1.5 to 2 h of machine time |
| 5 | His largest song on his Mac, DIAGNOSTIC open (PR-AUD-001) | Jamie | 1 h; PW.15's build will do |

OFF for 1 and "out" for 2 are both valid: then the source can be frozen as it is.

## 3. What is in RC1 that PW.15 didn't have
| | |
|---|---|
| SAVE | A file something else changes during a save is kept first (NEW-115). **A file that is there but can't be read is never replaced** (NEW-118, from ChatGPT's review: it could be) |
| LOW-END CHECK | Its peak falls at one speed whatever the sound card's buffer |
| The old looks' code | Gone. POLAR, its colour schemes and TG CHROMA stay; pictures compared before and after |
| Manual, HELP, shortcuts | Checked against the app; "in POLAR" gone where it is the only look |
| Notices | The typefaces' and libraries' licences are inside the app |
| Name | 1.01.0-RC1 in DIAGNOSTICS, in saved archives and installers |

Not in it: `pw/perf-1`, JUCE 8.0.18, Windows, OctaMED, exact modulation timing, any new anti-click control.

## 4. The build's own checklist (BUILD_RELIABILITY.md part 2)
| | Before the run | State |
|---|---|---|
| 1 | Compile risks | Built and tested with GCC; `pw/new-117` with Clang as well, which holds the same engine but for its own correction. The Mac-only files are unchanged since PW.15, which compiled there |
| 2 | Native windows | No window code changed but what the clean-up took out; the eight window sections still exist by name |
| 3 | Keyboard and mouse | Whole interface test, s5 |
| 4 | Small displays | 681 and 743 high: 36 of 36 sections at each, after the clean-up |
| 5 | Test isolation | Every section in a process of its own |
| 6 | Settings and windows | As before; the new SAVE check puts its hook back |
| 7 | Dependencies | JUCE 8.0.4 and ONNX Runtime 1.20.1, unchanged. Five typefaces fewer |
| 8 | Signing, packaging | `tools/ci/test_ci_gates.sh` passed; the notices are copied before signing (**new to the Mac**) |
| 9 | Build identity | `build_identity.sh`: the delivery takes only the source the preflight passed |
| 10 | Past failures | NEW-099 (a test's fault) is corrected and **not yet seen to pass on a Mac**. None other open |
| 11 | Delivery-only steps | Intel half, engine suites, launch from the image: last whole at PW.9 |
| 12-14 | Causes, what Linux lacks, late window states | No Mac cause is being guessed; the new check waits with `settle()` |

**The run:** a new integration branch from the frozen source: first the preflight, then, only if it passes, the universal build. One approval can cover both. No retry by itself. **The way back:** PW.15, run 52887198344, stays available.

## 5. Tests on Linux
| | |
|---|---|
| Whole interface test | 1865 of 1865 in 110 sections, with the new SAVE check and the new manual built in |
| Engine, format, hosting, project, export (GCC) | 53 of 53, the 152 heritage renders among them |
| 300 old songs | The same bits as PW.15's engine; no engine file has changed since |
| `pw/new-117`, apart | 53 of 53 with GCC, 300 old songs the same; 29 of 29 engine suites with Clang and FMA |

## 6. Jamie's checklist for RC1: only what is new or changed
| | Do | Expect |
|---|---|---|
| 1 | Install over PW.15 | Settings, colours, recent songs and plug-ins still there |
| 2 | Open a song made before; play it | It sounds as it did |
| 3 | Go through the pages and synths you use | **Everything looks as before.** Anything different is a fault |
| 4 | Another colour scheme, then ORIGINAL POLAR | Both as before |
| 5 | Change a song, save it over itself, open it again | As before, no new question |
| 6 | LOW-END CHECK while a song plays | The peak falls at one steady speed |
| 7 | HELP: open it, look one thing up | The text and pictures match the app |
| *8* | *Only if NEW-117 goes in:* ANTI-CLICK 1 MS in CLEAN, a bass with E93 and a roll with R | *The repeats don't click; they are as tight as before* |
| *9* | *Only if you choose it:* a new song | *ANTI-CLICK is on at the time you chose; an old song keeps its own* |

Nothing you have accepted is on this list.
