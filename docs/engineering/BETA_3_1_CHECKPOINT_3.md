# Twisted Tracker — Beta 3.1, checkpoint 3

9 December 2026. Written by engineering (Claude) in answer to the "Beta 3.1 Checkpoint 2 Engineering Review and Next
Development Instructions". Engineering does not certify its own work: every figure here is engineering's own measurement,
awaiting independent verification, and nothing an owner reported is called resolved because a test passes.

**The app's sound is unchanged.** No production DSP was altered. The 152 heritage renders are unchanged. The drum
correction is 3 ms. The held DSP changes stay off.

## 1. Summary

| # | Review item | Outcome at this checkpoint |
|---|---|---|
| 1 | PB-008 sample clicking | **Root cause found and reproduced by measurement:** the sequencer replaces a sounding sample with no release, and the envelope cannot prevent it; the browser audition has no fade at all. Study prototype measured from 0.1 to 5 ms. Nothing changed in the product. PB_008_VOICE_REPLACEMENT_EVIDENCE.md |
| 2 | PF-007 per-step fade-out | Command mapping and behaviour written for review (EFx in milliseconds, E3x in ticks). Not implemented. PF_007_FADE_COMMAND_SPEC.md |
| 3 | 808 / 909 | No change; 3 ms kept. The four kinds of transient separated from the existing study (section 7 of the PB-008 document) |
| 4 | Amiga 8-bit | Investigated across device rates, settings, live against offline. **Not reproduced.** Kept open |
| 5 | PF-020 MP3 | Implementation specification written. Not implemented; blocked on the owner's final approval. PF_020_MP3_IMPLEMENTATION_SPEC.md |
| 6 | PF-018 plug-in windows | BACK from the plug-in page and the EQ / FX page now has automated checks. Fitting unchanged; native testing still needed |
| 7 | GUI | POLAR Block title corrected; three further faults found in the review and corrected or reported (section 4) |
| 8 | PR-AUD-001 | Prototype, separate from the product: the lock reproduces 24 ms waits under load; an edit queue meets every listed requirement on the model. Open. PR_AUD_001_PROTOTYPE.md |
| 9 | Intermittent heap growth | Not reproduced in 45 instrumented runs; **not classified**. The test and its threshold are unchanged. A different timing check failed once (section 6) |
| 10 | Regression, native build | All automated regression passed on Linux. The one consolidated macOS + Windows build was requested but **had not started** when this was written (section 8) |
| 11 | Register | The owner's audio findings are under the existing PB-008 and PF-007 entries. 45 items, none added, none removed or renumbered |

## 2. PB-008 — in brief (the full account is in its own document)

