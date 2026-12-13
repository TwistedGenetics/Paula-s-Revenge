# Twisted Tracker — Beta 3.1 Test Build 6, Checkpoint 5: WP7 filters with D3 smoothing (SMOOTH FX MOVES) (Paula's Revenge)

13 December 2026. Continuing under the TB6 Checkpoint 3 review (`docs/tasks/BETA_3_1_TB6_CP3_INDEPENDENT_REVIEW.md` s7-s8: WP7 in
the approved order, filters first; D3 parameter-specific smoothing) after Checkpoint 4 (`BETA_3_1_TB6_CHECKPOINT_4.md`). Code
`e57cd6f` (hashes `42f56d8`) on `b3.1/checkpoint-7` (no build starts on it). Written by engineering (Claude); **Linux only, never native validation**.
Test Builds 1-5 untouched.

| Item | State | Evidence |
|---|---|---|
| s1 legacy renders hashed **before** the change (FILTER, AUTO-FILTER, MORPH; moving and still; 4 block sizes) | committed first (`42f56d8`) | `Tests/data/fx_legacy_hashes.txt`; `EngineTest` "the filters bit-identical to before" |
| s2 D3: SMOOTH FX MOVES, the song's switch (opt-in for songs from before, on for new songs; v41 bit 3) | implemented, Linux | s2; COMPAT-008; ui2_test TB13 |
| s3 FILTER (NEW-045): moving CUTOFF (in pitch), RESO, MIX interpolated across the block; stable | implemented, Linux | s3; `testFxSmoothing` |
| s3 AUTO-FILTER, MORPH: moving controls ramp across the block behind a 1 ms smoother (30 ms before) | implemented, Linux | s3; `testFxSmoothing` |
| s4 legacy: 9 / 9 renders bit-identical with it off; still settings bit-identical with it on | Linux | s4 |
| Not yet: WP7 delays, DRIVE / PHAT CRUSHER, reverbs, modulation effects, FREQ SHIFTER / RING, COMPRESSOR; NEW-046 measurement; DSP-Lab | next | s5 |

## 1. The legacy proof, written first
Before any filter changed, `EngineTest` gained `renderFxCase`: FILTER, AUTO-FILTER and MORPH render a tone plus noise for 0.25 s
at 48 kHz with their controls **moving every block** (a 3 Hz sweep and a stepped pattern on CUTOFF / RESO / DRIVE / MIX / MORPH, as
ModEngine and the lanes move them) and **standing still**, at blocks of 64, 256, 333, 480 and 512 samples; each render's every output
bit is hashed (FNV-1a 64 over both channels). The effects as they were wrote `Tests/data/fx_legacy_hashes.txt`
(`PRV_WRITE_FXTRACE`), committed on its own (`42f56d8`) before the change (standing rule: legacy proven against output written by
the code before).

## 2. D3: SMOOTH FX MOVES (the song's switch)
`MixerSettings::fxSmooth`; the mixer hands it to every built-in effect each block (`Effect::setEnhanced`, beside `setTransport`); an
effect without its own handling ignores it. D3's restrictions as built: legacy playback kept (a song from before v41 opens with it
**off** when anything - a modulator's route, an instrument MACRO, a track's V / J knob or an AUTOMATION lane - moves a control of an
effect it changes, `Song::movesSmoothedFx`; on otherwise, as nothing can sound different); the original behaviour whenever it is
off; no universal constant (each control has its own rule, s3); vintage degradation and tape pitch movement untouched (no delay,
DRIVE or crusher changed yet); stability kept (s3). A new song has it on. It is saved in v41's switches (bit 3); a song that has it
on **and** moves such a control is v41 (`Song::needsV41`), every other song is saved as before (COMPAT-008). The effects it changes
are listed in one place, `fxSmoothsMoves` (FILTER, AUTO-FILTER, MORPH now; the list grows with WP7).
**For review (format consequence):** with it on by default, a new song whose FILTER / AUTO-FILTER / MORPH is modulated or automated
is v41 (earlier builds refuse it rather than play it stepped). The alternative - off for new songs too, on only when the owner turns
it on - keeps such songs openable in earlier builds but gives new songs the old block-rate steps. Implemented as D1's NEW TABLE
COMMANDS were (on for new songs, gated); one line to change if the review prefers the other.
UI: **SMOOTH FX MOVES: ON / OFF** under the MODULATION page's list (every skin; an undo step; IA-020's page). Help: README
"Modulation".

## 3. The filters (each control its own rule)
- **FILTER** (classic, NEW-045 - it read its controls once a block, no smoothing): when CUTOFF, RESO or MIX moved since the last
  block and the switch is on, they are **interpolated across the block** - CUTOFF along its exponent (`20 x 1000^v`, so the glide is
  even in pitch), RESO (its `k`) and MIX straight - with the coefficients worked out every sample. No lag beyond the block (no added
  smoother), no step. MODE is a switch (not smoothed). Stability: the state-variable filter is the trapezoidal (TPT) form, stable
  for any coefficient path; `k >= 0.1`; CUTOFF <= 0.45 x the sample rate. Standing still (or off) it runs the old code unchanged.
