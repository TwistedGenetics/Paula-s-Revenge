# Beta 3 — Engineering checkpoint 2

8 December 2026. Written by engineering (Claude). **Nothing here is independently verified or owner-confirmed.**
Nothing has been built on macOS or Windows since Beta 2; no GitHub Actions run has been made for Beta 3.

- Branch: `integration/beta-3` (pushed as `b3/checkpoint-2`, which does not start a build).
- Commits since checkpoint 1: `5616e1a` (808 / 909 validation), `ad35de1` (Arranger, Song View, Block Menu), and this record.
- Frozen releases untouched: `release/private-beta-1`, `release/beta-1.1-gui-preview`, `release/private-beta-2`, `main`.

## 1. What was asked (checkpoint 1 response) and where it stands

| Asked | State |
|---|---|
| 808 / 909: verify rapid retriggering, rolls, transient preservation, bass response, real-time safety; compare with envelope smoothing | Done (section 2). One fault found in the first correction and corrected. One trade-off for DSP-Lab and the owner. |
| Complete the Arranger and block-editing improvements | PG-001, 002, 003, 005, 009 and PF-001, 002, 003, 006, 014 implemented (section 3). PG-004 and PG-006 in part. |
| Full / half / quarter / eighth sequencer views, page looping (PF-004, PF-005) | **Not started.** |
| Instrument loading and preset management (PG-010, PF-011) | **Not started.** |
| Real-time FX editing (PF-012) | **Not started.** |
| Purge unused instruments / blocks (PF-015, PF-016) | **Not started** (last, on their own, as planned). |
| Twisted Tracker rebranding (PF-010), remaining GUI improvements | **Not started.** |
| Consolidated Beta 3 for macOS and Windows | Not yet: after the items above. |

## 2. 808 / 909 re-hit correction (PB-005, PB-006)

DSP-Lab's report `PRODUCT_TEST_TWISTED_TRACKER_01` (DSP-Lab `development/m2-advanced`, commit `bf8bf42`) was read from a
read-only clone. It had already reproduced the click, traced it to `DrumSynth::trigger`, and tried a 2 ms
tail-and-restart. That work was not repeated. What it left open, and what was done here:

| DSP-Lab left open | Done here |
|---|---|
| Its candidate allocated on first use and kept voices in a side table | The product's version has the voices in the class; 0 allocations in 8 s of every drum rolled at 5.3 ms (both machines) |
| Factory presets and DRIVE not swept | Its hand-off check run over the 4 presets × DRIVE 0 / 50 / 100 × 44.1 / 48 / 96 kHz: 288 cases, worst 1.71× (limit 3) |
| The envelope-ramp alternative "was not built" | Built as a test-only switch and measured beside the others |
| Rolls faster than 16ths | 88 ms down to 1 ms |

**Method** (`prv_drum_click_test study`; full table in `evidence/beta3_2026-12-08/drums_study.txt`): 16-hit rolls of
kick, toms and rim shot on both machines, at 88.2, 44.1, 22, 11, 5.5, 2 and 1 ms, for four ways of handling a re-hit.

| Sequencer range (88 → 5.5 ms), worst case over all drums | Click (re-hit edge ÷ the drum's own attack) | Hit-to-hit level spread | Roll peak over one hit |
|---|---|---|---|
| As it was (HARD) | 24.7× | 3.6 dB | +2.0 dB |
| **The correction: old ring fades in 3 ms, new hit starts from rest (TAIL 3 ms)** | 1.7× | 2.1 dB | **+4.7 dB** |
| DSP-Lab's experiment (TAIL 2 ms) | 1.9× | 1.5 dB | +4.3 dB |
| Envelope smoothing (RAMP 1 ms: the wave carries on, the level is cross-faded) | 1.2× | 1.2 dB | +0.7 dB |

- **Rapid retriggering and rolls.** The study found a fault in the checkpoint 1 correction: hits closer together than the
  fade (1–2 ms), or the same drum hit twice at one instant while it rang (the same drum on two tracks of one line),
  replaced a ring that had not finished fading — an edge of up to 26.8× the drum's own attack (808 low tom, 1 ms).
  Corrected: each drum has four fading rings, and a hit that has made no sound yet is not handed over. Worst close-hit
  case now 1.44× (60 cases, now in the regression test). The 1–2 ms figures were measured before and after; the
  two-at-one-instant case was found by reading the code and is tested after only.
- **Transient preservation.** A single hit is bit-for-bit what it was (hash `2f3a71117194105b`, both machines, every drum).
  With TAIL every re-hit has the drum's own attack (worst correlation with a single hit's first 4 ms: 0.83; with HARD
  and RAMP the worst hit is inverted, −1.0, because the wave carries on from wherever it was).
  **RAMP softens the 909 kick:** its re-hit edge is 0.2× the kick's own attack (808 kick 0.6×). TAIL keeps it at 1.0×.
- **Bass response.** Level below 150 Hz over the roll, against HARD: kicks −0.9 to +1.3 dB with TAIL (−0.1 dB at 16ths);
  toms −2.2 to +4.7 dB in fast rolls. RAMP: within 0.1 dB.
- **Real-time safety.** No allocation; the same output in blocks of 32, 128 and 1024; cost of the worst case (every
  ringing drum rolled at 5.5 ms, so a ring is always fading): +45 % (808) and +60 % (909) of the drum synth's own
  render time on this VM. At 16ths a ring fades for 3 ms in every 88.

**The open point, for DSP-Lab and the owner.** TAIL keeps each hit's own attack and makes hits even, but in fast rolls
the new attack sits on top of the fading ring for 3 ms: the roll peaks up to 4.7 dB above a single hit and the toms'
low end rises. RAMP leaves level and low end as they were and removes the click, but re-hits lose part of their attack
(most on the 909 kick) and each hit still starts wherever the wave was. The handover said "preserve the intended 808
and 909 attack"; on that instruction TAIL 3 ms stays in the build as the candidate. Listening files for both
(kick and low tom, both machines, 22 ms roll): `evidence/beta3_2026-12-08/drum_rolls/`.

