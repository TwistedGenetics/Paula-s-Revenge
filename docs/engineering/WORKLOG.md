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
