# Production Workflow item 24 (PF-042) — non-destructive note mute (option A): package report

Date: 24 Dec 2026 · Branch `pw/mod-v4` (code `74e7e54`) · Owner approval: docs/tasks/PW4_AUTH_MOD_V4_CONTINUATION_2026-12-23.md ("Item 24: Approve option A, non-destructive note muting. Suppress the muted note and its associated effect commands.") · Proposal: PW_WP1_NOTE_MUTE_TRIPLETS_PROPOSAL.md. Linux only; nothing built natively.

## 1. What was implemented

- **The data:** a muted note keeps its pitch with the top bit set (129-224; `kNoteMuted`, `noteMuted`, `pitchOf`, `Cell::muted()` in Song.h). Copy, paste, Alt+drag, clone, undo and block operations carry it with the cell.
- **Playback: the muted cell plays nothing.** That covers its note, its instrument number and both effect commands:
  - Player rows (`plays[]`): a muted note doesn't close a throw ("until the next note"), and a LAYER doesn't take it;
  - instrument phrases;
  - the song timeline (its F / B / D / E commands don't count, so the timeline still equals the Player);
  - the bounce scans: a muted cell is not a note, and its number doesn't change the track's instrument;
  - the MOD export, where it is written empty.
- **The file:** a song holding a muted note is saved at v43 with the REQUIRED chunk `NMUT` (layout 1, the count). Every other song saves byte for byte as before.
  - The count must match the blocks, and a duplicate or a mismatch is refused as damaged.
  - An earlier build refuses the song ("needs a newer version") rather than losing the notes.
  - Muted values without NMUT read as nothing, as any note past B-7 always did.
- **The editor:**
  - **MUTE / UNMUTE THE NOTES** in the highlight's right-click menu, and `Cmd+Shift+U`: the highlighted notes, or the one under the cursor, are muted; when all are muted already, they are unmuted. An OFF and a command alone are untouched. One undo step.
  - **MUTE THIS NOTE** / **UNMUTE THIS NOTE** in a single note's right-click menu.
  - Muted notes are drawn dimmed and struck through, and their commands dimmed. TRANSPOSE moves a muted note's pitch and keeps it muted. `noteName` shows the pitch.

## 2. Tests (Linux, idle)

- **FileTest COMPAT-030:**
  - no NMUT without a muted note;
  - two muted notes: v43, read back, saved again byte for byte;
  - an earlier reader refuses;
  - a wrong count, or NMUT marked optional: refused as damaged;
  - no NMUT: the values read as nothing and the rest of the cell is kept.

  File tests ALL PASSED.
- **EngineTest `notemute`:** a muted note with C10 and F03 renders sample for sample like the cell emptied, and its timeline is the same (15.6643 s). Unmuted (the planted control), the render differs and the timeline is 8.5521 s. Heritage 152 / 152 unchanged; songops, modgolden, timeline and songjump: 0 failed; the full engine suite passed.
- **ui2_test `mute24`:**
  - the key on a highlight (OFF and commands untouched), one undo step, transpose of muted notes, unmute, undo;
  - the single note.

  Full run: 1975 / 1978. The 3 failures were in `patternLanes`: its notes'-menu checks expected exactly 14 answers, and TRIPLETS... (item 27) and MUTE / UNMUTE THE NOTES (item 24) are now appended after them. The check now counts 16 and verifies both new answers, with the earlier ones where they were. `patternLanes` rerun: 19 / 19. The failing log is kept (`docs/engineering/evidence/pw_item24_2026-12-24/`).

## 3. Owner checklist (new)

| # | Do this | Expected |
|---|---|---|
| 1 | Highlight some notes and press Cmd+Shift+U (or right-click: MUTE / UNMUTE THE NOTES) | Drawn dimmed and struck through. Silent when played, and their commands do nothing |
| 2 | Press Cmd+Shift+U again | They play again |
| 3 | Save, then open the song in PW.4 | PW.4 refuses it ("needs a newer version"). It opens here with the notes still muted |
