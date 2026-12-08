# Engineering worklog

Newest last. Each entry: the issue IDs, what changed, how to check it, the numbers before and after. Commit hashes
are those on the `engineering-audit` branch.

## 1. G0 + G1: register, baseline, test integrity

**IDs:** PR-QA-004, NEW-002, PR-QA-005, PR-QA-006 (fixed); all 121 IDs given a disposition.

- **Register:** `register_data.py` → `ISSUE_REGISTER.md`, `issues.json`. 121 audit IDs (AUD 34, DSP 55, SW 7, QA 7,
  PERF 18) plus 2 new findings. Dispositions at this point: CONFIRMED 54, CONFIRMED-MEASURE 49, PARTIAL 5,
  NOT-REPRODUCED 3, NEEDS-RUNTIME 3, BY-DESIGN 9.
- **PR-QA-004 / NEW-002** (`Tests/EngineTest.cpp:4320`, `:7559`): `CHECK (x || true)` replaced by the real
  expectation. Probed values first (`NEBULA`, `isFlat() == false`), then a mutation run with wrong expectations:
  both checks FAIL ([evidence/qa004_mutation.txt](evidence/qa004_mutation.txt)). Scan for other tautologies: none.
- **PR-QA-005**: the analysis modes (`PRV_ONLY=renderwav|chain|alias`) go through `exportDir()` / `writeF32()`;
  failures print `FAIL` and exit 1. Unset → 1, missing → 1, unwritable → 1, good → 0
  ([evidence/qa005_qa006.txt](evidence/qa005_qa006.txt)).
- **PR-QA-006**: CTest registration (`engine.all`; `engine.helix|tg101|ring|studio` under label `quick`); CI runs
  ctest with JUnit output and uploads it. Mutation proof: `ctest -R engine.studio` → Failed with a wrong expectation,
  Passed when restored.
- **Check:** `ctest --test-dir build -L engine --output-on-failure` → all pass.
- **Compatibility:** test code and CI only; no product code changed.

## 2. The DSP laboratory and its baseline

**IDs:** PR-QA-001 (method), PR-QA-002 (in part: percentiles, allocations), PR-QA-003 (first matrix); measurements for
AUD-010, AUD-012, AUD-032, DSP-001, DSP-026, DSP-047, NEW-001; new finding NEW-003.

- `Tests/DspLab.cpp` → `prv_dsp_lab` (7 modes); `tools/dsplab/dsplab.py` (calibrate / analyze / compare). Design and
  conventions: [DSP_LAB.md](DSP_LAB.md).
- Calibration: 13/13 ([evidence/lab_calibration.txt](evidence/lab_calibration.txt)). One of my own expectations was
  wrong and the calibration caught it: a naive saw is only ~18 dB cleaner at 384 kHz than at 48 kHz, so higher rates
  are not an alias-free reference (exactly PR-QA-001); the check now tests the theory (6 dB per doubling) and every
  alias estimate carries its convergence.
- Baseline at the snapshot's DSP: [evidence/lab_baseline/REPORT.md](evidence/lab_baseline/REPORT.md) (+ JSON).
  Findings summarised in DSP_LAB.md.
- CTest: `lab.smoke`, `lab.calibrate` (label `lab`).
- **Compatibility:** new test target and tools only; no product code changed.

## 3. G2, part 1: event queues, NaN/Inf containment, allocation-free update(), song files, autosave

**IDs fixed:** PR-AUD-004, -005, -006, -007, -010, -015, -029, -030, -031; NEW-001, NEW-003; PR-SW-001, -002, -003, -004.

| change | where | evidence |
|---|---|---|
| Fixed-capacity event queue: stable insertion sort, release priority when full | `Source/engine/EventQueue.h`; 12 synths | lab rt: steady allocations 1500 → 0 (RAVE 2248 → 0); lab events: 9 synths stuck after 1500 events → 0 |
| Fixed key stack | `NoteStack` in EventQueue.h; Acid, Sub, Reese, Tg101 | engine `audit` unit checks |
| Drums: time-ordered queue, panic at its offset | DrumSynth.h/.cpp | engine `audit`: panic window silent, hits around it sound; backwards-queued hits identical |
| Compile-time tables (no first-use statics on the audio thread) | ChordTable.h (ROM/RAVE/MORPH), Grain scales, OsFilter taps | lab first-block allocations MORPH/ROM 62 → 0, RAVE 90 → 0 |
| update() without allocation | `BuiltinStateCache` (BuiltinSynths.h) in all 12 synths | lab rt: allocations on a settings change 6-9 → 0 |
| NaN/Inf containment | `Numeric.h`; MixerEngine::runInserts; PluginSynthImpl::render; processBlock (audio + CV) | engine `audit`: all 25 effects, NaN then Inf: output finite, still sounding |
| Song files | SongFile.cpp: bounded unpacking + magic first; lengths bounded by remaining bytes; finite CV/ROM floats | `prv_file_test` (new): **7 failures against the snapshot's SongFile.cpp, 0 now** ([before](evidence/file_test_before.txt), [after](evidence/file_test_after.txt)) |
| Autosave | `AutosaveFile.h` writeAutosave, used by Autosave.h | `prv_file_test` autosave cases |

**Compatibility.** All 150 spectra renders (10 synths x 3 notes x 5 rates, L+R) are **byte-identical** to the
baseline, and every block-size comparison still matches: the queue preserves the old order exactly. Song files:
nothing written changes; damaged files load where they loaded before, with bounded memory; a cut-short sample now ends
where the file ends instead of being zero-padded to its claimed length.

