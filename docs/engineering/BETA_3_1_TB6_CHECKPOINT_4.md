# Twisted Tracker — Beta 3.1 Test Build 6, Checkpoint 4: 32 modulators (D8), device modulation panels (WP8), the modulation design (Paula's Revenge)

13 December 2026. Under the TB6 Checkpoint 3 review (`docs/tasks/BETA_3_1_TB6_CP3_INDEPENDENT_REVIEW.md`: provisional acceptance of
CP3; **D8 32 modulators formally approved by the owner**; continue autonomously) and the owner's instruction of 13 Dec 10:39 ("the
modulation section should follow the same design as the rest of the effects section, no sliders anymore"). Code `76a80de` on branch
`b3.1/checkpoint-7` (no build starts on it). Written by engineering (Claude); **Linux only, never native validation**; nothing
an owner reported is resolved until the owner says so. Test Builds 1-5 untouched. Work-package register: `BETA_3_1_TB6_WORK_PACKAGES.md`.

| Item | State | Evidence |
|---|---|---|
| s1 D8: 32 modulators x 8 routes (256), inside the gated v41 | implemented, Linux | s1; `EngineTest` "32 modulators, 256 routes"; COMPAT-007; ui2_test TB13 |
| s1 nothing cut short: damaged counts / numbers refused; earlier builds refuse v41 | implemented, Linux | COMPAT-007 (7 damaged files, all refused with a message) |
| s1 no slot taken over; full set reported | implemented, Linux | TB13, `testModCapacity32`, `testDeviceMods` |
| s2 WP8 device modulation section (LFO 1 / 2, ENV 1 / 2, FOLLOWER, STEP), views of the song's modulators | implemented, Linux (POLAR) | s2; `engine/DeviceMods.*`; ui2_test TB14 |
| s2 graphs and editors: LFO wave / DRAWN points, ADSR handles, MSEG points / curves / SUSTAIN, STEPPER 1-32 bars, GATE steps | implemented, Linux (POLAR) | s2.3; TB14; `testDeviceMods` (graph = engine) |
| s2 BYPASS (a modulator moves nothing, routes kept; v41 flags bit 3) | implemented, Linux | `testDeviceMods`, COMPAT-007, TB14 |
| s2.5 owner, 10:39: the MODULATION page and the sections in the FX device's design (knobs, no sliders) | implemented, Linux (POLAR) | TB13 (knob check), shots s4 |
| s3 ENV: a note ending during the attack (review s5) | reviewed and documented, **not changed** | s3 |
| Validation (Linux) | see s4 | s4 |
| Not yet: WP7 / D3 effect upgrades, WP9-11 presets and browser, WP12 integration tests and CP2 s1 TABLE coverage, the rest of WP13, TSan and full-app sanitizers, native | next | s5 |

## 1. D8: 32 modulators (owner, 13 Dec 2026)

**Capacity.** `kMods` is 32 (`Source/engine/ModTypes.h`, `PRV_MOD_CAPACITY` default), 8 routes each: 256 routes. `kModsLegacy = 16`
names the modulators every earlier build holds. The production engine is the capacity study's 32 configuration (same source,
same constant): the production build measures MODULATION 24.8 KB, the mixer's settings 114.4 KB (both +0.2 KB over the study's
24.6 / 114.2 for WP8's BYPASS flag), ModEngine 16.7 KB. The 16-modulator assumptions audited: every loop and array uses `kMods`;
the automation target space (`kModMacroBase` 3000 + 32 < `kInstMacroBase` 4000) has room; the only place sized by eye was the
MODULATION page's list (now two banks, below). No 64.

**Song format (inside v41, no v42).** `ModSettings::usesBeyondLegacy()` (a modulator 17-32 in use) and
`Song::usesModMacroBeyondLegacy()` (a track's V / J knob or an AUTOMATION lane on the MACRO of 17-32) make a song v41; a song
using only 1-16 keeps its earlier version (COMPAT-007: the golden song with modulators 1 and 16 is still v37). An earlier build
refuses v41 ("saved by a newer version"), so none of them can drop modulators 17-32 (their readers kept only `i < 16`). The
reader never cuts modulation short: **a count or a number no build writes is a damaged song, refused with "The modulation part of
this song is damaged."** - more modulators than 32 (16 for a song from before v41), a number past 32 (or past 16 before v41), the
same number twice, more than 8 routes, and the ModEngine extension section's count / number past 32. (Before, a number past the
capacity was skipped silently.) The writer is unchanged: numbers are bytes. Route targets that no longer exist keep their old,
lenient handling (unchanged legacy behaviour).

