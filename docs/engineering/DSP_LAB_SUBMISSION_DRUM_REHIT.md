# Submission to DSP-Lab: 808 / 909 re-hit fade, per-drum durations

8 December 2026. From the Twisted Tracker (Paula's Revenge) development session, for independent validation by DSP-Lab.
The owner asked for this before the proposal replaces the current 3 ms implementation (checkpoint 3 response).
**DSP-Lab measures and reports; it does not decide. Nothing in the product changes on the strength of this document.**

- Product repository (read-only for DSP-Lab): `TwistedGenetics/Paula-s-Revenge`, branch `b3/checkpoint-4`.
- Follows DSP-Lab's `PRODUCT_TEST_TWISTED_TRACKER_01` (Finding A, and its 2 ms tail-and-restart experiment).

## 1. What is in the product now

`Source/engine/DrumSynth.cpp`, `DrumSynth::trigger`. When a ringing drum (kick, toms, rim shot) is hit again while it
sounds, the old voice is handed to one of four tail voices for that drum and fades linearly to zero in **3 ms**; the new
hit starts from rest exactly as a first hit does. A hit that has made no sound yet (two hits at one instant) is not
handed over. No allocation. Single hits are bit-identical to Beta 2 (hash in the test's output: `2f3a71117194105b`).

## 2. What is proposed

The same mechanism with a fade time for each drum, as short as keeps the fade's own edge under about twice the drum's
attack edge, so that in a fast roll the new attack does not sit on a ring that is still near full level.

| Drum | 808 | 909 |
|---|---|---|
| Kick | 3 ms | 0.25 ms |
| Low tom | 1.5 ms | 1.5 ms |
| Mid tom | 1.5 ms | 0.5 ms |
| High tom | 1 ms | 0.5 ms |
| Rim shot | 3 ms | 2 ms |

In the source: `DrumSynth::fitFadeMs`, selected with the test-only switch `setRehitStudy (DrumSynth::Rehit::TailFit, 3)`.
The product never calls `setRehitStudy`; it runs `Rehit::Tail` at 3 ms. Other study modes: `Hard` (the re-hit as it was
in Beta 2), `Tail` with any time, `Ramp` (envelope smoothing: the wave carries on and the level is cross-faded).

## 3. What the development session measured (to be checked, not trusted)

`Tests/DrumClickTest.cpp`: `prv_drum_click_test study [DIR]`. 16-hit rolls, velocity 127, 48 kHz, preset 1, at 88.2,
44.1, 22, 11, 5.5, 2 and 1 ms. Worst case over kick, toms and rim shot on both machines, rolls of 88 to 5.5 ms:

| | Re-hit edge ÷ own attack | Roll peak over one hit | Worst correlation of a re-hit's first 4 ms with a single hit's |
|---|---|---|---|
| Hard (Beta 2) | 24.7× | +2.0 dB | −1.00 |
| Tail 3 ms (product) | 1.7× | +4.7 dB | 0.83 |
| **TailFit (proposal)** | 2.0× | +0.9 dB | 0.89 |
| Ramp 1 ms | 1.2× | +0.7 dB | −1.00 |

- DSP-Lab's hand-off check (section 6 of its report) on TailFit over 4 presets × DRIVE 0 / 50 / 100 × 44.1 / 48 / 96 kHz:
  288 cases, worst 1.75×, none at 3× or over. On Tail 3 ms: worst 1.71×.
- Low end below 150 Hz, kick and low / mid toms, against Hard: TailFit −2.2 to +1.6 dB; Tail 3 ms −2.2 to +2.7 dB.
- Rolls of 2 ms and 1 ms: no improvement (hits overlap whatever the fade): up to +6.8 dB with either.
- Raw tables: `docs/engineering/evidence/beta3_2026-12-08/drums_study_checkpoint3.txt`, `drums_study_short_fades.txt`
  (fades of 3, 2, 1.5, 1, 0.5 and 0.25 ms for every drum).

## 4. What DSP-Lab is asked to establish

1. Whether the figures above reproduce with DSP-Lab's own drivers and measures (not this repository's test).
2. Whether a 0.25 ms fade on the 909 kick and 0.5 ms on the 909 mid / high toms is free of an audible edge. The step ratio
   is not a calibrated audibility measure (DSP-Lab LIM-105); these are the shortest fades and the likeliest to be wrong.
3. Behaviour away from the conditions measured here: TUNE, DECAY and TONE at their extremes, LEVEL and ACCENT, velocities
   below 127, crescendo rolls, 44.1 and 96 kHz for the roll study (only the hand-off check was run at those rates).
4. Whether the fade times should follow a drum's settings (a low-tuned tom has a slower attack) rather than be constants.
5. Listening: the 22 ms rolls in `evidence/beta3_2026-12-08/drum_rolls/` are Hard, Tail 3 ms and Ramp 1 ms. TailFit files
   are made with `prv_drum_click_test study DIR` (the `TAIL_FIT` files).
6. A cross-platform tolerance, if the proposal is adopted: the hashes here are from Linux x64 GCC only.

## 5. Limits of this submission

Offline renders on a Linux VM. One preset for the roll study. The drums alone, not through the Player's models (DSP-Lab
found the click under every model; the proposal was not rendered through them). No listening has been done by the
development session: it has no ears. Amiga, Akai and 8-bit playback are not involved and were not changed
(heritage baseline: 152 of 152 renders unchanged).