**CPU.** A/B against the snapshot (same harness built on both): no measurable change; 10 interleaved runs, median
ratios 0.92-1.06 ([evidence/ab_timing_g2.txt](evidence/ab_timing_g2.txt)). A first 4-run table suggested PAD/MORPH/ROM
were 14-26% slower; that did not survive 10 interleaved runs on this shared VM (+/-15% noise).

**A mistake caught by the tests.** My first PR-SW-002 fix evaluated "bytes remaining" and "read the length" as two
arguments of one call, so the order was unspecified (GCC evaluated the remaining-bytes first): it read 2 samples past a
cut-short file. The file test caught it; the length is now read first, on its own line.

**New gates.** ctest `engine.audit` (label quick), `files.robustness` (labels quick, engine), `lab.gate` (labels lab,
quick: fails if any synth or effect allocates in steady state or on a settings change, if any synth leaves notes
sounding after dense MIDI, if block sizes change the output, or if a new effect's dry path disagrees with its reported
latency). `ctest --test-dir build`: 10/10 pass ([evidence/ctest_g2.txt](evidence/ctest_g2.txt)). The app target builds.

## 4. G2, part 2: the processor's real-time contract

**IDs fixed:** PR-AUD-002, PR-AUD-016, PR-AUD-018.

- **PR-AUD-002**: `PaulaProcessor::processBlock` splits a host block longer than prepared into prepared-size pieces
  (`processChunk`), MIDI moved into a buffer sized in `prepareToPlay`.
- **PR-AUD-016**: `getStateInformation` packs the song without the audio lock on the message thread; elsewhere it copies
  under the lock and packs outside.
- **PR-AUD-018**: `history.clear()` runs after the locked part of `replaceSong`.
- **Test:** `Tests/ProcessorTest.cpp` → `prv_processor_test` (ctest `app.processor`): the real processor, headless.
  Run against the snapshot's PluginProcessor.cpp/.h (swapped in, then restored):
  [before](evidence/processor_test_before.txt) - the heap grew 196,608 bytes during an oversized block; the state save
  waited 1525 ms for a held lock. [After](evidence/processor_test_after.txt): 0 bytes, 34 ms, output identical to small
  blocks sample for sample. (An operator-new hook alone missed the snapshot's allocation - juce::HeapBlock uses malloc -
  so on glibc the test also checks `mallinfo2`.)
- **CI fix:** the previous push's Windows job crashed in `files.robustness` with no output: `Song` is 197,536 bytes and
  the file test keeps several on the stack, over Windows' 1 MB default. The three new test programs now get the same
  16 MB stack as `prv_engine_test`, and print unbuffered so a crash shows how far it got.

**CI** (run 46323636830, commit 9d78f0b): macOS universal and Windows x64 both green - `files.robustness`,
`app.processor`, `engine.all` pass on both.

## Next (in order)

(Updated after section 13.) Major DSP algorithm work is paused until DSP-Lab M2 is accepted and M3 begins; the three
G4 changes are held on `engineering/dsp-held` (section 13).

1. **Still open from G2:** PR-AUD-001 (field numbers from the lock report, then bound any holder it names).
2. Authorised features and confirmed reliability fixes as they come.

## 5. G2, part 3: plug-in MIDI and loading, Helix wavetables, the radio worker

**IDs fixed:** PR-AUD-009, PR-AUD-023, PR-AUD-027, PR-SW-006; new finding NEW-004 (fixed).

| item | change | evidence |
|---|---|---|
| PR-AUD-009 | hosted instrument MIDI through a fixed EventQueue, copied into a pre-sized MidiBuffer at render; future events kept | ProcessorTest + stand-in plug-in: [before](evidence/processor_test_aud009_before.txt) heap +15,408 bytes, a note at 600 delivered at 600 in a 512 block; [after](evidence/processor_test_after.txt) 0 bytes, no stuck notes, delivered next block at 88 |
| PR-AUD-023 | async plug-in completions: shared alive flag + per-slot generation; scan completion guarded | review (needs a real AUv3 to exercise) |
| PR-AUD-027 / NEW-004 | Helix table requests via atomics + try-locked mailbox + one shared dispatcher thread; no freeing on the audio thread; one consumer for the retired queue | lab rt (now counts frees and automates every parameter): HELIX audio-thread frees while automated 18 → 0 ([before](evidence/rt_automation_before.txt), [after](evidence/rt_automation_after.txt)); own-table tests pass |
| PR-SW-006 | radio fetches own their state and the network (shared), stop once the directory has gone | ProcessorTest: directory and network destroyed mid-fetch; the stuck fetch finishes safely |

The lab gate now also fails if any synth allocates or frees memory while automated.

## 6. G2, part 4: the audio lock (PR-AUD-001, in progress; PR-QA-002 for the lock)

- **Measured, not guessed:** `Diagnostics` now keeps a histogram of every audio-thread wait for the song lock (short
  ones included; before only waits over 1 ms were counted), and `PaulaProcessor::withLock` records each hold over
  0.5 ms with the caller's file and line (`std::source_location`). Both appear in the diagnostics report.
  ProcessorTest: 20 blocks → 20 entries; a 3 ms hold is reported at its exact line.
