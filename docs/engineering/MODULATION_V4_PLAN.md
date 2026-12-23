# Modulation V4 — audit, migration strategy and staged implementation plan

Status: **PROPOSAL — for ChatGPT's independent review and the owner's authorisation. Nothing here is implemented; Checkpoint 21
continues unchanged.** Direction: `docs/tasks/MOD_V4_DIRECTION_2026-12-23.md`. Reference: `docs/design/modulation-v4/`
(the POC and headless renders of its seven views at 1440 x 940). The POC and the specification are the design; this plan proposes no
alternative interface. Only the HTML was attached; the specification named in the direction did not arrive (decision M-0).

## 1. What the V4 proof of concept specifies (examined view by view)

| View | What it shows / does |
|---|---|
| EDIT | The instrument editor alone (POLAR's own synth page, e.g. TG 101 VCO + MIXER, tabs, HOLD TO PLAY, OUTPUT & KNOBS, PRESETS, CLOSE) - no sequencer, block panel or instrument list - with the modulation dock fixed at the bottom |
| FX | The instrument's insert page as it is in POLAR now (4 slots, the effect's dials) with the same dock at the bottom |
| Dock | `<INSTRUMENT> · MODULATORS`; 9 coloured source tabs LFO 1-5, ENV 1-4 (a count of targets on each); the selected source's graph; LFO: SHAPE (Sine / Triangle / Saw / Square), RATE (1/32 .. 4 bars), PHASE; ENV: ATTACK / DECAY / SUSTAIN / RELEASE; both: TRIGGER (Retrig / Free), POLARITY (Bipolar / Unipolar); the source's TARGETS list (amount, remove); PREVIEW, BYPASS, SOURCES / DESTINATIONS |
| Dials | A coloured ring on a modulated dial shows the swing from the base (source colour; chip L1 / E2; negative and off states); drag the outer ring = depth (-100 .. +100 %), drag the centre = base value; a live dot shows the moving value |
| Right-click | MAP MODULATION SOURCE (9 sources, ticked with their amounts), MAP TO SEQUENCER AUTOMATION LANE, REMOVE ALL PARAMETER MAPPINGS, SHOW SOURCES & DESTINATIONS; a source tab can also be dragged onto a parameter |
| MIXER | The current main mixer, unchanged (fader travel included) |
| MIXER MOD | A separate page: the mixer's own bank of the same 9 sources, its routes table; the main mixer stays as it is |
| MODULATION | Project overview: every instrument with modulation (sources used, destinations), each route editable (SOURCE, DESTINATION, AMOUNT %, ENABLED, REMOVE, + ADD DESTINATION); the mixer bank listed after the instruments |
| VST / AU | The hosted instrument's exposed parameters as rows in Paula (right-click to map); OPEN FLOATING EDITOR; "no Attach or Detach control"; mapping uses Paula's exposed parameter controls, not the plug-in's own right-click menu |
| AUTOMATION | A lane per mapped parameter; "automation changes a parameter's base value; assigned LFOs and envelopes add movement around that base" |

## 2. Audit of the current architecture (pw/programme, 23 Dec 2026)

