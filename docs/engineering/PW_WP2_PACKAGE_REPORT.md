# PW-WP2 - song section jumps (items 16 + 50, D11): package report (23 Dec 2026)

Branch `pw/programme`. This package follows PW_WP1_PACKAGE_REPORT.md and was done under the accelerated development policy.
All results are from Linux. **Native: NOT RUN.** Owner confirmation is pending.

## 1. What was implemented

Owner request: "When playing the song I want to be able to skip to sections by clicking the sections in the top window / song should continue from any selected block after the end of its current block". Decision D11: immediate and end-of-current-block jumps, selectable by the user.

| Part | What | Commit |
|---|---|---|
| Player | `cueSongPos (pos, now)`. **NOW**: at the next line, from the top of the position. **END OF BLOCK**: at the block's last line, at a `Dxx` / `Bxx` that ends it early, or at the end of a marked line loop. Song play goes on from there. It is taken in `advanceLine` in the same way as a `Bxx` jump: nothing restarts, the voices ring on, and early notes are cleared as for any jump. It is set under the processor's lock, like `cueBlock`. STOP, a new start, block play or -1 call it off. | `f72fb59` |
| Clicks | While SONG plays, a click on a position (sequence list or arranger) or on a section's name in the arranger jumps according to the app setting **A CLICK WHILE THE SONG PLAYS**: WHEN THIS BLOCK ENDS (the default), NOW, or ONLY SELECTS (the old click). Clicking the same position again calls the jump off. | `f72fb59` |
| Menu | While the song plays, the position menu starts with PLAY THIS POSITION WHEN THIS BLOCK ENDS, JUMP TO THIS POSITION NOW and CALL OFF THE JUMP WAITING. The click setting is also on the menu. | `f72fb59` |
| Display | The arranger rings the waiting position in the highlight colour, with NEXT or NOW on a dark chip (IA-077). The status line names the position and its section. | `f72fb59` |
| Loops | With LOOP SECTION or LOOP SELECTION on, a click picks the part to loop exactly as before. A jump from the menu says that the loop stays on. | `7cb4306` |

## 2. Tests (Linux, idle)

| Suite | Result |
|---|---|
| EngineTest songjump | 0 failed. Cases: end of block (it waits on line 15, then goes to 002:00), the song going on (003, then round to 000), NOW (the next line), a `Dxx` end (the break's line not used), a line loop's end, calling off, STOP / restart / block play, out of range, and the no-jump control. |
| ui2_test songJumps | 8 / 8. Cases: the list click with NEXT drawn and the timing, the song going on, calling off by a second click, the menu's lines with NOW, the arranger section name, the JUMPS NOW / ONLY SELECTS settings, LOOP SECTION unchanged, and the stopped click (control). |
| ctest 1-34, 36-41, 35 | 41 / 41 (`evidence/pw_2026-12-23/ctest_linux_pw_wp2.txt`) |
| heritage.baseline | 152 / 152, 0 changed, largest difference 0. This proves the unchanged legacy output: with no jump waiting, the Player path is untouched. |
| ui2_test full run | 1935 / 1935 (`ui2_test_linux_full_pw_wp2.txt`) |

## 3. Decisions (routine) and points for review

* **NOW starts the position from its top at the next line.** It is not "the same line in the new block". This follows D11's wording and works like a tracker `Bxx`. The alternative, keeping the bar position, would need only a small change if the owner prefers it.
* The default for a click is WHEN THIS BLOCK ENDS, because it is in time and can't break a groove. NOW is one setting away. The setting is kept for every song, as an app preference rather than song data, so there is **no format change**.
* A jump bypasses the song loop once (`nextSongPos`). After that, the loop rules apply as before.
* **For ChatGPT's review (audio thread):** the jump is two `volatile int` / `bool` fields, written under the processor's lock (as `queued` is) and read in `advanceLine`. No allocation and no new lock.

## 4. Owner checklist (what's new)

| # | Test | Expected |
|---|---|---|
| J1 | Play the song, then click a later position in the sequence list | The arranger rings it with NEXT. When the current block ends the song carries on from there |
| J2 | Click the same position again before the block ends | The ring goes; the song carries on as it was |
| J3 | Right-click a position while playing, choose JUMP TO THIS POSITION NOW | It plays from its top at the next line |
| J4 | Click a section's name at the top of the arranger while playing | That section's first position plays next |
| J5 | Right-click a position, choose A CLICK WHILE THE SONG PLAYS..., then ONLY SELECTS IT | Clicks no longer jump (the old behaviour) |

## 5. Build readiness and next work

* PW.4 now also carries PW-WP2. Mac only, about 55 min of macOS runner time. **Waiting on the owner's authorisation.** pw.3 is the fallback.
* Next, unless the owner redirects: the remaining unblocked approved items. MOD-V4 A waits on authorisation. PW-WP3's storage items are for Beta 6. In PW-WP4, item 45 (BUGS & REQUESTS: numbered entries, images, ZIP export; P2, Beta 4, may start early, using the default file location until item 6's storage settings exist) is the next implementable workflow item; item 25 (animated logo) is P3 / Beta 5.
