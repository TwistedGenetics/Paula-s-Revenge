# Twisted Tracker — Beta 3.1, checkpoint 5: the owner-testing build

10 December 2026. Written by engineering (Claude) in answer to "Twisted Tracker — Checkpoint 4 Engineering Review and Next
Development Instructions". Engineering does not certify its own work. ChatGPT's independent review and the owner's
acceptance remain mandatory, and nothing an owner reported is called resolved because a test passes.

**The app's sound is unchanged.** No production DSP was altered: the 152 heritage renders are unchanged (natively too:
see section 2), the drum correction is 3 ms, and the held DSP changes stay off. The owner-testing build contains no
anti-click protection.

## 1. The native build

**Beta 3.1 owner-testing build 1** (`1.01.0-beta.3.1-test.1`): GitHub Actions run
[48410084649](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48410084649), commit `151d434` on
`integration/beta-3.1`, green on macOS and Windows. It is checkpoint 4 plus a packaging commit: the build label, a macOS
disk image, and the install notes. Downloads, digests, installation and the testing checklist:
**`BETA_3_1_TEST_BUILD_1.md`**.

### Why the checkpoint 3 build never started

Checked before triggering anything, as instructed:

| Check | Finding |
|---|---|
| Queued or running builds | None; the last Build run was Beta 3's (48192702517) |
| Trigger conditions | `push` to `main`, `integration/**`, `release/**`, tags; `paths-ignore: docs/**, **/*.md`; `workflow_dispatch` |
| Branch restrictions | `integration/beta-3.1` matches; no branch protection |
| Actions availability | Working: the scheduled "Instrument updates" ran successfully at 19:23 UTC the same day |
| Billing | Not readable from here (the proxy refuses that part of the API). The repository is public; standard runners are free for public repositories |
| Runs for the two checkpoint 3 commits | None exist: `5239de1` 0, `cc9c6f7` 0 |

**Cause (most likely; consistent with every observation, not provable from here):**
- `integration/beta-3.1` was **created** by a push of commit `5239de1`, seconds after the same commit had reached the
  repository on `b3.1/checkpoint-3`. The creating push therefore carried no new commits.
- GitHub works out a new branch's changed files from the commits pushed. A community copy of GitHub's documentation
  gives the rule: "pushes to new branches: a two-dot diff against the parent of the ancestor of the deepest commit
  pushed". With none pushed the list was empty, and a workflow with path filters does not run on an empty list.
- The next push, `cc9c6f7`, changed only a `.md` file, which the workflow ignores by design.
- The Beta 3 release branch had built because it was created with a commit pushed for the first time.

**Fix:** none needed in the workflow. The build was started by a push to the now **existing** branch (compared directly
with its previous head), and it ran at once. In future, an integration branch should be created with a commit not yet on
any other branch, or the build started from Actions > Build > Run workflow.

### What was added to the existing workflow (no new workflow, runner or service)

- **macOS:** a disk image (`TwistedTracker-macOS.dmg`: the app, INSTALL.txt, an Applications link), made after signing
  and checked with `hdiutil verify`. It sits beside the established zip. There was no established DMG step: Beta 1–3 were
  delivered as a zip.
- **Both platforms:** after the packages are uploaded, the GUI tools are built and `ui2_test` and the POLAR screenshots
  are run. These are findings, not a gate (`continue-on-error`).
  - **In build 1 they did not build** on either platform. The tools call `MessageManager::runDispatchLoopUntil`, which
    JUCE provides only with `JUCE_MODAL_LOOPS_PERMITTED=1`. Engineering's own builds had passed it on the command line;
    the tools' build file did not declare it.
  - Fixed in `tools/gui_audit/CMakeLists.txt` and checked locally by a full rebuild without the command-line definition.
  - **One verification run** (run [48424432447](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48424432447), commit `e72dbb9`, green) was then made to get the native GUI results. It rebuilds the same application;
    its packages are not for testing. Install from build 1.

## 2. Native results

Two runs on GitHub's runners: macOS (Apple Silicon) and Windows Server 2025 (image `windows-2025-vs2026`, 20261111.635,
the same image as Beta 3's run). Build 1 is the build to test; the verification run rebuilt the same application to get
the GUI results.

