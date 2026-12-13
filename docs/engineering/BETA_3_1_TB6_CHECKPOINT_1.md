# Twisted Tracker — Beta 3.1 Test Build 6, Checkpoint 1: Phase 2 begun (WP4 FX device, WP1 TABLE command entry) (Paula's Revenge)

13 December 2026. Programme: TABLE & FX modernisation (TASK.md; PF-028, PG-027). Branch `b3.1/checkpoint-7` (no build starts
on this branch). Written by engineering (Claude): nothing here is independently verified; **Linux results only, never native
validation**; nothing the owner reported is resolved until the owner says so. Test Build 5 and Test Builds 1-4 are untouched.
Phase 1: BETA_3_1_TB6_PHASE1_SPECIFICATIONS.md (decisions D1-D7 in its s9, still open).

| Item | State | Evidence |
|---|---|---|
| WP4 / PG-027: one knob size for every built-in effect, accent module border (POLAR, IA-017) | implemented, Linux | s1; screenshots `evidence/tb6_2026-12-12/shots/wp4_*` |
| WP1: a TABLE row's command entered with the pattern's EFFECT COMMANDS window and the registry's names | implemented, Linux | s2; `wp1_table_command_window_1440x940.png`; ui2_test TB10 |
| WP2 / NEW-044: engine test pinning today's TABLE behaviour | added, passes | s3 |
| WP13: TABLE ? help's command list from the registry (names changed to the registry's) | implemented | s2 |
| Validation (Linux, this cloud VM) | prv_engine_test ALL PASSED; ui2_test 1127 / 1127 PASSED | s4 |
| Class C TABLE commands, modulation panel, v41 data, classic-FX smoothing | **not started: wait for D1 / D2 / D3** | Phase 1 s9 |

## 1. WP4 — the standard POLAR built-in FX device (PG-027)

