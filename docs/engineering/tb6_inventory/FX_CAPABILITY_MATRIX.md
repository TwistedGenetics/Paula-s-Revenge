<!-- written by Tests/Tb6Inventory.cpp (prv_tb6_inventory) from the code: do not edit by hand -->
# Paula's Revenge - Test Build 6: built-in FX capability matrix

Per effect: its controls (**M** = a modulation / automation / MACRO target; **S** = a switch; **set** = the slot's own setting, never modulated; **hidden** = set by its own editor); **new** = added in Test Build 6 (0 = the effect as before; written only when a song uses it, v41); **D3** = with SMOOTH FX MOVES on, a moving control is smoothed (measured: 1 s of decaying hits, the control stepping 0.3 / 0.7 every 256 samples, the output differs from off) or steps as before (bit-identical). Factory presets: in the 512 library (the earlier ones kept exactly), and how many bring a modulator.

| Effect | Group | Controls | M targets | New in TB6 | D3 smoothed / moving controls | Library presets (earlier kept, with a modulator) |
|---|---|---|---|---|---|---|
| FILTER | FILTER & DYNAMICS | 4 | 4 | - | 3 / 4 | 30 (3, 17) |
| DRIVE | DRIVE & CRUSH | 5 | 5 | - | 3 / 5 | 29 (3, 4) |
| COMPRESSOR | FILTER & DYNAMICS | 9 | 9 | DETECT, KNEE, SC FILTER | 5 / 9 | 23 (3, 2) |
| DELAY | DELAY | 6 | 6 | - | 3 / 4 | 26 (4, 3) |
| REVERB | REVERB | 5 | 5 | - | 4 / 5 | 14 (2, 3) |
| CHORUS | MODULATION | 6 | 6 | SYNC | 4 / 5 | 14 (2, 1) |
| VAST | REVERB | 12 | 12 | - | 9 / 11 | 24 (8, 4) |
| SPACE | REVERB | 12 | 12 | - | 8 / 11 | 24 (8, 4) |
| TAPE ECHO | DELAY | 11 | 11 | - | 4 / 10 | 24 (7, 2) |
| ENSEMBLE | MODULATION | 7 | 7 | - | 6 / 7 | 16 (6, 1) |
| ROOMS | REVERB | 11 | 11 | - | 10 / 11 | 22 (6, 2) |
| SPRING | REVERB | 8 | 8 | - | 7 / 8 | 18 (4, 3) |
| DUB DELAY | DELAY | 10 | 10 | - | 5 / 7 | 29 (4, 5) |
| BBD DELAY | DELAY | 9 | 9 | - | 4 / 8 | 18 (4, 1) |
| GRAIN DELAY | DELAY | 9 | 9 | - | 0 / 8 (not a D3 effect) | 16 (5, 2) |
| MULTI-TAP | DELAY | 9 | 9 | - | 5 / 8 | 18 (5, 1) |
| FLANGER | MODULATION | 8 | 8 | SYNC | 5 / 6 | 18 (4, 3) |
| PHASER | MODULATION | 8 | 8 | SYNC | 5 / 7 | 18 (4, 3) |
| ROTARY | MODULATION | 6 | 6 | - | 0 / 5 (not a D3 effect) | 12 (3, 1) |
| TREMOLO | MODULATION | 12 | 9 | - | 0 / 8 (not a D3 effect) | 33 (5, 2) |
| FREQ SHIFTER | MODULATION | 7 | 7 | CARRIER | 6 / 7 | 18 (4, 3) |
| AUTO-FILTER | FILTER & DYNAMICS | 10 | 10 | - | 4 / 9 | 20 (5, 0) |
| DIMENSION | MODULATION | 3 | 3 | - | 2 / 3 | 10 (4, 1) |
| MORPH FILTER | FILTER & DYNAMICS | 11 | 11 | - | 5 / 10 | 20 (6, 3) |
| PHAT CRUSHER | DRIVE & CRUSH | 8 | 8 | - | 7 / 7 | 18 (7, 2) |

## Each control

| Effect | # | Control | Kind | New | D3 |
|---|---|---|---|---|---|
| FILTER | 1 | MODE | M |  | unchanged - a choice: no in-between |
| FILTER | 2 | CUTOFF | M |  | smoothed |
| FILTER | 3 | RESO | M |  | smoothed |
| FILTER | 4 | MIX | M |  | smoothed |
| DRIVE | 1 | DRIVE | M |  | smoothed |
| DRIVE | 2 | BITS | M |  | unchanged - vintage quantisation / aliasing (character) |
| DRIVE | 3 | RATE | M |  | unchanged - vintage quantisation / aliasing (character) |
| DRIVE | 4 | TONE | M |  | smoothed |
| DRIVE | 5 | MIX | M |  | smoothed |
| COMPRESSOR | 1 | THRESH | M |  | smoothed |
| COMPRESSOR | 2 | RATIO | M |  | smoothed |
| COMPRESSOR | 3 | ATTACK | M |  | unchanged - a time constant: no step in the sound |
| COMPRESSOR | 4 | RELEASE | M |  | unchanged - a time constant: no step in the sound |
| COMPRESSOR | 5 | MAKEUP | M |  | smoothed |
| COMPRESSOR | 6 | MIX | M |  | smoothed |
| COMPRESSOR | 7 | DETECT | M | new | unchanged - a choice: no in-between |
| COMPRESSOR | 8 | KNEE | M | new | smoothed |
| COMPRESSOR | 9 | SC FILTER | M | new | unchanged - the detector's filter: its attack / release follow it |
| DELAY | 1 | TIME | M |  | unchanged - a delay length: moving it bends pitch (character) |
| DELAY | 2 | SYNC | S, M |  | - |
| DELAY | 3 | FEEDBACK | M |  | smoothed |
| DELAY | 4 | TONE | M |  | smoothed |
| DELAY | 5 | PING | S, M |  | - |
| DELAY | 6 | MIX | M |  | smoothed |
| REVERB | 1 | SIZE | M |  | smoothed |
| REVERB | 2 | DAMP | M |  | smoothed |
| REVERB | 3 | WIDTH | M |  | smoothed |
| REVERB | 4 | PREDELAY | M |  | unchanged - a delay length: moving it bends pitch (character) |
| REVERB | 5 | MIX | M |  | smoothed |
| CHORUS | 1 | RATE | M |  | unchanged - a rate: its phase runs on, a step only changes the speed |
| CHORUS | 2 | DEPTH | M |  | smoothed |
| CHORUS | 3 | DELAY | M |  | smoothed |
| CHORUS | 4 | FEEDBACK | M |  | smoothed |
| CHORUS | 5 | MIX | M |  | smoothed |
| CHORUS | 6 | SYNC | S, M | new | - |
| VAST | 1 | MIX | M |  | smoothed |
| VAST | 2 | DELAY | M |  | unchanged - a delay length: moving it bends pitch (character) |
| VAST | 3 | SYNC | S, M |  | - |
| VAST | 4 | FEEDBACK | M |  | smoothed |
| VAST | 5 | WARP | M |  | smoothed |
| VAST | 6 | DENSITY | M |  | smoothed |
| VAST | 7 | MOD RATE | M |  | unchanged - a rate: its phase runs on, a step only changes the speed |
| VAST | 8 | MOD DEPTH | M |  | smoothed |
| VAST | 9 | LOW CUT | M |  | smoothed |
| VAST | 10 | HIGH CUT | M |  | smoothed |
| VAST | 11 | MODE | M |  | smoothed |
| VAST | 12 | WIDTH | M |  | smoothed |
| SPACE | 1 | MIX | M |  | smoothed |
| SPACE | 2 | SIZE | M |  | unchanged - a delay length: moving it bends pitch (character) |
| SPACE | 3 | DECAY | M |  | smoothed |
| SPACE | 4 | PRE-DELAY | M |  | unchanged - a delay length: moving it bends pitch (character) |
| SPACE | 5 | PRE ECHO | M |  | smoothed |
| SPACE | 6 | DAMP | M |  | smoothed |
| SPACE | 7 | LOW CUT | M |  | smoothed |
| SPACE | 8 | MOD | M |  | smoothed |
| SPACE | 9 | CHARACTER | M |  | not judged (no effect here) |
| SPACE | 10 | SHIMMER | M |  | smoothed |
| SPACE | 11 | FREEZE | S, M |  | - |
| SPACE | 12 | WIDTH | M |  | smoothed |
| TAPE ECHO | 1 | TIME | M |  | unchanged - a delay length: moving it bends pitch (character) |
| TAPE ECHO | 2 | SYNC | S, M |  | - |
| TAPE ECHO | 3 | FEEDBACK | M |  | smoothed |
| TAPE ECHO | 4 | HEADS | M |  | unchanged - a choice: no in-between |
| TAPE ECHO | 5 | WOW | M |  | unchanged - tape / BBD movement (character) |
| TAPE ECHO | 6 | FLUTTER | M |  | unchanged - tape / BBD movement (character) |
| TAPE ECHO | 7 | SATURATE | M |  | smoothed |
| TAPE ECHO | 8 | TONE | M |  | smoothed |
| TAPE ECHO | 9 | WEAR | M |  | unchanged - tape / BBD movement (character) |
| TAPE ECHO | 10 | SPREAD | M |  | not judged (no effect here) |
| TAPE ECHO | 11 | MIX | M |  | smoothed |
| ENSEMBLE | 1 | MODE | M |  | smoothed |
| ENSEMBLE | 2 | RATE | M |  | unchanged - a rate: its phase runs on, a step only changes the speed |
| ENSEMBLE | 3 | DEPTH | M |  | smoothed |
| ENSEMBLE | 4 | WIDTH | M |  | smoothed |
| ENSEMBLE | 5 | TONE | M |  | smoothed |
| ENSEMBLE | 6 | NOISE | M |  | smoothed |
| ENSEMBLE | 7 | MIX | M |  | smoothed |
| ROOMS | 1 | MIX | M |  | smoothed |
| ROOMS | 2 | TYPE | M |  | smoothed |
| ROOMS | 3 | SIZE | M |  | smoothed |
| ROOMS | 4 | DECAY | M |  | smoothed |
| ROOMS | 5 | PRE-DELAY | M |  | unchanged - a delay length: moving it bends pitch (character) |
| ROOMS | 6 | EARLY | M |  | smoothed |
| ROOMS | 7 | DAMP | M |  | smoothed |
| ROOMS | 8 | LOW CUT | M |  | smoothed |
| ROOMS | 9 | HIGH CUT | M |  | smoothed |
| ROOMS | 10 | MOD | M |  | smoothed |
| ROOMS | 11 | WIDTH | M |  | smoothed |
| SPRING | 1 | MIX | M |  | smoothed |
| SPRING | 2 | DECAY | M |  | smoothed |
| SPRING | 3 | TONE | M |  | smoothed |
| SPRING | 4 | SPRINGS | M |  | not judged (no effect here) |
| SPRING | 5 | DRIP | M |  | smoothed |
| SPRING | 6 | DRIVE | M |  | smoothed |
| SPRING | 7 | LOW CUT | M |  | smoothed |
| SPRING | 8 | WIDTH | M |  | smoothed |
| DUB DELAY | 1 | TIME | M |  | unchanged - a delay length: moving it bends pitch (character) |
| DUB DELAY | 2 | SYNC | S, M |  | - |
| DUB DELAY | 3 | FEEDBACK | M |  | smoothed |
| DUB DELAY | 4 | FILTER | M |  | smoothed |
| DUB DELAY | 5 | RESO | M |  | smoothed |
| DUB DELAY | 6 | DRIVE | M |  | smoothed |
| DUB DELAY | 7 | HOLD | S, M |  | - |
| DUB DELAY | 8 | PING | S, M |  | - |
| DUB DELAY | 9 | WOBBLE | M |  | unchanged - tape / BBD movement (character) |
| DUB DELAY | 10 | MIX | M |  | smoothed |
| BBD DELAY | 1 | TIME | M |  | unchanged - a delay length: moving it bends pitch (character) |
| BBD DELAY | 2 | SYNC | S, M |  | - |
| BBD DELAY | 3 | FEEDBACK | M |  | smoothed |
| BBD DELAY | 4 | MOD RATE | M |  | unchanged - a rate: its phase runs on, a step only changes the speed |
| BBD DELAY | 5 | MOD DEPTH | M |  | unchanged - tape / BBD movement (character) |
| BBD DELAY | 6 | AGE | M |  | unchanged - tape / BBD movement (character) |
| BBD DELAY | 7 | DRIVE | M |  | smoothed |
| BBD DELAY | 8 | WIDTH | M |  | smoothed |
| BBD DELAY | 9 | MIX | M |  | smoothed |
| GRAIN DELAY | 1 | MODE | M |  | unchanged |
| GRAIN DELAY | 2 | SIZE | M |  | unchanged |
| GRAIN DELAY | 3 | SYNC | S, M |  | - |
| GRAIN DELAY | 4 | FEEDBACK | M |  | unchanged |
| GRAIN DELAY | 5 | PITCH | M |  | unchanged |
| GRAIN DELAY | 6 | SPRAY | M |  | unchanged |
| GRAIN DELAY | 7 | DENSITY | M |  | unchanged |
| GRAIN DELAY | 8 | WIDTH | M |  | unchanged |
| GRAIN DELAY | 9 | MIX | M |  | unchanged |
| MULTI-TAP | 1 | TIME | M |  | unchanged - a delay length: moving it bends pitch (character) |
| MULTI-TAP | 2 | SYNC | S, M |  | - |
| MULTI-TAP | 3 | PATTERN | M |  | unchanged - a choice: no in-between |
| MULTI-TAP | 4 | TAPS | M |  | unchanged - a choice: no in-between |
| MULTI-TAP | 5 | DECAY | M |  | smoothed |
| MULTI-TAP | 6 | FEEDBACK | M |  | smoothed |
| MULTI-TAP | 7 | SPREAD | M |  | smoothed |
| MULTI-TAP | 8 | TONE | M |  | smoothed |
| MULTI-TAP | 9 | MIX | M |  | smoothed |
| FLANGER | 1 | RATE | M |  | unchanged - a rate: its phase runs on, a step only changes the speed |
| FLANGER | 2 | DEPTH | M |  | smoothed |
| FLANGER | 3 | MANUAL | M |  | smoothed |
| FLANGER | 4 | FEEDBACK | M |  | smoothed |
| FLANGER | 5 | THRU-ZERO | S, M |  | - |
| FLANGER | 6 | STEREO | M |  | smoothed |
| FLANGER | 7 | MIX | M |  | smoothed |
| FLANGER | 8 | SYNC | S, M | new | - |
| PHASER | 1 | STAGES | M |  | not judged (no effect here) |
| PHASER | 2 | RATE | M |  | unchanged - a rate: its phase runs on, a step only changes the speed |
| PHASER | 3 | DEPTH | M |  | smoothed |
| PHASER | 4 | CENTRE | M |  | smoothed |
| PHASER | 5 | FEEDBACK | M |  | smoothed |
| PHASER | 6 | STEREO | M |  | smoothed |
| PHASER | 7 | MIX | M |  | smoothed |
| PHASER | 8 | SYNC | S, M | new | - |
| ROTARY | 1 | FAST | S, M |  | - |
| ROTARY | 2 | ACCEL | M |  | unchanged |
| ROTARY | 3 | HORN | M |  | unchanged |
| ROTARY | 4 | DRIVE | M |  | unchanged |
| ROTARY | 5 | WIDTH | M |  | unchanged |
| ROTARY | 6 | MIX | M |  | unchanged |
| TREMOLO | 1 | MODE | M |  | unchanged |
| TREMOLO | 2 | RATE | M |  | unchanged |
| TREMOLO | 3 | SYNC | S, M |  | - |
| TREMOLO | 4 | DEPTH | M |  | unchanged |
| TREMOLO | 5 | SHAPE | M |  | unchanged |
| TREMOLO | 6 | STEREO | M |  | unchanged |
| TREMOLO | 7 | GATE | set |  | - |
| TREMOLO | 8 | STEPS | M |  | unchanged |
| TREMOLO | 9 | SWING | M |  | unchanged |
| TREMOLO | 10 | SMOOTH | M |  | unchanged |
| TREMOLO | 11 | PATTERN 1-16 | hidden |  | - |
| TREMOLO | 12 | PATTERN 17-32 | hidden |  | - |
| FREQ SHIFTER | 1 | MODE | M |  | smoothed |
| FREQ SHIFTER | 2 | FREQ | M |  | smoothed |
| FREQ SHIFTER | 3 | FINE | M |  | smoothed |
| FREQ SHIFTER | 4 | FEEDBACK | M |  | smoothed |
| FREQ SHIFTER | 5 | STEREO | M |  | smoothed |
| FREQ SHIFTER | 6 | MIX | M |  | smoothed |
| FREQ SHIFTER | 7 | CARRIER | M | new | not judged (no effect here) |
| AUTO-FILTER | 1 | MODE | M |  | not judged (no effect here) |
| AUTO-FILTER | 2 | CUTOFF | M |  | smoothed |
| AUTO-FILTER | 3 | RESO | M |  | smoothed |
| AUTO-FILTER | 4 | LFO RATE | M |  | unchanged - a rate: its phase runs on, a step only changes the speed |
| AUTO-FILTER | 5 | SYNC | S, M |  | - |
| AUTO-FILTER | 6 | LFO DEPTH | M |  | unchanged - its own 30 ms smoothing, as before |
| AUTO-FILTER | 7 | ENV AMOUNT | M |  | unchanged - its own 30 ms smoothing, as before |
| AUTO-FILTER | 8 | ENV SPEED | M |  | not judged (no effect here) |
| AUTO-FILTER | 9 | DRIVE | M |  | smoothed |
| AUTO-FILTER | 10 | MIX | M |  | smoothed |
| DIMENSION | 1 | MODE | M |  | unchanged - a choice: no in-between |
| DIMENSION | 2 | WIDTH | M |  | smoothed |
| DIMENSION | 3 | MIX | M |  | smoothed |
| MORPH FILTER | 1 | MODEL | M |  | unchanged - a choice: no in-between |
| MORPH FILTER | 2 | MORPH | M |  | smoothed |
| MORPH FILTER | 3 | FREQ | M |  | smoothed |
| MORPH FILTER | 4 | EMPHASIS | M |  | smoothed |
| MORPH FILTER | 5 | LFO RATE | M |  | unchanged - a rate: its phase runs on, a step only changes the speed |
| MORPH FILTER | 6 | SYNC | S, M |  | - |
| MORPH FILTER | 7 | LFO DEPTH | M |  | unchanged - its own 30 ms smoothing, as before |
| MORPH FILTER | 8 | ENV AMOUNT | M |  | unchanged - its own 30 ms smoothing, as before |
| MORPH FILTER | 9 | ENV SPEED | M |  | not judged (no effect here) |
| MORPH FILTER | 10 | DRIVE | M |  | smoothed |
| MORPH FILTER | 11 | MIX | M |  | smoothed |
| PHAT CRUSHER | 1 | TUBE | M |  | smoothed |
| PHAT CRUSHER | 2 | MECH | M |  | smoothed |
| PHAT CRUSHER | 3 | CUTOFF | M |  | smoothed |
| PHAT CRUSHER | 4 | RES | M |  | smoothed |
| PHAT CRUSHER | 5 | COMPRESS | M |  | smoothed |
| PHAT CRUSHER | 6 | PHAT | S, M |  | - |
| PHAT CRUSHER | 7 | VOLUME | M |  | smoothed |
| PHAT CRUSHER | 8 | MIX | M |  | smoothed |

Notes: TIME on the delays, BITS / RATE on DRIVE and PHAT CRUSHER's crushing step exactly as before on purpose (tape pitch movement, vintage quantisation and aliasing are character - TB6 D3); a control reported "steps as before" on a D3 effect is one of these or a choice that has no in-between. Editable movement shapes for the modulation effects come from the modulators (a DRAWN LFO, an MSEG, a STEPPER) routed to their RATE / DEPTH / MIX; their own LFOs are as before.