- **Long holders moved out**, found by scanning every `withLock` body (~300) for copies, loops, frees and computation:
  sample export (copied every instrument under the lock), chord conversion (copied all blocks), AUTO SLICE (ran the
  transient detector under the lock), STRETCH (copied the sample), and the places that freed the old sample under the
  lock (sample browser into GRANULAR / PAD, BOUNCE, RESAMPLE). Copies and computation now happen before the lock (the
  message thread is the only writer of the song, so reading it needs no lock), frees after it, swaps inside.
- **Still open:** real-world numbers from the new report (field data), then any holder it names. PR-AUD-001 stays open
  until then.

## 7. Upstream fixes (Choppage 0.17.3, Crafty Synth 0.22) synced; PHAT CRUSHER's latency (first of G3)

**IDs fixed:** PR-AUD-033, PR-DSP-043 (Choppage), PR-SW-007 (Crafty Synth), PR-AUD-012; NEW-005 recorded (measured,
not a problem at desktop speeds).

- **Choppage 0.17.3** (TwistedGenetics/Choppage `0442d41`): a full block's MIDI keeps its releases (desktop and MPC);
  stutter repeats keep exact time (1441 → 1431 samples for a case whose exact length is 1430). Core tests 170/170,
  MPC app 213/213. Synced with `tools/check_instruments.py --update choppage`; Paula's patched
  `ChoppageProcessor.cpp/.h` merged by hand (only the MIDI loop and the counter; Paula's embedding patches kept).
- **Crafty Synth 0.22** (TwistedGenetics/Crafty-Synth `e3303c7`), following that repo's rules: FM-1 path unchanged
  (`cr_wt_build`), hosts get `cr_wt_build_s` with their own scratch; host tests all ok; editor engine rebuilt;
  CHANGELOG, PORTS.md, VERSION. Synced with `--update crafty`.
- **PHAT CRUSHER** reports its 15 samples; the mixer now lines the other tracks up with it
  ([evidence/phatcrusher_latency_before_after.txt](evidence/phatcrusher_latency_before_after.txt): two clicks 15
  samples apart → one). The lab gate no longer lists it as a known gap.
- **Lab:** the rt mode also records the slowest block while every parameter is automated (CRAFTY's bank rebuilds:
  66-133 us worst, against 2667 us).

**CI** (run 46334876250, commit 47f38a7): macOS and Windows green. Choppage 0.17.3 and Crafty Synth 0.22 CI green in
their own repos.

## 8. G3: latency and timing - returns, bounces, one song position, synth latency, CRAFTY timing, plug-in buses

**IDs fixed:** PR-AUD-013, PR-AUD-024, PR-AUD-025, PR-AUD-019, PR-AUD-022, PR-AUD-028, PR-DSP-027, PR-AUD-032,
PR-AUD-026, PR-AUD-020.

- **Returns line up with the dry mix** (AUD-013): each return waits for the slowest, the dry sum waits for them; a
  send to a late return used to come out as a second click 15 samples on
  ([evidence/return_align_before_after.txt](evidence/return_align_before_after.txt)).
- **Bounces** (AUD-024/025): stems with FX are lined up with the master and the whole graph's delay comes off the
  start; the tail waits for a quiet second (cap 20 s) and the result says if it was cut; hosted plug-ins are told
  they're rendering offline. A 700 ms echo used to be lost (0.71 s bounce → 9.81 s)
  ([evidence/bounce_align_before_after.txt](evidence/bounce_align_before_after.txt)).
- **One song position** (AUD-019/022/028, DSP-027): the player works out the position (beats, tempo, playing) at
  the start of each chunk and gives it to the hosted plug-ins' play head and to every rack synth. The old play head
  was a sample count scaled by the tempo of the moment (2 beats out after one tempo change), one block ahead, and
  reset to 0 on every start; Helix counted its own beats and was always "playing".
- **Synths run at 4x report their delay** (AUD-032): measured on the filters - 11 samples (ACID, TG101, DRUM), 23
  (SUB, REESE: the DRIVE's oversampler) - so the samples on other tracks wait for them
  ([evidence/synth_latency_before_after.txt](evidence/synth_latency_before_after.txt)). RAVE and MORPH don't oversample.
- **CRAFTY on time** (AUD-026): the core renders only up to the next event, on its 4-frame step; onsets used to wander
  by 119 samples across a block, now 5, with bit-identical sound and the same CPU
  ([evidence/crafty_timing_before_after.txt](evidence/crafty_timing_before_after.txt)).
- **Plug-in buses** (AUD-020): main buses only, stereo or mono as the plug-in accepts; a keyed compressor no longer
  shuts on a silent sidechain, a 4-output instrument renders 2 channels, not 8
  ([evidence/bus_layout_before_after.txt](evidence/bus_layout_before_after.txt)).

**Compatibility:** no song or preset data changes. Timing moves only where it was wrong: songs with a late return,
PHAT CRUSHER, or these synths now line up (by at most 23 samples, 0.48 ms, for the synths); CRAFTY notes are up to
2.9 ms earlier (on time); bounces of echo tails are longer.

## 9. Crafty Synth 0.23 and Choppage 0.17.4; sanitizer and race runs; the last of G3

**IDs fixed:** PR-AUD-034 (Choppage), PR-AUD-021, NEW-006; PR-SW-005 verified (no defect) and held by a test.
PR-AUD-026 carried into Crafty Synth's own plugins.

- **Crafty Synth 0.23** (TwistedGenetics/Crafty-Synth `8e6baa1`, CI green, released): the AU / VST3 renders up to
  the next MIDI event on the engine's 4-frame step, as Paula's CRAFTY now does (onsets wandered by 119 samples
  across a block, now 5; sound bit-identical). The MPC already split its blocks at events, but each partial step
  ran the envelopes and LFOs a whole step: it now renders whole steps and carries the rest (a split chord differed
  by up to 275/32767, now bit-identical). Synced (pin only: the change is in the ports).
- **Choppage 0.17.4** (TwistedGenetics/Choppage `27de5ff`): ThreadSanitizer confirmed AUD-034 - the desktop
  plugin's audio thread read a break's content while the window replaced it. The engine now publishes each break's
  tempo; a new core test runs both threads together (`CHOP_TSAN=ON`): clean, where the old read gives one race
  ([evidence/choppage_session_race_before_after.txt](evidence/choppage_session_race_before_after.txt)). Synced;
  Paula's patched `ChoppageProcessor.cpp` merged by hand.
- **Sanitizers on Paula** ([evidence/sanitizers.txt](evidence/sanitizers.txt)): ASan + UBSan on the file, processor
  and engine tests - no reports. TSan on the processor test with a new stress section (the song played, edited
  under the lock and copied without it, copies packed on workers): no warnings; a planted unlocked write
  (`PRV_STRESS_RACE=1`) is reported, so the clean run means something. The one-writer rule is now written down at
  `PaulaProcessor::song`.
- **NEW-006:** the sanitizer build found GRANULAR's non-SMOOTH windows silent - GCC 13's shift / divide
  instrumentation miscompiled one line (no UB in it; release builds were right). Rewritten so every build agrees.
- **AUD-021:** a hosted instrument asked for more than it was prepared for now renders it all, in pieces
  ([evidence/oversized_instrument_block_before_after.txt](evidence/oversized_instrument_block_before_after.txt)).

## 10. The recorder's lock; CRAFTY's converter (first of G4); Crafty Synth 0.24 / 0.25, Choppage 0.17.5

**IDs fixed:** PR-AUD-017, PR-DSP-026, PR-DSP-034, PR-DSP-042, PR-DSP-039.

- **Recorder** (AUD-017): pressing RECORD held the audio lock while 115 MB was allocated and zeroed (12-89 ms: a
  dropout). The room is now made outside the lock and swapped in; stopping and taking the take only swap too, and
  the take keeps only its own length ([evidence/recorder_lock_before_after.txt](evidence/recorder_lock_before_after.txt)).
- **CRAFTY's 44.1 kHz to the song's rate** (DSP-026, Crafty Synth 0.24): the 4-point Hermite let bright partials'
  images fold back (48 kHz: -14 dBc at 18.9 kHz for a 15 kHz partial). A 64-tap windowed-sinc converter, shared with
  Crafty's own AU / VST3: other components below -106 dBc, flat to 18 kHz; the lab's alias estimate for CRAFTY at
  48 kHz went from -43 / -35 dBc to -96 / -106 dBc. It costs about 20 us per 128 samples and 34 samples of delay at
  48 kHz, which CRAFTY now reports ([evidence/crafty_src_before_after.txt](evidence/crafty_src_before_after.txt)).
- **Choppage 0.17.5:** ECHO glides to a new tempo instead of clicking (DSP-034); a slice never reads the next
  slice's samples (DSP-042). **Crafty Synth 0.25:** an imported wavetable with hard edges is no longer clipped when
  band-limited; factory banks bit-identical (DSP-039)
  ([evidence/upstream_dsp_034_042_039.txt](evidence/upstream_dsp_034_042_039.txt)).

## 11. G4: static-patch alias measurements; band-limited oscillators (MORPH, PAD, ACID, TG101)

**IDs fixed:** NEW-007 (found here). Measured: PR-DSP-002 (HELIX -68..-80 dBc), PR-DSP-015 (MORPH's formant limiter,
-46 dBc on a sustained C8), PR-DSP-003 / -024 / -028 (REESE, RAVE, SUB: clean on their defaults).

- **The lab's static patches** (`PRV_LAB_STATIC=1`): defaults with everything that moves or beats off, and a fourth
  note, so a row shows folding rather than character. Most rows the default patches couldn't classify now can.
- **What they showed:** the 2-point polyBLEP saws and pulses fold back 47-65 dB down on high notes - in MORPH and PAD
  at the song's rate, and still in ACID and TG101 at 4x. They now use the same minimum-phase band-limited step as
  Paula's own output (`BlepRing`): at 48 kHz, note 84, MORPH -47 -> -114 dBc, PAD -65 -> < -120, ACID -49 -> < -120,
  TG101 -62 -> < -120; same CPU, no allocation
  ([evidence/g4_oscillators_before_after.txt](evidence/g4_oscillators_before_after.txt)). A new engine test holds
  them below -90 dBc.
- **Next in G4:** MORPH's formant limiter (DSP-015: only on very high, boosted notes), then the effects (DSP-009
  DRIVE, DSP-013 MEGA FILTER, DSP-020 frequency shifter) with the same method.

## 12. G4: the effects measured; DRIVE's tanh at 4x

**IDs fixed:** PR-DSP-009. Measured: every built-in effect (table in
[evidence/g4_effects_drive.txt](evidence/g4_effects_drive.txt)).

- **Lab:** `fxspectra` runs a sine through each effect at its defaults at the five rates; the analysis is the synths'.
- **DRIVE** folded a driven high note's harmonics back (-60 dBc at its default on a 2.6 kHz sine at 48 kHz, -22 flat
  out). Its tanh now runs at 4x: -128 / -100 / -90 dBc at drive 0.3 / 0.5 / 1.0. CRUSH (bits, rate) stays at the
  song's rate on purpose. It now reports 23 samples of latency (lined up by the mixer, as PHAT CRUSHER's 15); it costs
  about 60 us per 128 samples.