| Check | macOS build 1 | macOS verification | Windows build 1 | Windows verification |
|---|---|---|---|---|
| Engine tests (ctest, 10 suites, heritage baseline included) | 10 / 10 | 10 / 10 | 10 / 10 | 10 / 10 |
| GUI acceptance tests `ui2_test` (760 checks; the 57 POLAR revision 2 checks included) | did not build (see 1) | **760 / 760** | did not build | **760 / 760** |
| POLAR measurements, 1440×940 and 1280×800 (rows shown, row height, pattern height, 10 layouts each) | - | identical to Linux | - | identical to Linux |
| The grouped menu's content (six groups, every entry) | - | as approved | - | (not printed on Windows) |
| Lock profile: locked section of opening a song, hold median / longest (no audio thread waiting in this part) | 3.9 / 4.1 ms | 4.4 / 5.9 ms | 9.3 / **124 ms** | 7.4 / 7.8 ms |
| Lock profile: opening a song with the audio running, 100 rounds | 2.9 ms mean, no waits | 2.3 ms, no waits | **740 ms mean, waits in 2 rounds (worst 110 ms)** | **998 ms mean, waits in 7 (worst 47 ms)** |

Beta 3 for comparison (run 48192702517, same Windows image): opening a song 3.2 ms mean, no waits; its locked section
4.7 / 4.9 ms. macOS 2.1 ms. The one 124 ms hold on Windows build 1 is part of NEW-026 below.

