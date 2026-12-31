# Release candidate: readiness and checklist
31 December 2026, PW.16. Kept up to date until 1.0. No new test framework: every line uses what exists.

## 1. Is it ready? Ten areas
**Verdict: the code is close; the proof on a Mac isn't there yet.** Nothing known loses work or stops the music. What is missing is a whole Mac test and Jamie's own use, not development.

| Area | Evidence | Risk that is left |
|---|---|---|
| Samples and instruments | `engine.pw15`; 152 heritage renders; engine.all | The bass clicks: corrected and measured, not yet confirmed by Jamie |
| Save, load, recovery | Formats 1 to 49 opened and compared; damaged, full-disk and mid-save changes planted; autosave recovery | Low. The last look before the rename leaves an instant nobody can close |
| Plug-in hosting | Real VST3 test plug-ins and Apple's AUs (whole Mac test at PW.9); Serum by Jamie | A plug-in that crashes takes the app with it: autosave brings the song back |
| Latency and compensation | Processor and engine tests; NEW-110 corrected | What Jamie heard late after changing projects was never reproduced here. His test decides |
| Sequencer timing | Late and early notes accepted; swing, micro-timing tests | Low |
| Modulation and automation | Exports equal live (NEW-108); routes and copies accepted | Fast modulation follows the sound card's buffer. Known and written down; exact timing is research |
| Export and bounce | WAV, stems, MP3, CV compared with live | MP3 encoder on Jamie's own Mac |
| Compatibility | 300 random old songs, the same bits; new behaviour is a choice in saved songs | Low |
| POLAR's layout | Whole interface test at 1440 x 940; changed pages at heights 681 and 743 | FOCUS on the modulation dock in the smallest window leaves no room for faders (NEW-087) |
| Installing and upgrading | Same bundle and settings file since the first beta; started from the disk image natively | Not notarised: "Open Anyway" the first time. Intel has never been tried on an Intel Mac |

## 2. Blockers for 1.0
| | Whose | What it takes |
|---|---|---|
| B1 | PW.15's studio results: bass, project change, LOAD, SAVE, logo | Jamie; then corrections, if any |
| B2 | The whole native test: not run since PW.9 | Jamie's word for one release-route run, 1.5-2 h of machine time |
| B3 | His largest real project on his Mac with DIAGNOSTIC open, 1 h (PR-AUD-001) | Jamie |
| B4 | PB-008 anti-click: a default, or left off for 1.0. Off is a valid answer | Jamie |
| B5 | **Only if anyone else gets the app:** licences (NEW-116) and signing with Apple | Jamie, s4 |

## 3. The candidate, in order
| | Step | Done when |
|---|---|---|
| 1 | PW.15's feedback in; ChatGPT's review of PW.15 and PW.16 answered | No open finding of theirs |
| 2 | Source frozen: only fixes for blockers from here | Commit named here |
| 3 | Version label without `beta`, the same in the app, the manual, the image's name | s4, D3 |
| 4 | Pictures, manual, PDFs and HELP made again; `pw13Help`, `pw8Keys` pass | From the frozen source |
| 5 | Linux: ui2 whole, ctest whole, Clang with FMA, 300 old songs, heights 681 and 743 | All pass, numbers kept |
| 6 | BUILD_RELIABILITY.md part 2 filled in; ChatGPT agrees | Every line answered |
| 7 | **Jamie authorises the run** | His words saved in docs/tasks |
| 8 | Preflight, whole native test, universal build, signature, start-up from the image | Every gate passes; a failure is explained before anything runs again |
| 9 | Upgrade on Jamie's Mac over the build he has: settings, colour scheme, recent songs, plug-in list still there; an old song opens | A few minutes of his |
| 10 | He accepts it. The previous build is kept as the way back | His word |

## 4. Decisions only Jamie can make
- **D1. Who is 1.0 for?** Himself: nothing below stands in the way. Others: D2 and NEW-116 first.
- **D2. Apple's Developer ID** (yearly fee; docs/SIGNING.md). Without it everyone sees a warning the first time.
- **D3. The number.** The app says 1.01.0 already. "1.0" would look older than the betas: 1.01 or later reads right.
- **D4. Mac only at first?** Windows is held back: no usable ASIO in its build (NEW-053), slow song changes there (NEW-026), four checks to confirm (NEW-043).
- **D5. PB-008** (B4), and PW.8's four lines for the old skins' code.

## 5. Not for 1.0
OctaMED playback, the shared MUTATOR core, exact modulation timing, DSP-Lab's 46 studies, speed work (PR-PERF), true-peak metering, a softer STOP (NEW-028), the limiter across a song change (NEW-029),
reverse playback (NEW-027), very low MIDI notes (NEW-016), a loop of exactly 4 frames (NEW-024). All stay in the registers.
