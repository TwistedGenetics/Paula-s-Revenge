# Twisted Tracker Beta 3.1 — engineering checkpoint 2: ARRANGER corrections, Phase C, audio design, PR-AUD-001

9 December 2026. Written by engineering (Claude), in answer to the *Beta 3.1 Checkpoint 1 Engineering Response*.

**Nothing here is independently verified or owner-confirmed. Nothing was built or run on macOS or Windows; no CI build was
started; no packages were prepared. No owner-reported issue is marked resolved.** Private Beta 3 and the earlier betas are
untouched.

Branch: `b3.1/checkpoint-2` (does not start a CI build).

## 1. ARRANGER — the outstanding corrections

The checkpoint 1 report said selection and drag were Beta 3's, unchanged. That was true and was the fault: the owner's
report about them had not reached engineering in the first handover.

**Reproduced, by the code.** In Beta 3 and at checkpoint 1, a press-and-drag on a block that was not already highlighted
drew a highlight; it did not move anything. A block only moved if it was highlighted first — and in the SEQUENCE list only
if the drag then started on the position number. A click in the ARRANGER's header took the whole section.

**Now, the same in the ARRANGER and the SEQUENCE list:**

| Action | Result |
|---|---|
| Click a block | That position alone. Any other highlight is dropped |
| Drag a block | It **moves**. No need to highlight it first |
| Drag a block inside a highlight | The whole highlight moves |
| Drag along the position numbers | Highlights a range |
| Shift-click | Extends the highlight |
| Click a marker's name (ARRANGER) | Its whole section |
| Let go on itself | Nothing moves, no undo step |

- **Destination:** a bar in the skin's highlight colour with an arrowhead at each end and a dark edge, so it shows on any
  clip colour. The status line says where the drop will go.
- **Scrolling while dragging:** held at or past an edge, the strip (or list) scrolls at a steady pace, faster further out.
  It used to move one column for each mouse movement, so it stopped when the hand did.
- **Markers and inline renaming** are as at checkpoint 1 (new marker from a highlight, new marker where double-clicked,
  rename on a name; block names edited in place in both).
- SONG VIEW stays removed.

Register: PF-017. Tests: new checks for each row of the table, in both places, on three skins. **Not tried with a real mouse.** Dragging is exactly the kind
of thing a test rig passes and a hand rejects; this needs the owner's hand on it.

## 2. Keyboard focus

- Section-specific focus is kept. INSTRUMENTS stays a picker, as agreed: Delete after choosing an instrument is the
  pattern's and never clears the instrument (tested).
- **A second lock added.** While a side section has the keyboard, the pattern itself now refuses *every* key, however the
  key reaches it. Test: eight destructive keys (Delete, Backspace, Shift+Delete, Cmd+X, Cmd+V, Insert, a note, a digit)
  sent straight at the pattern with SEQUENCE and then BLOCK focused — the pattern, the song and the blocks are untouched.
- The PB-002 test is now 17 checks, all passing.
- **Native macOS keyboard testing has not been done.** Engineering has no Mac. PB-002 is not accepted and is not claimed
  to be. A script for the owner's check is in section 8.

## 3. Phase C

| Item | State | What was done |
|---|---|---|
| **PG-014** transport dividers | Implemented | Thin vertical lines between BPM, SPD, OCT, STEP and each side of the group, on MUTATOR and POLAR. Nothing moved. The 21 original skins already box each read-out and are untouched |
| **PF-011** synth presets | Implemented, with limits | `<` **NAME** `>` in a built-in synth's title row. Name of the loaded preset (`MY …` for yours, `*` when changed). Arrows step through the synth's own then yours, loaded at once. SAVE PRESET / SAVE PRESET AS in the list |
| **PF-018** plug-in windows, Back | **Partly** | BACK beside CLOSE on the plug-in page and the docked view. An oversized plug-in window is brought on screen. Third-party editors are **not** shown inside the app window (below) |
| **PF-019** autosave switch | Implemented | File menu (ticked) and the command list. The title says AUTOSAVE OFF while it is off. Crash recovery untouched |
| **PF-020** MP3 export | **Not implemented — blocked on a decision** | Licensing review written: `PF_020_MP3_LICENSING_REVIEW.md` |
| **PF-021** song notes | Implemented | A notepad over the page, kept in the song. File version 39, only for a song that has notes |
| **PF-022** feedback notes | Implemented | A second notepad, one file for the whole app. + BUG / + FEATURE / + GUI entries, COPY ALL, EXPORT TO DESKTOP |

