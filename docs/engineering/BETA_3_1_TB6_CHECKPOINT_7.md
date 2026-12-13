# Twisted Tracker — Beta 3.1 Test Build 6, Checkpoint 7: WP7 DRIVE and PHAT CRUSHER with D3; NEW-046 measured (Paula's Revenge)

13 December 2026. WP7's "Distortion and crushing" (`docs/tasks/BETA_3_1_TB6_CP3_INDEPENDENT_REVIEW.md` s7) after Checkpoint 6
(`BETA_3_1_TB6_CHECKPOINT_6.md`, the delays). Code `dedbb0e` (legacy hashes `d1a5aa5`) on `b3.1/checkpoint-7`. Written by
engineering (Claude); **Linux only, never native validation**. Test Builds 1-5 untouched.

| Item | State | Evidence |
|---|---|---|
| s1 DRIVE's and PHAT CRUSHER's legacy renders hashed **before** their change (moving incl. DRIVE's BITS / RATE, and still - crushing, held, toned) | committed first (`d1a5aa5`) | `Tests/data/fx_legacy_hashes.txt` |
| s2 DRIVE: DRIVE (gain and level make-up), TONE (in its exponent), MIX glide across the block; BITS / RATE keep stepping | implemented, Linux | s2 |
| s2 PHAT CRUSHER: all seven smoothed controls through `FastMoves` | implemented, Linux | s2 |
| s3 NEW-046: DRIVE RATE's held rate against the host's rate, counted from the output | **measured and documented, not corrected** | s3 |
| s4 legacy 30 / 30 off, still 10 / 10 on; BITS / RATE-only moves identical on and off | Linux | s4 |
| Not yet: reverbs, modulation effects, FREQ SHIFTER / RING, COMPRESSOR | next | s5 |

## 1. Legacy first
The trace gained DRIVE (DRIVE swept, BITS and RATE stepped, TONE swept, MIX stepped) and PHAT CRUSHER (TUBE, MECH, CUTOFF, RES, MIX
moving), and still settings that crush, hold and tone; hashed by the effects as they were and committed on their own (`d1a5aa5`).
Earlier lines unchanged (additions only).

## 2. What changed (SMOOTH FX MOVES on)
- **DRIVE** (classic; everything read once a block): when DRIVE, TONE or MIX moved, they glide across the block - DRIVE's gain
  (`1 + 39 v^2`) and its level make-up worked out each sample, TONE's low-pass along its exponent (`1 kHz x 20^v`; TONE's off-switch
  at the top of the knob followed per sample), MIX straight. **BITS and RATE keep stepping** whatever the switch (the crush - its
  quantisation and held-sample aliasing - is the character, review s7 and the heritage rule; checked: moving only them, on and off are
  bit-identical).
- **PHAT CRUSHER** (every control through a 30 ms one-pole; oversampled, no vintage stepping): `FastMoves` on all seven - TUBE, MECH,
  CUTOFF (in Hz, as its smoother has it), RES, COMPRESS, VOLUME, MIX.
- `fxSmoothsMoves` adds DRIVE and PHAT CRUSHER. Level compensation: DRIVE's own make-up (`1 / tanh (gain / 2)`, capped at 1) now
  follows the gliding gain; no new level option was added (the review's "appropriate level compensation options" - an option would be
  a new control and a new setting: left for review, not invented here).

## 3. NEW-046 (DRIVE: RATE depends on the sample rate) - measured, not corrected
RATE holds every Nth sample, N = 1 + round (31 x RATE), so the rate it holds at is the host's rate / N. Counted from DRIVE's output
(changes per second, 16 bits, no gain, TONE off, all wet; `EngineTest`, `fx_smoothing_linux.txt`):

| RATE | 44.1 kHz | 48 kHz | 96 kHz | 192 kHz |
|---|---|---|---|---|
| 0.00 | 44,100 | 48,000 | 96,000 | 192,000 |
| 0.10 | 11,025 | 12,000 | 24,000 | 48,000 |
| 0.25 | 4,900 | 5,334 | 10,667 | 21,334 |
| 0.50 | 2,595 | 2,824 | 5,648 | 11,295 |
| 1.00 | 1,379 | 1,500 | 3,000 | 6,000 |

The same knob crushes 4.35 x less at 192 kHz than at 44.1 kHz (its images and aliasing move up with it). A song made at 44.1 / 48
kHz and played at 96 / 192 kHz sounds cleaner. Not corrected (review s7): a rate-independent RATE would change every saved DRIVE
played at a rate other than the one it was made at - an owner / review decision (a gated per-song option, as the D3 switch, would be
the compatible way). Also seen while measuring: MIX at 100 % leaves a dry share of about 1e-8 (about -160 dB) - inaudible, recorded
only.

## 4. Validation (Linux, Release, GCC, this cloud VM; not native)
- **Legacy**: 30 / 30 renders bit-identical to the effects before WP7 with the switch off; 10 / 10 still renders bit-identical with
  it on; DRIVE with only BITS / RATE moving: on and off bit-identical.
- **What it does** (110 Hz tone, energy above ~6 kHz): DRIVE stepping 0.2 / 0.7 each 256-sample block - **0.042** x off (DRIVE's
  block steps were zipper); PHAT CRUSHER 1.481 x off (following steps its 30 ms smoother used to flatten - the requested movement).
  A smooth DRIVE sweep in blocks of 256 against every sample: DRIVE 0.996, PHAT 0.994 (no block-rate zipper).
- ctest **37 / 37** (heritage 152 / 152 unchanged; `ctest_linux.txt`, `heritage_linux.txt`); ui2_test **1281 / 1281** (`evidence/tb6_2026-12-13_cp7/`); `prv_file_test` ALL PASSED; `PRV_ONLY=modext`
  0 failed.
- Sanitizers (`sanitizers.txt`): ASan + UBSan on `PRV_ONLY=modext`, `studio` and `prv_file_test`, and ASan alone on `modext`: 0 failed checks, 0 reports; planted controls reported (UBSan signed overflow; ASan heap-buffer-overflow).
- Registers: NEW-045's progress (FILTER, DELAY, DRIVE done; COMPRESSOR, REVERB, CHORUS to do) and NEW-046's measurement recorded in `register_data.py` (regenerated); both stay OPEN.
- Not run: TSan (no thread added), native, DSP-Lab.

## 5. Next
WP7 continues: the reverbs (REVERB, VAST, SPACE, ROOMS, SPRING - decay / damping / mix glides, tails and algorithms as they are),
the modulation effects (FLANGER, PHASER, CHORUS, ENSEMBLE, DIMENSION), FREQ SHIFTER / RING, COMPRESSOR - each with legacy hashes
written first. Then CP2 s1 / WP12 tests, WP9-11 presets and browser, WP13, WP15. Open for review: Checkpoint 5 s2 (SMOOTH FX MOVES
on for new songs → v41), Checkpoint 4 s3 (ENV attack), s2 / s3 here (no new level option; NEW-046 left as measured).
