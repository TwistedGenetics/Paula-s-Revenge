Eight audit reports consolidated \| Revision 1.0 \| 29 November 2026

Repository: [[TwistedGenetics /
Paula-s-Revenge]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge)

Baseline snapshot: e9348ec2723df1138a1425829bb9d2944d6b3e27

Prepared as an independent, read-only engineering brief for Claude Code.

# Executive summary

The application has a substantial C++/JUCE audio engine, built-in
instruments and effects, external plugin hosting, vintage sample
processing and a significant existing test suite. Its existing
bandlimiting, oversampling, latency compensation and diagnostics are
valuable foundations. Prioritise real-time safety, timing, project
reliability and independent measurement before optional sound-quality
changes.

  -----------------------------------------------------------------------
  Register                            Items
  ----------------------------------- -----------------------------------
  Audio engineering (AUD)             34

  DSP quality (DSP)                   55

  Software reliability (SW)           7

  Quality assurance (QA)              7

  Performance (PERF)                  18

  Total                               121
  -----------------------------------------------------------------------

Scope caveat: 121 investigation items are not 121 confirmed defects.
This document consolidates earlier static source observations and
proposals; no build, audio rendering, runtime tests, benchmarks or
listening tests were performed. No repository changes were made. Some
line ranges are indicative and must be reconciled with the actual
source. External bibliography links are included but not all have been
freshly verified. Phase 8 independent verification of fixes remains
pending.

# 1. Engineering strategy

Read the entire document before implementation. Establish the current
commit and compare it with the pinned audit snapshot. Do not assume
every observation remains current. Preserve project/preset
compatibility, musical character and original embedded firmware
behaviour. Separate clean modern processing from intentionally coloured
Paula, S950, Amiga and Akaizer modes.

  -----------------------------------------------------------------------
  Audit report                        Scope
  ----------------------------------- -----------------------------------
  1                                   Architecture, initial locking and
                                      allocation risks

  2                                   Synths, oversampling, sampler and
                                      return latency

  3                                   Effects, filter mathematics,
                                      dynamics and metering

  4                                   Concurrency, recording, project
                                      files, plugin hosting and bounce

  5                                   CPU, memory, SIMD and profiling

  6                                   Measurement laboratory and test
                                      infrastructure

  7                                   Individual processor review and
                                      validation

  7B                                  Choppage, embedded Crafty and
                                      remaining studio effects
  -----------------------------------------------------------------------

## Implementation gates

  -----------------------------------------------------------------------
  Gate                                Required outcome
  ----------------------------------- -----------------------------------
  G0 --- Baseline                     Map actual code, reproduce build
                                      and tests; freeze reference presets
                                      and deterministic fixtures.

  G1 --- Test integrity               Fix false-pass assertions,
                                      measurement export errors and CI
                                      failure propagation.

  G2 --- Safety                       Address blocking locks,
                                      allocations, lifetime risks, parser
                                      and autosave defects.

  G3 --- Timing                       Validate MIDI ordering, PPQ, plugin
                                      buses, compensation, offline and
                                      stems.

  G4 --- DSP                          Measure all processing stages,
                                      prioritise unwanted aliasing and
                                      rate consistency.

  G5 --- Performance                  Profile release builds; optimise
                                      only demonstrated hotspots.

  G6 --- Compatibility                Regression, listening, embedded
                                      compatibility and migration review.

  G7 --- Release                      Independent verification, sanitizer
                                      runs, soak, reproducible artifacts
                                      and approval.
  -----------------------------------------------------------------------

For each issue: confirm/reject against current source; document exact
file/function, reproduction, severity, root cause, fix, research,
baseline and post-change metrics, compatibility, regression test and
reviewer sign-off. Do not implement a monolithic rewrite. Use small
reviewable commits.

## Priority definitions

H = investigate early; potential correctness, stability or major
sound-quality impact. M = scheduled investigation or optimisation. L =
optional enhancement or lower-confidence/low-impact candidate.
Priorities are editorial recommendations, not measured severity. All
entries are OPEN / unverified at runtime. Observed code patterns are not
necessarily proven runtime failures.

# 2. Independent DSP laboratory

Extend the existing prv_engine_test target and PRV_ONLY modes rather
than discarding them. Use a headless C++ production-DSP render harness
with independent Python/NumPy/SciPy measurement tools. Register
deterministic tests in CTest/CI; run extended analysis, fuzzing,
sanitizer and performance jobs separately.

  -----------------------------------------------------------------------
  Measurement group                   Required tests
  ----------------------------------- -----------------------------------
  Spectral                            Frequency/phase/group delay,
                                      impulse, THD, THD+N, IMD, alias
                                      energy, noise, DC, dynamic range

  Synthesis                           Pitch, waveform harmonics,
                                      wavetable scanning, mip
                                      transitions, FM/PM, sync, unison,
                                      envelope, voice stealing

  Processing                          Filter stability, reverb RT60 and
                                      decay bands, delay timing, dynamics
                                      transfer curves, automation,
                                      stereo/mono

  System                              Latency, bypass/null, MIDI offsets,
                                      block/rate consistency, true peak,
                                      loudness, numerical safety, soak,
                                      CPU
  -----------------------------------------------------------------------

## Reference and signal methodology

Generate coherent sines, impulses, amplitude steps, log sweeps, two-tone
(19+20 kHz where Nyquist permits; 60 Hz+7 kHz), multitone, bandlimited
waves, seeded noise, correlated/anti-phase stereo, silence,
near-denormals and controlled invalid samples. Define amplitude, phase,
duration, sample rate and seed. Use licensed musical fixtures for
Amen/Apache-style breaks, reese, acid, pads and dense jungle
arrangements.

Validate FFT scaling, window coherent gain, equivalent noise bandwidth,
leakage, DC/Nyquist bins, one-sided scaling and RMS/peak conventions.
Use analytical references or progressive higher-rate renders
(48/96/192/384/768 kHz where supported), independently filtered and
aligned. Establish convergence; do not assume 192 kHz is alias-free.
Stochastic or modulated outputs require statistical or model-aware
comparisons, not blanket classification of nonharmonic energy as
aliasing.

## Test matrix and proposed acceptance criteria

  -----------------------------------------------------------------------
  Dimension                           Initial engineering target (not an
                                      industry mandate)
  ----------------------------------- -----------------------------------
  Rates / blocks                      44.1, 48, 88.2, 96, 176.4, 192 kHz;
                                      blocks 1--1024 plus
                                      irregular/oversized where
                                      supported.

  Transparent gain / pitch            ±0.01 dB; ±0.1 cent, where
                                      applicable.

  Timing / latency                    Exact intended MIDI sample; integer
                                      reported latency agrees with
                                      measurement; document fractional
                                      delays.

  Bypass / null                       Bit-exact where appropriate;
                                      deterministic transparent residual
                                      below −120 dBFS where practical.

  HQ SRC                              Defined passband ripple \<0.01 dB;
                                      stopband ≥100 dB as design targets.

  Clean oscillator                    Investigate −90 dBc unwanted energy
                                      under defined conditions; adapt for
                                      modulation and character.

  Real-time                           Zero steady-state internal heap
                                      allocation and blocking; zero
                                      overruns under specified workload.

  Stability                           No invalid output; 24-hour soak;
                                      robust recovery and project
                                      parsing.
  -----------------------------------------------------------------------

Measure both stereo channels, multiple pitches and amplitudes, factory
and extreme presets. Report actual bandwidth, units, tolerance and
conditions. Preserve intentional distortion, noise and vintage aliasing.