| Area | Today | Files |
|---|---|---|
| Modulators | One song-wide pool: 32 modulators x 8 routes (D8; 16 in builds before v41). Sources LFO, FOLLOWER, STEPPER, RANDOM, KEY, VELOCITY, MACRO, ENV, MSEG; ModExt (offset, delay / fade, unipolar, one-shot, drawn wave, MSEG points, BYPASS); NOTES FROM (ANY TRACK / TRACK 1-16) per modulator; D8 modulator-to-modulator links with cycle refusal | `engine/ModTypes.h`, `engine/Modulation.*` |
| Targets | Any mixer slot's effect parameter (instrument, track, group, return, master inserts; built-in and hosted effects, a hosted parameter swinging from its picked `base`), track strip VOLUME / SEND A / SEND B, group strip VOLUME / SENDS / BALANCE (GSTR), MACROs, another modulator's controls (MODM). Bound to the effect by `fxId` | `ModTypes.h` (kModStripBase, kModGroupStripBase, kModModBase) |
| Not targets today | A built-in synth's own (EDIT) parameters, a hosted **instrument's** parameters, PAN, instrument VOL / OUT | - |
| Device view | Each effect's LFO 1 / 2, ENV 1 / 2, FOLLOWER, STEP tabs are views onto pool modulators (DeviceMods); the FX page's MODULATE section and "WHOSE NOTES TRIGGER IT?"; item 33's overflow selector; the mixer's MODULATION page | `engine/DeviceMods.*`, `ui/DeviceModPanel.*`, `ui/ModPage.*`, `ui/ModGraph.*` |
| Instrument macros | 4 MACRO knobs per instrument, 4 routes each, onto its own inserts | `InstMacro` |
| Automation | Block lanes (`AutoLane`: POINTS / LINES / CURVES, BYPASS, fxId binding) and the track knobs V / J (LEARN AUTO A / B, REC AUTO). Targets: mixer slots, `kAutoInstrumentBase + instrument` (a built-in or hosted instrument's parameters, ON/OFF), strips, group strips, macros, modulator controls | `engine/Song.h`, `MixerTypes.h`, `ui/AutomationPanel.*` |
| Evaluation | Block rate inside the mixer; notes from the player (retrigger, KEY, VELOCITY) with their position in the block (CP12 review B); the song position for synced rates. Automation sets a control; modulation adds to it | `Modulation.cpp`, `Mixer.cpp`, `Player.cpp` |
| Hosted editors | Embedded in the page (PluginEditorArea) with DETACH / ATTACH / EXPAND (MixerPage, SynthPage); CLAUDE.md rule from the Test Build 5 / Checkpoint 13 reviews: never stretched or rescaled, showing never recreates or resets the processor | `ui/PluginEditorArea.*` |
| Persistence | v41 (ModExt, 17-32), v43 REQUIRED chunks only when used (MODM, GSTR, ...); older readers refuse what they can't play | `SongFile.cpp` |
| In progress | CP21 item 32 (instrument-aware AUTO, keys reaching envelopes) on the current pool | CP21 |

## 3. Reuse and replacement

**Reused** (engine behaviour kept bit-identical): LFO / ENV maths (`modLfoWave`, `modWaveShape`, `modEnvSeconds`, synced rates),
note events with their block position, route semantics (amount, hosted `base`, `fxId` binding), cycle and routing-edge checks
(`linkWouldCycle`, `duckrules::check` for sends), the automation lane engine, parameter descriptors (`FxParamInfo`), POLAR's dials
(the ring is drawn on them; their look is unchanged), the gated chunk framework, undo history, the fault-tolerant plug-in host.

**New**: per-instrument banks (5 LFO + 4 ENV) and a mixer bank, with their routes; evaluation of a bank per instrument, triggered by
that instrument's notes (sequenced on any track, and the keys - item 32's AUTO); new targets (a built-in synth's parameters, a hosted
instrument's exposed parameters by stable parameter ID, PAN); the ring interaction and the unified right-click menu; the dedicated
EDIT / FX windows with the fixed dock; MIXER MOD; the project overview; the VST / AU parameter page; floating-only hosted editors.

**Retired from the POLAR view only when V4 lands** (engine and files keep them; decision M-5): the per-effect device tabs and
MODULATE section, the mixer's MODULATION page (replaced by MIXER MOD), DETACH / ATTACH / EXPAND. Nothing is deleted from the
engine: earlier songs' modulators keep playing exactly as they do.

## 4. Reconciliation

- **Roadmap.** Proposed as a new Beta 4 programme ("Modulation V4"), engine and data first, POLAR interface stages after; it
  supersedes the interface parts of items 1 (the modulation section beside the knobs, concept A), 32 (the "WHOSE NOTES TRIGGER IT?"
  menu) and 33 (the overflow selector) and keeps their engine work. Item 32's engine work in CP21 (instrument-identity triggers, keys
  reaching envelopes) is the trigger path V4's instrument envelopes reuse - CP21 continues as instructed. Nothing else on the roadmap
  is dropped or reordered; the deferred appearance programme is untouched (POLAR only).
