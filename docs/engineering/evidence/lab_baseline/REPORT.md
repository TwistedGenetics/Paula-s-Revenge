# DSP lab report

Build: compiler gcc 13.3.0, arch x86_64, build release  
Analysis self-calibration: **13 / 13 checks pass**.

## Oversampling filters

| measure | value |
|---|---|
| taps | 96 |
| dc_gain_db | -1.855e-07 |
| passband_ripple_db_0_20k | 0.07426 |
| gain_at_20k_db | -0.07334 |
| gain_at_22k_db | -1.261 |
| gain_at_24k_nyquist_db | -6.021 |
| worst_alias_into_0_20k_db | -41.51 |
| stopband_min_atten_above_28k_db | 41.51 |
| atten_at_26k_db | 17.38 |
| atten_at_28k_db | 41.5 |
| atten_at_30k_db | 102.2 |
| atten_at_32k_db | 83.71 |
| atten_at_36k_db | 92.63 |
| atten_at_40k_db | 104.2 |
| group_delay_high_rate | 47.5 |
| group_delay_out_samples_48k | 11.88 |
| os4_roundtrip_impulse_peak_at | 23 |
| os4_roundtrip_impulse_group_delay_1k | 23 |
| os4_roundtrip_impulse_gain_1k_db | 0.0002839 |
| os2_roundtrip_impulse_peak_at | 14 |
| os2_roundtrip_impulse_group_delay_1k | 14.5 |
| os2_roundtrip_impulse_gain_1k_db | -6.023e-05 |
| os2_declared_kLatency | 15 |

## Effect latency (impulse at defaults; dry = MIX 0)

| effect | reported | dry path delay | default peak at | mismatch |
|---|---|---|---|---|
| FILTER | 0 | 0 | 3 |  |
| DRIVE | 0 | 0 | 0 |  |
| COMPRESSOR | 0 | 0 | 0 |  |
| DELAY | 0 | 0 | 0 |  |
| REVERB | 0 | 0 | 0 |  |
| CHORUS | 0 | 0 | 0 |  |
| VAST | 0 | 0 | 0 |  |
| SPACE | 0 | 0 | 0 |  |
| TAPE_ECHO | 0 | 0 | 0 |  |
| ENSEMBLE | 0 | 0 | 0 |  |
| ROOMS | 0 | 0 | 0 |  |
| SPRING | 0 | 0 | 0 |  |
| DUB_DELAY | 0 | 0 | 0 |  |
| BBD_DELAY | 0 | 0 | 0 |  |
| GRAIN_DELAY | 0 | 0 | 0 |  |
| MULTI_TAP | 0 | 0 | 0 |  |
| FLANGER | 0 | 0 | 0 |  |
| PHASER | 0 | 0 | 0 |  |
| ROTARY | 0 | 0 | 107 |  |
| TREMOLO | 0 | n/a | 0 |  |
| FREQ_SHIFTER | 0 | 0 | 0 |  |
| AUTO_FILTER | 0 | 0 | 11 |  |
| DIMENSION | 0 | 0 | 0 |  |
| MORPH_FILTER | 0 | 0 | 2 |  |
| PHAT_CRUSHER | 0 | 15 | 15 | **YES** |

## Real-time: allocations and block times (128 samples at 48 kHz, deadline 2667 us)