**No slot taken over.** `ModSettings::firstFree()` (no source, no routes) is the only way a modulator is chosen for the user
(the DUCK helper and the device sections); with none free it returns -1 and nothing changes. `used()` counts them.

**MODULATION page (every skin).** The list shows 16 at a time with **1-16** / **17-32** keys above it, each with its count in use
("17-32: 3 ON"); selecting a modulator shows its bank; **ALL 32 IN USE: CLEAR ONE** under the list when none is free (IA-020).
Before / after: `evidence/tb6_2026-12-13_cp4/shots/before_modulation_*`, `d8_modulation_*` (the D8 build), `after_modulation_*`.

**Tests.** `EngineTest` "32 modulators, 256 routes": slots 1, 16, 17, 31, 32 each its own; several routes on one control add;
modulator 32's MACRO by V / J; all 32 on with every kind of source and all 256 routes at 44.1 / 48 / 96 / 192 kHz x 32-2048
samples: finite, in range, deterministic, **no allocation** (`pluginSets` keeps its reserve); the DUCK helper refuses with all 32
in use and takes exactly the one cleared. The legacy modulator trace (written by the engine before the extension) still matches
**24,600 / 24,600 values, difference 0** with the capacity at 32 (the trace holds the 16 it was written with; 17-32, off, must
put out 0). COMPAT-007: 1-16 saved as before; 17, 31, 32 each v41 and back in their own slots; all 32 x 8 routes with the
extension on some, a MACRO of 27 on V and of 32 in a lane: back exactly, written the same twice; a MACRO of 17 alone makes v41, of
16 doesn't; the version check one on refuses; seven damaged files refused. ui2_test TB13 (three sizes): banks, editing 17 / 31 /
32 with undo and redo, the full set reported, a new modulator refused, CLEAR frees exactly one.

## 2. WP8: device modulation panels (POLAR)

### 2.1 Views of the song's modulators (`Source/engine/DeviceMods.*`)
No second framework. A built-in effect's tabs are **LFO 1, LFO 2, ENV 1, ENV 2, FOLLOWER, STEP** - ENV only on an instrument's or a
track's inserts (notes reach them), never on a return or the master (Phase 1 s4.2); none for an empty slot or a plug-in (its
editor untouched). A tab shows the song modulator of its kind with a route to the slot: LFO 1 the first such LFO by number,
LFO 2 the second; ENV 1 / 2 an ENV or an MSEG; FOLLOWER a FOLLOWER; STEP a STEPPER. Others moving the effect (a third LFO, a
RANDOM, a MACRO) are counted on the empty tab ("n MORE MOVE THIS EFFECT FROM THE MODULATION PAGE"). The MODULATION page lists the
same modulators: both edit the same settings (TB14: a RATE set on the panel is the page's, a change made elsewhere shows on the
panel). Nothing is stored for the views (no format change): which modulator a tab shows follows from the routes.
- **ADD** (`addDeviceModulator`): a free modulator only, the tab's source with its defaults, one route to the picked control
  (+50%); a track's insert follows that track's notes, an instrument's any track (the ModEngine follows tracks, not instruments;
  the notes key changes it); LFO 2 / ENV 2 after LFO 1 / ENV 1. None free: refused, the status says ALL 32 MODULATORS ARE IN USE
  ... (NOTHING WAS TAKEN OVER), the tab offers the MODULATION PAGE.
- **REMOVE** (`removeDeviceModulator`): only this effect's routes go (the rest move up, as on the MODULATION page); a modulator
  still moving something else is **kept** with its number; one with nothing left is cleared and free again.
- **TARGETS**: the effect's controls it moves (`deviceTargets`: never the GATE's mode or steps), another control, its polarity, set
  amounts, removing one; an AMOUNT knob for the first.

