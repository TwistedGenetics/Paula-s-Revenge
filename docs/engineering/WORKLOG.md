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
