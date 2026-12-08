# Beta 3 — Engineering checkpoint 3

8 December 2026. Written by engineering (Claude). **Nothing here is independently verified or owner-confirmed.**
Nothing has been built or run on macOS or Windows since Beta 2; no GitHub Actions run has been made for Beta 3.
**Beta 3 is not ready to release**: see section 6.

- Branch: `integration/beta-3`, pushed as `b3/checkpoint-3` (does not start a build).
- Commits since checkpoint 2: `da877dc` (Paste to Block corrected; block views; page looping), `5a38b72` (drum roll
  peak investigation), and the checkpoint commit (real-time FX editing, this record).
- Frozen and untouched: `release/private-beta-1`, `release/beta-1.1-gui-preview`, `release/private-beta-2`, `main`.

## 1. PF-014 Paste to Block — corrected

The checkpoint 2 version (pasting the copied positions as new copies of their blocks) was a misreading. It is removed.

| Required (checkpoint 2 response) | Now |
|---|---|
| Copy an existing block | COPY on its song position (SEQUENCE list, ARRANGER, SONG VIEW), COPY BLOCK in the Block Menu, or Cmd/Ctrl+Shift+C in the pattern. Whichever was copied last is what gets pasted. It is a snapshot taken at copy time. |
| Select another existing destination block | The block of the selected song position, or the block shown in the Block Menu / pattern. |
| PASTE TO BLOCK from the Block Sequence Edit menu or Cmd/Ctrl+Shift+V | The SEQUENCE panel's EDIT menu (MUTATOR / POLAR), the right-click menu on a position (every skin), the Block Menu's right-click menu, a PASTE TO BLOCK key on SONG VIEW, and Cmd/Ctrl+Shift+V wherever the keyboard is. |
| Paste the copied block's contents into the destination | Every cell of the block. |
| Preserve the destination's identity, name and arrangement references | Its number, name and every position that plays it are unchanged (tested). |
| Copy notes, instrument references, volume and both FX columns | Note, instrument and both effect columns of every cell (volume is a command in those columns). |
| Do not create a new block or another position | None is made (tested: block count and sequence unchanged). |
| Undo and redo | One undo step; redo (tested). |
| Different lengths, safely, no silent loss | It asks first: make the destination the copy's length; or keep its length, with the menu line saying which of the copy's lines are left out and how many of them hold notes or commands (or that the rest is left empty); or cancel. Nothing is pasted until answered. |
| Different track counts | All 16 tracks' cells are always copied, shown or not, so nothing is dropped. If the copy has notes on tracks this song does not show, the status line says which. |
| Normal Paste keeps its function | Unchanged (Cmd/Ctrl+V: new positions playing the same blocks; in the pattern, the selection or track). |

Two things engineering added that were not in the list — say if either is unwanted:

1. **The block's automation is copied too** (cut at the destination's length when that is kept).
2. **The pattern's old PASTE BLOCK is now this command.** It used to replace the destination's name as well; it now
   keeps it and asks about length.

Tests: `prv_engine_test` (contents, name, lengths both ways, automation, tracks, source untouched) and `ui2_test` A1
(15 checks × 3 skins: same length, longer, shorter, cancel, undo / redo, from the pattern, nothing copied).

## 2. Sequencer views and page looping (PF-004, PF-005)

- **VIEW key** in the Block panel's title bar: SCROLL (as before, the default) → FULL → 1/2 → 1/4 → 1/8. Right-click to pick.
- A paged view sizes rows, and text down to the smallest that can be read, so a page fills the rows' area; it shows
  whole pages; the page turns with the cursor, Page Up / Page Down, the ▲ ▼ keys, and the wheel when following playback.
- **Scrollbar** at the right of the rows (also in the usual view when the block is longer than the screen). Click or drag.
- **LOOP PAGE** (VIEW right-click menu, Cmd+K, or LOOP with nothing marked in a paged view): block play loops the page
  shown; pick another page and the loop goes with it.
- Track banking (8 / BIG VIEW 4) is independent of it.

Limits found on screen:

- **FULL does not fit a 64-line block on MUTATOR / POLAR at 1440 × 940.** Their rows are taller and the spectrum sits under
  the pattern. The view then stays at the usual size and scrolls, and the status line says so. 1/2 fits. On the 21
  original skins FULL fits 64 lines at that size (rows close up slightly; text at its smallest readable size).
- With 8 tracks shown the text is already as large as the width allows, so in 1/4 and 1/8 the rows get taller (up to
  2.5×) but the text does not grow; a 16-line page fills about two thirds of the area.

