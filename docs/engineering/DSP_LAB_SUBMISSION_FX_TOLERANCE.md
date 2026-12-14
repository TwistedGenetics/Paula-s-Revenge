# Paula's Revenge → DSP-Lab: the cross-platform tolerance for the WP7 legacy effect renders (for the owner to pass on)

14 December 2026. From the Paula's Revenge development session. The engineering project is Paula's Revenge and the app's
branding is Twisted Tracker; this is not the Twisted-PolyEnd-Tracker firmware. The Windows candidate's independent review
(`docs/tasks/WINDOWS_CANDIDATE_INDEPENDENT_REVIEW.md`, requirement 7) asks for this methodology to go to DSP-Lab.

Engineering cannot write to DSP-Lab, which is read-only to it, so this goes through the owner. **DSP-Lab measures and reports; it
does not decide.** Nothing in the product's DSP changes because of this document.

Source: `TwistedGenetics/Paula-s-Revenge`, branch `b3.1/checkpoint-7`, code `a62ecdf`. The full write-up is
`docs/engineering/WINDOWS_CANDIDATE.md` s5, with evidence in `docs/engineering/evidence/windows_candidate_2026-12-14/`. Related:
NEW-052 (the hashes judged only where written), the open OWNER-026 (DSP-Lab's own cross-platform render comparison, not replaced
by this), and `DSP_LAB_BETA_3_CROSS_PLATFORM.md` (9 Dec). That document's open point - the largest native difference inside the
heritage 1e-5 is not in the CI log - still stands.

## 1. What is compared
- **Cases.** The 67 WP7 legacy effect cases (`Tests/EngineTest.cpp` `kFxTraceCases`): FILTER, AUTO FILTER, MORPH, the five
  delays, DRIVE, PHAT CRUSHER, REVERB, CHORUS, COMPRESSOR, VAST, SPACE, ROOMS, SPRING, FLANGER, PHASER, ENSEMBLE, DIMENSION,
  FREQ SHIFTER / RING. Each effect is standing still and with its controls moving every block (a 3 Hz sweep and a stepped
  pattern), in blocks of 64-512 samples.
- **Input and render.** 48 kHz, 0.25 s, a 110 Hz tone plus LCG noise in stereo. The comparison uses the left channel with the
  enhanced smoothing (D3) off.
- **References.** `Tests/data/fx_legacy_renders.f32` (format below), written on Linux x86-64 by GCC 13.3 (Release, -O3,
  baseline x86-64: no FMA). The writer marks the file REFERENCE only while all 67 bit-exact hashes of the effects before WP7 still match. They did
  (67 / 67), so the reference samples are the pre-WP7 output.
- **What stays.** The bit-exact hash check is unchanged and judges only on the reference platform. The tolerance check below is
  a separate test that runs everywhere (`ctest engine.all`; on its own, `PRV_ONLY=fxtol prv_engine_test`).

## 2. The tolerance (three tiers, per case)
| Tier | Applies to | Passes when |
|---|---|---|
| (a) | every case | \|now − ref\| ≤ 1e-5 on every sample (−100 dBFS; the heritage baseline's approved bound, ~170 float steps at full scale) |
| (b) | every case | difference energy ≤ −90 dB relative to the reference's, and no sample past 1e-4 (rounding noise) |
| (c) | only REVERB, ROOMS, FLANGER, ENSEMBLE, FREQ SHIFTER / RING with moving controls | 10 ms RMS windows within 0.5 dB wherever the reference is above −60 dBFS; four band energies (one-pole splits at 200 Hz, 1 kHz, 5 kHz) within 0.5 dB; best alignment 0 samples (lags ±8 over the first 0.1 s); difference ≤ −30 dB |

A case outside its tiers fails and prints its figures: largest difference, samples past 1e-5, difference energy, the window
and band figures, and the lag.

**Why tier (c) exists.** In those five effects, moving controls drive modulated fractional delay reads in feedback, or a
free-running oscillator's phase. A different rounding of the same source makes their samples drift apart, while what is heard
stays the same.

## 3. The evidence behind the numbers (Linux; no native figures yet)
Two builds of the same source that round the way the other platforms do:

| Build | Bit-identical | (a) | (b) | (c) | Largest | Difference | Windows | Bands | Lag |
|---|---|---|---|---|---|---|---|---|---|
| clang 18.1, `-march=x86-64-v3` (FMA contraction on, like Apple clang on arm64) | 2 | 53 | 1 | 11 | 0.0048 | −43.7 dB | 0.065 dB | 0.011 dB | 0 |
| GCC 13.3, `-march=x86-64-v3 -ffp-contract=fast` | 0 | 57 | 1 | 9 | 0.00093 | −65.2 dB | 0.006 dB | 0.001 dB | 0 |

- **The (a) cases** of the clang build differ by at most 8.9e-6.
- **The (b) case** is MORPH moving with 64-sample blocks: 2.8e-5, −99.5 dB.
- **The (c) cases** are exactly REVERB, ROOMS, FLANGER, ENSEMBLE and FREQ SHIFTER / RING moving.
- **Octave bands.** A finer comparison with octave bands (FFT, Python, `fx_clang_vs_reference_octave_bands.txt`) put the worst
  band at 0.046 dB.

**Planted controls on the reference build** (the reference altered in memory; `fxtol_reference_and_planted_controls.txt`):

| Planted | Where | Result | Why |
|---|---|---|---|
| one sample +2e-5 | AUTO FILTER | passes by (b) | tier (b) admits isolated rounding |
| ×1.0001 (−80 dB) | AUTO FILTER | fails | |
| one sample late | AUTO FILTER | fails | |
| one sample late | REVERB moving | fails | lag 1 |
| +1 dB | REVERB moving | fails | windows 1.000 dB |
| 10 ms of silence | REVERB moving | fails | windows 7.9 dB |
| ×1.0001 | REVERB moving | passes (c) | the stated limitation |

## 4. What we ask DSP-Lab
1. **Review the method.** Is the tiering sound? Are the bounds justified - 1e-5; −90 dB with 1e-4; and for (c) 0.5 dB windows,
   0.5 dB bands, lag 0 and −30 dB? Is the band split adequate for "heard the same", or should (c) use DSP-Lab's own perceptual
   or spectral measures? Is the list of tier-(c) effects complete and no larger than necessary?
2. **Measure the native differences** once the native runs exist: macOS on the next owner build, Windows on the Windows
   candidate's run. Run DSP-Lab's own render comparison of the same 67 cases (OWNER-026) against the reference file, report the
   per-case figures, and say whether any case's character differs.
3. **Say whether tier (c)'s blind spot is acceptable** for this regression check: gain changes under 0.5 dB and envelope-keeping
   changes in those five effects when moving. The precise legacy proof stays the Linux bit-exact one.

## 5. The reference file's format
`PRVFXR1\n` (8 bytes), then for each case:
- uint32 LE name length, then the name in ASCII;
- uint32 LE sample count, then that many float32 LE samples (12000 per case).

The file is 3 217 643 bytes; `fx_legacy_hashes.txt` holds the matching FNV-1a 64-bit hashes of each render's left and right
output bits.