| kind | name | allocs first 50 blocks | allocs in 1500 steady blocks | allocs on a settings change | p50 us | p99 us | p99.9 us | max us |
|---|---|---|---|---|---|---|---|---|
| synth | SUB | 50 | 1500 | 7 | 22.9 | 40.7 | 78.5 | 131.4 |
| synth | ACID | 50 | 1500 | 6 | 39.5 | 66.8 | 80.0 | 139.2 |
| synth | REESE | 53 | 1500 | 7 | 54.5 | 99.2 | 113.6 | 118.5 |
| synth | RAVE | 90 | 2248 | 7 | 162.5 | 290.4 | 373.0 | 380.3 |
| synth | TG101 | 50 | 1500 | 7 | 50.9 | 67.4 | 78.7 | 121.4 |
| synth | PAD | 50 | 1500 | 9 | 188.8 | 217.7 | 248.7 | 413.2 |
| synth | MORPH | 62 | 1500 | 7 | 159.6 | 305.3 | 740.7 | 992.9 |
| synth | ROM | 62 | 1500 | 7 | 8.8 | 18.8 | 27.8 | 42.8 |
| synth | CRAFTY | 50 | 1500 | 8 | 11.1 | 21.7 | 30.0 | 34.9 |
| synth | HELIX | 50 | 1500 | 8 | 13.8 | 27.5 | 40.2 | 63.2 |
| synth | DRUM808 | 0 | 0 | 7 | 142.1 | 252.3 | 354.1 | 591.3 |
| synth | DRUM909 | 0 | 0 | 7 | 144.3 | 208.0 | 250.0 | 329.4 |
| synth | GRAIN | 50 | 1500 | 7 | 23.3 | 44.3 | 139.6 | 970.7 |
| effect | FILTER | 0 | 0 | 0 | 1.6 | 1.6 | 14.3 | 29.7 |
| effect | DRIVE | 0 | 0 | 0 | 3.8 | 6.3 | 22.7 | 89.5 |
| effect | COMPRESSOR | 0 | 0 | 0 | 3.9 | 4.3 | 22.4 | 30.2 |
| effect | DELAY | 0 | 0 | 0 | 1.3 | 1.6 | 16.3 | 78.0 |
| effect | REVERB | 0 | 0 | 0 | 3.8 | 4.5 | 24.6 | 89.9 |
| effect | CHORUS | 0 | 0 | 0 | 3.7 | 4.6 | 23.8 | 26.0 |
| effect | VAST | 0 | 0 | 0 | 39.8 | 93.0 | 1637.9 | 3419.0 |
| effect | SPACE | 0 | 0 | 0 | 66.3 | 103.2 | 137.2 | 176.3 |
| effect | TAPE_ECHO | 0 | 0 | 0 | 36.2 | 65.7 | 135.3 | 1337.5 |
| effect | ENSEMBLE | 0 | 0 | 0 | 11.2 | 25.2 | 76.9 | 866.4 |
| effect | ROOMS | 0 | 0 | 0 | 89.1 | 123.2 | 153.6 | 186.6 |
| effect | SPRING | 0 | 0 | 0 | 45.8 | 72.6 | 96.2 | 113.9 |
| effect | DUB_DELAY | 0 | 0 | 0 | 56.4 | 70.9 | 78.9 | 82.4 |
| effect | BBD_DELAY | 0 | 0 | 0 | 8.0 | 17.8 | 25.2 | 45.3 |
| effect | GRAIN_DELAY | 0 | 0 | 0 | 6.3 | 11.5 | 26.0 | 49.9 |
| effect | MULTI_TAP | 0 | 0 | 0 | 8.8 | 17.7 | 22.5 | 29.7 |
| effect | FLANGER | 0 | 0 | 0 | 6.8 | 15.5 | 32.7 | 111.5 |
| effect | PHASER | 0 | 0 | 0 | 14.0 | 26.3 | 45.9 | 54.5 |
| effect | ROTARY | 0 | 0 | 0 | 42.2 | 62.9 | 331.4 | 1952.9 |
| effect | TREMOLO | 0 | 0 | 0 | 7.6 | 17.6 | 25.5 | 231.6 |
| effect | FREQ_SHIFTER | 0 | 0 | 0 | 6.7 | 12.8 | 25.5 | 37.1 |
| effect | AUTO_FILTER | 0 | 0 | 0 | 9.2 | 20.8 | 27.8 | 28.0 |
| effect | DIMENSION | 0 | 0 | 0 | 2.9 | 3.6 | 16.0 | 20.8 |
| effect | MORPH_FILTER | 0 | 0 | 0 | 9.9 | 23.2 | 34.4 | 41.7 |
| effect | PHAT_CRUSHER | 0 | 0 | 0 | 71.9 | 90.9 | 126.4 | 1323.0 |

## Numerical safety (one bad input sample into each effect)