- **Next:** TAPE ECHO, VAST, ENSEMBLE and ROTARY also fall with the rate like folding (-58 to -70 dBc at 2.6 kHz); the
  delays' and AUTO FILTER's gentle 6 dB-per-octave trend is their linear-interpolated reads and echoes arriving in
  the window, not folding.

## 13. Three DSP changes held (engineering/dsp-held); reference implementations restored here

Owner decision, 2026-11-30: the three DSP algorithm changes of G4 are held on branch `engineering/dsp-held` until
DSP-Lab M2 is independently accepted and M3 integration evaluates them. No further major DSP algorithm changes
until then; this branch continues with authorised features and confirmed reliability fixes only.

| Held change | Register | Option on the held branch | Reference restored here |
|---|---|---|---|
| Band-limited-step oscillators (MORPH, PAD, ACID, TG101) | NEW-007 (status HELD) | `PRV_DSP_BLEP_OSC` | 2-point polyBLEP (`Blep.h` / `Blep.cpp` and the four synths as at `a058327`) |
| CRAFTY through Crafty's `cr_src` | PR-DSP-026 (HELD) | `PRV_DSP_CRAFTY_SRC` | 4-point Hermite, `latency()` 0 (`CraftySynth.cpp/.h` as at `7bfa0d8`; the vendored `cr_src.c` stays in `third_party/crafty` but is not built) |
| DRIVE's tanh at 4x | PR-DSP-009 (HELD) | `PRV_DSP_DRIVE_OS4` | tanh at the song's rate, latency 0 (`Effects.cpp` `DriveFx` as at `e844420^`) |