- **Numbered owner requirements touched:** 1 (adaptive FX controls - the dock takes the window's bottom; D1 sizing still applies to
  the space above), 5 (the slot menu's automation entries stay), 12 / 13 and the mixer FULL / FADERS work (the main mixer unchanged),
  29 (OUT a new target only if the owner wants it), 32, 33.
- **CLAUDE.md.** Compatible: POLAR only; opt-in per song (no automatic conversion); gated song data; saved choice parameters keep
  their choices; legacy output proven against renders written before the change; heritage DSP untouched; no unused experimental
  controls; help documents only what exists. **Needs an owner policy update before stage 5:** the hosted-editor rule (embed /
  DETACH / ATTACH / EXPAND, Test Build 5 review) - proposed replacement: "A hosted plug-in's editor opens in its own floating window,
  never stretched, cropped or transform-scaled; opening, closing or moving it never recreates, resets or changes its processor."

## 5. Migration strategy

1. **No automatic conversion.** Every existing song opens and plays exactly as now: the song-wide pool, its routes, macros and
   automation keep running in the engine (golden renders written before any V4 change, checked bit-identical on the machine that
   wrote them).
2. **New data gated.** Instrument banks (`IMOD`) and the mixer bank (`MMOD`) are REQUIRED v43 chunks written only by a song that
   uses them; every other song is saved as before and still opens in earlier builds. Hosted parameters are stored by stable
   parameter ID (VST3 / AU parameter ID), with name and index as fallbacks, so a plug-in update can't silently move a route.
3. **Earlier projects' modulators stay visible and editable**: the overview lists them in their own section ("SONG MODULATORS");
   their rings show on the dials they move, in the pool's own style (decision M-4).
4. **Optional per-song conversion** (stage 9, only if the owner wants it): LFO / ENV pool modulators whose routes all reach one
   instrument's parameters move into that instrument's bank (up to 5 LFO / 4 ENV); what can't move is named and stays; a render
   comparison before and after is shown before accepting; one undo step.
5. **Hosted editors:** nothing about them is saved in songs (checked: no attach state in `SongFile.cpp`), so removing ATTACH /
   DETACH needs no migration.

## 6. Stages (each independently testable; each commits separately and keeps legacy renders bit-identical)

| Stage | Content | Tests |
|---|---|---|
| S0 | Baseline: preserve pw.3 (below); golden corpus of earlier songs with pool modulators, macros, automation and hosted parameters; inventory of every compatible parameter (built-in synths, built-in effects, mixer) | goldens written before any change |
| S1 | Data model and persistence: banks, routes (with a per-bank cap, M-7), IMOD / MMOD, new target ranges | file tests: absent when unused, byte-identical round trip, older reader refuses, damaged chunks |
| S2 | Engine: banks per instrument and the mixer bank; instrument-identity triggers (sequenced + keys), held-note counting for ENV release; application to insert parameters, built-in synth parameters, hosted instrument parameters and the mixer (PAN new); automation as base, modulation around it | legacy bit-identical; sources' accuracy; timing equal across buffer sizes 64-1024; overlapping notes on several tracks; ASan / TSan with planted failures; CPU profile with 63 instruments x 9 sources |
| S3 | The dial ring (POLAR): drawing, ring drag = depth, centre drag = base, live value, right-click menu, drag a source onto a dial, keyboard access | ui2: hit zones, drags, menus, undo steps; before / after screenshots |
| S4 | Dedicated EDIT / FX windows with the fixed dock (no sequencer, block panel or instrument list beside it), as the POC | ui2 at 1024 / 1280 / 1440 / 2560; nothing overlapping; D1 sizing above the dock |
| S5 | Hosted instruments: floating editors restored, ATTACH / DETACH / EXPAND removed; the VST / AU parameter page; modulation and lanes by parameter ID | real VST3 test plug-ins and AU checks (never disabled); processor never recreated when an editor opens / closes |
| S6 | MIXER MOD page and the mixer bank; the main mixer untouched | fader travel and FULL / FADERS checks unchanged; routing-edge refusals for sends |
| S7 | Project overview: instruments, mixer, earlier projects' modulators; editable source / destination / amount / enabled; add / remove; jump to the window | ui2 + engine: an edit there equals the same edit on the dial |
| S8 | Automation: right-click to a lane for every compatible parameter, new targets included | lanes on new targets; base + modulation |
| S9 | (Optional, M-4) per-song conversion of earlier modulators | conversion renders within float rounding, refusals named |
| S10 | README / manual / help, owner walkthrough and incremental checklist, DSP-Lab package (rates, envelope times, buffer-size invariance), one consolidated native build when authorised | full Linux regression; native gates |

## 7. Estimate

About 12-15 checkpoint-sized work packages at the programme's current pace (S0 0.5, S1 1, S2 2-3, S3 1.5, S4 2, S5 1.5-2, S6 1,
S7 1, S8 1, S9 1 if wanted, S10 1): roughly two to three weeks of sessions, plus review cycles. Native builds (each only with
approval): one owner preview after S4 (ring, dock, windows), one after S8 (functionally complete), one release-candidate build after
S10 - Mac first, Windows when every Windows gate passes. Testing grows by an estimated 150-250 engine / file checks and 60-100 ui2
checks; automated coverage never shrinks.