# 3. Processor validation inventory

  -----------------------------------------------------------------------
  Processor                           Specialist validation
  ----------------------------------- -----------------------------------
  Helix / Crafty                      Table import, frame interpolation,
                                      mip crossfades, FM/PM/sync, warp,
                                      transport, table ownership; Crafty
                                      fixed-rate SRC and embedded math.

  Reese / Rave                        Unison, phase, sub stability,
                                      drive, PWM, hoover, stereo mono
                                      compatibility.

  Acid / TG101                        Ladder reference, resonance,
                                      accent/glide, self-oscillation,
                                      post-decimation protection.

  Sub / Morph                         20--100 Hz purity, morph harmonics;
                                      formant accuracy and
                                      serial/parallel phase.

  Pad / ROM                           Layer scaling, sample
                                      interpolation, tuning, voice
                                      stealing, stereo and envelope
                                      timing.

  Granular / Choppage                 Grain windows, overlap, pitch,
                                      reverse, live wrap, slice
                                      isolation, stutter, onset
                                      precision/recall, vintage time
                                      stretch.

  Drum 808 / 909                      Kick pitch decay, snare
                                      tones/noise, clap burst,
                                      hats/choke, cymbal aliasing, event
                                      order and latency.

  MegaFilter / MorphFilter /          All models, cutoff/Q, phase,
  AutoFilter / EQ                     transitions, stability, nonlinear
                                      solver and modulation.

  Vast / Space / Rooms / Spring /     Impulse, Schroeder decay, RT60
  standard reverb                     bands, diffusion, stereo, shimmer,
                                      dispersion, freeze and feedback.

  Tape / Dub / BBD / MultiTap /       Tap timing, fractional delay,
  standard delay                      wow/flutter, feedback, bandwidth,
                                      mono input and latency.

  Ensemble / Chorus / Dimension /     Modulation accuracy, dry/wet
  Flanger / Phaser / Rotary / Tremolo alignment, notch/crossover,
                                      sidebands, stereo and mono.

  Frequency Shifter / GrainFx         Hilbert quadrature, sideband
                                      rejection, foldback, pitch and
                                      window overlap.

  Drive / PhatCrusher / Compressor /  Transfer function, THD/IMD,
  limiter                             aliasing, dynamics timing, true
                                      peak, latency and overload.
  -----------------------------------------------------------------------

## Performance and verification

Benchmark empty, 8/16-track samples, maximum Reese/Helix/Pad/ROM voices,
reverbs, PhatCrusher, modulation, external latency, recording, autosave,
dense automation and extended playback. Record mean/max/p95/p99/p99.9
callback times, deadline misses, lock waits, allocations, peak
polyphony, per-processor CPU and memory. At 48 kHz/128 samples the
deadline is 2.667 ms; proposed mean \<50%, p99 \<75% and stress \<90% of
deadline with zero overruns under stated workload.

Use release builds for performance; ASan, TSan and UBSan separately for
correctness. Fuzz project parsing. Store commit, compiler, architecture,
sample rate, block size, seed, parameters, reference and measured
results in JSON/CSV plus readable reports and audio fixtures. Use
level-matched blind listening as a supplement. Do not claim heard
differences without actual listening.

# 4.1 Audio engineering register

All items open; validate against current source before changes. Research
index: R1, R2, R3.

## PR-AUD-001 \| Blocking audio callback spinlock

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/PluginProcessor.cpp#L473-L475]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginProcessor.cpp#L473-L475)

**Observation / risk:** Blocking lock in processBlock; GUI contention
can miss deadlines.

**Proposed correction:** Publish immutable state and bounded commands;
defer reclamation.

**Validation:** Stress GUI edits during playback; measure lock waits and
deadline misses.

## PR-AUD-002 \| Callback heap allocation

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/PluginProcessor.cpp#L440-L447]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginProcessor.cpp#L440-L447)

**Observation / risk:** Unexpected block sizes allocate scratch buffers.

**Proposed correction:** Preallocate or process bounded chunks.

**Validation:** Allocation instrumentation with irregular and oversized
blocks.

## PR-AUD-003 \| Acid post-decimation protection

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/AcidSynth.cpp#L106-L123]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/AcidSynth.cpp#L106-L123)

**Observation / risk:** Nonlinear soft protection after oversampling can
fold harmonics.

**Proposed correction:** Compare oversampled protection or ADAA;
preserve headroom.

**Validation:** Overload sine and two-tone spectra against converged
reference.

## PR-AUD-004 \| Acid MIDI capacity mismatch

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/AcidSynth.cpp#L94-L146]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/AcidSynth.cpp#L94-L146)

**Observation / risk:** Reserve 256, accept 1024; reallocation possible.

**Proposed correction:** Fixed-capacity event queue with critical
release priority.

**Validation:** Dense MIDI and overflow; zero allocations and stuck
notes.

## PR-AUD-005 \| Acid held-note storage

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/AcidSynth.cpp#L195-L210]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/AcidSynth.cpp#L195-L210)

**Observation / risk:** Held-note vector can grow beyond 32 reserved
entries.

**Proposed correction:** Bound storage for supported notes and channels.

**Validation:** Hold \>32 notes, release in varied order, check
allocation.

## PR-AUD-006 \| Acid stable sort

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/AcidSynth.cpp#L219]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/AcidSynth.cpp#L219)

**Observation / risk:** stable_sort may allocate temporary storage.

**Proposed correction:** Allocation-free stable ordering.

**Validation:** Equal-offset events and dense queues; instrument
allocation.

## PR-AUD-007 \| Lazy FIR initialization

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/Oversample.h#L21-L42]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Oversample.h#L21-L42)

**Observation / risk:** Static coefficients may initialize on first
audio use.

**Proposed correction:** Warm up before callback or use constexpr
coefficients.

**Validation:** Measure first-note latency and initialization
allocation.

## PR-AUD-008 \| Latency clamping

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/Mixer.cpp#L32]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Mixer.cpp#L32)

**Observation / risk:** Reported slot latency clamped to maximum.

**Proposed correction:** Negotiate supported capacity off-thread; warn
if exceeded.

**Validation:** Mock plugins below, at and above limit; impulse
alignment.

## PR-AUD-009 \| External MIDI buffer growth

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/PluginHost.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginHost.cpp)

**Observation / risk:** Reserved buffers may grow under heavy traffic.

**Proposed correction:** Bound or preallocate event storage and document
overflow.

**Validation:** Dense MIDI and automation allocation test.