### PF-011 limits
- The name shows 10 characters (7 when the row is tight); the tip has it whole.
- Which preset is loaded is remembered for the session, otherwise found by comparing the controls. It is not stored in
  the song.
- SAVE and SAVE AS are in the list, not keys of their own: the title row has no room, and a new row would move every
  synth panel in every skin.
- "Live auditioning": the preset is in the synth the moment the arrow is pressed, so the next note or the playing song
  uses it. No note is played for you.
- Hosted AU / VST plug-ins keep their own preset handling.

### PF-018 — what is not done, and why
A hosted AU / VST editor is the plug-in's own native view. Scaling it from outside blurs it or moves its click targets off
what is drawn, and a native view does not clip inside a scrolling area. The docked view already fits CHOPPAGE because that
editor is drawn by the app itself. Doing the same for third-party plug-ins needs a prototype on a Mac with real plug-ins.
**None of the plug-in window code can be run on the Linux test machine.** The EQ / FX page already had BACK.

### PF-021 — compatibility
- A song **without** notes is saved exactly as before (version 37, or 38 with track names) and opens in the earlier betas.
- A song **with** notes is version 39. Beta 1, 2 and 3 will not open it. The app says so when the first note is typed and
  again when saving; a save that would replace an older-format file keeps the original beside it as
  `<name> (before notes).prv`.
- Older songs open unchanged (COMPAT-001, -002, -003).

### PF-022 — independence
The feedback file is in the app's data folder (`Feedback Notes.txt`, beside the settings and logs). Nothing of it is in any
song; the test changes song and finds it as it was.

### PF-020 — decision needed
Recommended: bundle the `lame` program (LGPL) as a separate executable the app runs. Needs the owner's agreement to ship an
LGPL component with its notices, a source for a pinned LAME release that CI can reach, and a native test.

## 4. Audio engineering (no DSP changed; 3 ms kept)

- **Passed on:** `DSP_LAB_SUBMISSION_BETA_3_1_AUDIO.md` gathers the evidence, the four subjects and how to reproduce them.
  Engineering did not write into the DSP-Lab repository: its standing rules forbid changing other repositories without
  explicit authorisation. If it should be filed there, say so and where.
- **Design for review:** `ANTICLICK_DESIGN_PROPOSAL.md` — an optional CLEAN-only anti-click (fade-in at a trigger; the cut
  note fading under the new one) and PF-007 as a per-step fade-out pattern command, with a measurement plan. Not
  implemented, as instructed.
- No new measurements since checkpoint 1. The owner's songs, samples and settings for the three reports are still needed.

## 5. PR-AUD-001 — lock contention, investigated

The Beta 3 soak recorded one 18 ms audio wait at an UNDO.

- **Measured since:** the lock profile, 60 rounds on the idle VM (`evidence/…/lockprofile_60_rounds_linux.txt`). An undo of
  an instrument step is at most **2.0 ms** for the whole call; of a mixer step **1.4 ms**; a pattern cell **0.002 ms**.
  No audio wait was recorded in any of them.
- **The same run shows what the VM does to a hold:** the test's reconstruction of the old copy-inside-the-lock pattern is
  16 ms at the median and **71 ms** at worst — four times longer, with nothing else changed.
- **Reading:** an undo holds the lock for 1–2 ms; the VM sometimes stretches a hold several times over. 18 ms fits that.
  It is not proof: the event was not reproduced, and a block-step undo is not in the profile.
- **The structural cause is unchanged and is the real finding:** one spin lock is shared by the audio thread and the
  interface. Whenever the interface thread is descheduled while holding it, the audio waits — on any machine.
