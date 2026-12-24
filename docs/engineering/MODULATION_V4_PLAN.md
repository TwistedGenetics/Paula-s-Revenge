# Modulation V4 — engineering plan, revision 2 (23 Dec 2026)

Status: **AUTHORISED (owner, 23 Dec 2026: A-D, no intermediate modulation build) - in progress on `pw/mod-v4`.** Progress (Linux):
- A1 `c986dd5`: one engine class (ModEngineT<N>); ModEngine = the pool, BankEngine = 576 bank slots; pool goldens (927cdce, written
  before) equal.
- A2 `c34b87d`: ModBank (LFO 1-5, ENV 1-4; each source's 8 routes, 64 per bank) held sparsely (BankRef) in Instrument and MixerSettings.
  It is run after the pool; notes and keys trigger an instrument's bank (AUTO); links stay inside a bank; offsets add.
- A3 `4bc9798`: IBNK / MBNK REQUIRED v43 chunks (COMPAT-028).
- A4 part 1 `48cc089`: instrument VOL / OUT / PAN (M-11).
- A4 part 2 `e245d51`: a track's PAN (strip param 3, added; a balance before the mixer).
- A4 part 3 `a572973`: a built-in synth's own parameters by index (`parameterBase` hook; restored when no longer moved).
- A4 part 4 `56f00db`: PURGE UNUSED INSTRUMENTS keeps the banks right (routes and the mixer bank's instrument triggers follow; a bank's route
  keeps the instrument it names). REPLACE - KEEP SETTINGS keeps the instrument's own bank (it's a copy of the instrument).
- pw/programme merged in after PW.5 (C01-C11; `bc0361b`, and again after `ef3b52e`): the PW.5 OUT glide and the M-11 OUT modulation run
  together (modbank 5, gainglide, instworkflow 0 failed); goldens (modgolden) equal.
- A4 part 5 `173d8d2`: EQ points (the EQ pages' channels and each instrument's EQ; FREQ / GAIN / Q on their control scales, gliding across the
  block, redesigned every 32 samples; unmoved = as before, bit for bit), a return's VOLUME / BALANCE and the master's VOLUME. Bank routes only.
  Found and fixed: a track reorder didn't move the banks' routes or their sources' TRACK / NOTES FROM.
- A4 part 6 `b432e08`: a plug-in parameter moved by the pool and a bank - offsets add (the pool alone keeps its last-route rule).
- A4 part 7 `c19c2cc`: REPLACE - KEEP SETTINGS clears the banks' routes on the old source's own parameters (its bank's, the mixer bank's), said in the message.
- A4 part 8 `76ba83f`: automation as the base for a synth parameter modulation moves; let go, back to automation's value.
- A4 part 9 `306684f`: **defect in part 3, found by the new frozen-controls test** - a built-in synth's `parameterBase` returned the setting's
  value (GLIDE 80 ms, clamped to 1) where `setParameter` takes the control's 0..1 position; now the position, choices (modes, switches) never
  moved, and REESE / RAVE / ROM / MORPH / PAD (which had no base) modulatable. The 13 built-ins' control lists are frozen in
  `Tests/data/builtin_param_names.txt` (a change there is a compatibility decision). SUB's SHAPE moved +0.5 = SHAPE 50% set by hand (2.6e-4).
- Tests: modbank 1-13 (the sound against the same settings made by hand; glide vs step; reorder / purge / replace), COMPAT-028 round-trips the
  new targets.
- **Exact checkpoint (23 Dec 2026, night): MOD-V4 A complete** (`306684f`) except hosted parameters by ID, which the plan puts in C. The mapping
  UI for the new targets (names, right-click) is B. Package report: `MOD_V4_A_PACKAGE_REPORT.md` - ctest 42 / 42, heritage 152 / 152,
  ui2_test 1951 / 1951, file tests passed (Linux).