### 2.2 The section (`Source/ui/DeviceModPanel.*`, placed by `MixerPage::layoutEffect`)
Under the effect's knobs, never changing their size: header (the tabs with a lit LED where a tab holds a modulator, **BYPASS**,
**MOD n** - open it on the MODULATION page, bypass it, remove it from this effect - and the fold key), then a fixed body (two rows
of the effect grid's cells): the graph on the left, the modulator's controls as the **same 12-unit knobs** (`MixerPage::fxDialUnits`,
D4) and keys two to a cell, and the bipolar AMOUNT knob. Per tab: LFO - SHAPE, RATE, PHASE, OFFSET, DELAY, FADE, SYNC, the trigger
(FREE / RETRIG / ONE-SHOT), UNIPOLAR, DRAWN, the notes; ENV - ATTACK, DECAY, SUSTAIN, RELEASE, ONE-SHOT, the notes, MSEG; MSEG -
LENGTH, SYNC, LOOP, RETRIG, the notes, ADSR, RESET; FOLLOWER - TRACK, ATTACK, RELEASE, GAIN; STEP - RATE, STEPS (1-32: up to 16 the
old STEPS knob, saved as before; more the STEPPER's own count, v41), GLIDE, SWING, the trigger, the notes. The brief's list maps
as: source = the tab (ENV's kind by MSEG / ADSR), destination / amount / polarity = the AMOUNT knob and TARGETS (bipolar: left of
the middle turns it the other way), enable / bypass = BYPASS, rate / phase / offset / delay / fade / sync = knobs and keys, depth =
the route amount, trigger mode = the trigger key and the notes, clear = REMOVE / REMOVE THIS TARGET, undo / redo = every edit an
undo step (a knob drag one step: `history.mixer (label, merge)`).

**BYPASS** (`ModExt::bypass`): the engine skips the modulator (output 0, no routes, no plug-in sets) and keeps its source, settings
and routes; the MODULATION page has the same key (beside CLEAR) and reads "(OFF)". Saved in v41's extension record (flags bit 3:
`x.any()`), so a bypassed modulator makes v41; readers before WP8 never saw a v41 with it (v41 is unreleased).

### 2.3 The graphs (`Source/ui/ModGraph.*`) - drawn from the engine
- **LFO**: one cycle with PHASE, UNIPOLAR, OFFSET, from `modLfoWave` / `modLfoFinish` - the engine's LFO code moved into two
  functions both the engine and the graph call (the legacy trace proves the move changed nothing: 24,600 / 24,600, difference 0;
  `testDeviceMods`: graph against engine, 5 shapes with UNIPOLAR / OFFSET / PHASE, largest difference 0). **DRAWN**: points dragged,
  double-click adds / removes, a drag between points bends the line, right-click: remove, straight, reset.
- **ENV**: `modPreview` runs a ModEngine of its own (a note held through attack, decay and a while of sustain, then let go) - the
  curve is the engine's; the dashed line is the note's end; handles for ATTACK, DECAY with SUSTAIN, RELEASE.
- **MSEG**: `modShapeAt` (the engine's function); up to 16 points; the first stays at 0 and the last at 1, no point passes its
  neighbours (TB14: dragged past one, kept before it); SUSTAIN HERE on a point's menu (its index follows inserts / removals).
  Snapping: sixteenths across, eighths up; Shift: free.
- **STEP**: `modStepValue` bars, 1-32, drawn with the mouse, the step playing lit (`uiStep`).
- **GATE** (`Source/ui/GateStepEditor.*`): a TREMOLO with its GATE on opens the section on its own **GATE STEPS** tab: 8 / 16 / 32
  cells, click / drag to open or shut (a drag paints the first click's state, one undo step), right-click COPY / PASTE / RESET /
  ALL OPEN / ALL SHUT / INVERT / SHIFT, the step playing lit from `MixerEngine::uiFxStep` (`Effect::position()`, the TREMOLO's
  `gNow`: display only, never read by the sound). The packed steps stay hidden parameters, never knobs or targets; GATE / STEPS /
  SWING / SMOOTH / RATE / SYNC / DEPTH remain the device's knobs. (Placed first as a strip under the knobs; at 1440 x 940 on an
  instrument's insert the section then no longer fitted, so the steps became the section's first tab.)
- Repainting: the page's timer asks; a graph repaints only when its step / output changed by more than 1 %, the GATE only when its
  step moves.

### 2.4 Owner's design instruction (13 Dec, 10:39)
"The modulation section should follow the same design as the rest of the effects section, no sliders anymore." Read as both
places (said to the owner at the time): **the MODULATION page under POLAR** now lays its controls out as the FX device's 12-unit
knobs and keys in cells inside a module (recessed, border in POLAR's modulation colour), and each target as its owner's key over the
control's bipolar AMOUNT knob, four to a row (X on the key's menu; double-click AMOUNT +50% as before) - `ModPage::layoutPolar`
(IA-022); **the device sections** were already knobs and keys and now carry the same module border. Other skins unchanged
(POLAR-first). Recorded in GOVERNANCE.md ("Modulation design") and the interface alignment register (IA-020..022).

## 3. ENV: a note that ends during the attack (review s5)
Behaviour (`ModEngine::run`, ENV): the attack is a straight rise from where the envelope is; when the gate closes during it,
`relPending` is set, **the attack finishes (to 1.0) and the envelope goes straight to its release from 1.0**, skipping decay and
sustain. Measured (`testDeviceMods`): a note a quarter of the attack long still peaks at 1.000, at the attack's end.
- Musically: short notes always reach full level (a "complete attack" envelope, as some analogue AR / trigger envelopes do);
  with long attacks and short notes the modulation is longer and fuller than a gate-following ADSR (which would release from
  where the attack had got to).
- Compatibility: ENV is new in Test Build 6 (unreleased, v41): no released song depends on it. Changing it later changes only
  TB6-era songs and the checks written for it (`EngineTest` ENV GATE).
- **Not changed** (review s5). If a gate-following option is wanted it would be a new setting (never a re-mapping), for the
  owner / review to decide. The help says what it does.

## 4. Validation (Linux, Release, GCC, this cloud VM; not native)
Timing-sensitive suites run with nothing compiling (standing rule).
- **The D8 build** (D8 only): ctest **37 / 37** (`evidence/tb6_2026-12-13_cp4/ctest_d8_linux.txt`, heritage 152 / 152 in
  `heritage.baseline`), ui2_test **1211 / 1211** (1151 + TB13's 60; `ui2_test_d8_linux.txt`).
- **The checkpoint build** (D8 + WP8 + the design change): `prv_engine_test` PRV_ONLY=modext 0 failed (legacy trace 24,600 /
  24,600; 32 modulators; device modulation; GATE position), `prv_file_test` ALL PASSED (COMPAT-007 incl. BYPASS), ui2_test
  **1278 / 1278** (+ TB13's knob check, + TB14's 64: `ui2_test_linux.txt`), ctest **37 / 37** (heritage 152 / 152; `ctest_linux.txt`).
- An earlier full run of the checkpoint build had 4 failures, all in TB14's own new checks (a fold-height threshold one pixel too
  tight; a "showing" test of a window never put on the desktop): corrected in the test (not the app) and the whole suite run again.
- **Screenshots** (POLAR, `gui_audit`; `evidence/tb6_2026-12-13_cp4/shots/`): `before_modulation_*` (code before D8) /
  `d8_modulation_*` / `after_modulation_*` at 1440 x 940 and 1280 x 800 (modulator 1 and 32 selected); the device sections after
  (before = the FX page without one: CP3's `GA_TB6FX` shots): `after_device_empty_*`, `_lfo_drawn_*`, `_env_adsr_*`, `_env_mseg_*`,
  `_step_*`, `_tremolo_gate_steps_*`; ui2_test's `tb13_modulation_32_polar.png`, `tb14_device_mods_polar.png`, `tb14_gate_steps_polar.png`.
- **ASan + UBSan** (Debug -O1, `-fsanitize=address,undefined`, UBSan not recoverable) on the checkpoint code: `PRV_ONLY=modext`
  (modulation, the extension, 32 modulators, device modulation, the GATE) and `PRV_ONLY=studio`: 0 failed checks, **0 sanitizer
  reports**; `prv_file_test` ALL PASSED, 0 reports. **Planted controls**: `PRV_PLANT_MODEXT=ubsan` reported (signed overflow);
  `=asan` reported by UBSan's object-size check first in that build, so also run in an ASan-only build: **AddressSanitizer
  heap-buffer-overflow** at EngineTest.cpp:5694 (the clean run there: 0 reports). Evidence: `sanitizers.txt`.
- **Not run this checkpoint:** TSan and full-app sanitizers (WP15, before the candidate; the new code adds no thread - the panel
  reads the engine's existing atomics and a new display-only atomic, `uiFxStep`), native macOS / Windows, DSP-Lab. Capacity
  measurements natively at the consolidated validation (review s2).

## 5. Next (continuing, no decision needed)
1. WP7 in the review's order with D3's parameter-specific smoothing (FILTER, AUTO-FILTER, MORPH first; legacy proven by golden
   renders before each change; NEW-046 measured, not corrected).
2. CP2 s1 / WP12: the extra deterministic TABLE command coverage and the TABLE-FX-modulation precedence tests.
3. WP9-11: presets (validated against the registry; FX presets with modulation load only into free modulators, saying so when
   there are too few) and the browser.
4. WP13 the rest of the help; WP15 TSan and full-app ASan / UBSan with planted controls; the consolidated candidate's delivery list.

Decisions asked: none. (For review: s3's ENV behaviour kept as it is; the GATE's steps as the section's first tab.)
