# Twisted Tracker — Beta 3.1, checkpoint 4

9 December 2026. Written by engineering (Claude) in answer to "Twisted Tracker — Checkpoint 3 Review and Next Development
Instructions" and the POLAR Design A Revision 2 package. Engineering does not certify its own work: every figure here is
engineering's own measurement on Linux. ChatGPT's independent review and the owner's acceptance remain mandatory, and
nothing an owner reported is called resolved because a test passes.

**The app's sound is unchanged.** No production DSP was altered; the 152 heritage renders are unchanged; the drum
correction is 3 ms; the held DSP changes stay off.

## 1. Summary

| Item | Outcome |
|---|---|
| POLAR Design A revision 2 (new register entry PG-015) | **Implemented on POLAR only.** The banks are in the transport row, the bottom row has straight-sided keys, and there is a MASTER dial with stacked meters, an AUDIO dropdown and the grouped menu. Every track control is kept. Pattern height at 1440 × 940: +102 px (8 tracks), +135 px (9–16 tracks); 17.5 → 23.6 rows. Eight deviations listed for review. POLAR_DESIGN_A_R2_IMPLEMENTATION.md |
| PB-008: 0.5 ms outgoing release, evaluated first | 4 032 renders. At 0.5 ms the incoming note is untouched in every render and kick / snare peaks are unchanged. The click is gone above ~200 Hz, but a sub-bass keeps an edge. PB_008 section 9 |
| PF-007: EFx / E3x | Mapping reviewed before implementation. Two additions: SAVE MOD must drop both, and the import marker is required. Not implemented. PF_007 section 7 |
| PF-020: MP3 | Kept pending licensing approval. Nothing implemented; the menu shows Export MP3 disabled, "planned" |
| PR-AUD-001 | Try-lock **rejected** and recorded. Edit queue developed further, separately (whole-block edits, bursts). Nothing integrated. PR_AUD_001 section 6 |
| Native build | **Checked before anything else, and not triggered**: the checkpoint 3 build never started (section 5) |
| Regression (Linux) | ctest 18/18, heritage 152/152 unchanged, GUI test 760/760, CHOPPAGE 25/25 pixel-identical, MUTATOR and original skins pixel-identical to checkpoint 3 |

## 2. POLAR Design A revision 2

Details, deviations, measurements, screenshots and tests are in `POLAR_DESIGN_A_R2_IMPLEMENTATION.md`. In brief:

- **Kept, as instructed:** track M / S, AUTO and its slider, track names and colours, activity LEDs, meters, all pattern
  columns, scrolling, add-track, the spectrum, the panels, view and grid selectors. Also the corrected Block title, the
  preset-name room, the notes-panel hints and the transport dividers.
- **The mixer and CHOPPAGE are not touched** (CHOPPAGE 25 / 25 pixel-identical).
- **Banks in the transport row, never their own row:** 1–8 / 9–16, or in BIG VIEW 1–4 … 13–16. Checked at five window
  sizes from 1100 × 940 to 2560 × 1440.
- **Height recovered**, in window pixels, measured from the layout itself:

  | Window | 8 tracks | 9–16 tracks | Rows (16 tracks, SCROLL) |
  |---|---|---|---|
  | 1280 × 800 | +92 | +120 | 15.3 → 21.3 |
  | 1440 × 940 | +102 | +135 | 17.5 → 23.6 |
  | 1920 × 1200 | +130 | +174 | 17.5 → 23.6 |

  VIEW FULL now fits the whole 64-line block. In the reference's own 760 × 494 units the gain is 54 (bottom rows) and 71
  (with the bank row). The 80–100 units the specification hoped for from the bottom rows alone is more than those three
  rows occupied (86 units).
- **Deviations for the owner's review** (section 3 of that document): the status read-out is in the title row; AUTOSAVE
  OFF is left of the song; Interface Size is a submenu; existing commands added to the menu (Help, All Commands, Follow
  System Output, Track Scopes, Undo / Redo); no bank keys when every track is on the page; POLAR's VIEW dropdown is 14 units
  wider (found clipped as "VIEW FUL"); the active bank is in POLAR's hot colour; at 1 100 px wide one bottom key (REC AUTO)
  goes into MORE (all fourteen shown from 1 180 px).
- **New function:** Recent Projects (the last ten songs opened or saved; only files that still exist).
- **Not done:** seeing it on a real screen (Linux renders only); the pop-up menus as on-screen windows; MUTATOR and the
  other skins (by instruction, until the owner has reviewed POLAR).

## 3. PB-008 — the 0.5 ms outgoing release

Full account in `PB_008_VOICE_REPLACEMENT_EVIDENCE.md` section 9. CLEAN, synthetic material. The old tone (41 Hz–1 kHz)
was cut at 24 points of its cycle under a kick, a snare, a hi-hat or its own retrigger: 576 renders per length.

- **Exact in every render, every length:** identical before the cut and after the fade. In between, the output differs
  from today only by the old sound times a gain that falls from 1 to 0. So the incoming note's samples and its start are
  today's.
