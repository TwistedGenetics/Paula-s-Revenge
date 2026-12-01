# Engineering audit: working documents

Everything here supports the **Paula's Revenge Master Engineering Audit** (revision 1.0, 29 Nov 2026, 121 items).
It is written so that a reviewer who has only the repository can check each claim against the diff and the
recorded results.

| File | What it is |
|---|---|
| [ISSUE_REGISTER.md](ISSUE_REGISTER.md) | All 121 audit IDs (plus new findings): verified location, disposition, evidence, plan, gate, status. Generated. |
| [register_data.py](register_data.py) | The register's source of truth. `python3 docs/engineering/register_data.py` regenerates the .md and `issues.json`. |
| [issues.json](issues.json) | The same register, machine-readable. |
| [STATUS_REGISTER.md](STATUS_REGISTER.md) | Every item in one of six classes: corrected, outstanding, further investigation, needs DSP-Lab, character to preserve, not applicable. Generated. |
| [HEADLESS_TESTING.md](HEADLESS_TESTING.md) | The headless programs and code interfaces: render commands, parameters, presets, MIDI events, rates, blocks, formats. |
| [DSPLAB_M3_PROPOSAL.md](DSPLAB_M3_PROPOSAL.md) | Proposal (not implemented) for DSP-Lab M3: a file contract and a `prv_render` program. |
| [BASELINE.md](BASELINE.md) | G0: snapshot, toolchain, the existing suite's baseline result. |
| [DSP_LAB.md](DSP_LAB.md) | The independent DSP laboratory: design, signals, analysis method, calibration, how to run. |
| [WORKLOG.md](WORKLOG.md) | Every change in order: issue IDs, commit, test command, before/after numbers. |
| [evidence/](evidence/) | Raw logs and result files the register and worklog cite. |

## Method

1. **Validate before fixing.** Every ID was checked against the source at the audit snapshot (`e9348ec`, which is
   where the `engineering-audit` branch starts). Line numbers in the register are the current ones.
2. **Measure before changing DSP.** Items marked CONFIRMED-MEASURE are code patterns whose audible effect is unknown.
   None of them is changed until the lab has a baseline number for it, and several are intentional character
   (Paula, S950, Amiga, Akaizer, the FM-1's embedded maths) that stays the default.
3. **Gates, in order:** G1 test integrity → G2 real-time safety and parsing → G3 timing and latency → G4 DSP →
   G5 performance (release-build profiles only) → G6 compatibility → G7 release.
4. **Evidence for every fix:** a regression test that fails before and passes after (or a mutation proof for test
   fixes), the command that runs it, and the raw numbers in `evidence/`.
5. **Compatibility:** songs, presets and parameter ids are never changed incompatibly; anything that changes the
   sound of an existing song is either bit-identical at 48 kHz or behind an option defaulting to the old behaviour.
6. **Upstream code** (`third_party/choppage`, `third_party/crafty`): fixed in their own repositories first (Crafty:
   the FM-1 firmware first, per that project's rules), then synced here.

## Running the checks

```sh
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --target prv_engine_test prv_dsp_lab
ctest --test-dir build -L quick --output-on-failure     # a few minutes
ctest --test-dir build -L engine --output-on-failure    # the whole engine suite (~5 min)
ctest --test-dir build -L lab --output-on-failure       # the DSP lab's checks
```

## Engineering integration and DSP validation (1 December 2026)

| Document | Contents |
|---|---|
| [ENGINEERING_STATUS.md](ENGINEERING_STATUS.md) | Baseline, branches (Phase G), progress by phase, interface status, next work |
| [INSTRUMENT_INTEGRATION_REPORT.md](INSTRUMENT_INTEGRATION_REPORT.md) | CRAFTY 0.25, CHOPPAGE 0.17.5, HELIX 0.5.5: integration evidence and validation |
| [DSP_VALIDATION_REPORT.md](DSP_VALIDATION_REPORT.md) | DSP-Lab use, measurements with full metadata, what is not yet measured |
| [REGRESSION_TEST_REPORT.md](REGRESSION_TEST_REPORT.md) | Suites, sanitiser runs, A/B against the previous versions, Phase E |
| [ENGINEERING_ISSUE_REGISTER.md](ENGINEERING_ISSUE_REGISTER.md) | All 138 findings in the instruction's classification / status scheme (generated) |
| [RELEASE_ACCEPTANCE_REPORT.md](RELEASE_ACCEPTANCE_REPORT.md) | Gates 1-6: not accepted; what each gate still needs |
| [source/](source/) | The Master Engineering Audit rev 1.0 as received |
