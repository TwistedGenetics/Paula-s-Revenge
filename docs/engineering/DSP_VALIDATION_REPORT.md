# DSP validation report (Phase F, Gate 4) — interim, 1 December 2026

## 1. Which measurement framework, and why

| Framework | What it is | State | Used here for |
|---|---|---|---|
| **DSP-Lab** (TwistedGenetics/DSP-Lab) | The central, independent analysis lab: Python, NumPy / SciPy | `main` `0195b44`, v0.2.0 (M1 core: *provisionally accepted, pending final M1 review and owner approval*). M1 validates the lab's own analysers only and has no product adapters yet. | Independent analysis of Paula renders (§3) |
| Paula's lab (`Tests/DspLab.cpp` + `tools/dsplab/dsplab.py`) | The production DSP run headless (render harness) plus a separate NumPy analysis with its own calibration | Built during the audit (`engineering-audit`); calibrated: `lab.calibrate` and `lab.gate` pass | The audit's baseline (`evidence/lab_baseline/`, `g4_*`), unchanged |
| `prv_instrument_test` (this work) | Behavioural checks in C++: bit-exactness, timing, real-time rules | New | Instrument integration (INSTRUMENT_INTEGRATION_REPORT) |

Notes:
- **No competing framework was created.** Paula's lab predates DSP-Lab's M1. [DSPLAB_M3_PROPOSAL.md](DSPLAB_M3_PROPOSAL.md)
  is the plan to move its measurements into DSP-Lab when DSP-Lab has product adapters (M3).
- **DSP-Lab was not modified** (another session owns it). It was used from a separate copy of `main`.

## 2. DSP-Lab environment used (and how it differs from the reference)

| Item | Value |
|---|---|
| DSP-Lab | 0.2.0, commit `0195b443905586cc323fb379f30aa9e3769931aa` (`main`, clean tree) |
| Python | CPython 3.13.18. Reference: 3.13.17, so DSP-Lab reports this as **not a reference environment** |
| Dependencies | NumPy 2.5.3 and SciPy 1.18.1: the same versions as its `runtime.lock.txt` |
| OS / CPU | Ubuntu 24.04.5 LTS, Linux 6.18.44, x86_64 (cloud VM, 2 cores) |
| Lab self-test | `dsp-lab validate-lab`: **65 / 65 PASS** (`dsplab_validate-lab.json`) |

**Deviation from the reference install:** DSP-Lab's `bootstrap.sh` installs from SHA-256-hashed wheels, but PyPI could not
be resolved from this environment. It was installed into a venv over the system's NumPy / SciPy, without hash
verification. The versions match the lock; the wheel hashes were **not checked**. Results are therefore valid as
measurements but are not reference-environment evidence.

## 3. Measurements made in this work

### M-1: CRAFTY pitch and level independent of the host rate (Phase A: rates, host rate changes)

| Field | Value |
|---|---|
| Product | Paula's Revenge, branch `engineering-audit`: `cea30e2` plus this work's uncommitted test target, then commit `c1e0844`. CRAFTY 0.25 (`ab4ef0b`), built in. |
| Build | GCC 13.3.0, CMake 3.28.3, Ninja, Release, JUCE 8.0.4 |
| Stimulus | Factory preset 0, MIDI note 69, velocity 100, held 1.5 s. Rendered by `prv_instrument_test renders` at 44.1, 48, 88.2 and 96 kHz, block size 512. The analysed segment is 0.4–1.4 s (steady state), mono, as float32 WAV. |
| Method | DSP-Lab `analyse --fundamental 440 --expect-frequency 440 --tolerance-cents 0.1 --expect-rate R --metrics integrity,levels,frequency` (`frequency.weighted-vp-sine-fit` r1, Hann LS weights) |
| Expected | The same frequency and amplitude at every rate. CRAFTY runs at 44.1 kHz internally, so the host rate must not change pitch. |
| Threshold | ±0.1 cent of 440 Hz. Pitch JND is about 5 cents and the measurement resolves far better. |
| Measured | 440.000200 Hz at all four rates (spread 9e−9 Hz). Dominant amplitude 0.266777 FS at all four (spread 6e−8). |
| Status | **PASS** (4 / 4). It agrees with `prv_instrument_test` C4 (440.0002 Hz, ≤ 0.01 dB), which uses a different method (Goertzel). |
| Raw data | `evidence/integration_2026-12-01/dsplab_crafty_rates/`: the four WAVs (SHA256SUMS) and DSP-Lab's JSON and text reports |