- **Options, none started (they change the audio thread and need review):**
  1. The audio thread *tries* the lock and, when it can't have it, plays the block from the state it last had. Smallest change.
  2. Edits are queued to the audio thread instead of made under a lock. Largest change; the proper answer.
  3. Keep the lock, shorten the two longest holds further (instrument undo, song open). Helps, does not remove the cause.
- Recommendation: option 1 as a prototype with measurements, for review before anything ships.

## 6. Visual inspection

Looked at by engineering, as screenshots at 1440 × 940 (`evidence/beta3_1_2026-12-09/screens/`):

| What | MUTATOR | POLAR | Original skin 0 |
|---|---|---|---|
| TRACKS bar, normal view (1-8 / 9-16) | Clear, large, the page shown lit | — | — |
| TRACKS bar, BIG VIEW (four banks) | — | Clear | — |
| Focus outline (SEQUENCE, BLOCK, ARRANGER) | Visible, thin | Visible | — |
| Transport dividers | Visible, subtle; close to the SPD / OCT / STEP labels | Same | Not applied |
| Drag destination marker | Clear | — | — |
| Notes panels | — | — | Readable, large text |

Found while looking, and corrected: **tracks 10–16 showed only "1"** in the modern header when eight are shown side by
side (two digits did not fit). They are now set narrower so the whole number shows.

Found and **not** corrected: on POLAR the BLOCK panel's title ("BLOCK - 4 BARS") is cut off by the SCROLL key. It was
there in Beta 3.

Not looked at: the focus outline and TRACKS bar on the other 20 original skins; the preset control; the AUTOSAVE OFF
indicator; anything at other window sizes.

## 7. Validation (Linux, headless, development build)

| Check | Result |
|---|---|
| ctest, 18 tests | **18 / 18** |
| Heritage audio baseline | **152 cases, 0 changed** |
| ui2_test | **695 / 695** |
| PB-002 defect test | **17 / 17** |
| Project compatibility (v37, v38, v39) | passes |
| CHOPPAGE panel, skins 0–24 | **25 / 25 pixel-identical** |
| Retro skins 0–20 against Beta 1.1 | mixer, effect editor, modulation identical in all 21; the other 7 views differ in every skin (approved features). Not pixel-audited view by view |
| Paste to Block, track views, page looping, purges | their tests pass, unchanged |

**One intermittent failure, not concealed.** `app.processor` failed once in 13 runs today: the check that a hosted
plug-in's MIDI path makes no heap growth read 128 bytes. The other 12 runs read 0, and the same test's count of
allocations on that path was 0 in the failing run too. The measure is process-wide, so a 128-byte allocation on another
thread in that window would do it. The code under test was not changed in Beta 3.1. **Cause not established**; the failing
output is kept (`processor_test_intermittent_failure.txt`). It was not seen in earlier checkpoints' runs.

## 8. For the owner's Mac: the PB-002 check

1. Put a note in the pattern and leave the cursor on it.
2. Click a row in the SEQUENCE list. A thin outline appears round the panel. Press **Delete**. *Expected: that position
   leaves the song; the note is still there.* Cmd+Z brings the position back.
3. Click in the BLOCK panel. Press **Delete**, then **fn+Delete**. *Expected each time: a question about deleting the
   block; the note is still there.* Choose CANCEL.
4. With ARRANGER open, click a clip, press **Delete**. *Expected: as 2.*
5. Type a note letter while any of those is outlined. *Expected: nothing is written; the status line says where the
   keyboard is.*
6. Click the pattern. The outline goes. Press **Delete**. *Expected: the note is deleted.*
7. Click an instrument, then press **Delete**. *Expected: the note under the cursor is deleted; the instrument is not.*

## 9. Not done

- No macOS or Windows build or test. One consolidated build of both is the next step once this checkpoint is accepted.
- PF-020 MP3 export; third-party plug-in editors inside the window (PF-018); PF-007 and the CLEAN anti-click (design only).
- PR-AUD-001: investigated, no fix.
- NOTES has no key on the main window: it is in the File and Help menus and the command list (☰ / Cmd+K).
- The SONG VIEW page's source is still in the tree, unreachable.
- PG-007 skin modernisation: not started, as instructed.
