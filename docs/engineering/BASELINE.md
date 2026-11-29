# G0: baseline

| | |
|---|---|
| Audit snapshot | `e9348ec2723df1138a1425829bb9d2944d6b3e27` ("Skins: MUTATOR and POLAR") |
| Branch start | the same commit: no drift between the audited source and the source changed here |
| Branch | `engineering-audit` (no releases from it; merged to `main` in reviewed batches) |
| Build | CMake 3.28, Ninja, GCC 13.3, x86_64 Linux, `CMAKE_BUILD_TYPE=Release`, JUCE 8.0.4 |
| CI | GitHub Actions: macOS universal + Windows x64 (MSVC), both run the engine suite |

## The existing suite at the snapshot

`prv_engine_test` (Tests/EngineTest.cpp, 8155 lines, 1086 `CHECK`s), Release build:

- Result: **ALL PASSED**, exit 0, wall time 291 s on this machine (2 cores).
- Log: [evidence/baseline_engine_test.log](evidence/baseline_engine_test.log) (541 lines).
- Known defects in the suite at the snapshot (fixed in G1): two always-true assertions (PR-QA-004, NEW-002),
  analysis exports that ignore write failures (PR-QA-005), no CTest registration (PR-QA-006).

## Fixtures

The suite builds its songs in code (`makeSong()` and friends), so they are deterministic and need no files. The DSP
lab (DSP_LAB.md) adds generated signals with fixed seeds; it uses no third-party audio, and none of the user's own
samples.

## Baseline measurements

The DSP lab's first run at the snapshot's DSP is recorded in `evidence/lab_baseline/` (see DSP_LAB.md). Every later
DSP change is compared with it.
