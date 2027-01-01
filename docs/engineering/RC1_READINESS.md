# 1.01.0 RC1: readiness
31 December 2026, PW.18. `pw/pw18`. Private use, macOS first. The way there step by step: [RELEASE_CANDIDATE_CHECKLIST.md](RELEASE_CANDIDATE_CHECKLIST.md). The Mac test: [NATIVE_REGRESSION_TEST_PLAN.md](NATIVE_REGRESSION_TEST_PLAN.md).

## 1. Verdict
**The first preflight failed; nothing was built. The causes are found and corrected, and the source is frozen again: `c3efb89`, build identity `b5296c20d9de18d88a2c84fc822ff53590e8ac16`.** Jamie authorised one preflight, so a second needs his word.
**Run 53064382339, 1 January 2027:** it compiled, project files passed, and 108 of 110 sections passed on their own, the plug-in windows among them. Three parts failed:
| | Cause | Corrected | Sure? |
|---|---|---|---|
| EXPORT MP3, and one line of CHOPPAGE's breaks | The MP3 encoder wasn't handed to the test machines. No preflight had run since EXPORT MP3 was added | It goes with them, or the run stops at once | Yes: taken away on Linux, the same words |
| Three more lines of CHOPPAGE's breaks | The test read the page 60 ms after loading; a slow Mac wasn't there yet | It waits by the clock | Yes for two (shown on Linux), the third by the same reading |
| The whole test in one program: 3,001 MB, stopped halfway | **In the app (NEW-119):** the whole manual was laid out at every window size, with HELP shut; windows cost 2 to 5 times as much since PW.13. **In the test:** it never let macOS clear up after closed windows | HELP is laid out when opened. Each section ends with a clear-up | The time: yes, 939 to 533 s on Linux. **The memory: likely, not proven.** Only a Mac can show it |

(The first preflight's source was `62306a8`, identity `2d7588e8`. The `46c11af` named before is the same source under the name it had on Claude's machine; `git pull --rebase` renamed it.)

## 2. What is left
| | What | Whose | Takes |
|---|---|---|---|
| 1 | **The word for a second preflight and, if it passes, the one delivery build** (s4) | **Jamie** | about 2 h of machine time; 0 billable minutes so far |
| 2 | RC1's short list (s6) | Jamie | 20 to 30 minutes |
| 3 | His largest song on his Mac, DIAGNOSTIC open (PR-AUD-001) | Jamie | 1 h; RC1 or PW.15's build |

## 3. What is in RC1 that PW.15 didn't have
| | |
|---|---|
| SAVE | A file something else changes during a save is kept first (NEW-115). **A file that is there but can't be read is never replaced** (NEW-118, from ChatGPT's review: it could be) |
| ANTI-CLICK, when it's on | E9x and R repeats no longer click (NEW-117). OFF, 1 and 2 ms as before, OFF to start with |
| Window sizes | The manual is no longer laid out behind every page: opening and resizing the window costs less (NEW-119) |
| LOW-END CHECK | Its peak falls at one speed whatever the sound card's buffer |
| The old looks' code | Gone. POLAR, its colour schemes and TG CHROMA stay; pictures compared before and after |
| Manual, HELP, shortcuts | Checked against the app; "in POLAR" gone where it is the only look |
| Notices | The typefaces' and libraries' licences are inside the app |
| Name | 1.01.0-RC1 in DIAGNOSTICS, in saved archives and installers |

Not in it: `pw/perf-1`, JUCE 8.0.18, Windows, OctaMED, exact modulation timing, start fades, any new anti-click control.
**Known limits, in the manual:** with ANTI-CLICK on, RET in a TABLE, the end of a slice (Sxx) with nothing after it, and ECx (on purpose) still cut hard. If something of Jamie's still clicks: that sample and its song, not another study.

## 4. The build's own checklist (BUILD_RELIABILITY.md part 2)
| | Before the run | State |
|---|---|---|
| 1 | Compile risks | Engine and its tests built and passed with GCC and with Clang and FMA. The Mac-only files are unchanged since PW.15, which compiled there |
| 2 | Native windows | No window code changed but what the clean-up took out; the eight window sections still exist by name |
| 3 | Keyboard and mouse | Whole interface test, s5 |
| 4 | Small displays | 681 and 743 high: the whole test, 1865 of 1865 at each |
| 5 | Test isolation | Every section in a process of its own |
| 6 | Settings and windows | As before; the new SAVE check puts its hook back |
| 7 | Dependencies | JUCE 8.0.4 and ONNX Runtime 1.20.1, unchanged. Five typefaces fewer |
| 8 | Signing, packaging | `tools/ci/test_ci_gates.sh` passed; the notices are copied before signing (**new to the Mac**) |
| 9 | Build identity | `build_identity.sh`: the delivery takes only the source the preflight passed |
| 10 | Past failures | NEW-099 (a test's fault) is corrected and **not yet seen to pass on a Mac**. None other open |
| 11 | Delivery-only steps | Intel half, engine suites, launch from the image: last whole at PW.9 |
| 12-14 | Causes, what Linux lacks, late window states | No Mac cause is being guessed; the new check waits with `settle()` |

**The run, one word for both parts:** a new branch, `integration/rc1`, from the frozen source. (1) The preflight, 35 to 50 minutes: compiled once on Apple Silicon, the whole interface test on five machines. (2) Only if it passes, the universal build, about 65 to 75 minutes: engine suites, the interface test again, signature, disk image, started from it. **If anything fails it stops there,** with the cause explained before anything is asked for again. No retry by itself. **The way back:** PW.15, run 52887198344, stays available.

## 5. Tests on Linux
| | |
|---|---|
| Whole interface test after the corrections | 1865 of 1865 one section at a time, 1865 of 1865 in one program (750 MB), 1865 of 1865 at height 743. At 681, 1864: an older test fault, 1 run in 13, found and corrected, 60 of 60 since (NEW-120) |
| Whole interface test, before them | 1865 of 1865 in 110 sections, at the normal size and at both Mac display heights, 681 and 743: all on the frozen source |
| Engine, format, hosting, project, export (GCC) | 53 of 53, the 152 heritage renders among them |
| 300 old songs | The same bits as before NEW-117 |
| Engine suites with Clang and FMA, as Apple's compiler does | 29 of 29, on exactly this engine |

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
| 8 | CLEAN, right-click SONG, ANTI-CLICK 1 MS: a bass with E93, then a roll with R | The repeats don't click, and are as tight as before. In a new song it starts OFF |

Nothing you have accepted is on this list.
