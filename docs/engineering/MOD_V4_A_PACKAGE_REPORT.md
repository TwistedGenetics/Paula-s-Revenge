# Modulation V4 — package A (engine and persistence): package report

Date: 23 Dec 2026 · Branch `pw/mod-v4` (code `306684f`) · Plan: `MODULATION_V4_PLAN.md` rev 2 · Authorised by the owner on 23 Dec 2026
(`docs/tasks/PW4_AUTH_MOD_V4_CONTINUATION_2026-12-23.md`). Results are from Linux only. Nothing has run natively, and no packaging run
was started: the owner said no intermediate modulation build.

## 1. What was implemented

| Part | Commit | What |
|---|---|---|
| A1 | `c986dd5` | One engine class (`ModEngineT<N>`) for the pool (32) and the banks (576 slots). The pool's goldens (`927cdce`) were written before the change and are still equal |
| A2 | `c34b87d` | `ModBank` (LFO 1-5 and ENV 1-4, 8 routes each), stored sparsely in `Instrument` and `MixerSettings` |
| A3 | `4bc9798` | IBNK / MBNK REQUIRED v43 chunks, written only when used (COMPAT-028) |
| A4.1-4 | `48cc089` `e245d51` `a572973` `56f00db` | Destinations: instrument VOL / OUT / PAN (M-11), a track's PAN, a built-in synth's controls. PURGE keeps the bank routes right |
| A4.5 | `173d8d2` | Destinations: EQ points (tracks, groups, returns, master, instruments; FREQ / GAIN / Q glide across each block) and a return's VOLUME / BALANCE and the master's VOLUME. Also a defect fix: the banks' routes now move when tracks are reordered |
| A4.6 | `b432e08` | On a plug-in parameter, the pool's and a bank's offsets add. The pool on its own keeps its old rule (its last route wins) |
| A4.7 | `c19c2cc` | REPLACE - KEEP SETTINGS clears the bank routes on the old source's own controls and says so in its message |
| A4.8 | `76ba83f` | Automation is the base for a synth control that modulation moves. When modulation lets go, the control returns to the automation's value |
| A4.9 | `306684f` | A defect in A4.3 found by the new test (s3). Also: the built-ins' control lists are frozen |

Merges of `pw/programme` (PW.5): `bc0361b` and `5d6a803`. The PW.5 OUT glide and the M-11 OUT modulation now run together.

## 2. Tests (Linux x86-64 GCC, idle, code `306684f`)

| Suite | Result |
|---|---|
| ctest | **42 / 42** (1349 s), heritage **152 / 152 unchanged** (largest difference 0) |
| ui2_test | **1951 / 1951** |
| file tests | ALL PASSED. COMPAT-028 round-trips the new destinations |
| modgolden | equal: the legacy pool renders are bit-identical to those written before A1 |
| modbank | 1-13, 0 failed (see below) |

What the modbank tests compare:
- **The sound against the same setting made by hand:**
  - an EQ point moved +9 dB vs the point set to +9 dB: track 0, instrument 8.9e-8, master 0;
  - a return's VOLUME -1 vs the return muted: 0;
  - BALANCE +1: the left channel gone, the right unchanged;
  - master VOLUME -0.5: x0.5000;
  - SUB's SHAPE moved +0.5 vs SHAPE 50% set by hand: 2.6e-4.
- **Glide vs step:** an EQ point moving 0 → +18 dB within one block. The largest second difference is 0.0010 when gliding and 0.0068 when stepped. With nothing moving, the gliding path is bit-identical to the old one.
- **Off and bypassed:** a switched-off EQ point that is modulated, or a route on BYPASS, sounds bit-identical to no route.
- **Edits:** reorder, purge and replace move or clear routes exactly as described in s1.

Evidence is in `docs/engineering/evidence/modv4_a_2026-12-23/` (ctest log, ui2_test log, the modbank / modgolden / modlinks output, file tests).

## 3. Defects found and corrected in this package

- **A4.3 (my own earlier part):**
  - A built-in synth's `parameterBase` returned the setting's *value* (for example GLIDE 80 ms, which then clamped to 1). `setParameter` takes the control's 0..1 *position*. As a result, modulating most built-in controls would have jumped them to an end of their range.
  - Corrected in A4.9:
    - the base is now the position;
    - choices (modes and switches) are never moved;
    - REESE / RAVE / ROM / MORPH / PAD, which had no base at all, can now be modulated.
  - Test 13 freezes the 13 synths' control lists (`Tests/data/builtin_param_names.txt`). Any change to that file is a compatibility decision. The test also checks the bases of 609 controls.
- **Track reorder:** reordering tracks did not move the banks' routes, or their sources' TRACK / NOTES FROM. Corrected in A4.5 and tested in modbank 9.

## 4. Decisions made in the package (engineering, within the approved plan)

- **Bank-only destinations:**
  - The new destinations (EQ, return and master strips) are accepted in bank routes only.
  - The pool's record never held them. Banks are REQUIRED chunks, so an earlier build refuses such a song rather than playing it wrong.
- **Control scales and limits:**
  - EQ controls are 0..1 positions: FREQ on a log scale from 20 Hz to 20 kHz, GAIN over ±18 dB, Q on a log scale from 0.1 to 10.
  - A point set past ±18 dB (an older song) keeps its own range.
  - Modulation never adds an EQ point or switches one on.
- **Timing:**
  - An instrument's EQ follows modulation one block later than the mixer's EQs: the player reads what the mixer calculated, as M-11 already does.
- **Plug-in parameters:**
  - On one plug-in parameter, the banks' offsets add to the pool's *last* route there (the one heard).
  - The pool alone is unchanged, as the legacy rule requires.

## 5. Outstanding

- **Hosted parameters by ID:** in C, as planned.
- **The mapping interface for the new destinations:** names, right-click and the dock are in B.
- **MOD-V4 B, C, D:** next, without stopping. D includes the DSP-Lab package, the CPU / memory test at 63 x 9 sources, and one Mac candidate on the owner's build authorisation.
- **Unchanged and carried over:** the PW.5 questions for the owner (`PW5_CORRECTION_PACKAGE_REPORT.md` s3) and NEW-065.

## 6. Build readiness

Package A is not built on its own: the owner chose one consolidated candidate after D. Nothing from A needs a native run before B. This report is for ChatGPT's review of architecture, DSP correctness and compatibility. The review does not stop work on B.