## PR-AUD-010 \| Shared MIDI infrastructure

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/BuiltinSynths.cpp#L373-L399]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/BuiltinSynths.cpp#L373-L399)
·
[[Source/engine/ReeseSynth.cpp#L141-L183]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/ReeseSynth.cpp#L141-L183)
·
[[Source/engine/Tg101Synth.cpp#L127-L159]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Tg101Synth.cpp#L127-L159)
·
[[Source/engine/DrumSynth.cpp#L129-L158]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/DrumSynth.cpp#L129-L158)

**Observation / risk:** Repeated reserve/cap mismatch and potentially
allocating sorts; also inspect all wrappers.

**Proposed correction:** Reusable fixed-capacity scheduling with stable
ordering and release priority.

**Validation:** Stress all synths at event capacity, equal timestamps
and block boundaries.

## PR-AUD-011 \| Studio FIR shift-register cost

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/FxKit.h]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/FxKit.h)

**Observation / risk:** Repeated history shifts and convolution.

**Proposed correction:** Benchmark circular/polyphase and half-band
optimisations.

**Validation:** Compare impulse, output residual and release CPU.

## PR-AUD-012 \| PhatCrusher latency reporting

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L896-L990]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L896-L990)
·
[[Source/engine/Effects.h]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Effects.h)

**Observation / risk:** Internal dry delay but no visible latency
override.

**Proposed correction:** Measure actual round-trip delay and report
accurately.

**Validation:** Impulse, dry/wet null and parallel tracks; account
fractional delay.

## PR-AUD-013 \| Return-bus compensation

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/Mixer.cpp#L213-L221]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Mixer.cpp#L213-L221)
·
[[Source/engine/Mixer.cpp#L319-L333]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Mixer.cpp#L319-L333)

**Observation / risk:** Return latency calculated but returns appear
summed without dry/return alignment.

**Proposed correction:** Build complete latency graph; distinguish
musical delay.

**Validation:** Mock delayed returns, parallel compression, sidechains,
bypass and dynamic latency.

## PR-AUD-014 \| Future-block MIDI events

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/RomSynth.cpp#L260-L306]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/RomSynth.cpp#L260-L306)
·
[[Source/engine/ReeseSynth.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/ReeseSynth.cpp)

**Observation / risk:** Remaining events handled then cleared; future
offsets may trigger early.

**Proposed correction:** Verify scheduler contract; retain future
offsets if supported.

**Validation:** Events at n-1, n, n+1 and multiple blocks.

## PR-AUD-015 \| Final numerical containment

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/PluginProcessor.cpp#L570-L660]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginProcessor.cpp#L570-L660)

**Observation / risk:** No visible finite check after preview,
monitoring and radio sum.

**Proposed correction:** Contain NaN/Inf at plugin boundaries and final
audio; separate CV.

**Validation:** Inject invalid output; verify recovery and normal
headroom.

## PR-AUD-016 \| Serialization under lock

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/PluginProcessor.cpp#L669-L678]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginProcessor.cpp#L669-L678)

**Observation / risk:** writeSong executes while audio spinlock held.

**Proposed correction:** Prepare immutable snapshot and serialize off
critical path.

**Validation:** Large project save during playback; measure hold time.

## PR-AUD-017 \| Recorder lifecycle allocation

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/Recorder.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Recorder.cpp)
·
[[Source/engine/Recorder.h]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Recorder.h)

**Observation / risk:** Buffer arming/reset/transfer under shared lock
may stall audio.

**Proposed correction:** Prepare resources off-thread; consider
disk-backed recording.

**Validation:** Arm long recording while playing; monitor allocation,
lock and waveform access.

## PR-AUD-018 \| Project replacement lock

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/PluginProcessor.cpp#L245-L275]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginProcessor.cpp#L245-L275)

**Observation / risk:** Shutdown, swapping and resets inside critical
section.

**Proposed correction:** Prepare replacement state off-thread; bounded
publication and deferred destruction.

**Validation:** Load large projects during playback; trace lock and
lifetime.

## PR-AUD-019 \| PPQ tempo error

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/PluginHost.h#L13-L30]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginHost.h#L13-L30)

**Observation / risk:** Elapsed samples multiplied by current BPM
misrepresents tempo history.

**Proposed correction:** Expose tracker timeline integrating tempo
segments.

**Validation:** 120 to 180 BPM transition, seek, loop and pattern jumps.

## PR-AUD-020 \| Plugin bus negotiation

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/PluginHost.cpp#L10-L60]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginHost.cpp#L10-L60)

**Observation / risk:** All buses enabled but only first channels
routed.

**Proposed correction:** Negotiate supported layouts explicitly.

**Validation:** Mono/stereo, sidechain, multi-output and unsupported
layout tests.

## PR-AUD-021 \| Oversized plugin instrument block

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/PluginHost.cpp#L109-L119]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginHost.cpp#L109-L119)

**Observation / risk:** Render length truncated to buffer capacity.

**Proposed correction:** Enforce contract or chunk without losing MIDI
offsets.

**Validation:** Oversized blocks versus equivalent split render.

## PR-AUD-022 \| Hosted transport block offset

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/PluginProcessor.cpp#L478-L487]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginProcessor.cpp#L478-L487)

**Observation / risk:** Counter increments before rendering and resets
on start.

**Proposed correction:** Use actual block-start and slice positions from
tracker.

**Validation:** Mock playhead at seeks, loops, tempo changes, offline
renders.

## PR-AUD-023 \| Async plugin load lifetime

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/PluginHost.cpp#L448-L475]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginHost.cpp#L448-L475)

**Observation / risk:** Raw this capture may outlive host; stale
completions possible.

**Proposed correction:** Lifetime-safe ownership, cancellation and
generation IDs.

**Validation:** Rapid slot changes and shutdown during loading with
sanitizers.

## PR-AUD-024 \| Bounce tail truncation

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/Bounce.cpp#L155-L189]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Bounce.cpp#L155-L189)

**Observation / risk:** Five-minute limit, ten-second tail, 250 ms
silence gate can cut sparse echoes.

**Proposed correction:** Configurable exact length/tail modes; detect
limits explicitly.

**Validation:** Long selections, \>250 ms echo gaps, long reverbs and
loop renders.

## PR-AUD-025 \| Offline latency alignment

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/Bounce.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Bounce.cpp)
·
[[Source/PluginHost.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginHost.cpp)

**Observation / risk:** Leading trim and external offline transport
require verification.

**Proposed correction:** Independent offline playhead and full latency
graph.

**Validation:** Live/offline null, stems, non-realtime plugin
notification.

## PR-AUD-026 \| Crafty buffered event latency

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/CraftySynth.cpp#L118-L180]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/CraftySynth.cpp#L118-L180)

**Observation / risk:** Pre-rendered CR_INST_FRAMES chunks delay
response to newly queued events.

**Proposed correction:** Align event delivery with internal synthesis
boundaries or report latency.

**Validation:** Sweep note/automation offsets across chunk and host
block boundaries.

## PR-AUD-027 \| Helix wavetable lifecycle

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/HelixSynth.cpp#L215-L280]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/HelixSynth.cpp#L215-L280)

**Observation / risk:** collectGarbage and requestLoad may be reached
from audio thread.

**Proposed correction:** Trace callers; move reclamation/loading
off-thread.

**Validation:** Rapid table changes, allocation/lock tracing and
lifetime stress.

## PR-AUD-028 \| Helix playing flag

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/HelixSynth.cpp#L215-L344]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/HelixSynth.cpp#L215-L344)

**Observation / risk:** Transport initialized playing=true; no inspected
stop update.

**Proposed correction:** Propagate actual transport or document
free-running intent.

**Validation:** Stopped, looping and restarted synchronized modulation.

## PR-AUD-029 \| Granular static scale vectors

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/BuiltinSynths.cpp#L1070-L1080]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/BuiltinSynths.cpp#L1070-L1080)

**Observation / risk:** First-use static vector allocation in grain
spawn.

**Proposed correction:** Use constexpr arrays or preinitialize.

**Validation:** First grain with scale enabled; allocation
instrumentation.

## PR-AUD-030 \| Drum event ordering

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/DrumSynth.cpp#L340-L396]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/DrumSynth.cpp#L340-L396)

**Observation / risk:** Sequential queue processing assumes ordered
events.

**Proposed correction:** Enforce or implement bounded stable ordering.

**Validation:** Out-of-order and simultaneous drum hits.

## PR-AUD-031 \| Drum panic timing

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/DrumSynth.cpp#L150-L170]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/DrumSynth.cpp#L150-L170)

**Observation / risk:** allNotesOff ignores offset and does not visibly
clear triggers.

**Proposed correction:** Schedule panic at offset and define
queued-trigger policy.

**Validation:** Panic mid-block, queued triggers and choke timing.

## PR-AUD-032 \| Drum decimator latency

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/DrumSynth.h]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/DrumSynth.h)
·
[[Source/engine/DrumSynth.cpp#L375-L396]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/DrumSynth.cpp#L375-L396)

**Observation / risk:** No visible latency override for oversampling.

**Proposed correction:** Measure and report algorithmic latency; audit
other synths.

**Validation:** Impulse/trigger alignment with samples and plugins.

## PR-AUD-033 \| Choppage MIDI overflow

**Priority / status:** High • Open; runtime unverified

**Source:**
[[third_party/choppage/desktop/ChoppageProcessor.cpp#L124-L134]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/choppage/desktop/ChoppageProcessor.cpp#L124-L134)

**Observation / risk:** Capacity reached: remaining events discarded.

**Proposed correction:** Prioritize release/stop and define overflow
recovery.

**Validation:** Dense pad and note messages; no stuck notes or pads.

## PR-AUD-034 \| Choppage concurrent session access

**Priority / status:** High • Open; runtime unverified

**Source:**
[[third_party/choppage/desktop/ChoppageProcessor.cpp#L115-L134]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/choppage/desktop/ChoppageProcessor.cpp#L115-L134)
·
[[third_party/choppage/src/Session.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/choppage/src/Session.cpp)

**Observation / risk:** Audio reads selected content while worker/GUI
edits possible.

**Proposed correction:** Verify ownership and publish immutable
snapshots.

**Validation:** ThreadSanitizer with sample loading, editing and
playback.

# 4.2 DSP quality register

All items open; validate against current source before changes. Research
index: R4--R12.

## PR-DSP-001 \| Oversampling filter quality

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/Oversample.h]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Oversample.h)

**Observation / risk:** 4x 96-tap Kaiser FIR cutoff near output Nyquist;
finite transition.

**Proposed correction:** Measure and compare guard-band designs and
higher factors.

**Validation:** Impulse, gain, ripple, stopband, latency and alias
spectra.

## PR-DSP-002 \| Helix oscillator quality

**Priority / status:** High • Open; runtime unverified

**Source:**
[[third_party/helix-core/src/Wavetable.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/helix-core/src/Wavetable.cpp)
·
[[third_party/helix-core/src/Oscillator.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/helix-core/src/Oscillator.cpp)

**Observation / risk:** Mipmaps and warp-aware selection present;
interpolation/modulation errors unmeasured.

**Proposed correction:** Compare linear, cubic, Hermite and integrated
methods.

**Validation:** Pitch sweeps, FM/PM, warp, unison and reference spectra.

## PR-DSP-003 \| Reese pre-oversampling drive

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/ReeseSynth.cpp#L363-L368]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/ReeseSynth.cpp#L363-L368)

**Observation / risk:** Per-voice tanh before oversampled stage
generates possible aliases.

**Proposed correction:** Compare ADAA or full voice oversampling.

**Validation:** Driven reese spectra and maximum polyphony CPU.

## PR-DSP-004 \| Reese fixed DC blocker

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/ReeseSynth.cpp#L478-L480]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/ReeseSynth.cpp#L478-L480)

**Observation / risk:** 0.9995 coefficient yields rate-dependent cutoff.

**Proposed correction:** Derive coefficient from physical cutoff;
preserve 48 kHz reference.

**Validation:** 20--100 Hz response at all rates.

## PR-DSP-005 \| Fixed smoothing coefficients

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/ReeseSynth.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/ReeseSynth.cpp)

**Observation / risk:** Wobble and squash smoothing fixed per sample.

**Proposed correction:** Convert to physical time constants where not
intentional.

**Validation:** Step response and rate consistency.

## PR-DSP-006 \| Internal overload protection

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/ReeseSynth.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/ReeseSynth.cpp)

**Observation / risk:** Soft protection begins 1.5, approaches 2; not
unity limiter.

**Proposed correction:** Document internal headroom; audit master and
aliasing.

**Validation:** Overload and output peak tests; preserve normal gain.

## PR-DSP-007 \| ROM sample interpolation

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/RomSynth.cpp#L180-L188]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/RomSynth.cpp#L180-L188)

**Observation / risk:** Linear interpolation lacks pitch-aware
bandlimiting.

**Proposed correction:** Optional bandlimited resampling, retain legacy.

**Validation:** Pitch ratios, passband, imaging, alias energy and CPU.

## PR-DSP-008 \| Shared oversampling

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/Oversample.h]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Oversample.h)
·
[[Source/engine/FxKit.h]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/FxKit.h)

**Observation / risk:** Separate 4x and 2x FIR architectures.

**Proposed correction:** Compare reusable configurable implementation;
retain specialized paths if better.

**Validation:** Response, latency, CPU, aliasing and compatibility.

## PR-DSP-009 \| DriveFx aliasing

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/Effects.cpp#L60-L99]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Effects.cpp#L60-L99)

**Observation / risk:** Base-rate tanh alongside intentional bit/rate
reduction.

**Proposed correction:** Optional clean saturation; preserve vintage
degradation.

**Validation:** Sine/two-tone and dry/wet latency tests.

## PR-DSP-010 \| EQ coefficient transitions

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/Effects.cpp#L338-L426]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Effects.cpp#L338-L426)

**Observation / risk:** Immediate biquad coefficient updates can cause
transients.

**Proposed correction:** Stable smoothing or state-aware crossfade.

**Validation:** Automated gain/Q/frequency changes; stability and
response.

## PR-DSP-011 \| Compressor automation

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/Effects.cpp#L101-L130]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Effects.cpp#L101-L130)

**Observation / risk:** Block-rate parameter changes; hard knee peak
detector.

**Proposed correction:** Smooth appropriate controls; optional advanced
modes.

**Validation:** Static curve, attack/release, stereo link and
automation.

## PR-DSP-012 \| MegaFilter nonlinear feedback

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/mega/Filter.cpp#L257-L280]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/mega/Filter.cpp#L257-L280)

**Observation / risk:** Linear feedback estimate before nonlinear
shaping.

**Proposed correction:** Compare bounded nonlinear solver; retain
baseline.

**Validation:** Cutoff, resonance, self-oscillation, THD and CPU.

## PR-DSP-013 \| MegaFilter nonlinear aliasing

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/MegaFilter.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/MegaFilter.cpp)
·
[[Source/engine/mega/Filter.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/mega/Filter.cpp)

**Observation / risk:** Multiple nonlinear stages may generate aliases.

**Proposed correction:** Compare local ADAA versus full core
oversampling.

**Validation:** Drive, resonance, modulation and high-frequency stress.

## PR-DSP-014 \| MorphFilter state transitions

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/MorphFilter.cpp#L56-L104]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/MorphFilter.cpp#L56-L104)

**Observation / risk:** Retained states across model changes may cause
transients.

**Proposed correction:** State-aware crossfade or priming.

**Validation:** Rapid model changes and morph sweeps.

## PR-DSP-015 \| MorphFilter output protection

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/MorphFilter.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/MorphFilter.cpp)

**Observation / risk:** Nonlinear overload stage may alias.

**Proposed correction:** Shared measured protection approach.

**Validation:** Overload spectral and gain tests.

## PR-DSP-016 \| Vast feedback stability

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx.cpp#L48-L113]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx.cpp#L48-L113)

**Observation / risk:** Unity feedback with modulated interpolated
network.

**Proposed correction:** Verify bounded freeze and feedback; preserve
intended tails.

**Validation:** Impulse/noise, maximum modulation and long soak.

## PR-DSP-017 \| Rooms damping

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L65-L145]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L65-L145)

**Observation / risk:** Fixed one-pole damping coefficient changes
physical cutoff with rate.

**Proposed correction:** Rate-aware damping, preserve reference preset.

**Validation:** Bandwise RT60 at 44.1--192 kHz.

## PR-DSP-018 \| Dub feedback above unity

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L250-L291]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L250-L291)

