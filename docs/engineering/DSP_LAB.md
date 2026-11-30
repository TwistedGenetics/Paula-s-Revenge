# The DSP laboratory

Two independent halves, so the code under test never grades itself:

1. **`prv_dsp_lab`** (`Tests/DspLab.cpp`): runs the production DSP classes headless (the same `createBuiltinSynth`,
   `makeEffect`, `Decimator`, `Oversampler`, `Oversampler2x` the app runs) and writes raw float audio plus JSON.
   It measures only what has to be measured in-process: heap allocations (an `operator new` hook active only around
   the code under test), block times (`steady_clock`, release build), impulse positions.
2. **`tools/dsplab/dsplab.py`** (NumPy / SciPy): all spectral analysis, filter responses, tolerances and the report.
   It checks itself first (`calibrate`) on signals with known answers.

## Running it

```sh
cmake --build build --target prv_dsp_lab
build/prv_dsp_lab all /tmp/lab                      # or one mode: spectra|oversample|latency|rt|numeric|blocks|events
python3 tools/dsplab/dsplab.py calibrate            # 13 checks; exit 1 on any failure
python3 tools/dsplab/dsplab.py analyze /tmp/lab /tmp/lab-report     # results.json + REPORT.md
python3 tools/dsplab/dsplab.py compare old/results.json new/results.json
ctest --test-dir build -L lab                       # calibration + a smoke run of the harness
```

