# Twisted Tracker — Beta 3.1 Test Build 6, Checkpoint 2: D1 NEW TABLE COMMANDS, D2 v41, D4 12-unit knobs (Paula's Revenge)

13 December 2026. Under the TB6 Checkpoint 1 review (`docs/tasks/BETA_3_1_TB6_CP1_INDEPENDENT_REVIEW.md`: D1-D7 decided, recorded
in GOVERNANCE.md). Code `d48253f` on `b3.1/checkpoint-7` (no build starts on this branch). Written by engineering (Claude);
**Linux only, never native validation**; nothing an owner reported is resolved until the owner says so. Test Builds 1-5 untouched.

| Item | State | Evidence |
|---|---|---|
| D1: class B / C TABLE commands, opt-in per song (NEW-044) | implemented, Linux | s1; engine test; ui2_test TB10 |
| D2: gated song v41 | implemented (one switch byte so far; D2's modulation data will extend v41) | s2; COMPAT-005 |
| D4: built-in FX dial 12 units (~36 px at 1440 x 940) | applied | s3; ui2_test TB11; `evidence/tb6_2026-12-12/shots/wp4_final_*` |
| Validation (Linux) | ctest **33 / 33** (heritage 152 / 152 renders in `heritage.baseline`; engine; file; journeys; profiles); ui2_test **1144 / 1144** | s4 |
| Not yet: D3 smoothing, modulation panels and ModEngine extension (incl. 16 / 32 / 64 study), D7 GATE, effect upgrades, preset libraries, DSP-Lab, sanitizers | next | s5 |

## 1. D1 — NEW TABLE COMMANDS

- **The switch** `Song::tableCommands2` (shown as **NEW COMMANDS** on the TABLE page, both views; one undo step via the
  settings history). A new song has it on. A song from before v41 is opened **on only if none of its instrument or bank tables
  holds one of the new commands** (nothing can sound different), otherwise **off**: its inert commands keep doing nothing
  until the owner turns the switch on. The help line and status line say so ("NOT USED IN THIS SONG'S TABLES (NEW TABLE
  COMMANDS IS OFF)").
- **The commands** (Song.h `tableCommandIsNew`; the registry's names; the command window lists them only with the switch on):

| Cmd | In a TABLE row (switch on) |
|---|---|
| `0xy` | arpeggio on the table's own tick count (note, +x, +y), every tick the row lasts, on top of its NOTE |
| `3xx` / `Gxx` | glide from the current pitch to the row's NOTE: xx sixteenths of a semitone a tick (00: as last time) / over xx ticks |
| `4xy` / `7xy` | vibrato (pitch) / tremolo (level, sample voices) with the table's own phase, speed x, depth y; E4 / E7 set their waves |
| `5xy` / `6xy` / `Axy` | keep gliding / keep the vibrato, and the table's level x up or y down a tick (synths: their next note's velocity) |
| `EDy` | the row's NOTE, VOL and commands land y ticks late (fewer than the row lasts; its hop happens on time) |
| `Kxx` | the row plays xx/FF of the time (the player's own random numbers: renders repeat exactly) |
| `X0y` / `X3y` | the NOTE moved up to ±y semitones / the note again from a random place (X1 / X2 as before) |
| `Yxx` | the row's V / J glide over xx ticks |
| `!xy` | DUB THROW as in the pattern, on a track's notes only (PF-013 reverb throws stay deferred, D6) |

  Not implemented (class D or reasoned): E5 (finetune acts at a note's start; in a table T does it), E6 / EE / B / D / F
  (pattern flow, transport), I (the NOTE column), M (timing of the incoming note), `# @ $ &` (recursion / voice allocation),
  `?` (block passes). E9 and EC keep their once-on-the-row meaning; `$xx` / `&xx` and their precedence are unchanged.
- **Execution and precedence:** rows land as before (row 0 with the note, then every SPEED ticks; hops first). The table's
  per-tick **lane** runs on every tick of a row including the one it lands on (so SPEED 1 tables work), after the pattern's
  own tick effects; pitch from the table (NOTE + glide + lane) **adds** to the pattern's (`tblPitch`, synth bend), tremolo
  adds to the table's level; set-type commands keep the last-writer order of Phase 1 s2.1. Past the last row a vibrato /
  tremolo caught mid-swing is cleared; a NOTE without 3 / 5 / G jumps and ends any glide. A new note resets the lane.
- **Proof the old behaviour is kept** (`testTableCommandSupport`): switch off - every command a table did not run is still
  bit-identical to an empty column (32 / 32) and the 10 new commands change nothing (10 / 10); switch on - the 17 commands
  tables always ran are bit-identical to switch off (17 / 17), an empty column too; the 10 new commands are heard (10 / 10);
  K00 drops its row, KFF keeps it bit-identically.

## 2. D2 — v41

`SongFile.cpp`: `kVersion` 41; a song is written as v41 **only when the switch is on and a table uses a new command**
(`Song::needsV41`), else exactly as before (v37-v40); v41 adds one switch byte after v40's sections. Reading: v41's byte, or
for an older file the content rule of s1. A v42 file is refused ("saved by a newer version"; the existing newer-file check
moved from 41 to 42); Test Build 5 refuses v41 the same way (its `kVersion` is 40). COMPAT-005: plain golden song v37 and
on; used + on → v41 → on; used + off → < v41 → off with its command kept; a bank table counts; switching on later → v41.
D2's modulation data (s5) will extend v41's section before Test Build 6 is packaged.

## 3. D4 — 12-unit knobs

`MixerPage::fxDialUnits = 12` (option B): 24 px at 1024 x 700, **36 px at 1440 x 940**, 54 px at 2560 x 1440; every built-in
effect the same; cells label-wide (38 units), more controls on more rows. ui2_test **TB11** checks it at three sizes (same
dial and cell for DIMENSION / FILTER / FLANGER / DUB DELAY / VAST, 12 units, 36 px at the reference size, rows, no overlap,
inside the page, the module present, accents by kind). Screenshots: `wp4_final_<effect>_1440x940.png` (before / after),
`wp4_final_dimension_1280x800.png`, `wp4_final_vast_1280x800.png`, `wp1_table_command_window_1440x940.png`.

## 4. Validation (Linux, Release, GCC, this cloud VM; not native)

- ctest **33 / 33 passed**, including `heritage.baseline` (the 152 heritage renders), `engine.*`, `beta.journeys`,
  `drums.rehit`, the `profile.*` / `study.*` measurements (run on their own, no parallel build).
- `prv_file_test` ALL PASSED (COMPAT-005 new; the newer-file check now v42).
- ui2_test **1144 / 1144 PASSED, exit 0** (1127 + TB10's switch checks + TB11). Changed expectations, each for a decided
  change and none weakened: NEW-035's "not used" case is E50 now (E40 runs with the switch on; checked both ways); TB10's
  cell-help check covers both switch states.
- **Not run:** ASan / UBSan / TSan, native macOS / Windows, DSP-Lab measurements.

## 5. Next (continuing, no decision needed)

1. ModEngine extension (D2 data in v41): ENV (ADSR) and MSEG sources, LFO offset / delay / fade / one-shot / unipolar, 32
   steps and swing; the 16 / 32 / 64-modulator comparison (CPU, memory, format, worst case); no silent capacity change.
2. Device modulation panels (POLAR, collapsible, only supported sources), D3 parameter-specific smoothing for enhanced
   modulation only, D7 GATE mode in TREMOLO, then the effect upgrades in the review's priority order.
3. Preset libraries (TABLE first, using the new commands), browser, help; DSP-Lab request; sanitizers; the consolidated
   candidate for review and packaging approval.