**Observation / risk:** Gain up to 1.1 intentionally allows
self-oscillation.

**Proposed correction:** Ensure predictable bounded behaviour and
recovery.

**Validation:** Extreme feedback/resonance, silence and impulse.

## PR-DSP-019 \| Hilbert coefficients and reset

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/FxKit.h#L125-L155]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/FxKit.h#L125-L155)

**Observation / risk:** Fixed coefficients; delayed state not visibly
reset.

**Proposed correction:** Validate band and reset all state.

**Validation:** Quadrature error, sideband rejection and reset
repeatability.

## PR-DSP-020 \| Frequency shifter foldback

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L728-L770]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L728-L770)

**Observation / risk:** Translation can cross Nyquist; feedback
nonlinearities.

**Proposed correction:** Bandlimit or oversample where appropriate.

**Validation:** Frequency sweep, sidebands and feedback spectra.

## PR-DSP-021 \| Block-dependent meter decay

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/LowEnd.cpp#L72-L76]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/LowEnd.cpp#L72-L76)

**Observation / risk:** Peak \*=0.9 per block changes decay with block
size.

**Proposed correction:** Use elapsed-time decay; audit fixed
coefficients elsewhere.

**Validation:** Meter step/hold at varied rates and block sizes.

## PR-DSP-022 \| True-peak and loudness metering