**Note on absolute tuning.** The 0.0008-cent offset from 440 Hz is CRAFTY's own (FM-1) tuning. It is the same at every
rate, so it is not a converter effect.

### M-2: CRAFTY 0.21 against 0.25, bit for bit (Phase A: compare with the previous integrated version)

All 64 factory presets (3-note chord, 1 s + 0.5 s release, 48 kHz) are **bit-identical** in the two versions.

So every spectral, aliasing, THD and noise property of the factory presets in Paula is unchanged by the upgrade, and the
audit's lab baseline for CRAFTY still describes 0.25. The method is `tools/ab_instruments.py`.

### M-3: CHOPPAGE 0.17.2 against 0.17.5 (Phase B)

| Field | Value |
|---|---|
| Stimulus | The demo break under HOLD for 200 blocks, then 16 slice notes, 48 kHz, block size 512 |
| Measured | 110 of 266 240 samples differ; at most 3.7e−4 (−68.6 dBFS); RMS of the difference 1.8e−6 against the signal's 0.307 |
| Interpretation | Expected from `16ec3b0` ("a slice reads only its own samples", PR-DSP-042): the difference is at slice ends |
| Status | **Explained by the intended change.** A sample-level attribution to slice boundaries was not made, so that part is **unverified**. |

## 4. Mandatory DSP items not measured in this work

| Item | Status | Why / next step |
|---|---|---|
| CRAFTY aliasing across the usable pitch range | Not re-measured | Paula's lab baseline already has it (`g4_oscillators_before_after.txt`), and the factory presets are bit-identical (M-2). A DSP-Lab alias measurement needs DSP-Lab's alias analyser (M2 / M3 scope). |
| Resampler passband / stopband in Paula | Upstream's `src_test` figures are used (INSTRUMENT_INTEGRATION_REPORT §3) | Paula's converter is the Hermite reference until PR-DSP-026 (held) is decided. An independent DSP-Lab measurement of Paula's Hermite path: next. |
| FFT spectra, frequency response, THD / THD+N, noise floor, DC, impulse response | Not run for this integration | CRAFTY's factory presets are unchanged (M-2). For CHOPPAGE, the change is at slice edges only. Product measurements belong to DSP-Lab M3. |
| Peak and average processing time, deadline violations | Reported by `prv_instrument_test` C11 | Paula's lab `rt` mode has the audit's baseline. |
| Graphs | None produced in this interim | The numbers and raw data are archived. |

## 5. Thresholds used, and their basis

| Threshold | Basis |
|---|---|
| Bit-exact | Identical code paths on identical input: any difference is shared state or an ordering bug |
| 0.1 cent / 0.5 dB rate invariance | Resampling must not shift pitch. 0.1 cent is 50× below the ~5 cent JND, and both methods resolve 0.01 cent on 1 s. 0.5 dB allows for patch movement; the measured value is 0.01 dB. |
| Timing spread ≤ ⌈4·rate/44100⌉+1 samples | The core's 4-frame control step (CR_CTRL): a documented design limit (PR-AUD-026), not invented |
| −80 dBFS silence after a 2 s tail | Above the float noise of a stopped engine (0 measured), below any audible hang |
| 0 allocations / 0 locks | Paula's audio-thread rule (PR-AUD-002..010, ProcessorTest RT sweep) |
