# Twisted Tracker — Beta 3.1 Test Build 6, Checkpoint 6: WP7 delays with D3 smoothing (Paula's Revenge)

13 December 2026. Continuing WP7 in the review's order (`docs/tasks/BETA_3_1_TB6_CP3_INDEPENDENT_REVIEW.md` s7, "Delays") after
Checkpoint 5 (`BETA_3_1_TB6_CHECKPOINT_5.md`, the filters and SMOOTH FX MOVES). Code `7f443f1` (legacy hashes `f419d97`) on
`b3.1/checkpoint-7`. Written by engineering (Claude); **Linux only, never native validation**. Test Builds 1-5 untouched.

| Item | State | Evidence |
|---|---|---|
| s1 the delays' legacy renders hashed **before** their change (DELAY, DUB, BBD, MULTI-TAP, TAPE ECHO; moving incl. TIME, and still with echoes; blocks of 64, 256, 500) | committed first (`f419d97`) | `Tests/data/fx_legacy_hashes.txt` |
| s2 DELAY: FEEDBACK, TONE (in its exponent), MIX interpolated across the block; TIME's glide unchanged | implemented, Linux | s2 |
| s2 DUB, BBD, MULTI-TAP, TAPE ECHO: their named smoothers ramp across the block behind 1 ms (`FastMoves`); TIME, WOW, FLUTTER, WEAR, HOLD, AGE, MOD DEPTH, WOBBLE never named | implemented, Linux | s2 |
| s3 legacy: 24 / 24 renders bit-identical off; 8 / 8 still renders bit-identical on; TIME-only and HOLD-only moves bit-identical on and off | Linux | s3 |
| s3 measurements: zipper, block-rate against every-sample, stability | Linux | s3 |
| Not yet: DRIVE / PHAT CRUSHER (NEW-046 measured, not corrected), reverbs, modulation effects, FREQ SHIFTER / RING, COMPRESSOR | next | s4 |

## 1. Legacy first
The trace of Checkpoint 5 gained the five delays: moving (TIME swept 0.2-0.3 - its glide, the pitch movement - FEEDBACK stepped,
MIX swept; DUB's FILTER swept) and still (TIME 0.25, FEEDBACK 0.5, MIX 0.6, so the 0.25 s holds echoes), hashed by the delays as
they were and committed on their own (`f419d97`) before any delay changed. The filters' lines were rewritten unchanged (only
additions in the diff).

## 2. What changed (SMOOTH FX MOVES on; the song's switch, Checkpoint 5 s2)
- **DELAY** (classic: FEEDBACK, TONE and MIX were read once a block): when one moved, all three glide across the block - TONE's
  low-pass along its exponent (`500 x 40^v` Hz), FEEDBACK and MIX straight. **TIME keeps its own glide** (`0.0005` a sample: the
  pitch bend when the time changes) - untouched.
- **DUB DELAY, BBD DELAY, MULTI-TAP, TAPE ECHO** (every control already through a 50 ms one-pole): `FastMoves` (FxKit.h) ramps the
  named smoothers' targets across the block behind a 1 ms smoother when they moved, so rhythmic MIX / FEEDBACK throws and fast
  modulation are followed instead of blurred: DUB - FEEDBACK, RESO, DRIVE, MIX, FILTER; BBD - FEEDBACK, DRIVE, WIDTH, MIX; MULTI-TAP
  - DECAY, FEEDBACK, SPREAD, MIX; TAPE ECHO - FEEDBACK, SATURATE, SPREAD, MIX. **Never named (character, review s7):** every TIME
  (DUB 300 ms, BBD 300 ms, TAPE 350 ms, MULTI-TAP's STEP 250 ms glides - the tape-style pitch movement), TAPE's WOW, FLUTTER, WEAR
  and heads, DUB's HOLD (the dub throw) and WOBBLE, BBD's MOD DEPTH and AGE, MULTI-TAP's tap switching. PF-013 reverb throws stay
  deferred.
- `fxSmoothsMoves` now lists the five delays: a song from before that moves one of their controls opens with SMOOTH FX MOVES off;
  one that has it on and moves one is v41 (Checkpoint 5 s2's rule, and its open review question, unchanged).
- Help: README "Modulation" (SMOOTH FX MOVES names the delays and what stays as it was).

## 3. Validation (Linux, Release, GCC, this cloud VM; not native)
- **Legacy**: 24 / 24 renders bit-identical to the effects before WP7 with the switch off; 8 / 8 still renders bit-identical with
  it on. With it on, **TIME moving alone** gives output bit-identical to off on all five, and DUB's **HOLD throws** alone too.
- **What it does** (`testFxSmoothing`; a 110 Hz tone, high-frequency energy above ~6 kHz):
  | | MIX stepping 0.2 / 0.8 each 256-sample block: on / off | smooth MIX sweep, blocks of 256 against every sample (on) |
  |---|---|---|
  | DELAY | **0.000** (its block steps were the whole of it) | 1.001 |
  | DUB DELAY | 1.415 | 1.002 |
  | BBD DELAY | 2.129 | 0.999 |
  | MULTI-TAP | 1.647 | 1.002 |
  | TAPE ECHO | 2.433 | 1.003 |

  No block-rate zipper on any of them with it on (blocks of 256 = every sample, within 0.3 %). DELAY's MIX steps were pure zipper.
  The studio delays' larger numbers on the stepped pattern are the MIX really following a 94 Hz square (their 50 ms smoother used to
  flatten it) - the requested modulation, not zipper (the same reading as MORPH, Checkpoint 5 s4).
- **Stability**: FEEDBACK 0 <-> full and MIX 0 <-> 1 every 32 samples on loud noise at 44.1 and 192 kHz, 6,000 blocks each delay:
  finite, peak 2.44.
- ctest **37 / 37** (heritage 152 / 152 unchanged; `ctest_linux.txt`, `heritage_linux.txt`); ui2_test **1281 / 1281** (`evidence/tb6_2026-12-13_cp6/`); `prv_file_test` ALL PASSED; `PRV_ONLY=modext` 0
  failed (`fx_smoothing_linux.txt`).
- Sanitizers (`sanitizers.txt`): ASan + UBSan on `PRV_ONLY=modext`, `studio` and `prv_file_test`, and ASan alone on `modext`: 0 failed checks, 0 reports; planted controls reported (UBSan signed overflow; ASan heap-buffer-overflow).
- Not run: TSan (no thread added), native, DSP-Lab.

## 4. Next
WP7 continues: **DRIVE and PHAT CRUSHER** (drive / tone / mix glides; BITS / RATE stepping and aliasing kept - vintage character;
NEW-046's sample-rate dependence measured and documented, not corrected), then the reverbs (decay / damping / mix; tails as they
are), the modulation effects, FREQ SHIFTER / RING, COMPRESSOR - each with legacy hashes written before its change. Then CP2 s1 /
WP12 tests, WP9-11 presets and browser, WP13, WP15. Open for review: Checkpoint 5 s2 (SMOOTH FX MOVES on for new songs, so a new
song moving these effects is v41) and Checkpoint 4 s3 (ENV attack behaviour kept).
