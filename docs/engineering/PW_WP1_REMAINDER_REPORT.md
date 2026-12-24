# PW-WP1 remainder — items 21 (keys K1-K10) and 27 (selected-note triplets): package report

Date: 24 Dec 2026 · Branch `pw/mod-v4` (code `34402eb`) · Owner approval: docs/tasks/PW4_AUTH_MOD_V4_CONTINUATION_2026-12-23.md ("Approve keyboard shortcuts K1–K10 as proposed"; "Item 27: Implement selected-note triplets first. Retain independent per-track grids as an outstanding D7 requirement"). Linux only; nothing built natively.

## 1. Item 21: the keys K1-K10 (PW_WP1_SHORTCUT_AUDIT.md, as proposed)

| Key | Action |
|---|---|
| `Cmd+N` | NEW (it asks first) |
| `Cmd+L` | LOOP on / off (with nothing marked, LOOP's own "MARK A LOOP FIRST" is said) |
| `Cmd+Shift+D` | CLONE IN PLACE |
| `Cmd+I` | CHANGE INSTRUMENT... |
| `Cmd+Shift+F` | FILL... |
| `Cmd+J` | CONDITION... |
| `Cmd+Shift+I` | SOLO the selected instrument |
| `Cmd+Shift+M` / `Cmd+Shift+O` | MUTE / SOLO the cursor's track |
| `Cmd+0` | ARRANGER |
| `Cmd+Shift+2` | MODULATION |

- The keys are handled window-wide in `PaulaEditor::keyPressed`. CHANGE INSTRUMENT, FILL and CONDITION work on the pattern. On a Mac, Ctrl+Cmd combinations stay the system's.
- The README Keys table carries them, and the KEYS sheet follows from it at release.
- **Not in this package:** finding F1 (Cmd+K showing the keys of on-screen buttons). It stays open in the audit.

## 2. Item 27, option 1: TRIPLETS... on one lane's highlight

- The last entry of the highlight's right-click menu offers 3 IN 4, 3 IN 8 or 3 IN 16 LINES. The notes, in order, go onto l0 + k x span / 3. Each lands on its nearest line, with `Mxx` (xx/128 of a line; `M2B` late, `MAB` early for thirds) in a free effect column. The error is at most 1/256 of a line (0.34 ms at 174 BPM, 4 lines a beat).
- Notes with their own timing (`Mxx`, `EDx`, a slide) are left where they are. A note whose effect columns are both full goes on its nearest line only.
- It is refused with nothing changed for two lanes, a destination holding another note or command, or too few lines. One undo step.
- No format change: `Mxx` already plays in earlier builds.
- **Outstanding (owner, 23 Dec): the D7 independent per-track triplet grid** (option 2: Player timing per track plus a gated format). Not started; it needs ChatGPT's architecture review. Item 27 is **not complete** and the register says so.

## 3. Tests (Linux, idle)

- **ui2_test 1974 / 1974** with `keys21` (evidence `docs/engineering/evidence/pw_items21_27_2026-12-24/ui2_full_linux_keys.log`). Its 2 checks cover every key, plus the planted controls: Cmd+F stays FOLLOW and Cmd+2 stays the mixer's strips.
- `triplets27` 2 / 2 was run on its own after the full run:
  - placement and its Mxx, the EDx note kept, one undo step, undo;
  - the refusals with nothing changed, and the menu's 3 IN 8.
- The engine is unchanged (Mxx has its own engine tests).

## 4. Owner checklist (new)

| # | Do this | Expected |
|---|---|---|
| 1 | Press each key in the table above | The action happens. Pressing Cmd+L with no loop marked says to mark one first |
| 2 | Highlight 4 notes in one track, right-click, choose TRIPLETS... > 3 IN 4 LINES | Lines 0, 1 (M2B), 3 (MAB) and 4. They sound as eighth-note triplets |
| 3 | Press UNDO | The notes are back as they were |