- **Root cause.** A track has one sample voice. A new note takes it at once: the old sample stops where it is and the amp
  envelope restarts from zero. Measured, CLEAN, sustained bass: the cut is a step 138 times the sound's own and a click at
  −30.1 dB, **identical with the envelope on or off**. Note-off cuts when the envelope is off and releases when it is on.
  Keyboard audition behaves like note-off (the owner's "envelope removes the audition click": 20.4× off, 1.00× on). The
  sample browser's player has no fade anywhere: 104×, −28.1 dB on stop, change or pause.
- **Source findings.** `triggerNoteInner`, `releaseVoice` ("classic tracker: OFF cuts"), `jamNoteOn`, `stop`, and the
  processor's `startPreview / stopPreview`. These paths are byte-identical to Private Beta 1.
- **Before and after** (study prototype, raised cosine): cut −30.1 dB → 0.5 ms −63.9 dB → 1 ms −72.9 dB → 2 ms −81.8 dB
  → 5 ms −90.9 dB. The incoming note is the same to 3e-8 and starts on the same sample. Peak build-up in the worst
  in-phase case: 0 dB up to 0.5 ms, +0.95 dB at 1 ms, +3.2 dB at 2 ms, +4.8 dB at 5 ms. No allocation; block size makes no
  difference; interrupted tails are bounded.
- **Listening files:** `evidence/beta3_1_cp3_2026-12-09/listening/`, 22 WAVs in today / with-tail pairs.
- **Candidate for review, not a decision:** 1 ms raised cosine, CLEAN only, optional, off by default.

## 3. Amiga 8-bit (PB-009)

Tool `prv_amiga8_study`; output in the evidence folder. Nine setups (A500, A1200, A4000, CLEAN; STEPPED, smooth, LED,
8CH GRIT, volume 32, envelope on), four materials, five device rates (44.1 to 192 kHz):

- Level moves with the device rate by at most **0.08 dB**.
- The 4–10 kHz share moves by at most 0.9 dB (1.7 dB with 8CH GRIT on a bass loop).
- The 8-bit residue moves by 0.3 dB or less (2.3 dB with 8CH GRIT on the bass loop across the whole range; 0.2 dB between
  44.1 and 48 kHz).
- **Live against offline:** 81 comparisons (9 setups × 3 rates × block sizes 64 / 256 / 1024): not one sample differs.
- The envelope and a volume below 64 change nothing about the 8-bit character beyond their own level.

So neither the device rate, the block size, nor live playback against a render explains a deterioration. What the
settings do is large and intended (LED takes 10 dB off 4–10 kHz; 8CH GRIT adds a residue at −33 dB on drums) — a setting
that differs from the one the owner remembers remains the most likely explanation, and cannot be checked from here.
Needed: the song, the bottom-row settings, the device rate, and a RENDER WAV from Beta 3 and from the build that sounded
right. **Not reproduced; open.**

## 4. GUI review

Looked at: MUTATOR (1180×760, 1440×940), POLAR (1440×940, 1920×1200), and original skins 0 (1180×760), 5 (1440×940) and
12 (1920×1200). Sheets in `evidence/beta3_1_cp3_2026-12-09/screens/`.

| Control | Seen |
|---|---|
| POLAR Block panel title | **Corrected.** "BLOCK - 4 BARS" is whole in POLAR at both sizes and in MUTATOR at both sizes |
| Transport dividers | Present and even in MUTATOR (1180×760) and POLAR (1440×940, 1920×1200); the original skins unchanged |
| Track banking (TRACKS 1-8 / 9-16) | Readable, with the active bank marked, in POLAR (1920×1200) and original skin 0 (1180×760); the other combinations were not looked at for this |
| Focus outline | Visible on SEQUENCE (POLAR, skin 0), ARRANGER (MUTATOR) and BLOCK (POLAR, MUTATOR, skins 0, 5 and 12) |
| Drag indicator | Destination marker and the status line ("MOVING POSITION 004 TO BEFORE POSITION 001 - LET GO TO DROP") seen in MUTATOR |
| Preset selector | **Corrected in the modern skins:** the name's room now follows the row (MUTATOR 1180×760 shows "CLASSIC REESE" whole; it was "CLASSIC RE"). **Not corrected in the original skins at the smallest window:** skin 0 at 1180×760 still shows "CLASSIC RE" — that row is full and the original skins' layout was not rearranged. Reported, for the owner's decision |
| AUTOSAVE OFF indicator | In the title in MUTATOR as at checkpoint 2; skin 0 at 1180×760 shows it in the status line ("AUTOSAVE OFF: NO COPIES ARE …", cut by the window edge as any long status is). Not re-inspected in every combination |
| Song Notes / Feedback Notes | **Corrected:** the explanatory line was cut off in every skin and size; it is now two lines, and a long folder path loses its beginning rather than the file's name |

Also seen, **not changed** and not introduced at this checkpoint: in original skins 5 and 12 in BIG VIEW the Block panel's
title reads "4 BARS" with the word BLOCK under the SCROLL key. The original skins' drawing code was not touched; whether
to correct it belongs with the owner (the original skins are to keep their appearance).

Protected: CHOPPAGE 25 of 25 skins pixel-identical. Original skins 0–20: mixer, effect editor and modulation pages
identical; the other seven views differ as at checkpoint 2 (approved features). The mixer was not redesigned.

Not looked at by eye: the other 18 original skins; the Heritage skins; any real screen. None of this is a substitute for
the owner's inspection.

## 5. PF-018

- New checks in `ui2_test` (8 checks): BACK on the plug-in page returns to the mixer or the sample page it was
  opened from, also after a visit to PARAMS; BACK on the EQ / FX page returns to the plug-in page or PARAMS it was opened
  from.
- Fitting: a hosted editor that reports itself resizable is resized natively to fit the screen; a fixed-size one is left
  at its own size with its title bar reachable. Scaling a fixed-size native editor from outside is not done.
- **Native testing with real AU / VST plug-ins has not happened** and is required.

## 6. The intermittent processor-test failure

- Original evidence kept: `evidence/beta3_1_2026-12-09/processor_test_intermittent_failure.txt` ("heap grew 128 bytes",
  PR-AUD-009 check, once in 13 runs).
- The check is **unchanged** (`grew <= 0`). It now records, while its window is open, every allocation in the whole
  process with the thread and a backtrace, and prints them if it fails.
- **45 further runs: the heap check passed 45 times; 0 allocations by any thread in the window each time.** So the three
  possibilities the review named (a background thread, a measurement artefact, a real audio-path allocation) are **not
  yet separated**. What can be said: in the 45 instrumented runs neither the audio thread nor any other thread allocated in the window;
  the 128 bytes of the original failure were seen by a process-wide heap figure, which any thread can move. The next occurrence, here or in CI, will
  name the thread and the call.
- **A different check failed once in those 45 runs:** PR-AUD-018, "the audio waited up to 4.333 ms" during a song
  replacement whose own work took 1.0 ms (limit 2 ms), while the machine was also compiling. Kept:
  `evidence/beta3_1_cp3_2026-12-09/processor_test_loop_failure_1_of_45.txt`. Not relaxed. It is the PR-AUD-001 mechanism
  (section 7), seen in a test.

## 7. PR-AUD-001

Prototype `prv_edit_queue_prototype`, using nothing from the product. Loaded machine, 6 890 blocks per scheme:

| | Lock (today) | Try-lock | Edit queue |
|---|---|---|---|
| Longest audio wait | 24.0 ms | 0.02 ms | 0.02 ms |
| Blocks without the sequencer | 0 | 1 640 | 0 |
| Rows skipped or doubled | 0 | 0 (late) | 0 |
| Song equal after edits, undo, redo | yes | yes | yes |
| Read after free / audio allocations | 0 / 0 | 0 / 0 | 0 / 0 |

The lock reproduces waits of the recorded size with holds of 2 ms or less: the holder is taken off the processor while
holding. A try-lock fails the review's conditions. An edit queue meets them on the model, with one lifetime rule the
prototype found by crashing without it. It would be a re-design of the editing layer, not a Beta 3.1 change. **The 18 ms
wait remains unresolved.** Options are in the document.

## 8. Regression and native build

Linux, branch `integration/beta-3.1`:

| Check | Result |
|---|---|
| ctest (18 tests, without the profile label) | 18 / 18 passed |
| Heritage baseline | 152 / 152 unchanged (also with the study code present and off) |
| PB-002 keyboard-focus checks | passed (ctest app.pb002) |
| ui2_test | 703 / 703 (695 at checkpoint 2, plus 8 PF-018 checks) |
| CHOPPAGE, 25 skins | 25 / 25 pixel-identical |
| Original skins 0–20 | as checkpoint 2: 3 views identical, 7 differ (approved features) |
| Song format | unchanged at this checkpoint (v37 / v38 / v39 as at checkpoint 2); older-format writing and backups untouched |
| Processor test, 45 extra runs | 44 passed; 1 failed on the PR-AUD-018 timing check (section 6) |

**Native build.** Checkpoints 1 to 3 had never been compiled on macOS or Windows. This checkpoint is the first judged
suitable for owner testing (Phase A and C complete in automated terms, GUI corrections in, sound unchanged), so `integration/beta-3.1` was pushed at commit 5239de1 (19:25 UTC), which is what starts the one consolidated macOS +
Windows build. **No build run had appeared 12 minutes later** (checked four times; the last Build run listed is still Beta 3's,
48192702517). The cause is not known from here. Engineering did not start it another way: the build can be started by the
owner from Actions > Build > Run workflow on `integration/beta-3.1`, or it will be looked for again at the next session.
**Native status: not built, not run on macOS or Windows.** The study tools are not part of that build.

## 9. Remaining limitations

1. No real percussion, breaks or owner samples in the PB-008 study; no Ableton Simpler comparison; the owner has not
   listened to the files.
2. DSP-Lab has not reviewed any of it. Engineering may not write to the DSP-Lab repository; the submission is the
   documents and evidence on this branch.
3. PB-002: **native macOS keyboard testing is mandatory and has not happened.**
4. PF-018: native testing with real plug-ins has not happened.
5. PB-009 not reproduced. The intermittent heap growth not classified. The 18 ms wait not explained in the app.
6. PF-007 and PF-020 are specifications awaiting review and approval.
7. Visual review covered 7 skin-and-size combinations on Linux renders, not a real display.

## 10. Beta 3.1 release readiness

**Not ready to be called a release candidate.** Ready for owner testing of Phase A and Phase C as a test build.

| Needed before a Beta 3.1 candidate | State |
|---|---|
| Native macOS + Windows build green | **not built yet** (section 8) |
| PB-002 native keyboard test by the owner | outstanding |
| Owner's acceptance of ARRANGER drag / selection, banking, naming, FX editor, Phase C features | outstanding |
| Independent verification (ChatGPT) of checkpoints 1–3 | outstanding |
| Decision on PB-008 (after DSP-Lab and listening) — or an explicit decision to ship 3.1 with the sound unchanged | outstanding |
| PF-020: approval, or deferral out of 3.1 | outstanding |
| PF-007: review of the specification, or deferral | outstanding |

