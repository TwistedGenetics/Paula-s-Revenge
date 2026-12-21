# Paula's Revenge - Production Workflow Programme, Checkpoint 3

20 Dec 2026. Continues Checkpoint 2 under ChatGPT's PW Checkpoint 2 review (provisionally accepted; relayed by the owner; saved word
for word as `docs/tasks/PW_CP2_INDEPENDENT_REVIEW.md`; its decisions are in GOVERNANCE.md's log). **Linux only - nothing here is native
validation. No GitHub Actions build started; nothing merged to main; TASK.md (the Windows task) untouched.**

## Summary
- **Item 1, option B (review s1): implemented.** EXPAND gives the modulation section the whole FX workspace wherever a modulator's
  controls don't all fit beside the effect's knobs (one row, no room, the header alone, or knobs without their graph); a click on a tab
  or ADD there expands too. `< <EFFECT> CONTROLS` in the description row - or folding the section - brings the knobs back. The tab, the
  effect and every value are kept; another effect opens with its knobs; where everything fits, both are shown and nothing expands.
  The LFO graph now shows at 1440 x 940 (its least width 48 units). Validation repeated in place **and expanded** for every built-in
  effect x every modulation tab x 5 sizes: 5 / 5; planted control (no way back) fails 5 / 5.
- **VDC (review s2): implemented.** Every row's first sample is stamped on a 64-bit sample clock in a 4,096-row history; the play line,
  FOLLOW, the sequence list, the arranger, LIVE, lane pads and the break page show the row being **heard** (the clock - delay
  compensation - the device's output latency and buffer - a manual calibration). The scheduling position (`uiLine` etc.) is unchanged
  and still used for recording. The one-tick lead is gone. Right-click SONG shows what delays the line and sets the calibration.
- **Live audition (review s3): implemented.** A sample instrument's keys now go through the selected track's strip (effects, level,
  sends, delay compensation), as a plug-in instrument's already did; **DIRECT AUDITION** (right-click EDIT, KEYS) keeps them out, as
  before. One path per key; the browser preview unchanged; app setting only (songs unchanged).
- **Routing (review s5): isolated prototype** (`Source/engine/RoutingGraph.h`, not used by the app): destinations, 8 groups, pre / post
  sends, loops refused, PDC at every summing point, the compiled graph's lifetime across threads.

## 0. Owner handover of 20 Dec 2026 (deferred appearance) - acknowledged
Read `docs/tasks/*CONTINUATION_AND_DEFERRED_APPEARANCE_2026-12-20.md` (pushed by the owner during this checkpoint; rebased onto, the
governance rows of both kept). Acknowledged: POLAR is the sole active GUI target through Beta 3.1-6; no skin modernisation, palette
or colour-customisation infrastructure and no skin removal now; the deferred programme (POLAR, DARK III SILVER and GRAPHITE, each Modern
/ Heritage; configurable app colours, fixed Heritage panels, hosted editors untouched) waits for its own approval gate after the main
stages. No development time was spent on it. This checkpoint's GUI changes are POLAR-only (IA-040); VDC and live audition are shared,
skin-independent functionality. VDC and live audition were approved for development and validation by the PW CP2 review; they are on
`pw/programme` only and go to independent review before integration into any candidate, as the handover requires.

## 1. Branch and commits
`pw/programme` (rebased onto the owner's `67f1f08`): `e8e1e8e` (item 1 option B), `72d17dc` (VDC, live audition, routing prototype, tests) and the `[skip ci]`
documentation commit after it. Pushes to `pw/**` start no build.

## 2. Item 1 - option B
Implementation: `MixerPage::setFxModsExpanded / layoutModsExpanded`, `fxBackBtn` in the description row; `DeviceModPanel::fullyShown /
expandIfCramped / onExpand`; EXPAND replaces MORE...; a hidden graph counts as "not whole". Screenshots (POLAR, gui_audit):
`docs/design/production-workflow/PW02_polar_interface/poc/item01_modulation/item01_modulation_inplace_vs_expand.png` (FILTER at 1440 x
940, COMPRESSOR at 2056 x 1224) and the full windows for FILTER, COMPRESSOR, VAST at 1440 x 940 / 2056 x 1224.

Validation (`evidence/pw_2026-12-21/ui2_fxLayoutValidation_optionB.txt`), 175 layouts a size (150 with a modulator):

| Window | whole together | expanded (option B), all whole | 
|---|---|---|
| 1024 x 700 | 8 | 167 |
| 1440 x 940 | 8 | 167 |
| 1728 x 1117 | 8 | 167 |
| 2056 x 1224 | 2 | 173 |
| 2560 x 1440 | 69 | 106 |

Each expanded layout is checked: every control and graph whole and inside the section, nothing over anything, the way back present
and naming the effect, tab and effect unchanged, **slot and modulation values identical before, during and after**, the knobs back.

## 3. VDC
- Engine (`Player`): `stampPosition` at each row's first sample (`processRow`), and at STOP; `shownAt (clock)` - newest row heard by
  then; a start not yet heard shows its first row; a per-entry sequence number rejects torn reads (all fields atomics). History:
  4,096 rows = 40 s at the fastest row rate (255 BPM, speed 1), against at most ~2.7 s of compensation at 48 kHz (65,535 samples a
  track plus returns / master) - sized with a wide margin. The 64-bit clock cannot overflow in practice (3 million years at 192 kHz).
- Processor: `audibleClock()` = clock + time since the block (at most one block) - `latencySamples()` - `deviceOutLatency` -
  calibration; `shownPosition()`. Display only: no audio, meter, export or bounce reads it (no double compensation).
- App: `deviceOutLatency` = the device's output latency + its buffer, refreshed on device changes and twice a second. Native: NOT RUN.
- Changes in plug-in latency: the compensated latency changes at once, so the line may step by the change - the audio re-aligns at the
  same moment. Recorded as a behaviour for review.
- Tests: engine `PRV_ONLY=vdc` (row spacing at 125 BPM and after a tempo change to 250, row boundaries to the sample, stop, seek, a
  start not heard yet, a looping block, the history wrapping past 4,096 rows); ui2_test PW item 55: the drawn line reaches the row
  within one block (32 samples) of its sound with no plug-in (8) and with 3,765 samples of latency at the master (19), instrument (10),
  track 1 (19), silent track 2 (19) and return (19) inserts; a 480-sample device + 10 ms calibration moves it by 979 (960 expected);
  **control**: the same history read without compensation leads by ~3,789 (fails the check, as it must).

## 4. Live audition
`Player::directAudition`, `keysTrackNow()`; in the mixer path a key voice is summed into the selected track's strip instead of the dry
bus (an instrument with its own inserts was already routed through them). Measured (added delay, samples, through track 1 / direct):
master 3,765 / 3,765; instrument insert 3,742 / 3,765; track 1 insert 3,765 / 0; track 2 insert 3,765 / 0; return 3,765 / 3,765 - so a
key now waits what the track's notes wait; the direct numbers are the in-run control. Peak through the track = direct (0.212): one
path. A muted selected track: the key goes direct (heard). Mixer groups: when they exist (prototype s5).

## 5. Routing prototype (review s5)
`RoutingGraph.h`: `Graph` (destinations, sends, cycle check, `compile`: Kahn order, arrival per node, delay per edge), `Publisher`
(newest graph published with release; the audio thread acquires and acknowledges its version; only graphs older than the acknowledged
one are freed - no lock, allocation or free on the audio thread). Engine test `PRV_ONLY=routing`: defaults, refusals with reasons, sends
pre / post, a loop through a return refused, PDC (track 100 -> group 50: master total 300 with a 300-sample return, every summing
point aligned), 20,000 graphs published against a reading thread.

## 6. Automated results (Linux; timing suites run with nothing else compiling)
- ui2_test full: **1757 / 1757 PASSED** (`evidence/pw_2026-12-21/ui2_test_linux_full_cp3.txt`).
- ctest: **41 / 41** with the new engine tests (`ctest_linux_full_cp3.txt`); heritage.baseline passed (152 reference renders unchanged).
- ASan + UBSan (GCC 13, Debug -O1): `PRV_ONLY=routing`, `vdc`, `samplereplace`: **0 reports, 0 failed checks**.
- TSan (GCC 13): `PRV_ONLY=routing` (a reading thread against 20,000 publishes): **0 reports**. Planted control `PRV_PLANT_ROUTING=uaf` (freeing a graph the audio thread may hold): **AddressSanitizer heap-use-after-free** reported. Evidence: `sanitizers_cp3.txt`.
- Sections run during development: fxLayoutValidation 5 / 5, deviceMods 64 / 64, fxDeviceStandard 13 / 13, productionWorkflow 66 / 66.

## 7. Next (the review's remaining sections)
- **PERFORMANCE / STUDIO / DIAGNOSTIC** (s4): live input skipping alignment while sequenced tracks stay aligned; optional bypass of
  high-latency plug-ins with consent and restore; effective latency shown; buffer suggestions; DIAGNOSTIC showing both positions and
  per-node latency. Needs the routing graph's per-node arrivals (s5).
- **Routing into production** (s5): 8 mixer inserts, 4 instrument inserts, 8 groups, in the sparse slot ranges; gated format; after
  the prototype's review.
- **Mod-to-mod** (s6, D8): ordered evaluation with dependency checks and cycle refusal; buffer-size consistency test; 32 modulators.
- **Track reorder** (s7, option A), **bounce** (s8, D4: never mutes or replaces notes by itself), **activity indicators** (s9, five
  distinct states: selected / used in the song / used in this block / triggered / sounding - sounding from the voices, not a note-on
  counter).
- The remaining PDF items in the register's order; then one consolidated candidate for independent review before any packaging run.

## 8. Risks
1. Native device latency (CoreAudio / ASIO reports) unverified; the calibration covers the remainder. 2. Keys through the track change
what keys sound like where tracks have effects - intended (review s3) but new to the owner; DIRECT AUDITION restores the old way.
3. VDC readers: recording still uses the scheduling position (deliberately); a later review may want recorded notes placed by what was
heard. 4. The routing prototype is not integrated: the mixer's real PDC is still today's.