Limits: offline renders on Linux; the step ratio is not a calibrated audibility measure (DSP-Lab's LIM-105); velocity
ramps and accents in rolls were not studied; noise drums are not changed and not checked.

## 3. Arranger, Song View, Block Menu (`ad35de1`)

| Item | What now happens |
|---|---|
| PG-009 | THE LANE is the **ARRANGER**; the ARRANGE page is **SONG VIEW**. An ARRANGER key is on the main window, in the SEQUENCE panel's title bar, in every skin. |
| PF-001 | In the arranger: click, shift-click or drag to highlight; click a section's name to select the section; Cmd+C / X / V / D / A. Section names travel with cut, copy, paste and duplicate (in the SEQUENCE list and SONG VIEW too). |
| PF-002 | Drag the highlight along the arranger to move it (a bar shows where); Alt+Left / Right by key. Section dividers move with their music. |
| PF-014 | **PASTE TO BLOCK**, Cmd/Ctrl+Shift+V: the copied positions pasted as copies of their blocks. Plain Paste unchanged. |
| PF-006 | NEW BLOCK on SONG VIEW and in the right-click menu. |
| PG-005 | One right-click menu, the same in the arranger, the SEQUENCE list and SONG VIEW (14 lines). |
| PF-003 | A block picked in the Block Menu or sequencer takes the song position to where that block plays. |
| PG-001 | The Block Menu's title shows the block's bars: "BLOCK - 4 BARS". |
| PG-002 / PG-003 | Double-click the Block Menu's title, or a section's name, to type the name where it stands. |
| PG-004 (part) | Capitals as typed. No "manual override" rule. |
| PG-006 (part) | Block and section names only so far. |

Removing a position from the song never deletes its block; the menu and status wording say so
("REMOVE FROM THE SONG (THE BLOCK STAYS)") and the tests check it.

### Decisions engineering took (say if any is wrong)

1. **Where the ARRANGER key is.** The transport row was tried first. On the retro skins the key came out 41 px wide; on
   MUTATOR it crushed the BPM / SPD / OCT / STEP boxes. The title, transport and view rows are full at the default
   window size, so the key is in the SEQUENCE panel's title bar. It is not shown when PANELS is off (the menu and
   Cmd+K still open the arranger).
2. **What "Paste to Block" means.** Taken as: paste the copied part as its own copies of the blocks, so it can be changed
   without changing the original. If it meant "paste into the block being edited", that already exists in the pattern
   (PASTE BLOCK, the same shortcut there).
3. **Shortcut conflict check.** Cmd/Ctrl+Shift+V is already PASTE BLOCK when the keyboard is in the pattern. It keeps that
   meaning there; it is PASTE TO BLOCK when the arranger, SEQUENCE list or SONG VIEW has the keyboard.
4. **Bars.** 16 lines to the bar. A block that changes speed inside itself is still counted that way.
5. **PF-003 moves the song position**, which is also where SONG play starts.
6. **Moves now carry section dividers** in the SEQUENCE list and SONG VIEW as well (they used to stay put). This changes
   existing behaviour.
7. **SONG VIEW:** a single click in a row's label zone no longer opens the section dialog; a double-click edits in place.
8. **Keyboard rule in the arranger** follows PB-002: Cmd+Backspace takes positions out; a plain Delete goes to the pattern.

### Needs the owner

- **PG-004:** what a "manual override" of capitalisation is, and where mixed case should show. Every name in the app is
  stored and drawn in capitals today; the 21 original skins' typeface has no small letters.

## 4. Validation (Linux VM)

| Check | Result |
|---|---|
| `ctest` (18 tests, incl. `heritage.baseline`, `drums.rehit`, `engine.all` with the new position-run tests) | 18 / 18; heritage 152 / 152 renders unchanged |
| `ui2_test` | 310 / 310 (105 new checks: 35 × skins 0, 21, 22) |
| CHOPPAGE, 25 skins against Beta 1 | 25 / 25 identical |
| 21 original skins, 10 screens each, against Beta 1.1 | 3 screens identical per skin (mixer, effect editor, modulation). The 7 that show the sidebar differ in three places only: the ARRANGER key, the row holding SONG VIEW (was ARRANGE; the keys beside it are re-spaced), and the Block Menu's title. Nothing else. |
| Held DSP changes (`PRV_DSP_BLEP_OSC`, `PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4`) | Off; not touched |

Not done: the arranger was not looked at on screen while open (the screenshot tool does not open it; its behaviour is
covered by the tests, its drawing is not); no macOS or Windows build; no soak; no Tier-4 checks; first test steps that
clicked off-screen columns were corrected in the test, not the product (recorded in the session log).

Evidence: `docs/engineering/evidence/beta3_2026-12-08/` — `drums_study.txt`, `drums_rehit_checkpoint2.txt`,
`drum_rolls/`, `ui2_checkpoint2.txt`, `engine_test_checkpoint2.txt`, `ctest_checkpoint2.txt`.

## 5. Next

PF-004 / PF-005 (sequencer views, page looping), PG-010 / PF-011 (instrument loading, synth presets), PF-012 (real-time
FX editing), the rest of PG-006, PF-010 (display rename), then PF-015 / PF-016 on their own with a reference inventory
and integrity checker. One CI build when those are in. Still waiting on the owner or others: PG-004 override rule,
PF-007 and PF-013 designs, PG-007 designs, Heritage mockups, NEW-024 decision, PR-AUD-001.
