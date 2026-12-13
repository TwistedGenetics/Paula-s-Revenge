# Twisted Tracker — Beta 3.1 Test Build 6, Checkpoint 3: the ModEngine extension, the capacity study, the rhythmic GATE (Paula's Revenge)

13 December 2026. Under the TB6 Checkpoint 2 review (`TASK.md`: provisional acceptance of D1, NEW-044, D2, D4, unified entry,
borders; continue autonomously). Code `c5f77a4` on `b3.1/checkpoint-7` (no build starts on this branch). Written by engineering (Claude);
**Linux only, never native validation**; nothing an owner reported is resolved until the owner says so. Test Builds 1-5
untouched. Work-package register: `BETA_3_1_TB6_WORK_PACKAGES.md`.

| Item | State | Evidence |
|---|---|---|
| s2 ModEngine extension: ENV (ADSR), MSEG (drawn, curves, loop, sustain), LFO OFFSET / DELAY / FADE / UNIPOLAR / ONE-SHOT / DRAWN, STEPPER 1-32 steps / SWING / ONE-SHOT, a gate from the notes; v41 (D2) | implemented, Linux | s1; `EngineTest` "the ModEngine extension"; COMPAT-006 |
| Legacy modulators unchanged | 24,600 / 24,600 values of a scripted run identical to the engine before the change (difference 0) | s1.1; `Tests/data/mod_legacy_trace.f32` |
| s3 16 / 32 / 64-modulator comparison | measured (Linux); **recommendation for decision: 32**, not applied | s3; `profile.modcap16/32/64`; evidence/tb6_2026-12-13/modcap_*.txt |
| s6 / D7 rhythmic GATE in TREMOLO (LOOP on the beat, RETRIG, ONE-SHOT, 8 / 16 / 32 steps, SWING, SMOOTH, DEPTH) | implemented, Linux (engine; the step editor comes with the panels) | s2; `EngineTest` "the rhythmic GATE"; COMPAT-006 |
| s9 DSP-Lab request | written, for the owner to pass on | `DSP_LAB_REQUEST_TB6.md` |
| Validation (Linux) | see s4 | s4 |
| Not yet: device modulation panels and the GATE's step / shape editors (WP8), D3 smoothing and the other effect upgrades (WP7), presets and browser (WP9-11), help (WP13), TSan and full-app sanitizers, native | next | s5 |

## 1. The ModEngine extension (review s2; WP6)

**No second framework.** `ModEngine` (`Source/engine/Modulation.{h,cpp}`) and the song's modulators (`ModTypes.h`) are
extended; routing (8 routes a modulator), automation (V / J, MACROs), undo (the mixer's snapshot) and the MODULATION page are
reused. Everything new defaults to "as before".

- **New sources** (appended to `ModSource`, so earlier sources keep their numbers): **ENV** - ATTACK, DECAY, SUSTAIN,
  RELEASE (0 or 1 ms - 10 s), NOTES FROM, ONE-SHOT. The attack rises straight from the current level (a retrigger never jumps);
  decay and release are exponential, 7 time constants in the stage time, then set exactly. GATE: sustains while the note is
  held. A note that ends during the attack finishes the attack first. **MSEG** - up to 16 points (position, level, bend
  -1..1: (e^{kx} - 1) / (e^k - 1), k = 6 x bend), LENGTH synced (1/32 - 4 BARS) or 10 ms - 30 s, LOOP (synced and not
  retriggered: locked to the song position, as an LFO), RETRIG, NOTES FROM, a SUSTAIN point (holds while the note is held).
- **LFO** (`ModExt`): OFFSET (-1..1), DELAY and FADE (from its trigger: a note with RETRIG, else PLAY; synced: a note length,
  free: 1 ms - 10 s), UNIPOLAR, ONE-SHOT (one cycle, then it holds where the cycle ended), DRAWN (the points as one cycle -
  the editable waveform). SHAPE's six choices are untouched (a seventh would have moved saved values).
- **STEPPER**: its own step count 1-32 (steps 17-32 in `ModExt`; 0 = the STEPS knob as before), SWING (each pair split up to
  75 : 25), ONE-SHOT. GLIDE is its smoothing, as before.
- **The gate**: `ModEngine::noteOff` from the player where a track's voice is released (beside the CV ENV's release) and when a
  played key lets go; STOP lets go of the tracks' notes. NOTES FROM ANY TRACK: open while any track holds a note.
- **A new ENV / MSEG ignores notes from before it**: one switched on starts idle; only a note in its first block triggers it
  (found by the player test: the first version ignored a note in that block too - corrected before commit).
- **D2 / v41**: a song with an ENV or MSEG, or an LFO / STEPPER setting moved from "as before", is saved as v41
  (`Song::needsV41`); the v41 switch byte's bit 1 adds the section (a record per modulator with its length, so a reader steps
  over what it doesn't know). Earlier builds refuse v41 ("saved by a newer version"). No further version.