## 3. Real-time FX editing (PF-012)

Reopen a command (either effect column) and the window shows its value and edits it in place: each change is written to
the pattern at once, with the window open and playback running, and is heard on the command's next trigger. One undo
step per visit. Return, or a click outside, keeps it; Esc puts back what was there. An empty cell is not written while
the list is browsed. Chord commands keep their own list. Tested with the block playing: peak before, and after the next
trigger, with the play position never reset (`ui2_test` F1).

## 4. 808 / 909: the roll peak

The build still runs the **3 ms fade**, as instructed. The investigation:

- **Cause.** The new hit's attack arrives while the old ring is still near full level, so for a few milliseconds the two
  add. It is worst where the attack is loudest and earliest (909 kick, 909 toms).
- **What removes it without touching the attack.** A shorter fade, chosen per drum so that the fade's own edge stays
  below about twice the drum's attack edge:

| | Roll peak over one hit (88 → 5.5 ms rolls, worst drum) | Fade edge ÷ own attack | Attack of each re-hit |
|---|---|---|---|
| 3 ms for every drum (in the build) | +4.7 dB | 1.7× | the drum's own |
| Per-drum fades (proposal) | **+0.9 dB** | 2.0× | the drum's own |
| Envelope smoothing 1 ms (for comparison) | +0.7 dB | 1.2× | softened; inverted on some hits |

  Fades in the proposal: 808 kick 3 ms, low / mid / high tom 1.5 / 1.5 / 1 ms; 909 kick 0.25 ms, toms 1.5 / 0.5 / 0.5 ms,
  rim shot 2 ms. DSP-Lab's hand-off check on it: 288 cases, worst 1.75×, none at 3× or over.
- **Bass.** Kick and low / mid toms: −2.2 to +1.6 dB against the old behaviour (3 ms: −2.2 to +2.7 dB).
- **Not solved by it:** rolls faster than about 2 ms (a buzz), where hits overlap whatever the fade: still up to +6.8 dB.
- **Status: a proposal only**, behind a test switch. It is not in the product. It needs DSP-Lab's measurement and
  listening before it replaces 3 ms. Data: `evidence/beta3_2026-12-08/drums_study_checkpoint3.txt`,
  `drums_study_short_fades.txt`.

Amiga, Akai and 8-bit playback are untouched: heritage baseline 152 / 152 renders unchanged.

## 5. Validation (Linux VM)

| Check | Result |
|---|---|
| `ctest`, 18 tests, with every change in this checkpoint (run twice: at `5a38b72`, and again with the FX-editing change) | 18 / 18 both times; heritage 152 / 152 |
| `ui2_test` | 427 / 427 (117 added since checkpoint 2) |
| CHOPPAGE, 25 skins against Beta 1 | 25 / 25 identical |
| 21 original skins, 10 screens each, against Beta 1.1 | Mixer, effect editor, modulation: identical. The others differ only where intended: the ARRANGER key, the SONG VIEW key's row, the Block panel's title bar (VIEW key, bars), and the new scrollbar strip beside the pattern rows. |
| **Arranger looked at on screen** (required) | Done, on WORKBENCH and MUTATOR, open with a section highlighted: `evidence/beta3_2026-12-08/screens/arranger_skin0.png`, `arranger_skin21.png`. Section names, clips, the highlight band and the position ring draw correctly. Not looked at: the drag marker and the in-place name box (their behaviour is tested, their drawing is not). |
| Block views looked at on screen | `screens/view_full_skin0.png`, `view_quarter_skin0.png`, `view_half_skin21.png` |

## 6. Not done — Beta 3 cannot be released yet

| Item | State |
|---|---|
| Instrument loading (PG-010) and synth presets (PF-011) | Not started |
| Purge unused instruments / blocks with hexadecimal remapping (PF-015, PF-016) | Not started |
| Twisted Tracker rebranding (PF-010) | Not started |
| Remaining inline editing (PG-006: instrument, track and song names) | Not started |
| PG-004 "manual override" rule | Waiting for the owner's definition |
| Native macOS and Windows testing | Not done: no build yet. One CI build is planned when the items above are in. |
| Soak at release settings, Tier-4 checks, release notes, packages | Not done |
| Independent DSP-Lab validation and listening for the drum correction | Not engineering's to do |
| PF-007, PF-013, PG-007 designs; Heritage mockups; NEW-024; PR-AUD-001 | Open, as before |
