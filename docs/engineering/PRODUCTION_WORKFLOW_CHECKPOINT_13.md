# Paula's Revenge - Production Workflow Programme, Checkpoint 13

Branch `pw/programme`, 21 Dec 2026. After the CP12 independent review (docs/tasks/PW_CP12_INDEPENDENT_REVIEW.md, recorded in
GOVERNANCE.md). Everything here is **Linux-validated only**: native behaviour is NOT RUN, owner confirmation pending. No paid build was
started; nothing was merged to main. POLAR only; heritage DSP untouched (152 / 152 renders unchanged); CHOPPAGE and saved slice points
untouched; one development stream, no parallel agents.

## 1. Additional validation A - transition capacity under rapid changes (NEW-060)

**Found:** a compensation line with every tap busy dropped its oldest tap (stale, doubled or cut audio); changes closer together than a
crossfade (a burst every 64 samples) doubled audio, because the two edges' product doesn't sum to one there; an effect slot changed
while still fading lost its fade; PERFORMANCE skips were applied mid-block.

**Now (MIXER_TRANSITIONS.md s1, s2, s6):** 8 taps a line; a change that finds them all busy **waits** - deterministically, merged with
later ones (the latest delay and destination, the earliest handover point) - and is made when a tap finishes; the line plays on as it
was meanwhile. Gains are the difference of two edges (exactly one however close the changes). A slot still fading, or with no fade
free, waits playing on as it was (its latency still counted), made at the next sync; PERFORMANCE is applied at a block's start, a slot
at a time. The edge table is built at program start; memory is fixed (8 taps and one waiting change a line, 16 slot fades); nothing
allocated, locked or destroyed on the audio thread. DIAGNOSTIC shows TRANSITIONS: changes that waited (lines / slots), waiting now, the
longest wait, modulator links ignored, group deliveries carried (screenshots PW01_audio_timing/poc/d16_diagnostic/*cp13*).

**Results** (`PRV_ONLY=transitionstress`, evidence transitionstress_cp13.txt): 8 cases, each 23 impulse runs and a tone, twice -
re-routing every block (G1 2000 / G2 700 / master), undo / redo every 64 samples, latency changed every block (2000 / 100 / 1500 / 50),
three groups re-parented at once, a 2000-sample group re-parented every block, a plug-in replaced every block, PERFORMANCE every block,
everything at once: duplicated 0, stale 0, missing 0, exact after the storm, the tone within the fades' bound, identical twice; capacity
reached in 4 cases (waits up to 42.7 ms), the old rules as planted controls caught 4 / 4; 0 allocations. The CP11 transition cases
still 11 / 11 (392 impulse runs, planted 9 / 9).

## 2. Additional validation B - linked modulation whatever the block partition (NEW-061, NEW-062)

**Found:** with links, a note or automation arriving inside a block was seen by a step that began before it; the routes applied the
step computed ahead (up to 31 samples early); a block that computed no step lost the links' offsets.

**Now (MIXER_TRANSITIONS.md s7):** steps on one fixed 32-sample grid of the engine's own sample count; notes, KEY / VELOCITY, gates and
automation stamped with where in the block they came (the player says: `ModEngine::notePos`) and seen from the first step starting at or
after them; synced sources read the song position at the step's end; routes applied at the block's last sample, between the two steps
either side. Unlinked songs: once a block, exactly as before (legacy trace 24,600 / 24,600 identical).

**Results** (`PRV_ONLY=modbuffers`, evidence modbuffers_cp13.txt): (1) linked LFOs, an envelope and a route AMOUNT, with notes and
automation inside blocks, at 44.1 / 48 / 96 kHz, partitions 1, 37, 64, 441, 1000, random 1 - 1024 and 64 / 480 / 17 / 512: **21 / 21
bit-identical** at every grid step (46,537 values); what each block applies equals the grid's two steps in proportion (218,960 block
ends, difference 0). (2) The rendered audio through the Player (its ticks, its 512-sample mixer chunks): equal to the reference with
each chunk's control-rate glide drawn between its ends, to 3.2e-5 over 3,009,600 samples; the glide itself - the defined control-rate
tolerance every modulation has always had - up to 0.058 at a peak of 0.71. (3) An automation lane moving a link's AMOUNT: within the
lane's own reading tolerance (read at each chunk's start, plus a tick). Planted: once a block (0.50 / 0.057), the step ahead applied
as it is (0.052), notes seen by the block's step (0.041) - all caught.

**NEW-062 (owner decision):** found while measuring (3) - automation lanes are read one tick ahead of the playing row and hold at the
line's end through its last tick (the display's position is right). Not changed: correcting it would move every automated song's lanes
by a tick.

## 3. D3 - modulator links move continuous controls only

`modLinkable`: never a switch (SYNC, RETRIG, LOOP, ONE-SHOT), a mode or choice (SHAPE, NOTES FROM, TRACK, STEPS) nor a note choice
(KEY's LOW / HIGH NOTE - automation can still set those); a link to one in a file moves nothing. Both rules are a table built at
program start (no names compared on the audio thread). `PRV_ONLY=modlinks` test 11.

## 4. Priority 1 - moving tracks (item 9, PF-033) - TRACK_ORDER.md

Drag a track's name in the pattern header (a marker shows where; Esc cancels) or MOVE THIS TRACK LEFT / RIGHT on a note's right-click.
Every reference moves with the track (notes and commands in every block, phrases, name, pan, mixer channel with its effects and their
ids, destination, AUTO knobs, automation / modulation / MACRO targets and their "TRACK n" labels, FOLLOWER TRACK / NOTES FROM, the
duck, instruments' output and layer tracks, CV sources, mute / solo, the cursor). Each track keeps its **Paula channel** - its
automatic L / R side and its 8CH GRIT partner (Song::trackChannel; REQUIRED TCHN chunk, v43, only when a channel is kept) - so the
song plays the same: 1.2e-7 against a peak of 0.60 under the default model (8CH GRIT on), 0 in the 8CH GRIT pairing case; planted (the
places' channels) 0.035 / 0.109 caught. The engine's state moves with it: **the same effect instances** (a plug-in keeps its state;
nothing to make afterwards), lines, EQ, modulation - an echo ringing after STOP carries on identically from the new place; 0
allocations. One undo step; undo / redo by the inverse order; moving and moving back saves the same bytes (4 moves, 40 random
orders). Refused while playing. MIDI assignments are per instrument (unaffected). Screenshots:
PW07_arrangement_blocks/poc/item09_track_order/ (before, dragging, after, mixer with AUTO L / R).

## 5. Priority 2 - bounce / resampling, part 1 (PW08, PF-032)

- **Group rendering:** RENDER WAV - STEMS writes a stem per group something is routed into (after its effects and fader, lined up
  with the master): `20 GROUP 1.wav` ... `27 GROUP 8.wav`; the master keeps `19 MASTER.wav`. Test: track 1 + the sends + the group that
  reaches the master add up to the master stem (2.4e-7; planted - the nested group counted too - caught).
- **A bounce through groups:** with MIXER FX, a routed track is taken through the group that reaches the master (nested groups'
  effects and faders too), lined up as the live mix is.
- **Bounce against live playback** (`PRV_ONLY=bouncelive`): the highlighted lines of two tracks with a 300-sample latent plug-in, an
  echo, a send into a return; and the same routed into nested groups with a 700-sample latent plug-in and a -3 dB fader: **identical
  to the live output** (difference 0), the first sound at the same sample after the latency trim, the tails in the bounce (live after
  its end below -90 dB). Planted: no latency trim (0.725 / 0.547), the routed tracks taken before their groups (0.110) - caught.
- Existing and unchanged: the bounce makes a new instrument and leaves the original instruments and every note untouched (D4).

**Remaining for priority 2:** the three explicit bounce modes A / B / C (B: copying the instrument's EQ / FX / plug-in states; C:
replace in place with the scope check), group / track selection for a bounce beyond the highlighted tracks, normalisation and output
format options, a POLAR concept screenshot before the UI changes.

## 6. Regression evidence (Linux x86-64, GCC, idle)

| Suite | Result | Evidence |
|---|---|---|
| CTest, full (41 suites) | **41 / 41** - beta.journeys failed once with files left behind by a run the environment restart had killed ("didn't read back as written"); passed on a clean rerun, idle | ctest_linux_full_cp13.txt (both runs) |
| ui2_test, full | **1807 / 1807 PASSED** (1806 + item 9; D16 DIAGNOSTIC extended) | ui2_test_linux_full_cp13.txt |
| Production Workflow GUI | 116 / 116 | (in the full run) |
| Heritage renders | 152 / 152 unchanged | ctest heritage.baseline |
| Legacy routing render hash | 3c4c1b36663f5659 unchanged | PRV_ONLY=routinglegacy |
| Engine sections | transitions 11 / 11 (planted 9 / 9), transitionstress 8 / 8 (planted 4 / 4), modlinks 11, modbuffers, trackorder, bouncelive (planted 3 / 3), meterhistory | engine.all |
| Files | COMPAT-018 (TCHN), PW08 stems with groups, COMPAT-014 - 017 | files.robustness |

Performance: allocations while processing 0 in every new engine section; the review-A commit's CTest 41 / 41 (ctest_linux_full_cp13_reviewAB.txt).

## 7. Compatibility

Songs that never move a track write no TCHN; songs without links run modulation as before; a song using a new feature is written at
v43 with a REQUIRED chunk, which earlier builds refuse rather than play differently (TCHN tested: older reader refuses, damaged 5 / 5
refused). Stem file names: the master keeps 19; group stems only for routed songs.

## 8. Native validation build (D2) - prepared, not started

PW_NATIVE_VALIDATION_CHECKLIST.md: source (the Checkpoint 13 code commit `75f7b70`), **estimated cost one macOS job of about 35 - 45
minutes** (Mac only, `[mac only]`; no Windows minutes), artifacts (DMG, app, engine-tests-macos, native-gui-macos), the native coverage
(`ctest -L engine` = **19 suites**, not the 41 of the Linux full run; every Checkpoint 12 / 13 engine section is inside engine.all and
files.robustness, so it runs; 9 study / synth suites never run natively), and an owner checklist of 23 steps (rapid routing stress,
irregular-block modulation, real third-party latency changes, CPU and memory, dropouts, real projects, playing latency, moving tracks,
bounces through groups). **Awaiting the owner's explicit approval of the cost before anything is pushed to `integration/**`.** Mac R3
stays the downloadable fallback.

## 9. Requirement progress

PDF items now implemented on Linux include item 9 (moving tracks) and part of item 8 (group stems, bounces through groups, bounce =
live). The PW register (PRODUCTION_WORKFLOW_REGISTER.md) carries every one of the 57 positions (item 19 blank) with its state.

## 10. Risks

- Native: all of the above is Linux-only; CoreAudio timing, real plug-ins' latency changes and the GUI at the owner's screen sizes are
  unverified (checklist).
- Moving tracks is refused while playing (by design this checkpoint; moving the player's state while it plays is a separate change).
- A detached plug-in window is attached back after a move (its place is a slot): no instance changes, but the window closes.
- NEW-062 stays until the owner decides.

## 11. Remaining stages (in the reviewed order)

1. Priority 2 continued: bounce modes A / B / C (D4), bounce scope options, normalisation / format, POLAR concept first.
2. Priority 3: EQ A/B and named presets, MONO / POLY, note-triggered FX envelopes, instrument volume after EQ / FX, instrument-based
   solo, non-destructive note muting, triplets / per-track grids, fill, section jumping, quantised and immediate pattern switching,
   multi-position clone in place, instrument-column editing, keyboard shortcut inventory, focus corrections, REPLACE INSTRUMENT - KEEP
   SETTINGS, Twisted Drum Lab, BUGS & REQUESTS with screenshots / ZIP, configurable storage, COLLECT ALL & SAVE, cloud-compatible
   folders, independently editable song notes, the remaining PDF requirements.

## 12. Owner decisions requested (only what is genuinely needed)

1. **D2 native build:** approve the estimated cost (one macOS job, about 35 - 45 minutes, no Windows) and give permission to push
   `integration/pw-cp13-mac` - or keep waiting.
2. **NEW-062 automation lane timing:** (a) keep as is; (b) correct it for new songs only, an existing song keeping its timing until
   its owner turns the correction on (recommended: b, per the opt-in rule).
3. *(Optional)* label the 9 suites not run natively as `engine` for the native build (about 5 - 8 more macOS minutes).

## 13. Commits

`680f299` review A / B / D3 code · `5d66ec2` review recorded, MIXER_TRANSITIONS, NEW-060 - 062 · `6df9449` item 9 code · `dceee56`
item 9 docs · `75f7b70` PW08 part 1 code · this report and the registers in the following `[skip ci]` commit.
