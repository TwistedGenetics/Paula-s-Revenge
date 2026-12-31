# The full native macOS regression test: plan
31 December 2026, PW.17. For 1.01.0 RC1. **Nothing here has been started: every Mac run needs Jamie's word.** No new test framework: what exists, in the order it already runs.

## 1. Why, and what it must show
The whole test last ran on a Mac at PW.9. PW.10 to PW.15 went out by the studio route, with only their own checks. PW.16 to PW.18 have never been on a Mac.
**Updated at PW.18:** POLAR is the only look, so the interface test is smaller: **1,865 checks in 110 sections**, where PW.16 had 2,384. What went are the same checks repeated in the removed looks, and those looks' own tests. Nothing about POLAR, a function, an instrument or a file was dropped.

| Last seen on a Mac | What |
|---|---|
| Whole interface test | PW.9: 2394 of 2397. The three were a fault in the test (NEW-099), corrected since and **not yet seen to pass there** |
| By their own sections and suites | PW.11 to PW.15: the Drum Lab, note timing, projects and archives, EXPORT MP3, HELP, CHOPPAGE's breaks, 8CH GRIT, NOTE RELEASE, LOAD, SAVE, the logo |
| Never | PW.10's interface work apart from its logo and instruments; PW.12's and PW.13's sections other than those named; `engine.pw16`; SAVE's new checks (NEW-115, a file that can't be read); the notices in the app; the app without the old looks' code |
| Never, by any test | An Intel Mac; the app built with Intel's half since PW.9 |

## 2. The run, in order
| Stage | What runs | Must be true | Time, about |
|---|---|---|---|
| **A. Preflight** (Apple Silicon) | Compile; window code; project files; then five machines at once: window sections alone and together, the whole interface test, every section alone in three shares | Every part's summary printed, none failed, no program left running | 45-60 min |
| **B. Universal build** | Apple Silicon and Intel, from **the same source** (`build_identity.sh`) | Compiles; the preflight's identity matches | 35-50 min, with C and D |
| **C. Engine** | `ctest -L engine`: 29 suites, with the STEMS models | 29 of 29. Bit-exact renders written on another machine say NOT JUDGED, never passed | in B |
| **D. Interface** | The whole test again, in the delivery build | **1,865 checks in 110 sections**, none failed (macOS adds its own few; PW.9's Mac run had 10 more than Linux). The exact number is written here when the source is frozen | in B |
| **E. Installers and signature** | Signed-project test; signing; the app starts and is still running 25 s later | All | in B |
| **F. Disk image** | Made, opened again, the app started **from it**; LAME makes an MP3 there; the notices are in it | All | in B |

A stops B. A failure anywhere is explained with evidence before anything runs again: no retry by itself. The failed run goes into BUILD_RELIABILITY.md part 1.

## 3. Coverage: the brief's ten areas
| Area | Suites and sections | What only a person can hear or see |
|---|---|---|
| Samples, instruments | `engine.all`, `engine.pw15`, `instruments.integration`, `heritage.baseline` | Bass without clicks |
| Save, load, recovery | `files.*`, `engine.pw16`, `pw15Projects`, `wp3Journeys` | - |
| Plug-in hosting | real VST3 test plug-ins, Apple's AUs, `nativeEditors`, `nativeFloating`, `pw7Faults` | Serum and his others |
| Latency | `app.processor`, `app.stack512`, `engine.pw15` | Changing projects with his plug-ins |
| Timing | `engine.notetiming`, `engine.firstuse`, `drums.rehit`, `sequencer` | Feel |
| Modulation, automation | `modv4*`, `deviceMods`, `automationManagement`, `app.mf007taps` | - |
| Export, bounce | `engine.pw14` (exports against live), `engine.mp3` | One export in his player |
| Compatibility | one song of each format 1-49 (selected values and playback, not every possible setting), 152 heritage renders | An old song of his |
| POLAR | whole interface test, page pictures, `polarOnly` checks | Readable on his screen |
| Install, upgrade | E and F | The upgrade itself, s5 |

## 4. Before asking for it: rehearsed on Linux
| | State |
|---|---|
| Whole interface test at 1440 x 940 | passed, PW.17, without the old looks: 1865 of 1865 |
| Whole interface test at the Mac's display heights, 681 and 743 | passed at PW.17's start: 2384 of 2384 at each. After the clean-up the 36 sections about pages and window sizes passed at each |
| Engine suites, GCC and Clang with FMA | passed, PW.16: 53 of 53, 29 of 29 |
| `tools/ci/test_ci_gates.sh`; the runner's self-test | passed today |
| Source frozen, label RC1, BUILD_RELIABILITY.md part 2 filled in | at the freeze |

**Risks looked for**
1. *Time.* The whole interface test took 814 s on the Mac at PW.9 with 2,396 checks; its limit is 1,500 s. Here it takes 1,092 s. Room enough.
2. *The Mac's file dates.* SAVE's new check compares contents, so the date's fineness doesn't matter; its test sets a file's date back, which macOS allows.
3. *Fonts.* Pictures are compared with pictures made on the same machine, never with Linux's.
4. *The notices.* Copied into the app before signing, as LAME is. A studio build hasn't tried it.
5. *Intel's half* is compiled and never run. An Intel Mac, or Rosetta on Jamie's own, would be the first.

## 5. Jamie's part, once: 20 to 30 minutes
Only what a machine can't judge and hasn't been accepted: install over the build he has (settings, colours, recent songs and plug-ins still there); an old song opens and sounds right; PW.15's list left nothing open: 23 PASS.
**Nothing he has accepted is asked for again.** His largest project, one hour with DIAGNOSTIC open, stands by itself (PR-AUD-001).

## 6. Passing
RC1 is made when A to F pass. RC1 becomes **1.01.0 Stable** when Jamie has used it and accepts it, and nothing in the source changes in between except the label. If something does change, C and D run again for it.