- **MOD-V4 B complete on Linux (23 Dec, night, `a880bce`)** - `MOD_V4_B_PACKAGE_REPORT.md`: BankEdit, right-click MAP MODULATION on every
  eligible control, the dock (opt-in until M-5's proof - the default switch and the device tabs' retirement are D's owner decision), MIXER
  MODULATION, the ring, the fader handle, the overview with SONG MODULATORS; ui2_test 1960 / 1960. Outstanding: MiniBar rings, M-10 PREVIEW.
- C part 1 `4845412`: hosted parameters by ID (routes carry the parameter ID; found again on load / change; missing ones kept, moving
  nothing, said and listed); IBNK / MBNK layout 2.
- **MOD-V4 C complete on Linux (24 Dec, `3973bca`)** - `MOD_V4_C_PACKAGE_REPORT.md`: floating editors only (OPEN PLUG-IN WINDOW, closed
  by hand stays closed, positions remembered, the processor never remade); the exposed-parameter list on the FX and instrument pages (search,
  LEARN, MAP MODULATION by ID, AUTOMATE); lanes by parameter ID (optional LPID, v43 gated); ui2_test 1966 / 1966. The historical editor
  sections run their historical presentation (floatingOnly = false for their run; real VST3 / AU checks kept) instead of the planned rewrite
  of their ~97 references - for the review (report s3).
- **MOD-V4 D complete on Linux (24 Dec, `30ebd67`)** - `MOD_V4_D_PACKAGE_REPORT.md` (the consolidated report): the mixer bars' modulation,
  M-10 PREVIEW, profile.modbank, DSP_LAB_SUBMISSION_MOD_V4.md (modv4dsp), README, MOD_V4_OWNER_WALKTHROUGH.md; ctest 43 / 43 (heritage
  152 / 152), file tests passed, ui2_test 1968 / 1968; native NOT RUN.
- **Exact checkpoint (24 Dec 2026): A-D done on Linux.** Waiting on the owner: the build authorisation (one consolidated Mac candidate,
  PW.5 + MOD-V4, ~55-60 min) and M-5; for the review: partition-independent modulation timing, the historical editor sections (D report s4).

Earlier status: PROPOSAL - nothing was implemented; MOD-V4 A started on the owner's authorisation (the CP21 review's gate). Revision 2 replaces
revision 1 (same file, kept in git at f2cf3b9). Inputs:
- the specification, `docs/design/modulation-v4/MODULATION_V4_SPECIFICATION.md` (M-0: saved word for word);
- the V4 HTML (the visual reference) and its renders;
- the CP21 review's decisions M-1 to M-11 (`docs/tasks/PW_CP21_REVIEW_MOD_V4_2026-12-23.md`), adopted as written below.

The earlier "two to three weeks" is withdrawn: §4 gives hours per package. No interface is redesigned here. POLAR only.

## 1. Decisions adopted (M-0 to M-11, as the review recommends)

| # | Adopted |
|---|---|
| M-0 | The specification is in the repository beside the HTML |
| M-1 | EDIT and FX open as full-window pages inside the main window (no OS windows); returning restores the tracker exactly |
| M-2 | One shared bank per instrument (one value per instrument for all its notes); the synths' voice architecture is not touched |
| M-3 | The instrument's notes on any track, MIDI and the computer keyboard trigger its envelopes; release after its last held note (this is CP21's AUTO path, corrected after the review: §8) |
| M-4 | Existing projects and their modulators preserved and editable; no automatic conversion |
| M-5 | The contextual modulation interface (device tabs, MODULATE section) leaves POLAR only after the dock is proven equivalent |
| M-6 | Mixer bank destinations: tracks, groups, returns, master, faders, pan, sends, EQ and compatible insert parameters (mixer scope) |
| M-7 | 64 routes per bank, subject to the CPU / capacity / memory validation in stage A |
| M-8 | The dock shows LFO 1-5 / ENV 1-4. FOLLOWER, STEPPER, RANDOM, MSEG, MACRO, KEY, VELOCITY stay in the song's existing 32-modulator pool, reached from the overview's own section ("SONG MODULATORS") - the advanced / legacy facility |
| M-9 | Hosted VST3 / AU editors float in their own windows, positions remembered, no ATTACH / DETACH (EXPAND goes with them) |
| M-10 | PREVIEW runs the bank's sources while stopped for the rings' moving markers only: no sound, no saved value changes |
| M-11 | VOL, OUT and PAN are all destinations; VOL stays the drive into the effects, OUT the level after them |

