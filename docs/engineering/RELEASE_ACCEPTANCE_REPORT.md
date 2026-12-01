# Release acceptance report: 1 December 2026

**Status: NOT ACCEPTED.** No release is proposed. `engineering-audit` is not merged into `main`.

| Gate | Criterion | State | Evidence / what is missing |
|---|---|---|---|
| 1. Source integration | Upstream changes correctly integrated; Paula's modifications preserved; no unintended UI change; commits documented | **Evidence complete for CRAFTY, CHOPPAGE and HELIX** (file-identical; three-way merge reproduced byte for byte; no GUI file changed on `engineering-audit` by this work) | INSTRUMENT_INTEGRATION_REPORT §1–2; `verify_instruments.txt` |
| 2. Build validation | Targets compile; CI recorded; AU / VST3 validated where applicable; warnings investigated | **Partial.** Linux Release / ASan / TSan builds compile. CI is green at `556f392` (macOS universal and Windows x64; the new instrument tests pass on both). AU / VST3: not validated (no macOS). Warnings: not reviewed in this session. | REGRESSION_TEST_REPORT |
| 3. Functional regression | Existing functionality preserved; projects / presets compatible; recent features work; instrument tests complete | **Partial.** Full suite 11 / 11 at `cea30e2`; instrument tests 24 / 24; CHOPPAGE states cross-load; CRAFTY presets bit-identical. Phase E only partly tested. | REGRESSION_TEST_REPORT §1–3 |
| 4. DSP validation | DSP-Lab tests run; results recorded; regressions investigated; thresholds justified; unsupported claims identified | **Partial.** DSP-Lab used for CRAFTY's rate invariance (pass). The CHOPPAGE difference is explained by the intended change, but attributing it to slice ends is unverified. Aliasing, THD, noise and frequency response are not re-measured. | DSP_VALIDATION_REPORT |
| 5. Independent review | Package given to ChatGPT | **Not started** | ENGINEERING_STATUS §5 |
| 6. Product approval | Owner | **Not requested** | |

**Known limitations:**
- Every test ran on Linux x86_64 only, apart from CI. The macOS / Windows suite runs in CI on push.
- DSP-Lab ran outside its reference environment: Python 3.13.18, wheel hashes not checked.
- Timings come from a shared 2-core VM and are comparative only.
