# Twisted Tracker Beta 3.1 — engineering checkpoint 1: Phase A corrections and Phase B evidence

9 December 2026. Written by engineering (Claude), in answer to the *Beta 3.1 Owner Testing Handover*.

**Nothing here is independently verified or owner-confirmed. Nothing was built or run on macOS or Windows. No packages
were prepared.** Private Beta 3 (`release/private-beta-3`, built at `e638d0b`) and the earlier betas are untouched.

Branch: `b3.1/checkpoint-1` (does not start a CI build). It starts from the Beta 3 source, without the release label.

## Phase A — what was reported, whether it was reproduced, what was done

| # | Report | Reproduced? | Now | Register |
|---|---|---|---|---|
| 1 | Delete in the Block section deletes notes elsewhere | **Yes.** Beta 3 passed Delete on to the pattern from the SEQUENCE list and the ARRANGER, and the BLOCK section never took the keyboard. Beta 3's own test asserted it. The Beta 3 rule was wrong. | Section-specific focus, below | PB-002 (reopened) |
| 2 | SONG VIEW not wanted; marker click jumps to the previous section | **Yes** (the marker) | SONG VIEW consolidated into the ARRANGER, below | PF-017 |
| 3 | Track bank controls hard to see on MUTATOR / POLAR | **Yes**: a 12.5-point muted "1-8 / 16" with no sign it could be clicked | A TRACKS bar over the pattern, every skin | PG-013 |
| 3 | The view resizes during page looping | **Yes**, all skins: the rows were sized from what the command help left, and the help shows only on FX columns | The help's room is kept in block views | PB-007 |
| 4 | Double-clicking block names does nothing | **Yes** in the SEQUENCE list and the ARRANGER (only the BLOCK title could be edited) | Edited in place in all three | PG-002 (reopened) |
| 4 | Automatic capitalisation not working | **Not reproduced** as a failure of the Beta 3 rule. Two things would look like it: the capital appeared only after Return, and a name that already had a capital got none for added words | The capital goes in as you type | PG-004 (reopened) |
| 5 | Double-click an FX command to edit it | **Yes**: a double-click below the headers did nothing | Opens the editor on that command with its value | PF-012 (addition) |

### 1. Keyboard focus (PB-002)

- A click in the **SEQUENCE list**, the **ARRANGER** or the **BLOCK section** gives that section the keyboard. A thin line
  in the skin's highlight colour goes round it. Nothing is drawn while the page has the keyboard, so the default screen
  is as it was.
- **SEQUENCE / ARRANGER:** Delete and Backspace take the highlighted position(s) out of the song. Positions only: every
  block is kept. Cut, copy, paste, duplicate and the arrows work there as before.
- **BLOCK:** Delete *asks* before deleting the block itself, says how many positions play it, and says where to go to
  take a position out instead. Copy, cut, paste and the arrows work on blocks.
- A key the focused section does not use **stops at the window**. Nothing reaches the pattern. Play, undo and save still
  work from anywhere.
- Return, Esc, or a click in the pattern gives the keyboard back to the page.
- Every removal is one undo step; redo works.

**A decision engineering took, for the owner to confirm.** The **INSTRUMENTS list stays a picker**: choosing an instrument
leaves the keyboard with the pattern, so notes can be typed straight after. Delete there is the pattern's and never
clears the instrument. Making it a focus section like the others would mean clicking the pattern again after every
instrument change.

**A consequence to know about.** After a click in the SEQUENCE list or the ARRANGER, note keys do nothing until the
pattern is clicked (or Return / Esc pressed). The status line says so. In Beta 3 the next key went to the pattern.

### 2. ARRANGER and SONG VIEW (PF-017)

- **SONG VIEW is gone**: no key, no command-list entry. Anything that still asks for the page gets the pattern with the
  ARRANGER. Its source is still in the tree, unreachable, until this is accepted.
