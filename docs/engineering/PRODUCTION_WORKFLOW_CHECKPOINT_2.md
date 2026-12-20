# Paula's Revenge - Production Workflow Programme, Checkpoint 2

20 Dec 2026. Continues Checkpoint 1 under ChatGPT's PW Checkpoint 1 review (provisionally accepted; saved verbatim as
`docs/tasks/PW_CP1_INDEPENDENT_REVIEW.md`). Owner: Jamie. Implementer: Claude (does not accept its own work). **Linux results only:
nothing here is native validation; no GitHub Actions build was started; nothing merged to main.**

## Summary
- **Item 1** (PG-028): the device modulation section now adapts as D1 asks (knobs 10-16 units, never larger than the effect's; graph
  over / beside the knobs; one row + MORE... on a short page; nothing cut off). The review's layout validation - every built-in effect
  x every modulation tab x 5 sizes, opened as the owner opens it - passes, and **found a real limit**: on the instrument FX page at
  1024-2056 there is no room for an effect's knobs and a modulator's controls together. **Proposal B** (the section on the whole page
  while a modulator is shown) needs the owner's decision (s7, screenshots).
- **Item 55** (NEW-056): measured - the display leads the sound by the whole compensated latency **and by one tick** even with no
  latency; a sample instrument's keys skip track inserts and track alignment. VDC architecture proposed for review; no engine change.
- **Item 17** (PB-011): every point of the review's verification list is tested; an engine test replaces samples while they play,
  **ASan / UBSan clean, planted use-after-free reported**.
- **Item 38** (PB-010 reopened): the INSTRUMENTS list keeps the keyboard; **item 18** (PG-032): the focus line no longer crosses an
  open choice list. Both reproduced first, planted controls fail.
- Registers: the 50 proposed IDs registered (PB-011..015, PF-029..057, PG-028..043) after a conflict check, NEW-056 updated.
- Linux: **ui2_test 1753 / 1753**, ctest **41 / 41** (heritage 152 / 152), item 1 validation 5 / 5, ASan / UBSan item 17 + reliability 0 reports.

