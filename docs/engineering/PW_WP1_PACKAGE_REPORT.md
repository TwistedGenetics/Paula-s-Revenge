# PW-WP1 - editing and keyboard: package report (23 Dec 2026)

Branch `pw/programme`. Work package under the accelerated development policy (owner, 23 Dec 2026; `docs/tasks/PW_ACCELERATED_POLICY_2026-12-23.md`). It follows CHECKPOINT_21 and its review addendum.
All results are from Linux. **Native: NOT RUN.** No owner-reported item is marked resolved; owner confirmation is still needed for each.

## 1. What was implemented

| Item | What | Code | Tests (Linux) |
|---|---|---|---|
| 38 (PB-010) | A keyboard focus sweep: 18 pages plus the side sections, 14 keys each, routed from the page. The one leak found was corrected: BREAK's arrows, Page, Home / End, Delete and Insert keys reached the hidden pattern, which could move the cursor or delete notes. | `f48c76c` | ui2_test focusSweep 19 / 19 |
| 23 + 49 (PF-041) | **The instrument lane:** the instrument numbers can be highlighted on their own, by `Shift+Up / Down` in them or a drag / Shift-click in them, drawn outlined. `Up / Down` step the numbers (01-3F, no wrap; the list follows). Right-click puts CHANGE INSTRUMENT... first, then +1 / -1 / CLEAR. Delete, copy / paste and Alt+drag work on the numbers alone. The highlighted notes' menu gains CHANGE INSTRUMENT... and TRANSPOSE... at its end. `Cmd+Up / Down` transpose a highlight; with no highlight they transpose the track, as before. | `dc8d586` | ui2_test patternLanes 19 / 19 |
| 42 (PF-050) | **CLONE IN PLACE on several highlighted positions:** each position gets its own copy, as one undo step. It is all or nothing when blocks run short. | `42e1345` | EngineTest songops; ui2_test cloneRange 4 / 4 |
| 48 (PF-054) | **FILL an effect column:** FADE ITS FIRST VALUE TO ITS LAST (every line, or on the notes) and ALTERNATE ITS FIRST TWO VALUES (on the notes, i.e. the hi-hat's every other hit, or every line). These cover FX1, and FX2 when it is shown. Each track is filled on its own; the note FILL is unchanged. | `b37f6ca` | ui2_test fillCommands 8 / 8 |
| 21 (PF-040) | **Shortcut audit:** 224 actions inventoried (`UI2_ONLY=shortcutInventory`). Finding F1: Cmd+K shows no keys for on-screen buttons. Keys K1-K10 are proposed; **none are wired in until the owner picks.** | `5f2f56d`, `90c62af` | inventory evidence |
| 24 (PF-042) | **Note mute: format proposal** for review. Option A sets the note's top bit and adds a REQUIRED `NMUT` chunk (gated). There is one owner question. | `2772a63` (docs) | - |
| 27 (PF-043) | **Triplets: timing study and options.** Option 1 uses `Mxx` on a lane's highlight (format-free; error at most 1/256 of a line, 0.34 ms at 174 BPM). Option 2 gives a lane its own triplet grid, which needs a Player architecture change. There is one owner question. | `2772a63` (docs) | - |

Each item's documentation was committed separately: README, the PRODUCTION_WORKFLOW / feedback / interface-alignment registers (IA-076), and before / after screenshots in `docs/design/production-workflow/PW06_pattern_editing/wp1/` and `PW07_arrangement_blocks/wp1/`.

## 2. Test results (end of package, idle, Linux)

| Suite | Result | Evidence |
|---|---|---|
| ctest 1-34 + 36-41 + 35 (engine.all) | **41 / 41** | `evidence/pw_2026-12-23/ctest_linux_pw_wp1.txt` |
| heritage.baseline | **152 / 152**, 0 changed, largest difference 0 | same file |
| ui2_test full run | **1927 / 1927**: CP21's 1877, plus focusSweep 19, patternLanes 19, cloneRange 4 and fillCommands 8. Every section's own count is in the log. | `evidence/pw_2026-12-23/ui2_test_linux_full_pw_wp1.txt` |
| clang check (changed files) | 0 warnings | - |

Planted controls: the lane keys in the note column; Cmd+Up with no highlight; Delete on a note highlight; CLONE with no highlight; the room-for-two case; the note FILL.

## 3. Defects found and corrected in the package

* **BREAK key leak** (item 38): corrected in `f48c76c`.
* **focusSweep ran only with `UI2_ONLY`:** item 38's sweep was missing from the full acceptance run and the native step. Corrected in `dc8d586`; it now runs in both.
* **focusSweep skipped CV OUT in the full run** (18 / 19; the page wasn't reachable there, though it was when the section ran on its own). The sweep now makes a CV OUT instrument for that page, so the full run gets 19 / 19 and 224 key presses. Corrected in `1d28d65`.
* No defect is outstanding from this package.

## 4. Decisions taken (routine, under the policy)

* The lane's `Up / Down` match the INSTRUMENTS list (`Down` gives the next instrument). They stop at 01 / 3F and never wrap.
* CHANGE INSTRUMENT gives a note with no number the new one too. An OFF or a line with only a command keeps none.
* A transpose stops at `C-0` / `B-7`, as the track transpose always has. With only the lane highlighted, `Cmd+Up / Down` say why and do nothing.
* A multi-position clone gives two positions that played one block a copy each, rather than one shared copy. This is consistent with the single-position clone.
* FADE runs from the first value to the last value with the same command, in proportion to the line position. **Not done:** random values and a preview before writing. These are recorded in the register for owner direction.
* The menus keep their earlier answers in place (new lines are appended), so muscle memory and the index-based choices are unchanged.

## 5. Waiting on the owner / review

1. **Item 21:** choose the keys K1-K10 (or "all as proposed"). About 3 h after the choice.
2. **Item 24:** approve option A, and answer whether a muted note's effect commands still apply. About 8.5 h after.
3. **Item 27:** say whether option 1 (Mxx on a highlight, about 4 h) or option 2 (a lane's own grid, architecture review needed) is meant.
4. Carried from CP21: authorise **PW.4**, the start of **MOD-V4 A**, and decisions C21-1 / C21-2.

## 6. Build readiness

**PW.4 is ready.** It is Mac-only, label `1.01.0-beta.3.1-pw.4`, on a new `integration/pw-cp21-mac` branch from the current tip. It would carry CP21, the AUTO gate correction and PW-WP1. The estimate is unchanged at about 55 min of macOS runner time; pw.3 reported 0 billable minutes. **Not started; it waits on the owner's authorisation.** pw.3 (run 51194705217) stays the fallback.

Owner checklist for what PW-WP1 adds (to go with CP21's walkthrough):

| # | What's new | Test | Expected |
|---|---|---|---|
| W1 | Keyboard focus (38) | Open BREAK, press the arrows, Delete and Insert | BREAK reacts; the pattern behind it doesn't move or lose notes |
| W2 | Instrument lane (23) | Put the cursor in a note's instrument number, then `Shift+Down` a few times | Only the two digits are highlighted (outlined) |
| W3 | Step instruments (49) | With the lane highlighted, press `Down` / `Up` | The numbers go +1 / -1, stop at 01, and the list follows |
| W4 | CHANGE INSTRUMENT (23) | Right-click the lane, choose CHANGE INSTRUMENT..., pick one | Every highlighted note plays it; one Cmd+Z puts them back |
| W5 | Transpose (49) | Highlight notes, press `Cmd+Up`; then right-click, choose TRANSPOSE..., pick +7 | The notes move; their instruments stay |
| W6 | Clone several (42) | Highlight 3 positions in the sequence, press CLONE IN PLACE | Each gets its own new block; the song sounds the same |
| W7 | FILL an FX column (48) | Put C40 on a hi-hat's first hit and C20 on the next, highlight, then FILL... > FX1: ALTERNATE ... ON THE NOTES | Every other hit alternates C40 / C20 |
| W8 | FADE (48) | Put C10 at the top and C40 lower down, then FILL... > FX1: FADE ... ON THE NOTES | The hits between rise in steps |

## 7. Estimates for what follows

| Package | Content | Implementation | Testing | Native build | Dependencies / blockers |
|---|---|---|---|---|---|
| PW-WP1 rest | 21 keys, 24 note mute, 27 option 1 | ~3 h + ~7 h + ~4 h | ~2.5 h | in the next Mac candidate | owner choices (s5) |
| PW-WP2 | 16 + 50 section jump (queued jump in the Player, shown in the arranger) | ~6 h | ~2 h (timing suites) | next candidate | Player change: audio-thread review by ChatGPT |
| MOD-V4 A-D | the plan's packages, rev 2 | ~27 h (23-31) | included | one Mac build after D (~1 h) | owner authorisation of A |
| PW-WP3 / WP4 | storage (6, 7, 47), BUGS & REQUESTS (45), logo (25) | per the roadmap | - | - | Beta 6 for WP3 |

The next work, unless the owner redirects: PW-WP2 (16 + 50), as the highest remaining approved workflow item that is not blocked.
