# PW-WP1 items 24 and 27: note mute and triplets (proposals for review)

Both items change what a song holds or how it plays, so they come to review before any code (the register's plan for each). Nothing here is implemented.

## Item 24 (PF-042): mute single notes or groups of notes

Owner: "mute single or groups of notes - right click mute and have a key command".

**Today:** a cell has no spare bit. `Cell` is note 0-96 or OFF (127), instr, cmd / param, cmd2 / param2. When a song loads, `SongFile.cpp:1682` / `:2234` turn any note above 96 other than OFF into nothing.

| Option | How | For | Against |
|---|---|---|---|
| **A (recommended)** | A muted note keeps its pitch with the top bit set (note + 128: 129-224). Any song with a muted note carries a small REQUIRED v43 chunk (`NMUT`, a count only), so it is saved at the gated version. | The flag is part of the cell, so copy / paste / Alt+drag / clone / undo / bounce carry it with no extra code. Every `note > 0 && note <= kNoteMax` test already treats a muted note as "not a note", so it plays nothing. Songs without muted notes are saved exactly as before. | An earlier build won't open a song that has muted notes (the REQUIRED chunk refuses it rather than dropping the notes quietly). Editor paths that should still see the pitch (drawing, transpose of muted notes, CHANGE INSTRUMENT) need an `isMuted` / `pitchOf` helper. |
| B | A per-block bitmap of muted cells, in its own chunk. | The cells don't change at all. | Every cell operation (selection clip, move, block copy, clone, combine, purge, bounce, undo) has to carry the bitmap alongside. A missed path loses or misplaces mutes, which is the bigger risk. |
| C | A "mute" effect command in a free FX column. | Visible as text. | It uses up an effect column, a note with both columns in use can't be muted, and earlier builds would play the note. |

**Proposed behaviour (A):**

* Right-click a note or a highlight and pick MUTE / UNMUTE THE NOTES, or press a key (proposed `Cmd+Shift+U`, which is free; see the shortcut audit).
* A muted note is drawn dimmed and struck through, and plays nothing, not even its effect commands. Is that right, or should a muted note's commands still apply? **This is the one owner question.**
* One undo step. FileTest checks the round trip, and checks that songs without muted notes are saved byte-identical to today. EngineTest checks that a muted note is silent, against the unmuted render as a planted control.

**Estimate:** about 7 h, plus 1.5 h of tests. No DSP change. Saved songs' sound is unchanged: nothing is muted until the owner mutes it.

## Item 27 (PF-043): triplets for a lane, from the right-click menu

Owner: "Triplets option for any single lane from right click menu".

**Timing study (lines, speed, ticks, delay commands):**

* A line is the tracker's grid, and its length is set by BPM and SPD.
* `EDx` delays a note by whole ticks. At SPD 6 that's 6 per line, so 1/3 and 2/3 of a line are exact only when SPD is a multiple of 3.
* `Mxx` moves a note late by xx/128 of a line, or early with 81-FF. It works at any SPD.
* Triplet positions, three notes in the time of 4 lines (eighth triplets on 16th lines), are 0, 1 1/3 and 2 2/3 lines. With `Mxx` these are line 1 + `M2B` and line 3 early by `MAB` (43/128). The error is at most 1/256 of a line: 0.34 ms at 174 BPM with 4 lines a beat. That's well under the 1 ms that is noticeable. The same holds for three in 8 or 16 lines.
* Three in 2 lines (16th triplets on 16th lines) needs two notes in one line of the lane, so a lane cell can't hold it. That needs a lane with its own grid (option 2 below).

| Option | What the owner gets | Format / architecture |
|---|---|---|
| **1 (recommended first)** TRIPLETS... on a lane's highlight | Right-click a highlight in one lane and pick TRIPLETS: 3 IN 4 / 8 / 16 LINES. The highlighted notes, in order, are placed on the triplet points from the top of the highlight, each on its nearest line with an `Mxx` in a free effect column. One undo step. Notes that already have `Mxx` / `EDx` / a slide keep their timing, as QUANTISE does. | No format change: `Mxx` already exists and plays in earlier builds. Editor only, about 4 h with tests. |
| 2 A lane in triplet time | A lane's own grid: its lines last 2/3 (or 4/3) of the song's lines, so triplets are typed line by line. | Player timing per track (line counters, effects' ticks, groove, the loop, the arranger, bounce and the timeline / VDC). Architecture and a format change (a per-track grid, gated). About 2-3 days with the timing suites. **Needs ChatGPT's architecture review and the owner's approval.** |

**Recommendation:** option 1 now (format-free, inside PW-WP1), and option 2 recorded as D7's per-track grid for a later package after review. Owner question: is option 1 what "triplets option for any single lane" means, or is the lane's own triplet grid (option 2) the goal?
