# Paula's Revenge — Test Build 6 work-package register

The TB6 programme (TABLE & FX modernisation; brief `docs/tasks/BETA_3_1_TB6_BRIEF.md`, WP1-WP15) as it stands. One of the
consolidated candidate's deliverables (CP2 review s13); updated at each checkpoint. Engineering (Claude) writes it and never
accepts its own work: "implemented" means built and tested on Linux, not reviewed, not native, not owner-confirmed.

| WP | What | State | Where | Next |
|---|---|---|---|---|
| WP1 | Unified TABLE / sequencer command entry | provisionally accepted (CP1 and CP2 reviews) | CHECKPOINT_1 | consolidated validation |
| WP2 | Expanded TABLE commands (D1: opt-in per song, NEW-044) | provisionally accepted (CP2 review) | CHECKPOINT_2 s1 | CP2 review s1: more deterministic coverage per command (boundaries, combinations, overlapping voices, termination, sequencer interaction) |
| WP3 | TABLE execution and precedence | spec (PHASE1 s2); implemented with WP2 | PHASE1 s2, CHECKPOINT_2 | WP12 precedence tests |
| WP4 | Standardised POLAR FX interface (D4 12 units, D5 borders) | provisionally accepted (CP2 review) | CHECKPOINT_1 / _2 s3 | device modulation panels (WP8) inside it |
| WP5 | Built-in FX capability audit | done (PHASE1 s3) | PHASE1 s3 | the capability matrix for the candidate |
| WP6 | Shared modulation: ModEngine extension (ENV, MSEG, LFO OFFSET / DELAY / FADE / UNIPOLAR / ONE-SHOT / DRAWN, STEPPER 32 / SWING / ONE-SHOT; gate from notes; D2 v41) | **implemented, Linux (CHECKPOINT_3 s1)** | CHECKPOINT_3 s1 | review; device panels; DSP-Lab (DSP_LAB_REQUEST_TB6.md s1) |
| WP6 | 16 / 32 / 64-modulator comparison → **D8: 32 (owner, CP3 review s2)** | **implemented, Linux (CHECKPOINT_4 s1)**: 32 x 8 = 256 routes inside v41, damaged counts refused, no slot taken over, 1-16 / 17-32 banks | CHECKPOINT_3 s3, CHECKPOINT_4 s1; COMPAT-007; TB13 | native capacity figures at the consolidated validation |
| WP7 | FX engine upgrades (D3 smoothing, NEW-045, NEW-046) | **D7 GATE implemented (CHECKPOINT_3 s2); filters: D3 SMOOTH FX MOVES (song switch, v41 bit 3), FILTER interpolation, AUTO-FILTER / MORPH fast ramps (CHECKPOINT_5); delays: DELAY interpolation, DUB / BBD / MULTI-TAP / TAPE `FastMoves`, TIME / WOW / FLUTTER / HOLD untouched (CHECKPOINT_6); DRIVE / PHAT CRUSHER, BITS / RATE stepping kept, NEW-046 measured not corrected (CHECKPOINT_7); legacy hashes bit-identical**; reverbs, modulation FX, freq shifter / ring, compressor not started | CHECKPOINT_3 s2, CHECKPOINT_5-7 | reverbs next (tails and algorithms as they are) |
| WP8 | POLAR modulation interface (device panels LFO 1 / 2, ENV 1 / 2, FOLLOWER, STEP; the GATE's step editor; the shape editor) | **implemented, Linux (CHECKPOINT_4 s2)**: views of the song's modulators, graphs from the engine (LFO / DRAWN, ADSR, MSEG, STEP), GATE STEPS tab, BYPASS; the MODULATION page in the FX device's design (owner, 13 Dec 10:39) | CHECKPOINT_4 s2; TB14; `testDeviceMods` | review; native |
| WP9 | 512 factory TABLE presets | not started | - | after WP8 |
| WP10 | 512 factory FX presets | not started | - | after WP7 / WP8 |
| WP11 | Preset browser (search, categories, preview, safe loading) | not started | - | with WP9 / WP10 |
| WP12 | TABLE-FX-modulation integration and precedence | precedence specified (PHASE1 s2); the ModEngine's own order documented (CHECKPOINT_3 s1.4) | PHASE1, CHECKPOINT_3 | integration tests |
| WP13 | Help and documentation | **README (the in-app HELP): 32 modulators, banks, capacity, ENV, MSEG, the LFO / STEPPER settings, BYPASS, device sections and their graphs, the GATE and its steps, song compatibility (CHECKPOINT_4)**; TABLE commands / switch, preset browsing: with WP9-12 | README.md "Modulation", "TREMOLO" | the rest with WP9-12 |
| WP14 | DSP-Lab | request written (DSP_LAB_REQUEST_TB6.md), for the owner to pass on | DSP_LAB_REQUEST_TB6.md | DSP-Lab's answers |
| WP15 | Regression, sanitizers, CPU / memory | Linux ctest and ui2_test per checkpoint; ASan / UBSan on the new engine and file tests (CHECKPOINT_3 s4); TSan, full-app sanitizers and native: outstanding | CHECKPOINT_3 s4 | before the candidate |

Outstanding items carried (nothing dropped): NEW-043 (Windows, needs the native-gui-windows artifact's `ui2_test.txt`),
ASIO (a Windows distribution gate), PF-013 (deferred, D6), the CP13 / TB5 owner confirmations (STATUS.md).