- **Header, three rows:** marker, position number, block name (the block's number when it has no name).
- **Markers:** highlight positions, click the marker row over them → a box for a new marker covering the highlight; the
  marker it was inside carries on after it. Double-click a marker's name to rename it. Double-click elsewhere in the
  marker row → a new marker *at that position* (the reported defect: Beta 3 opened the previous marker's name).
- **Block names:** double-click the name, the number or a clip.
- **New blocks:** a **+** cell after the last position; also in the right-click menu as before.
- **Scrolling:** a scroll bar under the clips (drag it, or click beside it for a page); Home, End, Page Up, Page Down.
- **SEQUENCE list:** a block's name and a marker's name are typed in their row (the marker was a dialog).
- Selection, drag and drop, cut / copy / paste / duplicate and the right-click menu are Beta 3's, unchanged, and the same
  in both places.

The ARRANGER is one text row taller for the block names, plus the scroll bar.

### 3. Sequencer views (PG-013, PB-007)

- **TRACKS bar**, in every skin, when the song has more tracks than a page: **1-8 / 9-16**, or in BIG VIEW
  **1-4, 5-8, 9-12, 13-16**, the page shown lit. No bar with 8 tracks or fewer in the normal view.
- **Block views no longer change size** as the cursor moves between note and FX columns or along the tracks.

### 4. Names (PG-002, PG-004)

- The capital goes in **as the letter is typed**, at the start of each word, in every name box — including a word added
  to a name that already has capitals ("VERSE" + " two" → "VERSE Two").
- **Override:** Backspace straight after an automatic capital removes it and leaves the rest of that name exactly as typed.
- The 21 retro skins and POLAR still show capitals only.

### 5. FX commands (PF-012)

Double-click a command in either FX column: the editor opens on that command with the cell's value, edited in place and
heard as it changes, also while the song plays. Esc puts the cell back.

## Phase B — audio (no DSP changed)

Full evidence: `PHASE_B_AUDIO_EVIDENCE.md`. In short:

| Report | Finding | Status |
|---|---|---|
| Clicking at the beginning of triggered samples | The engine adds **no** click to a sample that starts at zero (0.87–1.22× its own running step, every model). A sample that does not start at zero carries its own step (4–37×). A note that cuts a still-sounding note on its track is cut dead (9–45×), as on the hardware — in every model, CLEAN included. | Evidence gathered; which case the owner hears is not known (PB-008) |
| Remaining transients on the 808 and 909 | Every drum has its own attack by design (909 kick 0.175 of full scale). Re-hits add little beyond it (hand-off check 288 cases, worst 1.71×). Fast rolls are up to +4.7 dB louder; the per-drum proposal for that is still with DSP-Lab. | Not confirmed as a defect; which drum and when is not known (PB-005 / PB-006) |
| Suspected deterioration in Amiga 8-bit playback | **Not reproduced.** The player source is byte-identical to Private Beta 1; all 152 heritage reference renders are unchanged. | Needs the owner's song and settings, or two renders to compare (PB-009) |

3 ms kept. The Amiga, Akai and 8-bit models are not touched.

## Phase C — registered, not started

PG-014 transport dividers (Option A approved), PF-011 preset control (extended), PF-018 plug-in and EQ windows, PF-019
autosave control, PF-020 MP3 export (licence review first), PF-021 project notepad, PF-022 feedback notepad, PG-007 skin
modernisation (extended, not to delay 3.1). The register has 45 items; reopened reports were added to their existing
entries, not duplicated.

Two of these will need a decision before they start:
- **PF-021 project notepad** needs a new song-file section. As with track names, a song that has notes would not open in
  earlier betas.
- **PF-020 MP3**: the encoder's licence and how it is bundled has to be reviewed before any code.

## Validation (Linux, headless, development build)

| Check | Result |
|---|---|
| ctest, 18 tests | **18 / 18** |
| Heritage audio baseline | **152 cases, 0 changed** |
| PB-002 defect test, rewritten to the reopened definition | **16 / 16** |
| ui2_test | **623 / 623** (520 at Beta 3; 103 new or changed checks across skins 0, 21, 22) |
| CHOPPAGE panel, skins 0–24 | **25 / 25 pixel-identical** |
| Retro skins 0–20, 10 views each, against Beta 1.1 | mixer, effect editor and modulation identical in all 21; the other 7 views differ in every skin, now also by the missing SONG VIEW key. **Not pixel-audited view by view.** |
| Corrected Paste to Block, purges, project compatibility | their Beta 3 tests still pass, unchanged |

Evidence: `evidence/beta3_1_2026-12-09/`.

## What was not done, and limits

1. **Not run on macOS or Windows.** The owner's report is from macOS. The Mac's Delete key (Backspace to the program) and
   fn+Delete are both tested, but through the test rig, not a real keyboard and window. **This is the main risk in this
   checkpoint**: Beta 3's PB-002 also passed its tests.
2. **Not looked at on screen by engineering:** the focus outline and the TRACKS bar. The ARRANGER was looked at on MUTATOR
   and one retro skin.
3. Focus is section-specific for the three sections named. **Other pages** (mixer, sample editor, and so on) were not
   reviewed for the same kind of fall-through.
4. Cut in the BLOCK section uses the pattern's existing block cut.
5. The soak finding from the Beta 3 candidate (one 18 ms audio wait at an undo) is still open; nothing here addresses it.
6. Phase C not started. No DSP-Lab results have reached engineering.

## Next

On acceptance of this checkpoint: one push of `integration/beta-3.1` for the single macOS and Windows build, then the
owner's check of item 1 on a real Mac before anything else is built on it.