## 1. Branch and commit
`pw/programme` (base `495575e`, Mac feedback R3's code). Code: `5b14924`; this document and the registers: the `[skip ci]` commit
after it. Pushes to `pw/**` start no build (build.yml: main, integration/**, release/**). TASK.md (the Windows task) untouched.

## 2. PDF items - state (implemented / Linux-tested / independently verified / owner-accepted)
None is independently verified or owner-accepted yet except where marked. "Linux-tested" = automated tests on Linux only.

| Item | ID | Implemented | Linux-tested | Review | Owner |
|---|---|---|---|---|---|
| 1 | PG-028 | knobs (CP1) + modulation section (CP2); proposal B open | yes (TB11, PW1 validation) | pending | **POC approved 20 Dec** (knobs); B pending |
| 2 | NEW-055 | yes | yes | provisionally accepted (CP1 review) | pending |
| 3 | PG-024 ext. | yes | yes | provisionally accepted | pending |
| 4 | PG-029 | yes | yes | provisionally accepted | pending |
| 17 | PB-011 | yes | yes + ASan / UBSan | provisionally accepted (CP1) | rule approved 20 Dec; result pending |
| 18 | PG-032 | yes | yes | pending | pending |
| 26 | PG-035 | yes | compiled; no automated check (window title) | pending | rule approved 20 Dec |
| 31 + 52 | PG-037 | yes | yes | pending | pending |
| 38 | PB-010 | INSTRUMENTS list part | yes | pending | pending |
| 55 | NEW-056 | measurement only | yes (measurement) | architecture review pending | - |

## 3. Outstanding PDF items
Audit done, not implemented: 5, 8, 10, 12, 13, 14, 15, 20, 29, 32, 36, 40, 42, 44, 48. Not started: 6, 7, 9, 11, 16 + 50, 21, 23 + 49,
24, 25, 27, 28, 30, 33, 35, 37, 39, 41, 45, 46, 47, 51, 53, 56, 57. Concepts received: 22 + 54 (D), 34 (E), 43 (C). In progress: 1, 38,
55. Item 19 is blank in the PDF and stays blank. Every item keeps its row in PRODUCTION_WORKFLOW_REGISTER.md.

## 4. Progress by work package
- **PW01 audio timing**: item 55 measured; proposal for review (`PW_ITEM55_TIMING_ARCHITECTURE.md`).
- **PW02 POLAR interface**: 1 (in progress, decision B), 3, 4, 18, 26 implemented; 25, 37, 44, 51, 53, 56 not started.
- **PW03 instrument workflow**: 17 (with sanitizers), 31 + 52 implemented; 22 + 54, 28, 30, 41, 57 not started.
- **PW04 FX / EQ**: 2 implemented; 5, 12, 14, 15, 35, 36, 40 audited / not started.
- **PW05 mixer and subgroups**: architecture (s8); 10, 11, 13, 29, 39 not started in code.
- **PW06 editing and keyboard**: 38 (INSTRUMENTS list) implemented; the rest of the focus audit, 20, 21, 24, 27, 23 + 49, 48 to do.
- **PW07 arrangement**: 9, 16 + 50, 42, 43 - architecture for 9 and 43 (s8).
- **PW08 bounce**: architecture (s8).  **PW09 modulation**: mod-to-mod architecture (s8); 32, 33 to do.
- **PW10 Drum Lab**: isolated prototype plan (s8).  **PW11 storage / notes**: architecture (s8).  **PW12 feedback tool**: not started.

## 5. Screenshots (POLAR, gui_audit, Linux)
- Item 1, knobs (CP1, approved): `docs/design/production-workflow/PW02_polar_interface/poc/item01/` and the contact sheet.
- Item 1, modulation section **now vs proposal B**: `.../poc/item01_modulation/item01_modulation_now_vs_proposalB.png`
  (FILTER + LFO 1 at 1440 x 940; COMPRESSOR + LFO 1 at 2056 x 1224) and the full windows `after_item01mod_*` / `after_item01expand_*`
  for FILTER, COMPRESSOR and VAST at 1440 x 940 and 2056 x 1224.
- Items 2, 3, 4, 31: CP1's (unchanged). Items 18 and 38 are focus behaviour, checked by ui2_test (no visual change but the line).

## 6. Automated results (Linux; Xvfb + openbox; nothing else compiling for the timing suites)
- **ui2_test (full): 1753 / 1753 PASSED** (`evidence/pw_2026-12-20/ui2_test_linux_full_cp2.txt`), including PW (62 checks), PW1 item 1
  validation (5 / 5), TB11 (13 / 13), macFeedback.
- **ctest: 41 / 41** with the CP2 engine test (`ctest_linux_full_cp2.txt`; and before it, `ctest_linux_full.txt`).
  Heritage 152 / 152 renders unchanged (heritage.baseline).
- **ASan + UBSan** (GCC 13, Debug -O1, UBSan not recoverable): `PRV_ONLY=samplereplace` (18 replacements while playing: 6 cases x 3
  models) and `PRV_ONLY=reliability`: **0 reports, 0 failed checks**. Planted control `PRV_PLANT_SAMPLEREPLACE=uaf`: **AddressSanitizer
  heap-use-after-free** reported (`sanitizers_item17.txt`). (clang's sanitizer runtime is not installed here; GCC's was used.)
- Planted controls this checkpoint: item 18 and 38 (13 failures with the old code), item 17 whole-instrument swap (2), the
  use-after-free above.
- Failures met and corrected while building the item 1 validation (recorded, not hidden): knobs drawn outside the section on narrow /
  short pages (old behaviour: clipped), a relayout that left the previous knob positions, graph-height limits; all fixed in the app.
- Not run: TSan (no new thread; the item 17 swap is under the existing lock), native macOS / Windows, DSP-Lab.

## 7. Item 1 - the finding and the decision it needs
Validation (`ui2_fxLayoutValidation_cp2.txt`), 150 modulated layouts per size:

| Window | effect dial (units) | modulation dial | one row + MORE... | no room (line + MORE..., or header only) |
|---|---|---|---|---|
| 1024 x 700 | 10 - 22 | 10 - 12 | 20 | 126 |
| 1440 x 940 | 9.6 - 26 | 10 - 12 | 20 | 126 |
| 1728 x 1117 | 9.9 - 26 | 10 - 12 | 20 | 126 |
| 2056 x 1224 | 8.5 - 26 | 12 | 0 | 150 |
| 2560 x 1440 | 10 - 26 | 10 - 16 | 12 | 90 |

The instrument FX page leaves the effect about 92 units of height (276 px at 1440 x 940) under its TRACK row and above the spectrum,
macros and signal path. One row of effect knobs (~32 units), the section's header (18) and one row of its knobs (31) already fill it;
an LFO has 7 knobs and 6 keys. Before CP2 these controls were laid out off the section and clipped (partly or wholly invisible); now
nothing is cut: a short section shows one row and MORE... (the MODULATION page), or a line saying so. That is honest but not what item
1 asks for. **Proposal B** (POC, shots-only flag): while a modulator is shown, the section takes the page (the effect's knobs step
aside; folding the section brings them back). Screenshots: s5. Options for the owner: **B** (recommended), **C** a taller FX page (the
spectrum strip hidden on effect pages), or **A** keep the one-row + MORE... behaviour.

## 8. Architecture proposals for independent review
- `PW_ITEM55_TIMING_ARCHITECTURE.md` - measurements, VDC ring, STUDIO / PERFORMANCE / DIAGNOSTIC, calibration; three decisions.
- `PW_ARCHITECTURE_PROPOSALS_CP2.md` - the identity rule (no saved number ever renumbered), subgroups (sparse slot range), inserts 4-8
  (a second sparse range; `kInserts` unchanged), mod-to-mod (one-block delay vs ordered), track reorder (display order recommended),
  bounce / resample, archives and notes, Drum Lab model first, instrument activity counters, reused-block marks; four questions.
- Carried from CP1: s12-s14 (subgroups, storage, Drum Lab).

## 9. Remaining technical risks
1. Slot identities (items 10, 13, 15, 9): any renumbering breaks automation and modulation in saved songs - mitigated by the
   identity rule and a reference census test (proposed).
2. Item 55: VDC must never touch audio, export or bounce (F4); F3 (keys vs track inserts) changes what keys sound like if "fixed".
3. Item 1: the FX page's height is the constraint; any choice (B / C) is a layout change the owner must approve.
4. Linux-only evidence: native layouts differ (NEW-043 margins); the item 1 validation's numbers must be re-read natively.
5. PB-010's wider audit (menus, editors, plug-in windows) is not finished; regressions there would reopen it again.

## 10. Proposed scope of the next consolidated testing build (needs owner approval; no build started)
Mac first (Windows when every Windows gate passes): items 2, 3, 4, 17, 18, 26, 31 + 52, 38 (INSTRUMENTS list), 1 (knobs as approved,
plus the modulation section per the owner's B / C / A choice), with an incremental owner checklist (What's New, expected result per
test). Candidate prepared for independent engineering review **before** any packaging run; the current macOS release and fallback
builds stay available.
