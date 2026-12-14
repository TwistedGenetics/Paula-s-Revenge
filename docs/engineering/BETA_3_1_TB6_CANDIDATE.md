# Paula's Revenge — Beta 3.1 Test Build 6: the consolidated candidate (delivery list, for independent review)

13 December 2026. The one consolidated Test Build 6 candidate asked for by the CP3 review brief (s18) and the owner's instruction
after Checkpoints 6 / 7 (`docs/tasks/BETA_3_1_TB6_CP6_CP7_REVIEW.md`). Written by engineering (Claude), which never accepts its own
work: **implemented and tested on Linux, not reviewed, not native, not owner-confirmed.** Branch `b3.1/checkpoint-7`; not merged
to main; Test Builds 1-5 untouched as fallbacks. **Packaging:** the owner asked for an app download on 14 Dec 2026 00:41 ("please
keep going and give me an app download"), as he authorised Test Builds 3-5's packaging runs: run 49187500847 on
`integration/beta-3.1-test-6` (s15). That build is an owner-testing build of this candidate **before** its independent review.

## 1. Final source commit
**`c14cdb8`** (code; this document and the evidence follow in a `[skip ci]` commit). The packaging run's source is `4385002` on
`integration/beta-3.1-test-6` = `c14cdb8` + the build label (`CMakeLists.txt` only: `beta.3.1-test.6`). Since Checkpoint 8 (`c58551e`):
`fa95ebd` (WP15: the last stepping continuous controls under D3 - TAPE ECHO / MULTI-TAP TONE, COMPRESSOR KNEE; `app.tb6browse`;
`profile.fxcost`; `prv_tb6_inventory`; the WORKBENCH diagnostic), `30c507f` (NEW-043 diagnostics in ui2_test; the audio-thread
section on its own; the matrices' wording) and `c14cdb8` (the two full-app ASan findings, s10). **After the packaging runs**
(on `b3.1/checkpoint-7`, not in the Test Build 6 DMG): `b1138c5` NEW-052 (test only; in the replacement run), `920dce0` NEW-043's
test plug-in size (test only), `9fb3873` NEW-043's ATTACH focus correction (app; Windows) - Linux after them: ctest 39 / 39,
ui2_test 1349 / 1349, heritage 152 / 152.

## 2. Work-package register
`BETA_3_1_TB6_WORK_PACKAGES.md`: WP1-WP15, each with its state, evidence and next step. All fifteen implemented on Linux; WP14
(DSP-Lab) waits on DSP-Lab's answers (s8).

## 3-7. Matrices and inventories (written from the code: `Tests/Tb6Inventory.cpp`, `docs/engineering/tb6_inventory/`)
| Deliverable | File | In one line |
|---|---|---|
| TABLE command compatibility matrix | `tb6_inventory/TABLE_COMMAND_MATRIX.md` (and PHASE1 s1) | 27 commands run in every song, 18 more with NEW TABLE COMMANDS (D1, per song), 14 never in a TABLE (kept, do nothing: NEW-044) |
| Built-in FX capability matrix | `tb6_inventory/FX_CAPABILITY_MATRIX.md` | 25 effects, every control: target / switch / setting, new in TB6, and D3 **measured** per control (smoothed, unchanged and why, or not judged) |
| Modulation destination matrix | `tb6_inventory/MODULATION_DESTINATION_MATRIX.md` | 9 sources x {effect controls in 246 slots, plug-in parameters, track VOLUME / SENDS}: every source reaches every destination |
| 32-modulator capacity | `evidence/tb6_candidate/ctest_full_linux.log` (profile.modcap16 / 32 / 64), CHECKPOINT_3 s3, CHECKPOINT_4 s1, COMPAT-007, TB13 | 32 x 8 = 256 routes; MODULATION 24.8 KB per mixer copy; worst case (all on, 8 routes) 0.09-1.32 % of one core, 44.1-192 kHz, blocks 32-1024; 0 audio-thread allocations |
| Factory TABLE preset inventory | `tb6_inventory/TABLE_PRESET_INVENTORY.md` | 512 in 18 categories; 148 use NEW TABLE COMMANDS; Test Build 4's 14 kept exactly |
| Factory FX preset inventory | `tb6_inventory/FX_PRESET_INVENTORY.md` | 512 for 25 effects in 19 styles; the 116 earlier presets kept exactly; 73 bring a modulator |

## 8. DSP-Lab reconciliation and evidence
- The requests: `DSP_LAB_REQUEST_TB6.md` s1-s6 (ModEngine, D3 across WP7, the new controls, RING aliasing, the delays' extreme
  output levels for the headroom assessment, NEW-046, the libraries' loudest presets and longest tails). For the owner to pass on.
- DSP-Lab as it stands (read only, `development/m2-advanced` at `7fd0100`, round 17 checkpoint 1, 11 Dec 2026): it has studied the
  product up to Test Build 3 (`1a391ea`) and has **no Test Build 6 analysis yet**; nothing here is reconciled against DSP-Lab
  measurements of Test Build 6, and none is claimed.
- Its standing requirements, against this candidate: reverb / delay tails never truncated (no tail code touched; tails measured,
  s10); no experimental DSP in defaults (none added; the experimental limiter not activated); the 152 heritage renders
  byte-for-byte (152 / 152, s9); saved slice points, manual slicing and CHOPPAGE unchanged (not touched); no limiting or gain
  reduction to hide levels (the extreme delay levels are reported, not limited); round 17 s5 "no unrecognised command may become
  an arpeggio" - NEW-048 was exactly that inside a TABLE lane (a left-over value played as command 0) and is corrected (s11);
  NEW-046 measured and kept as a documented finding (owner).
- Open with DSP-Lab (WP14): every item of `DSP_LAB_REQUEST_TB6.md`; its handover items for the product (R16 s6-s7 P-3..P-5,
  R17 part 1 R-PA-18..24, PV-1..10) are outside Test Build 6 and stay where STATUS.md lists them.

## 9. Full regression results (Linux, this cloud VM; never native validation)
- **ctest 39 / 39, one complete clean run on the final code `c14cdb8`** (idle; `ctest_full_linux.txt`, whole output
  `ctest_full_linux.log`; an earlier complete run on `fa95ebd` was 39 / 39 as well):
  heritage 152 / 152 unchanged (largest difference 0); engine.all; files.robustness (COMPAT-001..009, WP12-PERSIST);
  app.tb6browse; the capacity studies; profile.fxcost.
- **ui2_test 1349 / 1349, a complete clean run on `c14cdb8`** (`ui2_test_linux.txt`, idle; one earlier attempt was cut off at TB16
  by the cloud machine restarting - its display went with it - `ui2_test_linux_interrupted_by_vm_restart.txt`; TB16 alone then 44 / 44).
  On `30c507f`: 1349 / 1349 (`ui2_test_linux_30c507f.txt`), and the full run before that one failed one
  check, 1348 / 1349 - "VST3 PRV Test FX: DETACH with the app's window moved - its window opens over the app's window" (the window
  at 65, 84, not over the app's window at 325, 160) - with a window manager started seconds before the run; the section alone passed
  3 times out of 3 and the next full run passed. Kept as an environment-sensitive finding (`ui2_test_linux_run1_failed.txt`; NEW-050), not
  counted as a pass.
- File compatibility: COMPAT-001..009 (v41 gating of every TB6 addition; songs without them open in earlier builds); legacy
  modulation 24600 / 24600 values identical; legacy effects 67 / 67 renders identical with SMOOTH FX MOVES off, 22 / 22 still with
  it on; 32-modulator capacity tests; preset library validation (EngineTest WP9 / WP10, both 0 failed).
- The WORKBENCH timing finding (CP3 s4: 4.043 ms once, both cores compiling): ui2_test now prints the paint run's long holds; run
  10 times under a two-core compile: longest lock wait 0.000 ms, no hold past 0.5 ms, the audio block itself up to 16.3 ms (the
  audio thread preempted). Not reproduced; consistent with PR-AUD-018 (waits under saturation are holder / waiter preemption).
  It recurred once in the ASan GUI run (s10: 3.741 ms, no hold past 0.5 ms). Registered as NEW-049 (`workbench_under_load.txt`).

## 10. Full sanitizer results (`sanitizers.txt`)
- **Full-app ASan + UBSan, every ctest suite** (26, all but the timing-only profile label): 0 sanitizer reports in any suite. Two
  findings, both in test code, corrected in `c14cdb8`: engine.all's stack overflow (EngineTest kept Songs and ~1 MB Players on the stack
  - NEW-036's rule; now on the heap; engine.all then PASSED under ASan, 0 reports). app.processor: PR-AUD-018's absolute 2 ms timing
  check fails under the instrumentation (3.911 ms loaded, 2.520 ms idle; Release 0.000 ms) - recorded, not counted as a pass.
- **Full-app ASan + UBSan, ui2_test** (the whole app with its GUI): the first run stopped on a heap-use-after-free - the test held a
  pointer into the preset browser's list across LOAD (the browser now hands its callbacks a copy); on `c14cdb8` it ran to its end,
  **1348 / 1349, 0 sanitizer reports**, the one failure NEW-049's timing check (3.741 ms, engine.all's ASan run on the other core);
  run again with the machine otherwise idle (under gdb): **1349 / 1349, 0 sanitizer reports**. JUCE debug assertions noted (NEW-051:
  an AsyncUpdater deleted off the message thread after the TB7 VST3 section, twice in run 2, not in run 3 - intermittent, to investigate).
- **Planted controls reported:** UBSan signed overflow; ASan alone heap-buffer-overflow.
- **TSan:** app.tb6browse (meters, FX AUDITION / LOAD, TABLE presets against the audio thread) 0 reports, its planted race reported (6);
  app.tablepublish 0 (control 1), app.tablepreview 0.

## 11. CPU and memory (`profile.fxcost` in `ctest_full_linux.log`; this VM, one core, wall time - native at the next scheduled build)
- Each effect alone, SMOOTH FX MOVES off / on, every continuous control moving each 256-sample block: at 48 kHz from 0.15 %
  (FILTER, DELAY) to 2.9 % (PHAT CRUSHER) of real time; the dearest at 192 kHz PHAT CRUSHER 11.8 %. D3's own cost: the classic
  effects that interpolate per sample 1.2-2.0 x their small cost (DRIVE 0.15 → 0.30 % at 48 kHz), the studio effects 0.94-1.11 x.
- Libraries: FX 512 presets about 158 KB, TABLE 512 about 224 KB; each built on first use in under 1 ms; the browser's search
  0.35-0.43 ms a keystroke.
- Modulation: s3-7 (capacity). The audio thread: 0 allocations (capacity study, PR-AUD sweeps in ctest).
- **Native (macOS runner, run 49193381669's profile.fxcost):** the dearest PHAT CRUSHER at 192 kHz 6.07 % of real time; FILTER 0.105
  → 0.184 % and DRIVE 0.091 → 0.169 % at 48 kHz with SMOOTH FX MOVES on; libraries 148 / 214 KB, built in 0.34 / 0.22 ms; search
  0.26-0.30 ms a keystroke (`evidence/tb6_2026-12-14_replacement/native/macos/lock-profile.txt`).

## 12. POLAR application screenshots (actual, Linux; native ones come from the native GUI step)
`evidence/tb6_candidate/shots/` from the final run: tb12 TREMOLO GATE, tb13 32 modulators, tb14 device modulation (and GATE
steps), tb15 COMPRESSOR GAIN REDUCTION, tb16 TABLE and FX preset browsers. Before / after pairs per change: `evidence/tb6_2026-12-12/`,
`tb6_2026-12-13/` (TREMOLO), `tb6_2026-12-13_cp4/` (modulation, device panels), `tb6_2026-12-13_cp8/` (WP7 controls, browsers).

## 13. Remaining limitations
- Native: macOS passed every gate in the owner-authorised packaging run (s15); Windows: see `BETA_3_1_TEST_BUILD_6.md`.
- Windows: ui2_test 1345 / 1349 in the replacement run - NEW-043 diagnosed by its state lines (three: the test plug-in 2 px too tall for
  Windows' page, corrected in the test; one: the keyboard after ATTACH, corrected in the app after the build) - and no ASIO: Windows not
  distributed until every Windows gate passes; both corrections await the next scheduled native build.
- DSP-Lab: no Test Build 6 measurements yet (s8); NEW-046 documented, not corrected; PF-013 reverb throws deferred.
- D3 covers the 22 effects WP7 names; GRAIN, ROTARY and TREMOLO (not in WP7's list) move as before. Per control, what is left
  unchanged and why: the FX capability matrix (delay lengths, vintage character, rates, choices, time constants, the effects' own
  30 ms smoothing).
- A TABLE preset is heard after LOAD (one undo step; the page plays it), not auditioned in the browser; FX presets audition in place.
- Environment-sensitive findings: NEW-049 (the WORKBENCH wait: CP3 once, the ASan GUI run once), NEW-050 (the TB7 DETACH placement
  check once); app.processor's 2 ms check under ASan only (s10). NEW-051 (a JUCE assertion in the Debug GUI run) to investigate.
- Owner confirmations outstanding: NEW-047, NEW-048 and every Test Build 6 change (s14).

## 14. Owner testing checklist (incremental: only what is new, changed or directly affected)
`BETA_3_1_TB6_OWNER_CHECKLIST.md`.

## 15. The packaging run (owner-authorised, 14 Dec 2026)
Run 49187500847, `integration/beta-3.1-test-6` (`4385002` = `c14cdb8` + label `1.01.0-beta.3.1-test.6`): its macOS engine tests failed only on NEW-052 (the WP7
legacy hashes were written on Linux x86-64 / GCC; 65 / 67 differ on the Mac) and nothing was packaged. Replacement run 49193381669
(`integration/beta-3.1-test-6r`, `b1138c5` = `c14cdb8` + the NEW-052 test correction, + label): **macOS passed every mandatory gate**
(engine 17 / 17, profile 13 / 13, DMG VALID, native ui2_test 1359 / 1359) - the Mac DMG is the owner-testing build. Native results,
downloads and fallbacks: `BETA_3_1_TEST_BUILD_6.md`.