**Priority / status:** Low • Open; runtime unverified

**Source:**
[[Source/engine/LowEnd.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/LowEnd.cpp)

**Observation / risk:** Sample peak not true peak; standards-based
additions proposed.

**Proposed correction:** Optional BS.1770/EBU metering.

**Validation:** Published conformance signals and intersample peaks.

## PR-DSP-023 \| Master limiter transparency

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/Player.cpp#L1998-L2027]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Player.cpp#L1998-L2027)

**Observation / risk:** Instantaneous 0.9 peak target, hold/release and
soft clip.

**Proposed correction:** Evaluate transparent modern mode alongside
vintage output.

**Validation:** Transient/low-frequency distortion, true peak and bypass
null.

## PR-DSP-024 \| Rave base-rate saturation

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/RaveSynth.cpp#L389-L510]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/RaveSynth.cpp#L389-L510)

**Observation / risk:** Nonlinear stages follow BLEP oscillators.

**Proposed correction:** Selective oversampling or ADAA.

**Validation:** Hoover, Mentasm, PWM, stacks, high notes.

## PR-DSP-025 \| MorphSynth drive

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/MorphSynth.cpp#L290-L314]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/MorphSynth.cpp#L290-L314)

**Observation / risk:** Tanh before formant filter; routing changes gain
and phase.

**Proposed correction:** Measure and selectively anti-alias; validate
routing.

**Validation:** Formant accuracy, serial/parallel, morph and drive.

## PR-DSP-026 \| Crafty fixed-rate SRC

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/CraftySynth.cpp#L190-L259]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/CraftySynth.cpp#L190-L259)

**Observation / risk:** 44.1 kHz core with Hermite output conversion.

**Proposed correction:** Compare bandlimited polyphase SRC; preserve
internal clock.

**Validation:** Imaging, passband, latency across host rates.

## PR-DSP-027 \| Helix transport PPQ

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/HelixSynth.cpp#L287-L344]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/HelixSynth.cpp#L287-L344)

**Observation / risk:** Independent accumulated PPQ may not follow
tracker seeks.

**Proposed correction:** Expose actual musical timeline.

**Validation:** Tempo change, stop/start, jumps and loops.

## PR-DSP-028 \| Sub waveform morph

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/BuiltinSynths.cpp#L401-L411]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/BuiltinSynths.cpp#L401-L411)

**Observation / risk:** asin triangle and tanh square not explicitly
bandlimited.

**Proposed correction:** Measure then consider bandlimited alternatives.

**Validation:** 20--100 Hz purity and full pitch range spectra.

## PR-DSP-029 \| Granular linear interpolation

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/BuiltinSynths.cpp#L1180-L1220]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/BuiltinSynths.cpp#L1180-L1220)

**Observation / risk:** Linear grain reads can alias at extreme pitch.

**Proposed correction:** Optional pitch-aware resampling.

**Validation:** Reverse, shimmer, density, grain overlap and CPU.

## PR-DSP-030 \| TG101 post-decimation protection

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/engine/Tg101Synth.cpp#L232-L250]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Tg101Synth.cpp#L232-L250)

**Observation / risk:** Nonlinear protection after decimator.

**Proposed correction:** Shared anti-alias protection investigation.

**Validation:** Overload spectra against reference.

## PR-DSP-031 \| Drum post-decimation clipping

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/DrumSynth.cpp#L375-L396]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/DrumSynth.cpp#L375-L396)

**Observation / risk:** Clamp at +/-2 after decimation.

**Proposed correction:** Measure activation, preserve character; avoid
unintended foldback.

**Validation:** Dense kits and extreme output/drive spectra.

## PR-DSP-032 \| Choppage slice interpolation

**Priority / status:** High • Open; runtime unverified

**Source:**
[[third_party/choppage/src/SliceVoice.cpp#L44-L58]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/choppage/src/SliceVoice.cpp#L44-L58)

**Observation / risk:** Linear reconstruction can alias on upward
transposition.

**Proposed correction:** Optional bandlimited playback.

**Validation:** Break transients, reverse and pitch extremes.

## PR-DSP-033 \| Choppage distortion

**Priority / status:** High • Open; runtime unverified

**Source:**
[[third_party/choppage/src/SoundChain.cpp#L92-L105]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/choppage/src/SoundChain.cpp#L92-L105)

**Observation / risk:** Base-rate tanh up to +30 dB drive.

**Proposed correction:** Optional oversampling or ADAA.

**Validation:** Cymbal and snare saturation spectra.

## PR-DSP-034 \| Choppage echo transitions

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[third_party/choppage/src/SoundChain.cpp#L124-L150]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/choppage/src/SoundChain.cpp#L124-L150)

**Observation / risk:** Integer delay read may jump at tempo changes.

**Proposed correction:** Smooth or crossfade read position if needed.

**Validation:** Tempo steps and delay automation.

## PR-DSP-035 \| Crafty approximate math

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[third_party/crafty/dsp/cr_math.h]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/crafty/dsp/cr_math.h)

**Observation / risk:** Embedded exp2/sin/tan/log2/tanh approximations.

**Proposed correction:** Measure absolute/relative errors; optional
desktop alternatives.

**Validation:** Dense function-domain tests and pitch/filter/THD impact.

## PR-DSP-036 \| Crafty wavetable resolution

**Priority / status:** High • Open; runtime unverified

**Source:**
[[third_party/crafty/dsp/cr_synth.c#L462-L473]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/crafty/dsp/cr_synth.c#L462-L473)

**Observation / risk:** 256-point 16-bit frames, linear interpolation.

**Proposed correction:** Compare cubic, larger float tables, integrated
methods.

**Validation:** Harmonic accuracy, images, CPU and memory.

## PR-DSP-037 \| Crafty mip transitions

**Priority / status:** High • Open; runtime unverified

**Source:**
[[third_party/crafty/dsp/cr_synth.c#L302-L311]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/crafty/dsp/cr_synth.c#L302-L311)

**Observation / risk:** Discrete mip selection without visible
crossfade.

**Proposed correction:** Bandwidth-safe transition; preserve legacy.

**Validation:** Glide/vibrato through boundaries; spectral
discontinuities.

## PR-DSP-038 \| Crafty modulation aliasing

**Priority / status:** High • Open; runtime unverified

**Source:**
[[third_party/crafty/dsp/cr_synth.c#L536-L585]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/crafty/dsp/cr_synth.c#L536-L585)

**Observation / risk:** Nominal increment mip selection despite
FM/PM/sync/fold.

**Proposed correction:** Modulation-aware bandwidth and oversampling or
sync correction.

**Validation:** Maximum depths and converged reference spectra.

## PR-DSP-039 \| Crafty reconstruction clipping

**Priority / status:** High • Open; runtime unverified

**Source:**
[[third_party/crafty/dsp/cr_wt.c#L35-L58]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/crafty/dsp/cr_wt.c#L35-L58)

**Observation / risk:** Bandlimited reconstruction may clip into int16
range.

**Proposed correction:** Headroom or bank-wide normalization, if
warranted.

**Validation:** High crest-factor imports; spectrum after quantization.

## PR-DSP-040 \| Crafty ladder feedback

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[third_party/crafty/dsp/cr_filter.c#L147-L175]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/crafty/dsp/cr_filter.c#L147-L175)

**Observation / risk:** Previous-sample nonlinear feedback with
compensation table.

**Proposed correction:** Compare implicit reference model; preserve
embedded mode.

**Validation:** Resonance, cutoff, oscillation and distortion.

## PR-DSP-041 \| Crafty quantized FX memory

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[third_party/crafty/dsp/cr_fx.c#L179-L272]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/crafty/dsp/cr_fx.c#L179-L272)

**Observation / risk:** 16-bit delay/chorus/reverb buffers reduce
low-level resolution.

**Proposed correction:** Optional float desktop mode.

**Validation:** Quiet decay, distortion, noise and memory.

## PR-DSP-042 \| Choppage slice isolation

**Priority / status:** High • Open; runtime unverified

**Source:**
[[third_party/choppage/src/SliceVoice.cpp#L44-L58]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/choppage/src/SliceVoice.cpp#L44-L58)

**Observation / risk:** Reads bounded to whole sample, not slice;
adjacent material may leak.

**Proposed correction:** Define region boundary interpolation and grain
policy.

**Validation:** Adjacent contrasting slices, reverse, cyclic, short/high
pitch.

## PR-DSP-043 \| Choppage stutter timing

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[third_party/choppage/src/SliceVoice.cpp#L60-L110]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/choppage/src/SliceVoice.cpp#L60-L110)

**Observation / risk:** Head reset discards fractional overshoot.

**Proposed correction:** Retain remainder if consistent with intended
timing.

**Validation:** Repeat lengths at noninteger ratios and long sequences.

## PR-DSP-044 \| Akaizer integer processing

**Priority / status:** Low • Open; runtime unverified

**Source:**
[[third_party/choppage/src/Akaizer.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/choppage/src/Akaizer.cpp)

**Observation / risk:** 16-bit cyclic stretch may accumulate
quantization.

**Proposed correction:** Keep vintage; optional float intermediate mode.

**Validation:** Repeated stretch, transient and noise tests.

## PR-DSP-045 \| Ensemble saturation

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx.cpp#L410-L425]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx.cpp#L410-L425)

**Observation / risk:** Base-rate tanh; generated hiss intentional.

**Proposed correction:** Measure anti-alias option, preserve hiss
calibration.

**Validation:** Spectra, modulation, mono and noise calibration.

## PR-DSP-046 \| Space shimmer

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx.cpp#L200-L242]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx.cpp#L200-L242)

**Observation / risk:** Modulated delay pitch shift may produce
sidebands.

**Proposed correction:** Validate pitch and feedback; refine if needed.

**Validation:** Long shimmer tail, amplitude and unwanted sidebands.

## PR-DSP-047 \| Tape Echo latency correction

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx.cpp#L297-L350]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx.cpp#L297-L350)

**Observation / risk:** Explicit oversampler latency subtraction needs
verification.

**Proposed correction:** Measure actual head timing and correct if
necessary.

**Validation:** All heads, tempo divisions, minimum delay and feedback.

## PR-DSP-048 \| BBD model accuracy

**Priority / status:** Low • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L303-L365]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L303-L365)

**Observation / risk:** Delay-dependent bandwidth approximation; not
confirmed defect.

**Proposed correction:** Optional clock/noise/companding model research.

**Validation:** Bandwidth versus delay and hardware references.

## PR-DSP-049 \| GrainFx pitch-shift artifacts

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L367-L451]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L367-L451)

**Observation / risk:** Windowed delay reads and feedback may alias.

**Proposed correction:** Investigate bandlimited interpolation and
overlap.

**Validation:** Pitch ratio, overlap gain and feedback spectra.

## PR-DSP-050 \| MultiTap mono input

**Priority / status:** Low • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L490-L510]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L490-L510)

**Observation / risk:** Mono sum cancels anti-phase input; may be
intentional.

**Proposed correction:** Document and optionally offer true stereo.

**Validation:** Anti-phase, correlated stereo and tap timing.

## PR-DSP-051 \| Through-zero Flanger

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L524-L573]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L524-L573)

**Observation / risk:** Delayed dry reference changes alignment.

**Proposed correction:** Verify crossing and declared latency, smooth
mode switch.

**Validation:** Impulse, null, feedback and automation.

## PR-DSP-052 \| Phaser nonlinear feedback

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L576-L614]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L576-L614)

**Observation / risk:** Modulated all-pass and soft-limited feedback.

**Proposed correction:** Measure stability and modulation; anti-alias if
justified.

**Validation:** Notch sweep, max resonance and spectra.

## PR-DSP-053 \| Rotary model validation

**Priority / status:** Low • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L617-L676]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L617-L676)

**Observation / risk:** Horn/drum delay modulation; no confirmed defect.

**Proposed correction:** Validate crossover, acceleration and Doppler
model.

**Validation:** Frequency response, speed steps and stereo coherence.

## PR-DSP-054 \| AutoFilter modulation

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L773-L809]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L773-L809)

**Observation / risk:** Envelope/LFO cutoff changes require validation.

**Proposed correction:** Measure smoothing and stability; reuse shared
primitives if appropriate.

**Validation:** Envelope tracking, resonance and sidebands.

## PR-DSP-055 \| Dimension mono compatibility

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L812-L850]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L812-L850)

**Observation / risk:** Oppositely modulated delays may reduce mono bass
energy.

**Proposed correction:** Measure and consider optional low-band
protection.

**Validation:** Correlation, mono sum and comb response below 100 Hz.

# 4.3 Software reliability register

All items open; validate against current source before changes. Research
index: R2, R13.

## PR-SW-001 \| Unbounded project decompression

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/SongFile.cpp#L702-L710]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/SongFile.cpp#L702-L710)

**Observation / risk:** Decompresses before header validation without
visible size limit.

**Proposed correction:** Bound resource use while allowing legitimate
projects.

**Validation:** Malformed compressed inputs and memory limits.

## PR-SW-002 \| Sample payload validation

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/SongFile.cpp#L748-L762]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/SongFile.cpp#L748-L762)
·
[[Source/SongFile.cpp#L1215-L1240]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/SongFile.cpp#L1215-L1240)

**Observation / risk:** Allocates declared length before verifying
remaining bytes.

**Proposed correction:** Check payload and aggregate size before
allocation.

**Validation:** Truncated files, huge zones and parser fuzz.

## PR-SW-003 \| Floating-point deserialization

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/SongFile.cpp#L986-L997]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/SongFile.cpp#L986-L997)

**Observation / risk:** Some values read without finite/range
validation, including CV.

**Proposed correction:** Validate all parameters and calibrated CV
bounds.

**Validation:** NaN/Inf, invalid voltages and malformed data.

## PR-SW-004 \| Autosave success reporting

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/Autosave.h#L64-L75]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/Autosave.h#L64-L75)

**Observation / risk:** Move result unchecked before success count.

**Proposed correction:** Check all operations and preserve last good
recovery.

**Validation:** Full disk, permission denial, interrupted replacement.

## PR-SW-005 \| Unlocked project snapshot

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/Autosave.h]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/Autosave.h)
·
[[Source/PluginEditor.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/PluginEditor.cpp)

**Observation / risk:** Assumes message thread only writer; invariant
needs verification.

**Proposed correction:** Audit all mutations; safe snapshots without
audio blocking.

**Validation:** ThreadSanitizer and concurrent save/edit/playback.

## PR-SW-006 \| Radio worker lifetime

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/RadioHost.cpp#L169-L238]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/RadioHost.cpp#L169-L238)

**Observation / risk:** Worker captures this; bounded destructor wait
may expire.

**Proposed correction:** Lifetime-owned worker state and cancellation.

**Validation:** Stalled network and shutdown with ASan.

## PR-SW-007 \| Crafty shared scratch

**Priority / status:** High • Open; runtime unverified

**Source:**
[[third_party/crafty/dsp/cr_wt.c#L11-L14]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/crafty/dsp/cr_wt.c#L11-L14)

**Observation / risk:** Mutable static DFT scratch not reentrant.

**Proposed correction:** Instance/caller-owned scratch if concurrency
possible.

**Validation:** Concurrent bank builds and ThreadSanitizer.

# 4.4 Quality assurance register

All items open; validate against current source before changes. Research
index: R8, R10--R14.

## PR-QA-001 \| Aliasing reference convergence

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Tests/EngineTest.cpp#L7996-L8046]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Tests/EngineTest.cpp#L7996-L8046)

**Observation / risk:** 192 kHz treated as negligible aliasing without
proof.

**Proposed correction:** Validate reference convergence and independent
filtering.

**Validation:** Analytical signals and progressively higher rates.

## PR-QA-002 \| Performance diagnostics

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Source/Diagnostics.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/Diagnostics.cpp)

**Observation / risk:** Existing timing metrics; waits below 1 ms may be
missed.

**Proposed correction:** Record percentiles, all lock waits, allocations
and per-processor CPU.

**Validation:** Known injected waits and workload calibration.

## PR-QA-003 \| Aliasing coverage

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Tests/EngineTest.cpp#L7996-L8046]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Tests/EngineTest.cpp#L7996-L8046)

**Observation / risk:** Three synths, three notes, left only, single big
block; legitimate sidebands misclassified.

**Proposed correction:** Expand all rates/pitches/stereo, deterministic
realistic blocks and spectral classification.

**Validation:** Reference known harmonics, modulation and foldback.

## PR-QA-004 \| Always-passing assertion

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Tests/EngineTest.cpp#L4319]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Tests/EngineTest.cpp#L4319)

**Observation / risk:** CHECK(\... \|\| true) cannot fail.

**Proposed correction:** Remove tautology after verifying expected text;
scan tests.

**Validation:** Intentionally incorrect expected value must fail.

## PR-QA-005 \| Measurement export errors

**Priority / status:** High • Open; runtime unverified

**Source:**
[[Tests/EngineTest.cpp#L7996-L8046]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Tests/EngineTest.cpp#L7996-L8046)

**Observation / risk:** PRV_DIR unchecked; fopen/fwrite failures
silently ignored.

**Proposed correction:** Validate paths, write lengths and return
failure status.

**Validation:** Missing directory, full disk and truncated output.

## PR-QA-006 \| CTest integration

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[CMakeLists.txt#L395-L406]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/CMakeLists.txt#L395-L406)

**Observation / risk:** Test target present; no explicit registration
found in inspected file.

**Proposed correction:** Register test groups, machine-readable output
and CI.

**Validation:** Failing test must fail pipeline; verify test discovery.

## PR-QA-007 \| Transient detection benchmark

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[third_party/choppage/src/TransientDetector.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/choppage/src/TransientDetector.cpp)

**Observation / risk:** Accuracy not independently measured.

**Proposed correction:** Manually annotate legally available breaks;
compare onset detectors.

**Validation:** Precision/recall, timing error, ghost notes, noise, rate
and stereo.

# 4.5 Performance optimisation register

All items open; validate against current source before changes. Research
index: R1, R15--R18.

## PR-PERF-001 \| Reese envelope caching

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/ReeseSynth.cpp#L250-L344]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/ReeseSynth.cpp#L250-L344)

**Observation / risk:** Repeated exp calculations for invariant
coefficients.

**Proposed correction:** Cache on relevant parameter/rate changes.

**Validation:** Numerical equivalence and release profiling.

## PR-PERF-002 \| Reese pitch calculations

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/ReeseSynth.cpp#L250-L344]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/ReeseSynth.cpp#L250-L344)

**Observation / risk:** Repeated pow for voice/unison pitch; some terms
dynamic.

**Proposed correction:** Cache static ratios, retain audio-rate
modulation.

**Validation:** Pitch/glide/FM equivalence and max polyphony CPU.

## PR-PERF-003 \| Inaudible sub oscillator

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/ReeseSynth.cpp#L285-L340]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/ReeseSynth.cpp#L285-L340)

**Observation / risk:** Waveform generated even with sub level zero.

**Proposed correction:** Phase-only fast path preserving reactivation.

**Validation:** Muted/reactivated oscillator phase and CPU.

## PR-PERF-004 \| Inactive oversampling

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/ReeseSynth.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/ReeseSynth.cpp)

**Observation / risk:** 4x path remains when drive zero to retain
latency.

**Proposed correction:** Evaluate equivalent linear fast path; preserve
response/history.

**Validation:** Null, latency switch and CPU.

## PR-PERF-005 \| ROM invariant calculations

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/RomSynth.cpp#L165-L275]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/RomSynth.cpp#L165-L275)

**Observation / risk:** Pitch/envelope/pan/normalization repeated.

**Proposed correction:** Cache invariants; retain modulation.

**Validation:** Max voices, numerical equivalence and CPU.

## PR-PERF-006 \| Pad glide coefficient

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/PadSynth.cpp#L395-L590]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/PadSynth.cpp#L395-L590)

**Observation / risk:** Repeated exponential glide calculation.

**Proposed correction:** Cache suitable coefficients.

**Validation:** Glide automation and multilayer benchmark.

## PR-PERF-007 \| Delay buffer memory

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/Mixer.cpp#L22-L26]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Mixer.cpp#L22-L26)
·
[[Source/engine/Player.cpp#L73-L74]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Player.cpp#L73-L74)

**Observation / risk:** Estimated 25 MiB preallocated stereo delay
storage per engine.

**Proposed correction:** Measure and consider off-thread right-sizing;
no RT allocation.

**Validation:** RSS, multiple bounce engines, dynamic latency.

## PR-PERF-008 \| Zero-delay fast path

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/Player.cpp#L2360-L2380]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Player.cpp#L2360-L2380)

**Observation / risk:** Preallocated maxDelay condition makes zero-delay
path run.

**Proposed correction:** Optimize while preserving necessary history.

**Validation:** Latency transition continuity and profiling.

## PR-PERF-009 \| Full instrument scans

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/Player.cpp#L2087-L2150]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Player.cpp#L2087-L2150)

**Observation / risk:** Repeated scans of 63 instrument slots per chunk.

**Proposed correction:** Precomputed active graph if profiling warrants.

**Validation:** Sparse/dense sessions and routing changes.

## PR-PERF-010 \| Muted instrument rendering

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/Player.cpp#L2360-L2448]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Player.cpp#L2360-L2448)

**Observation / risk:** Muted instruments deliberately keep processing.

**Proposed correction:** Dormant/tail/clock-aware scheduling.

**Validation:** Reactivation, tails, external plugin clocks and CPU.

## PR-PERF-011 \| Spring invariant feedback

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L170-L205]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L170-L205)

**Observation / risk:** pow feedback coefficient inside sample loop
despite block-invariant inputs.

**Proposed correction:** Hoist calculation; account for compiler already
optimizing.

**Validation:** Bitwise or tolerance comparison and benchmark.

## PR-PERF-012 \| Dry/wet trigonometry

**Priority / status:** Low • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx.cpp)
·
[[Source/engine/StudioFx2.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp)

**Observation / risk:** Repeated sin/cos equal-power gains.

**Proposed correction:** Cache stationary gains without losing
smoothing.

**Validation:** Mix automation null and profiling.

## PR-PERF-013 \| PhatCrusher workload

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L896-L990]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L896-L990)

**Observation / risk:** FIR and nonlinear/filter/compressor math in
sample loop.

**Proposed correction:** Profile stages; optimize only measured
hotspots.

**Validation:** THD/aliasing, latency and CPU before/after.

## PR-PERF-014 \| Modulation table clearing

**Priority / status:** Low • Open; runtime unverified

**Source:**
[[Source/engine/Modulation.cpp#L327-L365]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Modulation.cpp#L327-L365)

**Observation / risk:** Full slot tables cleared and scanned each chunk.

**Proposed correction:** Sparse active routing if beneficial.

**Validation:** Dense/sparse modulation accuracy and performance.

## PR-PERF-015 \| Shared SIMD

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[third_party/helix-core/src/Engine.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/helix-core/src/Engine.cpp)
·
[[third_party/helix-core/src/Oscillator.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/third_party/helix-core/src/Oscillator.cpp)

**Observation / risk:** Existing SIMD infrastructure suggests reuse
opportunities.

**Proposed correction:** Scalar reference plus NEON/x86 paths; verify
architecture support.

**Validation:** Cross-platform numerical equivalence and benchmark.

## PR-PERF-016 \| Multicore feasibility

**Priority / status:** Low • Open; runtime unverified

**Source:**
[[Source/engine/Player.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Player.cpp)
·
[[Source/engine/Mixer.cpp]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/Mixer.cpp)

**Observation / risk:** Parallel independent graph work is an
architectural option.

**Proposed correction:** Resolve real-time locks first; dependency-aware
workers and deadlines.

**Validation:** Deterministic summing, stress, latency and scaling.

## PR-PERF-017 \| Helix/Crafty parameter scans

**Priority / status:** Medium • Open; runtime unverified

**Source:**
[[Source/engine/HelixSynth.cpp#L215-L280]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/HelixSynth.cpp#L215-L280)
·
[[Source/engine/CraftySynth.cpp#L130-L158]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/CraftySynth.cpp#L130-L158)

**Observation / risk:** Already skip unchanged values, but scan entire
parameter list.

**Proposed correction:** Profile then dirty-index or batch if
beneficial.

**Validation:** Dense automation, table changes and CPU.

## PR-PERF-018 \| Tremolo invariant denominator

**Priority / status:** Low • Open; runtime unverified

**Source:**
[[Source/engine/StudioFx2.cpp#L679-L725]{.underline}](https://github.com/TwistedGenetics/Paula-s-Revenge/blob/e9348ec2723df1138a1425829bb9d2944d6b3e27/Source/engine/StudioFx2.cpp#L679-L725)

**Observation / risk:** Repeated tanh(sk) in LFO shaping.

**Proposed correction:** Cache when shape stationary.

**Validation:** Automation equivalence and microbenchmark.

# 5. Research and engineering bibliography

Use these references to justify algorithms, tests and architectural
changes. Verify publication titles, current destinations and licensing
before implementation.

**R1** [[Ross Bencina --- Real-Time Audio Programming
101]{.underline}](http://www.rossbencina.com/code/real-time-audio-programming-101-time-waits-for-nothing)

**R2** [[JUCE API documentation]{.underline}](https://docs.juce.com/)

**R3** [[VST3 SDK and host
contracts]{.underline}](https://github.com/steinbergmedia/vst3sdk)

**R4** [[Julius O. Smith --- Spectral Audio Signal
Processing]{.underline}](https://www.dsprelated.com/freebooks/sasp/)

**R5** [[Introduction to Digital
Filters]{.underline}](https://www.dsprelated.com/freebooks/filters/)

**R6** [[Physical Audio Signal
Processing]{.underline}](https://www.dsprelated.com/freebooks/pasp/)

**R7** [[Vadim Zavalishin --- The Art of VA Filter
Design]{.underline}](https://www.native-instruments.com/fileadmin/ni_media/downloads/pdf/VAFilterDesign_2.1.0.pdf)

**R8** [[DAFx academic paper
archive]{.underline}](https://www.dafx.de/paper-archive/)

**R9** [[Antiderivative antialiasing
research]{.underline}](https://www.research.ed.ac.uk/files/34115216/bilbao_pdf.pdf)

**R10** [[SciPy signal processing
reference]{.underline}](https://docs.scipy.org/doc/scipy/reference/signal.html)

**R11** [[Audio EQ
Cookbook]{.underline}](https://www.w3.org/TR/audio-eq-cookbook/)

**R12** [[Rubber Band technical
notes]{.underline}](https://www.breakfastquay.com/rubberband/technical.html)

**R13** [[Clang
AddressSanitizer]{.underline}](https://clang.llvm.org/docs/AddressSanitizer.html)

**R14** [[Tracktion
pluginval]{.underline}](https://github.com/Tracktion/pluginval)

**R15** [[Intel intrinsics
guide]{.underline}](https://www.intel.com/content/www/us/en/docs/intrinsics-guide/index.html)

**R16** [[ARM NEON
intrinsics]{.underline}](https://arm-software.github.io/acle/neon_intrinsics/advsimd.html)

**R17** [[LLVM
vectorizers]{.underline}](https://llvm.org/docs/Vectorizers.html)

**R18** [[Apple Audio
Workgroups]{.underline}](https://developer.apple.com/documentation/audiotoolbox/audio-workgroups)

**R19** [[ITU-R BS.1770 loudness and true
peak]{.underline}](https://www.itu.int/rec/R-REC-BS.1770/en)

**R20** [[EBU loudness
resources]{.underline}](https://tech.ebu.ch/loudness)

**R21** [[Librosa onset
detection]{.underline}](https://librosa.org/doc/main/onset.html)

**R22**
[[ThreadSanitizer]{.underline}](https://clang.llvm.org/docs/ThreadSanitizer.html)

**R23**
[[UndefinedBehaviorSanitizer]{.underline}](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html)

**R24** [[LibFuzzer]{.underline}](https://llvm.org/docs/LibFuzzer.html)

**R25** [[Google
Benchmark]{.underline}](https://github.com/google/benchmark)

**R26** [[Tracy profiler]{.underline}](https://github.com/wolfpld/tracy)

**R27** [[Integrated wavetable synthesis paper
listing]{.underline}](https://www.dafx.de/paper-archive/details/ocJiGEUzdj2dyPlyCGROcw)

**R28** [[Compressor tutorial --- Giannoulis, Massberg and
Reiss]{.underline}](https://aes.org/publications/elibrary/elibrary-page/?id=16354)

**R29** [[Compressor parameter automation
research]{.underline}](https://aes.org/publications/elibrary/elibrary-page/?id=16965)

**R30** [[DAFx interpolation/ADAA research
listing]{.underline}](https://www.dafx.de/paper-archive/details/VEph91o4UTFBAN6Fha2z_A)

**R31** [[Tracktion
Engine]{.underline}](https://github.com/Tracktion/tracktion_engine)

**R32** [[Ardour source]{.underline}](https://github.com/Ardour/ardour)

**R33** [[Ardour latency
compensation]{.underline}](https://manual.ardour.org/synchronization/latency-and-latency-compensation/)

**R34** [[CLAP
specification]{.underline}](https://github.com/free-audio/clap)

**R35** [[AES
standards]{.underline}](https://aes.org/publications/standards/)

**R36** [[Compiler Explorer]{.underline}](https://godbolt.org/)

**R37** [[Apple Instruments /
Xcode]{.underline}](https://developer.apple.com/xcode/)

**R38** [[Visual Studio
profiling]{.underline}](https://learn.microsoft.com/en-us/visualstudio/profiling/)

**R39** [[Valgrind]{.underline}](https://valgrind.org/)

# 6. Claude Code --- execution brief

Treat this document as the master engineering register, not as
permission for a wholesale rewrite. First map the current repository
against the pinned baseline and provide a disposition for each of the
121 IDs. Build and run the existing tests, record any blockers, and
establish repeatable measurement infrastructure before changing DSP.
Correct confirmed test defects first, then real-time and software
reliability, timing and routing, DSP quality and measured performance.
Use a separate branch for implementation if approved. Keep the original
presets and vintage sound available.

For each change, supply an issue ID, exact source location,
reproduction, evidence, proposed and actual fix, references, test
command, raw before/after results, tolerances, compatibility impact and
commit hash. Reject improvements that worsen stability or musical
intent. Do not mark issues fixed without evidence. Maintain a
consolidated issue tracker and individual processor reports.

Deliverables: baseline report; issue register with disposition and
status; DSP laboratory specification and test inventory; aliasing,
oversampling, filter, dynamics, reverb, latency and performance reports;
individual processor reports; regression report; listening fixtures;
release readiness checklist. Independent reviewer should verify fixes
against actual diff and results.

# 7. Outstanding limitations and further review

The static audit is selective, not an exhaustive line-by-line
certification. The deeper Choppage Session ownership and Velociloops
dependencies, Crafty concurrency and embedded/desktop licensing, and
remaining individual algorithms need further validation. No test
execution or measurements have been independently verified. The issue
register consolidates the eight conversation reports rather than
reproducing each verbatim. Overlapping issues are intentionally retained
to preserve IDs (e.g. AUD-003 and DSP-030; DSP-032 and DSP-042; QA-001
and QA-003). Resolve shared root causes together. Verify all source
ranges and links, especially indicative file-level references, against
the current repository.
