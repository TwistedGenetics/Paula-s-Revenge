# Engineering issue register

Source of truth: `docs/engineering/register_data.py` (generates this file and `issues.json`). Audit snapshot `e9348ec`; every item was checked against the source at that commit, which is where this branch starts.

Audit items: **121** (all 121 IDs kept). New items found while checking: **130**.

| Disposition | Count |
|---|---|
| BY-DESIGN | 10 |
| CONFIRMED | 167 |
| CONFIRMED-MEASURE | 55 |
| NOT-REPRODUCED | 4 |
| OBSERVED | 8 |
| OBSERVED - reproduced on Linux under CPU contention; Windows cause not established | 1 |
| PARTIAL | 5 |
| UNVERIFIED | 1 |

| Status | Count |
|---|---|
| CORRECTED | 63 |
| FIXED | 67 |
| HELD | 4 |
| IN-PROGRESS | 1 |
| OPEN | 116 |

Status HELD: a measured DSP algorithm change kept on branch engineering/dsp-held for evaluation after DSP-Lab M2 / M3 (owner decision 2026-11-30); the reference implementation is on this branch. Dispositions: CONFIRMED (true of the code, fix planned) · CONFIRMED-MEASURE (pattern present; the DSP lab decides whether it's a defect) · PARTIAL · NOT-REPRODUCED (no current caller can trigger it; hardened only) · NEEDS-RUNTIME (sanitizer / soak) · BY-DESIGN (intended character).

## Summary

| ID | Title | Pri | Disposition | Gate | Status |
|---|---|---|---|---|---|
| [PR-AUD-001](#pr-aud-001) | Blocking audio callback spinlock | H | CONFIRMED | G2 | OPEN |
| [PR-AUD-002](#pr-aud-002) | Callback heap allocation | H | CONFIRMED | G2 | FIXED |
| [PR-AUD-003](#pr-aud-003) | Acid post-decimation protection | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-AUD-004](#pr-aud-004) | Acid MIDI capacity mismatch | H | CONFIRMED | G2 | FIXED |
| [PR-AUD-005](#pr-aud-005) | Acid held-note storage | M | CONFIRMED | G2 | FIXED |
| [PR-AUD-006](#pr-aud-006) | Acid stable sort | H | CONFIRMED | G2 | FIXED |
| [PR-AUD-007](#pr-aud-007) | Lazy FIR initialization | M | PARTIAL | G2 | FIXED |
| [PR-AUD-008](#pr-aud-008) | Latency clamping | M | CONFIRMED | G3 | FIXED |
| [PR-AUD-009](#pr-aud-009) | External MIDI buffer growth | M | CONFIRMED | G2 | FIXED |
| [PR-AUD-010](#pr-aud-010) | Shared MIDI infrastructure | H | CONFIRMED | G2 | FIXED |
| [PR-AUD-011](#pr-aud-011) | Studio FIR shift-register cost | M | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-AUD-012](#pr-aud-012) | PhatCrusher latency reporting | H | CONFIRMED | G3 | FIXED |
| [PR-AUD-013](#pr-aud-013) | Return-bus compensation | H | CONFIRMED | G3 | FIXED |
| [PR-AUD-014](#pr-aud-014) | Future-block MIDI events | H | NOT-REPRODUCED | G3 | OPEN |
| [PR-AUD-015](#pr-aud-015) | Final numerical containment | H | CONFIRMED | G2 | FIXED |
| [PR-AUD-016](#pr-aud-016) | Serialization under lock | H | CONFIRMED | G2 | FIXED |
| [PR-AUD-017](#pr-aud-017) | Recorder lifecycle allocation | H | CONFIRMED | G2 | FIXED |
| [PR-AUD-018](#pr-aud-018) | Project replacement lock | H | CONFIRMED | G2 | FIXED |
| [PR-AUD-019](#pr-aud-019) | PPQ tempo error | H | CONFIRMED | G3 | FIXED |
| [PR-AUD-020](#pr-aud-020) | Plugin bus negotiation | H | CONFIRMED | G3 | FIXED |
| [PR-AUD-021](#pr-aud-021) | Oversized plugin instrument block | H | NOT-REPRODUCED | G3 | FIXED |
| [PR-AUD-022](#pr-aud-022) | Hosted transport block offset | H | CONFIRMED | G3 | FIXED |
| [PR-AUD-023](#pr-aud-023) | Async plugin load lifetime | H | CONFIRMED | G2 | FIXED |
| [PR-AUD-024](#pr-aud-024) | Bounce tail truncation | M | CONFIRMED | G3 | FIXED |
| [PR-AUD-025](#pr-aud-025) | Offline latency alignment | H | PARTIAL | G3 | FIXED |
| [PR-AUD-026](#pr-aud-026) | Crafty buffered event latency | H | CONFIRMED | G3 | FIXED |
| [PR-AUD-027](#pr-aud-027) | Helix wavetable lifecycle | H | CONFIRMED | G2 | FIXED |
| [PR-AUD-028](#pr-aud-028) | Helix playing flag | M | CONFIRMED | G3 | FIXED |
| [PR-AUD-029](#pr-aud-029) | Granular static scale vectors | M | CONFIRMED | G2 | FIXED |
| [PR-AUD-030](#pr-aud-030) | Drum event ordering | H | NOT-REPRODUCED | G2 | FIXED |
| [PR-AUD-031](#pr-aud-031) | Drum panic timing | H | CONFIRMED | G3 | FIXED |
| [PR-AUD-032](#pr-aud-032) | Drum decimator latency | H | CONFIRMED | G3 | FIXED |
| [PR-AUD-033](#pr-aud-033) | Choppage MIDI overflow | H | CONFIRMED | G2 | FIXED |
| [PR-AUD-034](#pr-aud-034) | Choppage concurrent session access | H | CONFIRMED | G2 | FIXED |
| [PR-DSP-001](#pr-dsp-001) | Oversampling filter quality | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-002](#pr-dsp-002) | Helix oscillator quality | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-003](#pr-dsp-003) | Reese pre-oversampling drive | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-004](#pr-dsp-004) | Reese fixed DC blocker | M | CONFIRMED | G4 | OPEN |
| [PR-DSP-005](#pr-dsp-005) | Fixed smoothing coefficients | M | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-006](#pr-dsp-006) | Internal overload protection | M | BY-DESIGN | G4 | OPEN |
| [PR-DSP-007](#pr-dsp-007) | ROM sample interpolation | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-008](#pr-dsp-008) | Shared oversampling | M | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-DSP-009](#pr-dsp-009) | DriveFx aliasing | H | CONFIRMED-MEASURE | G4 | HELD |
| [PR-DSP-010](#pr-dsp-010) | EQ coefficient transitions | H | CONFIRMED | G4 | OPEN |
| [PR-DSP-011](#pr-dsp-011) | Compressor automation | M | CONFIRMED | G4 | OPEN |
| [PR-DSP-012](#pr-dsp-012) | MegaFilter nonlinear feedback | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-013](#pr-dsp-013) | MegaFilter nonlinear aliasing | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-014](#pr-dsp-014) | MorphFilter state transitions | M | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-015](#pr-dsp-015) | MorphFilter output protection | M | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-016](#pr-dsp-016) | Vast feedback stability | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-017](#pr-dsp-017) | Rooms damping | M | CONFIRMED | G4 | OPEN |
| [PR-DSP-018](#pr-dsp-018) | Dub feedback above unity | H | BY-DESIGN | G4 | OPEN |
| [PR-DSP-019](#pr-dsp-019) | Hilbert coefficients and reset | M | PARTIAL | G4 | OPEN |
| [PR-DSP-020](#pr-dsp-020) | Frequency shifter foldback | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-021](#pr-dsp-021) | Block-dependent meter decay | M | CONFIRMED | G4 | OPEN |
| [PR-DSP-022](#pr-dsp-022) | True-peak and loudness metering | L | CONFIRMED | G6 | OPEN |
| [PR-DSP-023](#pr-dsp-023) | Master limiter transparency | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-024](#pr-dsp-024) | Rave base-rate saturation | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-025](#pr-dsp-025) | MorphSynth drive | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-026](#pr-dsp-026) | Crafty fixed-rate SRC | H | CONFIRMED-MEASURE | G4 | HELD |
| [PR-DSP-027](#pr-dsp-027) | Helix transport PPQ | M | CONFIRMED | G3 | FIXED |
| [PR-DSP-028](#pr-dsp-028) | Sub waveform morph | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-029](#pr-dsp-029) | Granular linear interpolation | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-030](#pr-dsp-030) | TG101 post-decimation protection | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-031](#pr-dsp-031) | Drum post-decimation clipping | M | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-032](#pr-dsp-032) | Choppage slice interpolation | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-033](#pr-dsp-033) | Choppage distortion | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-034](#pr-dsp-034) | Choppage echo transitions | M | CONFIRMED | G4 | FIXED |
| [PR-DSP-035](#pr-dsp-035) | Crafty approximate math | M | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-036](#pr-dsp-036) | Crafty wavetable resolution | H | BY-DESIGN | G4 | OPEN |
| [PR-DSP-037](#pr-dsp-037) | Crafty mip transitions | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-038](#pr-dsp-038) | Crafty modulation aliasing | H | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-039](#pr-dsp-039) | Crafty reconstruction clipping | H | CONFIRMED | G4 | FIXED |
| [PR-DSP-040](#pr-dsp-040) | Crafty ladder feedback | M | BY-DESIGN | G4 | OPEN |
| [PR-DSP-041](#pr-dsp-041) | Crafty quantized FX memory | M | BY-DESIGN | G6 | OPEN |
| [PR-DSP-042](#pr-dsp-042) | Choppage slice isolation | H | PARTIAL | G4 | FIXED |
| [PR-DSP-043](#pr-dsp-043) | Choppage stutter timing | M | CONFIRMED | G4 | FIXED |
| [PR-DSP-044](#pr-dsp-044) | Akaizer integer processing | L | BY-DESIGN | G6 | OPEN |
| [PR-DSP-045](#pr-dsp-045) | Ensemble saturation | M | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-046](#pr-dsp-046) | Space shimmer | M | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-047](#pr-dsp-047) | Tape Echo latency correction | M | CONFIRMED-MEASURE | G3 | OPEN |
| [PR-DSP-048](#pr-dsp-048) | BBD model accuracy | L | BY-DESIGN | G6 | OPEN |
| [PR-DSP-049](#pr-dsp-049) | GrainFx pitch-shift artifacts | M | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-050](#pr-dsp-050) | MultiTap mono input | L | BY-DESIGN | G6 | OPEN |
| [PR-DSP-051](#pr-dsp-051) | Through-zero Flanger | M | CONFIRMED-MEASURE | G3 | OPEN |
| [PR-DSP-052](#pr-dsp-052) | Phaser nonlinear feedback | M | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-053](#pr-dsp-053) | Rotary model validation | L | CONFIRMED-MEASURE | G6 | OPEN |
| [PR-DSP-054](#pr-dsp-054) | AutoFilter modulation | M | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-DSP-055](#pr-dsp-055) | Dimension mono compatibility | M | CONFIRMED-MEASURE | G4 | OPEN |
| [PR-SW-001](#pr-sw-001) | Unbounded project decompression | H | CONFIRMED | G2 | FIXED |
| [PR-SW-002](#pr-sw-002) | Sample payload validation | H | CONFIRMED | G2 | FIXED |
| [PR-SW-003](#pr-sw-003) | Floating-point deserialization | H | CONFIRMED | G2 | FIXED |
| [PR-SW-004](#pr-sw-004) | Autosave success reporting | H | CONFIRMED | G2 | FIXED |
| [PR-SW-005](#pr-sw-005) | Unlocked project snapshot | H | NOT-REPRODUCED | G2 | FIXED |
| [PR-SW-006](#pr-sw-006) | Radio worker lifetime | H | CONFIRMED | G2 | FIXED |
| [PR-SW-007](#pr-sw-007) | Crafty shared scratch | H | CONFIRMED | G2 | FIXED |
| [PR-QA-001](#pr-qa-001) | Aliasing reference convergence | H | CONFIRMED | G1 | OPEN |
| [PR-QA-002](#pr-qa-002) | Performance diagnostics | H | CONFIRMED | G1 | FIXED |
| [PR-QA-003](#pr-qa-003) | Aliasing coverage | H | CONFIRMED | G4 | OPEN |
| [PR-QA-004](#pr-qa-004) | Always-passing assertion | H | CONFIRMED | G1 | FIXED |
| [PR-QA-005](#pr-qa-005) | Measurement export errors | H | CONFIRMED | G1 | FIXED |
| [PR-QA-006](#pr-qa-006) | CTest integration | M | PARTIAL | G1 | FIXED |
| [PR-QA-007](#pr-qa-007) | Transient detection benchmark | M | CONFIRMED | G4 | OPEN |
| [PR-PERF-001](#pr-perf-001) | Reese envelope caching | M | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-002](#pr-perf-002) | Reese pitch calculations | M | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-003](#pr-perf-003) | Inaudible sub oscillator | M | CONFIRMED | G5 | OPEN |
| [PR-PERF-004](#pr-perf-004) | Inactive oversampling | M | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-005](#pr-perf-005) | ROM invariant calculations | M | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-006](#pr-perf-006) | Pad glide coefficient | M | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-007](#pr-perf-007) | Delay buffer memory | M | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-008](#pr-perf-008) | Zero-delay fast path | M | CONFIRMED | G5 | OPEN |
| [PR-PERF-009](#pr-perf-009) | Full instrument scans | M | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-010](#pr-perf-010) | Muted instrument rendering | M | BY-DESIGN | G5 | OPEN |
| [PR-PERF-011](#pr-perf-011) | Spring invariant feedback | M | CONFIRMED | G5 | OPEN |
| [PR-PERF-012](#pr-perf-012) | Dry/wet trigonometry | L | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-013](#pr-perf-013) | PhatCrusher workload | M | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-014](#pr-perf-014) | Modulation table clearing | L | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-015](#pr-perf-015) | Shared SIMD | M | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-016](#pr-perf-016) | Multicore feasibility | L | CONFIRMED-MEASURE | G5 | OPEN |
| [PR-PERF-017](#pr-perf-017) | Helix/Crafty parameter scans | M | CONFIRMED | G5 | OPEN |
| [PR-PERF-018](#pr-perf-018) | Tremolo invariant denominator | L | CONFIRMED | G5 | OPEN |
| [NEW-001](#new-001) | Synth update() allocates on the audio thread | H | CONFIRMED | G2 | FIXED |
| [NEW-002](#new-002) | Second always-true assertion | H | CONFIRMED | G1 | FIXED |
| [NEW-003](#new-003) | One NaN/Inf sample permanently poisons most effects | H | CONFIRMED | G2 | FIXED |
| [NEW-004](#new-004) | Helix's retired-table queue had two consumers | H | CONFIRMED | G2 | FIXED |
| [NEW-005](#new-005) | CRAFTY builds wavetable banks on the audio thread | L | BY-DESIGN | G5 | OPEN |
| [NEW-006](#new-006) | GRANULAR silent in sanitizer builds (GCC 13 miscompile) | L | CONFIRMED | G2 | FIXED |
| [NEW-007](#new-007) | Base-rate and 4x polyBLEP oscillators fold back | H | CONFIRMED | G4 | HELD |
| [NEW-008](#new-008) | Modulation tables built on the audio thread on first use | M | CONFIRMED | G2 | FIXED |
| [NEW-009](#new-009) | Long System Exclusive input allocates on the audio thread | M | CONFIRMED | G2 | FIXED |
| [NEW-010](#new-010) | MIDI events outside an oversized block are dropped (a stuck note) | L | CONFIRMED | G3 | FIXED |
| [NEW-011](#new-011) | A failed autosave isn't retried until the song changes again | L | CONFIRMED | G2 | FIXED |
| [NEW-012](#new-012) | Crash recovery offers only the newest autosave | L | CONFIRMED | G6 | FIXED |
| [NEW-013](#new-013) | An older session's autosave can be offered after a crash | L | CONFIRMED | G6 | FIXED |
| [NEW-014](#new-014) | No frozen song files guard backwards compatibility | M | CONFIRMED | G2 | IN-PROGRESS |
| [NEW-015](#new-015) | Damaged song files were only tested for the audited fields | M | CONFIRMED | G2 | FIXED |
| [NEW-016](#new-016) | MIDI notes below C-1 all play and release as the same note | L | CONFIRMED | G6 | OPEN |
| [NEW-017](#new-017) | A damaged loop (start + length past 2^31) was accepted as a loop | M | CONFIRMED | G2 | FIXED |
| [NEW-018](#new-018) | CRAFTY's arpeggiator / sequencer depended on the host's block size (a regression of the PR-AUD-026 fix) | M | CONFIRMED | G3 | FIXED |
| [NEW-019](#new-019) | Save / Save As could delete the song it was replacing when the final rename failed | H | CONFIRMED | G2 | FIXED |
| [NEW-020](#new-020) | A song file cut short (an interrupted copy, a sync still under way) opened silently as if it were whole | H | CONFIRMED | G2 | FIXED |
| [NEW-021](#new-021) | A sample longer than 2^24 frames (a 5-minute take or bounce at 88.2 kHz and above) reopened cut, and the rest of the song misread | H | CONFIRMED | G2 | FIXED |
| [NEW-022](#new-022) | Undo of an instrument step brought a plug-in instrument back with the settings of the last save / autosave, not those it had at the step | M | CONFIRMED | G2 | FIXED |
| [NEW-023](#new-023) | An autosave's label could name the previous song's file after a refused or interrupted label rename: SAVE after recovery overwrote that song | H | CONFIRMED | G2 | FIXED |
| [NEW-024](#new-024) | A loop of exactly 4 frames ending at END is not looped by the voice: it plays once | L | CONFIRMED | G2 | OPEN |
| [NEW-025](#new-025) | RENDER WAV, stems, CV files and sample export reported a failed write (disk full, removed drive) as done, and deleted the file being replaced before writing | H | CONFIRMED | G2 | FIXED |
| [NEW-026](#new-026) | Windows: opening a song (replaceSong) took 0.06-10 s, and the audio waited up to 110 ms, in the PR-AUD-018 lock profile of both Beta 3.1 builds (Beta 3: 3 ms, no waits) | H | OBSERVED - reproduced on Linux under CPU contention; Windows cause not established | G2 | OPEN |
| [NEW-027](#new-027) | Reverse playback outside the band-limited-step path reads the nearest frame (no interpolation), while forward playback there interpolates (CLEAN linear included) | M | CONFIRMED-MEASURE | G2 | OPEN |
| [NEW-028](#new-028) | STOP cuts every sounding sequencer voice dead at once (a hard cut, a possible click); running release tails carry on | M | CONFIRMED-MEASURE | G2 | OPEN |
| [NEW-029](#new-029) | The output stage's safety limiter keeps its gain reduction across a song load or exchange: a new song played within about 150 ms of replacing a loud one starts quieter | L | CONFIRMED-MEASURE | G2 | OPEN |
| [NEW-030](#new-030) | LOAD INSTRUMENT frees the old instrument (its sample data) while holding the audio lock | M | CONFIRMED | G2 | FIXED |
| [NEW-031](#new-031) | Windows: the native GUI acceptance run (ui2_test) stopped before its end in Test Build 3 | M | OBSERVED | G2 | CORRECTED |
| [NEW-033](#new-033) | TABLE page: a negative NOTE typed over a cell that has a value lost its minus (-12 over +05 gave +12) | L | CONFIRMED | G1 | CORRECTED |
| [NEW-034](#new-034) | TABLE: note OFF does not end a table on a sample - a later E9 / 9 / P / S row starts the cut sound again | M | CONFIRMED | G2 | CORRECTED |
| [NEW-035](#new-035) | TABLE cell help on the right shows the pattern's meaning of a command (E9Y / ECY ignore Y in a table; 9, 1, 2 act once a row there); tableAllows() accepts every E command though only E1 / 2 / 8 / 9 / A / B / C act | L | CONFIRMED | G1 | CORRECTED |
| [NEW-036](#new-036) | macOS: the autosave thread overflows its 512 KB stack - two Songs (~265 KB each with the TABLE BANK) on it; app.processor stopped with a bus error | H | CONFIRMED | G2 | CORRECTED |
| [NEW-037](#new-037) | FX page: a plug-in's native editor did not appear when the plug-in was loaded or picked - only after leaving the FX page and coming back | H | CONFIRMED | G1 | CORRECTED |
| [NEW-038](#new-038) | FX page: after DETACH the plug-in's editor disappeared and did not come back | H | CONFIRMED | G1 | CORRECTED |
| [NEW-039](#new-039) | The Mac: an AUv3 plug-in instrument couldn't be loaded - instruments were created synchronously only, and JUCE refuses an AUv3 there (effects had a background path) | M | CONFIRMED | G1 | CORRECTED |
| [NEW-040](#new-040) | Instrument page: a plug-in instrument just loaded whose editor is too big for the page is not opened in its own window (the page says it is too big; the FX page opens the window) | L | CONFIRMED | G2 | CORRECTED |
| [NEW-041](#new-041) | ATTACH on a plug-in editor too big for the page: the window closes and the page says it is too big - ui2_test TB7 expected it to stay in its window; which is intended is undecided | L | CONFIRMED | G2 | CORRECTED |
| [NEW-042](#new-042) | ui2_test: 'COPY a bank table, PASTE into instrument 03: rows in, its ON kept' failed once natively on macOS at 2560 x 1440 (passed at the other sizes and in Test Build 4) | L | UNVERIFIED | G2 | CORRECTED |
| [NEW-043](#new-043) | Windows: four ui2_test checks fail natively - TB5 NEW-037 (an FX plug-in's editor in the page at once; and after leaving and coming back), TB5 NEW-038 (DETACH: the window on the screen), TB7 VST3 ATTACH (the app's window has the keyboard again) | M | OBSERVED | G2 | OPEN |
| [NEW-044](#new-044) | TABLE: any command can be typed into a table row and is saved, but 27 of the registry's commands do nothing there (applyTableRow's default) - executing them in Test Build 6 would change how existing saved tables that contain them sound | M | CONFIRMED | G2 | CORRECTED |
| [NEW-045](#new-045) | Built-in FX: FILTER, DRIVE, COMPRESSOR, DELAY, REVERB and CHORUS read their parameters once a block with no smoothing - automation and modulation of them step at the block rate (zipper risk); smoothing them changes existing songs that move these parameters | M | CONFIRMED-MEASURE | G2 | OPEN |
| [NEW-046](#new-046) | DRIVE: RATE holds every Nth sample (N from the knob), so the same setting crushes less at 96 / 192 kHz than at 44.1 / 48 kHz | L | CONFIRMED-MEASURE | G2 | OPEN |
| [NEW-047](#new-047) | Switching from another full-width page (TABLE, HELP, CHORDS ...) to the MIXER did not lay the mixer out: opened that way first, it showed nothing (0 x 0); later it kept the size it had last time | M | CONFIRMED | G2 | CORRECTED |
| [NEW-048](#new-048) | NEW TABLE COMMANDS: a row after one with a lane command (0 / 3 / 4 / 5 / 6 / 7 / A / G) played that command's value as an arpeggio - e.g. G06 then empty rows jumped +6 semitones every third tick | H | CONFIRMED | G1 | CORRECTED |
| [NEW-049](#new-049) | ui2_test 'WORKBENCH: painting never holds the audio lock past 1 ms' failed once at 4.043 ms (Linux, both cores compiling) | L | OBSERVED | G3 | OPEN |
| [NEW-050](#new-050) | ui2_test TB7 'DETACH with the app's window moved - its window opens over the app's window' failed once (Linux / Xvfb, window at 65, 84) | L | OBSERVED | G3 | OPEN |
| [NEW-051](#new-051) | ui2_test (Debug, ASan + UBSan build): JUCE asserts twice that an AsyncUpdater was deleted off the message thread with an update pending, right after the TB7 VST3 section | L | OBSERVED | G3 | OPEN |
| [NEW-052](#new-052) | The WP7 legacy-render proof (bit-exact hashes of the effects before WP7) fails natively on macOS: 65 of 67 hashes differ - the hashes were written on Linux x86-64 by GCC | M | CONFIRMED | G1 | CORRECTED |
| [NEW-053](#new-053) | Windows builds have had no ASIO since Test Build 4: none of the workflow's three Steinberg downloads yields a usable SDK, and the SDK is neither pinned nor verified | H | CONFIRMED | G1 | OPEN |
| [NEW-054](#new-054) | Windows: ui2_test's TB5 s6.7 check and the five after it failed - the plug-in window's close is posted as a message, and the test waited a fixed 4 ms for it | M | CONFIRMED | G3 | OPEN |
| [NEW-056](#new-056) | The pattern's playing line, the arranger and the meters follow the line being scheduled, not the line being heard: with plug-in latency (a master insert such as FASTERMASTER, 78.3 ms) the display runs ahead of the sound; the same latency sits between a key and its sound | H | CONFIRMED-MEASURE | G2 | OPEN |
| [NEW-055](#new-055) | POLAR: the MORPH FILTER's LFO SHAPE selector stayed on the instrument's EQ page after its FX page - drawn over the EQ graph until another effect's page was opened | M | CONFIRMED | G3 | OPEN |
| [NEW-057](#new-057) | Routing and latency changed while playing: compensation lines switched their delay or destination at once - audio already in flight could be duplicated, played stale into another destination, dropped, or clicked; an effect inserted, removed or replaced, or taken out by PERFORMANCE, switched at once; a latent effect's BYPASS line held stale audio | H | CONFIRMED | G2 | OPEN |
| [NEW-058](#new-058) | The shared meters' history scan ended at a newer chunk's delay: after the latency fell or a route handed over, older chunks heard later were missed - the meter went dark while their sound was heard | M | CONFIRMED | G2 | OPEN |
| [NEW-059](#new-059) | The Player skipped the mixer as soon as the settings alone no longer needed it: routing switched off, or a latent effect removed, cut the audio still on its way and a group's or return's ringing tail | M | CONFIRMED | G2 | OPEN |
| [NEW-060](#new-060) | Rapid routing and latency changes could exhaust the transition capacity: a compensation line with all its taps busy dropped the oldest (stale, doubled or cut audio), changes closer than a crossfade doubled audio, and an effect slot changed while still fading lost its fade | H | CONFIRMED | G2 | OPEN |
| [NEW-061](#new-061) | Linked modulators depended on how the audio was split into blocks: a note or automation arriving inside a block was seen by a step that began before it, the routes applied the step computed ahead (up to 31 samples early), and a block that computed no step lost the links' offsets | M | CONFIRMED | G2 | OPEN |
| [NEW-062](#new-062) | Automation lanes are read one tick ahead of the playing row and hold at the line's end through the last tick of each line | L | CONFIRMED | G3 | OPEN |
| [NEW-105](#new-105) | A note that GROOVE or Mxx makes late, with a volume (Cxx), plays at full volume: the Cxx is lost | L | CONFIRMED | G2 | OPEN |
| [NEW-106](#new-106) | CHOPPAGE is silent in every render: RENDER WAV, stems, MP3, the archive's preview and bounces | H | CONFIRMED | G1 | OPEN |
| [NEW-107](#new-107) | A song saved while a CHOPPAGE break is missing, or still loading, loses that break's slices, settings, patterns and memories | H | CONFIRMED | G1 | OPEN |
| [NEW-108](#new-108) | An export is worked out in buffers of 1024 samples, live playing in the sound card's: a song with automation or modulation doesn't export exactly as it is heard | M | CONFIRMED | G2 | OPEN |
| [NEW-109](#new-109) | With ANTI-CLICK on and no audio running, opening another song waits longer than it should | L | CONFIRMED | G2 | OPEN |
| [NEW-110](#new-110) | After a project with late effects, the next one still counts their delay and plays the end of its sound | M | CONFIRMED | G1 | OPEN |
| [NEW-111](#new-111) | The animated logo's gradient fills its whole box on the Mac | L | CONFIRMED | G2 | OPEN |
| [NEW-112](#new-112) | The first save after a restart asks whether the file was changed on another computer | M | CONFIRMED | G2 | OPEN |
| [NEW-113](#new-113) | A new note on a track cuts the one before it dead, whatever its amp release | M | CONFIRMED | G2 | OPEN |
| [NEW-114](#new-114) | In stepped playback the end of a release clicks | M | CONFIRMED | G2 | OPEN |
| [NEW-115](#new-115) | A song's file changed by something else in the middle of a save, keeping its size and date, was overwritten and lost | M | CONFIRMED | G2 | OPEN |
| [NEW-116](#new-116) | Licences to settle before the app is given to anyone else | M | CONFIRMED | G1 | OPEN |
| [NEW-117](#new-117) | With ANTI-CLICK on, a note repeated inside its line still clicks | M | CONFIRMED | G2 | CORRECTED |
| [NEW-122](#new-122) | KEEP SLICES didn't ask when the song's notes played the whole sample, and Break Lab's renders could stop the window for seconds and take any amount of memory | M | CONFIRMED | G2 | CORRECTED |
| [NEW-126](#new-126) | PAD: a 13th note at once takes a voice without a fade, and can click | L | CONFIRMED | G2 | CORRECTED |
| [NEW-128](#new-128) | A song with a stretched sample couldn't be saved: SAVE, SAVE AS, the autosave and project folders refused it (IT READS BACK DIFFERENTLY) | H | CONFIRMED | G1 | CORRECTED |
| [NEW-129](#new-129) | A song that only automates ENV START or OSC PHASE wasn't marked for PW.21, so PW.20 would have dropped that silently | M | CONFIRMED | G1 | CORRECTED |
| [NEW-130](#new-130) | MIX: stopping the preview threw the ringing echoes of the instrument's effects onto another track at once | L | CONFIRMED | G2 | CORRECTED |
| [NEW-127](#new-127) | GRANULAR's dials can't be read in the smallest window (1040 x 681) while the modulation panel is open | L | CONFIRMED | G3 | CORRECTED |
| [NEW-124](#new-124) | On a Mac the dots of empty FX places stand up to 0.46 of a pixel beside their characters, where the limit is 0.45 | L | CONFIRMED | G2 | CORRECTED |
| [NEW-125](#new-125) | Break Lab: a preview that can't be made says nothing (delivered PW.19), and one slice played by itself was never held to 10 minutes | L | CONFIRMED | G2 | CORRECTED |
| [NEW-123](#new-123) | The report couldn't say whether the audio stopped at a device change, nor how many of the driver's dropouts came round one | L | CONFIRMED | G2 | CORRECTED |
| [NEW-121](#new-121) | The drawing-speed check timed the app and its measure at different moments, and stopped RC1's delivery by 0.1 ms | M | CONFIRMED | G1 | CORRECTED |
| [NEW-119](#new-119) | The whole manual was laid out again at every size the window took, with HELP shut | M | CONFIRMED | G2 | CORRECTED |
| [NEW-120](#new-120) | RC1's first Mac preflight failed in three parts: the encoder left behind, a wait too short, and one program holding every closed window's leavings | H | CONFIRMED | G1 | CORRECTED |
| [NEW-118](#new-118) | SAVE could put a song over a file that is there but can't be read | M | CONFIRMED | G1 | CORRECTED |
| [NEW-104](#new-104) | The animated logo between two passages isn't, on the Mac, pixel for pixel the still logo | L | CONFIRMED | G2 | OPEN |
| [NEW-103](#new-103) | A note with a delay (EDx) and a volume (Cxx) plays at full volume: the Cxx is lost | L | CONFIRMED | G2 | OPEN |
| [NEW-102](#new-102) | A late note (Mxx 01-7F, or GROOVE) followed by an early one (M81-FF) on the next line of its track never sounds | M | CONFIRMED | G2 | OPEN |
| [NEW-101](#new-101) | A copied, duplicated or saved instrument's modulation, knobs and MACROs still moved the instrument it came from; some saved instruments could not be opened again | H | CONFIRMED | G2 | CORRECTED |
| [NEW-100](#new-100) | A delay's read position a hair under zero, plus the delay's length, read one sample past the end of its memory | H | CONFIRMED | G2 | CORRECTED |
| [NEW-099](#new-099) | Three historical DETACH checks read macOS's 'unobscured' notice once after a fixed pause (preflight 52297927988: 3 of 2397) | M | CONFIRMED | G2 | CORRECTED |
| [NEW-098](#new-098) | The colour scheme test compared pages that change by themselves on a Mac (preflight 52283409038: 1 check of 2396) | M | CONFIRMED | G2 | CORRECTED |
| [NEW-097](#new-097) | A palette whose words and surfaces pull against each other could leave words unreadable or states alike (PW.9 review E03) | M | CONFIRMED | G2 | CORRECTED |
| [NEW-096](#new-096) | A part of a sample copied to a new instrument carried the original's modulation, and a plug-in effect's settings as last saved (PW.9 review E02) | H | CONFIRMED | G2 | CORRECTED |
| [NEW-095](#new-095) | A v43 song that PW.8 opens was replaced without a copy when fades or reverb throws went into it (PW.9 review E01) | H | CONFIRMED | G2 | CORRECTED |
| [NEW-094](#new-094) | MUTATOR's whole-window paint at 3840 x 2160 is close to its limit on the Mac and goes over it now and then | M | OBSERVED | G3 | HELD |
| [NEW-093](#new-093) | The Mac preflight lost presses in the smallest test window: 7 checks failed in the whole test, twice (the test window reached past the edge of the Mac's display) | M | CONFIRMED | G2 | CORRECTED |
| [NEW-092](#new-092) | POLAR's whole-window paint at 3840 x 2160 took over three times the retro skins' on the Mac (51.4 ms) | M | CONFIRMED | G2 | CORRECTED |
| [NEW-091](#new-091) | Test programs started as plug-in scan helpers ran the whole test again, over and over, until the Mac stopped answering | H | CONFIRMED | G1 | CORRECTED |
| [NEW-090](#new-090) | The interface test's tools could pass without testing: an unknown UI2_ONLY name ran nothing and exited 0; pw6Shots made pictures and checked nothing | H | CONFIRMED | G1 | CORRECTED |
| [NEW-089](#new-089) | files.project expected a bare test program to pass as a signed app on the Mac: the authorised PW.7 run's one engine failure | M | CONFIRMED | G1 | CORRECTED |
| [NEW-088](#new-088) | On the Mac, ui2_test ended with an uncaught exception while a large plug-in window was opened, closed or its slot changed (editorPresentation) | H | CONFIRMED | G1 | CORRECTED |
| [NEW-087](#new-087) | In the smallest window (1024 x 700) the modulation dock's FOCUS size leaves no room for the mixer's faders, or for a hosted plug-in's dials | L | CONFIRMED | G2 | OPEN |
| [NEW-086](#new-086) | ui2_test's drag-a-source check failed now and then at 1440 x 940: it started with the modulation dock folded, as an earlier run had left it on the computer | L | CONFIRMED | G2 | CORRECTED |
| [NEW-085](#new-085) | A modulation source dropped on a control whose tooltip was up did nothing: the tip took the drop | L | CONFIRMED | G2 | CORRECTED |
| [NEW-084](#new-084) | In a full-screen window, minimising a hosted plug-in's window put the whole app in the Dock and it could not be brought back (owner, PW.6 studio test A8) | H | CONFIRMED | G1 | CORRECTED |
| [NEW-083](#new-083) | Esc did not always cancel LEARN on a hosted plug-in's page while the plug-in's own window had the keyboard (owner, PW.6 studio test D3, NOT SURE) | M | CONFIRMED | G2 | CORRECTED |
| [NEW-082](#new-082) | Up / Down did not step the block after a click on the BLOCK panel's title, or on its folded title (owner, PW.6 studio test A2) | M | CONFIRMED | G2 | CORRECTED |
| [NEW-081](#new-081) | LOAD's MIDI OUT list closed by itself at once over a synth instrument, and the VST / AU list over a MIDI OUT instrument | M | CONFIRMED | G2 | CORRECTED |
| [NEW-080](#new-080) | The radio starts its background requests with juce::Thread::launch, whose thread object can delete itself while it is still being started | L | CONFIRMED | G2 | CORRECTED |
| [NEW-079](#new-079) | CHOPPAGE names its breaks by their full path and, when one isn't there, plays a file of the same name from its browser's folder without saying so | M | CONFIRMED | G2 | OPEN |
| [NEW-078](#new-078) | At 1280 x 800 with the panels open and 8 tracks shown, each track's level strip covers the last digit of FX1 | L | CONFIRMED | G2 | CORRECTED |
| [NEW-077](#new-077) | A render, bounce or stem export could start before HELIX's wavetables were loaded: the first notes played without them, differently each time | H | CONFIRMED | G2 | CORRECTED |
| [NEW-076](#new-076) | SONG NOTES were counted in letters but the song file holds 20,000 bytes: long notes with accents or symbols lost their end when saved | M | CONFIRMED | G2 | CORRECTED |
| [NEW-075](#new-075) | ui2_test's keyboard sweep now and then blames the key after 1 on the LIVE page for the cursor moving (the second PW.6 Mac run's only GUI failure, 2137 / 2138) | L | CONFIRMED | G2 | CORRECTED |
| [NEW-073](#new-073) | ui2_test's real-window checks (pw6Interface) fail on a display smaller than their windows: 16 of the PW.6 Mac run's 17 GUI failures | M | CONFIRMED | G2 | CORRECTED |
| [NEW-074](#new-074) | The PW.6 Mac run made no DMG: hdiutil create failed - Resource busy | M | CONFIRMED | G2 | CORRECTED |
| [NEW-071](#new-071) | A modulation bank ran all twenty of its sources, mapped or not: 105 us a block with nothing mapped and every bank present | M | CONFIRMED | G2 | CORRECTED |
| [NEW-072](#new-072) | app.processor's PR-AUD-009 check (the heap must not grow) fails now and then: another thread's allocation falls inside its window | L | CONFIRMED | G2 | CORRECTED |
| [NEW-070](#new-070) | On the Mac, a plug-in window closed by hand and reopened with OPEN PLUG-IN WINDOW did not come back at exactly the position it was closed at (ui2_test modv4Floating, M-9) - the replacement build's only native GUI failure (2024 / 2025) | M | OBSERVED | G2 | CORRECTED |
| [NEW-069](#new-069) | On the Mac, an instrument's OUT glided to -INF leaves a sample voice at 1.6e-08 (-156 dBFS), not exactly 0 - the PW.5 build's engine gate failed on that one check | L | CONFIRMED | G2 | CORRECTED |
| [NEW-067](#new-067) | MAP MODULATION on a hosted plug-in instrument's parameter moved nothing: the route was made (by its ID, one undo step), but playing never set the parameter | H | CONFIRMED | G2 | CORRECTED |
| [NEW-068](#new-068) | A bank route on a hosted plug-in parameter (MAP MODULATION, the ring) recorded 0.5 as the value it swings from, not the parameter's value when it was picked | M | CONFIRMED | G2 | CORRECTED |
| [NEW-066](#new-066) | On the Mac, an instrument's OUT at 0 dB reads "-0.0 DB" (PW.4's native GUI check failed 3 times: POLAR 1024 x 700, 1440 x 940, MUTATOR) | L | CONFIRMED | G2 | CORRECTED |
| [NEW-065](#new-065) | A MUTEd (or faded-down) subgroup still lets about -36 dB of its routed tracks reach the output, whether or not an instrument is soloed | M | CONFIRMED | G2 | OPEN |
| [NEW-064](#new-064) | The native lock / block profile of the CP13 Mac build shows missed deadlines at 96 and 192 kHz in every block size, where Mac R3's showed them only at 192 kHz with 32-sample blocks | M | OBSERVED | G2 | OPEN |
| [NEW-063](#new-063) | A bounce held an automation lane flat after its last point inside the range when the lane went on to a point after it, instead of following it to the range's end | L | CONFIRMED | G3 | OPEN |
| [NEW-032](#new-032) | TABLE page: the playing-row highlight reads the player's table state without the lock (a data race, display only) | L | CONFIRMED | G2 | CORRECTED |

## PR-AUD-001

**Blocking audio callback spinlock** · priority H · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/PluginProcessor.cpp:479 processBlock (juce::SpinLock held for the whole render)`
- **Evidence:** processBlock takes `lock` (SpinLock) before rendering and holds it to the end of the block; every GUI edit (withLock) and replaceSong/getStateInformation take the same lock, so a long message-thread hold spins the audio thread. Diagnostics already times the wait (lockAsked/lockGot) but only reports waits above its threshold (see QA-002).
- **Plan:** PROGRESS (batch 6): measurement in place (PR-QA-002); the long holders found by a scan of all ~300 withLock bodies were moved out: copying every instrument for sample export, copying blocks for chord conversion, running transient detection for AUTO SLICE, copying the sample for STRETCH, and freeing the old sample (SAMPLE BROWSER into GRANULAR / PAD, BOUNCE, RESAMPLE) - all now outside the lock (copies/compute before, frees after, swaps inside). Remaining: field data from the new hold report. Step 1 (G2): measure - lock-wait histogram in the lab's stress mode. Step 2: move the long holders off the lock (AUD-016 serialization, AUD-018 replacement, AUD-017 recorder). Step 3: try-lock in processBlock with a defined fallback (render silence-safe continuation of the last state is NOT acceptable for a tracker; instead keep the lock but bound every holder to O(edit)). A full immutable-snapshot architecture is the long-term option (PERF-016 prerequisite), not attempted in one change. | Beta 3.1 checkpoint 4 (9 Dec 2026): the owner REJECTED the try-lock architecture that skips sequencer processing (Checkpoint 3 Review). The edit-queue design is being developed separately as architectural work for independent review, with no production integration without review: PR_AUD_001_PROTOTYPE.md (Tests/prototypes/EditQueuePrototype.cpp, stand-alone).

## PR-AUD-002

**Callback heap allocation** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/PluginProcessor.cpp:437-447 processBlock`
- **Evidence:** prepareToPlay sizes scratch to max(samplesPerBlock, 512); processBlock re-allocates 7 HeapBlocks + vintage + cvBuf when a host delivers a larger block (allowed by some hosts/devices).
- **Plan:** Never allocate in processBlock: process an oversized host block in sub-blocks of scratchSize (MIDI split by sample position). Regression test: block larger than prepared, allocation counter must stay 0.
- **Fix:** processBlock renders a host block longer than prepared in prepared-size pieces (an AudioBuffer referring to the host's channels, MIDI moved into a MidiBuffer sized in prepareToPlay); the old grow-the-scratch path only runs before prepareToPlay. Tests/ProcessorTest.cpp (the real PaulaProcessor, headless): a 2048-sample block after preparing for 256 - snapshot: heap grew 196,608 bytes during the block; now 0 bytes, 0 operator-new calls, output identical sample for sample to 256-sample blocks.

## PR-AUD-003

**Acid post-decimation protection** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/AcidSynth.cpp:119-121 render`
- **Evidence:** After the 4x decimator, |o|>1.5 goes through a tanh knee at the base rate. Only active above 1.5 (~+3.5 dBFS internal), so normal levels are untouched; when active it can alias.
- **Plan:** Lab: overload sine/two-tone at 48 kHz vs converged reference; count samples above 1.5 on factory presets. Shared fix with DSP-030/031/006/015/024/025 (one 'internal headroom guard', moved inside the oversampled domain or ADAA) only if the lab shows activation on real presets.

## PR-AUD-004

**Acid MIDI capacity mismatch** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/AcidSynth.cpp:94,138-141`
- **Evidence:** events.reserve(256) but pushes allowed up to 1024 -> vector can reallocate on the audio thread above 256 queued events.
- **Plan:** Shared fixed-capacity event queue (see AUD-010).
- **Fix:** Fixed with PR-AUD-010 (fixed capacity: no reserve/cap mismatch).

## PR-AUD-005

**Acid held-note storage** · priority M · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/AcidSynth.cpp:95,193-205`
- **Evidence:** held.reserve(32); notes are unique (erase-then-push) so at most 128 entries, but anything past 32 reallocates on the audio thread.
- **Plan:** Fixed array of 128 note slots (allocation-free, same order semantics). Test: hold 40 notes, release in random order, zero allocations, same output as before.
- **Fix:** NoteStack (EventQueue.h): fixed 128-entry key stack replaces the std::vector held lists in Acid, Sub, Reese, Tg101 (and Tg101's latched chord). Unit checks in the engine `audit` group; output bit-identical (spectra).

## PR-AUD-006

**Acid stable sort** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/AcidSynth.cpp:219 renderHi`
- **Evidence:** std::stable_sort may call operator new (temporary buffer) - libstdc++/libc++ both do for n>~15. Called every chunk on the audio thread.
- **Plan:** Allocation-free stable insertion sort in the shared queue (events arrive almost sorted: O(n)).
- **Fix:** Fixed with PR-AUD-010 (allocation-free stable insertion sort; lab: 0 allocations).

## PR-AUD-007

**Lazy FIR initialization** · priority M · PARTIAL · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/Oversample.h:21-43 OsFilter::taps()`
- **Evidence:** Function-local static: first call computes 96 Kaiser taps (Bessel series) on whichever thread calls first - usually the audio thread on the first note - and takes the static-init guard. std::array: no heap allocation (that part of the observation does not hold).
- **Plan:** Compute at static-initialisation time (namespace-scope constant initialised at load) so the audio thread never runs it. Test: taps identical bit-for-bit.
- **Fix:** OsFilter taps are a namespace-scope constant computed when the program loads (kOsFilterTaps), not on first use on the audio thread. Lab: taps and every oversample measurement unchanged; spectra bit-identical.

## PR-AUD-008

**Latency clamping** · priority M · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/engine/Mixer.cpp:30-33 slotLatency (kMaxSlotDelay = 16383)`
- **Evidence:** A plug-in reporting > 16383 samples (0.34 s at 48 kHz; e.g. linear-phase/lookahead at 192 kHz) is silently clamped: the track is then misaligned with no warning.
- **Plan:** Report the clamp in the UI/diagnostics (latency-exceeded flag per slot); test with a mock effect at, below and above the limit.
- **Fix:** Root cause: MixerEngine::slotLatency clamps a reported latency to kMaxSlotDelay (16383) and track alignment to kMaxTrackDelay (65535) with no record. Correction (audio path unchanged - still clamped): the mixer counts, each block, every effect in use (track / return / master inserts) over the slot limit and every track over the track limit; the Player does the same for synths and instrument inserts (MixerEngine/Player latencyOverLimit, latencyOverLimitWorst: atomics, no allocation). Diagnostics logs it once when it starts and when it ends (latencyWarning, set in StandaloneApp; latencyWarningText) and puts it in the report. Test: EngineTest testLatencyOverLimit (audit group): a mock plug-in saying 16383 / 16384 / 20000 on a track insert and on a return: counted 0 / 1 / 1, worst 0 / 16384 / 20000, compensation still 16383; a synth saying 30000 through the Player: counted, worst 30000, message text checked. Before: no way to know (the same mocks produced no record). Limitation: reported in the diagnostics log and report, not on the mixer page (no UI change in this milestone).

## PR-AUD-009

**External MIDI buffer growth** · priority M · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/PluginHost.cpp:88 PluginSynthImpl (midi.ensureSize(8192)); addEvent`
- **Evidence:** juce::MidiBuffer::addEvent grows its storage when 8192 bytes are exceeded within one block (dense CC automation + chords) - an audio-thread allocation.
- **Plan:** Check remaining space before addEvent; past the bound keep note-offs/all-notes-off (priority) and count drops in diagnostics.
- **Fix:** A hosted plug-in instrument's events go into a fixed EventQueue<RawMidi, 1024> (release priority, as the built-in synths) and are copied into a MidiBuffer sized for a full queue in the constructor; events past the block wait for the next one. ProcessorTest with a stand-in plug-in, 1500 note-ons + 1500 note-offs in one block: snapshot - heap grew 15,408 bytes in the block and a note queued at 600 reached the plug-in at position 600 of a 512 block; now - 0 bytes, 1024 events delivered, 0 notes left on, the note arrives in the next block at 88. Trade-off: past 1024 events in one block, note-ons are dropped (counted) rather than allocating.

## PR-AUD-010

**Shared MIDI infrastructure** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `BuiltinSynths.cpp (Sub/Granular...), ReeseSynth.cpp, Tg101Synth.cpp, DrumSynth.cpp, RomSynth.cpp, PadSynth, RaveSynth, MorphSynth, CraftySynth.cpp:197-201, HelixSynth.cpp:222`
- **Evidence:** MEASURED (lab rt/events): 1 heap allocation per block in steady state in 10 synths (RAVE 1.5/block); with 1500 note-ons/offs in a block 9 synths are still sounding 4 s later (64: none). Every built-in synth repeats `events.reserve(256)` + `if (events.size() < 1024) push_back` + std::stable_sort. Root cause of AUD-004/006 and the same pattern in ~10 synths. Overflow silently drops events, including note-offs (stuck notes).
- **Plan:** One header `EventQueue<T, Cap>`: fixed array, allocation-free stable insertion, release-priority overflow (a note-off/all-off replaces the newest note-on when full), drop counter. Migrate every synth; test each synth at capacity, equal offsets and block edges.
- **Fix:** Source/engine/EventQueue.h: EventQueue<T, 1024> (fixed array, stable insertion sort, release-priority overflow, drop counter) replaces std::vector + reserve + std::stable_sort in all 12 built-in synths (Sub, Grain, Acid, Reese, Rave, Tg101, Pad, Morph, Rom, Crafty, Helix, Drum). Lab before/after: steady-state allocations 1500 -> 0 per 1500 blocks in every synth (RAVE 2248 -> 0); 1500 note-ons/offs in a block: 9 synths stuck -> 0, allocations -> 0. Output bit-identical: all 150 spectra renders (10 synths x 3 notes x 5 rates) and all block-size comparisons match the baseline byte for byte. Tests: engine `audit` group (queue unit checks, 11 synths x 1500 events, no stuck notes) + ctest lab.gate.

## PR-AUD-011

**Studio FIR shift-register cost** · priority M · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/FxKit.h (Oversampler2x)`
- **Evidence:** Convolution over a history buffer per sample; cost unmeasured.
- **Plan:** Profile in the lab's release benchmark before touching (PERF gate).

## PR-AUD-012

**PhatCrusher latency reporting** · priority H · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/engine/StudioFx2.cpp:~950-985 PhatCrusherFx`
- **Evidence:** MEASURED (lab latency): dry-path impulse at +15 samples, latency() reports 0. Wet path goes through Oversampler2x (kLatency samples); the dry is delayed internally by kLatency to match, but the effect does not override latency(), so the mixer's delay compensation treats it as 0 and the whole track is kLatency samples late vs other tracks.
- **Plan:** Override latency() with the measured round trip; lab impulse test proves report == measurement. Same audit for every Oversampler2x user (TapeEcho handles it internally - DSP-047).
- **Fix:** PhatCrusherFx::latency() returns Oversampler2x::kLatency (15). Engine `audit` test: the same click on two tracks, PHAT CRUSHER (dry only) on one - before: two clicks 15 samples apart (latency() 0, mixer total 0); after: one click at full height (latency() 15, mixer total 15). Lab latency: dry path 15, reported 15; removed from the gate's known gaps, so the gate now holds it. Compatibility: in a song with PHAT CRUSHER on a track, the other tracks are now delayed 15 samples (0.3 ms) to line up - which is the fix.

## PR-AUD-013

**Return-bus compensation** · priority H · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/engine/Mixer.cpp:213-221 (latency computed) and 319-333 (returns summed)`
- **Evidence:** Return-insert latency is computed into uiTotalLat but the returns are added to the master without delaying the dry tracks (or each other). Built-in return FX with latency (PhatCrusher, plug-ins) arrive late vs the dry.
- **Plan:** Delay each return to the slowest return, and the dry sum to match (or delay sends pre-return by the difference). Distinguish musical delay (delay FX time) from processing latency. Lab: mock latent return, null test.
- **Fix:** Mixer: every return is delayed (returnAlign) up to the slowest return, and the dry sum waits for that too (dryAlign), so sends and dry come out together; MixerEngine::totalLatency() includes the returns. Engine `audit` test testAuditReturnAlign: a track sent at 1.0 to a return with PHAT CRUSHER (dry only) - before: two clicks 15 samples apart (peak 0.4); after: one click, total latency 15. Evidence: evidence/return_align_before_after.txt.

## PR-AUD-014

**Future-block MIDI events** · priority H · NOT-REPRODUCED · gate G3 · **OPEN**

- **Location (verified):** `Source/engine/RomSynth.cpp:302-303 (and ReeseSynth)`
- **Evidence:** RomSynth handles leftover events after the block and clears them, so an event with offset >= n would fire early. Player only queues events with offset = chunkPos in [0, n) (Player.cpp:2163, synths rendered after the sample loop), so no current caller produces offset >= n. Helix explicitly supports future offsets; Rom/Reese do not - an inconsistent contract.
- **Plan:** Write the contract down (PluginSynth.h: offsets are in [0, n)); the shared EventQueue keeps future events for the next block anyway, so all synths behave the same. Test: offsets n-1, n, n+1.

## PR-AUD-015

**Final numerical containment** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/PluginProcessor.cpp:570-660 (after preview, monitor, radio)`
- **Evidence:** No finite check on the final output. The Player's output stage soft-clips, but monitor input, preview, radio and hosted plug-ins are summed afterwards; one NaN from a plug-in reaches the device (and poisons recursive filters downstream).
- **Plan:** Final containment: replace non-finite samples with 0, count them in diagnostics, reset the offending slot if it persists; also contain at the PluginEffect/PluginSynth boundary. CV buffers checked separately (voltages must stay in range). Test: injected NaN/Inf -> finite output, recovery.
- **Fix:** Containment at the boundaries: each insert chain and effect (NEW-003), hosted plug-in instrument output (PluginSynthImpl::render), and the final output in processBlock after preview/monitor/radio (counted in nonFiniteOut), CV buffers too. Engine test as NEW-003.

## PR-AUD-016

**Serialization under lock** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/PluginProcessor.cpp:663-668 getStateInformation`
- **Evidence:** writeSong(song) - gzip of the whole song including samples - runs while holding the audio SpinLock: the audio thread spins for the whole compression.
- **Plan:** Copy the song under the lock (or rely on the message-thread-only-writer invariant, as Autosave does), serialize outside. Measure the hold time before/after on a large song.
- **Fix:** getStateInformation on the message thread (the only writer of the song) packs without the audio lock; from any other thread it copies under the lock and packs outside it. ProcessorTest: state saved while another thread holds the audio lock for 1500 ms - snapshot 1525 ms (waited), now 34 ms.

## PR-AUD-017

**Recorder lifecycle allocation** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/Recorder.cpp / .h`
- **Evidence:** (Was NEEDS-RUNTIME; traced: arm() allocated and zeroed the 5-minute room under the audio lock.) Recorder buffer arming/transfer under the shared lock - not yet traced line by line in this pass.
- **Plan:** Trace callers; allocation instrumentation in the lab while arming a long recording during playback.
- **Fix:** Traced: the audio side (process / write) was already allocation- and lock-free, but SamplePage::record() called arm() under proc.withLock, and arm() allocated and zeroed the whole 5-minute room (115 MB at 48 kHz) there - 12-89 ms with the lock held, a dropout on every RECORD; stop() / takeAway() freed under it, and the kept take kept the room's capacity. Now TakeRecorder::makeBuffers() builds the room outside the lock, arm() / stop() / takeAway() only swap (O(1)) and hand the old buffers back to be freed after it, and the take is shrunk to its length. ProcessorTest: under the lock arm 0.001 ms, stop and take 0.000 ms (making the room outside: up to 52 ms); the kept take's capacity equals its length. Evidence: evidence/recorder_lock_before_after.txt.

## PR-AUD-018

**Project replacement lock** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/PluginProcessor.cpp:245-275 replaceSong`
- **Evidence:** Under the SpinLock: player.stop, jamAllOff, std::swap(song,...), history.clear() (frees the undo stack - deallocation while the audio thread waits), mixer reset/automation clear, apply(). Old effects/synths are moved out and freed after the lock (good), but history.clear frees inside it.
- **Plan:** Move history.clear() and any freeing out of the critical section (swap into a local, destroy after). Measure hold time loading a large project during playback.
- **Fix:** history.clear() (freeing the undo stack) moved after the locked section of replaceSong; the audio thread never touches History (no reference from Player, Mixer or processBlock). Test (Dec 2026): ProcessorTest PR-AUD-018 - a 200-step history (100 instrument steps of a 1.5 M-sample instrument and 100 block steps), a new song loaded while the audio thread runs: the audio's longest lock wait stays under DIAGNOSTICS' 1 ms recording threshold and the history is empty afterwards; a control that frees the same history inside the lock also stays under 1 ms on this machine (freeing took 0.1 ms), so the test bounds the wait rather than discriminating before / after.

## PR-AUD-019

**PPQ tempo error** · priority H · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/PluginHost.h:24 HostPlayHead::getPosition`
- **Evidence:** ppq = samples / rate * current bpm / 60: after a tempo change the whole history is rescaled, so hosted plug-ins see the beat position jump (synced LFOs/delays glitch).
- **Plan:** Integrate PPQ: accumulate ppq += n/rate*bpm/60 per block on the audio thread (as Helix already does), reset on seek/start from the tracker's song position. Test: 120->180 BPM, the reported PPQ is continuous.
- **Fix:** One musical timeline: Player computes the song position (ppq from the sequence position, the beat tempo) at the start of every 512-sample chunk and hands it to a TransportListener (the plug-in host's play head) and to each rack synth (PluginSynth::transport). HostPlayHead reports that ppq, the bar start, seconds and samples from it - no more sample count scaled by today's tempo. ProcessorTest: chunkTransport(6.5 beats, 120, playing, 48 kHz) -> ppq 6.5, bar 4.0, 156000 samples; stop -> not playing. Engine test testAuditTimeline: started at line 8 the first chunk is at 2.000 beats (old: 0); across a tempo change F FA the worst step error is 0 (the old play head was off by up to 2 beats).

## PR-AUD-020

**Plugin bus negotiation** · priority H · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/PluginHost.cpp:13-19 PluginEffect ctor, 70-74 PluginSynthImpl`
- **Evidence:** enableAllBuses() turns on sidechain/aux buses, then only channels 0-1 are fed/read; the sidechain input gets silence. A compressor that switches to its external key when that bus is enabled then never compresses; multi-output synths spend CPU on discarded outputs.
- **Plan:** Enable only the main buses (stereo, mono fallback), leave aux/sidechain disabled unless routed; test mono/stereo/sidechain layouts with mock processors.
- **Fix:** PluginEffect / PluginSynthImpl call mainBusesOnly(): disableNonMainBuses(), then the first layout the plug-in accepts of stereo/stereo, mono/stereo, mono/mono (an instrument's input left off); enableAllBuses() is gone. ProcessorTest with mock plug-ins - a compressor that keys off its sidechain when that bus is on: before sidechain on, output 0.000 (shut); after sidechain off, 0.250 (its internal key). A mono-only effect: 1 in, 1 out, both sides fed. A 4-output instrument: before 8 channels rendered, after 2. Evidence: evidence/bus_layout_before_after.txt.

## PR-AUD-021

**Oversized plugin instrument block** · priority H · NOT-REPRODUCED · gate G3 · **FIXED**

- **Location (verified):** `Source/PluginHost.cpp:110-119 PluginSynthImpl::render`
- **Evidence:** render truncates n to the buffer (maxBlock) leaving the rest of the output untouched. Player::render always splits into kMaxBlock (512) chunks and plug-ins are prepared with that size, so n <= capacity for every current caller.
- **Plan:** Harden: loop in sub-blocks (MIDI split by offset) instead of truncating; test an oversized call equals the split render.
- **Fix:** PluginSynthImpl::render renders a call longer than prepared in prepared-size pieces (renderPiece), each with its MIDI, later events moving on. ProcessorTest with a ramp mock (prepared 512, one 2048 render, notes at 100 / 700 / 1900) - before: largest difference 14 against four 512s, 1 note of 3, 1536 samples left untouched; after: identical, 3 of 3, 0 untouched. No caller does this today. Evidence: evidence/oversized_instrument_block_before_after.txt.

## PR-AUD-022

**Hosted transport block offset** · priority H · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/PluginProcessor.cpp:485-491`
- **Evidence:** samples is incremented by n BEFORE rendering, so plug-ins see the END of the block as its start (one block ahead), and it resets to 0 on every start rather than following the song position (pattern jumps, loops, starting mid-song).
- **Plan:** Set the playhead at the block start from the tracker's own position (song time), advance after the block; covered together with AUD-019.
- **Fix:** With AUD-019: the position is the start of the chunk being rendered (it was the end - samples added before rendering) and it follows the song (start mid-song, pattern jumps, loops) instead of resetting to 0. Test testAuditTimeline (first chunk at the start position; continuity across chunks).

## PR-AUD-023

**Async plugin load lifetime** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/PluginHost.cpp:460-467`
- **Evidence:** createPluginInstanceAsync completion captures raw `this`; if the PluginHost is destroyed (app quit, editor rebuilt) before an AUv3 finishes loading, the callback writes into freed memory. A stale completion for a superseded request is only filtered at consumption.
- **Plan:** Shared alive-token (weak_ptr / shared_ptr<atomic<bool>>) + generation id per slot; drop completions that are stale or after destruction.
- **Fix:** Background plug-in loads: completions capture a shared `alive` flag (false once the PluginHost is destroyed) and a per-slot generation (bumped by each new request and by a synchronous load), so a late or superseded completion does nothing; the scan thread's completion is guarded the same way. Review-only: exercising createPluginInstanceAsync needs a real AUv3; counted in staleAsyncLoads.

## PR-AUD-024

**Bounce tail truncation** · priority M · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/engine/Bounce.cpp:166-174`
- **Evidence:** 5-minute cap, 10 s tail cap, and the tail stops after 250 ms below -80 dBFS - a dotted-quarter echo at slow tempos has >250 ms gaps and gets cut. The cap is hit silently.
- **Plan:** Tail ends after max(250 ms, longest delay time in use + 100 ms) of silence; report when the 5-minute/10 s caps cut the render. Test: sparse echo with 600 ms gaps survives.
- **Fix:** Bounce tail: rendering stops after a full second below -90 dB (was a quarter second), capped at 20 s; BounceResult.rangeCut / tailCut say when a bounce was cut short. Test testAuditBounceAlign: a 700 ms unsynced DELAY echo - before the bounce ended at 0.71 s (echo lost), after 9.81 s with the echo and its repeats. Evidence: evidence/bounce_align_before_after.txt.

## PR-AUD-025

**Offline latency alignment** · priority H · PARTIAL · gate G3 · **FIXED**

- **Location (verified):** `Source/engine/Bounce.cpp:183-188`
- **Evidence:** The lead trim uses track latency only (returns/master inserts not included - follows from AUD-013); hosted plug-ins are not told they are rendering offline (setNonRealtime).
- **Plan:** After AUD-013, trim by the full graph latency; call setNonRealtime(true) on hosted plug-ins during bounces. Test: live vs offline null.
- **Fix:** Stems from a bounce with FX are each delayed (Player::stemAlign, allocated only for offline renders) so they line up with the master: tracks by returns + master latency, returns by master latency; the lead trim is the whole graph's latency (Player::latencySamples); hosted plug-ins are told setNonRealtime(true) in the offline factories. Test testAuditBounceAlign: a click through a late return and a late master - before: two clicks; after: one, first at sample 5 with the 30-sample delay trimmed. Evidence: evidence/bounce_align_before_after.txt.

## PR-AUD-026

**Crafty buffered event latency** · priority H · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/engine/CraftySynth.cpp:164-173 pull, 225-246 render`
- **Evidence:** The core renders 128-frame chunks ahead (CR_INST_FRAMES); an event handled at output sample i only affects the next chunk pulled, so notes land up to 128 frames (2.9 ms) late with jitter, plus the 4-point interpolator's delay.
- **Plan:** Render the core in sub-chunks split at event positions (map output offset -> 44.1 kHz frame), or report a fixed latency and delay consistently. Test: note offsets swept across a chunk; onset error <= 1 sample.
- **Fix:** CraftySynth::pull renders the core only up to the next event (or the block's end), rounded down to its 4-frame control step (CR_CTRL), instead of always 128 frames ahead. Test testAuditCraftyTiming (offsets swept 0..511): onset after the offset was 2..121 samples before (spread 119), 1..6 after (spread 5 - the core's own 4-frame resolution, so the register's <= 1 sample target isn't reachable without running its envelopes fast). A 2 s chord rendered in blocks of 512 and 37 is bit-identical (sound unchanged). CPU (lab rt): mean 13.5-14.0 us before, 13.7-15.1 after - within noise. Evidence: evidence/crafty_timing_before_after.txt. Carried into Crafty Synth's own plugins in Crafty 0.23 (8e6baa1): the AU / VST3 the same way (spread 119 -> 5 samples, plugin_test); the MPC (already split at events) now renders whole control steps and keeps the rest, so its modulation no longer runs fast at each event (a split chord differed by up to 275/32767, now bit-identical; mpc_test). Synced (instruments.json pin).

## PR-AUD-027

**Helix wavetable lifecycle** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/HelixSynth.cpp:263-275 apply()`
- **Evidence:** apply() is reached from setParameter (automation, Player.cpp:282 on the audio thread) and update() (Player::updateSynths, audio thread): it calls engine.collectGarbage() (frees retired tables) and library->requestLoad (mutex + vector + std::string) on the audio thread.
- **Plan:** Audio thread only marks the wanted table; a message-thread timer issues requestLoad and collectGarbage. Test: automate the table index during playback with allocation/lock instrumentation.
- **Fix:** The audio thread no longer asks the table library for anything: table settings go into atomics, the instrument's settings into a try-locked mailbox; one shared dispatcher thread passes the requests on every 5 ms; retired tables are freed by the library worker (Engine::setTable). waitTables() flushes the dispatcher first. Lab (new: frees counted too, automation of every parameter, 3 passes): snapshot HELIX freed memory 18 times on the audio thread while automated; now 0 allocations, 0 frees. Own-table tests (engine `helix` group) pass. Also NEW-004.

## PR-AUD-028

**Helix playing flag** · priority M · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/engine/HelixSynth.cpp:222`
- **Evidence:** transport.playing = true forever; stop/start are never passed, so synced modulation free-runs.
- **Plan:** Pass the tracker's transport (with AUD-019/DSP-027).
- **Fix:** HelixSynth::transport sets the engine's playing flag from the song's transport (was true for ever). Test testAuditTimeline: after stop the synth is told playing = false.

## PR-AUD-029

**Granular static scale vectors** · priority M · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/BuiltinSynths.cpp:1069`
- **Evidence:** `static const std::vector<int> scales[6]` is built (heap) the first time a grain spawns with a scale - on the audio thread.
- **Plan:** constexpr arrays. Test: output unchanged.
- **Fix:** Grain scales are a static constexpr table. Also the CHORD tables of ROM, RAVE, MORPH (function-local static std::vector arrays, built on first use) -> ChordTable.h constexpr, and RAVE's per-note std::vector copy -> std::array (RAVE allocated ~1.5 times per block). Lab first-block allocations: MORPH/ROM 62 -> 0, RAVE 90 -> 0.

## PR-AUD-030

**Drum event ordering** · priority H · NOT-REPRODUCED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/DrumSynth.cpp:120-126`
- **Evidence:** The queue assumes ascending offsets. Player queues in ascending chunkPos order, so current callers never produce out-of-order events.
- **Plan:** Shared EventQueue (stable ordered insert) makes it hold by construction.
- **Fix:** Hardened by construction: DrumSynth::render now sorts its queue (stable). Test: hits queued backwards render identically to hits queued in order.

## PR-AUD-031

**Drum panic timing** · priority H · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/engine/DrumSynth.cpp:93-96 allNotesOff`
- **Evidence:** allNotesOff ignores its offset (fades every voice from the block start) and leaves already-queued triggers, which then fire after the panic.
- **Plan:** Queue the panic as an event at its offset; triggers queued before it are dropped, after it kept. Test mid-block panic.
- **Fix:** allNotesOff(offset) is queued at its offset (Event.panic) and handled in order with the hits around it. Test: hit at 0, panic at 2400, hit at 3600 -> sound before, silence between, sound after.

## PR-AUD-032

**Drum decimator latency** · priority H · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/engine/DrumSynth (and Acid, Tg101, Reese, Rave, Morph oversampled paths)`
- **Evidence:** No built-in synth or effect overrides latency() (only plug-ins do). The 4x decimator delays these synths by ~11.9 output samples (47.5 high-rate samples of a 96-tap FIR) and Oversampler stages by ~24 - drums vs samples on another track are offset by ~0.25-0.5 ms.
- **Plan:** Lab measures each synth's onset delay; report it through latency() so the existing instrument alignment (alignInstruments) lines them up. Compatibility: shifts timing by < 0.5 ms; documented.
- **Fix:** Measured on the filters (testAuditSynthLatency): the Decimator delays a synth event by 11 output samples (events start on phase 0: (47.5 - 3) / 4 = 11.125), the Oversampler round trip by 23. ACID, TG101 and DRUM (all 4x through a Decimator) report latency() 11; SUB and REESE (the DRIVE always through an Oversampler) report 23 - constants kDecimatorLatency / kOversamplerLatency in Oversample.h, checked against the measurement. RAVE and MORPH do not oversample (checked), so nothing to report. End to end: a click sample with an ACID in the song came out at sample 5 before (the ACID 11 behind it), at 16 after (+11: lined up). Sound unchanged; only the other tracks' timing moves (<= 0.48 ms, only in songs using these synths). Evidence: evidence/synth_latency_before_after.txt.

## PR-AUD-033

**Choppage MIDI overflow** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `third_party/choppage/desktop/ChoppageProcessor.cpp:124-133`
- **Evidence:** When midiScratch is full, the loop breaks: every later message in the block is lost, note-offs and pad releases included (stuck pads).
- **Plan:** Upstream (Choppage repo): release-priority overflow, then sync.
- **Fix:** Fixed upstream in Choppage 0.17.3 (commit 0442d41), synced into third_party/choppage (0.17.3): addMidiKeepingReleases (Engine.h) - a full block's MIDI list still takes note-offs / all-notes-off in place of the newest note-on; desktop processor (and Paula's patched copy, merged by hand) and the MPC plugin. Choppage tests: core 170/170 (new unit checks), MPC app 213/213; the MPC plugin source compiles against the SDK.

## PR-AUD-034

**Choppage concurrent session access** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `third_party/choppage/desktop/ChoppageProcessor.cpp:119 and src/Session.cpp`
- **Evidence:** (Was NEEDS-RUNTIME; ThreadSanitizer confirmed it.) processBlock reads sess.slot(selected).content while the editor/worker can replace a slot's content; whether the ownership is safe needs TSan.
- **Plan:** Upstream: TSan run of load/edit/play; immutable snapshot publication if a race is shown.
- **Fix:** Confirmed by TSan and fixed upstream in Choppage 0.17.4 (27de5ff): the desktop processBlock read Session::slot(selected).content (a shared_ptr the message thread reassigns in setBreakBpm, slice and badge edits, loads) for the break's BPM - TSan: data race between setBreakBpm and that read. The engine now publishes each break's tempo (Engine::publishedBpm, set in publishContent) and Session::selectedBpm() reads it from any thread; the MPC never read it. New core test runs both threads together; CHOP_TSAN=ON builds it under ThreadSanitizer: clean (the old read: 1 race). Core 174/174. Synced into Paula (Paula's patched ChoppageProcessor.cpp merged by hand). Evidence: evidence/choppage_session_race_before_after.txt.

## PR-DSP-001

**Oversampling filter quality** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/Oversample.h`
- **Evidence:** 4x, 96-tap Kaiser (beta 8), cutoff exactly at output Nyquist: the transition band straddles Nyquist, so 20-24 kHz content folds partially.
- **Plan:** Lab: measure passband ripple, stopband, alias energy; compare a guard-band design (cutoff ~0.45 fs_out). Changing it changes every oversampled synth slightly: only if the lab shows audible folding.

## PR-DSP-002

**Helix oscillator quality** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `third_party/helix-core/src/Wavetable.cpp, Oscillator.cpp`
- **Evidence:** Mipmapped tables with warp-aware selection; interpolation error unmeasured.
- **Plan:** Lab spectra over pitch sweeps, FM/PM, warp, unison.

## PR-DSP-003

**Reese pre-oversampling drive** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/ReeseSynth.cpp:367`
- **Evidence:** Per-voice tanh at the base rate before the oversampled stage.
- **Plan:** Lab: driven Reese spectra; ADAA (first-order tanh) is cheap if needed.

## PR-DSP-004

**Reese fixed DC blocker** · priority M · CONFIRMED · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/ReeseSynth.cpp:479`
- **Evidence:** 0.9995 per sample: corner 3.8 Hz at 48 kHz, 1.8 Hz at 22.05 kHz... 15.3 Hz at 192 kHz (rate-dependent).
- **Plan:** Derive from 3.82 Hz physical corner (exact at 48 kHz: bit-identical there). Test response at all rates.

## PR-DSP-005

**Fixed smoothing coefficients** · priority M · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/ReeseSynth.cpp`
- **Evidence:** Wobble/squash smoothing per-sample constants (rate dependent).
- **Plan:** Convert to time constants anchored at 48 kHz (identical at 48 kHz).

## PR-DSP-006

**Internal overload protection** · priority M · BY-DESIGN · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/ReeseSynth.cpp:563 (same lim in Rave 546, Morph 390, Acid, Tg101, MorphFilter 104)`
- **Evidence:** A soft knee from 1.5 to 2.0 - internal headroom protection, not a unity limiter; the master limiter follows.
- **Plan:** Document; measured with AUD-003.

## PR-DSP-007

**ROM sample interpolation** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/RomSynth.cpp:180-188`
- **Evidence:** Linear interpolation, no pitch-dependent band-limiting.
- **Plan:** Lab alias energy vs pitch ratio; optional HQ mode, legacy default.

## PR-DSP-008

**Shared oversampling** · priority M · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Oversample.h (4x) / FxKit.h (2x)`
- **Evidence:** Two separate FIR implementations.
- **Plan:** Consolidate only if equal or better in the lab.

## PR-DSP-009

**DriveFx aliasing** · priority H · CONFIRMED-MEASURE · gate G4 · **HELD**

- **Location (verified):** `Source/engine/Effects.cpp:74-82`
- **Evidence:** Base-rate tanh next to intentional bit/rate reduction.
- **Plan:** Lab; an optional clean mode only; vintage default kept.
- **Fix:** HELD on branch engineering/dsp-held (DRIVE's tanh at 4x (PRV_DSP_DRIVE_OS4); docs/engineering/DSP_HELD.md there). Not on this branch: the reference implementation is restored here. Measured as held: Measured with the new lab mode fxspectra (a sine through each effect at five rates): DRIVE at its default folded a 2.6 kHz sine's harmonics back at -60 dBc at 48 kHz (gone at 96 kHz). Its tanh now runs at 4x (the synths' Oversampler); CRUSH bits and rate reduction stay at the song's rate (their folding is the sound); the dry path waits the same 23 samples and latency() reports them. Engine test testAuditDriveFolding (Goertzel where harmonics fold below 20 kHz): DRIVE 0.3 / 0.5 / 1.0 -> -127.6 / -100.1 / -89.6 dBc (the tanh at 48 kHz: -60.1 / -32.4 / -21.9). 2x was tried first: only 14 dB better flat out. Cost: lab rt 4.2 -> ~60 us per 128 samples. Evidence: evidence/g4_effects_drive.txt (the whole effects table).

## PR-DSP-010

**EQ coefficient transitions** · priority H · CONFIRMED · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/Effects.cpp:381-388 ChannelEqProcessor::process`
- **Evidence:** Coefficients are replaced at the block boundary while state is kept (TDF-II): automated gain/freq/Q steps can click; state reset when a band turns on.
- **Plan:** Per-sample coefficient interpolation over a block, or SVF topology. Lab: automated sweep transient test.

## PR-DSP-011

**Compressor automation** · priority M · CONFIRMED · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/Effects.cpp:107-125 CompressorFx`
- **Evidence:** Parameters read per block, hard knee, peak detector; also pow()/log10() per sample (cost).
- **Plan:** Smooth threshold/makeup; soft knee option; dB-domain detector to drop per-sample pow.

## PR-DSP-012

**MegaFilter nonlinear feedback** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/mega/Filter.cpp:257-280`
- **Evidence:** Feedback estimated linearly before shaping (one-sample-delay style).
- **Plan:** Lab vs a bounded Newton solve; keep baseline model.

## PR-DSP-013

**MegaFilter nonlinear aliasing** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/MegaFilter.cpp, mega/Filter.cpp`
- **Evidence:** Several base-rate waveshapers.
- **Plan:** Lab.

## PR-DSP-014

**MorphFilter state transitions** · priority M · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/MorphFilter.cpp:56-104`
- **Evidence:** Section states carried over model changes.
- **Plan:** Lab: rapid model change transient; crossfade if measurable.

## PR-DSP-015

**MorphFilter output protection** · priority M · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/MorphFilter.cpp:104`
- **Evidence:** Same 1.5->2 knee as DSP-006.
- **Plan:** With AUD-003.

## PR-DSP-016

**Vast feedback stability** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx.cpp:48-113, 174-182`
- **Evidence:** Freeze sets damping 0 and feedback 1 on a modulated interpolated network.
- **Plan:** Lab: 10-minute freeze soak, bounded energy.

## PR-DSP-017

**Rooms damping** · priority M · CONFIRMED · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:112`
- **Evidence:** One-pole damping coefficient per sample: the physical cutoff moves with the sample rate.
- **Plan:** Rate-aware coefficient anchored at 48 kHz; bandwise RT60 at 44.1-192 kHz.

## PR-DSP-018

**Dub feedback above unity** · priority H · BY-DESIGN · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:253`
- **Evidence:** 1.1 x feedback by design (self-oscillation); bounded by the soft limiter in the loop.
- **Plan:** Lab: prove bounded output and recovery after input stops.

## PR-DSP-019

**Hilbert coefficients and reset** · priority M · PARTIAL · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/FxKit.h:127-155`
- **Evidence:** reset() clears all section state (`for (auto& c : st) c = {}`) - the 'not reset' part does not hold; fixed coefficients' quadrature error unmeasured.
- **Plan:** Lab: quadrature error and sideband rejection vs frequency.

## PR-DSP-020

**Frequency shifter foldback** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:728-770`
- **Evidence:** An upward shift can pass Nyquist and fold.
- **Plan:** Lab sweep; band-limit before shifting if confirmed.

## PR-DSP-021

**Block-dependent meter decay** · priority M · CONFIRMED · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/LowEnd.cpp:74`
- **Evidence:** peak *= 0.9 per block after 3 s: decay speed depends on block size and rate.
- **Plan:** Time-based decay (dB/s). Display-only: no audio change.

## PR-DSP-022

**True-peak and loudness metering** · priority L · CONFIRMED · gate G6 · **OPEN**

- **Location (verified):** `Source/engine/LowEnd.cpp`
- **Evidence:** Sample peak only.
- **Plan:** Optional BS.1770 meter (enhancement).

## PR-DSP-023

**Master limiter transparency** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp:2019-2025 outputStage`
- **Evidence:** Instant gain to 0.9/peak with hold + release, then softClip; no lookahead, so transients are clipped by the gain step.
- **Plan:** Lab: THD on transients/low frequencies; an optional modern lookahead mode, vintage default.

## PR-DSP-024

**Rave base-rate saturation** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/RaveSynth.cpp:389, 510`
- **Evidence:** tanh stages after BLEP oscillators at the base rate.
- **Plan:** Lab.

## PR-DSP-025

**MorphSynth drive** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/MorphSynth.cpp:290`
- **Evidence:** tanh before the formant filter at the base rate.
- **Plan:** Lab; formant accuracy test.

## PR-DSP-026

**Crafty fixed-rate SRC** · priority H · CONFIRMED-MEASURE · gate G4 · **HELD**

- **Location (verified):** `Source/engine/CraftySynth.cpp:229-243`
- **Evidence:** 44.1 kHz core, 4-point Hermite to the host rate (no band-limiting): images between 22.05 kHz and the output Nyquist.
- **Plan:** Lab imaging measurement; polyphase SRC if significant.
- **Fix:** HELD on branch engineering/dsp-held (CRAFTY through Crafty's cr_src rate converter (PRV_DSP_CRAFTY_SRC); docs/engineering/DSP_HELD.md there). Not on this branch: the reference implementation is restored here. Measured as held: Measured, then fixed upstream in Crafty Synth 0.24 (af41982, 962f748): src/host/cr_src.c, a 64-tap Kaiser-windowed sinc with 256 interpolated phases (C99, no allocation, no libc), used by Paula's CRAFTY and Crafty's own AU / VST3 (the MPC runs at 44.1 kHz). Crafty src_test (a sine, the converter vs the old Hermite): at 48 kHz the worst other component -106.7..-113 dBc for tones 1-18 kHz (Hermite: -92 / -47 / -27 / -14 / -8 dBc), level flat to 18 kHz (Hermite -3.1 dB there). Paula's lab spectra, CRAFTY default patch at 48 kHz: note 60 -42.6 -> -96.3 dBc, note 84 -35.2 -> -105.7 dBc. CRAFTY reports the converter's delay (latency() 34 at 48 kHz). CPU (lab rt): mean 13.5-15 us -> 29-41 us per 128 samples (deadline 2667 us). Evidence: evidence/crafty_src_before_after.txt.

## PR-DSP-027

**Helix transport PPQ** · priority M · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/engine/HelixSynth.cpp:341`
- **Evidence:** Own accumulated PPQ, never reset by tracker seeks.
- **Plan:** With AUD-019/022/028.
- **Fix:** Helix gets the song's ppq every chunk (HelixSynth::transport) instead of counting its own beats, so seeks, loops and tempo changes reach its synced modulation. Test testAuditTimeline.

## PR-DSP-028

**Sub waveform morph** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/BuiltinSynths.cpp:401-411`
- **Evidence:** asin(sin) triangle and tanh(4 sin) square: not band-limited (harmonics fall fast; at sub frequencies probably far below audibility).
- **Plan:** Lab 20-100 Hz purity + full range.

## PR-DSP-029

**Granular linear interpolation** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/BuiltinSynths.cpp:1207-1208`
- **Evidence:** Linear grain reads.
- **Plan:** Lab.

## PR-DSP-030

**TG101 post-decimation protection** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/Tg101Synth.cpp:244`
- **Evidence:** Same as AUD-003.
- **Plan:** With AUD-003.

## PR-DSP-031

**Drum post-decimation clipping** · priority M · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/DrumSynth.cpp:154`
- **Evidence:** Hard clamp at +/-2 after decimation.
- **Plan:** Lab activation count on factory kits.

## PR-DSP-032

**Choppage slice interpolation** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `third_party/choppage/src/SliceVoice.cpp:44-58`
- **Evidence:** Linear read.
- **Plan:** Upstream; lab.

## PR-DSP-033

**Choppage distortion** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `third_party/choppage/src/SoundChain.cpp:92-105`
- **Evidence:** Base-rate tanh up to +30 dB.
- **Plan:** Upstream; lab.

## PR-DSP-034

**Choppage echo transitions** · priority M · CONFIRMED · gate G4 · **FIXED**

- **Location (verified):** `third_party/choppage/src/SoundChain.cpp:127-128`
- **Evidence:** Integer delay read; a tempo change jumps the read point (click).
- **Plan:** Upstream: smoothed fractional read.
- **Fix:** Fixed upstream in Choppage 0.17.5 (16ec3b0): the echo delay glides to the new tempo's (two 30 ms stages) and is read between samples. test_core echoGlideTests: largest second difference at a time change 0.133 before (206x steady: a click), 0.0015 after (2.3x: the glide's pitch bend). Synced. Evidence: evidence/upstream_dsp_034_042_039.txt.

## PR-DSP-035

**Crafty approximate math** · priority M · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `third_party/crafty/dsp/cr_math.h`
- **Evidence:** Embedded approximations (exp2/sin/tan/tanh).
- **Plan:** Lab error tables; FM-1 keeps them (embedded identity).

## PR-DSP-036

**Crafty wavetable resolution** · priority H · BY-DESIGN · gate G4 · **OPEN**

- **Location (verified):** `third_party/crafty/dsp/cr_synth.c:464`
- **Evidence:** 256-point int16 frames, linear - the FM-1 firmware's format (flash budget).
- **Plan:** Lab; a desktop-only HQ option at most, upstream first.

## PR-DSP-037

**Crafty mip transitions** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `third_party/crafty/dsp/cr_synth.c:302-311`
- **Evidence:** Discrete mip choice.
- **Plan:** Lab glide through boundaries.

## PR-DSP-038

**Crafty modulation aliasing** · priority H · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `third_party/crafty/dsp/cr_synth.c:536-585`
- **Evidence:** Mip chosen from the nominal increment despite FM/PM/sync.
- **Plan:** Lab.

## PR-DSP-039

**Crafty reconstruction clipping** · priority H · CONFIRMED · gate G4 · **FIXED**

- **Location (verified):** `third_party/crafty/dsp/cr_wt.c:55-56`
- **Evidence:** Band-limited rebuild clamps to +/-32767 (Gibbs overshoot of a square/saw clips).
- **Plan:** Upstream: per-bank normalisation measured on imports.
- **Fix:** Fixed upstream in Crafty Synth 0.25 (ab4ef0b), FM-1 first: cr_wt_build_s measures its loudest level; a bank that overshot the int16 limit is rebuilt once with one gain (32600 / peak) for every wave and level. An imported square: 240 samples flat at the limit before, peak 32600 and none at it after; the 9 factory banks fit and are bit-identical (hash 82e233f11c5135c1 both). Crafty host tests ok; editor engine rebuilt. Synced. Evidence: evidence/upstream_dsp_034_042_039.txt.

## PR-DSP-040

**Crafty ladder feedback** · priority M · BY-DESIGN · gate G4 · **OPEN**

- **Location (verified):** `third_party/crafty/dsp/cr_filter.c:147-175`
- **Evidence:** Previous-sample feedback with a compensation table (embedded model).
- **Plan:** Lab vs implicit reference; keep embedded mode.

## PR-DSP-041

**Crafty quantized FX memory** · priority M · BY-DESIGN · gate G6 · **OPEN**

- **Location (verified):** `third_party/crafty/dsp/cr_fx.c:199`
- **Evidence:** int16 delay/chorus/reverb memory (FM-1 RAM).
- **Plan:** Optional float desktop mode upstream.

## PR-DSP-042

**Choppage slice isolation** · priority H · PARTIAL · gate G4 · **FIXED**

- **Location (verified):** `third_party/choppage/src/SliceVoice.cpp:52-57`
- **Evidence:** Reads are bounded by the whole buffer; the end fade limits leakage to the interpolation's one-sample read past region end (and any stretch overshoot).
- **Plan:** Upstream: clamp reads to the region.
- **Fix:** Fixed upstream in Choppage 0.17.5: SliceVoice::read stops at the region's edges (the interpolation's next sample is the region's last). test_core sliceIsolationTests: a 0.1 slice beside a 10.0 one, plain and stretched - loudest sample 11.2 before (leak), 0.101 after. Synced. Evidence: evidence/upstream_dsp_034_042_039.txt.

## PR-DSP-043

**Choppage stutter timing** · priority M · CONFIRMED · gate G4 · **FIXED**

- **Location (verified):** `third_party/choppage/src/SliceVoice.cpp:70-74`
- **Evidence:** head = 0.0 discards the fractional overshoot: repeats drift short by up to one source sample each.
- **Plan:** Upstream: head -= windowLen.
- **Fix:** Fixed upstream in Choppage 0.17.3: SliceVoice carries the head's overshoot into the next repeat (head -= windowLen). Test: a 16-repeat stutter of a 1001-sample region at rate 0.7 lasted 1441 samples before, 1431 now (exact 1430; the last sample is the block that ends it).

## PR-DSP-044

**Akaizer integer processing** · priority L · BY-DESIGN · gate G6 · **OPEN**

- **Location (verified):** `third_party/choppage/src/Akaizer.cpp`
- **Evidence:** 16-bit cyclic stretch is the Akaizer's sound.
- **Plan:** Keep.

## PR-DSP-045

**Ensemble saturation** · priority M · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx.cpp:423-424`
- **Evidence:** tanh(1.1x) base rate + intentional hiss.
- **Plan:** Lab.

## PR-DSP-046

**Space shimmer** · priority M · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx.cpp:200-242`
- **Evidence:** Delay-modulation pitch shift.
- **Plan:** Lab.

## PR-DSP-047

**Tape Echo latency correction** · priority M · CONFIRMED-MEASURE · gate G3 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx.cpp:324`
- **Evidence:** Subtracts Oversampler2x::kLatency from the head time.
- **Plan:** Lab: impulse proves head time == set time.

## PR-DSP-048

**BBD model accuracy** · priority L · BY-DESIGN · gate G6 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:303-365`
- **Evidence:** Approximation; no defect claimed.
- **Plan:** Research only.

## PR-DSP-049

**GrainFx pitch-shift artifacts** · priority M · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:367-451`
- **Evidence:** Windowed delay reads.
- **Plan:** Lab.

## PR-DSP-050

**MultiTap mono input** · priority L · BY-DESIGN · gate G6 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:508`
- **Evidence:** Mono sum feeds the line (anti-phase input cancels).
- **Plan:** Document.

## PR-DSP-051

**Through-zero Flanger** · priority M · CONFIRMED-MEASURE · gate G3 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:524-573`
- **Evidence:** Delayed dry reference; not reported as latency.
- **Plan:** Lab impulse; report latency if the dry is delayed.

## PR-DSP-052

**Phaser nonlinear feedback** · priority M · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:576-614`
- **Evidence:** Soft-limited feedback.
- **Plan:** Lab stability.

## PR-DSP-053

**Rotary model validation** · priority L · CONFIRMED-MEASURE · gate G6 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:617-676`
- **Evidence:** No defect claimed.
- **Plan:** Lab response.

## PR-DSP-054

**AutoFilter modulation** · priority M · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:773-809`
- **Evidence:** Cutoff modulation smoothing unmeasured.
- **Plan:** Lab.

## PR-DSP-055

**Dimension mono compatibility** · priority M · CONFIRMED-MEASURE · gate G4 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:812-850`
- **Evidence:** Opposite modulated delays.
- **Plan:** Lab mono sum < 100 Hz.

## PR-SW-001

**Unbounded project decompression** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/SongFile.cpp:703-707 readSong`
- **Evidence:** GZIPDecompressorInputStream::readIntoMemoryBlock with no limit: a small crafted file inflates to any size (memory exhaustion) before the header is checked.
- **Plan:** Read the decompressed stream in pieces up to a cap (e.g. 2 GiB, far above any real song) and check the magic in the first bytes before reading the rest. Fuzz test.
- **Fix:** readSong unpacks in 64 KB pieces after checking the 4-byte magic, refusing past 5 GiB (readSongLimited for tests). Before/after (Tests/FileTest.cpp, run against the snapshot's SongFile.cpp too): 8 MB-padded song under a 1 MB limit: loaded -> refused; not-a-song + 64 MB zeros: 64.8 ms (all unpacked) -> 0.01 ms. Residual: a hostile file can still make it allocate up to the 5 GiB cap.

## PR-SW-002

**Sample payload validation** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/SongFile.cpp:748-754 (instrument data), 1230-1234 (ROM zones)`
- **Evidence:** resize(len) (up to 16 M / 64 M samples) happens before checking enough bytes remain; a truncated file allocates up to 128 MB per zone x up to 100000 zones and then reads zeros.
- **Plan:** Check len*2 <= remaining bytes before resize; error on truncation. Test truncated/huge-length files.
- **Fix:** Sample lengths are believed only as far as the bytes remaining (instrument data, the right side, ROM zones); a cut-short file still loads with what's there (as before), the right side padded to the left's length. Before/after: a 20 KB file claiming 16 M samples allocated 16,777,216 samples -> 10,009 max; a cut-short sample gave 1000 (700 zeros) -> 300. My first version read the remaining-bytes count before the length (argument evaluation order) and read 2 samples too many; the test caught it.

## PR-SW-003

**Floating-point deserialization** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/SongFile.cpp:983-995 (CV sources, CV maps) and other readFloat sites`
- **Evidence:** CV source volts/low/beats/ADSR and CV map points are read with no finite/range check (most other floats use readFloat(in, lo, hi, def)).
- **Plan:** Use the bounded readers; finite + calibrated CV range. Test NaN/Inf/huge values.
- **Fix:** finiteIn() for CV sources (volts, low, beats, ADSR), CV maps (non-finite points dropped), CV full scale and gate volts (std::clamp passes NaN through), ROM root cents. Before/after: NaN volts / Inf beats -> loaded as NaN/Inf -> defaults.

## PR-SW-004

**Autosave success reporting** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/Autosave.h:202-207`
- **Evidence:** copyFileTo and moveFileTo results unchecked; ++saves counts a failed move as a success, and a failed move after copying leaves 'previous' == current while the new data sits in .tmp.
- **Plan:** Check every step; keep the last good autosave; report failure. Test with a read-only folder.
- **Fix:** AutosaveFile.h writeAutosave(): every step checked (folder, write + size check, copy to the spare, move into place, info file); the last good autosave survives any failure; failures counted (savesFailed). Tests: good saves rotate correctly; folder-is-a-file fails; a blocked replacement fails with the last good autosave intact and no .tmp left.

## PR-SW-005

**Unlocked project snapshot** · priority H · NOT-REPRODUCED · gate G2 · **FIXED**

- **Location (verified):** `Source/Autosave.h:192-194`
- **Evidence:** The copy relies on 'only the message thread writes the song'. No audio-thread writes to *song found in Player.cpp; background workers (stretch, stems, plug-in async) need checking under TSan.
- **Plan:** TSan build of the lab stress mode; document the invariant in PluginProcessor.h.
- **Fix:** Verified, no defect: the song's one writer is the message thread (under the lock); the player holds a const Song*, processBlock only reads it, and workers get copies or post back to the message thread. The invariant is written down at PaulaProcessor::song, and ProcessorTest's PR-SW-005 section holds it: the audio thread plays while the message thread edits under the lock and copies without it, packing copies on worker threads. Under ThreadSanitizer (PRV_STRESS_MS=3000: 190 edits and copies, 1720 audio blocks): 0 warnings for the whole processor test. Control: PRV_STRESS_RACE=1 plants an unlocked write on the audio thread and TSan reports it. ASan/UBSan: processor and file tests clean. Evidence: evidence/sanitizers.txt.

## PR-SW-006

**Radio worker lifetime** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/RadioHost.cpp:171-175 ~RadioDirectory, 236-243 run`
- **Evidence:** Workers capture `this`; the destructor waits at most 2 s, then frees the object while a stalled HTTP fetch still runs and later touches `cs`, `servers`, `lastGood`.
- **Plan:** Workers hold a shared_ptr to the state they use (not `this`); destructor cancels; nothing touches freed memory. ASan test with a stalled fetch.
- **Fix:** The radio directory's background fetches hold a shared State (servers, lock, last server, alive, running) and a shared_ptr to the network (RadioNetSwitch::inner is shared) instead of `this`; a fetch stops trying servers once the directory has gone. ProcessorTest: a network that hangs 3 s; the directory and the network switch are destroyed while the fetch is stuck; the fetch completes later touching only what it owns (1 request, then it stops). (A sanitizer build would show the snapshot's use-after-free; not run yet.)

## PR-SW-007

**Crafty shared scratch** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `third_party/crafty/dsp/cr_wt.c:13`
- **Evidence:** `static float re[129], im[129], acc[...]` inside cr_wt_build: two instances building banks on different threads race.
- **Plan:** Upstream (FM-1 first): caller-owned scratch; on the FM-1 it stays static (single thread).
- **Fix:** Fixed upstream in Crafty Synth 0.22 (commit e3303c7), synced into third_party/crafty: cr_wt_build_s takes a caller-owned cr_wt_scratch_t; every cr_inst has its own; the FM-1 keeps cr_wt_build (one shared space, one thread), unchanged. Crafty host tests all ok (inst_test under ASan/UBSan); new check: all nine factory banks built both ways are bit-identical.

## PR-QA-001

**Aliasing reference convergence** · priority H · CONFIRMED · gate G1 · **OPEN**

- **Location (verified):** `Tests/EngineTest.cpp:7996-8046 (PRV_ONLY=alias)`
- **Evidence:** Renders at 48 and 192 kHz and treats 192 kHz as the alias-free reference without showing convergence.
- **Plan:** Lab: 48/96/192/384 kHz progression, independent filtering, convergence reported.

## PR-QA-002

**Performance diagnostics** · priority H · CONFIRMED · gate G1 · **FIXED**

- **Location (verified):** `Source/Diagnostics.cpp`
- **Evidence:** Block time and lock wait are recorded, but no percentiles; lock waits below the report threshold disappear; no allocation counts.
- **Plan:** Lab benchmark mode: per-block times, p50/p95/p99/p99.9, deadline misses, allocations (operator new hook in the test binary).
- **Fix:** Partly (the lock): Diagnostics counts every audio-thread wait for the song lock in a histogram (<0.01, 0.05, 0.1, 0.25, 0.5, 1, 5 ms, longer) - previously only waits over 1 ms - and records every withLock hold over 0.5 ms with its caller's file:line (std::source_location), both in the diagnostics report. ProcessorTest: 20 blocks -> 20 histogram entries; a 3 ms hold is recorded at its exact line. Block-time percentiles and allocation counts are in the DSP lab (rt); per-processor CPU in the app is still open.

## PR-QA-003

**Aliasing coverage** · priority H · CONFIRMED · gate G4 · **OPEN**

- **Location (verified):** `Tests/EngineTest.cpp:7996-8046`
- **Evidence:** Three synths, few notes, left channel, one big block.
- **Plan:** Lab matrix: all synths, rates, pitches, both channels, realistic blocks.

## PR-QA-004

**Always-passing assertion** · priority H · CONFIRMED · gate G1 · **FIXED**

- **Location (verified):** `Tests/EngineTest.cpp:4320 and 7559`
- **Evidence:** `CHECK (... || true)` at 4320 (and a second one at 7559 the audit didn't list) can never fail.
- **Plan:** Remove the tautologies after checking the real values; scan for others.
- **Fix:** Tautology removed: CHECK (fxParamText (Vast, 10, p) == "NEBULA"). Real value probed first (NEBULA). Mutation proof: expecting ABYSS makes the check FAIL (evidence/qa004_mutation.txt). Full scan of EngineTest.cpp for `|| true`, CHECK(true), self-comparisons: none left.

## PR-QA-005

**Measurement export errors** · priority H · CONFIRMED · gate G1 · **FIXED**

- **Location (verified):** `Tests/EngineTest.cpp:7954, 7977, 7991, 8013`
- **Evidence:** PRV_DIR used unchecked (null -> crash in string concat? / wrong path), fopen/fwrite failures ignored, exit status 0.
- **Plan:** Shared writeRaw() that checks the directory, the write length, and fails the run.
- **Fix:** exportDir() checks PRV_DIR is a folder; writeF32() checks fopen, the fwrite count and fclose; any failure prints FAIL and the analysis mode exits 1. Evidence: unset -> 1, missing folder -> 1, unwritable (/proc) -> 1, good folder -> 0 with 12 files (evidence/qa005_qa006.txt).

## PR-QA-006

**CTest integration** · priority M · PARTIAL · gate G1 · **FIXED**

- **Location (verified):** `CMakeLists.txt:395-406`
- **Evidence:** No enable_testing()/add_test. CI does run the binary directly and a failing exit code does fail the job (bash steps), so failures propagate - but there's no test discovery or per-group results.
- **Plan:** enable_testing + add_test per group (PRV_ONLY modes); CI calls ctest --output-on-failure with JUnit output.
- **Fix:** enable_testing(); ctest tests engine.all (label engine) and engine.helix/tg101/ring/studio (label quick). CI runs `ctest -L engine --output-on-failure --output-junit` and uploads the XML. Build steps already use pipefail. Evidence: a mutated check makes `ctest -R engine.studio` report Failed; restored -> Passed.

## PR-QA-007

**Transient detection benchmark** · priority M · CONFIRMED · gate G4 · **OPEN**

- **Location (verified):** `third_party/choppage/src/TransientDetector.cpp`
- **Evidence:** No precision/recall measurement.
- **Plan:** Lab: annotated synthetic breaks (licence-free), precision/recall/timing error.

## PR-PERF-001

**Reese envelope caching** · priority M · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/ReeseSynth.cpp:250-344`
- **Evidence:** exp() for invariant coefficients per call.
- **Plan:** Profile first (G5).

## PR-PERF-002

**Reese pitch calculations** · priority M · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/ReeseSynth.cpp:319`
- **Evidence:** std::pow per voice per sample for the sub pitch.
- **Plan:** Profile first.

## PR-PERF-003

**Inaudible sub oscillator** · priority M · CONFIRMED · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/ReeseSynth.cpp:317-330`
- **Evidence:** The sub is computed then multiplied by SubLevel even at 0.
- **Plan:** Phase-only path at 0 (phase keeps running).

## PR-PERF-004

**Inactive oversampling** · priority M · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/ReeseSynth.cpp`
- **Evidence:** 4x path runs with drive 0 (keeps latency constant).
- **Plan:** Profile; keep constant latency.

## PR-PERF-005

**ROM invariant calculations** · priority M · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/RomSynth.cpp:165-275`
- **Evidence:** e.g. chordOf(...).size() and sqrt per voice per sample (line 258).
- **Plan:** Profile first.

## PR-PERF-006

**Pad glide coefficient** · priority M · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/PadSynth.cpp:395-590`
- **Evidence:** exp per sample.
- **Plan:** Profile first.

## PR-PERF-007

**Delay buffer memory** · priority M · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/Mixer.cpp:22-26, Player.cpp:73-74`
- **Evidence:** Preallocated delay lines per slot/track/instrument (kMaxSlotDelay 16383, kMaxTrackDelay 65535, stereo float).
- **Plan:** Measure RSS per engine (bounces create extra engines).

## PR-PERF-008

**Zero-delay fast path** · priority M · CONFIRMED · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp:2367-2370`
- **Evidence:** `sampleDelay[t] > 0 || maxDelay() > 0`: maxDelay is always > 0 (preallocated), so the delay line runs even at delay 0.
- **Plan:** Skip when delay is 0 and the line holds no pending history (track the last non-zero delay).

## PR-PERF-009

**Full instrument scans** · priority M · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp:2087-2150`
- **Evidence:** Per-chunk scans of all instrument slots.
- **Plan:** Profile first.

## PR-PERF-010

**Muted instrument rendering** · priority M · BY-DESIGN · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp:2360-2448`
- **Evidence:** Muted instruments keep running so tails/clocks stay right.
- **Plan:** Keep; dormant detection only if profiled.

## PR-PERF-011

**Spring invariant feedback** · priority M · CONFIRMED · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:197`
- **Evidence:** std::pow inside the per-sample loop with block-invariant inputs.
- **Plan:** Hoist; bit-identical test.

## PR-PERF-012

**Dry/wet trigonometry** · priority L · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `StudioFx.cpp, StudioFx2.cpp`
- **Evidence:** sin/cos equal-power gains per call.
- **Plan:** Profile first.

## PR-PERF-013

**PhatCrusher workload** · priority M · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:896-990`
- **Evidence:** FIR + nonlinear per sample.
- **Plan:** Profile first.

## PR-PERF-014

**Modulation table clearing** · priority L · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/Modulation.cpp:327`
- **Evidence:** memset of full slot tables per chunk.
- **Plan:** Profile first.

## PR-PERF-015

**Shared SIMD** · priority M · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `third_party/helix-core/src/Engine.cpp, Oscillator.cpp:203`
- **Evidence:** Helix has a SIMD path only for warp-off/os 1.
- **Plan:** Research.

## PR-PERF-016

**Multicore feasibility** · priority L · CONFIRMED-MEASURE · gate G5 · **OPEN**

- **Location (verified):** `Player.cpp, Mixer.cpp`
- **Evidence:** Single-threaded graph.
- **Plan:** After AUD-001; research.

## PR-PERF-017

**Helix/Crafty parameter scans** · priority M · CONFIRMED · gate G5 · **OPEN**

- **Location (verified):** `HelixSynth.cpp:251-268, CraftySynth.cpp:145-150`
- **Evidence:** setParameter(i) calls apply(), which scans every parameter (skipping unchanged).
- **Plan:** Apply only index i on setParameter.

## PR-PERF-018

**Tremolo invariant denominator** · priority L · CONFIRMED · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/StudioFx2.cpp:693`
- **Evidence:** tanh(sk) recomputed per sample.
- **Plan:** Hoist.

## NEW-001

**Synth update() allocates on the audio thread** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/Player.cpp:2066 updateSynths -> s->update(in) (every built-in synth)`
- **Evidence:** MEASURED (lab rt): 6-9 heap allocations each time a setting changes, every synth. Player::updateSynths runs per chunk on the audio thread and calls update(in): `in.pluginState == lastState` compares a vector every chunk, and on a change `lastState = in.pluginState` (vector copy: allocation) and readBuiltinState(in) (returns a new std::vector). Every GUI knob move on a built-in synth allocates on the audio thread.
- **Plan:** Publish parameter changes through the existing setParameter path or a preallocated per-synth value array with a change serial; no vector copies on the audio thread. Test: GUI knob change during playback -> zero audio-thread allocations.
- **Fix:** BuiltinStateCache (BuiltinSynths.h): the settings copy and values are kept in storage made up front (8 KB / 256 values); update() no longer allocates. All 12 synths. Lab: allocations on a settings change 6-9 -> 0 in every synth.

## NEW-002

**Second always-true assertion** · priority H · CONFIRMED · gate G1 · **FIXED**

- **Location (verified):** `Tests/EngineTest.cpp:7559`
- **Evidence:** `CHECK (m.isFlat() == false || true)` - same defect class as QA-004, not listed in the audit.
- **Plan:** Fixed with QA-004.
- **Fix:** CHECK (m.isFlat() == false) (probed value: false); mutation to `== true` fails (evidence/qa004_mutation.txt).

## NEW-003

**One NaN/Inf sample permanently poisons most effects** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/StudioFx.cpp, StudioFx2.cpp, Effects.cpp (recursive state: filters, delay lines, reverbs)`
- **Evidence:** Measured (DSP lab `numeric`): after one NaN input sample, 19 of 25 built-in effects output NaN for the rest of the run (never recover); 14 of 25 after one +Inf. Sources of such a sample: a hosted plug-in, an unstable modulation, a bad file. Combined with PR-AUD-015 (no containment), one bad sample can silence a track or the master until the song is reloaded.
- **Plan:** Contain at the insert boundary: the mixer checks each slot's output block, replaces non-finite samples with 0 and resets that effect (its state is gone anyway); the same at plug-in boundaries and the final output. Test: lab `numeric` -> every effect recovers within one block.
- **Fix:** Numeric.h containNonFinite (bit test: safe under any FP flags). MixerEngine::runInserts contains the input of every insert chain and the output of every effect; an effect that produces NaN/Inf is reset and counted (nonFiniteEvents). Test (engine `audit`): every built-in effect on a track insert, one NaN then one Inf in the input: output always finite and still sounding 300 blocks later (before: lab baseline, 19/25 effects NaN for good).

## NEW-004

**Helix's retired-table queue had two consumers** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/HelixSynth.cpp apply() and third_party/helix-core/src/Engine.cpp setTable()`
- **Evidence:** Engine::retired_ is a single-consumer queue, but collectGarbage() (its consumer) was called both by HelixSynth::apply() on the audio thread and by Engine::setTable() on the table library's worker thread - two threads popping it concurrently.
- **Plan:** Only the library worker collects (via setTable); HelixSynth no longer calls collectGarbage.
- **Fix:** Fixed with PR-AUD-027: collectGarbage is no longer called from HelixSynth.

## NEW-005

**CRAFTY builds wavetable banks on the audio thread** · priority L · BY-DESIGN · gate G5 · **OPEN**

- **Location (verified):** `Source/engine/CraftySynth.cpp (cr_inst without defer_tables)`
- **Evidence:** A bank change (knob, automation, matrix) rebuilds the bank inside render (a DFT; 'a few milliseconds' on the FM-1). Measured on the desktop (lab rt, every parameter automated): the slowest automated CRAFTY block is 66-133 us against a 2667 us deadline - far inside the budget, so not a real-time problem at desktop speeds. Crafty's own deferral (defer_tables) is single-threaded by design (it rebuilds in place), so moving it to another thread would need double-buffered banks upstream.
- **Plan:** None now; revisit only if field data shows CRAFTY blocks near the deadline.

## NEW-006

**GRANULAR silent in sanitizer builds (GCC 13 miscompile)** · priority L · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/BuiltinSynths.cpp GrainSynth::render (the grain window read)`
- **Evidence:** Found by the ASan/UBSan engine run: GRANULAR presets with WINDOW other than SMOOTH were silent, with no sanitizer report. GCC 13.3 with -fsanitize=shift or integer-divide-by-zero compiled (g.win == 0 ? win : window (g.win))[index] so the non-SMOOTH branch read the index from a stack slot only the SMOOTH branch had filled (gdb: 259232 where the grain length was 1920; a segfault in a small harness). Plain -O1/-O2 builds, and so every release, compute it correctly.
- **Plan:** Compute the index, then pick the table, then read: correct in every build; keeps sanitizer runs meaningful.
- **Fix:** Rewritten as index, table, read (three statements). Harness over all GRANULAR presets: 0 silent with -O1 -fsanitize=undefined, -O1 -fsanitize=address,undefined and -O2 (4 silent and a segfault before, with the sanitizers). The ASan/UBSan engine run then passes the GRANULAR test. Evidence: evidence/sanitizers.txt.

## NEW-007

**Base-rate and 4x polyBLEP oscillators fold back** · priority H · CONFIRMED · gate G4 · **HELD**

- **Location (verified):** `Source/engine/MorphSynth.cpp, PadSynth.cpp (base rate); AcidSynth.cpp, Tg101Synth.cpp (4x)`
- **Evidence:** Found by the G4 static-patch spectra: their saws and pulses used a 2-point polyBLEP, whose leftover images fold back; alias estimate at 48 kHz on note 84: MORPH -47 dBc, PAD -65, ACID -49 (even at 4x), TG101 -62 (-53 at note 108). A 2-point polyBLEP saw on the same high C: -40 dBc.
- **Plan:** Use the minimum-phase band-limited step Paula's own output uses (Blep.h): a BlepRing per oscillator, phases interpolated.
- **Fix:** HELD on branch engineering/dsp-held (band-limited-step oscillators (PRV_DSP_BLEP_OSC); docs/engineering/DSP_HELD.md there). Not on this branch: the reference implementation is restored here. Measured as held: Blep.h: BlepRing (a 64-tap ring of what each jump's band-limited step still lacks, phases interpolated) and blepSawAt(); MORPH and PAD (a ring per oscillator / unison copy) and ACID and TG101 (one ring at their 4x rate; ACID's sub square and TG101's sub pulse too) build a BlepTable per rate. Lab static spectra at 48 kHz, note 84: MORPH -47 -> -114 dBc, PAD -65 -> < -120, ACID -49 -> < -120, TG101 -62 -> < -120 (108: -53 -> < -120). Engine test testAuditBandLimited (a high C, filters open, Goertzel where harmonics 20-60 fold): MORPH -113, PAD -127, ACID -137, TG101 -105 dBc, all held below -90 (the old polyBLEP: -40). CPU within run-to-run noise; no allocation. Follow-up (found by the FM-1 port of this fix): the minimum-phase steps land about 3 samples late on average, so the saws sat off zero (mean 0.124 on a high C at 48 kHz, 0.496 two octaves up); BlepTable::meanArea() and a matching lower ramp in blepSawAt make the mean 0.00000 (testAuditBandLimited checks it); pulses and squares cancelled already. Evidence: evidence/g4_oscillators_before_after.txt.

## NEW-008

**Modulation tables built on the audio thread on first use** · priority M · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/Modulation.cpp modParams() (called by ModEngine::run through modNotesFrom)`
- **Evidence:** modParams() keeps its per-source parameter lists as function statics, built on their first call. When a song with a modulator switched on (the SIDECHAIN DUCK is one) plays before anything on the message thread has asked for them, the first audio block builds them: 7 operator new calls in block 0 of the RT sweep (stack: operator new <- modParams <- modNotesFrom <- ModEngine::run <- MixerEngine::process <- Player::renderChunk <- PaulaProcessor::processBlock).
- **Plan:** Build the tables in ModEngine::prepare (message thread). No change to what they hold or to the sound.
- **Fix:** ModEngine::prepare builds every source's table (message thread). ProcessorTest RT-SWEEP now counts from the first block: 0 allocations (7 in block 0 before; shown by reverting the change). Tables unchanged, so the sound is unchanged. Evidence: evidence/rt_sweep.txt.

## NEW-009

**Long System Exclusive input allocates on the audio thread** · priority M · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/PluginProcessor.cpp processChunk (meta.getMessage() for every MIDI event)`
- **Evidence:** juce::MidiMessage keeps up to 8 bytes inline; a longer message (any SysEx: Akai sample dumps, gear dumps, the 40-byte test message) is copied to the heap when processChunk turns the buffer's event into a MidiMessage, and freed at the end of the iteration: one malloc and one free per message on the audio thread. The operator new hook cannot see it (JUCE's HeapBlock uses malloc); the sweep's C-allocator count does: 111 allocations and 111 frees in 10 s with ~110 SysEx messages.
- **Plan:** Recognise SysEx from the buffer's own bytes (data[0] == 0xF0) and pass them straight to pushSysex (which already copies into the preallocated FIFO); build a MidiMessage only for the short messages, which fit inline.
- **Fix:** processChunk passes SysEx from the buffer's bytes to pushSysex; other messages fit a MidiMessage inline. RT-SWEEP (with a 40-byte SysEx in about one block in 24): C allocator on the audio thread 0 allocations, 0 frees (111 / 111 in 10 s before). Evidence: evidence/rt_sweep.txt.

## NEW-010

**MIDI events outside an oversized block are dropped (a stuck note)** · priority L · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/PluginProcessor.cpp processBlock (the PR-AUD-002 split)`
- **Evidence:** processChunk clamps an event's position into the block, but the oversized-block split only copied events whose position was inside [0, total): an event at or past the end (outside the host contract, but sent by some hosts at loop points) was lost. Reproduced: a note-on at 0 and its note-off at 2048 in a 2048-sample block (prepared for 256) - the note kept sounding (energy 0.21-0.32 s later 152, the same as a note never released: 178; released in the block: 29.7).
- **Plan:** Clamp the position into the block before choosing the piece, as processChunk does; in-range events are unaffected.
- **Fix:** The split clamps each event into [0, total) before picking its piece. ProcessorTest RT-003: note-off at 2047 / 2048 / 5000 -> energy afterwards 29.7 / 29.6 / 29.7 (before: 30.7 / 152 / 146; held note 178). Evidence: evidence/rt_sweep.txt.

## NEW-011

**A failed autosave isn't retried until the song changes again** · priority L · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/Autosave.h Autosave::tick`
- **Evidence:** tick() records the change it is saving (lastId) before the background write; if writeAutosave fails (disk full, folder unwritable) the counter goes up (PR-SW-004) but the same changes are never tried again - the next attempt waits for the next edit. Found by reading; the failure itself is already reported in diagnostics.
- **Plan:** PROPOSAL (2026-11-30, for review): the worker reports success or failure through an atomic (never the audio thread; the message thread's timer reads it). On failure lastId is not advanced, so the next tick tries again; retries back off 10 s, 30 s, 60 s, then every interval (120 s), with no limit on how long changes stay protected but at most one write in flight (busy flag) and no retry storm. After 2 consecutive failures the status line says AUTOSAVE FAILED: <reason> - and the reason (couldn't make the folder / write / move into place) comes back from writeAutosave as text; after the next success it says AUTOSAVE OK AGAIN once. The last good autosave and its spare are never touched by a failed attempt (already so: temporary file first). Test: a folder made read-only (and a planted failure hook for Windows) - failures counted, retried on the schedule, status text set, success after the folder is writable again; and the audio thread is never involved (the sweep's counters).
- **Fix:** Owner-approved 2026-12-01. Autosave (Source/Autosave.h): a change is marked safe only when its write succeeds; a failed write is retried after 10, 30 and 60 s, then every interval (120 s), one write at a time; after 2 failures in a row the status line says AUTOSAVE FAILED: <the step that failed> - TRYING AGAIN IN <n> S, and AUTOSAVE WORKING AGAIN once it works. writeAutosave (Source/AutosaveFile.h) rewritten so no failed write loses a good file: the new song is flushed and read back before anything is touched; files are replaced by single atomic renames (juce::File::moveFileTo / copyFileTo delete the target first - not used for replacing); a damaged newest never becomes the spare; the old spare is retired only after the new song is in place, and a spare copy that couldn't be put in place is kept (and offered) until the next write finishes it. Tests: FileTest makes each of the 8 steps fail by injection, plus two real failures (a folder in the temporary file's place, a damaged newest): after every failure the newest and the spare are what they were and no temporary file is left. ProcessorTest: retry gaps 10 / 30 / 60 / 120 / 120 / 120 s, status messages, recovery after the fault clears, and an audio thread playing throughout with 0 allocations, frees, C-allocator calls and mutex locks. One earlier test changed (PR-SW-004's blocked spare): the new song is now saved and the old newest kept for recovery, instead of the whole write failing - its promise (the last good autosave survives) is unchanged and still checked. Evidence: evidence/autosave_faults.txt.

## NEW-012

**Crash recovery offers only the newest autosave** · priority L · CONFIRMED · gate G6 · **FIXED**

- **Location (verified):** `Source/PluginEditor.cpp recoverAutosave; Source/AutosaveFile.h`
- **Evidence:** writeAutosave keeps the previous autosave as autosave-previous.prv, but recovery only ever offers autosave.prv. If that file fails to load, recovery reports the error and the spare is never mentioned. (The write is atomic - temporary file, then rename - so a half-written autosave.prv has not been produced in any test; the spare protects against a song that crashes on load.)
- **Plan:** Ambiguous (UI): when autosave.prv fails to load, offer the spare in the same dialog. Needs owner approval before implementation.
- **Fix:** Owner-approved 2026-12-01. recoveryCandidates() lists the newest, a waiting spare copy (if it reads as a song) and the spare; PaulaEditor::recoverAutosave (which) loads the first, and if it doesn't load, asks whether to recover the next ('THE AUTOSAVE COULDN'T BE LOADED'), keeping both. No autosave is written while the crash question is open (Autosave::hold), so nothing offered can be replaced meanwhile. Test (data level): newest damaged - 2 offered, the newest fails to load, the spare loads. The dialogue itself is not driven by a test (message-thread UI).

## NEW-013

**An older session's autosave can be offered after a crash** · priority L · CONFIRMED · gate G6 · **FIXED**

- **Location (verified):** `Source/Autosave.h startSession`
- **Evidence:** A crash is detected as 'running.flag present and an autosave present'. If a session crashes before its first autosave (the first one comes after 2 minutes and a change), the autosave offered is the last session's - the dialog does show its time and song name, so nothing is overwritten unless it is chosen.
- **Plan:** Ambiguous (UI): note the session's start time in running.flag and say 'FROM AN EARLIER SESSION' when the autosave is older. Needs owner approval.
- **Fix:** Owner-approved 2026-12-01. running.flag holds when its session started; each autosave's .txt holds from= and session=. An autosave written by a session other than the one that crashed is labelled '- FROM AN EARLIER SESSION' in the recovery question and the status line; files from before this change (the file name alone) read as before, with no label. Tests: same session / earlier session / old-format labels (FileTest); a crashed session finding an earlier session's autosave (ProcessorTest).

## NEW-014

**No frozen song files guard backwards compatibility** · priority M · CONFIRMED · gate G2 · **IN-PROGRESS**

- **Location (verified):** `Tests/ (no song files from earlier versions); Source/SongFile.cpp reads versions 1-37 (38 version branches)`
- **Evidence:** The tests build songs with the current writer and read them back, so a change that broke reading an existing file would pass as long as writer and reader changed together. The MMD0 import has a hand-built file; .prv versions have none.
- **Plan:** Freeze a v37 file now (Tests/data/golden_v37.prv, every later version must read it as the song that wrote it) and add one per release from here. Files from earlier releases (v1-v36) need those releases' writers: proposed as a separate task (build the tagged releases' SongFile.cpp in a small tool).
- **Fix:** Tests/data/golden_v37.prv frozen (PRV_WRITE_GOLDEN=1 prv_file_test). FileTest COMPAT-001 checks both: the frozen file read and written again is byte-identical (semantic and byte-level compatibility), and the same song built on each platform writes the frozen bytes. The first version of the second check failed on macOS only (CI 46529363326): traced to the test's own a * b + c values being fused (FMA) by clang on Apple Silicon - reproduced on Linux with -mfma -ffp-contract=fast, gone with exact binary-fraction values (evidence/golden_crossplatform.txt). Earlier versions: outstanding (see plan).

## NEW-015

**Damaged song files were only tested for the audited fields** · priority M · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Tests/FileTest.cpp`
- **Evidence:** PR-SW-001..003 test the specific fields the audit named. Nothing tried arbitrary damage, or played what a damaged file reads as.
- **Plan:** Fuzz: random bit flips, wrong lengths/counts, truncation and inserted bytes on a v37 song; every file must read or be refused without a crash, quickly, and every file that reads must play finite audio. Also run under AddressSanitizer.
- **Fix:** FileTest CRASH-001 (400 rounds in CI; PRV_FUZZ_ROUNDS for more): every damaged file reads or is refused, quickly, and every file that reads plays 0.2 s through a Player with its built-in synths and effects, all finite. Release: 6000 rounds, 5612 read, 388 refused, slowest read 39 ms, 0 non-finite. Under AddressSanitizer + UBSan it found NEW-017; after that fix, 800 rounds clean. Evidence: evidence/file_fuzz.txt.

## NEW-016

**MIDI notes below C-1 all play and release as the same note** · priority L · CONFIRMED · gate G6 · **OPEN**

- **Location (verified):** `Source/PluginProcessor.cpp processChunk (note = jlimit (1, kNoteMax, midi - 23))`
- **Evidence:** MIDI notes 0-24 are clamped to tracker note 1 (and those above the range to the top note), so two different low keys held together are one jam note: letting go of either releases both. Found by reading.
- **Plan:** Ambiguous: playing them out of range is impossible in the tracker's note range, so the choice is ignore them, fold them by octaves, or keep the clamp. Needs owner decision; no change made.

## NEW-017

**A damaged loop (start + length past 2^31) was accepted as a loop** · priority M · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/engine/Song.h Instrument::isLooped (used by the reader, SongFile.cpp:786, and the player)`
- **Evidence:** Found by CRASH-001 under UndefinedBehaviorSanitizer: loopStart + loopLength is computed in int; with loopStart 2028773612 and loopLength 686575852 (a damaged file) the sum overflows (undefined behaviour; in practice it wraps negative), so isLooped() said yes and the reader kept the loop instead of clearing it. Reproduced in the release build: read back as start 2028773612, length 686575852, looped 1. The player then plays a loop far outside the sample.
- **Plan:** Compare in 64 bits. Only values outside any real sample change meaning; every valid loop is unchanged.
- **Fix:** isLooped() adds in int64_t. FileTest NEW-017 (the fuzz's values): read back as start 0, length 0, not looped (before: kept as a loop); the song as it was plays 1 s, finite. The UBSan report is gone from the fuzz run (evidence/file_fuzz.txt).

## NEW-018

**CRAFTY's arpeggiator / sequencer depended on the host's block size (a regression of the PR-AUD-026 fix)** · priority M · CONFIRMED · gate G3 · **FIXED**

- **Location (verified):** `Source/engine/CraftySynth.cpp CraftySynth::Impl::pull (chunk length); third_party/crafty/core/cr_arp.c cr_arp_run`
- **Evidence:** Found 1 Dec 2026 by prv_instrument_test C6b (integration work): factory presets 56..63 (arp / sequencer) rendered in blocks of 64, 480 or 1024 differed from blocks of 512 by up to 0.866 (full-scale notes moved). Cause: cr_arp_run steps at the start of the render call in which its frame count reaches the step; PR-AUD-026 cut chunks at block ends, so where calls start - and so the arp - followed the host's blocks. main (fixed 128-frame chunks) passes C6b but places steps up to 128 frames early.
- **Plan:** Cut chunks also on the 4-frame grid just before the arp's next step or gate end (Paula's host code; Crafty's own files unchanged). Same check must hold for Crafty's AU / VST3 (8e6baa1 carried PR-AUD-026 there): to be raised with the owner.
- **Fix:** CraftySynth::Impl::arpCap(): a chunk also stops on the CR_CTRL grid strictly before the free-running arp's next step or gate end (computed from cr_inst's arp state and cr_arp_bpm / cr_arp_ticks as cr_inst_render does). prv_instrument_test C6b: presets 56..63 at blocks 64 / 480 / 1024 now bit-identical to 512 (before: up to 0.866); C6 (blocks 1..4096, random) and C7 (onset spread) still pass; full ctest 12/12. Arp steps now land within 4 frames of their count (before PR-AUD-026: up to 128 frames early), so arp presets sound slightly different from main (timing only). Evidence: evidence/integration_2026-12-01/instrument_test_release.log, ctest_after_fix.log. Crafty's own plugins (0.23+) likely share the regression: not changed here (needs authorisation for that repo).

## NEW-019

**Save / Save As could delete the song it was replacing when the final rename failed** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/PluginEditor.cpp PaulaEditor::startSaving (the save thread: tmp.moveFileTo (file), then tmp.deleteFile() on failure)`
- **Evidence:** Found 1 Dec 2026 while preparing the private beta (project integrity review). The save wrote '.<name>.saving' and then juce::File::moveFileTo'd it over the song; moveFileTo deletes its target first (juce_File.cpp: newFile.deleteFile(), then moveInternal), so a move refused after that delete - a file locked by another program or a sync client on Windows, a removed or full disk - left no song, and the failure path then deleted the .saving file as well: both copies gone. Not reproduced on a real failure here (needs one); the sequence is shown by FileTest (the delete-then-refused-move) and by the JUCE source. The autosave already avoided this (NEW-011); the user's own save did not.
- **Plan:** Save as the autosave does: write, flush and read back the temporary, then replace the song in one rename; on any failure leave the song untouched and keep a temporary that holds a good song.
- **Fix:** prv::saveSongFile (AutosaveFile.h), used by Save / Save As (PaulaEditor::startSaving's thread): pack; write '.<name>.saving' with writeWhole (flushed, size checked); read it back as a song; replace the song with replaceAtomically (std::filesystem::rename: POSIX rename / MoveFileEx REPLACE_EXISTING - the song is the old file or the new one, never missing). Any failure: the song untouched; the temporary removed if bad, kept if it holds the good new song (the status line says where). The reason reaches the status line and the diagnostics log. Test: FileTest NEW-019 - two saves (no temporary left); each step made to fail (Pack, WriteTemp, VerifyTemp, Replace): the song still reads as the last good one, the temporary kept only after a failed replace and reads as the new song; a read-only folder (non-root only); the old sequence (delete, then a refused move) shown to leave no song. Limitation: not exercised against a real Windows file lock (needs Windows).

## NEW-020

**A song file cut short (an interrupted copy, a sync still under way) opened silently as if it were whole** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/SongFile.cpp readSongLimited / loadSongFile; Source/PluginEditor.cpp PaulaEditor::loadSongFrom`
- **Evidence:** Found 1 Dec 2026 by the private-beta integrity test (Tests/JourneyTest.cpp): the JUNGLE 170 fixture cut at 10 %, 50 % and 90 % of its length opened with no error and no note (evidence/beta_2026-12-01/new020_before.txt). Cause: JUCE's GZIPDecompressorInputStream can't tell a finished zlib stream from one that ran out of input, and the reader deliberately accepts missing trailing sections (older versions are shorter; PR-SW-002 kept 'a cut-short file still loads'). The editor then bound the song to the file, so SAVE replaced the whole file with the part that could be read: data loss on a partly synced or copied project (the shared-folder workflow names that case).
- **Plan:** Detect the end: a zlib stream ends with the Adler-32 of its unpacked data, so a cut file's last four bytes don't match. Keep loading what can be read (as before), but flag it, say so, and open it as an unsaved song so SAVE asks for a name.
- **Fix:** packedDataComplete (SongFile.cpp): the Adler-32 of the unpacked data (computed in the reader, zlib's NMAX reduction) against the zlib trailer; Song::incompleteFile set by readSongLimited (not saved). loadSongFile adds the note 'THIS FILE ENDS EARLY (CUT OFF, OR STILL BEING COPIED OR SYNCED) ...'; PaulaEditor::loadSongFrom opens such a song with no file (SAVE asks for a name) and logs it. FileTest NEW-020: the beta fixtures and the golden file, whole: never flagged; cut at every 1 % and 1-4 bytes short (412 files): 55 refused with a reason, 357 opened flagged, 0 silently (before: the journey test's 10 / 50 / 90 % cuts opened silently). Extended (982a701): recovering a cut-short autosave no longer binds it to the song it came from (fileToBindAfterOpen / fileToBindAfterRecovery; FileTest NEW-020 (recovery)). Limitations: a file damaged inside with a matching checksum; the editor is tested through the helpers it calls, not driven. Dossier: P0_PROJECT_INTEGRITY_VERIFICATION.md.

## NEW-021

**A sample longer than 2^24 frames (a 5-minute take or bounce at 88.2 kHz and above) reopened cut, and the rest of the song misread** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/SongFile.cpp readSongLimited (instrument sample length capped at 1 << 24)`
- **Evidence:** Found 1 Dec 2026 by the private-beta stress test (two 10-minute samples saved and reopened: not sample-exact). SAMPLE records up to 300 s and BOUNCE up to 5 minutes at the device's rate: 26.5 M frames at 88.2 kHz, 28.8 M at 96 kHz. The writer wrote every frame; the reader capped a sample's length at 2^24 (16.8 M), so it read that many and then took the rest of the sample as the following fields - FileTest NEW-021 before the fix: 'read ok', 16 777 216 of 16 825 216 frames, the next instrument's name garbage (evidence/beta_2026-12-01/new021_before.txt). The save's read-back check (NEW-019) passed, because it only checked that the file read as a song.
- **Plan:** Read lengths up to a bound above anything the app makes (the PR-SW-002 bytes-remaining bound still limits what is allocated). Save and autosave also check that what reads back has the shape that was written (block lengths, song list, every sample's length), so a future writer / reader disagreement fails the save and keeps the old file.
- **Fix:** SongFile.cpp kMaxSampleFrames = 1 << 27 (134 M frames; the app makes at most ~61 M: 300 s + pre-roll at 192 kHz) replaces the 1 << 24 cap; the PR-SW-002 bytes-remaining bound is unchanged. AutosaveFile.h autosave_detail::sameShape (block count and lengths, song list length, each instrument's sample lengths, not incomplete) is now part of the read-back in saveSongFile and writeAutosave. FileTest NEW-021: 2^24 + 48 000 frames stereo at 96 kHz round-trips sample-exact with the next instrument and the tempo intact (before: cut at 2^24, next name garbage); sameShape catches a cut sample; saveSongFile + loadSongFile of it exact. JourneyTest stress: two 10-minute stereo 48 kHz samples (28.8 M frames each) save (186 MB) and reopen sample-exact. Limitation: long samples are not otherwise stress-tested for playback precision beyond 4 s of play.

## NEW-022

**Undo of an instrument step brought a plug-in instrument back with the settings of the last save / autosave, not those it had at the step** · priority M · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/History.cpp History::capture (callers without capturePluginStates: BACK TO A SAMPLE, CLEAR INSTRUMENT, LOAD INSTRUMENT)`
- **Evidence:** Found 2 Dec 2026 by workstream E (Beta 2): prv_processor_test defect-new-022 - last capture 0.80, a tweak to 0.60 in the plug-in's window, then BACK TO A SAMPLE or CLEAR INSTRUMENT and UNDO: the plug-in came back with 0.80 (evidence/reliability_beta2_2026-12-02/new022_repro.txt). History::capture copied the instrument's pluginState as stored in the song; only some callers captured the plug-in first.
- **Plan:** Capture the running plug-in's state in History::capture itself (instrument and mixer steps), so every caller records the settings as they are now.
- **Fix:** History::capture: an instrument step takes a running plug-in instrument's state (synthAt()->state()) and a mixer step each running effect plug-in's state (pluginAt()->state()) at the moment of the step, on the message thread. ctest app.new022 (prv_processor_test defect-new-022): exit 1 before (evidence/reliability_beta2_2026-12-02/new022_repro.txt), passes after. Limitation: an instrument's own insert plug-ins in an instrument step are still as last captured.

## NEW-023

**An autosave's label could name the previous song's file after a refused or interrupted label rename: SAVE after recovery overwrote that song** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/AutosaveFile.h writeAutosave (song replaced first, label second, the label rename's result ignored)`
- **Evidence:** Found 2 Dec 2026 by workstream E (Beta 2): files.robustness NEW-023 fault injection - before the fix 3 of 3 cases bound the recovered song to another song's file (4 checks failed; evidence/reliability_beta2_2026-12-02/new023_before.txt).
- **Plan:** Remove the old label first (put it back if the song can't go in), then the song, then its label: stopped anywhere, a song has its own label or none.
- **Fix:** AutosaveFile.h replaceLabelled: the old label goes first (put back if the song can't go in), then the song, then its label; two inert fault-injection steps for the test. files.robustness NEW-023: before 3 of 3 cases bound to another song's file, after none (evidence/reliability_beta2_2026-12-02/new023_before.txt, new023_after.txt). Trade-off: an old label that can't be removed at all makes that autosave fail and retry instead of succeeding with a wrong label. Commit 303e732.

## NEW-024

**A loop of exactly 4 frames ending at END is not looped by the voice: it plays once** · priority L · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp voice start (looped = in.isLooped() && in.loopStart < re - 4)`
- **Evidence:** Found 2 Dec 2026 by engine.all testSampleBoundaries (Beta 2): Instrument::isLooped accepts loopLength >= 4, the voice only loops when the loop starts more than 4 frames before END; a MOD's smallest loop at the end of its sample plays once (all seven playback models). Heritage playback: not changed.
- **Plan:** Owner decision under the heritage DSP policy. Proposed if accepted: loopStart <= re - 4 (heritage.baseline has no such loop and would not move).

## NEW-025

**RENDER WAV, stems, CV files and sample export reported a failed write (disk full, removed drive) as done, and deleted the file being replaced before writing** · priority H · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/SongFile.cpp renderSongToWav, writeInstrumentWav`
- **Evidence:** Reported by the owner via the independent review (2 Dec 2026, 'failed writes could be reported as successful'). Reproduced on a real full disk (1 MB tmpfs, FileTest NEW-025 with PRV_FULL_DIR): render returned TRUE with no error, and the user's earlier MIX.wav was replaced by a cut-short file (evidence/reliability_beta2_2026-12-02/new025_before.txt). Cause: the writers' return values were ignored, the header written on close was never checked, and each target was deleted before writing.
- **Plan:** Write each WAV to a hidden temporary beside it, check every write, close it and read it back (channels, rate, length), then put it over the target in one rename; all stems / CV files verified before any is replaced. A failure keeps the existing files and reports the reason.
- **Fix:** SongFile.cpp SafeWav (renderSongToWav, its stems and CV files, writeInstrumentWav for EXPORT SAMPLE / the sample editor): '.<name>.rendering.wav', every write checked, closed and read back (channels, rate, length in frames), then replaceAtomically over the target; with stems, every file is verified before any is replaced. FileTest NEW-025: a real full disk - before: 'render returned TRUE', the earlier MIX.wav CHANGED; after: the failure reported, MIX.wav unchanged, no temporary left (new025_before.txt, new025_after.txt); each step made to fail (open, write, read-back, replace) for render and sample export: reported, the earlier file byte-identical, no temporary; a stems render failing part-way keeps every earlier stem. beta.journeys' byte-identical renders unchanged. Limitation: if one of several stems can't be renamed into place after all were verified, the stems before it are new and the rest old (the error names the file).

## NEW-026

**Windows: opening a song (replaceSong) took 0.06-10 s, and the audio waited up to 110 ms, in the PR-AUD-018 lock profile of both Beta 3.1 builds (Beta 3: 3 ms, no waits)** · priority H · OBSERVED - reproduced on Linux under CPU contention; Windows cause not established · gate G2 · **OPEN**

- **Location (verified):** `Source/PluginProcessor.cpp replaceSong / processBlock (juce::SpinLock); measured by Tests/ProcessorTest.cpp aud018-study (ctest profile.aud018)`
- **Evidence:** Native CI lock profile (measurements, not a pass/fail gate), Windows Server 2025 runner, 2 CPUs, the same image (windows-2025-vs2026, 20261111.635) in all three runs. Beta 3 (run 48192702517, e638d0b): replaceSong mean 3.164 ms, audio waits >= 2 ms in 0 of 100 rounds, the whole profile 9.9 s. Beta 3.1 test build 1 (run 48410084649, 151d434): mean 740.4 ms, waits >= 2 ms in 2 rounds (worst 110.4 ms, in a round where replaceSong took 6.4 s), 86 s. Beta 3.1 verification run (48424432447, e72dbb9): mean 998.0 ms, waits in 7 rounds (worst 47.4 ms; slowest round 9.99 s), 114.5 s. macOS in the same runs: 2.1 / 2.9 / 2.3 ms, no waits. Linux (this workspace, 2 CPUs): 0.54 ms, no waits. The study and replaceSong are unchanged since Beta 3; the engine changes since Beta 3 are the PB-008 release-tail study code in Player (inactive: tailStudyMs is 0 in the app) and song notes. The control (nothing holding the lock) stays at 0 waits. In the separate lock-hold profile the locked section of replaceSong held the lock for a median of 9.3 ms and once 124 ms on build 1 (7.4 / 7.8 ms on the verification run; Beta 3 4.7 / 4.9 ms). The other lock-hold measurements on the same runner were about 1.5-2x Beta 3's, so the runner was slower in general, which does not explain a factor of 250. In the study the audio thread calls processBlock back to back with no pause (a real audio device leaves most of each period idle), and processBlock takes the SpinLock for every block, so one possibility is the message thread failing to catch the lock free; another is freeing the undo history. Neither is shown yet. Checkpoint 6 (Linux, 2 shared CPUs, aud018-study 20 rounds): quiet machine, empty withLock 0.013 ms, replaceSong 0.72 ms; with the study's 2 busy threads, empty withLock mean 276 ms (worst 660 ms) and replaceSong mean 243 ms with audio waits >= 2 ms in 11 rounds; loaded by other work, empty withLock mean 131 ms (worst 847 ms). With the audio thread paced like a device (128 samples every 2.67 ms), the same runs give empty withLock 0.001 ms and replaceSong 0.54-0.70 ms with no audio waits; freeing the history 0.025-0.028 ms throughout (evidence/beta3_1_cp6_2026-12-10/new026_paced_linux_*.txt). The Windows signature is reproduced on Linux under contention: the message thread failing to catch the spin lock that an unpaced audio thread retakes block after block; not the freeing.
- **Plan:** Test-only diagnostic added to the study (checkpoint 5, b3.1/checkpoint-5): each round also times an empty withLock while the audio thread runs, and freeing the same undo history with no audio. It runs in the next native build; it is not a fix and changes no production code. If the empty withLock is what takes seconds, the finding belongs to PR-AUD-001 (the lock's fairness between a busy audio thread and edits), which the edit-queue work is meant to remove; then check whether a real device callback at 128-512 frames can reproduce it on Windows. No production change without independent review. Checkpoint 6: realistic callback pacing added to aud018-study (test code only), so the next scheduled native build measures the paced case on Windows; no separate build. Not a CI artefact until the paced Windows figures show it; an audio thread whose callback uses most of its period approaches the unpaced case, so the finding stays with PR-AUD-001 (PR_AUD_001_ARCHITECTURE.md, section 3).

## NEW-027

**Reverse playback outside the band-limited-step path reads the nearest frame (no interpolation), while forward playback there interpolates (CLEAN linear included)** · priority M · CONFIRMED-MEASURE · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp renderVoice: the reverse branch after the band-limited-step path (also ping-pong's return leg)`
- **Evidence:** Read at b3.1/checkpoint-7 a4f7d90. renderVoice's reverse branch takes d[floor(pos)] (dr for the right channel) and steps pos down by inc; the forward branch, with STEPPED off, interpolates linearly (a + (b - a) * frac) and with STEPPED on integrates the stepped waveform. The branch is reached by every voice not on the band-limited-step path (usesBlep(): not Akai and STEPPED on), so CLEAN with STEPPED off, the Amiga models with STEPPED off, S950 and S1000. The band-limited-step path has its own reverse branch (a sample-and-hold level, as forward). Noticed by checkpoint 6's end-guard study (BETA_3_1_CHECKPOINT_6.md section 4): it raises the corners of reverse material. | Checkpoint 11 (11 Dec 2026; TB3 review: NEW-027 measurement prioritised), Tests/ReverseStudy.cpp (profile.new027), Linux: a looped sine, forward against reverse, residual (everything but the fundamental) re the fundamental. Linear-interpolating models (CLEAN, A500 / A1200 / A4000 with STEPPED off, S1000): reverse +20 to +33 dB at 1 kHz, +12 to +20 dB at 3.5 kHz, and up to 1.3 dB louder at 3.5 kHz (no interpolation roll-off). S950: +0.5 to +4.5 dB at C-1 to C-3, +11 to +28 dB at G-3 / C-4. **Correction to the line above, by reading and measurement:** the band-limited-step path's reverse branch is NOT as forward: forward places every change of level at its exact time; reverse sets one level per output sample, at its start (Player.cpp, renderVoice, usesBlep branch). Equal at C-1 / C-2 (within 0.8 dB); from C-3 upward reverse is worse, by up to 8 dB at C-3 and 3.6 to 43 dB at G-3 / C-4 (by model and frequency), on CLEAN, A500 and A1200 with STEPPED on - the Amiga models' default playback. Evidence: evidence/beta3_1_cp11_2026-12-11/linux/new027_reverse_study.txt; native in the next scheduled build's profile run.
- **Plan:** A separate investigation (checkpoint 7 review s12): forward and reverse behaviour per model; whether nearest-frame reverse is intended (S950's sample-and-hold character) or an omission (CLEAN, S1000, STEPPED off); audible effect (aliasing / zipper at non-unity pitch, measured in DSP-Lab terms); cost; project compatibility (songs with reversed samples would change sound); regression coverage (forward / reverse renders per model, the 152 heritage renders unchanged). No change to reverse playback until independently reviewed and approved.

## NEW-028

**STOP cuts every sounding sequencer voice dead at once (a hard cut, a possible click); running release tails carry on** · priority M · CONFIRMED-MEASURE · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp Player::stop(): voices[i].active = false for every track voice in one step`
- **Evidence:** DSP-Lab round 14 (TWISTED_TRACKER_HANDOVER_R14.md section 5), confirmed by reading Player::stop() at b3.1/checkpoint-7 a4f7d90: the sequencer voices are set inactive together, so a voice sounding at STOP ends on whatever sample it was at; tails (test-only studies) keep running. Today's behaviour, and the heritage behaviour. DSP-Lab round 15 built a test-only candidate (setStopReleaseStudy, round15_candidate.diff): release first, then resetSwitches; delayed notes never start; running creative fades finish within the release; off by default.
- **Plan:** Investigation separate from production (checkpoint 7 review s14): a short outgoing release (at most the approved anti-click length) on STOP, transport stopping at once, no further notes, effects tails as today, no added latency, heritage unchanged unless approved. Evaluate STOP during sustained bass, breakbeats and long creative fades, repeated STOP, rapid STOP / PLAY, song replacement (tails cannot outlive their song: a replacement still cuts), and audition playback. Integration plan: BETA_3_1_CHECKPOINT_7.md section 4.

## NEW-029

**The output stage's safety limiter keeps its gain reduction across a song load or exchange: a new song played within about 150 ms of replacing a loud one starts quieter** · priority L · CONFIRMED-MEASURE · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp outputStage (limGain / limHold, "instant down, back up over ~150 ms"); PluginProcessor replaceSong / exchangeSong (stop, keys off, setSong: the limiter is not reset)`
- **Evidence:** Checkpoint 8, Tests/ProcessorTest.cpp pb008-song-replacement SR-03 through the processor: song A (four looped subs at full level, over the limiter's 0.9 knee) playing, replaceSong, the new song played 10 ms later, against the same load made 2 s after a stop. First difference at the new song's first sample, largest 0.18 with every study off (0.16 with the 400 ms tail study): not a tail. With song A at volume 8 (the limiter never acts) both renders are bit-identical, with and without the tail study. The same holds for exchangeSong by code reading (the same stop / setSong sequence).
- **Plan:** For review only; nothing changed. Whether a load or exchange should reset the limiter's recovery is a product decision (it changes the first ~150 ms of a song started immediately after a loud one; the limiter is not one of the protected heritage engines, but no production DSP change is made without review and the owner's approval). The test keeps song A below the limiter so that SR-03 isolates the tails.

## NEW-030

**LOAD INSTRUMENT frees the old instrument (its sample data) while holding the audio lock** · priority M · CONFIRMED · gate G2 · **FIXED**

- **Location (verified):** `Source/SongFile.cpp placeInstrument (song.instruments[index] = std::move (f.instrument); the mixer slots assigned) called inside proc.withLock at Source/ui/Panels.cpp InstrumentPanel::loadInstrument`
- **Evidence:** Checkpoint 9, by reading: placeInstrument move-assigns the loaded instrument over the old one inside the caller's withLock, so the old instrument's sample vectors (and its inserts' plug-in state) are freed while the audio thread may be waiting for the lock. The other load paths swap and free outside the lock (PR-AUD-001 rank 1, Beta 2). Size of the hold: proportional to the old sample's memory (not measured yet).
- **Plan:** Proposed, not applied (for review): swap the instrument and its slots into the caller's InstrumentFile, so they are freed when it goes out of scope after the lock (the song's result is identical); a ProcessorTest case through the lock profile. PR-AUD-001's area: no change without review.
- **Fix:** SongFile.cpp prepareInstrument (outside the lock: the instrument's own references follow it) and placeInstrument, which swaps the instrument, its inserts and its macros into the caller's InstrumentFile; Panels.cpp InstrumentPanel::loadInstrument frees them after the lock. app.new030 (Linux, checkpoint 10): inside the lock 0 allocations and 0 frees (the old assignment: 3 frees), the old instrument back with the caller, the song byte for byte as the assignment left it. Applied on the owner's approval (10 Dec 2026); for the independent review; native at Test Build 3. Test Build 3 pre-build validation (CP10 independent review; 411fc73, test-only; BETA_3_1_TEST_BUILD_3.md s3): lock hold measured (profile.new030holds, Linux, old instrument mapped as on macOS / Windows; median) - assignment 0.059 ms (10 s stereo) and 0.223 ms (60 s), swap 0.002 ms at every size, the free moved after the lock; lifetime and concurrency through the real LOAD INSTRUMENT with UNDO / REDO while the slot plays (app.new030lifetime): ASan + UBSan and TSan clean, a planted stale read reported by ASan as freed at Panels.cpp after the lock. Included in Test Build 3.

## NEW-031

**Windows: the native GUI acceptance run (ui2_test) stopped before its end in Test Build 3** · priority M · OBSERVED · gate G2 · **CORRECTED**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp, run by build.yml's Windows "Native GUI checks" step (ui2_test.exe ... || true)`
- **Evidence:** Test Build 3 (run 48665048347, 411fc73, windows-2025-vs2026, MSVC 14.52.37025: the same image and compiler as Test Build 2): ui2_test.exe printed no summary, and its buffered output ends mid-line inside the ARRANGER section (skin 22, ui2_test.cpp:781). So the program stopped before writing its report, and the step's || true kept the build green. Test Build 2's Windows run: 778 / 778 PASSED. macOS this run: 821 / 821 PASSED; Linux at b93777f: 822 / 822. Not established: where it stopped (the output was buffered), or whether the cause is in the app or in the test harness. Suspects by position and by change since Test Build 2: the rest of ARRANGER, scrolling, the AUDIO dropdown (PG-020) or EQ / FX in the window (PG-021). The Windows engine tests (14 / 14, heritage, NEW-030, the table preview) and ASIO are unaffected.
- **Plan:** ui2_test's stdout is now unbuffered (checkpoint-7, after Test Build 3), so the next scheduled native build's log shows the last check reached. No separate build for it (owner's rule) unless the owner or the reviewer asks. Until then PG-020 and PG-021 are not validated on Windows, and the Windows package of Test Build 3 is flagged. | Checkpoint 11 (11 Dec 2026, TB3 independent review; BETA_3_1_CHECKPOINT_11.md s1): (1) the cut-off log ends at character 36 863 of the same text on Linux, 9 x 4096 (MSVC's stdio buffer) to one character: the stop lies in the next 4096 characters (the rest of ARRANGER skin 22, SCROLLING, or the start of THE AUDIO DROPDOWN up to its first check; PG-021's section was not reached), and the lost buffer means the process did not end by exit() or a return (crash, abort, fail-fast or external termination); cause not established. (2) Linux ASan + UBSan run of the same tests: 822 / 822, no report (after the test's own signed-overflow hash was made unsigned). (3) Run guard in ui2_test (test tool only): on Windows an abnormal end prints its exception code and stack (ui2_test.pdb), every section prints memory and GDI / USER / handle counts; compile-checked for Windows with MinGW, not yet run on Windows. (4) The step's || true and continue-on-error reviewed: a minimal workflow change (PASSED / FAILED / INCOMPLETE verdict, explicit error, results kept, a planted control, the crash's event-log record, native PG-021 shots) is proposed for approval (NEW_031_WORKFLOW_PROPOSAL.diff), not applied. All of it in the next scheduled native build; no separate build.
- **Fix:** Test Build 5 review corrections, 1093d1d (the test program's large objects on the heap; the app's Song swap off the stack); natively confirmed: Windows ui2_test ran to its summary in run 49026099317 (1103 / 1107; the 4 failures are NEW-043)

## NEW-033

**TABLE page: a negative NOTE typed over a cell that has a value lost its minus (-12 over +05 gave +12)** · priority L · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Source/ui/TablePage.cpp typeKey, NOTE column`
- **Evidence:** Reproduced: NOTE +05, type - 1 2: '-' flipped the value to -05 but did not keep the sign for the digits, '1' wrote +01, '2' made +12. Traced in the code (typeKey's '-' branch did not set negPending); the ui2_test check was added with the correction and was not run against the old code.
- **Plan:** Correction (Test Build 4): '-' over a value flips it and keeps the sign for the number typed next. ui2_test TB check: -12 over +05 is -12; -7 into an empty cell is -7.
- **Fix:** Test Build 4 (b3.1/checkpoint-7)

## NEW-034

**TABLE: note OFF does not end a table on a sample - a later E9 / 9 / P / S row starts the cut sound again** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/engine/Player.cpp ~738 (stepTable on every voice with a table), ~1153 tableRetrigger, ~1313-1326`
- **Evidence:** By reading (TB4 help work), then reproduced by render (EngineTest testTableAfterOff, Linux, 11 Dec 2026): a sample note with its TABLE on (a row a line), OFF on line 1, E90 on row 3 - rms line 0 0.2744, line 2 (after OFF) 0.0000, line 3 0.2745: the E90 row plays the note again at full level after OFF.
- **Plan:** Corrected (Test Build 4, approved in principle at the Checkpoint 12 independent review): a voice remembers it was ended on purpose - OFF, Nxx, a live key or HOLD TO PLAY let go, the table preview stopped - and from then on its table's rows still step (pitch, volume, filter, pan shape the release) but no row starts the note again: E9 / 9 / P / S retrigger and R roll do nothing; the flag clears when a new note starts a table. A note taken over by the track's next note is unaffected (a new note). Heritage renders (no tables) unchanged: heritage.baseline 152 / 152. EngineTest testTableAfterOff now asserts: OFF then E90 / ROLL / HOP silent (line 2 and lines 3-7 rms 0.0000); no OFF still retriggers (0.4575); two tracks, OFF on one, the other unchanged (0.4575 / 0.4575); a TABLE BANK table (&01) silent after OFF; with a volume envelope the released note's table still steps (row 2 sets 7 semitones); live key and preview let go silent. Offline (Player render) and live (jam / preview) paths both covered. Songs that relied on the restart sound different after OFF: help and README say so; owner confirmation at Test Build 4.
- **Fix:** Test Build 4 (b3.1/checkpoint-7)

## NEW-035

**TABLE cell help on the right shows the pattern's meaning of a command (E9Y / ECY ignore Y in a table; 9, 1, 2 act once a row there); tableAllows() accepts every E command though only E1 / 2 / 8 / 9 / A / B / C act** · priority L · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Source/ui/TablePage.cpp helpFor / tableAllows`
- **Evidence:** By reading (TB4 help work); the ? help explains the table meanings (section 7 'DIFFERENT FROM THE PATTERN').
- **Plan:** Corrected (Test Build 4): the cell help and the status line give the table meaning of E9Y / ECY / 9XX / 1XX / 2XX, and the E commands a table doesn't use say NOT USED IN A TABLE (tableAllows checks the sub-command). ui2_test TB check at three sizes.
- **Fix:** Test Build 4 (b3.1/checkpoint-7)

## NEW-036

**macOS: the autosave thread overflows its 512 KB stack - two Songs (~265 KB each with the TABLE BANK) on it; app.processor stopped with a bus error** · priority H · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/AutosaveFile.h:93 readsAsSong (Song s) -> Source/SongFile.cpp:823 readSongLimited (Song s), on the std::thread in Source/Autosave.h:95; also every Song local in Source (SongFile, Bounce, ModuleIO, PluginProcessor, PluginEditor, Panels, ChordsPage)`
- **Evidence:** TB4 native run 48865063311: macOS app.processor 'Bus error' in COEXIST-RECOVERY (Autosave tick + waitForIt), every other engine test passed; the job stopped there, so no macOS package and no native GUI run. Reproduced on Linux with a preload shim giving new threads macOS's 512 KB default: SIGSEGV in readSongLimited <- readsAsSong <- writeAutosave <- Autosave::tick's worker. Cause: the TABLE BANK (255 x 264 bytes inline) took sizeof (Song) from ~198 KB to 265,400 bytes; the autosave read-back holds one Song and readSong another (530 KB > 512 KB). Linux (8 MB) and Windows (1 MB) threads hide it. In the app, the first autosave on macOS would have crashed.
- **Plan:** Corrected (Test Build 4, after the native run): every Song local in Source is held on the heap (std::make_unique; behaviour unchanged), so no thread's stack holds a Song. app.stack512 (ProcessorTest stack-512: autosave with read-back, load, read, instrument file work with a full bank on a juce::Thread with a 512 KB stack) passes; it fails (SIGSEGV) on the code before the correction; planted control PRV_PLANT_STACK=1 (two Songs on that stack) crashes. Full deterministic ctest 22 / 22, and 22 / 22 again with every new thread given 512 KB (preload shim). Windows' files.robustness stop: the test program's own main frame (many Songs) on the 1 MB main stack - prv_file_test links with /STACK 8 MB on MSVC, as prv_engine_test (16 MB).
- **Fix:** Test Build 4 (b3.1/checkpoint-7), after run 48865063311

## NEW-037

**FX page: a plug-in's native editor did not appear when the plug-in was loaded or picked - only after leaving the FX page and coming back** · priority H · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Source/ui/MixerPage.cpp choosePlugin / refreshEffect (no updateEmbed), PaulaProcessor::reloadMixerSlot (background load completion, DEFAULTS), History undo of a plug-in; updateEmbed ran only from updateVisibility, setDetached and visibilityChanged`
- **Evidence:** Owner, 12 Dec 2026 (Test Build 4, macOS): loading or selecting an AU / VST3 on the FX page showed no editor until the page was left and entered again. Cause by reading and reproduction: the editor was put in the page only by updateEmbed, called when the page was laid out for a slot or shown; loading a plug-in (choosePlugin -> edit -> refresh -> refreshEffect), a background (AUv3) load finishing (onAsyncReady -> reloadMixerSlot), DEFAULTS and UNDO (a new processor) never called it, so nothing appeared until visibilityChanged ran on re-entry. The slot's key (still '1: EMPTY') and DETACH (not shown) had the same cause. Reproduced on Linux with the window on the screen (ui2_test TB5, in-process test plug-ins, the async one loading only in the background as an AUv3): FAIL on the unchanged code, the owner's leave-and-return PASS (evidence/tb4_editors_2026-12-12/ui2_reproduction_before_fix.txt). No earlier test put the window on the desktop or hosted a plug-in, so none could see it.
- **Plan:** Corrected (12 Dec 2026, owner-authorised brief): the shared editor host (Source/ui/PluginEditorArea, PluginHost::Presenter). The processor tells the host whenever plug-in instances are made, replaced or removed (updateMixerEffects, replaceSong, exchangeSong - after the old ones have gone) and the area looks again; the area also follows its own on-screen state through any parent (a ComponentMovementWatcher) - no polling, no delays, no repainting. The slot keys and DETACH follow every load. Editors keep their own shape (own size if it fits; resized in proportion by a resizable plug-in; one too big for the page that can't be resized opens in its own window when just loaded, else the page says so and DETACH opens it - never cropped or transform-scaled). ui2_test TB5 7 / 7 and TB6 36 / 36 on Linux; real AU / VST3 checks (TB7) natively at the next scheduled build. Owner confirmation required.
- **Fix:** TB4 owner feedback (b3.1/checkpoint-7), 97deb8b; native validation pending

## NEW-038

**FX page: after DETACH the plug-in's editor disappeared and did not come back** · priority H · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Source/PluginHost.cpp Window (placement, z-order, closeButtonPressed -> callAsync closeEditor (*plugin pointer)), MixerPage::setDetached / detachedSlots`
- **Evidence:** Owner, 12 Dec 2026 (Test Build 4, macOS): pressing DETACH made the editor disappear and it did not reappear. Found by reading and reproduction: (1) closing the floating window left the slot marked detached with the editor nowhere - no window, nothing in the page, and leaving / re-entering did not bring it back (only ATTACH did); (2) the window's close was posted with the plug-in's address and handled later by closeEditor (plug-in), which also deleted any editor of that plug-in embedded since - an ATTACH just after a close lost its new editor (and the address could belong to a new plug-in); (3) the window was centred on the main screen with no relation to the app's window and nothing kept it in front of it (on a second display, or behind the app, it is out of sight). (1) and (2) reproduced on Linux (ui2_test TB5: FAIL on the unchanged code); (3) is macOS / display-dependent and is checked natively (TB7: the window's level, order, space and occlusion as the window server reports them). Which of these the owner saw is not established from Linux.
- **Plan:** Corrected (12 Dec 2026): one window class for every plug-in window: placed over the app's window, kept in front of it (the Mac: a child window of the app's window - always in front of it, on its space, full screen included; Windows: owned by the app's window); a window's close is found by the window itself (SafePointer; a stale one is counted and dropped); closing the window puts the editor back in the page; a detached plug-in that is replaced gets its window again; editor presentation never makes, resets or changes the processor (ten DETACH / ATTACH cycles: the same processor, its state and parameters, audio processed throughout). ui2_test TB6 (DETACH / ATTACH, close / reopen, late close, replace / remove while detached, a song loaded while detached, shutdown); TB7 natively. Owner confirmation required.
- **Fix:** TB4 owner feedback (b3.1/checkpoint-7), 97deb8b; native validation pending

## NEW-039

**The Mac: an AUv3 plug-in instrument couldn't be loaded - instruments were created synchronously only, and JUCE refuses an AUv3 there (effects had a background path)** · priority M · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Source/PluginHost.cpp createSynth (formats.createPluginInstance on the message thread); JUCE AudioUnitPluginFormat::requiresUnblockedMessageThreadDuringCreation (true for AUv3)`
- **Evidence:** By reading (Checkpoint 13): PluginHost::create (effects) fell back to createPluginInstanceAsync and reloaded the slot when it finished; createSynth had no such path, so an AUv3 instrument failed with JUCE's 'This plug-in cannot be instantiated synchronously' (the instrument page said COULDN'T LOAD). Reproduced on Linux with an in-process test instrument that loads only in the background, as an AUv3 (ui2_test TB8). Whether the Mac's scan lists AUv3 instruments was not checked.
- **Plan:** Corrected (Checkpoint 13 review asked for it, reusing the effects' path; no architecture change): PluginHost::instanceFor is the one background-load path for effects (id = the slot) and instruments (id = 2^20 + the instrument): made now if it can be, else started in the background with a generation number; when it finishes the instrument is reloaded (onAsyncSynthReady -> reloadInstrumentPlugin -> the synth rack's own invalidate / plan) and takes it, its settings from the song as before (processor ownership, MIDI routing, knob mappings unchanged). A completion nobody takes any more (replaced, emptied, another song) is let go at once and counted stale - for effects too, which kept such a plug-in until the host went; a failure is shown and not retried; renders' own copies never load in the background; shutdown drops pending loads (the host's alive flag). ui2_test TB8 7 / 7 on Linux (load, settings and knob mapping, notes, replacement, cancellation, failure, another song, shutdown). Native: an AUv3 instrument on the owner's Mac.
- **Fix:** Checkpoint 14 (b3.1/checkpoint-7), 16bcf47; native validation pending

## NEW-040

**Instrument page: a plug-in instrument just loaded whose editor is too big for the page is not opened in its own window (the page says it is too big; the FX page opens the window)** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/PluginEditorArea.cpp instancesChanged (freshFx only when place == seenPlace) / refresh (seenPlace kept only while currentPlace >= 0); Source/ui/SynthPage.cpp currentPlace = editorPage() ? instrument : -1`
- **Evidence:** Test Build 5 native run 48991934233 (macOS, 1440 x 940): ui2_test TB7 'AU DLSMusicDevice (INSTRUMENT): loaded - its native editor in the page at once: too big for the page, in its own window' FAILED - too big, and no window. By reading: the instrument page has an editor place only once the instrument holds a hosted plug-in (SynthPage::editorPage), so before the load refresh() never recorded the place (seenPlace) and instancesChanged() did not mark the new plug-in as just loaded (freshFx); refresh() then took the 'not just loaded' branch (leaveTooBig: the page says it is too big, DETACH opens the window). The FX page has its place while a slot is empty, so a too-big effect opens in its window (AUDelay's load check passed). Not reproduced on Linux (the VST3 test instrument fits the page). Display only: the processor and sound are not affected.
- **Plan:** Test Build 5 review (12 Dec, option B): instrument and FX plug-ins follow one shared rule - in the page if it fits, else the page's expanded view by itself (EXPAND lights), else its own visible window with the page saying why. Corrected in PluginEditorArea (no 'just loaded' bookkeeping any more: the cause is gone); ui2_test TB9 reproduces the native case on Linux (a 760 x 440 test instrument loaded into a sample instrument: expanded by itself, at its own size) and TB7 checks the real AU / VST3 instruments natively. Owner confirmation.
- **Fix:** Test Build 5 review corrections (b3.1/checkpoint-7), 1093d1d; native validation (the replacement run) and owner confirmation pending

## NEW-041

**ATTACH on a plug-in editor too big for the page: the window closes and the page says it is too big - ui2_test TB7 expected it to stay in its window; which is intended is undecided** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/PluginEditorArea.cpp setDetached (off: clearTooBig, tried in the page again) -> refresh -> leaveTooBig; componentMovedOrResized -> postTooBig (true) -> moveTooBigToWindow; tools/gui_audit/ui2_test.cpp TB7 (the ATTACH check, big case)`
- **Evidence:** Test Build 5 native run 48991934233 (macOS): TB7 'AU AUDelay: ATTACH - back in the page: (too big: in its window again)' and the same for DLSMusicDevice FAILED: after ATTACH there was no plug-in window. Apple's AUDelay is too big for the FX page at 1440 x 940 (it opened in its window at load: passed; DETACH passed). By reading: ATTACH clears the too-big state and tries the page again; still too big and not just loaded, the page says so and no window is opened unasked (as when its window is closed by hand); TB7's expectation (window again) was written for the other path - an editor that reports its size late grows past the page and is moved to its window - so the same ATTACH can end either way depending on when the plug-in reports its size. The per-check detail is in the native-gui-macos artifact (not downloaded: the environment refuses downloads). Never run on Linux (the VST3 test plug-ins fit).
- **Plan:** Decided (Test Build 5 review, 12 Dec): ATTACH embeds if it fits, tries the expanded view, else keeps the visible floating window and the page says why; never out of reach; late sizes handled by the same rule; aspect and native rendering kept; the processor never made again or reset; AU, AUv3 and VST3 alike. Corrected in PluginEditorArea (ATTACH decides from the editor's size in its window before closing it; the page made smaller moves an editor that no longer fits to its window); ui2_test TB6 / TB7 / TB9 enforce it (none weakened). Owner confirmation.
- **Fix:** Test Build 5 review corrections (b3.1/checkpoint-7), 1093d1d; native validation (the replacement run) and owner confirmation pending

## NEW-042

**ui2_test: 'COPY a bank table, PASTE into instrument 03: rows in, its ON kept' failed once natively on macOS at 2560 x 1440 (passed at the other sizes and in Test Build 4)** · priority L · UNVERIFIED · gate G2 · **CORRECTED**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp (TB, TABLE BANK: copyBtn.triggerClick / pasteBtn.triggerClick, pump (1) each); Source/ui/TablePage.cpp copy / paste (unchanged since Test Build 4)`
- **Evidence:** Test Build 5 native run 48991934233 (macOS): FAIL at POLAR 2560 x 1440 only; the same check passed at the other sizes in this run and at every size in Test Build 4's run 48912515205 (1030 / 1030). TablePage, its COPY / PASTE and the engine are unchanged since Test Build 4 (git diff 95bb0d1 1931edb). Cause not established: the check's detail is in the native-gui-macos artifact (not downloaded). Noted, not concluded: the check presses COPY and PASTE with Button::triggerClick, which JUCE delivers asynchronously, and waits 1 ms after each.
- **Plan:** Investigated (Test Build 5 review): the FAIL line is the check's whole record (no values printed); the artifact was not retrieved (downloads refused here). By reading JUCE 8.0.4 (juce_MessageManager_mac.mm): runDispatchLoopUntil (1) can return having run nothing, so the posted COPY / PASTE clicks (Button::triggerClick) could be checked before they happened; the app code is unchanged since Test Build 4. Classified as asynchronous test timing. Corrected in the test: settle() waits deterministically for the clicks (a marker message after them), the assertion unchanged and now also requiring both clicks handled. Native confirmation in the replacement run; owner checklist row (TABLE BANK COPY / PASTE).
- **Fix:** Test Build 5 review corrections (b3.1/checkpoint-7), 1093d1d (test only); native confirmation pending

## NEW-043

**Windows: four ui2_test checks fail natively - TB5 NEW-037 (an FX plug-in's editor in the page at once; and after leaving and coming back), TB5 NEW-038 (DETACH: the window on the screen), TB7 VST3 ATTACH (the app's window has the keyboard again)** · priority M · OBSERVED · gate G2 · **OPEN**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp editorReproduction (TB5) and nativeEditors (TB7, the keyboard after ATTACH); Source/ui/PluginEditorArea.cpp, Source/PluginHost.cpp (the plug-in window, focus) on Windows`
- **Evidence:** Test Build 5 replacement run 49026099317 (windows-2025, MSVC; 12 Dec): ui2_test 1103 / 1107 with its summary - the first Windows run to reach these sections (Test Builds 3-5 stopped earlier: NEW-031). FAIL lines: 'NEW-037: a plug-in loaded on the FX page - its editor in the page at once, no leaving and coming back', 'NEW-037: (the owner's way round it: leave the page and come back - the editor is there)', 'NEW-038: DETACH - the editor in a window of its own, on the screen', 'VST3 PRV Test FX: ATTACH - the app's window has the keyboard again'. The same checks pass on macOS (1117 / 1117, same run) and Linux (1107 / 1107). In the same section a background-loading plug-in's editor (waited 40 ms) passed. Cause not established: the per-check detail is in the native-gui-windows artifact (not downloaded: refused here). Noted, not concluded: the failing TB5 checks wait 3-5 ms (pump) where Windows' millisecond clock is coarse (the class of NEW-042); the keyboard check may meet Windows' rules on which process may take the foreground.
- **Plan:** Read the native-gui-windows artifact's ui2_test.txt (the owner can download it); then reproduce, classify (test timing or a Windows defect) and correct; no change without evidence. Windows withheld until every Windows gate passes (ASIO included). No separate build for it.

## NEW-044

**TABLE: any command can be typed into a table row and is saved, but 27 of the registry's commands do nothing there (applyTableRow's default) - executing them in Test Build 6 would change how existing saved tables that contain them sound** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/TablePage.cpp typeKey (commandFromChar: any command) and tableMeaning ("NOT USED IN A TABLE"); Source/engine/Player.cpp applyTableRow::run (whitelist, default: return)`
- **Evidence:** Test Build 6 Phase 1, by reading: the TABLE editor accepts every command character; the player runs only the A set (BETA_3_1_TB6_PHASE1_SPECIFICATIONS.md s1) and returns on the rest, so a table holding e.g. 4xy or Axy plays today as if the column were empty. TASK.md WP3: previously saved songs and tables must keep sounding as intended; no silent reinterpretation.
- **Plan:** Owner decision D1 (Phase 1 s9): recommended - a song keeps today's TABLE behaviour unless it opts in; songs whose tables hold none of the newly executed commands opt in on load (they cannot change); the others open with them inert and offer USE NEW TABLE COMMANDS (undoable); the opt-in is gated v41 data. No class B / C command executes in a table before the decision. D1 / D2 approved at the TB6 Checkpoint 1 review (13 Dec) and implemented as recommended.
- **Fix:** d48253f: Song::tableCommands2 (NEW TABLE COMMANDS; auto-on only for songs holding none of the new commands), gated v41, the TABLE page switch (undoable); engine test (off: 32 / 32 inert commands and 10 / 10 new ones unchanged; on: old commands bit-identical), COMPAT-005; Linux only, owner confirmation pending

## NEW-045

**Built-in FX: FILTER, DRIVE, COMPRESSOR, DELAY, REVERB and CHORUS read their parameters once a block with no smoothing - automation and modulation of them step at the block rate (zipper risk); smoothing them changes existing songs that move these parameters** · priority M · CONFIRMED-MEASURE · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Effects.cpp FilterFx / DriveFx / CompressorFx / DelayFx / ReverbFx / ChorusFx::process (coefficients from params once a call); the studio effects use FxKit Smooth`
- **Evidence:** Test Build 6 Phase 1, by reading: none of the six classic effects uses FxKit's Smooth; the 19 studio effects do. ModEngine and the automation lanes already move these parameters once a mixer block. Not measured yet (DSP-Lab / Phase 5: step size and audibility at 44.1-192 kHz and the app's block sizes).
- **Plan:** Owner decision D3 (Phase 1 s9): recommended - per-sample smoothing of moving parameters, static settings bit-identical (null test plus the 152 heritage renders); alternative - smoothing only when a Test Build 6 modulator drives the parameter. No change before the decision.
- **Fix:** Test Build 6, D3 (approved with restrictions): the song's SMOOTH FX MOVES switch (on for new songs; off for a song from before that moves such a control; v41 bit 3). FILTER (TB6 Checkpoint 5), DELAY (Checkpoint 6) and DRIVE (Checkpoint 7) glide their moved controls across the block (each its own rule; DELAY's TIME glide and DRIVE's BITS / RATE stepping kept); legacy renders bit-identical (hashes written before each change); block steps' high-frequency energy 0.046 x (FILTER), ~0 (DELAY MIX), 0.042 x (DRIVE). Checkpoint 8: COMPRESSOR (THRESH, RATIO, MAKEUP, MIX), REVERB (SIZE, DAMP, WIDTH, MIX) and CHORUS (DEPTH, DELAY, FEEDBACK, MIX) glide too (block steps 0.000-0.001 x), and the studio reverbs, modulation effects and FREQ SHIFTER follow moves in 1 ms ramps with their decays, dampings and cuts gliding (reverb sizes and pre-delays, FREEZE, THRU-ZERO, SPRINGS, STAGES and modes kept); legacy renders 67 / 67 bit-identical. Linux only; DSP-Lab and native not yet; owner confirmation pending.

## NEW-046

**DRIVE: RATE holds every Nth sample (N from the knob), so the same setting crushes less at 96 / 192 kHz than at 44.1 / 48 kHz** · priority L · CONFIRMED-MEASURE · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Effects.cpp DriveFx::process (every = 1 + 31 x RATE, in samples)`
- **Evidence:** Test Build 6 Phase 1, by reading: the hold length is a sample count, not a time or a target rate; a song moved between sample rates sounds different. Possibly intended (a sampler-style hold); not the protected 8-bit / Amiga / Akai engines.
- **Plan:** Measure in Phase 5 (DSP-Lab coordination); report only - no change without the owner (Heritage DSP Protection spirit: vintage character is not 'fixed' silently). Relevant to WP7.4 crusher modulation ranges.
- **Fix:** Measured (Test Build 6 Checkpoint 7, Linux, counted from DRIVE's output): the held rate is the host's rate / (1 + round (31 x RATE)) - at RATE 1.0, 1,379 Hz at 44.1 kHz, 1,500 at 48, 3,000 at 96, 6,000 at 192 (4.35 x less crush at 192 than at 44.1). Not corrected (review s7): a rate-independent RATE would change saved DRIVEs played at another rate - an owner / review decision (a gated per-song option would be the compatible way). DSP-Lab reconciliation pending.

## NEW-047

**Switching from another full-width page (TABLE, HELP, CHORDS ...) to the MIXER did not lay the mixer out: opened that way first, it showed nothing (0 x 0); later it kept the size it had last time** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/PluginEditor.cpp PaulaEditor::setView (layoutChange only between narrow and wide views) and resized() (mixer.setBounds only while the view is MIXER)`
- **Evidence:** Test Build 6 (13 Dec 2026), found by ui2_test TB16 (the FX preset browser opened after the TABLE page): the mixer's bounds were 0 x 0. By reading: both views are 'wide', so no relayout ran, and resized() sets the mixer's bounds only while it is the view (it may be inset, PG-021).
- **Plan:** Relayout whenever the MIXER becomes or stops being the view (one condition in setView); no other change.
- **Fix:** Test Build 6 Checkpoint 8: setView lays out again when the MIXER becomes or stops being the view. Linux ui2_test TB16 passes without its own relayout; native and owner confirmation pending.

## NEW-048

**NEW TABLE COMMANDS: a row after one with a lane command (0 / 3 / 4 / 5 / 6 / 7 / A / G) played that command's value as an arpeggio - e.g. G06 then empty rows jumped +6 semitones every third tick** · priority H · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Source/engine/Player.cpp Player::tableRowContent (cleared tblLaneCmd but not tblLaneParam; tableLaneStep reads command 0 with a value as the 0xy arpeggio)`
- **Evidence:** Test Build 6 (13 Dec 2026), found by the WP12 deterministic TABLE coverage (EngineTest: a G chain, then empty rows: +6 semitones on every third tick). Only with NEW TABLE COMMANDS on (Test Build 6, unreleased v41); songs with the switch off never run this code.
- **Plan:** Clear the lane's values with its commands (two places in tableRowContent).
- **Fix:** Test Build 6 Checkpoint 8: tableRowContent clears tblLaneParam with tblLaneCmd (and on a K skip). EngineTest WP12 checks the pitch stays steady after a G row. The WP2 check '748 tremolo heard' had passed only through this defect (748 reaches a tremolo's lower half - the half heard at full level, as the pattern's 7xy - only in the next row, where the left-over 0x48 played as an arpeggio); the case is now 7C8, heard within its row (CHECKPOINT_8 s5). Legacy (switch off) untouched - the 152 heritage renders and the legacy traces unchanged. Owner confirmation pending.

## NEW-049

**ui2_test 'WORKBENCH: painting never holds the audio lock past 1 ms' failed once at 4.043 ms (Linux, both cores compiling)** · priority L · OBSERVED · gate G3 · **OPEN**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp audioThread (Diagnostics maxLockMs: the audio thread's longest wait for the song lock while the window paints)`
- **Evidence:** TB6 Checkpoint 3 (13 Dec 2026): 1150 / 1151 in one run while the before-shots' build compiled on both cores; passed on the idle machine (the output was overwritten by the rerun). WP15: ui2_test now prints the paint run's holds past 0.5 ms (file:line); 10 runs under a two-core compile: longest wait 0.000 ms, no hold past 0.5 ms, longest audio block 16.3 ms (the audio thread itself preempted) - not reproduced (evidence/tb6_candidate/workbench_under_load.txt). Consistent with PR-AUD-018 (waits under saturation are holder / waiter preemption).
- **Plan:** Keep the check and its threshold; if it recurs (locally or natively) the printed holds say which site held the lock. No change without evidence. Recurred once in the candidate's ASan + UBSan ui2_test run (3.741 ms, engine.all's ASan run on the other core): 1 wait, no hold past 0.5 ms - the waiting audio thread's own scheduling (the SpinLock yields), not a long hold.

## NEW-050

**ui2_test TB7 'DETACH with the app's window moved - its window opens over the app's window' failed once (Linux / Xvfb, window at 65, 84)** · priority L · OBSERVED · gate G3 · **OPEN**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp nativeEditors (the window manager places the plug-in window)`
- **Evidence:** TB6 WP15 (13 Dec 2026): 1348 / 1349 in a full run started seconds after the window manager (openbox) on Xvfb; the plug-in window opened at the top left (centre 65, 84) instead of over the app's window (325, 160, 1440 x 940). The section alone passed 3 / 3 and the next full run 1349 / 1349 (evidence/tb6_candidate/ui2_test_linux_run1_failed.txt). Not seen on macOS or Windows runners so far. Recurred once in the Production Workflow CP17 full run (22 Dec 2026, Linux / Xvfb, again at 65, 84; 3 isolated runs and the next full run passed - PRODUCTION_WORKFLOW_CHECKPOINT_17.md s5); not in the CP18 full run (1858 / 1858, evidence/pw_2026-12-22/cp18/) nor the CP19 one (1863 / 1863, evidence/pw_2026-12-22/cp19/). PW.8 (26 Dec 2026): once in two full runs, again at 65, 84; the section repeated in turn, PW.7 failed 1 of 8 and PW.8 0 of 8 (evidence/pw8_2026-12-26/). CAUSE (PW.8 review R02, 27 Dec 2026): not test timing - a window left at 1, 20 stayed there 5 s, for JUCE and for the X server. The app asks for the right place every time; on X11 the window is made at the starting size JUCE gives it, 128 x 128 at the corner (centre 65, 84), and under load the late word about that one is taken for a move and sent back. The window is now made once it has its editor and place (Linux only; Mac and Windows as they were): under six busy loops on 2 cores 53 of 720 wrong before, 2 of 720 after (right size, wrong corner: the reparent message in juce_XWindowSystem_linux.cpp handleGravityNotify, not patched). Never seen on macOS; not the owner's minimise / black screen report. New check pw8rWindow (evidence/pw8_review_2026-12-27/). Threshold and test unchanged (CP17 review s11; CP18 review s11: kept open). 27 Dec 2026, a relative: under the Mac display's rules on Linux, PW6-A8 failed in one full run and 1 of 10 repeats - the reopened window reported 1, 20 screen pixels away, X's own frame, read as 2, 40 at half scale. The check now names what is wrong and compares in screen pixels on Linux only (16 of 16 after); its limits on the Mac are unchanged.
- **Plan:** Watch the native runs; if it recurs, record where the window was asked to go and where the window manager put it. No change without evidence.

## NEW-051

**ui2_test (Debug, ASan + UBSan build): JUCE asserts twice that an AsyncUpdater was deleted off the message thread with an update pending, right after the TB7 VST3 section** · priority L · OBSERVED · gate G3 · **OPEN**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp nativeEditors (the VST3 test plug-ins PRV Test FX / SYNTH unloading); JUCE juce_AsyncUpdater.cpp:67; Source/PluginHost.cpp (where plug-ins are released)`
- **Evidence:** TB6 candidate (14 Dec 2026): 2 x 'JUCE Assertion failure in juce_AsyncUpdater.cpp:67' between the end of nativeEditors and the next section, in the only Debug-build GUI run (Release builds compile the assertion out). No sanitizer report; every check passed (evidence/tb6_candidate/ui2_test_asan.txt). Which object and which thread are not yet known; not Test Build 6 code (the VST3 hosting is Test Build 5 / TB7).
- **Plan:** Find the object and thread (a breakpoint on the assertion in the Debug build, the nativeEditors section alone); then decide with evidence whether a plug-in or editor is released off the message thread. No change before that. 14 Dec: not reproduced - the nativeEditors section alone (ASan, 11 / 11) and a whole ASan + UBSan ui2_test under gdb with a breakpoint on that assertion (1349 / 1349, 0 sanitizer reports, the assertion never hit; evidence/tb6_candidate/ui2_test_asan_run3_idle_gdb.txt): intermittent - most likely an object with a pending update released by a background thread at a moment that depends on timing.

## NEW-052

**The WP7 legacy-render proof (bit-exact hashes of the effects before WP7) fails natively on macOS: 65 of 67 hashes differ - the hashes were written on Linux x86-64 by GCC** · priority M · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Tests/EngineTest.cpp testFxLegacyTrace, Tests/data/fx_legacy_hashes.txt`
- **Evidence:** Test Build 6 packaging run 49187500847 (14 Dec 2026), macOS engine.all: 'FAIL <case>: not as before' for 65 of 67 cases, '2 / 67 renders identical ... standing still with enhanced on: 2 / 22'; every other engine check passed (16 / 17 suites; profile 13 / 13). A bit-exact hash of floating-point output is specific to the compiler and CPU that wrote it (Apple clang, arm64 / x86-64 universal, FMA contraction and libm differ from Linux GCC); there is no pre-WP7 native render to compare against. The packaging steps were skipped (no Mac DMG).
- **Plan:** Judge the hashes only where they were written (Linux x86-64, GCC) - elsewhere NOT JUDGED, never a pass - and run on every platform what can be proved there: standing still, SMOOTH FX MOVES on and off bit-identical. The legacy proof stays the Linux run's (67 / 67). A replacement packaging run.
- **Fix:** Test Build 6 (14 Dec 2026): testFxLegacyTrace judges the hashes on Linux x86-64 / GCC only (67 / 67 there), says NOT JUDGED elsewhere, and checks on every platform that standing still SMOOTH FX MOVES on and off are bit-identical (22 / 22 on Linux, and on a clang build of the test). Native confirmation at the replacement run.

## NEW-053

**Windows builds have had no ASIO since Test Build 4: none of the workflow's three Steinberg downloads yields a usable SDK, and the SDK is neither pinned nor verified** · priority H · CONFIRMED · gate G1 · **OPEN**

- **Location (verified):** `.github/workflows/build.yml (Get the ASIO SDK, Configure); CMakeLists.txt (PRV_ASIO_SDK)`
- **Evidence:** Test Build 6 run 49193381669 (14 Dec 2026), Windows: the step ended in about 1.7 s with only '::warning::No ASIO SDK - this build has no ASIO' and CMake's 'ASIO: off (no PRV_ASIO_SDK)' - no per-URL warning, so none of https://www.steinberg.net/asiosdk, ASIO-SDK_2.3.4_2025-10-15.zip and asiosdk_2.3.3_2019-06-14.zip downloaded as a zip (curl -fsS prints nothing; the cause is not in the log). The same since Test Build 4 (BETA_3_1_TEST_BUILD_4.md: 'Steinberg's downloads failed'); Test Build 3 built with 2.3.4. Steinberg's 'latest' SDK declares its interface with ASIOInt32 (10 Dec), which JUCE 8.0.4 does not compile; 2.3.4's declares long (as JUCE's own bundled copy since JUCE 8.0.11). Licence (2.3.4's LICENSE.txt): the proprietary Steinberg ASIO License or GPLv3; this app is closed source (private repository, no licence), so the proprietary agreement applies: the SDK is not redistributed without Steinberg's written agreement, and Steinberg's countersigned agreement is needed before software using it is published.
- **Plan:** Pin 2.3.4 in the build (CMake: asio.h / asiosys.h by text SHA-256, iasiodrv.h by its interface; PRV_REQUIRE_ASIO stops a distribution build without ASIO) - done in the Windows candidate (WINDOWS_CANDIDATE.md s4). The workflow change (a pinned source, the download's status and SHA-256 printed and checked, a build without ASIO still tested but its package named NO-ASIO and a push run red at an ASIO distribution gate, ASIO in the native GUI tests' build) for the owner's approval: proposals/WINDOWS_CANDIDATE_build_yml.patch. Owner: the licence agreement, and where the build gets the SDK (his own Steinberg download added to this private repository, or the download kept). No JUCE upgrade. Windows not distributed without ASIO.

## NEW-054

**Windows: ui2_test's TB5 s6.7 check and the five after it failed - the plug-in window's close is posted as a message, and the test waited a fixed 4 ms for it** · priority M · CONFIRMED · gate G3 · **OPEN**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp (editorReproduction s6.7, s6.20)`
- **Evidence:** Run 49276934790 (Windows): FAIL s6.7 ('its window closed with its close button - the editor back in the page, the key DETACH again'), then '... and DETACH opens its window again', s6.20, s6.8, the detached-window-stays check and s6.10 - each needs the state s6.7 should have left. Passed on Windows in run 49193381669 and on Linux. PluginWindow::closeButtonPressed posts the close (callAsync); the test then ran pump (4) - a fixed wait, which the NEW-042 rule excludes. Classified from the code and the log's FAIL lines; the full ui2_test.txt (native-gui-windows artifact) not yet read.
- **Plan:** ui2_test waits for the posted close with settle() (s6.7, s6.20): ab71554. Linux 1351 / 1351. Native confirmation at the next authorised Windows run; if it still fails, the artifact's state classifies it.
- **Fix:** ab71554

## NEW-056

**The pattern's playing line, the arranger and the meters follow the line being scheduled, not the line being heard: with plug-in latency (a master insert such as FASTERMASTER, 78.3 ms) the display runs ahead of the sound; the same latency sits between a key and its sound** · priority H · CONFIRMED-MEASURE · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.h (uiLine / uiSeqPos / uiBlock); Source/engine/Mixer.h (PDC: trackAlign, totalLatency); the GUI's playing-position readers`
- **Evidence:** Owner PDF item 55 and image p18 (FASTERMASTER 78.3 ms, compensated). Source: Player publishes uiLine when the audio thread schedules the line; nothing subtracts the compensated latency (Mixer::totalLatency, the master's inserts included) or the device's output latency. To be measured: the offset between the scheduled line and its audible onset with a known-latency master insert, and the key-to-sound path (PRODUCTION_WORKFLOW_CHECKPOINT_2.md).
- **Plan:** Measure first (deterministic engine-level test, then native device latency in the next scheduled build); then the reviewed VDC design (timestamped positions, STUDIO / PERFORMANCE / DIAGNOSTIC, manual offset; D16) - no engine change before the review.

## NEW-055

**POLAR: the MORPH FILTER's LFO SHAPE selector stayed on the instrument's EQ page after its FX page - drawn over the EQ graph until another effect's page was opened** · priority M · CONFIRMED · gate G3 · **OPEN**

- **Location (verified):** `Source/ui/MixerPage.cpp (MixerPage::updateVisibility; refreshEffect)`
- **Evidence:** Owner PDF item 2 and image p02_02 (docs/design/production-workflow/PW04_fx_eq_workflow/original/): the LFO SHAPE selector over instrument 31's EQ graph. Regression from Mac feedback MF-001 (2ef95d2): the selector is shown and hidden only in refreshEffect(); the page switch (updateVisibility) hides the effect's dials, toggles and modulation section but not the selector, so after a MORPH FILTER's FX page it stayed on the EQ page; opening another effect's page ran refreshEffect() and hid it - the owner's 'it goes if you select another fx'. Reproduced on Linux with gui_audit GA_PW (the owner's sequence) on 495575e.
- **Plan:** updateVisibility hides the selector with the other effect controls; refreshEffect shows it again on a MORPH FILTER's FX page. No DSP change. ui2_test PW section: the owner's exact sequence (FX page, MORPH FILTER, EQ page: no selector; back on the FX page: the selector again) at 1024 x 700 and 1440 x 940. Before / after: docs/design/production-workflow/PW04_fx_eq_workflow/poc/.

## NEW-057

**Routing and latency changed while playing: compensation lines switched their delay or destination at once - audio already in flight could be duplicated, played stale into another destination, dropped, or clicked; an effect inserted, removed or replaced, or taken out by PERFORMANCE, switched at once; a latent effect's BYPASS line held stale audio** · priority H · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/DelayLine.h (XLine); Source/engine/Mixer.cpp (process: handovers, orderForHandovers, carries; runInserts / finishFade: slot fades; apply / collectFaded); Source/engine/Player.cpp (mixActive)`
- **Evidence:** CP11 independent review, correction A (21 Dec 2026). Reproduced with PRV_ONLY=transitions before the correction (the hard switch, kept as the planted control): steps of 0.21 - 0.90 on a 0.25 tone in 8 of 11 cases, impulses duplicated / stale / missing.
- **Plan:** XLine: latency changes pause / skip with 256-sample raised-cosine crossfades; routing changes hand over where the audio in flight has passed (old way before, new way after); slot fades for insert / remove / replace / PERFORMANCE (effects freed off the audio thread); BYPASS lines and latent effects kept current; reversed nested groups' handovers put off until the old delivery ends. Defined in MIXER_TRANSITIONS.md. Tests: transitions (392 impulse runs + tones, planted controls), routepdc, inserts8, routinglegacy hash unchanged.

## NEW-058

**The shared meters' history scan ended at a newer chunk's delay: after the latency fell or a route handed over, older chunks heard later were missed - the meter went dark while their sound was heard** · priority M · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp (Player::stampMeters, Player::meterSpan); Source/engine/Player.h (MeterStamp::reach, meterCut)`
- **Evidence:** CP11 independent review, correction B (21 Dec 2026). PRV_ONLY=meterhistory with the old scan as the planted control: 15 screen frames heard but dark; 139 of 2,240 random spans differ from a full read with delays rising and falling.
- **Plan:** Each stamp carries the running latest time anything of it or any older chunk is heard; the scan ends only past that. A mixer reset cuts the history. Defined tolerances during transitions in MIXER_TRANSITIONS.md section 5.

## NEW-059

**The Player skipped the mixer as soon as the settings alone no longer needed it: routing switched off, or a latent effect removed, cut the audio still on its way and a group's or return's ringing tail** · priority M · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp (mixActive); Source/engine/Mixer.cpp (MixerEngine::holdsAudio)`
- **Evidence:** Found while testing correction B (21 Dec 2026): a track moved out of a 3000-sample latent group as its note stopped - the 3000 samples on their way were not heard (output fell to the hardware model's residue at once).
- **Plan:** The mixer keeps running while it holds audio: routed audio in flight, a transition, a slot's fade, a group's or return's tail above -120 dB. Legacy songs that never use the mixer are unchanged (it holds nothing).

## NEW-060

**Rapid routing and latency changes could exhaust the transition capacity: a compensation line with all its taps busy dropped the oldest (stale, doubled or cut audio), changes closer than a crossfade doubled audio, and an effect slot changed while still fading lost its fade** · priority H · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/DelayLine.h (XLine::set / tryPending / read: kTaps, waiting change, edge-difference gains, xEdgeTable); Source/engine/Mixer.cpp (apply, takePerformanceSkips, runInserts waiting slot, slotCounts, publishTransitionStats); Source/PluginProcessor.cpp (collectFadedEffects); Source/ui/TimingPanel.h (TRANSITIONS)`
- **Evidence:** CP12 independent review, additional validation A (21 Dec 2026). PRV_ONLY=transitionstress with the old rules as planted controls (drop the oldest tap, cut a fade): caught in all four cases that reach capacity (S7 lines: 3 impulse runs wrong, a 0.156 step; S8 slots 0.058; S5 PERFORMANCE 0.035; S6 everything 0.417). A burst every 64 samples (S2) doubled audio with the product-of-edges gains.
- **Plan:** A change finding every tap busy waits, deterministically (merged with later ones: the latest delay and destination, the earliest handover point), and is made when a tap finishes; a slot still fading, or with no fade free, waits playing on as it was (its latency still counted) and is made at the next sync; PERFORMANCE at a block's start, a slot at a time. Gains as the difference of two edges (partition of unity however close). 8 taps, 16 slot fades, tables built at program start; counted on the DIAGNOSTIC page (TRANSITIONS). MIXER_TRANSITIONS.md s1 / s2 / s6.

## NEW-061

**Linked modulators depended on how the audio was split into blocks: a note or automation arriving inside a block was seen by a step that began before it, the routes applied the step computed ahead (up to 31 samples early), and a block that computed no step lost the links' offsets** · priority M · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Modulation.cpp / .h (ModEngine::run: grid steps, stepAt, notePos, noteAt / gateAt / paramAt, ppqNow, outPrev / linkPrev interpolation); Source/engine/Player.cpp (renderChunk: notePos)`
- **Evidence:** CP12 independent review, additional validation B (21 Dec 2026). PRV_ONLY=modbuffers: before the correction 3 of 18 partitions matched (the offsets cleared by a block with no step), then a note inside a block moved an envelope by a step (0.027 at the output); planted controls for each corrected rule caught (notes seen by the block's step 0.041, the step ahead applied as it is 0.052, once a block 0.50).
- **Plan:** Steps on a fixed 32-sample grid of the engine's sample count; notes, KEY / VELOCITY, gates and automation stamped with where in the block they came and seen from the first step starting at or after them; synced sources read the song position at the step's end; routes applied at the block's last sample between the two steps either side. Unlinked songs: once a block exactly as before (legacy trace 24,600 / 24,600 identical). Tolerances defined in MIXER_TRANSITIONS.md s7.

## NEW-062

**Automation lanes are read one tick ahead of the playing row and hold at the line's end through the last tick of each line** · priority L · CONFIRMED · gate G3 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp (Player::applyEnvelopes: rowLine + (rowTicks + frac) / speed, clamped below 1; doTick counts the tick before the samples play; playPos() uses rowTicks - tickRemain / spt)`
- **Evidence:** Found while measuring the automation tolerance for NEW-061 (21 Dec 2026, PRV_ONLY=modbuffers): a lane falling 0.7 over 48 lines read 0.0024 (one tick's worth) ahead of the row, and at chunk starts inside a line's last tick it held at the line's end (readings jumping by up to a tick between chunks). The display's position (playPos) is right.
- **Plan:** Not changed: correcting it would move every automated song's lanes by up to a tick, so it waits for the owner's decision (opt-in per song, as any change that could alter how a saved song sounds). The NEW-061 tolerance allows for it (a chunk plus a tick).

## NEW-105

**A note that GROOVE or Mxx makes late, with a volume (Cxx), plays at full volume: the Cxx is lost** · priority L · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp (Cxx is read with the line; the late note is struck after it, and starts at the instrument's volume)`
- **Evidence:** Found while comparing the Drum Lab's FOLLOW SONG GROOVE with the same drums on tracks (30 Dec 2026): C20 with M40, or in a song with GROOVE, plays as C40. The same fault as NEW-103, for the other two ways to be late.
- **Plan:** Right in new songs. A song from before that has such notes keeps its sound until its owner corrects it, by the same switch as NEW-102 and NEW-103 (right-click SONG). Saved with the required chunk NVOL (level 47), only when corrected and used.

## NEW-106

**CHOPPAGE is silent in every render: RENDER WAV, stems, MP3, the archive's preview and bounces** · priority H · CONFIRMED · gate G1 · **OPEN**

- **Location (verified):** `Source/PluginProcessor.cpp synthFactory; third_party/choppage/src/Session.cpp (its breaks load in the background)`
- **Evidence:** PW.14 (30 Dec 2026), found while reproducing NEW-079: a render makes its own CHOPPAGE, whose breaks load in the background and are handed over by its window's timer. RENDER WAV never let that happen: peak 0.0000 where the song plays the break. A render in the background could lose the first beats.
- **Plan:** A render waits until the breaks are in (30 s at most; then CHOPPAGE is named as left out). CHOPPAGE's own sound is untouched.

## NEW-107

**A song saved while a CHOPPAGE break is missing, or still loading, loses that break's slices, settings, patterns and memories** · priority H · CONFIRMED · gate G1 · **OPEN**

- **Location (verified):** `third_party/choppage/src/Session.cpp saveState`
- **Evidence:** PW.14 (30 Dec 2026), found with NEW-106: only a loaded break was written whole. Open a song with a break moved elsewhere, save, put the break back: the chops are gone. The same in the first moments after opening, so an autosave then could hold a song without its chops.
- **Plan:** What the song said of a break that isn't loaded is kept word for word and saved as it was. A song that already lost its chops this way can't get them back; an earlier version or autosave may have them.

## NEW-108

**An export is worked out in buffers of 1024 samples, live playing in the sound card's: a song with automation or modulation doesn't export exactly as it is heard** · priority M · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/SongFile.cpp renderSongToWav (block 4096; the mixer takes 1024 at a time); Source/engine/Player.cpp (moving controls take one value a buffer)`
- **Evidence:** PW.14 (30 Dec 2026), prv_reliability_study: with nothing moving, live and WAV are the same at any buffer. With automation, at buffers of 256 and 64 the difference is 33 and 28 dB under the song; with 28 modulation banks 5 dB under. At 1024 and more, the same.
- **Plan:** For ChatGPT, then the owner: let an export use the sound card's own buffer size, so that it is what was heard. Small and safe to build, but an old song exports a little differently from its earlier exports. The full answer is exact modulation timing (study branch).

## NEW-109

**With ANTI-CLICK on and no audio running, opening another song waits longer than it should** · priority L · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/PluginProcessor.cpp fadeForSwap`
- **Evidence:** Native run 52833317472 (PW.14 studio build), ui2_test pw14Choices: 338 ms where 40 were meant. The wait counted sleeps of 1 ms as milliseconds; there a sleep took about 8. At most about half a second, only with ANTI-CLICK on, CLEAN, and no sound card running. No sound or data is touched.
- **Plan:** The wait goes by the clock. In the delivered PW.14 build; corrected in the source after it.

## NEW-110

**After a project with late effects, the next one still counts their delay and plays the end of its sound** · priority M · CONFIRMED · gate G1 · **OPEN**

- **Location (verified):** `Source/engine/Mixer.cpp resetExcept, process; Source/engine/Player.cpp setSong`
- **Evidence:** PW.15 (30 Dec 2026), from the owner's report PB-049. The figure for the whole delay was only written while the mixer ran; a project with nothing in the mixer never runs it. The track lines weren't emptied at a change of project. Measured: 6,000 to 27,000 samples still said, the old project's sound at 0.17 of full scale in the new one. Taking the last plug-in off within a project left the figure standing too. Where a note starts in the engine: the same as after a fresh start, before and after.
- **Plan:** Nothing is kept from one project to the next; with the mixer at rest the delay is 0. Compensation that is needed is as it was. Not related to NEW-109, which is how long the window waits before opening a song.

## NEW-111

**The animated logo's gradient fills its whole box on the Mac** · priority L · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/ui/LogoMark.cpp paint; JUCE CoreGraphicsContext::drawGlyphs`
- **Evidence:** PW.15, PB-050: read in JUCE's source. Text in a gradient is drawn letter by letter as a clip and a fill; a space is an empty path, an empty path clips nothing, and the fill covers the box. The only text in a gradient in the app.
- **Plan:** The letters are filled as one path.

## NEW-112

**The first save after a restart asks whether the file was changed on another computer** · priority M · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/PluginEditor.cpp startSaving; Source/PluginProcessor.cpp getStateInformation`
- **Evidence:** PW.15, PB-051: the state kept between launches had the file's name but not its hash or date, and a file of which nothing is known counts as changed.
- **Plan:** The hash is kept with the name. No question for the open song; a version written by something else goes to the app's own folder, Kept before saving, before it is replaced.

## NEW-113

**A new note on a track cuts the one before it dead, whatever its amp release** · priority M · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp triggerNoteInner`
- **Evidence:** PW.15, PB-048: measured with a looped bass. Where notes meet, the sharpest bend is -21 dB in CLEAN; the sound's own is -58. From the keys -58.
- **Plan:** NOTE RELEASE, a song's own choice: on in new projects, off in saved ones (chunk RELS, level 49). Drum Lab lanes, rolls and E9x are as they were.

## NEW-114

**In stepped playback the end of a release clicks** · priority M · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp renderVoice, shapeVoice`
- **Evidence:** PW.15, found with NEW-113: the band-limited steps are made before the VOL ENVELOPE. When a release reached nothing, the last step, at full level, came out after it. Every Amiga model and CLEAN with stepped playback on, keys and tracks alike: -20 dB, now -48. The Akai models don't step this way.
- **Plan:** What is left of the step has the envelope's level. With NOTE RELEASE only, so saved songs stay bit for bit; the vintage stepping itself is untouched.

## NEW-115

**A song's file changed by something else in the middle of a save, keeping its size and date, was overwritten and lost** · priority M · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/PluginEditor.cpp startSaving`
- **Evidence:** PW.16, asked for by the PW.15 review. The last look before the new file takes its place compared size and date first and the contents only if those differed. Planted at each step of the save (packing, writing, checking): with another size or date the other version was kept; with the same ones it was lost, three times of three.
- **Plan:** What the file holds (SHA-256) is taken once before anything else and compared again just before the new file takes its place. Changed: that version is kept, then the song is saved; changed again and again: nothing is saved and it says so. Between that last look and the rename there is still an instant no program can close.

## NEW-116

**Licences to settle before the app is given to anyone else** · priority M · CONFIRMED · gate G1 · **OPEN**

- **Location (verified):** `third_party/helix-core/third_party/dnfx/dn_dsp.h; third_party/choppage/include/choppage/Akaizer.h; JUCE 8.0.4; the package`
- **Evidence:** PW.16, found preparing the release. (1) HELIX's dn_dsp.h says its soft clip, polyBLEP saw and filter follow GPL-3.0 code by another author; only the soft clip runs in this app. (2) CHOPPAGE's Akaizer engine says it is a line-for-line port of Ben Burchett's Akaizer 1.2, recovered from its machine code. (3) JUCE in a closed app needs a JUCE licence; which one depends on what the owner earns with it. (4) The app didn't carry the notices its typefaces and libraries ask for.
- **Plan:** (4) done: Resources/THIRD_PARTY_NOTICES.txt, put into the app. (1) to (3) are the owner's, with legal advice if he wants it: nothing is accepted or signed for him. No sound is changed for it without his word.

## NEW-117

**With ANTI-CLICK on, a note repeated inside its line still clicks** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/engine/Player.cpp tickCommand (E9x), tickEffects (the R roll)`
- **Evidence:** PB-008's length study, 31 Dec 2026: E9x and the R roll set the sample back to its start themselves, not through a new note, so no fade of any length reaches what they cut: -23 dBFS above 2 kHz at 0.2 to 2 ms. With the same 1 ms fade on them: -47. ECx, a cut inside the line, isn't faded either (-17); whether it should be is a question for the review.
- **Plan:** Proposed: the song's own ANTI-CLICK covers E9x and R as it covers notes; CLEAN only, off in saved songs as now. Merged from its own branch, pw/new-117 (3fa5a54): Player::repeatTail. In the release candidate since ChatGPT's review, sent by Jamie on 31 Dec 2026, 23:02. KNOWN LIMITS, left as they are for 1.0: RET in a TABLE starts a sample again and isn't faded; a slice (Sxx) that ends with nothing after it isn't faded at its end (a bass slice -16 dBFS above 2 kHz; in a break it can't be told apart); ECx is a hard cut on purpose. The manual says all three.

## NEW-122

**KEEP SLICES didn't ask when the song's notes played the whole sample, and Break Lab's renders could stop the window for seconds and take any amount of memory** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/BreakPage.cpp keepSlices, soundReady; Source/engine/BreakLab.cpp labRender`
- **Evidence:** ChatGPT's review of PW.19, 1 Jan 2027, findings A and B. Never in a delivered build. Measured: 30 s at 2000% held the window 3.1 s, 120 s 12.9 s; 10 minutes at 2000% would have been over 3 hours of sound in memory.
- **Plan:** It asks whenever notes of the song would change, those that take the instrument from a note above and LAYER's included. With KEEP TIME only what is kept is made (the same samples, 260 of 260 random cases); at most 10 minutes of result, or the sample's own length; big ones on a thread of their own, with STOP and ESC; a break changed meanwhile isn't saved. engine.pw19, ui2_test pw19Lab.

## NEW-126

**PAD: a 13th note at once takes a voice without a fade, and can click** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/engine/PadSynth.cpp startVoice`
- **Evidence:** Found by engine.pw21's click check, 2 Jan 2027, in every build. PAD has 12 voices and long releases: a roll of more than 12 notes reaches it. The other synths fade the voice they take in 4 ms; PAD's comment says it does, its code doesn't.
- **Plan:** STEAL on PAD's SPACE page, 2 Jan 2027: AS NOW cuts as it always did, so saved songs are the same to the bit; FADE lets the old note go in 4 ms, beside the new one, which isn't touched. Four such notes at most, no allocation. engine.pw21.

## NEW-128

**A song with a stretched sample couldn't be saved: SAVE, SAVE AS, the autosave and project folders refused it (IT READS BACK DIFFERENTLY)** · priority H · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Source/AutosaveFile.h sameShape; Source/SongFile.cpp writeSong; Source/engine/StretchSync.cpp`
- **Evidence:** Every build since NEW-021 (f80e4b4), RC1, PW.19 and PW.20 among them. Found by way of the MPC edition's own correction. The file rightly holds the original sample; the check after writing compared it with the stretched one that plays, found another length and refused. The last good file was never touched.
- **Plan:** What is saved and what it is compared with are now the same: the original with its stretch settings (stretch::saved). One that was edited since is saved as it plays, STRETCH off. engine.pw21: reproduced first, then right (CLASSIC and AKAIZER, mono and stereo, two pitches, five rounds, a failed save at every step). ui2_test pw21Stretch: SAVE, SAVE AS, PROJECT FOLDER, COLLECT ALL & SAVE, each opened again. The MPC's code wasn't copied.

## NEW-129

**A song that only automates ENV START or OSC PHASE wasn't marked for PW.21, so PW.20 would have dropped that silently** · priority M · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Source/engine/Song.h setsSynthStart; Source/engine/SynthStart.h isSwitch; Source/ui/AutomationPanel.cpp`
- **Evidence:** ChatGPT's review of PW.21, 2 Jan 2027. Never in a delivered build.
- **Plan:** Lanes, V / J and L Q H W that point at them ask for SYST too; no other song's file changes. Defined as switches: the nearest choice, read as a note starts, never moved by modulation; their lanes begin as POINTS. engine.pw21, ui2_test pw21Grain.

## NEW-130

**MIX: stopping the preview threw the ringing echoes of the instrument's effects onto another track at once** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/engine/Player.cpp feedOff, ringBack`
- **Evidence:** Found while checking ChatGPT's point on PW.21, 2 Jan 2027: the instrument's bus went back to its earlier track the moment the preview stopped. In PW.20.
- **Plan:** They ring out where they were heard; after four seconds of silence the bus goes back. A note of the song takes it at once, as always. No second copy of an effect or plug-in. engine.pw20.

## NEW-127

**GRANULAR's dials can't be read in the smallest window (1040 x 681) while the modulation panel is open** · priority L · CONFIRMED · gate G3 · **CORRECTED**

- **Location (verified):** `Source/ui/EnginePage.cpp layoutPolar`
- **Evidence:** Seen in PW.21's pictures, 2 Jan 2027. All three of its pages, those without a new control too: the sound across its top leaves no room. At 1180 x 743 and up it fits. Folding the modulation panel (-) gives the room back.
- **Plan:** Where a page has no room under the sound, the sound and SOURCE have a page of their own (key SOURCE), 2 Jan 2027. Every dial is then 48 pixels or more. Where there is room nothing changed. ui2_test pw21Grain, five window sizes.

## NEW-124

**On a Mac the dots of empty FX places stand up to 0.46 of a pixel beside their characters, where the limit is 0.45** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/PatternEditor.cpp; tools/gui_audit/pw19_tests.inl pw19Cells`
- **Evidence:** PW.19 studio build, run 53194174420, 1 Jan 2027: 16 of 18 places passed; 1440 x 940 with BIG VIEW and FX2 0.45 (just over), with VIEW 1/2 0.46. On Linux at most 0.31. Each system draws the same letters a little differently. Too small to see is a guess until he has looked.
- **Plan:** The dot is drawn in the middle of the characters' own ink, measured for the face and size in use; the limit is unchanged. Linux: 18 of 18, 0.22 at most. On the Mac (run 53233163186) 17 of 18. The one left (1180 x 743, VIEW 1/2) was the check's own fault: it took the background from the line it measured, and there that point is inside the digit. It takes it from the empty line now: 18 of 18 on Linux, 0.04 at most, the limit unchanged. The app's drawing wasn't touched for it (PW.21).

## NEW-125

**Break Lab: a preview that can't be made says nothing (delivered PW.19), and one slice played by itself was never held to 10 minutes** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/BreakPage.cpp takeHear; Source/engine/BreakLab.cpp labRender`
- **Evidence:** Two faults found by Claude, 1 and 2 Jan 2027. (1) The correction f2be825 put a comment in the middle of a line and switched off the message after it; only in the delivered PW.19, and only when a render fails. (2) Since the first PW.19: the 10-minute limit was asked for the whole break, not for one slice by itself. Stretched past it, the slice goes on being made in the background and takes memory until STOP or ESC. Corrected record: on 1 Jan Claude wrote that such a slice plays nothing and only lacks its message; that was wrong, and the check written for it passed by accident.
- **Plan:** The message is back; a slice by itself has the limit, and says so at once. pw19Lab asks for both, from silence. In the next build; not worth a run of its own.

## NEW-123

**The report couldn't say whether the audio stopped at a device change, nor how many of the driver's dropouts came round one** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/StandaloneApp.cpp changeListenerCallback, Source/Diagnostics.cpp`
- **Evidence:** His RC1 report, 1 Jan 2027: 38 lines AUDIO DEVICE CHANGED, 63 driver dropouts. That line was written for every notice, MIDI devices' included, and never named the input. After a restart JUCE counts from 0 and the app left those dropouts out.
- **Plan:** The log says AUDIO STARTED AGAIN or NOTICE, and names the input when it is another device. DIAGNOSTIC and the report give the dropouts within 2 s of a change apart, still in the total. Those after a restart count now.

## NEW-121

**The drawing-speed check timed the app and its measure at different moments, and stopped RC1's delivery by 0.1 ms** · priority M · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp performance, paintAndRulerMs`
- **Evidence:** Delivery build 53117320416 (1 Jan 2027): 22.3 ms, limit 22.2, single paints 16.8 to 39.6; the same program passed the check alone minutes later, and the same source passed twice in preflight 53114254613. Linux: the app is not slower than before the skin clean-up (10.7 against 11.8 ms). With bursts of load on purpose the check failed 20 of 72 times with nothing wrong in the app. What the Mac was busy with is not known.
- **Plan:** Paint and measure are timed together, about equally long. The rule is unchanged (three times the measure, and 10 ms); idle on Linux the limit is 18.9 to 20.1, where the check before the clean-up had 20.9 to 22.0. Under the same load 0 of 24 failed; an app that takes twice as long fails every time.

## NEW-119

**The whole manual was laid out again at every size the window took, with HELP shut** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/HelpPage.cpp resized`
- **Evidence:** RC1's Mac preflight 53064382339 (1 Jan 2027): its sections that open or resize windows took 2 to 5 times as long as at PW.9; the program, stopped and sampled, was in HelpPage::layout under PaulaEditor::resized with HELP shut. In the app since PW.13. Linux, the whole interface test: 939 s before, 533 s with the correction alone.
- **Plan:** HELP is laid out when it is opened, and at a new size only while it is open. ui2_test pw13Help checks that it isn't before.

## NEW-120

**RC1's first Mac preflight failed in three parts: the encoder left behind, a wait too short, and one program holding every closed window's leavings** · priority H · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `.github/workflows/mac-preflight.yml (Hand over the programs); tools/gui_audit/pw14_tests.inl idle; tools/gui_audit/ui2_test.cpp main`
- **Evidence:** pw13Mp3: LAME wasn't handed to the test machines; taken away on Linux, the same failure word for word. pw14Breaks: one complaint from the same cause, three because the test read the page after a fixed 60 ms; with a shorter wait Linux shows two of them, the third by the same reading. Whole test in one process: 3001 MB at 55 of 110 sections, stopped by the 3000 MB guard; every section alone at most 1018 MB; on Linux the same run stays under about 720. That the Mac's share is what the system keeps until an event ends is the likely cause, NOT SHOWN: only a Mac can show it.
- **Plan:** The encoder goes with the programs; the test waits by the clock and then lets the page look; each section ends with the system's pool emptied. The guard's limit is unchanged. Found beside it, on Linux: pw7Drag failed about once in 13 runs, before these corrections too; its tip was the spot before's (always at another place than in a good run). It looks twice now, and brings the tip up again if a round hasn't one: 60 of 60; every round must still have the tip and pass.

## NEW-118

**SAVE could put a song over a file that is there but can't be read** · priority M · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Source/PluginEditor.cpp startSaving; Source/project/FileSafe.cpp sha256Of`
- **Evidence:** ChatGPT's review of PW.17, 31 Dec 2026: checked. With the file's contents not known from before and its date as expected, a file that couldn't be read counted as unchanged, both at the start and at the last look, and was replaced.
- **Plan:** It isn't replaced: nothing is saved, it says so, and SAVE AS is the way on. The same when it can't be read any more just before the new one takes its place.

## NEW-104

**The animated logo between two passages isn't, on the Mac, pixel for pixel the still logo** · priority L · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/ui/LogoMark.cpp (drawn as a component of its own; the still one with the top bar)`
- **Evidence:** Native run 52453165893 (PW.10 studio build): the check fails in both schemes, inside the mark only (18 x 16 to 21 x 18 pixels). On Linux the two are identical. How far apart isn't known: the check now says it.
- **Plan:** Looks only, and the animated logo is off by default. Delivered and said. The likely cause, not shown: macOS smooths the two drawings' edges differently.

## NEW-103

**A note with a delay (EDx) and a volume (Cxx) plays at full volume: the Cxx is lost** · priority L · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp (the delayed note is struck on its tick, after Cxx was read with the line)`
- **Evidence:** Found while exporting the Drum Lab. ED2 with C20 peaks as the plain note does (0.357); C20 alone is half that (0.178). A volume with Mxx is kept. In every build so far.
- **Plan:** Not corrected: it changes how loud such notes are in saved songs. Proposed as for NEW-102: right in new songs, an existing song keeps its sound until its owner turns the correction on. The Drum Lab's export writes Mxx for those notes, so it isn't affected.

## NEW-102

**A late note (Mxx 01-7F, or GROOVE) followed by an early one (M81-FF) on the next line of its track never sounds** · priority M · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/engine/Player.cpp (scheduleEarlyNotes: one place for both)`
- **Evidence:** Found in PW.10 while correcting the same fault in the grid study. Played by the engine: a note, M20, then MA0 gives two notes, not three; the same with GROOVE instead of M20. A delayed note (EDx) is not affected. In every build so far.
- **Plan:** Not corrected: a song that has it would play a note more than its owner has heard. ChatGPT (28 Dec 2026, PW10_FINAL_DECISIONS s2) recommends: correct it in new songs, and offer an existing song the correction as a choice. Existing songs play as before until Jamie decides.

## NEW-101

**A copied, duplicated or saved instrument's modulation, knobs and MACROs still moved the instrument it came from; some saved instruments could not be opened again** · priority H · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/engine/SongOps.cpp (adoptInstrument); Source/ui/Panels.cpp; Source/SongFile.cpp (writeInstrument, readInstrument)`
- **Evidence:** PW.10 review s4D. DUPLICATE and COPY / PASTE left its filter, EQ, effect, knob and MACRO routes on the first instrument, left the MACROs behind, moved a shared track's volume twice and took a hosted plug-in's settings from the last save. A saved instrument with a MACRO on its own effect was refused as damaged when opened (unless saved from slot 01); others opened with their modulation on another slot.
- **Plan:** What moves itself is pointed at its new place, its effects get identities of their own, plug-ins are read as they are set. Files earlier builds wrote and then refused open again, put right. UNDO exact. ui2_test pw10Instruments: fails on the old code. Copies already made in a saved song are left as they are. Native NOT RUN.
- **Fix:** pw/pw10

## NEW-100

**A delay's read position a hair under zero, plus the delay's length, read one sample past the end of its memory** · priority H · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/engine/Effects.cpp (DELAY, CHORUS); BuiltinSynths.cpp, MorphSynth.cpp, PadSynth.cpp, RaveSynth.cpp, ReeseSynth.cpp, RomSynth.cpp; third_party/helix-core megafx DSP.h`
- **Evidence:** Found in PW.10: one of 300 random songs (seed 44, with the dub echo) gave a different result after other songs than alone. Valgrind: DELAY read 4 bytes past its buffer, twice. The position rounds up to exactly the length. What is heard is whatever lies there: nothing, a click, or - were it not a number - a dead echo. In the app since the effect was written.
- **Plan:** The position goes to 0, which is the same place in the ring. Only that case changes: 299 of the 300 songs bit for bit as before, song 44 now the same alone and in a row. The same line corrected in the chorus and in six synths. Valgrind clean on song 44; all 300 under the address and undefined-behaviour checks: nothing. Native NOT RUN.
- **Fix:** pw/pw10

## NEW-099

**Three historical DETACH checks read macOS's 'unobscured' notice once after a fixed pause (preflight 52297927988: 3 of 2397)** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp (windowFacts)`
- **Evidence:** Whole test only; the same three checks passed alone and in the windows job of the same run, and in every earlier run. Shown, on the active space and in front of the app: all right; only the window server's occlusion notice said no, while the app's window behind it said yes. That it was late on a slow machine is the likely cause, not proven.
- **Plan:** Tests only, app code unchanged: the facts are waited for and stay a gate; the notice is a diagnostic that says when it came and what lies there. Planted wrong windows are caught. The product (floating windows only) never used that notice. Native NOT RUN.
- **Fix:** pw/pw9-beta4

## NEW-098

**The colour scheme test compared pages that change by themselves on a Mac (preflight 52283409038: 1 check of 2396)** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `tools/gui_audit/pw9_tests.inl (pw9Scheme)`
- **Evidence:** Original POLAR's pages must be pixel for pixel the same after two schemes. On the Mac three differed: PATTERN (386, 858, 1018 x 2), RADIO's STATIONS heading, the plug-in page's status line. PATTERN reproduced on Linux to the pixel: the spectrum draws one unbroken line until its first reading, separate marks after it. RADIO reproduced at the same line: LOADING... against the number of stations. The plug-in line (SCANNING... against the number found) is read from the code and its place, not reproduced here.
- **Plan:** Tests only, app code unchanged: the three are held still; what moves by itself is named in the FAIL line; planted controls. Passed natively in 52297927988, whole and alone.
- **Fix:** pw/pw9-beta4

## NEW-097

**A palette whose words and surfaces pull against each other could leave words unreadable or states alike (PW.9 review E03)** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/PolarScheme.cpp`
- **Evidence:** settle() changed a colour for one surface without looking at the others again. 300 random palettes and a dark, a light and a mixed one: every one had unreadable words before adjustment.
- **Plan:** Every pair is checked after every change; a colour that is already readable isn't touched. 303 palettes readable (ui2_test pw9Read, measured there), 20,000 random ones in a separate run; TG CHROMA's own 24 unchanged; the palette itself kept as given; Original POLAR exact.
- **Fix:** 58a6988

## NEW-096

**A part of a sample copied to a new instrument carried the original's modulation, and a plug-in effect's settings as last saved (PW.9 review E02)** · priority H · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/SampleEditor.cpp (copyToNewInstrument)`
- **Evidence:** The copy kept the modulation bank and knob targets, the effects' identities, and took a hosted effect's settings from the song's last save, not from the running plug-in. The new test fails on the old code.
- **Plan:** The copy's effects get identities of their own, the hosted ones the settings of the moment; automation, modulation, macros and phrases stay with the original. Tested into a free slot before and after it, saved, read, UNDO, REDO (ui2_test pw9CopyFx).
- **Fix:** 58a6988

## NEW-095

**A v43 song that PW.8 opens was replaced without a copy when fades or reverb throws went into it (PW.9 review E01)** · priority H · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/PluginEditor.cpp (startSaving); Source/SongFile.cpp (songFileLevel)`
- **Evidence:** The copy was made by the file's version number, and PW.8 writes v43 too. The new test fails on the old code: no copy.
- **Plan:** Decided by what the file needs. One copy, checked byte for byte, before the first such save; a copy that fails or differs stops the save; none at later saves (ui2_test pw9Keep, six cases).
- **Fix:** 58a6988

## NEW-094

**MUTATOR's whole-window paint at 3840 x 2160 is close to its limit on the Mac and goes over it now and then** · priority M · OBSERVED · gate G3 · **HELD**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp (performance); docs/engineering/PW8_REVIEW_REPORT.md s14`
- **Evidence:** Preflight 52112416239 (27 Dec 2026), whole test: MUTATOR 46.2 ms, limit 43.9 (three times the slower retro skin, 11.3, plus 10); POLAR 29.0, inside it. The same check passed on its own on another machine in that run, and in the whole test of PW.7's delivery and of preflight 52098351126. Earlier MUTATOR readings on the Mac: 38.5 and 59.3. App code unchanged since those runs. On Linux 36 to 39 ms against 20 (1.9 times), so the Mac's proportion can't be reproduced here. Later the same day it was over in all three native measurements (48.9 / 46.7, 44.3 / 37.8, 46.5 / 43.7 ms): MUTATOR really is that slow on a Mac.
- **Plan:** OUTSIDE THE STUDIO BETA'S ACCEPTANCE (owner, 27 Dec 2026: POLAR only; MUTATOR is a retired skin). The failed check stays recorded as failed. Still measured against the same limit and said (EXTENDED), not judged for a studio beta; POLAR is judged by that limit. No more work on MUTATOR's speed. The limit is not changed and nothing is rerun until green. A failure now prints every single paint for each skin, which tells the two apart. Kept for the legacy archive.

## NEW-093

**The Mac preflight lost presses in the smallest test window: 7 checks failed in the whole test, twice (the test window reached past the edge of the Mac's display)** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp (RealWindow); docs/engineering/PW8_REVIEW_REPORT.md s14`
- **Evidence:** Preflights 52098351126 and 52112416239 (27 Dec 2026): the same 7 checks, all at 1024 x 700. CAUSE, from the second run's own log: macOS had the test window 1280 x 800 at full size on a display 1024 wide, and every lost press lay past x = 1024. The test chose half or full size from the size it asked for (1024 x 700 fits), before macOS held the window to the app's smallest. On the machines with less free height (681) it was halved for its height and passed, which is also what Linux imitated. With the height at 743 or 768 Linux gives the same 7 failures at the same coordinates. Two earlier explanations were wrong: another program's window, and an outline macOS had kept.
- **Plan:** Tests only, app code unchanged: the size the window will have comes first, then the scale; one that still doesn't fit is said. Passes at heights 681, 743 and 768 (UI2_MAC_DISPLAY=<height>); planted control UI2_PLANT_STRETCHED gives the 7 failures at 743. No window is raised over another. Native: all seven pass in runs 52135864162 and 52139830015, on a display 743 high too.
- **Fix:** 5492540

## NEW-092

**POLAR's whole-window paint at 3840 x 2160 took over three times the retro skins' on the Mac (51.4 ms)** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/modern/ModernTheme.cpp; Source/ui/PatternEditor.cpp`
- **Evidence:** Preflight 51969622419. From PW.7: property names looked up afresh thousands of times a paint, and every cell's characters shaped again (about 20 and 40 percent of the pattern page's painting).
- **Plan:** CORRECTED (e435081): both once a paint. Linux 33.9 to 24.3 ms, the drawing unchanged. Native NOT RUN.
- **Fix:** e435081

## NEW-091

**Test programs started as plug-in scan helpers ran the whole test again, over and over, until the Mac stopped answering** · priority H · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp; tools/gui_audit/gui_audit.cpp; docs/engineering/PW7_REPORT.md s15`
- **Evidence:** Preflights 51951890448, 51969622419, 51981937420. The app scans in a helper copy of its own program (--prv-scan); the app answers that, the test programs did not. Reproduced on Linux with two plug-ins installed: nine test programs left after one section.
- **Plan:** CORRECTED (9af4158), tests only: a helper copy of a test program ends at once. Linux: none left. Native NOT RUN.
- **Fix:** 9af4158

## NEW-090

**The interface test's tools could pass without testing: an unknown UI2_ONLY name ran nothing and exited 0; pw6Shots made pictures and checked nothing** · priority H · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp; tools/gui_audit/run_sections.py; .github/workflows/build.yml`
- **Evidence:** The first by ChatGPT's review of 974c6bd, the second by running every section alone (26 Dec 2026). Also: the Mac package was uploaded before the native GUI checks, and 'Check the app starts' never started the app.
- **Plan:** CORRECTED: one list of sections; unknown names, empty runs, sections without checks, early ends and time-outs fail, each shown by a planted control; pw6Shots checks its pictures. build.yml: GUI validation before signing, a real start of the signed app and of the one in the disk image, the packages uploaded last. Native NOT RUN.
- **Fix:** a75bdad

## NEW-089

**files.project expected a bare test program to pass as a signed app on the Mac: the authorised PW.7 run's one engine failure** · priority M · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Tests/ProjectTest.cpp; docs/engineering/evidence/pw7_build_2026-12-26/run_51931947410_failures.txt`
- **Evidence:** Run 51931947410: 177 of 178 checks passed. The test program is a file in a plain folder, not an app bundle, so the Mac's codesign rightly refused it and the app rightly did not say VERIFIED. The expectation was wrong, and Linux has no codesign to show it.
- **Plan:** Test corrected (974c6bd): on the Mac that refusal is now required. The whole path is also run from a signed app with the real hdiutil and codesign (signed_project_test.sh): the valid app accepted; changed, unsigned, signed-again and broken ones refused, the verified installer kept before still whole. No app behaviour changed. Native NOT RUN.
- **Fix:** 974c6bd

## NEW-088

**On the Mac, ui2_test ended with an uncaught exception while a large plug-in window was opened, closed or its slot changed (editorPresentation)** · priority H · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Source/mac/PluginWindowFront.mm; tools/gui_audit/run_guard.cpp; tools/gui_audit/ui2_test.cpp; docs/engineering/evidence/pw7_build_2026-12-26/run_51931947410_failures.txt`
- **Evidence:** Run 51931947410: after 1312 checks, std::terminate, 'an uncaught exception of an unknown type'. Its name and reason were not recorded, so the ROOT CAUSE IS NOT PROVEN. The same section passed on the Mac at a1446fc. The Mac window code new since then is the A8 correction, which changed the class of a window already on the screen; macOS may do the same to observe it, and the two can clash. Against it: the same swap ran for every plug-in window opened earlier in that section without a fault. It may be a fault a user could meet.
- **Plan:** A mechanism that fits an intermittent fault, NOT PROVEN: macOS keeps private data with the class it gives an observed window (KVO); the A8 correction made a class on top of that one without such data, which macOS would then read from memory that isn't it. The preflight runs the failed run's window code and the new code side by side. The suspect is removed (974c6bd): the window keeps its class, and the two minimise requests are answered by JUCE's own window class. A crash now prints the Mac exception's name, reason and call stack; an exception ends that section's process and fails it, the other sections run in processes of their own, and macOS's crash report is kept (run_sections.py, --self-test). Any other minimise method between JUCE's class and AppKit's is now honoured. SHOWN natively in preflight 51964168506: the old file crashed 3 of 3 on plain windows (NSRangeException in -[NSWindow dealloc]: the observer of _windowLayerContext not found, as the class had been changed); the new one passed 900 windows. That this ended run 51931947410 is inferred, not recorded. Preflight 51951890448: the section passed natively 8 times with the new code; a whole Mac run passed in 51990834841 and 51993812106.
- **Fix:** 974c6bd

## NEW-087

**In the smallest window (1024 x 700) the modulation dock's FOCUS size leaves no room for the mixer's faders, or for a hosted plug-in's dials** · priority L · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/ui/BankDock.*; Source/ui/MixerPage.cpp`
- **Evidence:** Found in the NEW-085 / NEW-086 check (UI2_DOCK=2). FOCUS gives the dock most of the page. BALANCED, the size a new user gets, is fine there, and FOCUS is fine in the larger windows checked.
- **Plan:** Not changed: the layout is approved. For the owner, if he ever uses FOCUS in a window that small.

## NEW-086

**ui2_test's drag-a-source check failed now and then at 1440 x 940: it started with the modulation dock folded, as an earlier run had left it on the computer** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `tools/gui_audit/ui2_test.cpp; docs/engineering/evidence/pw7_2026-12-26/new085_new086.txt`
- **Evidence:** The dock's size is a preference kept on the computer. The runs that photograph the folded dock left it folded; the next run's first page then had no tab to drag. With the folded size saved the check fails every time with the same signature; with the normal size it passes every time. First put down to NEW-085 (likely, not proven): that was wrong. The modulation itself was not at fault.
- **Plan:** CORRECTED in the tests (8880643): every run starts from the normal size, and the photographs put the user's size back. Three checks that waited a fixed time now wait for the event; no limit was loosened. 24 of 24 runs clean on an overloaded machine. Native NOT RUN.
- **Fix:** 8880643

## NEW-085

**A modulation source dropped on a control whose tooltip was up did nothing: the tip took the drop** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/Tooltips.h TipWindow; Source/ui/ModDrop.h modTargetAt`
- **Evidence:** Found in PW.7 while looking into NEW-086, a different fault. A hand rarely meets it, as a tip goes away soon after the button is pressed.
- **Plan:** CORRECTED in PW.7 (23953e0): a tip never takes a press or a drop. ui2_test pw7Drag, real mouse events and tips that came up by themselves, at 1280 x 800 and 1440 x 940: with the correction taken out 0 of 20 drags land, with it 20 of 20; then depth by the ring, depth in the matrix, REMOVE and UNDO, the dial and the matrix agreeing throughout. Linux only; native NOT RUN.
- **Fix:** 23953e0

## NEW-084

**In a full-screen window, minimising a hosted plug-in's window put the whole app in the Dock and it could not be brought back (owner, PW.6 studio test A8)** · priority H · CONFIRMED · gate G1 · **CORRECTED**

- **Location (verified):** `Source/PluginHost.cpp; Source/PluginWindowFront.*; Source/mac/PluginWindowFront.mm`
- **Evidence:** Reported by the owner on macOS, full screen. The plug-in's window is a child of the app's window; minimising it went through its parent.
- **Plan:** CORRECTED in PW.7 (d4c211a): the window is let go of by its parent before it is hidden and is never minimised through it; its slot or OPEN PLUG-IN WINDOW brings the same window back. ui2_test pw7Faults holds the order of events; pw7NativeMinimise is the real check and runs on the Mac only. Native NOT RUN; owner confirmation pending.
- **Fix:** d4c211a

## NEW-083

**Esc did not always cancel LEARN on a hosted plug-in's page while the plug-in's own window had the keyboard (owner, PW.6 studio test D3, NOT SURE)** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/PluginParamList.*; Source/PluginEditor.cpp`
- **Evidence:** With the vendor's window in front, Esc goes to it first; a vendor window need not pass it on.
- **Plan:** CORRECTED in PW.7 (d4c211a): LEARN shows a CANCEL key while it waits; Esc anywhere in Paula, and in the plug-in's window where the plug-in lets the key through, cancels it with nothing mapped. A vendor window that keeps Esc for itself is a platform limit: CANCEL is the sure way. Linux only; native NOT RUN; owner confirmation pending.
- **Fix:** d4c211a

## NEW-082

**Up / Down did not step the block after a click on the BLOCK panel's title, or on its folded title (owner, PW.6 studio test A2)** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/PluginEditor.cpp; Source/EditorPolarR2.cpp`
- **Evidence:** The panel's body gave it the keyboard; its title bar and its folded title did not, so the arrows still moved the pattern.
- **Plan:** CORRECTED in PW.7 (d4c211a): the title and the folded title give BLOCK the keyboard too. ui2_test pw7Faults: every place in BLOCK, from six places the keyboard could have been, stopped and playing - the arrows step the block, no note and no play position changes. Linux only; native NOT RUN; owner confirmation pending.
- **Fix:** d4c211a

## NEW-081

**LOAD's MIDI OUT list closed by itself at once over a synth instrument, and the VST / AU list over a MIDI OUT instrument** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/PluginEditor.cpp (timerCallback)`
- **Evidence:** Found in PW.7 while photographing LOAD's tabs. The window's tick moves a page that doesn't fit the instrument to one that does; it did so to a list the user had just opened.
- **Plan:** CORRECTED in PW.7: an open list is left alone. ui2_test pw7Look checks both; with the correction taken out both fail. Linux only; native NOT RUN; owner confirmation pending.
- **Fix:** bde4a26

## NEW-080

**The radio starts its background requests with juce::Thread::launch, whose thread object can delete itself while it is still being started** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/RadioHost.cpp; JUCE 8.0.4 juce_Thread.cpp launch()`
- **Evidence:** TSan reported it in PW-WP3's own first use of launch (a very short job). The radio's jobs are network requests, far longer than the start they race with; no failure is known.
- **Plan:** PW-WP3 uses its own helper (letGo) and is clean under TSan. CORRECTED in PW.7 with the WP3 review corrections (6a0e12d): the radio's requests start through the same safe helper. Linux only; native NOT RUN.
- **Fix:** 6a0e12d

## NEW-079

**CHOPPAGE names its breaks by their full path and, when one isn't there, plays a file of the same name from its browser's folder without saying so** · priority M · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `Source/project/ProjectAssets.cpp; docs/engineering/PW_WP3_PACKAGE_REPORT.md s6`
- **Evidence:** Found while implementing R02: the approved design had HELIX as the only outside dependency. CHOPPAGE's settings hold each break's path; a missing one is looked for by name only.
- **Plan:** Inside a project or an archive: CORRECTED from outside CHOPPAGE (its breaks are copied, checked by SHA-256 and played from the project; a missing one is named, never replaced). An ordinary song keeps CHOPPAGE's own behaviour: changing CHOPPAGE needs its own review (protected).
- **Fix:** pw/wp3-storage (projects and archives)

## NEW-078

**At 1280 x 800 with the panels open and 8 tracks shown, each track's level strip covers the last digit of FX1** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/PatternEditor.cpp paint(); docs/engineering/evidence/pw_wp3_2026-12-25/screens/`
- **Evidence:** Seen in PW-WP3's own screenshots, on cells PW-WP3 doesn't draw too: the strip is drawn over the third digit's place at this width. 1440 x 940 is clear.
- **Plan:** CORRECTED in PW.7 with the approved tracker layout (its brief makes this mandatory): each track's columns end before its meter. ui2_test pw7Look measures the text and the meter at 1024 x 700 to 2056 x 1224, 8 and 16 tracks, with and without FX2. Linux only; native NOT RUN; owner confirmation pending.
- **Fix:** pw/pw7-polar

## NEW-077

**A render, bounce or stem export could start before HELIX's wavetables were loaded: the first notes played without them, differently each time** · priority H · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/engine/PluginSynth.h, HelixSynth.h; Source/SongFile.cpp renderSongToWav; Source/engine/Bounce.cpp`
- **Evidence:** Found by PW-WP3's check that an opened archive renders as the song did: two renders of the same song with two wavetables of its own differed. HELIX's tables load on a thread of their own; no render waited for it.
- **Plan:** CORRECTED: a render waits for them before its first block (readyForRender; never on the audio thread). Songs without HELIX render byte for byte as before (heritage 152 / 152); the same song now renders the same every time.
- **Fix:** pw/wp3-storage

## NEW-076

**SONG NOTES were counted in letters but the song file holds 20,000 bytes: long notes with accents or symbols lost their end when saved** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/NotesPanel.cpp; Source/project/NotesSync.h`
- **Evidence:** 15,000 accented letters could be typed (30,000 bytes); the saved song kept 20,000 bytes.
- **Plan:** CORRECTED: the page takes as many bytes as the song keeps and never cuts inside a letter. No format change.
- **Fix:** pw/wp3-storage

## NEW-075

**ui2_test's keyboard sweep now and then blames the key after 1 on the LIVE page for the cursor moving (the second PW.6 Mac run's only GUI failure, 2137 / 2138)** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `docs/engineering/PW6_REPORT.md s9; docs/engineering/evidence/pw6_build_r2_2026-12-25/live_sweep_race_result.txt`
- **Evidence:** LIVE's 1 launches its block, by design; FOLLOW then moves the cursor to line 0 at the screen's next tick. If the tick falls while the next key (Insert) is pressed, the sweep reports Insert. One tick with no key does the same; a 60 ms wait at Insert gives the Mac's line every time.
- **Plan:** CORRECTED: the sweep stops the block it launched and settles before the next key. Linux only; native NOT RUN since.
- **Fix:** pw/mod-v4 after 4d69fcb

## NEW-073

**ui2_test's real-window checks (pw6Interface) fail on a display smaller than their windows: 16 of the PW.6 Mac run's 17 GUI failures** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `docs/engineering/PW6_REPORT.md s8; docs/engineering/evidence/pw6_build_2026-12-25/`
- **Evidence:** The runner's display is 1024 x 681 usable; the checks click through windows up to 1440 x 940. JUCE's Mac peer drops a click where the window isn't on the screen, and the Mac enforces POLAR's 1280 x 800 minimum on the 1024 x 700 case. Both limits imposed on Linux give the same 16 failing lines, word for word.
- **Plan:** CORRECTED (4d69fcb): shown at half size, whole on the display, by JUCE's scale factor, with real clicks; UI2_MAC_DISPLAY imposes the Mac's rules on Linux. Native run 51800112596: all 16 pass.
- **Fix:** 4d69fcb

## NEW-074

**The PW.6 Mac run made no DMG: hdiutil create failed - Resource busy** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `docs/engineering/PW6_REPORT.md s8; docs/engineering/evidence/pw6_build_2026-12-25/native_sign_package_gui_steps.txt`
- **Evidence:** The runner's disk image service was busy (its helper was still running at the end of the job). The signed app's zip had been made and uploaded; the same step worked in PW.5.
- **Plan:** CORRECTED (4d69fcb): up to four tries, 15 s apart. Native run 51800112596 made the DMG, verified VALID.
- **Fix:** 4d69fcb

## NEW-071

**A modulation bank ran all twenty of its sources, mapped or not: 105 us a block with nothing mapped and every bank present** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `docs/engineering/PW6_REPORT.md s2; Tests/ModBankCapacity.cpp; EngineTest unimod part 12`
- **Evidence:** Measured at 48 kHz / 32 on Linux with all 91 banks present: 105 us a block with nothing mapped, 117 us with 4 sources and 4 routes a bank, 234 us with everything on. The outputs were right; the time was wasted.
- **Plan:** A source that moves nothing no longer runs, except the one the dock shows and PW.5's five LFOs in the banks PW.5 had (they draw on the random numbers S&H shares). After: 29 us, 40 us, 234 us. The last is a fixed cost per block, not reduced: running sources less often would change the sound.
- **Fix:** pw/mod-v4 PW.6

## NEW-072

**app.processor's PR-AUD-009 check (the heap must not grow) fails now and then: another thread's allocation falls inside its window** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `docs/engineering/PW6_REPORT.md s2; docs/engineering/evidence/pw6_2026-12-24/`
- **Evidence:** The check reads the whole process's heap. Failed 1 run in 9 on PW.5's code and 2 in 5 once on PW.6's; each time the one allocation was JUCE's timer thread posting a message, 0 on the audited (audio-path) thread. Eight further runs passed with no allocation on any thread.
- **Plan:** CORRECTED (PW.6 final corrections R04, 25 Dec 2026): judged by the audited thread's own calls - no malloc-family call, operator new or free at all, balanced or not (stricter than before) - and the process's heap may only grow by what other threads are seen asking for. Four planted controls; 12 of 12 runs passed. malloc counts on Linux only.
- **Fix:** pw/mod-v4 PW.6 final corrections

## NEW-070

**On the Mac, a plug-in window closed by hand and reopened with OPEN PLUG-IN WINDOW did not come back at exactly the position it was closed at (ui2_test modv4Floating, M-9) - the replacement build's only native GUI failure (2024 / 2025)** · priority M · OBSERVED · gate G2 · **CORRECTED**

- **Location (verified):** `docs/engineering/evidence/pw5_build_2026-12-24/native_run51600291308/native_gui_step_text.txt; the full ui2_test.txt (with the printed positions) is in the run's native-gui-macos artifact, which this session cannot download`
- **Evidence:** Run 51600291308 (macOS): engine 20 / 20, profile 14 / 14, DMG made; native GUI 2024 / 2025 - 'OPEN brings it back where it was NO' (closed stays closed: yes; the processor kept: yes). Linux passes at 2600 x 1600, 1920 x 1080 and 1280 x 800 (with X's frame margin). Two explanations fit the code, neither confirmed: (1) the test moves the window 97 x 71 px itself (no constraint), and on reopening the host keeps it inside the display's usable area (constrainedWithin, by design) - a fixture fault if the runner's screen is small; (2) the window reopens offset by the native title bar (a JUCE native-title-bar round trip on macOS) - a product drift on every reopen.
- **Plan:** CLASSIFIED (run 51788505661, 25 Dec 2026): explanation (1), the fixture. The check puts the window at 577, 484 on a 1024 x 681 display, partly off it; reopened at 536, 478 - 8 px inside the edges, by design. Linux with a display that size gives the same. Corrected (4d69fcb): placed inside the display; passes natively in run 51800112596. The owner's own check of move, close, reopen still stands.
- **Fix:** 4d69fcb

## NEW-069

**On the Mac, an instrument's OUT glided to -INF leaves a sample voice at 1.6e-08 (-156 dBFS), not exactly 0 - the PW.5 build's engine gate failed on that one check** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `docs/engineering/evidence/pw5_build_2026-12-24/native_run51568794160/ (engine_tests_failed_step.log, fma_reproduction_linux_clang.txt, NEW069_PROPOSED_TEST_CORRECTION.diff); EngineTest gainglide (C03)`
- **Evidence:** Run 51568794160 (macOS): engine 19 / 20 suites, engine.all one check: 'instrument OUT to -INF: silent once settled (largest sample 1.6e-08)'. Reproduced exactly on Linux with clang -mfma -ffp-contract=on (FMA contraction, Apple clang's default); GCC leaves 0. Cause: OUT on a sample voice is a level inside the Amiga band-limited steps (BlepChannel), whose held level is the running sum of every change; the glide's small steps leave a float rounding there - the C03 residue already reported for VOL 0 (-153 dBFS, bounded at -140 dBFS). The faders and OUT on an instrument's bus are exactly 0 with FMA. Inaudible; not a fault in OUT.
- **Plan:** Option A approved by the owner with ChatGPT's review (docs/tasks/PW5_BUILD_FAILURE_REVIEW_2026-12-24.md) and applied - test only: the -140 dBFS bound on the band-limited sample voice path alone; exact zero kept for the track and master faders and an instrument's bus (a new check); planted controls (OUT -59 dB, a -134 dBFS offset) prove a real residual is still rejected. No engine or heritage change. Preflight: GCC and Clang -mfma -ffp-contract=on, ctest -L engine 20 / 20 on both. Native confirmation in the replacement PW.5 build.
- **Fix:** pw/mod-v4 NEW-069 test correction (option A)

## NEW-067

**MAP MODULATION on a hosted plug-in instrument's parameter moved nothing: the route was made (by its ID, one undo step), but playing never set the parameter** · priority H · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `docs/engineering/evidence/pw5_build_2026-12-24/modbank_part5_before_hosted_instrument_fix.log; ui2_test nativeFloating (the real VST3 PRV Test SYNTH) and modv4Floating; EngineTest modbank part 5`
- **Evidence:** The VST3 test synth's GAIN mapped to LFO 1 stayed at 0.900 for 200 blocks of playback, while the same mapping on the VST3 test effect moved its GAIN 0.0 - 1.0. Cause: Player::applyInstrumentModulation sets base + offset, and a hosted synth cannot report its own setting (parameterBase -1), so it was skipped by design (MOD-V4 A's 'left alone'); MOD-V4 C then offered MAP MODULATION on those parameters. EngineTest modbank part 5 asserted the skip.
- **Plan:** Corrected on pw/mod-v4: an instrument's modulation offset carries its route's picked value (InstSet / ModHeld base); a synth that can't report its own setting swings from it and goes back to it when no longer moved (not restoreParameter). Built-in synths unchanged (their own setting is still used; modgolden and heritage unchanged). modbank part 5 now asserts the values (1.000 while mapped, 0.500 after); ui2 checks on the in-process and the real VST3 synth. Native confirmation in the PW.5 build.
- **Fix:** pw/mod-v4 M-5 commit

## NEW-068

**A bank route on a hosted plug-in parameter (MAP MODULATION, the ring) recorded 0.5 as the value it swings from, not the parameter's value when it was picked** · priority M · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/BankEdit.cpp (mapToBank, the ring drag); ui2_test modv4Floating (the instrument TONE check: picked 0.300)`
- **Evidence:** Found while correcting NEW-067: a plug-in parameter set to 0.9 and then mapped would swing round 0.5 once playing. The MODULATION page's routes record the real value (ModRoute::base: 'a plug-in parameter's value when it was picked').
- **Plan:** Corrected on pw/mod-v4: both bank paths record the hosted parameter's value when the route is made. Only routes made from now on; no saved song can hold a bank route from a released build.
- **Fix:** pw/mod-v4 M-5 commit

## NEW-066

**On the Mac, an instrument's OUT at 0 dB reads "-0.0 DB" (PW.4's native GUI check failed 3 times: POLAR 1024 x 700, 1440 x 940, MUTATOR)** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `docs/engineering/evidence/pw4_2026-12-23/pw4_run51349989728_native_gui_failures.txt; ui2_test instrumentWorkflow (item 29)`
- **Evidence:** Run 51349989728 (macOS, PW.4): ui2_test 1943 / 1946, the three failures item 29's '0.0 DB to start' (engine 19 / 19, profile 13 / 13). Cause: the slider maps 0 dB to 60 / 72 and back; Apple's compiler fuses the multiply-add and gets about -0.000002 dB, which juce::String (x, 1) writes "-0.0" (Linux reproduces the formatting: juce::String (-0.000002f, 1) == "-0.0"). The stored outDb was exactly 0 - display only.
- **Plan:** Corrected on pw/programme: OUT, the mixer faders' dB and the automation panel's fader dB read anything within 0.05 dB of zero as 0.0; the check prints what it saw and judges the Mac's value directly. Linux 1935 / 1935; native confirmation on the next authorised Mac run.
- **Fix:** pw/programme NEW-066 commit

## NEW-065

**A MUTEd (or faded-down) subgroup still lets about -36 dB of its routed tracks reach the output, whether or not an instrument is soloed** · priority M · CONFIRMED · gate G2 · **OPEN**

- **Location (verified):** `docs/engineering/evidence/pw4_2026-12-23/new065_group_mute_leak_probe.txt; EngineTest instworkflow (C21-1)`
- **Evidence:** Offline Player, Linux: the SQUARE on tracks 1 and 2 into group 1 peaks 0.480; group 1 MUTEd: 7.7e-03 with or without SOLO (bit-identical), the same with the group fader at -144 dB, with no inserts, and even unrouted with both track faders at -144 dB. Player track MUTEs give exactly 0. CAUSE (pw/mod-v4, 23 Dec): 8CH GRIT - tracks 1 + 5 and 2 + 6 share a Paula channel and are crunched together (Player.cpp, the mixer path: el = (grit (sl) - sl) * 0.5, added to both tracks), so tracks 5 / 6, not routed or muted, carry half the pair's quantisation error, which depends on tracks 1 / 2. With 8CH GRIT off group 1's MUTE is exact (0.0, pinned by EngineTest instworkflow).
- **Plan:** Heritage behaviour (8CH GRIT is protected): not changed. For a decision (owner, ChatGPT's DSP review): (a) keep it (a muted track's share of a shared channel's crunch stays on its partner, as on the hardware the two shared one channel); (b) compute the pair's crunch from what the mixer lets through (only for songs that turn it on - it changes how a saved song with a muted or routed partner sounds); (c) put each track's own share of the error on that track (the same opt-in rule). The C21-1 check judges only what SOLO decides.

## NEW-064

**The native lock / block profile of the CP13 Mac build shows missed deadlines at 96 and 192 kHz in every block size, where Mac R3's showed them only at 192 kHz with 32-sample blocks** · priority M · OBSERVED · gate G2 · **OPEN**

- **Location (verified):** `docs/engineering/evidence/pw_2026-12-22/mac_cp13_run50937740186_profile.txt (profile.matrix) against docs/engineering/evidence/mac_tb6_feedback_2026-12-14/native_run_49445325025/lock-profile.txt`
- **Evidence:** Run 50937740186 (22 Dec 2026, GitHub-hosted macos-15, diagnostic profile, || true): 36 of 128 matrix rows with a missed deadline, all at 96 kHz (14 rows, 95 misses) or 192 kHz (22 rows, 1,231 misses), none at 44.1 / 48 kHz; Mac R3 (run 49445325025): 2 rows, 11 misses (192 kHz, 32 samples). Mean block times about 12-14 % higher at 48 kHz / 128 samples (400 ms tails 174.1 -> 194.3 us; flood 312.3 -> 354.5 us), worst cases much higher. A shared CI runner: not separated yet from runner variance.
- **Plan:** Not changed. To separate: the same matrix on the next native build and on the owner's Mac; then, if it holds, the cost per stage at 96 / 192 kHz (routing graph, 8 inserts, mod grid). Diagnostic only - no gate failed.

## NEW-063

**A bounce held an automation lane flat after its last point inside the range when the lane went on to a point after it, instead of following it to the range's end** · priority L · CONFIRMED · gate G3 · **OPEN**

- **Location (verified):** `Source/engine/Bounce.cpp (bounceRange: the part block's lanes - the points inside the range only)`
- **Evidence:** PW Checkpoint 14 (22 Dec 2026), PRV_ONLY=autotiming: a bounce of lines 0-12 of a block whose lane ramps from line 0 to line 16 held the value of line 0 for the whole bounce (offline against live 0.39 in both timing modes). Bounce output only: no song plays differently.
- **Plan:** The range's end value (the lane's value at the line after the last) added as a point when the lane goes on past the range: offline against live 0 (both modes). BOUNCE_MODES.md s4.

## NEW-032

**TABLE page: the playing-row highlight reads the player's table state without the lock (a data race, display only)** · priority L · CONFIRMED · gate G2 · **CORRECTED**

- **Location (verified):** `Source/ui/TablePage.cpp:141 playingRow (from tick at 60 Hz, PluginEditor.cpp:1051, and paint) -> Source/engine/Player.h:174-178 tableRow / tableInstrument / previewTableRow`
- **Evidence:** Checkpoint 11, by reading: the message thread reads voices[t].tblInstr and voices[t].tblRow (plain int members, Player.h:328) for every track and the preview voice, with no lock and no atomics, while the audio thread writes them inside processBlock under the processor's SpinLock (PluginProcessor.cpp:673; Player.cpp:1102-1247). Unsynchronised read and write of the same non-atomic object: a data race, undefined behaviour in the C++ memory model. Consequence as the code stands: display only. The values are compared, never used as an index (tableRow checks tblInstr >= 0; paint compares r == playing; tick compares and repaints), so a stale or mixed pair can at worst light the wrong row for a frame or none; no memory is read out of bounds. Not in Test Build 3's changes: present before the table-preview correction (TEST_BUILD_3 s3.2). Not covered by app.tablepreview's TSan run, which drives the processor without the editor.
- **Plan:** Corrected (Test Build 4, the minimal publication approved at the Checkpoint 12 independent review; no wider migration): at the end of each block the player stores each voice's table row and source in relaxed std::atomic<int> (uiTableRow / uiTableSource, the preview voice likewise), beside the tail stats; TablePage's playing-row light and its Space key read only those. app.tablepublish (ProcessorTest table-publish: the message thread reads 1,500 times while the audio thread renders a stepping table) passes in the plain build; under TSan (clang 18, -fsanitize=thread, Linux) 1,500 reads with no report, exit 0; planted control (PRV_PLANT_RACE=1, the voices read directly as before) - TSan reports the data race at Player.cpp startTable (write) against the read, exit 66: the check can fail. Display only; owner confirmation at Test Build 4.
- **Fix:** Test Build 4 (b3.1/checkpoint-7)