**Screenshots made on the platforms** (by the app's own drawing code on each system, with no person or display):
`evidence/beta3_1_cp5_2026-12-09/native/macos/` - normal and BIG VIEW with 16 tracks at 1440×940, BIG VIEW at 1280×800,
VIEW 1, MASTER at 140 %, the ☰ menu and the AUDIO list (2× resolution, as on a Retina screen); `native/windows/` -
normal and BIG VIEW at 1440×940 (1×). In the macOS ones TRK still shows the track before the bank click: on that headless
machine the editor's timer ran late (macOS most likely slows a program with no window on screen). On Windows TRK is
right. It is in the owner's checklist.

### Defects: confirmed and outstanding

- **NEW (registered NEW-026, open; cause not established).** Windows only: in the lock profile, opening a song took
  0.74-1.0 s on average in both Beta 3.1 runs (slowest round 10 s), against 3 ms in Beta 3, and the audio thread waited
  up to 110 ms in a few rounds. The study and `replaceSong` are unchanged since Beta 3; the engine changes since then
  are the inactive PB-008 study code in Player and song notes; the runner was otherwise only 1.5-2× slower than in
  Beta 3's run. In the profile the audio thread runs block after block with no pause and takes the lock every block - a
  real audio device leaves most of each period idle - so the delay may be the message thread failing to catch the lock
  free; freeing the undo history is the other candidate. **Not shown which.** A test-only diagnostic now times both
  separately (an empty `withLock` with the audio running; freeing the same history with no audio); it runs in the next
  native build. Locally (Linux, 2 CPUs): 0.54 ms, empty lock 0.01 ms, freeing 0.01 ms. No production change.
  Owner check on Windows: open a song while another plays (checklist C).
- Still open from before: PB-008 (reproduced; no protection in the product), PB-009, PR-AUD-001 (rare waits of about
  18 ms during edits under load).
- Owner-reported issues corrected in Beta 3.1 (PB-002 and the others in the checklist's part B): corrections with
  passing native tests, **not resolved** until the owner confirms them natively.

## 3. Native POLAR verification: what can and cannot be checked from here

Against the review's list. "Checked natively" means by the GUI tests or a screenshot drawn on that system, without a
person or a real display.

| Item | Checked natively (macOS and Windows) | Left for the owner |
|---|---|---|
| Normal and BIG VIEW banking | Banks shown and clicked for 8, 12 and 16 tracks, the cursor kept; screenshots | Tracks off the page still play (listen) |
| Track M / S, automation, activity, track names, FX columns | Kept on the page (tests); visible in the screenshots | Using them |
| MASTER dial and meters | 140 % gives gain 1.40, range 0-200 %; dial drawn | Drag, wheel, double-click, Alt-click by hand; meters moving with sound |
| AUDIO model selection | The six models in the list; each sets the model and AUDIO shows it | That the model really changes the sound |
| The grouped menu | Six groups in the approved order, every entry; MP3 shown as not available; Recent Projects | **Scrolling and where submenus open**: a pop-up menu needs a real screen, so the build machine draws its entries into an image instead. Full Screen and Audio / MIDI Settings are greyed in the tools because they belong to the app's window, not the editor - check they work in the app |
| Interface scaling | Layout at 1100×940, 1180×760, 1280×800, 1920×1200, 2560×1440: one transport row, four banks, nothing overlapping | Interface Size in the menu; Windows at 125 / 150 % |
| Narrow windows | The same five sizes; bottom row with MORE | Dragging the window narrow by hand |
| Full screen | - | Cmd+Ctrl+F / F11 |
| SPECTRUM, ARRANGER, VIEW FULL, 1/2, 1/4, 1/8 | The pattern keeps over 300 px in every view; the measured rows (section 2) | Looking at them |
| Keyboard shortcuts | BPM / TRK etc. without − / +: drag and wheel tested; PB-002 focus rules (engine test) | Typing them; **PB-002 on the Mac is mandatory** |
| Retina / high-DPI | Drawn at 2× on macOS | A real Retina screen; Windows scaling |
| No control unreachable | Every approved key present in one row, none overlapping, at every size above | Confirming by use |

## 4. PB-008 — sample clicking

Full account: `PB_008_VOICE_REPLACEMENT_EVIDENCE.md` section 10. Nothing in the product's sound changed.

- **The clicks heard at the end of each listening example were in the files.** Many of them ended (and the checkpoint 4
  set also began) while the sound was still playing, so the player that opened them stopped on a step.
  - The files are made again: 64 of 64 start and end at silence, the event in the middle, the cut truly at the crest,
    sub-bass pairs added.
  - The measurements are unchanged. The old files are kept, marked superseded.
  - **Please listen again with the new files.**
- **The product's own natural end, measured:**
  - CLEAN ends a one-shot on a hard step when its data stops away from zero (+20 to +40 dB over the sound's own edge);
  - the A500 and S950 output filters soften it to about +8 dB at 0.8 full scale;
  - two release methods were simulated: fade the sample's end, or hold the last value and fade it. Neither wins
    everywhere.
- **Note-off with nothing following:** there is no overlap cost, so longer is free. **5 ms removes the edge even at
  41 Hz.**
- **Retrigger releases 0.5, 1, 2 ms:** as at checkpoint 4. No universal length is proposed, as instructed.
- **The +5.5 dB overlap peaks are explained.** A fade that starts at the cut still carries the old sound at almost full
  level in its first samples, which adds to a sound that peaks at once.
  - Limiting and fading in the new note were not tried (ruled out).
  - A **pre-roll** release, which fades the old sound over the N ms *before* the new note, removed the peak entirely in
    simulation. The incoming note is untouched and its timing exact.
  - It needs the sequencer to look ahead, and cannot serve notes played live: design work for DSP-Lab's opinion first.
- Coordination: the DSP-Lab submission has a checkpoint 5 addendum (questions 9–11). Engineering cannot write to the
  DSP-Lab repository; DSP-Lab has its own instructions from the owner.
- All of it stays in the study tools. Nothing protective is in the owner-testing build.

## 5. Heritage playback

- Unchanged. The 152 reference renders pass on Linux, macOS and Windows (section 2).
- Any anti-click protection for the Amiga and Akai models would be optional and off by default.
- PB-009 (8-BIT, 8CH GRIT) is still open, with no change made and nothing altered on the strength of secondary
  descriptions.
- The product's natural-end measurements (section 4) include A500 and S950 for DSP-Lab's comparison with hardware
  references.

## 6. PF-007 — the final mapping specification (for independent review)

`PF_007_FADE_COMMAND_SPEC.md` section 8. It covers:
- **Commands:** EFx (milliseconds) and E3x (ticks).
- **Conflicts:** E3 and EF are unused by this player. ProTracker reads them as glissando and invert loop; invert loop
  rewrites sample data.
- **Imported MODs:** E3 / EF are removed at import, with a note.
- **Older songs:** songs saved as v39 or earlier have E3 / EF removed at load, with a note, so imported commands can
  never become fades.
- **Song format:** a song with fades is written as v40.
- **MOD export:** fades are left out, with a count in the note.
- **Envelope, note-off and E9x behaviour:** specified.
- **A correction:** checkpoint 4 said older builds would open a song with fades and ignore them. In fact they refuse a
  newer-format song ("saved by a newer version").

**A decision for the owner:** one fade command makes a song v40, which Beta 3.1 and earlier will not open. Engineering
recommends v40; the alternative and its risk are in section 8.5. Nothing is implemented.

## 7. PF-020 and PR-AUD-001

- **PF-020:** unchanged. The disabled "Export MP3… (planned)" entry is kept; no dependency added.
- **PR-AUD-001:** the try-lock stays rejected. The edit-queue prototype (separate, not integrated) now covers every
  item on the review's list (`PR_AUD_001_PROTOTYPE.md` section 7):
  - an ordinary edit is heard in the next block (2.9 ms);
  - whole-block edits are never heard half-applied;
  - undo and redo stay consistent;
  - bursts arrive complete;
  - when the queue is full, the message thread waits (at most 10.1 ms under load) and the audio never does;
  - nothing is allocated on the audio thread or read after being freed.

  The real song's structure is still to be designed.

## 8. Regression (Linux, this checkpoint)

No application source changed since checkpoint 4 (`git diff b20bb52..HEAD -- Source/` is empty). The changes are the
workflow, the build label, the install notes, the study and prototype tools, and the GUI tools' build file. Checkpoint 4's
Linux results apply to the application unchanged:
- ctest 18/18;
- heritage 152/152;
- GUI test 760/760;
- CHOPPAGE 25/25 pixel-identical;
- MUTATOR and original skins pixel-identical to checkpoint 3.

Re-run at this checkpoint:

| Check | Result |
|---|---|
| GUI test, with the tools rebuilt from their new build file (no command-line definition) | 760 / 760 |
| Heritage baseline | 152 / 152 unchanged |
| The study tools' measurements after the listening-file change | identical to checkpoint 4 (`half`) and checkpoint 3 (main study) |
| Engine tests after the NEW-026 diagnostic was added to the processor test (test code only) | 10 / 10 |
| The extended lock profile, 20 rounds on 2 CPUs | opening a song 0.54 ms, no audio waits; empty lock 0.01 ms (worst 0.02); freeing the history 0.01 ms (`aud018_study_linux_new026.txt`) |

## 9. Remaining limitations

1. Nothing has been seen on a real Mac or PC screen, or heard on the owner's system. The CI runners have no audio device
   and no person.
2. The download of the packages was not tested end to end from here (section 1 of `BETA_3_1_TEST_BUILD_1.md`).
3. The build is not notarised (no Developer ID) and not code-signed on Windows; the install notes cover the first-open
   steps.
4. PB-008: no protection in the product. Real material, an Ableton comparison, the owner's listening and DSP-Lab's
   review are still outstanding. The browser-audition path has no fade at all.
5. PB-009 open. The 18 ms audio wait (PR-AUD-001) is still possible in this build.
6. NEW-026 (Windows): opening a song with the audio running was much slower in the profile than in Beta 3, with audio
   waits up to 110 ms; cause not established (section 2).
7. PF-007 and PF-020 await decisions.

## 10. Decisions for the owner

1. Testing the build (checklist in `BETA_3_1_TEST_BUILD_1.md`). PB-002 native keyboard testing is mandatory.
2. POLAR revision 2's eight deviations (provisionally accepted by the reviewer): final approval after native testing.
3. PF-007: accept that a song using fades becomes v40 (unopenable in Beta 3.1 and earlier), or choose the alternative.
4. PB-008: after listening with the corrected files and DSP-Lab's view, whether to pursue a pre-roll release, a
   note-off release of about 5 ms, and natural-end handling in CLEAN.
5. Whether a Developer ID should be set up for notarised Mac builds (docs/SIGNING.md). Not needed for testing.
6. NEW-026: whether to spend one more native build run now to get the diagnostic's answer, or wait for the next build
   that is needed anyway.
