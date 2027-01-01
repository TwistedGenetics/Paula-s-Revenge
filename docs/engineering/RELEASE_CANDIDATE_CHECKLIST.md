# Release candidate: readiness and checklist
31 December 2026, PW.18. Kept up to date until 1.0. **Where RC1 stands now, and the build's own checklist: [RC1_READINESS.md](RC1_READINESS.md).** No new test framework: every line uses what exists.

## 1. Is it ready? Ten areas
**Verdict: the code is close; the proof on a Mac isn't there yet.** Nothing known loses work or stops the music. What is missing is a whole Mac test and Jamie's own use, not development.

| Area | Evidence | Risk that is left |
|---|---|---|
| Samples and instruments | `engine.pw15`; 152 heritage renders; engine.all | PW.15's 23 passes include the bass. Some of his samples still click: PB-008 |
| Save, load, recovery | One song of each format, 1 to 49: selected stored values compared, saved, read again and played (not every possible setting); a file that can't be read is never replaced; damaged, full-disk and mid-save changes planted; autosave recovery | Low. The last look before the rename leaves an instant nobody can close |
| Plug-in hosting | Real VST3 test plug-ins and Apple's AUs (whole Mac test at PW.9); Serum by Jamie | A plug-in that crashes takes the app with it: autosave brings the song back |
| Latency and compensation | Processor and engine tests; NEW-110 corrected | Passed in his PW.15 test |
| Sequencer timing | Late and early notes accepted; swing, micro-timing tests | Low |
| Modulation and automation | Exports equal live (NEW-108); routes and copies accepted | Fast modulation follows the sound card's buffer. Known and written down; exact timing is research |
| Export and bounce | WAV, stems, MP3, CV compared with live | MP3 encoder on Jamie's own Mac |
| Compatibility | 300 random old songs, the same bits; new behaviour is a choice in saved songs | Low |
| POLAR's layout | Whole interface test at 1440 x 940; changed pages at heights 681 and 743 | FOCUS on the modulation dock in the smallest window leaves no room for faders (NEW-087) |
| Installing and upgrading | Same bundle and settings file since the first beta; started from the disk image natively | Not notarised: "Open Anyway" the first time. Intel has never been tried on an Intel Mac |

## 2. Blockers for 1.01.0 Stable
| | Whose | What it takes |
|---|---|---|
| ~~B1~~ | **Cleared, 31 Dec:** PW.15's studio test, 23 PASS, 0 FAIL | - |
| ~~B2~~ | **Cleared, 1 Jan 2027:** the whole native test, 1896 of 1896 (run 53132941175) | - |
| ~~B3~~ | **Done, 1 Jan 2027:** his largest project, over 4 hours; figures in PW19_REPORT.md s7. The exercise is complete; the device changes behind 62 of 63 driver dropouts are still unexplained | - |
| ~~B4~~ | **Settled, 31 Dec:** PB-008 anti-click is OFF by default for 1.0, 1 or 2 ms per song | - |
| - | Not for private use: licences (NEW-116) and signing with Apple | Jamie, s4 |

## 3. The candidate, in order
| | Step | Done when |
|---|---|---|
| 1 | PW.15's feedback in; ChatGPT's review of PW.15 and PW.16 answered | No open finding of theirs |
| 2 | Source frozen: only fixes for blockers from here | Commit named here |
| 3 | Version label `RC1` (later none, for Stable), the same in the app, the manual, the image's name | s4, D3 |
| 4 | Pictures, manual, PDFs and HELP made again; `pw13Help`, `pw8Keys` pass | From the frozen source |
| 5 | Linux: ui2 whole, ctest whole, Clang with FMA, 300 old songs, heights 681 and 743 | All pass, numbers kept |
| 6 | BUILD_RELIABILITY.md part 2 filled in; ChatGPT agrees | Every line answered |
| 7 | **Jamie authorises the run** | His words saved in docs/tasks |
| 8 | Preflight, whole native test, universal build, signature, start-up from the image | Every gate passes; a failure is explained before anything runs again |
| 9 | Upgrade on Jamie's Mac over the build he has: settings, colour scheme, recent songs, plug-in list still there; an old song opens | A few minutes of his |
| 10 | He accepts it. The previous build is kept as the way back | His word |

## 4. Decisions (Jamie, 31 Dec 2026: sent as "proposed owner decisions"; the work follows them)
- **D1. For private use first,** with later distribution kept open.
- **D2. Apple signing and notarisation: put off.** The first start stays "Open Anyway".
- **D3. The number: 1.01.0 RC1, then 1.01.0 Stable.** The label is set when the candidate's source is frozen (step 3), not before.
- **D4. macOS first.** Windows goes on by itself and never holds the Mac up.
- **Decided, 31 Dec:** PW.8's four lines are accepted; the old skins' code goes before the candidate. **It has gone** (RETIRED_SKIN_REMOVAL_PLAN.md).
- **D5. ANTI-CLICK: OFF by default for now;** OFF, 1 and 2 ms to choose from, E9x and R covered (NEW-117), 2 ms at an abrupt natural end as before. No start fades, no new controls.

## 5. Not for 1.0
OctaMED playback, the shared MUTATOR core, exact modulation timing, DSP-Lab's 46 studies, speed work (PR-PERF), true-peak metering, a softer STOP (NEW-028), the limiter across a song change (NEW-029),
reverse playback (NEW-027), very low MIDI notes (NEW-016), a loop of exactly 4 frames (NEW-024). All stay in the registers.