- **s1.4 Order (determinism):** each block, modulators 1-16 in order compute their outputs, then their routes add to the
  targets in the same order (a fixed sum), then the instruments' MACROs; the mixer applies automation, then these offsets,
  clamped (PHASE1 s2's precedence). Two runs with the same input give the same numbers (tested).

**s1.1 Legacy evidence.** `modLegacyTrace` runs 16 legacy modulators (every source and option) through 600 blocks of changing
sizes, tempi, transport, notes, levels and MACRO automation. Its output was written by the engine **before** the change
(`d48253f`'s `Modulation.cpp`, the binary confirmed to hold no MSEG) to `Tests/data/mod_legacy_trace.f32`; the extended
engine gives **24,600 / 24,600 identical values, largest difference 0** on Linux. The test allows 1e-5 for other maths
libraries (macOS / Windows natively at the next scheduled build).

**Tests** (`EngineTest` "the ModEngine extension", also `PRV_ONLY=modext` / ctest `engine.modext`): ENV GATE timing (5 ms 0.500,
10 ms 1.000, +100 ms 0.600 sustain, release e^-3.5 at half, 0 at its end), retrigger without a jump, a short note still
reaching the top, NOTES FROM, STOP, ONE-SHOT; MSEG once / LOOP locked to the song / SUSTAIN point / bends; LFO UNIPOLAR,
OFFSET (clamped), DELAY 100 ms + FADE 100 ms (0 at 91 ms, half at 151, full at 251), ONE-SHOT held at its top, DRAWN; STEPPER
32 steps, SWING at 75 : 25, ONE-SHOT; 16 extended modulators x 8 routes for 3,000 blocks deterministic, in range, no growth
of the plug-in reserve; through the **player**: an ENV on track 1 at its sustain while the note is held, 0 60 ms after the
pattern's OFF. **COMPAT-006**: v41 only when used; every setting back exactly; written twice the same; an ENV alone is v41;
settings put back: saved as before; a cut record read safely.

**The MODULATION page** lists ENV (edited with its knobs, as any source; IA-019). MSEG and the new LFO / STEPPER settings are
edited in POLAR's device panels (WP8, next) - not offered before they can be edited.

## 2. The rhythmic GATE (review s6; D7)

A TREMOLO mode, without moving TREMOLO's MODE choices (TREMOLO / AUTO-PAN / HARMONIC keep their saved values): its unused
parameters 7-12 are **GATE** (OFF, LOOP, RETRIG, ONE-SHOT), **STEPS** (8 / 16 / 32), **SWING**, **SMOOTH** (each edge a
one-pole of 0.5 - 50 ms) and the 32 steps as two hidden words (`gatePattern`; never a knob or a target). RATE / SYNC give the
step length, DEPTH how far a closed step closes.

- **On the beat**: effects now get the song position and their track's / instrument's notes before each block
  (`Effect::setTransport`, a no-op for every other effect; `MixerEngine::setTransport` / `noteHit` from the player). LOOP,
  synced and playing: steps counted from the song's start. RETRIG: from each note of the track or instrument the TREMOLO is
  on (never on returns or the master, PHASE1 s4.2). ONE-SHOT: once from a note (or PLAY), then open.
- **Opt-in per song (D1's rule)**: `MixerSettings::gateOn`, set when a GATE is switched on here (or by a preset with one), saved
  as v41 bit 2. A song from before keeps whatever its TREMOLOs' unused parameters hold inert - the golden v37 fixture's
  TREMOLO holds values there, and COMPAT-001 still reads and rewrites it byte for byte. The GATE's mode is the slot's own
  **setting** (`FxParamInfo::setting`): automation and modulation never switch it.
- **Tests** (`EngineTest` "the rhythmic GATE"): GATE OFF bit-identical in all three modes whatever parameters 7-12 hold; LOOP
  1/16 x 16 step by step and, started at beat 2, on the beat; DEPTH 50 %; 8 and 32 steps; the edges (SMOOTH 0.5 ms: largest
  one-sample change 0.041, a hard gate 1.0); SWING 75 : 25; RETRIG and ONE-SHOT through the mixer's note hits on an
  instrument's insert (another instrument's note doesn't retrigger it); a song without `gateOn` and automating the mode
  give a plain TREMOLO sample for sample; v41 only with the song's switch; COMPAT-006 round trip.
- The five factory TREMOLO presets now list all 12 values (GATE OFF and the defaults; they play as before).
- Other skins: GATE, STEPS, SWING and SMOOTH appear through the shared parameter list (the classic layout puts TREMOLO in two
  columns); the step editor comes with POLAR's panels (IA-018).

## 3. Modulator capacity: 16, 32 or 64 (review s3)

`Tests/ModCapacityStudy.cpp`, built three times from the same engine source (`prv_modcap_16 / _32 / _64`,
`PRV_MOD_CAPACITY`; the product keeps 16) and run as `profile.modcap*` (the "profile" run, so natively at the next scheduled
build). Worst load: every modulator on with the heaviest settings (16-point MSEGs and DRAWN LFOs, ENVs, 32-step swung
steppers, followers, smoothed random), 8 routes each, half to plug-in parameters; typical: half on, 2 routes. Linux, this
cloud VM, one core, median of 3; `run()` plus the followers' listening to 16 tracks:

| | 16 | 32 | 64 |
|---|---|---|---|
| Song's MODULATION | 12.3 KB | 24.6 KB | 49.2 KB |
| The mixer's settings (copied by every MIXER undo step) | 101.9 KB | 114.2 KB (+12 %) | 138.8 KB (+36 %) |
| ModEngine | 15.2 KB | 16.7 KB | 19.6 KB |
| Routes | 128 | 256 | 512 |
| Worst, 48 kHz / 256: mean / p99 per block, CPU | 5.06 / 5.55 us, 0.095 % | 5.89 / 7.08 us, 0.110 % | 7.90 / 14.9 us, 0.148 % |
| Worst, 192 kHz / 32 (the most blocks a second) | 1.47 us, 0.88 % | 2.13 us, 1.28 % | 4.03 us, 2.42 % |
| Audio thread | no allocation; outputs finite, in range | same | same |

**Reading.** CPU is not the limit at any capacity (at most 2.4 % of one core in the hardest case; the followers' listening, which
doesn't depend on the count, is most of the cost at large blocks). The real costs of more are: the undo memory (each MIXER
step +12 KB at 32, +37 KB at 64), the MODULATION page and panels (16 rows today), and the **format**: the modulator's number and
the count are bytes (room for 255), but a song using numbers 17+ must be refused by builds that keep 16 - within v41 (not yet
released) that is a layout decision, not a new version, but it is still a format change needing approval. With six panel tabs
per device (LFO 1 / 2, ENV 1 / 2, FOLLOWER, STEP) and three slots per chain, a song with a few modulated devices can use 16.

**Recommendation (for the review and the owner; nothing changed): 32.** Twice the room for the new device modulation at
about 1.3 % of a core in the worst case and +12 KB per MIXER undo step; 64 costs three times the undo memory for room no
expected song needs. Until decided: 16, the device panels say when all are in use, never steal or overwrite an assignment
(review s3). Native figures at the next scheduled build.

## 4. Validation (Linux, Release, GCC, this cloud VM; not native)

- ctest: **37 tests** (33 before + `engine.modext` and `profile.modcap16 / 32 / 64`). The first full run passed 35; `engine.all`
  and `engine.studio` failed one existing check only - the factory TREMOLO presets listed 6 values where TREMOLO now has 12 -
  corrected (s2), and both then passed. Heritage `heritage.baseline` 152 / 152 renders unchanged. Output:
  evidence/tb6_2026-12-13/ctest_linux.txt.
- `prv_file_test` ALL PASSED (COMPAT-006 new; COMPAT-001 unchanged and passing).
- ui2_test **1151 / 1151 PASSED, exit 0** (Xvfb + openbox; 1144 + TB12's 7: TREMOLO's 10 controls at the standard size,
  none overlapping, the 32 steps not knobs, the mode and steps no target, LOOP / 32 texts, a new song's GATEs off until one is
  switched on, then v41). An earlier run of the same build, **while the before-shots' build compiled on both cores**, failed
  one existing timing check - "WORKBENCH: painting never holds the audio lock past 1 ms" at **4.043 ms** (1150 / 1151) - and
  passed on the idle machine; an environment-sensitive measurement, recorded here (its output was overwritten by the rerun).
- Screenshots (POLAR, `gui_audit` GA_TB6FX on the code before - `92dcc36` - and after): `evidence/tb6_2026-12-13/shots/`
  before_tremolo / after_tremolo at 1440 x 940 and 1280 x 800, after_tremolo_gate_loop_1440x940, tb12_tremolo_gate_polar.
- **ASan + UBSan** (Debug -O1, `-fsanitize=address,undefined`, UBSan halting on error): `PRV_ONLY=modext` (the modulation
  tests, the extension and the GATE) and `PRV_ONLY=studio` (studio effects, presets, modulation): 0 failed checks, **0
  sanitizer reports**; `prv_file_test` ALL PASSED, 0 reports. **Planted controls** (`PRV_PLANT_MODEXT`): `asan` - a read one
  point past a drawn shape's points - reported (AddressSanitizer heap-buffer-overflow at EngineTest.cpp:5690); `ubsan` - a
  signed overflow - reported. Evidence: evidence/tb6_2026-12-13/sanitizers.txt.
- **Not run:** TSan (the new code adds no thread: `noteOff` / `noteHit` are called where `noteOn` already is, `gateOn` is written
  under the processor lock as every mixer edit), native macOS / Windows, DSP-Lab.

## 5. Next (continuing, no decision needed)

1. WP8: POLAR device modulation panels (LFO 1 / 2, ENV 1 / 2, FOLLOWER, STEP; collapsible; views of the song's modulators,
   no stealing), the shape editor (MSEG / DRAWN) and the GATE's step editor; help for what they edit (WP13).
2. WP7 in the review's order with D3's parameter-specific smoothing (FILTER, AUTO-FILTER, MORPH first).
3. WP9-11 presets and browser; WP12 integration tests; the CP2 review s1's extra TABLE command coverage; sanitizers (TSan,
   full app); the consolidated candidate.

Decisions asked (do not block the work): the modulator capacity (s3: 32 recommended).