**Cause (Phase 1 s5):** the POLAR FX page gave each control `page width / parameter count` and drew the dial at 0.9 x the
cell, so the dial grew as the effect had fewer controls (DIMENSION's three dials ~230 px at 1440 x 940).

**Change** (`Source/ui/MixerPage.{h,cpp}`, `Source/ui/Widgets.cpp`; POLAR only - the classic layout is unchanged):
- `MixerPage::fxDialUnits` (one value, default **19 units = the POLAR synth dial**, 57 px at 1440 x 940) sets every built-in
  effect's dial; cells are 38 units wide (the longest names: ENV AMOUNT, PRE-DELAY, THRU-ZERO) and dial + 19.5 units high, from
  `Theme::px` only (the app's display scaling). Controls fill rows left to right and wrap; an on / off key whose words need it
  takes two cells ("THRU-ZERO: OFF" was cut short in a one-cell draft). Only if a 12-control effect could not fit the page's
  height do all effects' cells shrink together (a property of the window, never of the effect).
- `PixSlider` rotary: the dial is at most `dialPx` units (a big cell no longer means a big knob); name / value rows at
  px x 8 at either dial size.
- The knobs sit in a module whose border takes a restrained per-type accent (`MixerPage::fxAccent`): filters cyan (the POLAR
  rim colour), PHAT CRUSHER amber, DRIVE / CRUSH muted orange, delays blue, reverbs violet, modulation turquoise, COMPRESSOR
  muted gold; drawn at the modular border's strength (thin line, faint halo), selection keeps the stronger cyan. The 3 slots,
  routing, header rows (EFFECT / PRESETS / PLUG-IN, BYPASS / DEFAULTS, TRACK / LEARN / MODULATE), macros, automation stars, the
  EQ page and hosted plug-in editors are untouched (PluginEditorArea not changed).
- Logged POLAR-only: **IA-017** (INTERFACE_ALIGNMENT_REGISTER.md).

**Screenshots** (`tools/gui_audit`, `GA_TB6FX`, before = this branch before the change, same run, POLAR, Xvfb + openbox):
`wp4_<effect>_1440x940.png` - before / after at 19 units / after at 12 units (the brief's 36 px), for DIMENSION (3 controls),
FILTER (4), DRIVE (5), DELAY (6), FLANGER (7), PHAT CRUSHER (8), DUB DELAY (10), VAST (12); `wp4_after19_dimension_1280x800.png`
and `wp4_after19_vast_1280x800.png`. **D4 (dial size) and D5 (accents) are the owner's, from these pictures.** Native
screenshots come with the consolidated build's native GUI step (not run).

## 2. WP1 — TABLE command entry as in the pattern (and WP13's help list)

- **One source** (`Source/engine/Commands.{h,cpp}`): `tableSupports (cmd, param)` (what the TABLE player runs today, E by
  sub-command, X by X), `tableCommandList()` (HOP, then the registry's own entries a table runs, registry order and names,
  with the TABLE meaning as the overview where a row means something else), `describeTableCommand (cmd, param)` (the cell help
  line). `TablePage`'s private command list (its own names: "AGAIN (RETRIGGER)", "PITCH UP A STEP"...) is gone.
- **Right-click on FX1 / FX2** opens the pattern's EFFECT COMMANDS window (`CommandPicker`: the same list keys, digit
  builder, wheel, examples, INSERT / CANCEL), over the window from the TABLE page's top as the pattern places it, listing the
  table's commands; it opens on the cell's command; **CLEAR (DEL)** (new, shown only when the owner of the window sets it -
  the TABLE page) takes the command out. `CommandPicker` gained `entries` (null = the whole registry: the pattern is
  unchanged, ui2_test checks it) and `onClear`.
- Each pick and each CLEAR is **its own undo step** (typed digits still merge into one, as before).
- Kept as approved: typing a command's character puts in the table's own starting values (E90, L80, >00, S01, T88, Z06, X12;
  the ? help documents three of them); the cell help's TABLE meanings (NEW-035) word for word; nothing in the player changed.
- Newly **listed** (they already ran in a table; only the old menu omitted them): E1, E2, E8, EA, EB. Newly **described as
  not used in a table**: X0 / X3 (they act when a note starts; in a row they change nothing - the player is unchanged).
- **The ? help's command list** is generated from `tableCommandList()`: the registry's names ("E9  RETRIGGER - IN A TABLE:
  PLAYS THE NOTE AGAIN..." where it said "AGAIN (RETRIGGER)"). ui2_test's TB help check was updated to the registry name
  (the only expected-text change; nothing weakened).

## 3. WP2 / NEW-044 — today's TABLE behaviour pinned

`Tests/EngineTest.cpp testTableCommandSupport` (deterministic): every known command and sub-command that `tableSupports`
says a table does not run, put in a row, renders **bit-identically** to an empty column (**32 / 32**); 17 that it runs, with
audible values, are heard (**17 / 17**); `tableCommandList` has 28 entries, all run by a table. This is the baseline D1 must
keep: any class C command later executed in a table changes this test only under the opt-in D1 decides.

## 4. Validation (Linux, Release, GCC; not native)

- `prv_engine_test`: **ALL PASSED** (incl. the new test). ctest's other programs (heritage renders 152 / 152, file, journey,
  instrument, processor) were **not run** at this checkpoint: no engine, DSP or file code changed (`Commands.cpp` only adds
  functions); they run in the consolidated validation.
- `ui2_test` (Xvfb + openbox): **1127 / 1127 PASSED, exit 0** (1107 before + 20 TB10 checks at 1024 x 700 and 1440 x 940).
  One earlier run, made while the engine tests compiled in parallel, failed one timing measurement - "MUTATOR: painting never
  holds the audio lock past 1 ms (3.002 ms)" - and the four TB10 checks then being corrected (a test that typed with the cursor
  mid-cell; a CLEAR merged into the pick's undo step - corrected in the code: picks and CLEAR are their own steps). The timing
  check passed in both quiet reruns; it is an environment-sensitive measurement under CPU contention, kept as it is.
- **Not run here:** ASan / UBSan / TSan, native macOS / Windows, the GUI screenshots' native set, DSP-Lab. Due in Phase 5 /
  the consolidated Test Build 6 validation.

## 5. Owner testing (incremental; for the consolidated Test Build 6 checklist, not now)

1. A built-in effect with few controls (DIMENSION) and one with many (VAST) on the FX page: the knobs are the same size;
   VAST wraps to a second row; nothing overlaps; the module border's colour suits the effect.
2. TABLE: right-click a row's FX1: the pattern's command window opens with the table's commands; pick RETRIGGER: E90 in the
   cell; undo removes it; right-click again, DEL: cleared.
3. TABLE ?: the command list uses the same names as the pattern's window.

## 6. Outstanding

- **Owner decisions D1-D7** (Phase 1 s9), now with D4 / D5's pictures. Class C TABLE commands (D1), the device modulation
  panel and v41 data (D2), classic-FX smoothing (D3), PF-013 (D6), the rhythmic gate (D7) wait for them.
- Phase 2 next without a decision: the TABLE preset library's format and browser (WP9 / WP11, using only commands a table runs
  today), the DSP-Lab request note for WP14, ASan / UBSan of the new UI paths.
- ChatGPT's review of Phase 1 and this checkpoint. Everything else unchanged: STATUS.md's open lists, the registers, Test Build 5
  owner testing and NEW-043.
