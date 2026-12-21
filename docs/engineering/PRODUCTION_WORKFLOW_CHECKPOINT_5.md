# Paula's Revenge - Production Workflow Programme, Checkpoint 5

21 Dec 2026. The owner provisionally accepted Checkpoint 4 (21 Dec, 02:55: "proceed continuously with Checkpoint 5 ... focus on
delivering new functionality ... work exclusively on POLAR ... do not initiate paid builds"). **Linux only - nothing here is native
validation. No GitHub Actions build; nothing merged to main; TASK.md untouched; the deferred appearance programme untouched.**

## Summary - new functionality (POLAR)
- **Item 56 - playback clock (D15):** `CURRENT / TOTAL` left of CPU. The current time is the row **heard** (VDC); the total is one
  pass of the song from a new `prv::songTimeline` (tempo, speed, Fxx / F00, Bxx, Dxx, E6x, EEx, as the Player plays them - checked line
  by line against the Player's own stamps: worst 1 sample). BLOCK play shows the block's own; `LOOP` when the song jumps back for ever,
  `END` when F00 stops it. Recomputed twice a second, so edits and tempo changes show at once.
- **Item 53 - HOME** beside MIXER: back to the pattern view and its panels from any page; playback carries on.
- **Item 44 - FOLLOW** in the transport row beside LOOP (a transport key); Cmd+F unchanged; MUTATOR keeps it where it was.
- **Item 20 - CLEAR BLOCK...:** asks first, names the song's other positions of a reused block, clears notes and commands only (the
  block, its lines, name and positions stay), one undo; in the block title menu, the block panel's MORE, the pattern's right-click and
  the command list (main menu).
- **Item 43 - reused block marks (POLAR proof, for the owner's approval before final integration):** a chain link and the count
  (`x3`) in the sequence list and the arranger; the tooltip names the other positions; right-click SHOW ALL OCCURRENCES / GO TO ITS
  NEXT OCCURRENCE (CLONE IN PLACE existing).

Screenshots: `docs/design/production-workflow/PW02_polar_interface/poc/items44_53_56/` (with the "before" pointer) and
`docs/design/production-workflow/PW07_arrangement_blocks/poc/` (item 43).

## 1. Branch and commits
`pw/programme`: `d6193b0` (44 / 53 / 56), `477f624` (20), `13fcc64` (43), then the `[skip ci]` documentation commit. Pushes to `pw/**`
start no build.

## 2. Tests
- Engine: `PRV_ONLY=timeline` - plain, tempo / speed / row delay / line loop / break, jump back, F00: every line's start equal to the
  Player's to 1 sample; ends classified; BLOCK timeline.
- ui2_test PW (Linux, Xvfb + openbox): FOLLOW / HOME in their rows at 1024, 1440 and 2056 wide; FOLLOW's key and Cmd+F; HOME from
  the mixer while playing; the clock's text stopped, after 6 s playing and in BLOCK play; MUTATOR unchanged; CLEAR BLOCK (warning,
  CANCEL, clear, undo, four ways in); item 43 (marks, tooltip, next occurrence round the positions; MUTATOR unchanged).
- Full suites (Linux, idle): ctest **41 / 41** (`evidence/pw_2026-12-21/ctest_linux_full_cp5.txt`); ui2_test first run **1764 / 1773 - 9
  FAILED** (kept: `ui2_test_linux_full_cp5_run1_9failed.txt`): nine older bottom-row checks (PG-016 / PG-020 / PG-023) still listed
  FOLLOW as a bottom-row key, which item 44 moved. The checks now look for FOLLOW and HOME in the transport row (tightened, not
  removed: the row checks gained two keys; the count is ten bottom keys plus MORE's) - rerun **1773 / 1773**
  (`ui2_test_linux_full_cp5.txt`). For the reviewer: confirm this test change.

## 3. Requirement-by-requirement progress (all 57 positions; item 19 blank)
| Item | Requirement | WP | ID | State at Checkpoint 5 (Linux only; none owner-accepted) |
|---|---|---|---|---|
| 1 | Adaptive FX control sizes (D1) | PW02 | PG-028 | In progress: option B implemented, Linux-tested; native / owner pending |
| 2 | Morph Filter LFO SHAPE shown on the EQ page | PW04 | NEW-055 | Implemented, Linux-tested; native / review / owner pending |
| 3 | LOAD / EDIT / PARAMS selected outline like EQ / FX | PW02 | (PG-024 extended) | Implemented, Linux-tested; native / review / owner pending |
| 4 | Clear zero-amplitude line in the waveform editor | PW02 | PG-029 | Implemented, Linux-tested; native / review / owner pending |
| 5 | FX slot right-click menu (copy / cut / paste / clear ...) | PW04 | PF-029 | Audit done; not implemented |
| 6 | User-configurable storage locations | PW11 | PF-030 | Not started |
| 7 | COLLECT ALL & SAVE / project bundle (installer, D5) | PW11 | PF-031 | Not started |
| 8 | Three bounce modes A / B / C (D4) | PW08 | PF-032 | Audit done; not implemented |
| 9 | Drag tracks to reorder (all references move) | PW07 | PF-033 | Not started |
| 10 | Eight inserts per mixer channel, master included | PW05 | PF-034 | Architecture: isolated prototype, Linux-tested; integration after review |
| 11 | Shared track names; double-click mixer name = rename | PW05 | PG-030 | Not started |
| 12 | Mixer EQ page shows only EQ | PW04 | PG-031 | Reproduced from the owner image; not implemented |
| 13 | Eight subgroups, GROUPS page, single destination, no cycles (D2, D3) | PW05 | PF-035 | Architecture: isolated prototype, Linux-tested; integration after review |
| 14 | EQ hover: Hz, note, cents, dB | PW04 | PF-036 | Audit done; not implemented |
| 15 | Four instrument FX slots | PW04 | PF-037 | Audit done; not implemented |
| 16 + 50 | Song section jump: IMMEDIATE / END OF BLOCK (D11) | PW07 | PF-038 | Not started |
| 17 | Replacing a sample resets envelope / Amiga / settings | PW03 | PB-011 | Implemented, Linux-tested; native / review / owner pending |
| 18 | Popup drawn under the red outline | PW02 | PG-032 | Implemented, Linux-tested; native / review / owner pending |
| 19 | (blank in the PDF) | - | - | Blank in the PDF (kept) |
| 20 | CLEAR BLOCK in block edit menu, right-click, hamburger, commands | PW06 | PF-039 | Implemented in CP5, Linux-tested; native / review / owner pending |
| 21 | Missing keyboard shortcuts: audit and inventory | PW06 | PF-040 | Not started |
| 22 + 54 | Instrument usage highlight + activity indicators | PW03 | PG-033 | Concept received; not implemented |
| 23 + 49 | Instrument-column selection, batch change, transpose | PW06 | PF-041 | Not started |
| 24 | Non-destructive note mute | PW06 | PF-042 | Not started |
| 25 | Animated genome logo (setting, reduced motion) | PW02 | PG-034 | Not started |
| 26 | Remove the track name from the title bar | PW02 | PG-035 | Implemented, Linux-tested; native / review / owner pending |
| 27 | Triplets: selected notes + per-track grid (D7) | PW06 | PF-043 | Not started |
| 28 | MONO / POLY per instrument (D6) | PW03 | PF-044 | Not started |
| 29 | Instrument volume = final instrument output after EQ / FX | PW05 | PB-012 | Audit done; not implemented |
| 30 | Replace sample opens the original sample's folder | PW03 | PG-036 | Not started |
| 31 + 52 | AUTO INST toggle, default OFF (D13) | PW03 | PG-037 | Implemented, Linux-tested; native / review / owner pending |
| 32 | Note-triggered FX envelopes from MIDI / keyboard audition; AUTO by instrument | PW09 | PB-013 | Audit done; not implemented |
| 33 | Modulator-to-modulator routing, knob right-click, automate mod params (D8) | PW09 | PF-045 | Not started |
| 34 | Twisted Drum Lab (D9, D10) | PW10 | PF-046 | Concept received; not implemented |
| 35 | Plugin favourite resets the browser scroll | PW04 | PB-014 | Not started |
| 36 | Remove a plugin from a slot | PW04 | PF-047 | Audit done; not implemented |
| 37 | Red (optionally flashing) outline on the recording track | PW02 | PG-038 | Not started |
| 38 | Keyboard focus: each area consumes its own keys | PW06 | (PB-010) | In progress: INSTRUMENTS list corrected, Linux-tested; wider audit continues |
| 39 | Track meter vs mixer meter disagree | PW05 | PB-015 | Not started |
| 40 | EQ bypass, A / B, named presets (D12) | PW04 | PF-048 | Audit done; not implemented |
| 41 | Instrument SOLO by instrument identity | PW03 | PF-049 | Not started |
| 42 | Clone in Place for several selected positions | PW07 | PF-050 | Audit done; not implemented |
| 43 | Reused-block indicators (link, xN, occurrences) | PW07 | PG-039 | POLAR proof implemented, Linux-tested; owner approval before final integration |
| 44 | FOLLOW moves to the top transport beside LOOP | PW02 | PG-040 | Implemented in CP5, Linux-tested; native / review / owner pending |
| 45 | BUGS & REQUESTS: numbered entries, images, ZIP export | PW12 | PF-051 | Not started |
| 46 | NOTES button next to EDIT in the BLOCK section | PW11 | PG-041 | Not started |
| 47 | Optional cloud project folders + remote Song Notes.md (D14) | PW11 | PF-052; companion PF-053 (deferred, D14) | Not started |
| 48 | Fill operations (notes and FX) | PW06 | PF-054 | Audit done; not implemented |
| 49 | (combined with 23) | PW06 | PF-041 | Combined (row 23) |
| 50 | (combined with 16) | PW07 | PF-038 | Combined (row 16) |
| 51 | 16-channel track names scroll | PW02 | PG-042 | Not started |
| 52 | (combined with 31) | PW03 | PG-037 | Combined (row 31) |
| 53 | HOME button beside MIXER | PW02 | PG-043 | Implemented in CP5, Linux-tested; native / review / owner pending |
| 54 | (combined with 22) | PW03 | PG-033 | Combined (row 22) |
| 55 | Display vs audible position; key-to-sound latency; PDC / VDC (D16) | PW01 | NEW-056 (investigation); PF-055 (VDC + modes) | In progress: VDC + live audition implemented, Linux-tested; modes next; native NOT RUN |
| 56 | Playback clock CURRENT / TOTAL (D15) | PW02 | PF-056 | Implemented in CP5, Linux-tested; native / review / owner pending |
| 57 | REPLACE INSTRUMENT - KEEP SETTINGS | PW03 | PF-057 | Not started |

## 4. Still open from the reviews (carried, not dropped)
PERFORMANCE / STUDIO / DIAGNOSTIC (D16); native VDC checks; routing production integration (8 mixer inserts, 4 instrument inserts,
8 groups) after review; ordered mod-to-mod (D8); track reorder (option A); non-destructive bounce / resample (D4); the five activity
states (22 + 54); item 38's wider focus audit; the remaining items above. Item 56's clipping / meter lines go with PW01 metering.

## 5. Risks
1. Item 43 waits for the owner's look before final integration. 2. FOLLOW's new place: muscle memory - Cmd+F unchanged. 3. The clock's
total assumes the song's starting tempo / speed; a song started part-way shows that pass's times (by design: one pass from the top).
