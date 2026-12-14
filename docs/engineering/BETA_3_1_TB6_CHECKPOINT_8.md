# Paula's Revenge — Beta 3.1 Test Build 6, Checkpoint 8: WP7 complete (reverbs, modulation effects, FREQ SHIFTER / RING, COMPRESSOR); the 512-preset libraries, the preset browsers, TABLE / FX integration; NEW-047, NEW-048

13 December 2026. After Checkpoints 6 and 7's provisional acceptance and the owner's instruction to continue
(`docs/tasks/BETA_3_1_TB6_CP6_CP7_REVIEW.md`). Code `c58551e` (legacy hashes `39bcbb2`, written before the change) on
`b3.1/checkpoint-7`. Written by engineering (Claude); **Linux only, never native validation**. Test Builds 1-5 untouched. Not merged.

| Item | State | Evidence |
|---|---|---|
| s1 WP7 finished: REVERB, VAST, SPACE, ROOMS, SPRING, CHORUS, FLANGER, PHASER, ENSEMBLE, DIMENSION, FREQ SHIFTER / RING, COMPRESSOR with D3; the new controls (COMPRESSOR DETECT / KNEE / SC FILTER and its GAIN REDUCTION meter, CHORUS / FLANGER / PHASER SYNC, RING CARRIER) | implemented, Linux | s1 |
| s1 legacy: 67 / 67 renders identical with the switch off, 22 / 22 still with it on; hashes committed first (`39bcbb2`) | Linux | s6 |
| s2 WP9: 512 factory TABLE presets | done, Linux | s2 |
| s3 WP10: 512 factory FX presets, modulators loaded only into free slots | done, Linux | s3 |
| s4 WP11: the preset browser (TABLE and FX) | done, Linux; screenshots | s4 |
| s5 WP12: TABLE / pattern / bank / modulation / effects together, CP2's command coverage | done, Linux | s5 |
| s5 NEW-047 (the mixer drawn at 0 x 0 after the TABLE view) and NEW-048 (a TABLE lane's left-over value played as an arpeggio) | found here, corrected, owner confirmation needed | s5 |
| NEW-046 | kept as a documented finding (owner, CP6 / CP7 review), not corrected | Checkpoint 7 s3 |
| The original bitcrusher (PHAT CRUSHER, DRIVE BITS / RATE) | unchanged: their legacy renders identical; BITS / RATE never smoothed | s6 |
| DSP-Lab: addendum (D3, new controls, RING aliasing, the delays' extreme levels for the headroom assessment, the libraries) | written, for the owner to pass on | `DSP_LAB_REQUEST_TB6.md` s6 |
| Not yet: WP15 consolidated validation (TSan, full-app sanitizers, CPU / memory), the delivery list, native | next | s7 |

## 1. WP7, the rest (SMOOTH FX MOVES on)
With the song's SMOOTH FX MOVES off (songs from before that move a smoothed effect) every effect plays exactly as before. With it on:
- **Reverbs**: REVERB glides SIZE / DAMP / WIDTH / MIX across the block; VAST, SPACE, ROOMS, SPRING ramp their mixes, feedback,
  widths, modulation and pre-delay behind 1 ms (`FastMoves`), and step-per-block values (decays, damping and tone filters) through a
  new `BlockRamp` (decay in log time). Tails, algorithms, FREEZE (SPACE holds its smoothers while frozen), ROOMS' types and SPRING's
  springs as they were.
- **Modulation effects**: CHORUS (glides + SYNC), FLANGER and PHASER (`FastMoves` + SYNC), ENSEMBLE and DIMENSION (`FastMoves`).
  SYNC: RATE as a note length against the song's tempo; at a tempo where the length equals a free rate the output is identical
  (largest difference 0).
- **FREQ SHIFTER / RING**: smoothed; CARRIER SINE / TRIANGLE / SQUARE (band-limited, polyBLEP). Aliased share of the output with a
  1 kHz tone x 1.37 kHz carrier: SINE -85 dB, TRIANGLE -44 dB, SQUARE -31 dB (a plain square -16 dB).
- **COMPRESSOR**: smoothed; DETECT PEAK / RMS, KNEE (hard to a 24 dB soft knee), SC FILTER (off / high-passed side chain: a 50 Hz bass
  no longer pumps a quiet 1 kHz - 18.5 dB of reduction off, 0.0 on); a GAIN REDUCTION meter on the page (the engine's own
  reduction, the deepest since the screen last looked).
- The new controls are written only when a song uses them (`fxNewControlActive`, gated v41); a song from before opens with them
  neutral.
- Ducking and gating any effect through the modulators (a FOLLOWER ducking ROOMS: wet energy 0 % of unducked; a STEPPER gating it:
  46284 x between its loudest and quietest 25 ms) - the modulators' routes, no new DSP.
- IA-024 (the meter, where the new controls sit; Checkpoint 7's register entry extended).

Measured with a tone and each effect's most-used control stepping each 256-sample block (energy above ~6 kHz, on / off): the
classic effects 0.000-0.001 x (their block steps were zipper); the studio effects 1.02-1.71 x (following steps their 30 ms
smoothers used to flatten: the requested movement, noted for DSP-Lab). A smooth sweep in blocks of 256 against every sample:
0.995-1.003 (no block-rate zipper). Every continuous control moved end to end every 32 samples at 44.1 and 192 kHz: finite, peak 15.81.

## 2. WP9: 512 factory TABLE presets (`Source/engine/FactoryTables.*`)
512 tables in 18 categories, each with a name, category, description and what it suits; 148 use NEW TABLE COMMANDS. Checked:
every row a command the TABLE runs (registry) and in range; HOPs in range; no duplicates, no all-but-duplicates, no copies
differing only in speed; Test Build 4's 14 kept exactly; all 512 played on a held note and on a sliced break (finite, peak 0.90).
Lanes: a lane command (0 / 3 / 4 / 5 / 6 / 7 / A / G) runs only while its row lasts and a HOP-only row is a row, so the library
puts the HOP beside the lane command (merged automatically), and glides longer than a row are chains of G rows; a lint checks it.

## 3. WP10: 512 factory FX presets (`Source/engine/FxLibrary.*`)
512 presets for 25 effects in 19 styles; the 116 earlier presets kept exactly (with a summary each); 73 bring a modulator
(LFO / STEPPER / FOLLOWER / ENV). Checked: names / styles / descriptions, every value in its range, routes to real destinations,
no near-duplicates (hidden parameters and modulation included), all 512 played through the player (finite). Loading
(`loadFxLibraryPreset`): the effect's settings always; its modulators only into free modulators, never over one in use; too few
free → the settings load and a notice says the modulators did not. For DSP-Lab: each effect's own output (no master limiter) -
the loudest DARK SQUASH (PHAT CRUSHER) +13.1 dB over its input; the longest tail INFINITE PAD.

## 4. WP11: the preset browser (`Source/ui/PresetBrowser.*`; IA-025)
One panel for both pages: type to search (name, style, what it does), categories (ALL, the styles, MINE), the list (name, effect /
modulators, style), the highlighted preset's description and what it suits, LOAD, AUDITION (effects: hear it in place; CLOSE or
ESC puts the slot back exactly), SAVE AS MINE / DELETE MINE (user presets), ALL EFFECTS (effects: every effect's presets, else
the slot's own). Loading is an independent copy and one undo step; a TABLE bank slot that holds rows is replaced only after
REPLACE. The old preset menu stays on a right-click; import / export unchanged. POLAR sizing (rows 28-33 units, text 2.0).
Screenshots: `evidence/tb6_2026-12-13_cp8/shots/` (TABLE and FX browsers, the GAIN REDUCTION meter; WP7 before / after at
1440 x 940 and 1280 x 800).

## 5. WP12: integration (CP2 s1's outstanding command coverage)
Deterministic tests (EngineTest WP12; FileTest WP12-PERSIST): & (bank) over $ over the instrument's own, &00 / empty slot / $00;
two tracks on one instrument; retrigger; note OFF; 0xy, G (and a G row cut short by its row), A, 7xy, 4xy, ED3, K00 / KFF, X0y
(within range, repeatable); a TABLE, bank table, pattern volume, LFO, FOLLOWER, STEPPER and lane on one FILTER: the same output
every time, and after save / read.
- **NEW-048** (found by the G test): a lane's command was cleared at each row but not its value, so the row after a G / 4 / 7 row
  played the value as an arpeggio (command 0). Corrected (the value goes with the command). The WP2 test "748 tremolo heard" had
  passed only through it: at full level a tremolo's upper half rests at 64, as the pattern's 7xy does, so 748 reached its lower
  half only in the next row; the case is now 7C8 (heard within its row). Owner confirmation needed.
- **NEW-047** (found by the browser test): opening the mixer from the TABLE view left it laid out at 0 x 0 (no layout change was
  seen). Corrected in `setView`. Owner confirmation needed.

## 6. Validation (Linux, Release, GCC, this cloud VM; not native)
- **Legacy**: 67 / 67 effect renders identical to the effects before WP7 with the switch off; 22 / 22 still with it on;
  switch-like controls only (MODE, TYPE, ALGO, SPRINGS ...): on and off identical; heritage 152 / 152 unchanged.
- ctest: the full run **36 / 37** - engine.all failed on the 748 case above (s5); after the test change engine.all alone
  passed (`ctest_linux.txt`, both runs). **Not a clean full suite**: the complete clean run is WP15's, after all the
  changes. Heritage 152 / 152 (`heritage_linux.txt`); ui2_test **1349 / 1349** (TB15 the WP7 controls 24, TB16 the browsers 44);
  `prv_file_test` ALL PASSED (COMPAT-009 the new controls' gating; WP12-PERSIST); `PRV_ONLY=modext` 0 failed (`fx_libraries_linux.txt`).
- Sanitizers (`sanitizers.txt`): ASan + UBSan on `PRV_ONLY=modext` (WP7, both libraries, WP12, headroom) and `studio`: 0 failed
  checks, 0 reports; `prv_file_test` ALL PASSED, 0 reports (a first run from the wrong directory could not find its fixtures - 15
  "not found" failures, kept - and was rerun from its build directory). Planted controls reported (UBSan signed overflow; the
  heap overflow, caught in the combined build by UBSan's object-size check - the ASan-only control comes with WP15).
- Not run: TSan (no thread added: the meter is one atomic per slot, written by the audio thread, read by the screen), native, DSP-Lab.

## 7. Next (continuing, no stop)
WP15: TSan (with its planted control), full-app ASan / UBSan, CPU / memory (the effects with SMOOTH FX MOVES on and off, the
libraries), then the delivery list for one consolidated Test Build 6 candidate (not packaged until the review approves).
Reliability items, status only: NEW-043, NEW-045 (owner confirmation), NEW-046 (documented), PR-AUD-001, ASIO (Windows gates).
Open for review: s1 (the new controls and their places), s4 (the browser), s5 (NEW-047, NEW-048 and the tremolo test case).