- **This commit is the reference** the held changes are to be compared against. Its parent `2b594c2` is the base of
  `engineering/dsp-held` (CI run 46475646630: macOS and Windows engine tests passed, including the saw DC check).
- Kept here: everything else in the audit (reliability, real-time safety, timing, latency), the lab's static-patch
  and `fxspectra` modes, the evidence files (they record the measurements of the held changes), and the upstream
  Crafty Synth 0.25 / Choppage 0.17.5 code synced earlier (released upstream; their status is the owner's to decide).
- Tests taken back with the code: `testAuditBandLimited`, `testAuditDriveFolding`, the two-rate
  `testAuditCraftyTiming` (back to its 48 kHz form, spread <= 5), `testOnOff`'s latency allowance.
- On the held branch each change builds on or off by itself, and all three off renders the same as this commit
  (checked file by file on the lab's spectra: 200 synth and 250 effect renders identical; each change alone alters only
  its own synths or effect - [evidence/dsp_held_equivalence.txt](evidence/dsp_held_equivalence.txt)). Its documentation:
  `docs/engineering/DSP_HELD.md` there (what each does, benefits, disadvantages, files, the DSP-Lab measurements each
  needs). Engine tests here: ALL PASSED.

## 14. Interim reliability review (no DSP algorithm changes)

Owner's interim instructions, 2026-11-30: reliability, stability and preparation for independent DSP testing until
DSP-Lab M2 is accepted and M3 begins. Every finding below was reproduced before it was fixed. The tests show the
failure with the change reverted. None of the changes alters the sound of a valid song; only damaged input or
out-of-contract input behaves differently.

**New tests**
- **ProcessorTest RT-SWEEP** runs the real `PaulaProcessor` with a 16-track song. The song uses all 13 built-in synths,
  two sample instruments, all 26 built-in effects on the track inserts, sends, the sidechain duck and tempo changes.
  - Over 30 s it varies the block size: 1-16 samples, 1-256, exactly 256, and oversized 2048 blocks.
  - It sends live notes, controllers, pitch bend and 40-byte System Exclusive messages.
  - Every 40 blocks the transport stops, starts or jumps.
  - From 4 s in, NaN and Inf samples are mixed into the input.
  - It counts four things on the audio thread from the very first block: operator new and delete, C malloc / calloc /
    realloc / free, and pthread mutex and read-write locks. It also checks every output sample is finite.
  - Planted controls prove each counter works. The lock and malloc counters are glibc-only (Linux); macOS and Windows
    CI run the operator new / delete and finite checks.
- **ProcessorTest RT-003** checks that a note-off placed past the end of an oversized block still ends the note.
- **FileTest COMPAT-001** reads `Tests/data/golden_v37.prv` and checks it is the song that wrote it.
- **FileTest NEW-017** checks the loop overflow from damaged files (below).
- **FileTest CRASH-001** fuzzes song files and plays every one that still reads. The damage is random bit flips,
  wrong 32-bit counts and lengths, cutting the file short, and inserting junk bytes. Each damaged file that reads plays
  0.2 s through a Player, with its built-in synths and effects.

| Item | Found by | Before | After | Change |
|---|---|---|---|---|
| NEW-008 | RT-SWEEP | 7 allocations in block 0 (modulation tables built on first use) | 0 from block 0 | `ModEngine::prepare` builds them |
| NEW-009 | RT-SWEEP (C allocator count) | one malloc + one free per SysEx message (111 / 111 in 10 s) | 0 / 0 | SysEx passed from the buffer's bytes |
| NEW-010 | RT-003 | note-off at 2048 / 5000 in a 2048 block: still sounding (152 / 146; held 178) | 29.6 / 29.7, as at 2047 | events clamped into the block before splitting |
| NEW-017 | CRASH-001 under UBSan | damaged loop kept (start 2028773612, length 686575852, looped) | cleared (0, 0, not looped) | `isLooped` adds in 64 bits |
| NEW-014 | review | no file from any earlier writer in the tests | v37 frozen (read, written again, byte-identical) | `Tests/data/golden_v37.prv`; v1-v36 outstanding |
| NEW-015 | review | only the audited fields tested | the fuzz above, in CI (400 rounds) | test only |

**Found, not changed**

These are confirmed but need the owner's decision: NEW-011 (a failed autosave is retried only after the next edit),
NEW-012 (recovery never offers the spare autosave), NEW-013 (an earlier session's autosave can be offered), and NEW-016
(MIDI notes below C-1 fold onto one note).

**Checked and clean**
- LeakSanitizer (preloaded into the release binaries; a planted leak is reported) on the whole engine suite and the
  file tests: no leaks.
- No mutex or read-write lock is taken on the audio thread in the sweep. The only audio lock is the documented SpinLock
  (PR-AUD-001).

**Classification**

`STATUS_REGISTER.md` puts all 138 items in the six classes the owner asked for. It is generated by `register_data.py`,
and `issues.json` gains `class` and `class_note`.

**Documentation for M3**

`HEADLESS_TESTING.md` is the inventory; `DSPLAB_M3_PROPOSAL.md` is the proposal (not implemented, no other repository
touched).

**Evidence:** [evidence/rt_sweep.txt](evidence/rt_sweep.txt), [evidence/file_fuzz.txt](evidence/file_fuzz.txt).

## 15. COMPAT-001 on macOS: the cause found, the strict check restored

The macOS-only failure of the first COMPAT-001 (CI 46529363326) was investigated instead of left to the revised
round-trip check:
- **Cause:** clang on Apple Silicon fuses `a * b + c` (FMA) by default, and the test's own send values (`0.5f - 0.03f * t`)
  are that shape. Five of twelve values change in the last bit.
- **Reproduced on Linux:** the test alone, and then the whole engine, were built with `-mfma -ffp-contract=fast`. The
  built song differed from the frozen file at the same size.
- **Fixed:** with exact binary-fraction values, both the fused and the normal build write the frozen bytes.
- **The engine's own song defaults** were not affected by FMA. Apple's libm is not covered by this experiment; the
  restored check runs on macOS in CI and prints the first differing byte if a libm-computed default differs.

COMPAT-001 now checks both semantic and byte-level compatibility (frozen file read and re-written: identical) and
same-song-same-bytes on every platform. `golden_v37.prv` was rewritten with the exact values; it was one day old and
never released. Evidence: [evidence/golden_crossplatform.txt](evidence/golden_crossplatform.txt).

The autosave retry proposal (NEW-011) is in the register, for review before implementation.

## 16. Autosave: bounded retries, nothing lost on a failed write, recovery from the spare, earlier sessions labelled

Owner approval, 2026-12-01: NEW-011, NEW-012 and NEW-013.

**The write (`Source/AutosaveFile.h`)**

Before this change, `juce::File::moveFileTo` and `copyFileTo` deleted their target before writing it. A failure in
the middle could therefore lose the spare, or briefly leave no newest autosave.

The write now:
1. Flushes the new song to a temporary file and reads it back as a song.
2. Finishes any spare copy an earlier write left waiting.
3. Copies the newest autosave for the spare, but only if the newest still reads as a song.
4. Puts the new song in place with one atomic rename.
5. Only then replaces the spare with one atomic rename.

If step 5 fails, the new song is already saved. The old newest is kept as `autosave-previous.tmp`: recovery offers it,
and the next write finishes the job.

Tests make all 8 steps fail by injection, plus two real failures. After each failure the newest and the spare are
unchanged and no temporary file is left. One PR-SW-004 check changed: with the spare's place blocked, the new song is
now saved and the old newest is kept for recovery, instead of the whole write failing. The test's promise is unchanged
and still checked: the last good autosave survives.

**Retry, status and recovery (`Source/Autosave.h`, `PluginEditor`)**
- A failed write is retried after 10, 30 and 60 s, then every 120 s, one write at a time.
- After two failures in a row the status line names the step that failed. It says "AUTOSAVE WORKING AGAIN" once a
  write succeeds.
- Nothing is written while the crash question is open.
- If the newest autosave doesn't load, the editor offers the next candidate.
- Autosaves from another session are labelled "FROM AN EARLIER SESSION".
- All of this runs on the message thread and the autosave worker thread. A playing audio thread, tracked for the whole
  test, showed 0 allocations, frees, C-allocator calls and mutex locks.
- The recovery dialogue itself is not driven by an automated test; its logic is tested at the data level.

**Golden file**

The original fixture from `6bfbba0` is kept as `Tests/data/golden_v37_original_6bfbba0.prv`, as historical evidence,
SHA-256 `2ae98d40acea3fd6e2f3c30d07ac86e55b126a853a41ac9bd683f695f540b16c`. The current fixture is `golden_v37.prv`,
SHA-256 `c25d7ca53c6b708a8244cc4172ec6a8ba95c23e3d354d3384292a5b59f1d9ae9`.

**Evidence:** [evidence/autosave_faults.txt](evidence/autosave_faults.txt). Suite: `ctest -L 'engine|quick|lab'`, 11 of
11 passed.

## 17. Engineering integration and DSP validation (Phases A–I)

**IDs:** NEW-018 (found and corrected), PR-AUD-008 (corrected), PR-AUD-018 (test added), test links for 13 corrections.

- Upstream instruments verified file-identical to their pinned commits (`tools/verify_instruments.py`); CRAFTY 0.25,
  CHOPPAGE 0.17.5, HELIX 0.5.5. `prv_instrument_test` (ctest `instruments.integration`) 25 / 25; 22 / 22 under ASan + UBSan
  and TSan. `main` fails 8 of the 25 checks. Details: INSTRUMENT_INTEGRATION_REPORT, DSP_VALIDATION_REPORT,
  REGRESSION_TEST_REPORT.
- **NEW-018** (`1306a01`): CRAFTY's arp / sequencer followed the host block size after PR-AUD-026; `arpCap()`
  stops chunks before the next step. C6b bit-identical at every block size.
- **PR-AUD-008** (`a65e015`): delay compensation's clamp counted and reported in DIAGNOSTICS; EngineTest
  `testLatencyOverLimit`.

## 18. NEW-019: Save / Save As could delete the song it replaced (P0)

`4a7ced2`. `moveFileTo` deletes its target first; a refused move lost the song. `saveSongFile`: write, flush, read back,
replace in one rename; the old file is kept on any failure. FileTest NEW-019 injects a fault at each step.

## 19. Private Beta 1 (instruction of 1 December 2026)

**IDs:** NEW-020, NEW-021 (found and corrected, P0); PR-AUD-001 (measured; beta impact proposed P2).

- **Journeys and fixtures** (`46b73ab`, `74c4a91`): `Tests/JourneyTest.cpp` (`beta.journeys`): four genre projects from
  synthetic material, each opened, played, saved, closed, reopened (playback bit-identical), rendered twice (byte-identical),
  autosaved and recovered; integrity cases; stress (4 rates × 5 buffers, random blocks, live rate changes, transport, reloads,
  long samples). 61 / 61. One real owner project (format v32) runs end to end via `PRV_OWNER_PROJECT` (not committed).
- **NEW-020** (`71f1f50`): a cut-short `.prv` opened silently and SAVE wrote the fragment over it. The zlib trailer
  (Adler-32) is now checked; such a file opens flagged, with a note, as an unsaved song. FileTest NEW-020: 412 cut files,
  0 silent (before: the 10 / 50 / 90 % cuts opened silently — `evidence/beta_2026-12-01/new020_before.txt`).
- **NEW-021** (`f80e4b4`): samples over 2^24 frames (5-minute takes / bounces at ≥ 88.2 kHz) reopened cut and the rest of
  the song misread. Reader bound raised to 2^27; saves and autosaves check the shape of what reads back.
- **Build identity** (`d809f2b`): DIAGNOSTICS shows version, label and commit.
- **PR-AUD-001** (`44643d4`): 60-minute real-time soak with editing and autosave; control and replay runs. Longest
  audio-thread wait 1.57 ms; CPU-time spikes shown to be the VM. REALTIME_SAFETY_REPORT.
- **Audition package**: CRAFTY presets 56–63 from `main` and this branch; measured differences.
- **Release branch** `release/private-beta-1` from `44643d4` + `d07652b` (label `beta.1`). CI artifacts only.
- Suite at `f80e4b4`: ctest 13 / 13.

## 20. Controlled Beta Programme (instruction of 1 December 2026, evening)

- Baseline confirmed: `release/private-beta-1` @ `a9ab385` untouched; register 142 / 72 confirmed defects / 63 corrected / 9 open /
  61 awaiting verification / 2 needing linked tests (as the instruction states).
- `ad0d040` beta coexistence: autosaves per build label. `4c6c324` GOVERNANCE (owner's public-repository decision, Beta 1 freeze),
  feedback register (JSON + generator / checker; no entries), BETA_COEXISTENCE.
- `982a701` NEW-020 extended to autosave recovery. P0_PROJECT_INTEGRITY_VERIFICATION dossier for NEW-019/020/021.
- `277598e` CPU-time overruns profiled: 69 slower processor (calibration loop), 21 thread not running, 24 unexplained.
- ctest 13 / 13 at `982a701` (`evidence/controlled_beta_2026-12-01/ctest_full.log`).
- GUI (`gui/mutator-polar`): `942d37c` UI-4 first increment — 13 synth pages modern; 273 retro-skin shots identical; owner sheet for UI-2.

## 21. Beta 1.1 GUI Preview and the Accelerated Parallel Development Programme (1–2 December 2026)

- Integration branch `integration/beta-1.1-gui-preview`: `bfbdfb1` merges `gui/mutator-polar` `942d37c` into `engineering-audit`
  `455db86` (no conflicts; the GUI branch touches no engine or file-format file).
- `ba779fa` inaccessible controls fixed first: MORPH / GRAIN controls cut off under MUTATOR / POLAR at 1280×800 and 1440×940 (12
  outside the page). A modern synth page that can't fit beside the side panels takes the window's width on that tab. ui4_shots
  extended (page measured per tab, drum voice groups, conditional states); `chop_shots` + `compare_chop.py` added; `PRV_DEV_FAST`.
- Tier 4 on `ba779fa`: ctest 14 / 14 (incl. `heritage.baseline`), ui2_test 120 / 120, ui4_shots 39 / 39 × 9, retro shots 273 / 273
  identical, CHOPPAGE 23 / 23 identical to Beta 1, soak 10 min passed (74 wall-clock misses, 1 over in CPU time — reported).
  CI run 46770629250 green on macOS and Windows.
- Release branch `release/beta-1.1-gui-preview` = `ba779fa` + `6fe0f3c` (label `beta.1.1`). GOVERNANCE: the Beta 1 maintenance
  label becomes `beta.1-fix.N` (branch `release/private-beta-1-fix`) so `beta.1.1` names this preview.
- `release/private-beta-1` still at `a9ab385`.
- Heritage skins: architecture planned (PARALLEL_PROGRAMME §7); blocked on the approved mockups, which did not arrive.

## 22. Beta 2 checkpoint 1 (2 December 2026)

- Start `912c97e`. `reliability/beta-2` `0c8cba8`: NEW-022 corrected (ctest `app.new022`), PR-AUD-001 rank 1 narrowed (render / bounce /
  resample copy the song outside the lock, PR-SW-005 rule). `gui/beta-2` `eb25c0e`: tooltips on every synth control (modern and
  heritage skins only). Integration `573869b`: ctest 15 / 15, heritage 152 / 152 unchanged, ui2 120 / 120, ui4 52 / 52 × 5 skins,
  CHOPPAGE 25 / 25, CI 46798863739 green. Record: BETA_2_CHECKPOINT_1.md.

## 23. Beta 2 checkpoint 2 (2 December 2026) — response to review checkpoint 1

- NEW-025 (WAV export: failed writes reported as done, the earlier file replaced): reproduced on a real full disk, corrected
  (`8a6829e`). NEW-024 researched (MOD format / Paula hardware), proposal trialled and reverted, owner decision (`c8e1ae2`).
- PR-AUD-001 rank 2 corrected (opening a song: audio wait 2.6-2.8 ms -> below 1 ms); PR-AUD-018 study: preemption, threshold kept
  (`52568f5`). CI runs `ctest -L profile` on macOS and Windows: rank 1 and 2 confirmed natively (run 46880450188).
- GUI (`554e812`): modern dialogs and menus with keyboard; mixer and effect tooltips; sample editor tags; 52 full-size review shots.
- CI (`b63c069`): builds at checkpoints only (integration / release / main / tags), docs-only commits skipped, superseded runs cancelled.
- Integration `f8381a6`: ctest 15 / 15, heritage 152 / 152, ui2 147 / 147, ui4 52 / 52 x 15, retro 210 / 210, CHOPPAGE 25 / 25, CI green.
  Soak: the first 60-minute run was cut at minute 36 by a VM restart (not the app); rerun. Record: BETA_2_CHECKPOINT_2.md.

## 24. Private Beta 2 candidate (2 December 2026)

- Owner direction (18:46): proceed; Heritage skins included as provisional for evaluation; no further cosmetic work before packaging.
- `gui/beta-2` `3d828a0` (sample editor tooltips, tooltip coverage test). Integration `40489f9`: ctest 15 / 15, heritage 152 / 152,
  ui2 160 / 160, ui4 52 / 52 x 15, retro 210 / 210, CHOPPAGE 25 / 25. Release-settings 60-minute soak passed (34 CPU-time overruns;
  Beta 1: 16-20) - reported. PB-001 (WAV export) entered in the feedback register.
- `release/private-beta-2` `17dfb6e` (label `beta.2`): CI 46951082960 green, packages recorded in PRIVATE_BETA_2.md.
- CI note: the integration push of `40489f9` also started a build (46952230575) - one more run than intended; from now a candidate's
  integration commit is pushed together with its release branch only when its own build is wanted.
- `release/private-beta-1` `a9ab385` and `release/beta-1.1-gui-preview` `6fe0f3c` unchanged; nothing merged into main.

## 25. Beta 3 checkpoint 0 (8 December 2026)

- Beta 3 Engineering Handover received. Baseline preserved (`release/private-beta-2` `17dfb6e`); Beta 3 starts from `4f3c585`.
- Feedback register: PB-002...006, PG-001...012, PF-001...016 entered under their own identifiers (33 items; the handover says 32 -
  queried). Bugs "Reproduction pending", requests "Triaged". The owner's own wording was not supplied: entries quote the handover.
- BETA_3_PLAN.md: branches, work packages and file ownership, dependencies, priorities, proposed scope, decisions, test plan, CI plan.
- Branch `b3/planning` (no CI). No code changed, no build run.

## 26. Beta 3 checkpoint 1 (8 December 2026)

- A (`c3e86e2`): PB-002, PB-004, PB-005 / 006 each reproduced with a test, then corrected. B (`3303c90`): PB-003 reproduced;
  PF-008, PG-008, PG-011, PG-012. `integration/beta-3` created on `3303c90`: ctest 18 / 18, heritage 152 / 152, ui2 205 / 205,
  ui4 52 / 52, CHOPPAGE 25 / 25, retro 210 / 210. No GitHub build. Record: BETA_3_CHECKPOINT_1.md.
- A second agent was started and stopped at the owner's request (no changes made).
