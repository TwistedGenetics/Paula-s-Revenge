# Paula's Revenge → DSP-Lab: mixer, subgroups and bounce verification package (Production Workflow, Checkpoint 17)

22 December 2026. CP16 independent review section 9. Engineering name Paula's Revenge (app branding Twisted Tracker; not the
Twisted-PolyEnd-Tracker firmware). Source: branch `pw/programme` (the commit is named in the Checkpoint 17 report). DSP-Lab is read-only to
engineering, so this package goes through the owner.

**Status: prepared. External DSP-Lab verification NOT RUN - nothing here is classified as passed by DSP-Lab.** The "in-repo result"
column is the product's own deterministic engine tests on Linux (x86-64, GCC); a bit-exact figure judges only on the compiler and CPU
that wrote it (elsewhere: NOT JUDGED). Native (macOS / Windows) results: NOT RUN.

## How to reproduce

```
cmake -S . -B build -G Ninja && cmake --build build --target prv_engine_test prv_file_test
PRV_ONLY=<name> ./build/prv_engine_test          # names below; prints each measurement and its planted control
./build/prv_file_test_artefacts/Release/prv_file_test   # COMPAT-021 / 022 / 023 (persistence, older readers, damage)
```

Signals are synthetic and deterministic (seeded noise, sines, unit impulses, DC steps); sample rate 48 kHz; block 256 or 480 samples as
stated by each test; latent effects are a test plug-in (`VarLateFx`) whose latency is set exactly.

## Items

| # | Area | Signal and measurement | Tolerance | Negative control (must fail) | In-repo result (Linux) | Test |
|---|---|---|---|---|---|---|
| 1 | Group EQ | track into group 1; group EQ before its DRIVE against the same EQ on the track | 0 (same code path) | the EQ after the DRIVE: 3.727 | 0.0e+00; flat 0.648 apart | `graph` |
| 2 | Return / master EQ | 900 Hz tone; return B EQ +12 dB, master EQ +12 dB | ±0.05 dB | EQ bypassed: 0 dB | +12.0 dB / +12.0 dB | `graph` |
| 3 | PDC at merges | unit impulse through 4 paths with latencies G1 100, RA 400, G2 250, RB 50, plus a direct track | all paths at one sample, full amplitude | n/a (each path's arrival printed) | all at one sample; RA out at 400, RB at 150, total 650 | `graph` |
| 4 | Subgroup / return routing | return A into group 1 at unity vs into the master; group at -6 dB vs return at -6 dB; mutes | 0 | control: unity vs -6 dB 0.105 | 0.0e+00 each | `graph` |
| 5 | Routing changes while playing | return A moved master → group 1 → master under tones | largest step ≤ 0.0919 (the tones' own slope bound) | a send raised into a return still handing over, not held: 0.377 | 0.0352; 0 allocations | `graph`, `transitions` |
| 6 | Nested groups | track → G1 (700-sample plug-in, -3 dB) → G2; bounce against live | ≤ 1e-5 | no latency trim 0.547; before the groups 0.110 | 0.0e+00 | `bouncelive` |
| 7 | Pre / post sends | pre-fader vs post-fader send with the fader at -6 dB | ratio 1.995 (6.0 dB) | n/a | 1.995 at every metering point | `meterpoints` |
| 8 | Group automation / modulation (new, CP17) | group VOLUME automated to -6 dB's travel vs set by hand; SEND A automated vs by hand (also in the graph, and with a 300-sample group insert); BALANCE hard right; LFO on VOLUME / BALANCE | 1e-6 | the automated send not counted as a graph edge: 0.250 | 0.0e+00 everywhere; balance L 0.0000; 0 allocations | `groupstrips` |
| 9 | Ducking timing (current product, not corrected) | trigger and ducked track with latent inserts in each place (table A-J) | dip within the attack (≤ 6 samples) of the trigger as heard | n/a (measurement) | on time where the latency is in groups / returns; **early by 394 / 394 / 691 samples** where a track insert is latent (B, C, D) - the known finding, unchanged | `ducktiming` |
| 10 | Ducking exactly once (study) | every path of 14 routings enumerated; outermost rule vs exhaustive placement | exact (counts) | innermost destination: a path ducked twice - caught | outermost never misses, only doubles (C, D1, D2, H); no placement exists for C, D2, H; a dip before DRIVE 70 % / COMPRESSOR leaves 1.1 / 1.8 dB of 12 | `duckpaths` (`PW_DUCK_BRANCHING_ANALYSIS.md`) |
| 11 | Meter timing | the first block each metering point lights vs the first heard sample, STUDIO and PERFORMANCE, through latent inserts | within one display frame (30 Hz ≈ 1600 samples) | the old scan's stamps: lit at 23 | STUDIO: first heard 25024; input / group pre-fader / return input lit at 24544, the others at 25024 - **480 samples (10.0 ms, one block) apart**; PERFORMANCE: all at 23808 (0 apart) | `meterpoints`, `meterhistory` |
| 12 | Bounce / stem consistency | bounce (mixer, 300-sample plug-in, echo tail, return; groups nested; the graph) against live playback; stems summed against the master | ≤ 1e-5; stems 24-bit | no trim 0.725 / 0.547 / 0.610; returns to the master 0.0216 | 0.0e+00 (3 / 3 cases; 6 / 6 controls caught); stems sum 2.4e-7 | `bouncelive`, `bouncemodes` |
| 13 | Bounce modes A / B / C | each mode's render played back against the original in the whole song (clean and heritage) | ≤ 1.3e-4 (16-bit sample) | an ordinary sample (no AS RECORDED) 0.27; B with the processing twice 0.75 | 4.2e-5 / 1.3e-4 / 1.3e-4; heritage 3.6e-5 / 3.0e-5 / 3.0e-5 | `bouncemodes` |
| 14 | Legacy compatibility | a song with no routing rendered and hashed against the hash written before the routing work; heritage references | bit-identical (this compiler / CPU) | n/a | hash `3c4c1b36663f5659` unchanged; heritage 152 / 152, 0 changed | `routinglegacy`, ctest `heritage.baseline` |

### Meter timing - what is and isn't claimed

The engine's audio paths line up to the sample (items 3, 6, 12). The meters are block peaks stamped with when they will be heard; a
metering point is shown at most one audio block (here 480 samples, 10.0 ms) from the sound it shows, which is inside one display frame
(about 33 ms at 30 Hz). That is a display-frame tolerance, not sample-accurate metering, and it is reported as measured.

## What we ask DSP-Lab to verify

1. Items 1-4, 6, 7 and 12 independently with DSP-Lab's own signals (the in-repo figures are the product's own tests).
2. Item 11: whether one block between a metering point and the heard sound is acceptable for the meter modes, or should be tightened.
3. Item 9 / 10: an independent view of the ducking analysis - in particular the measured dip-position effect with nonlinear inserts and
   whether rule 1 of `PW_DUCK_BRANCHING_ANALYSIS.md` (refuse routings that can't be ducked exactly once) is the right product rule.
4. Item 8 on native hardware, once a native build exists.

Nothing here changes DSP behaviour; heritage DSP and the 152 references are untouched.