- **AUTO-FILTER, MORPH** (already smoothed by a 30 ms one-pole on every control): when a moving control changed and the switch is
  on, its target **ramps across the block** (CUTOFF / FREQ in their own domains - the knob's exponent, MORPH's octaves) and its
  smoother drops to **1 ms** (only the ramps' corners) for that block - so fast modulation and rhythmic steps are followed instead of
  being blurred by 30 ms. AUTO-FILTER: CUTOFF, RESO, DRIVE, MIX; MORPH: MORPH, FREQ, EMPHASIS, DRIVE, MIX. Their own LFO, follower,
  sync, drive and MORPH's 16-sample shape update are as before. Standing still (or off): unchanged.

## 4. Validation (Linux, Release, GCC, this cloud VM; not native)
- **Legacy**: 9 / 9 renders bit-identical to the effects before WP7 with the switch off; the 3 still renders bit-identical with it
  on (`EngineTest` "the filters bit-identical to before").
- **What it does** (`testFxSmoothing`, a 0.5 FS tone, no noise; high-frequency energy = above ~6 kHz, two one-pole high-passes):
  | | steps each 256-sample block: on / off | smooth 3 Hz sweep, blocks of 256 against the sweep given every sample: on / off | rhythmic 1/16 (62.5 ms), high / low level: on / off |
  |---|---|---|---|
  | FILTER | **0.046** (the old zipper gone) | **1.000** / 1.063 (the old block steps) | 79.3 / 79.3 |
  | AUTO-FILTER | 1.054 | **1.000** / 0.999 | **55.0** / 16.7 (follows rhythmic moves) |
  | MORPH | 1.818 | **0.995** / 0.782 | 0.98 / 0.60 |

  With it on, blocks of 256 give what the same modulation given every sample gives (1.000, 0.995): no block-rate zipper on any of
  them. FILTER's old block steps added 6 % high-frequency energy to a smooth sweep and 22 x to a stepped one. AUTO-FILTER and MORPH
  had little zipper before (their 30 ms smoother); their "off" numbers below 1 are that smoother's lag and loss of depth, which
  the switch removes (MORPH's 1.8 x on the stepped pattern is the filter really following the steps - the same at blocks of 32 or 1:
  checked while developing, `scratch` only - not zipper). MORPH's level is not monotonic in FREQ for a 1 kHz tone, so its
  rhythmic contrast is reported, not judged.
- **Stability**: CUTOFF and RESO end to end every 32 samples at 44.1 and 192 kHz on loud noise, 6,000 blocks each filter: finite,
  peak 1.97.
- **Through the player**: an LFO on track 1's FILTER CUTOFF sounds different with the switch on; with nothing moving, the output is
  identical either way.
- COMPAT-008: a song moving nothing - on, saved as before; a modulator on a FILTER's CUTOFF with it on - v41, back on; off - saved
  as before and opens off; a v41 song (for another reason) keeps it off; the frozen v37 golden file opens on (it moves no such
  control). COMPAT-006 / 007 set it off in their songs (their routes go to the golden song's FILTER) so they keep testing only their
  own subjects.
- ui2_test **1281 / 1281** (+ TB13's switch check at three sizes; `evidence/tb6_2026-12-13_cp5/ui2_test_linux.txt`). A first run
  stopped with a segmentation fault in TB7 (real VST3 editors, X11 windows): the virtual display (Xvfb + openbox) had been stopped
  between turns; restarted, the whole suite was run again and passed. The stopped run is kept (`ui2_test_linux_display_lost.txt`).
- ctest **37 / 37** (heritage 152 / 152 unchanged; `ctest_linux.txt`, `heritage_linux.txt`); `prv_file_test` ALL PASSED; `PRV_ONLY=modext` 0 failed (`fx_smoothing_linux.txt`).
- Sanitizers (`sanitizers.txt`): ASan + UBSan on `PRV_ONLY=modext` and `studio` and `prv_file_test`: 0 failed checks, 0 reports; ASan alone on `modext`: 0 reports; planted controls reported (UBSan signed overflow; ASan heap-buffer-overflow).
- Not run: TSan (no thread added: one bool a block, set on the audio thread before `process`), native, DSP-Lab (the D3 measurements
  belong in DSP_LAB_REQUEST_TB6.md's smoothing items: zipper, bandwidth, stability, CPU - the figures above are engineering's own).

## 5. Next
WP7 continues in the approved order: delays (DELAY, DUB, TAPE, BBD, MULTI-TAP - delay-time interpolation that keeps TAPE's
intended pitch movement and the dub throw; feedback / mix / ducking), DRIVE and PHAT CRUSHER (drive / tone / mix smoothing;
BITS / RATE stepping kept - vintage character; NEW-046 measured and reported, not corrected), reverbs, modulation effects,
FREQ SHIFTER / RING, COMPRESSOR - each with its legacy hashes written before its change and added to `fxSmoothsMoves` when it
gains its own rule. Then CP2 s1 / WP12 tests, WP9-11 presets and browser, WP13, WP15.
