# Engineering worklog

Newest last. Each entry: the issue IDs, what changed, how to check it, the numbers before and after. Commit hashes
are those on the `engineering-audit` branch.

## 1. G0 + G1: register, baseline, test integrity

**IDs:** PR-QA-004, NEW-002, PR-QA-005, PR-QA-006 (fixed); all 121 IDs given a disposition.

- **Register:** `register_data.py` → `ISSUE_REGISTER.md`, `issues.json`. 121 audit IDs (AUD 34, DSP 55, SW 7, QA 7,
  PERF 18) plus 2 new findings. Dispositions at this point: CONFIRMED 54, CONFIRMED-MEASURE 49, PARTIAL 5,
  NOT-REPRODUCED 3, NEEDS-RUNTIME 3, BY-DESIGN 9.
- **PR-QA-004 / NEW-002** (`Tests/EngineTest.cpp:4320`, `:7559`): `CHECK (x || true)` replaced by the real
  expectation. Probed values first (`NEBULA`, `isFlat() == false`), then a mutation run with wrong expectations:
  both checks FAIL ([evidence/qa004_mutation.txt](evidence/qa004_mutation.txt)). Scan for other tautologies: none.
- **PR-QA-005**: the analysis modes (`PRV_ONLY=renderwav|chain|alias`) go through `exportDir()` / `writeF32()`;
  failures print `FAIL` and exit 1. Unset → 1, missing → 1, unwritable → 1, good → 0
  ([evidence/qa005_qa006.txt](evidence/qa005_qa006.txt)).
- **PR-QA-006**: CTest registration (`engine.all`; `engine.helix|tg101|ring|studio` under label `quick`); CI runs
  ctest with JUnit output and uploads it. Mutation proof: `ctest -R engine.studio` → Failed with a wrong expectation,
  Passed when restored.
- **Check:** `ctest --test-dir build -L engine --output-on-failure` → all pass.
- **Compatibility:** test code and CI only; no product code changed.

## 2. The DSP laboratory and its baseline

**IDs:** PR-QA-001 (method), PR-QA-002 (in part: percentiles, allocations), PR-QA-003 (first matrix); measurements for
AUD-010, AUD-012, AUD-032, DSP-001, DSP-026, DSP-047, NEW-001; new finding NEW-003.

- `Tests/DspLab.cpp` → `prv_dsp_lab` (7 modes); `tools/dsplab/dsplab.py` (calibrate / analyze / compare). Design and
  conventions: [DSP_LAB.md](DSP_LAB.md).
- Calibration: 13/13 ([evidence/lab_calibration.txt](evidence/lab_calibration.txt)). One of my own expectations was
  wrong and the calibration caught it: a naive saw is only ~18 dB cleaner at 384 kHz than at 48 kHz, so higher rates
  are not an alias-free reference (exactly PR-QA-001); the check now tests the theory (6 dB per doubling) and every
  alias estimate carries its convergence.
- Baseline at the snapshot's DSP: [evidence/lab_baseline/REPORT.md](evidence/lab_baseline/REPORT.md) (+ JSON).
  Findings summarised in DSP_LAB.md.
- CTest: `lab.smoke`, `lab.calibrate` (label `lab`).
- **Compatibility:** new test target and tools only; no product code changed.

## 3. G2, part 1: event queues, NaN/Inf containment, allocation-free update(), song files, autosave

**IDs fixed:** PR-AUD-004, -005, -006, -007, -010, -015, -029, -030, -031; NEW-001, NEW-003; PR-SW-001, -002, -003, -004.

| change | where | evidence |
|---|---|---|
| Fixed-capacity event queue: stable insertion sort, release priority when full | `Source/engine/EventQueue.h`; 12 synths | lab rt: steady allocations 1500 → 0 (RAVE 2248 → 0); lab events: 9 synths stuck after 1500 events → 0 |
| Fixed key stack | `NoteStack` in EventQueue.h; Acid, Sub, Reese, Tg101 | engine `audit` unit checks |
| Drums: time-ordered queue, panic at its offset | DrumSynth.h/.cpp | engine `audit`: panic window silent, hits around it sound; backwards-queued hits identical |
| Compile-time tables (no first-use statics on the audio thread) | ChordTable.h (ROM/RAVE/MORPH), Grain scales, OsFilter taps | lab first-block allocations MORPH/ROM 62 → 0, RAVE 90 → 0 |
| update() without allocation | `BuiltinStateCache` (BuiltinSynths.h) in all 12 synths | lab rt: allocations on a settings change 6-9 → 0 |
| NaN/Inf containment | `Numeric.h`; MixerEngine::runInserts; PluginSynthImpl::render; processBlock (audio + CV) | engine `audit`: all 25 effects, NaN then Inf: output finite, still sounding |
| Song files | SongFile.cpp: bounded unpacking + magic first; lengths bounded by remaining bytes; finite CV/ROM floats | `prv_file_test` (new): **7 failures against the snapshot's SongFile.cpp, 0 now** ([before](evidence/file_test_before.txt), [after](evidence/file_test_after.txt)) |
| Autosave | `AutosaveFile.h` writeAutosave, used by Autosave.h | `prv_file_test` autosave cases |

**Compatibility.** All 150 spectra renders (10 synths x 3 notes x 5 rates, L+R) are **byte-identical** to the
baseline, and every block-size comparison still matches: the queue preserves the old order exactly. Song files:
nothing written changes; damaged files load where they loaded before, with bounded memory; a cut-short sample now ends
where the file ends instead of being zero-padded to its claimed length.

**CPU.** A/B against the snapshot (same harness built on both): no measurable change; 10 interleaved runs, median
ratios 0.92-1.06 ([evidence/ab_timing_g2.txt](evidence/ab_timing_g2.txt)). A first 4-run table suggested PAD/MORPH/ROM
were 14-26% slower; that did not survive 10 interleaved runs on this shared VM (+/-15% noise).

**A mistake caught by the tests.** My first PR-SW-002 fix evaluated "bytes remaining" and "read the length" as two
arguments of one call, so the order was unspecified (GCC evaluated the remaining-bytes first): it read 2 samples past a
cut-short file. The file test caught it; the length is now read first, on its own line.

**New gates.** ctest `engine.audit` (label quick), `files.robustness` (labels quick, engine), `lab.gate` (labels lab,
quick: fails if any synth or effect allocates in steady state or on a settings change, if any synth leaves notes
sounding after dense MIDI, if block sizes change the output, or if a new effect's dry path disagrees with its reported
latency). `ctest --test-dir build`: 10/10 pass ([evidence/ctest_g2.txt](evidence/ctest_g2.txt)). The app target builds.
