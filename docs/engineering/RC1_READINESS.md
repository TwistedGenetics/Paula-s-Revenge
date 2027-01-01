# 1.01.0 RC1: readiness
31 December 2026, PW.18. `pw/pw18`. Private use, macOS first. The way there step by step: [RELEASE_CANDIDATE_CHECKLIST.md](RELEASE_CANDIDATE_CHECKLIST.md). The Mac test: [NATIVE_REGRESSION_TEST_PLAN.md](NATIVE_REGRESSION_TEST_PLAN.md).

## 1. Delivered, 1 January 2027
**1.01.0 RC1 is built: run 53132941175, `integration/rc1` `8b18a55`, source `57fa279`, build identity `db3afaf01fdd5ad5fa0d022bd98ce1da889bf231`.** For Jamie's private use; not merged, not public. **His eight checks: all PASSED, 1 January 2027, 14:28** ([results](RC1_OWNER_RESULTS_2027-01-01.md)).
| | |
|---|---|
| Disk image | artifact TwistedTracker-macOS-DMG (18400843987; GitHub keeps it until 1 April 2027), 63,004,707 bytes |
| SHA-256 of TwistedTracker-macOS.dmg | `226654463dacb5024d1a8124500decf5b30c42a036b34b60d6bdaf048ad4b3b4` |
| Preflight 53129725241 | 1896 of 1896, section by section and in one program (1312 MB) |
| In the build | Interface test 1896 of 1896; engine suites 29 of 29; lock profiles 15 of 15; installer checks 193, 0 failed |
| Started | The app as signed, and again from the disk image: both ran (Apple Silicon) |
| From the image | LAME made an MP3; its licence, source and the notices are in it |
| **Not done** | Never started on an Intel Mac. Not notarised (ad hoc signature). No second display, none of his own plug-ins |

The way there: preflight 53064382339 failed (NEW-119, NEW-120); preflight 53114254613 passed; delivery 53117320416 stopped at a speed check (NEW-121); then these two.

## 2. What is left
| | What | Whose |
|---|---|---|
| 1 | ~~The eight checks (s6)~~ **Done: 8 passed, 0 problems** | |
| 2 | ~~His largest song for an hour, DIAGNOSTIC open (PR-AUD-001)~~ **Done, 1 Jan 2027: over 4 hours.** 2 of 1,302,005 blocks late, no waits for the song's lock. Of the driver's 63 dropouts 62 came within two seconds of a device change; why the device changed isn't known. Not asked for again (PW19_REPORT.md s7) | |
| 3 | Review of RC1's results and of NEW-119 to NEW-121 | ChatGPT |
| 4 | Then 1.01.0 Stable: the same source with the label changed, and a build of its own | Jamie's word |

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