## 8. Preserving the last downloadable build

pw.3 (run 51194705217, label beta.3.1-pw.3, integration/pw-cp20a-mac, all native gates passed): its DMG is a GitHub Actions artifact
under the repository's default retention (no retention-days in the workflow). This session cannot download artifacts, push tags or
change retention (the proxy refuses them). **The owner keeps a local copy of the pw.3 DMG before S1 begins**; the branch and commit
stay untouched; every later owner-testing build keeps the previous one as its fallback.

## 9. Owner decisions (genuine; nothing starts before they are answered or the plan is authorised with defaults)

| # | Decision | Proposed default |
|---|---|---|
| M-0 | The V4 specification file: please attach it (only the HTML arrived) | - |
| M-1 | "Dedicated window": the app's main window switching to a full-window EDIT / FX page (as the POC draws it), or a separate OS window | the main window's full page |
| M-2 | Instrument modulators move one value per instrument (all its notes share it), not per voice | one per instrument |
| M-3 | ENV trigger: any note of the instrument on any track, and the keys; release when its last held note ends; FREE = runs without retriggering | as stated |
| M-4 | Earlier projects' pool modulators: shown and editable in the overview and on the dials (recommended); is the optional conversion (S9) wanted? | keep; conversion later if asked |
| M-5 | Retire the per-effect device tabs, MODULATE section and the mixer's MODULATION page from POLAR when V4 lands (engine kept) | retire from POLAR |
| M-6 | The mixer bank's destinations: strips' FADER / PAN / SENDS (as the POC) - also groups, returns, master, and track / group / master insert effects? | strips, groups, returns, master; inserts too |
| M-7 | Routes per bank: a cap (bounded file, CPU and UI) | 64 per bank |
| M-8 | V4 banks carry only LFO and ENV; FOLLOWER, STEPPER, RANDOM, KEY, VELOCITY, MSEG and MACRO stay as earlier projects' pool sources | as stated |
| M-9 | Floating hosted editors: remember position per plug-in; on top of the app window; EXPAND removed with ATTACH / DETACH; the CLAUDE.md rule replaced as in §4 | as stated |
| M-10 | PREVIEW: run the bank while the transport is stopped so the rings move (sound unchanged until notes play) | as stated |
| M-11 | Instrument VOL / OUT / PAN as instrument-bank destinations | OUT and PAN yes, VOL no (VOL drives the effects) |