- **0.5 ms raised cosine:**
  - Kick and snare sample peaks unchanged (0.00 dB); the level over the first 2 ms rises by +0.8 / +1.2 dB.
  - The click is removed where the old sound is above about 200 Hz, and reduced by about 34 dB below that.
  - **A 41–55 Hz sub still ends 16–24 dB above its own edge.**
- **1 ms:** the sub edge is 9 dB lower still. In return, kick peaks rise +0.7 dB and snare peaks +2.9 dB, and the overlap
  lasts longer.
- A sound that peaks in its first samples (hi-hat, an in-phase retrigger) gains +5.5 dB of sample peak at **every** length.
  That is the price of not cutting.
- The first run's three metrics were wrong (an onset check, an absolute click level, a peak reference). They were found
  and corrected before reporting, and that output is kept.
- Still needed:
  - real drums, breaks and basses;
  - an Ableton Simpler comparison;
  - the owner's listening (pairs in `listening_half_ms/`);
  - DSP-Lab's review (submission addendum written).

## 4. PF-007, PF-020, PR-AUD-001

- **PF-007:** E3 and EF are confirmed unused by this player. The review found two things the proposal lacked:
  - SAVE MOD would write the commands into a MOD, where ProTracker reads **EFx as invert loop, which rewrites sample data
    as it plays**. The export must leave them out.
  - A ProTracker module containing E3x / EFx would start fading after import, so the song marker is required, not
    optional.

  The mapping still awaits the owner's and the reviewer's decision.
- **PF-020:** unchanged; blocked on licensing approval.
- **PR-AUD-001:** the try-lock rejection is recorded in the issue register. The edit-queue prototype, extended:
  - waits under load: 0.02 ms, against 27 ms for today's lock;
  - 809 whole-block edits, none heard half-applied;
  - 42 000 burst edits, all arrived in order, with the message thread waiting and the audio never.

  It also showed a design rule for any real version: one user action must travel as one object (a 3 000-edit burst takes
  about 140 ms to be heard in full). The 18 ms wait in the app is still not explained in the app itself. Nothing was
  integrated.

## 5. Native build status

Checked first, as instructed, before triggering anything:
- **No build run exists for either checkpoint 3 commit** (5239de1, cc9c6f7): GitHub's run list for those commits is
  empty.
- The Build workflow is active, and the 5239de1 push changed 12 files outside `docs/`.
- The repository's Actions settings cannot be read through this environment's proxy, so the cause is unknown.

Engineering therefore did **not** push to a building branch again: checkpoint 4 is on `b3.1/checkpoint-4`, which does not
build. One consolidated macOS + Windows build of checkpoint 4 can be started by the owner, without new infrastructure,
from Actions > Build > Run workflow on `b3.1/checkpoint-4`. **Nothing from Beta 3.1 has yet been built or run on macOS or
Windows.** Native keyboard testing (PB-002), native plug-in sizing (PF-018) and the owner's listening remain outstanding.

## 6. Regression (Linux, branch b3.1/checkpoint-4)

| Check | Result |
|---|---|
| ctest (18 tests, without the profile label) | 18 / 18 passed |
| Heritage baseline | 152 / 152 unchanged |
| PB-002 keyboard-focus checks (app.pb002) | passed |
| GUI test (ui2_test) | 760 / 760 (703 at checkpoint 3, plus 57 POLAR revision 2 checks). Two existing checks now check the moved controls under POLAR (POLAR document section 6) |
| CHOPPAGE, 25 skins | 25 / 25 pixel-identical |
| Original skins 0–20 against Beta 1.1 | as at checkpoints 2 and 3: 3 views identical, 7 differ (approved features) |
| Original skins 0, 5, 12 and MUTATOR against checkpoint 3, at the checkpoint 3 sizes | pixel-identical in every view, except the two notes panels (checkpoint 3's own two-line hint fix, and time-stamped entries) |
| Song format | unchanged |

## 7. Remaining limitations

1. Nothing from Beta 3.1 has been built for macOS or Windows; nothing seen on a real screen or heard on the owner's system.
2. POLAR revision 2 needs the owner's review before any wider rollout, and its eight deviations need decisions.
3. PB-008: synthetic material only; no Ableton comparison; no DSP-Lab review; the sub-bass edge at 0.5 ms is an open
   question. The browser-audition path still has no fade at all.
4. PF-007 and PF-020 are specifications awaiting decisions.
5. PB-009 (Amiga 8-bit) is not reproduced and remains open; no heritage change was made. The intermittent heap growth is
   not classified, and its evidence is kept.
6. PR-AUD-001 remains open; the edit queue is a model.

## 8. Beta 3.1 release readiness

**Not a release candidate.** The work is ready for the owner's review of POLAR revision 2 (screenshots) and, once a
native build exists, for owner testing.

Before a candidate:
- a native build that is green;
- the owner's native PB-002 keyboard test;
- the owner's acceptance of Phase A, Phase C and POLAR revision 2;
- independent verification of checkpoints 1–4;
- a decision on PB-008 after DSP-Lab and listening, or to ship 3.1 with the sound unchanged;
- PF-007 and PF-020 decided or deferred.