**Static patches (G4):** `PRV_LAB_STATIC=1 build/prv_dsp_lab spectra DIR` renders each synth's default with everything that
moves or beats turned off, chosen by parameter name (`staticValues` in `Tests/DspLab.cpp`: detune, drift, noise, LFOs and
their depths, chorus / echo / reverb, envelope sweeps, unison 1, PAD's first layer only; sustain full, attacks shortest)
and adds a fourth note, 108. The default patches' detune and modulation make many rows unclassifiable; with them off, the
non-harmonic excess over the 384 kHz render is what the synth folds back. Results: [evidence/g4_oscillators_before_after.txt](evidence/g4_oscillators_before_after.txt).

**Effects (G4):** `build/prv_dsp_lab fxspectra DIR` (not part of `all`: ~150 MB) runs a 0.5-amplitude sine (1046.5 and
2637 Hz) through every built-in effect at its defaults at the five rates and writes them as spectra rows named `FX:<id>`,
so `dsplab.py analyze` reads them unchanged: the sine's harmonics are the effect's distortion; the excess non-harmonic
power over the 384 kHz run is folding. Results: [evidence/g4_effects_drive.txt](evidence/g4_effects_drive.txt).

`spectra` writes ~90 MB of raw audio (10 tonal synths x 3 notes x 5 rates); it is not committed. Everything else is small and
the baseline is in [evidence/lab_baseline/](evidence/lab_baseline/).

## Modes (what each measures and how)

| mode | subjects | signal | measured | register items |
|---|---|---|---|---|
| oversample | 4x synth FIR, 4x round trip, 2x effect FIR | unit impulse | taps, frequency response (passband ripple, attenuation at 20/22/24/26/28/30/32/36/40 kHz), group delay, round-trip delay vs declared | DSP-001, DSP-008, AUD-032, DSP-047 |
| latency | every built-in effect | impulse at n=1000, 48 kHz, defaults; again with MIX = 0 | where the dry path's impulse comes out vs `latency()` | AUD-012, DSP-051, AUD-013 inputs |
| rt | every synth (dense chords + pitch bend every block) and effect (seeded noise) | 50 warm-up + 1500 blocks of 128 at 48 kHz | heap allocations (first blocks, steady state, on a settings change through `update()`), block-time p50/p95/p99/p99.9/max vs the 2667 us deadline | AUD-002..010, AUD-029, NEW-001, QA-002 |
| numeric | every effect | seeded noise, then one NaN / +Inf / 1e30 sample, or 0.1 s of 1e-39 denormals | non-finite output samples, recovery within the last second, peak | AUD-015, NEW-003 |
| blocks | every synth | note on, note off at 12000, 24000 samples | output at block sizes 1, 7, 64, 480 vs 512: max abs difference (bit-exact expected) | block/rate consistency |
| events | every synth | N note-ons at offset 10, N note-offs at offset 20 in one block (N = 64 control, N = 1500 overflow), then 4 s | allocations in the dense block; level after 4 s (stuck notes: > 10x the control's level and > 1e-4) | AUD-004, AUD-010, AUD-033-like |
| spectra | every tonal synth, default patch | notes 36/60/84, velocity 100, 0.25 s skipped, 0.5 s analysed, L and R, at 44.1/48/96/192/384 kHz | in-band (20 Hz-20 kHz) harmonic vs non-harmonic power; alias estimate = excess non-harmonic power over the 384 kHz render; convergence between the top two rates | DSP-001..038, QA-001, QA-003 |

## Analysis conventions (checked by `calibrate`)

- Amplitude spectra are scaled so a sine of peak A reads A (coherent-gain corrected); the flat-top window keeps
  scalloping under 0.01 dB (checked at 1000, 1000.5 and 997.3 Hz).
- Power spectra are scaled so the bins sum to the signal's mean square (ENBW-corrected; Parseval checked on noise and
  on a sine). DC and Nyquist bins are not doubled (checked).
- The analysis window for distortion and aliasing is Kaiser, beta 20: a -120 dB tone 2 kHz beside a 0 dB tone is read
  within 1 dB (checked), i.e. the method's own floor is well below the -90 dBc investigation target.
- The alias method is checked against a naive saw (aliases) and an additively built band-limited saw (none):
  the naive saw is detected at 48 kHz, the band-limited one reads below -120 dB.
- **Reference rates are not alias-free (PR-QA-001).** The naive saw improves only ~18 dB from 48 to 384 kHz (6 dB
  per doubling; checked against that theory). So every alias estimate is reported with the convergence between the
  two highest rates, and rows whose estimate does not fall with rising rate, or whose top rates disagree by > 3 dB,
  are marked *not classifiable* - their default patch's modulation, detune or noise dominates and they need a static
  patch before any conclusion.

## Baseline findings (snapshot DSP, before any change)

From [evidence/lab_baseline/REPORT.md](evidence/lab_baseline/REPORT.md):

1. **Every synth except the drums allocates on the audio thread every block** (1500 allocations in 1500 steady
   blocks; RAVE 2248) - the `std::stable_sort` of the event queue. Every synth allocates 6-9 times when a setting
   changes (`update()`: NEW-001). Effects: 0 allocations.
2. **Dense MIDI drops note-offs**: with 1500 note-ons/offs in a block, 9 synths keep sounding after 4 s (SUB, ACID,
   REESE, TG101, PAD, MORPH, CRAFTY, HELIX, GRAIN); with 64 none do. (AUD-010.)
3. **One NaN or Inf sample poisons most effects permanently** (19 of 25 never recover from a NaN; 14 from an Inf).
   Huge values and denormals are handled. New finding NEW-003 (with AUD-015).
4. **PHAT CRUSHER's dry path is 15 samples late and reports 0 latency** (AUD-012). Every other effect's dry path is
   on time.
5. **2x oversampler**: round-trip group delay 14.5 samples, declared `kLatency` 15 (TAPE ECHO subtracts 15: half a
   sample early; PHAT CRUSHER's integer dry delay is half a sample off its wet). (DSP-047.)
6. **4x synth filter**: 0.074 dB passband ripple to 20 kHz, -6.0 dB at 24 kHz, but only 17 dB at 26 kHz and 41.5 dB at
   28 kHz (content there folds to 22 and 20 kHz); >= 83 dB from 30 kHz. Delay 11.875 samples (decimator), 23 (round
   trip), not reported to the mixer (AUD-032). (DSP-001.)
7. **Block-size consistency**: all 13 synths are bit-identical at block sizes 1, 7, 64, 480 and 512.
8. **Spectra (default patches, first pass)**: CRAFTY at 48 kHz shows far more non-harmonic energy than at 44.1 kHz
   (note 84: -35 vs -58 dBc), consistent with images from its 44.1 kHz core's Hermite resampling (DSP-026); ACID and
   TG101 high notes and PAD at note 84 (48 kHz) are the other leads. 21 of 30 rows are classifiable; the rest need
   static patches.