| effect | NaN | Inf | 1e30 | denormals |
|---|---|---|---|---|
| FILTER | **96000 bad, never recovers** | **96000 bad, never recovers** | ok | ok |
| DRIVE | 1 bad, recovers | 1 bad, recovers | ok | ok |
| COMPRESSOR | 1 bad, recovers | 1 bad, recovers | ok | ok |
| DELAY | **84482 bad, never recovers** | **84482 bad, never recovers** | ok | ok |
| REVERB | **185581 bad, never recovers** | **185581 bad, never recovers** | ok | ok |
| CHORUS | **8724 bad, never recovers** | **8724 bad, never recovers** | ok | ok |
| VAST | **170199 bad, never recovers** | **170199 bad, never recovers** | ok | ok |
| SPACE | **186515 bad, never recovers** | **186515 bad, never recovers** | ok | ok |
| TAPE_ECHO | **168991 bad, never recovers** | **168991 bad, never recovers** | ok | ok |
| ENSEMBLE | **191665 bad, never recovers** | **191665 bad, never recovers** | ok | ok |
| ROOMS | **189125 bad, never recovers** | **189125 bad, never recovers** | ok | ok |
| SPRING | **188435 bad, never recovers** | **188435 bad, never recovers** | ok | ok |
| DUB_DELAY | **140162 bad, never recovers** | **140162 bad, never recovers** | ok | ok |
| BBD_DELAY | **81602 bad, never recovers** | **81602 bad, never recovers** | ok | ok |
| GRAIN_DELAY | **849 bad, never recovers** | **849 bad, never recovers** | ok | ok |
| MULTI_TAP | **168965 bad, never recovers** | **168965 bad, never recovers** | ok | ok |
| FLANGER | **95768 bad, never recovers** | 5 bad, recovers | ok | ok |
| PHASER | **96000 bad, never recovers** | **96000 bad, never recovers** | ok | ok |
| ROTARY | **191906 bad, never recovers** | 1 bad, recovers | ok | ok |
| TREMOLO | 1 bad, recovers | 1 bad, recovers | ok | ok |
| FREQ_SHIFTER | **96000 bad, never recovers** | **96000 bad, never recovers** | ok | ok |
| AUTO_FILTER | **96000 bad, never recovers** | 1 bad, recovers | ok | ok |
| DIMENSION | **191743 bad, never recovers** | **191743 bad, never recovers** | ok | ok |
| MORPH_FILTER | **96000 bad, never recovers** | 1 bad, recovers | ok | ok |
| PHAT_CRUSHER | **96000 bad, never recovers** | 1 bad, recovers | ok | ok |

## Block-size consistency (1, 7, 64, 480 vs 512)

52 comparisons; 0 differ.


## Dense MIDI (N note-ons and N note-offs in one block, then 4 s)

| synth | N | allocations | level after 4 s | stuck |
|---|---|---|---|---|
| SUB | 64 | 2 | 0 |  |
| ACID | 64 | 2 | 1.89e-42 |  |
| REESE | 64 | 8 | 6.41e-42 |  |
| RAVE | 64 | 81 | 6.18e-07 |  |
| TG101 | 64 | 2 | 0 |  |
| PAD | 64 | 1 | 3.98e-08 |  |
| MORPH | 64 | 17 | 5.99e-08 |  |
| ROM | 64 | 17 | 0 |  |
| CRAFTY | 64 | 1 | 0 |  |
| HELIX | 64 | 1 | 0 |  |
| DRUM808 | 64 | 0 | 7.23e-05 |  |
| DRUM909 | 64 | 0 | 0.000174 |  |
| GRAIN | 64 | 1 | 0 |  |
| SUB | 1500 | 5 | 0.858 | **YES** |
| ACID | 1500 | 5 | 0.467 | **YES** |
| REESE | 1500 | 11 | 0.977 | **YES** |
| RAVE | 1500 | 1036 | 5.3e-06 |  |
| TG101 | 1500 | 5 | 0.352 | **YES** |
| PAD | 1500 | 3 | 1.08 | **YES** |
| MORPH | 1500 | 12 | 3.95 | **YES** |
| ROM | 1500 | 12 | 0 |  |
| CRAFTY | 1500 | 3 | 0.941 | **YES** |
| HELIX | 1500 | 2 | 1.38 | **YES** |
| DRUM808 | 1500 | 2 | 7.23e-05 |  |
| DRUM909 | 1500 | 2 | 0.000174 |  |
| GRAIN | 1500 | 3 | 1.58 | **YES** |

## Held notes: non-harmonic energy in 20 Hz-20 kHz, and the excess over the highest rate (alias estimate)