## 2. What is reused unchanged

- **Source DSP.** The bank's sources are the existing `Modulator` type, so every capability the specification asks of LFOs already
  exists and is reused as is:
  - shapes, drawn waveforms, sync / free rates, phase, offset, delay / fade, unipolar / bipolar, retrigger / free and one-shot
    (`modLfoWave`, `modWaveShape`, `ModExt`);
  - ADSR and the MSEG curve editing (`modEnvSeconds`, MSEG points).
- **Notes and gates.** Note stamps within the block (CP12 review B), STOP, permutation, and CP21's instrument note sources (corrected).
- **D8.** Modulator-to-modulator links, `linkWouldCycle`, and the 32-sample grid for linked sets: causal ordering and cycle refusal.
- **Routes.** `ModRoute` semantics (signed amount, a hosted parameter's `base`, `fxId` binding), so effect reorder and save / load stay
  stable.
- **Automation.** The lane engine (POINTS / LINES / CURVES, recording, smoothing), the V / J knobs, and automation as the base value.
- **Interface.** The POLAR dial drawing (PixSlider; the ring is an overlay, the dial's look unchanged), ModGraph (the dock's graph), the
  right-click menu machinery (`knobMenuItems`), and the PANELS / BIG VIEW hiding of the tracker's panels.
- **Hosting.** Its plug-in lifecycle and safeguards, the DETACH floating window (it becomes the only mode), `setParameterAt`,
  `restoreParameter`.
- **Infrastructure.** Gated v43 chunks, undo kinds, the routing graph, PDC, mute / solo and the mixer layout: untouched.

## 3. What is extended, and what is replaced

| Code | Change |
|---|---|
| `Instrument` / `MixerSettings` | + a bank (9 `Modulator`s + up to 64 routes). Measured: `Modulator` 840 B, so 63 fixed banks would grow `Song` from 349 KB to ~825 KB (undo copies, the 512 KB-thread rule) - **banks are stored sparsely** (heap, only on an instrument that has one), inside `Instrument` so they follow its identity through reorder, duplicate, purge and REPLACE - KEEP SETTINGS |
| `ModEngine::run` | Evaluates the pool (unchanged, bit-identical) and then each active bank through the same per-modulator code, a bank's note source being its instrument (M-3) or the mixer bank's explicit trigger (TRACK n / an instrument / ANY) |
| Targets | New: a built-in synth's parameter (its published index, frozen by a test listing every built-in's parameter names), a hosted parameter by **parameter ID** (name / index only as diagnostics, never a silent fallback), instrument VOL / OUT / PAN, mixer PAN, EQ bands (instrument and mixer), return / master strips. Applied at block rate through the existing paths (`setParameterAt` with base + offset; `restoreParameter` when a route goes); routing switches are never targets |
| SongFile | `IBNK` / `MBNK` REQUIRED v43 chunks, only when used |
| PixSlider (POLAR) | The ring overlay: hit zone ring vs centre, signed depth drag, live marker, shown amount; faders get a separate modulation handle |
| Right-click | One MAP MODULATION / automation lane / view / remove menu on every eligible control (dials, faders, fields, EQ, mixer FX), valid operations only |
| Editor | Focused EDIT / FX: the tracker's panels hidden while open (PANELS machinery), the dock fixed at the bottom, restored on close |
| PluginEditorArea | Floating only; ATTACH / DETACH / EXPAND removed; bounds remembered per plug-in instance |
| **Replaced (POLAR view only, after proof, M-5)** | device tabs / MODULATE section; the mixer's MODULATION page (by MIXER MODULATION + the overview's SONG MODULATORS) |
| **Not replaced** | any DSP; the effects' own LFOs and envelopes |