Alias estimate = in-band non-harmonic power above the 384 kHz render's, relative to the total (dBc; left channel). Convergence = change in non-harmonic level between the two highest rates (small = the reference is converged). Non-harmonic energy also includes legitimate content (detune, chorus, noise, modulation): only the excess over the reference is attributed to aliasing.

**Reading:** a row is *classifiable* when the estimate falls (or stays) as the rate rises and the top two rates agree within 3 dB; otherwise the default patch's modulation/detune/noise dominates and the row needs a static patch (G4) before any conclusion. This table is a first baseline of default patches, not a verdict.

| synth | note | f0 Hz | 44.1k | 48k | 96k | 192k | convergence dB | classifiable |
|---|---|---|---|---|---|---|---|---|
| ACID | 36 | 65.4 | -115.2 | -83.2 | -112.7 | < -120 | 0.07 | yes |
| ACID | 60 | 261.6 | -78.3 | -80.0 | -85.1 | -90.5 | 21.75 | no |
| ACID | 84 | 1046.5 | -45.3 | -48.3 | -56.4 | -65.7 | 2.97 | yes |
| CRAFTY | 36 | 65.4 | -60.5 | -60.6 | < -120 | < -120 | 0.00 | yes |
| CRAFTY | 60 | 261.6 | -55.2 | -42.6 | -68.7 | -89.4 | 0.00 | yes |
| CRAFTY | 84 | 1046.5 | -57.9 | -35.2 | -64.8 | -85.8 | 0.00 | yes |
| HELIX | 36 | 32.7 | -85.6 | -84.5 | -91.0 | -87.0 | 1.85 | no |
| HELIX | 60 | 130.8 | < -120 | < -120 | < -120 | < -120 | 0.09 | yes |
| HELIX | 84 | 523.3 | -43.4 | -44.0 | -49.5 | -52.8 | 0.08 | yes |
| MORPH | 36 | 65.4 | < -120 | < -120 | < -120 | < -120 | 0.01 | yes |
| MORPH | 60 | 32.7 | < -120 | < -120 | < -120 | < -120 | 0.01 | yes |
| MORPH | 84 | 2093.0 | < -120 | < -120 | < -120 | < -120 | 0.02 | yes |
| PAD | 36 | 32.7 | < -120 | < -120 | < -120 | < -120 | 1.28 | yes |
| PAD | 60 | 32.7 | < -120 | < -120 | < -120 | < -120 | 2.72 | yes |
| PAD | 84 | 523.3 | -22.7 | -24.2 | < -120 | < -120 | 0.92 | yes |
| RAVE | 36 | 16.4 | < -120 | < -120 | < -120 | < -120 | 0.00 | yes |
| RAVE | 60 | 32.7 | < -120 | < -120 | < -120 | < -120 | 0.00 | yes |
| RAVE | 84 | 130.8 | < -120 | < -120 | < -120 | < -120 | 0.00 | yes |
| REESE | 36 | 32.7 | -34.4 | -34.4 | -34.6 | -35.5 | 0.35 | yes |
| REESE | 60 | 65.4 | < -120 | < -120 | < -120 | -55.5 | 0.00 | no |
| REESE | 84 | 261.6 | < -120 | < -120 | -43.9 | -44.1 | 0.01 | no |
| ROM | 36 | 523.3 | < -120 | < -120 | < -120 | < -120 | 0.00 | yes |
| ROM | 60 | 2093.0 | < -120 | < -120 | < -120 | < -120 | 0.00 | yes |
| ROM | 84 | 8372.0 | < -120 | < -120 | < -120 | < -120 | 0.00 | yes |
| SUB | 36 | 65.4 | < -120 | < -120 | < -120 | < -120 | 4.34 | no |
| SUB | 60 | 261.6 | < -120 | < -120 | < -120 | < -120 | 3.02 | no |
| SUB | 84 | 1046.5 | < -120 | < -120 | < -120 | < -120 | 2.91 | yes |
| TG101 | 36 | 65.4 | < -120 | -76.8 | < -120 | < -120 | 14.28 | no |
| TG101 | 60 | 261.6 | -67.0 | -67.9 | -77.9 | < -120 | 6.19 | no |
| TG101 | 84 | 1046.5 | -57.3 | -58.1 | -64.7 | -72.9 | 3.18 | no |