## 4. Work packages (owner policy, 23 Dec 2026: four packages, no per-stage checkpoints)

| Package | Content (stage parts) | Implementation | Testing | Native build | Dependencies / blockers |
|---|---|---|---|---|---|
| **MOD-V4 A - engine and persistence** | goldens first; sparse banks in `Instrument` / the mixer; routes with stable identities; IBNK / MBNK; banks evaluated with the pool's code; instrument / mixer triggers; new targets (built-in synth parameters, VOL / OUT / PAN, mixer PAN, EQ, return / master); automation as base; legacy pool untouched | **8 h** | focused engine / file tests while working; one ctest pass at the end (~20 min) | none | the owner's authorisation to start; nothing else (the CP21 AUTO path is corrected) |
| **MOD-V4 B - POLAR interface** | focused EDIT / FX with the dock; the ring and fader handle; right-click mapping and automation-lane entry on every eligible control; MIXER MODULATION page; project overview with the SONG MODULATORS section; existing appearance kept | **12 h** | ui2 groups for each part; before / after shots; the full ui2 once at the end (~5 min with its build: the suite itself runs in ~2 min) | none | A |
| **MOD-V4 C - hosted plug-ins** | floating editors only (ATTACH / DETACH / EXPAND removed, bounds remembered); exposed-parameter list with search and LEARN; modulation and lanes by parameter ID; missing plug-in / parameter reported | **4 h** | the real VST3 test plug-ins and AU checks (ui2), engine tests for identity | none | A; the CLAUDE.md editor-rule change (decision 2) |
| **MOD-V4 D - consolidated validation** | full regression, compatibility corpus, DSP-Lab package (rates, envelope times, buffer sizes, clicks), CPU / memory at 63 x 9 sources, README / walkthrough, the M-5 retirement once proven, one consolidated report | **3 h** | full suites ~30 min (ctest ~20 min, heritage, ui2 ~2 min, file) plus the DSP-Lab-method measurements ~30 min | **one Mac candidate, ~1 h** (pw.3 took 55 min; 0 billable minutes reported) | A-C; build authorisation |
| | **Total** | **≈ 27 h** (range 23-31) | ≈ 1.5 h | ≈ 1 h | |

What makes up the total:
- **B, 12 h:** three new pages (the focused EDIT / FX with the dock, MIXER MODULATION, the overview) and the ring interaction on every
  POLAR control type.
- **A, 8 h:** mostly the new target kinds and the sparse bank storage. The sources' DSP is reused, not written.

**Fastest owner test:** A + B's instrument parts (focused EDIT / FX, ring, right-click, overview), about 16 h, can go out as an
interim candidate if the owner wants to try the interaction before C. Otherwise one candidate after D.

## 5. Owner decisions still open (genuine)

1. Authorise starting MOD-V4 A (and whether an interim owner test after A + B's instrument parts is wanted).
2. The CLAUDE.md hosted-editor rule, replaced before D1, word for word: "A hosted plug-in's editor opens in its own floating window,
   never stretched, cropped or transform-scaled; opening, closing or moving it never recreates, resets or changes its processor."
3. From CP21, still open: C21-1 (instrument SOLO vs MUTEs) and C21-2 (keys and a TRACK n modulator).

Everything else is decided above, or is an engineering default reported in the package that applies it.

## 6. Roadmap

ROADMAP Beta 4 carries "Modulation V4 overhaul": packages MOD-V4 A-D, plan revision 2, awaiting the owner's authorisation to start. It
absorbs the interface parts of items 1, 32 and 33 and keeps their engine work. Every other roadmap item and requirement stays as it is.

## 7. CP21 gate correction (prerequisite for M-3)

The review's suspected defect was confirmed, together with a second one found while reviewing. Both were corrected at bdd341e
(PRODUCTION_WORKFLOW_CHECKPOINT_21.md, addendum). V4's instrument envelopes use this corrected path.
