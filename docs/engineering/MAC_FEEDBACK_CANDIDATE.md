# Paula's Revenge - Mac feedback candidate (MF-001..MF-006, POLAR; app branding: Twisted Tracker)

14 December 2026. Task: `docs/tasks/MAC_FIXES_2026-12-14.md` (the owner's parallel-session brief, ChatGPT's parallel-development
instruction, the POLAR Mac feature update and `MAC_FEEDBACK_BRIEF.md`). Written by engineering (Claude), which never accepts its own
work: **implemented and tested on Linux (this cloud VM, Xvfb) - not reviewed, not native, not owner-confirmed.** Linux results are
never native validation.

- **Branch** `fix/macos-tb6-feedback`, from `b3.1/checkpoint-7` at `ca931bc` (Test Build 6 + the Windows candidate's work to then).
  **Code** `2ef95d2`. Nothing merged into `b3.1/checkpoint-7` (integration only after the independent compatibility review); nothing
  pushed to an `integration/**` branch; no build made. Windows Candidate 2 (run 49319731886) untouched; TASK.md untouched.
- **Records** (separate from the Windows candidate's): this report; evidence `docs/engineering/evidence/mac_tb6_feedback_2026-12-14/`
  (`before/`, `after/` - the same gui_audit run, `GA_MACFB`, on the code before and after, at 1024 x 700, 1280 x 800, 1440 x 940 and
  2560 x 1440; `poc/` before | after sheets; `ui2/` ui2_test's own shots; the test logs); POLAR-only changes IA-026..IA-031 in
  `INTERFACE_ALIGNMENT_REGISTER.md`.
- **ChatGPT's review (14 Dec 2026, 19:06)**: provisional acceptance for continued validation; its points are answered in s10 (gated
  **v42** for MF-001, the telemetry checked against the engine and under TSan, the Windows branch rechecked, the `[mac only]` workflow
  prepared with its release-safety check). **Owner approval needed:** v42 (s3), the layouts (s5), the build (s9).

## 1. Acceptance register (per item)

| Item | What was asked | What is implemented (POLAR unless said) | Evidence (Linux) | State |
|---|---|---|---|---|
| **MF-001** MORPH FILTER LFO shapes | Sine, triangle, rising / falling ramp, square, S&H; a waveform preview; rate, depth, sync kept; reuse the modulation code; old songs unchanged | The slot's twelfth control **LFO SHAPE** (a setting: never automated or modulated). SINE is the LFO exactly as before (the same call); the others are the ModEngine's waveforms through **one shared function** `modWaveShape` (ModEngine's `modLfoWave` now calls it) at the same phase, carried across a change of shape; the stepped shapes pass a 1 ms corner. S&H: a repeatable sequence after each reset. **A song switch** (`MixerSettings::morphShapeOn`) as D7's TREMOLO GATE: a song from before plays SINE whatever its MORPH's twelfth place holds, kept as saved; a song using a new shape is **gated v42** - earlier builds refuse it (s3). POLAR: `LfoShapeSelector` - a well with three cycles drawn by `modWaveShape`, six keys with each waveform, after LFO DEPTH in the effect's module; other skins: an ordinary LFO SHAPE knob | Legacy: `fx_legacy_hashes` 67 / 67 identical (MORPH's three cases included), `mod_legacy_trace` 24600 / 24600 values identical (all six LFO shapes through the shared function); EngineTest `testMorphLfoShapes`; FileTest COMPAT-010 + COMPAT-001 (the frozen v37 file still re-writes byte for byte); ui2_test MF-001 (4 sizes); `after/after_morph_shape{1..5}_*.png` | Implemented, Linux |
| **MF-002** ALL 16 mixer view | 1-8 \| 9-16 \| ALL 16; all 16 strips with sends and returns scaled to one width; routing, sends, meters, M / S, names, FX access kept; reference 01 the direction | Three mutually exclusive tabs in place of the TRACKS key (more than 8 tracks). ALL: the 16 track strips, both returns and the master side by side at one width; nothing in the mixer settings changes with the view; a narrow strip's name is set smaller rather than cut (SEND A, MASTER). The real app's 2 sends and 2 returns (the concept's 3 sends and EQ-curve bus are not added). Other skins: the TRACKS key and its two views | ui2_test MF-002: tabs exclusive, the shown tracks per view, one width, inside, no overlap, M on track 12 in ALL, the mixer unchanged by switching; strip width **50 px at 1024 x 700, 63 at 1280 x 800, 70 at 1440 x 940, 127 at 2560 x 1440**; `after/after_mixer_all16_*.png` | Implemented, Linux; **layout sign-off pending** |
| **MF-003** BLOCK / SONG illumination | Lit with LOOP's glow / outline while their mode plays, keyboard too; playback unchanged | `Player` publishes its mode (`uiMode`) at every change (`setMode`: SONG, BLOCK, a cued block taking over, STOP); the window lights SONG or BLOCK from it - never from the last click, never both - with LOOP's key kind. LOOP independent. Other skins: unlit as before | ui2_test MF-003 (click, SPACE / SHIFT+SPACE, the player switched without a click, a cued block's take-over, LOOP on with and without playback, stop / restart, MUTATOR and DARK unlit) | Implemented, Linux |
| **MF-004** Live modulation on rotaries | Coloured range arcs, the effective value animated, the original value shown separately, +/- / bipolar, several sources, bypass / removal; actual engine values; no audio-thread allocation / locking, no excess repaint | `MixerEngine` publishes each processed built-in effect's controls as the effect got them (after automation, modulation, MACROs and the clamp) with a block stamp: relaxed stores, no locks, nothing allocated. The FX page's knobs (shared POLAR rotary) draw the routes' combined reach as a violet arc round the dial and the engine's value as a marker on it; the pointer and the magenta arc stay the knob's own value (never written back); automation alone: the marker only; an effect not playing (bypassed, switched off, its instrument silent): the range, no marker. Repaint only when a value moves (as before) | ui2_test MF-004: the range from two LFOs (+0.4, -0.2), the marker equal to the engine's value block after block, the knob and the song unchanged, one bypassed, one removed, FREQ automated, the effect bypassed, the pixels drawn, MUTATOR as before; `after/after_modulated_fx_*.png` | Implemented, Linux (built-in effects; see the audit) |
| **MF-005** High-resolution EQ spectrum | Continuous, log-mapped, fine detail, accurate low end, translucent fill, smooth curves, bands kept; 4096 / 8192 / 16384 evaluated; no interpolation of the old spectrum; CPU and resolution measured; before / after | `SpectrumAnalyser`: Hann, a frame each display frame over the latest N (overlapped ~80 % at 48 kHz), 0 dB = a full-scale sine, power averaged per bin (up quickly, down slower), a column per pixel - several bins: the highest (peak-preserving); under a bin (the low end): the cubic through the real bins round it - then the +4.5 dB / octave tilt as before. **N by rate: 8192 at 44.1 / 48 kHz, 16384 at 88.2 / 96 kHz** (~170 ms window). Drawn as a continuous trace with a restrained translucent fill and the peak hold faint above, behind the EQ's own curves and points (unchanged). The EQ's processing untouched | ui2_test MF-005: 1 kHz at -6 dBFS reads -6.6 dB (Hann scalloping, < 1 dB); **40 / 55 Hz resolved at 8192 and 16384, not at 4096** (peaks found, each within half a bin, >= 3 dB between); silence at the floor; noise finite; resize; **output identical with the analyser running**; MUTATOR as before; the profile (s4); `poc/MF005_eq_spectrum_1440.png` | Implemented, Linux |
| **MF-006** PARAMS modernisation | Rotaries at the 12-unit standard; ADSR graphs; modules; every existing function kept; EQ / FX stay separate; references 02 / 05 | Five modules - **VOLUME ENVELOPE** (its VOL ENVELOPE key the title; the ADSR graph; ATK DEC SUS REL), **FILTER** (OFF LOW HIGH BAND MORE; MODEL, SLOPE; CUT RES AMT KEY DRV MIX CHAR in a row; the filter scope beside them where the width allows), **FILTER ENVELOPE** (graph; four knobs), **PITCH AND TIME** (PITCH, FINE, TUNE TO C, BEAT SYNC, LINES, STRETCH..., KEEP PITCH, SEMI, PHRASES...), **STEREO AND VOLUME** (AMIGA L/R its title key; PAN beside WIDTH MONO / VOL STEEP). The FX page's dial (12 units) - cells shrink together only when the page is too small; a narrow page drops the number boxes' - / + keys (dragged, wheeled or typed, as POLAR's transport boxes). HOLD TO PLAY, RESET ALL, PLUG-IN / MIDI OUT, ON, TRACK, LEARN A / B, CLOSE as before. Nothing added (no synth features, LFOs, EQ or FX here). Other skins: the page as before | ui2_test MF-006 (4 sizes): every control shown, inside the page, nothing overlapping; rotaries at 12 units (11.4 at 1440 x 940); each module holds its controls; the graphs; ATK / CUT mappings, ranges (1 ms .. 10 s), double-click default, LOW / OFF dimming, AMIGA L/R, RESET ALL, PHRASES; MUTATOR and DARK as before; `after/after_params_filter_{off,low}_*.png` | Implemented, Linux; **layout sign-off pending** |
| **MF-007** Spectrum analysers: stale levels and peaks; FILTER spectrum modernised | Decay continues after the last voice, tails kept, the floor reached in silence; the peak hold falls; stale data cleared on an instrument, track or song change, nothing leaking between them; never cleared on a note-off; the FILTER spectrum in the EQ page's rendering (continuous trace, fill, grid, log scale, resolution, decay), the cyan filter curve independent; every analyser audited; deterministic tests; screenshots; decay and CPU measured; no new PRE / POST / DECAY keys | One shared analyser, source and ballistics for every display (s14); the player's taps kept live through tails; POLAR's instrument spectrum as the EQ page's trace | ui2_test MF-007 (121 checks; s14.6); `app.mf007taps` (6, with a control on the previous rule); s14.4 decay table; `mf007_spectrum/` | Implemented, Linux |

**MF-004 audit (rotary destinations).** Built-in effects' controls are moved by modulators, instrument MACROs and automation: done
(the FX page and every effect). PARAMS' controls are not modulation or automation destinations in the engine (only the instrument's
ON / OFF, through LEARN A / B), so their value is the engine's value - nothing live to draw. The mixer strips' VOLUME / SENDS are
destinations, but drawn as faders and bars, not rotaries (unchanged). A plug-in's parameters: its own editor (never overlaid); the app
draws no host rotary for them. The modulation page's and device panels' knobs set modulators; they aren't destinations.

## 2. Tests (Linux x86-64, GCC; this VM - not native)

| Suite | Result |
|---|---|
| ui2_test `macFeedback` (new, 153 checks) | **153 / 153 PASSED** (`ui2_test_macFeedback_linux.txt`) |
| ui2_test, the whole suite (idle machine; `ui2_test_full_linux.txt`) | **1504 / 1504 PASSED** (summary printed; Test Build 6's 1349 and every later check, the 153 new ones included) |
| ctest, the whole suite (idle machine; `ctest_full_linux.txt`) | **39 / 39 passed** (1196 s); **heritage.baseline: 152 cases, 0 changed, 0 missing, largest difference 0**; engine.all, files.robustness, app.* and the profiles included |
| EngineTest `PRV_ONLY=macfb` (MF-001 + the legacy FX hashes) | 0 failed; **67 / 67** renders identical to the effects before WP7 |
| EngineTest `PRV_ONLY=modext` | 0 failed; **legacy modulators 24600 / 24600 values identical**, largest difference 0 |
| FileTest | ALL PASSED (COMPAT-010: v42 gating; COMPAT-001's frozen v37 file reads and re-writes byte for byte) |
| EngineTest `testLiveModTelemetry` (MF-004, review) | 400 / 400 blocks: the published MORPH value equal to the engine's rule (the knob plus the routes in the engine's order, clamped) - the clamp reached 143 times, where the unclamped rule is wrong (the control); SYNC flipped as the engine flips it; FREQ automated 400 / 400; stamped every block; bypassed: no stamp for 20 blocks, stamped again when on |
| ProcessorTest `mf-telemetry` (ctest `app.mftelemetry`, review) | PASS: 960 reads against 1990 blocks on the audio thread - every value in range, stamps never backwards, the marker live, the mode following SONG, a cued block and STOP |

### 2.1 Sanitizers (`sanitizers.txt`)
ASan + UBSan builds (`-fsanitize=address,undefined`): EngineTest `macfb` (MF-001 and the 67 legacy FX renders) and `modext` (the
ModEngine with its legacy trace), FileTest, and ui2_test's `macFeedback` section (153 / 153) - **0 sanitizer reports in each**. The
planted control (the same flags) reported both a UBSan signed overflow and an ASan heap-buffer-overflow. (These ran at `2ef95d2`; the
v42 change, `49c17d8`, was not re-run under ASan.)

**ThreadSanitizer (review)** on the new cross-thread display values (`Player::uiMode`, `MixerEngine::uiFxEff` / `uiFxEffAt` /
`uiBlocks`; relaxed atomics, no locks, nothing allocated): `prv_processor_test mf-telemetry` (ctest `app.mftelemetry`) - the audio
thread renders a song whose MORPH is LFO-modulated and automated while the test reads every published value as the knobs and the
SONG / BLOCK keys do (no lock) and starts, cues and stops playback under the lock: **0 TSan reports**, every check passed. Planted
control (`PRV_PLANT_RACE=1`: the MORPH's own control edited without the lock while it plays): **1 report** (a data race,
`MixerEngine::runInserts`), so the check can fail. A first control - reading the player's mode without the lock - gave no report: every
mode change in that test is made on the reading thread, so it was no race; it was replaced (`2e3ef10`) and is kept in the evidence.

## 3. Compatibility (MF-001) - gated v42 (ChatGPT's review: older builds must not silently play it wrong)

The LFO SHAPE is the MORPH's twelfth control, saved where every effect's controls are, and works only in a song that has switched LFO
SHAPEs on (`MixerSettings::morphShapeOn`, as D7's GATE) - so a song from before, whatever its twelfth place holds (the frozen test song
`golden_v37.prv` has 0.3125 there), plays SINE as it did and its file re-writes byte for byte (COMPAT-001).

| | v41 with a new bit (the first proposal) | **gated v42 (implemented)** |
|---|---|---|
| A song using a new shape, opened in Test Build 6 (reads up to v41) | **opens and plays SINE - silently wrong** | **refused: "This song was saved by a newer version."** |
| Opened in Test Build 5 or earlier | refused (newer than v40) | refused |
| Every other song (no new shape) | as before | as before (only such a song is v42: the gated rule) |
| What a v42 file holds | - | v41's layout and records, plus the switches byte's bit 4 (read only in v42; a v41 file with the bit set keeps shapes off) |

So a song is **v42 only when it has LFO SHAPEs switched on and a MORPH playing one other than SINE**; it may hold v41 data too (a GATE,
modulators 17-32...), read back whole. v42 is not reserved by any unapproved proposal (searched: the TB6 reviews kept the capacity
increase inside v41; PF-007 / PF-013 hold no version). FileTest COMPAT-010 covers each case; the two existing newer-file checks now use
one past this build's version (v43). **A new song format version: the owner's approval before packaging.**

## 4. Performance (this VM; one core of two; environment-sensitive - reported, never judged)

**MF-005 analyser** (one analysis = window, FFT, averaging and 1200 columns; ~30 a second; the chosen size marked):

| Rate | N | Bin | Window | ms / analysis | % of a core at 30 / s |
|---|---|---|---|---|---|
| 44.1 kHz | 4096 | 10.77 Hz | 93 ms | 0.196 | 0.59 |
| 44.1 kHz | **8192** | 5.38 Hz | 186 ms | 0.325 | 0.97 |
| 44.1 kHz | 16384 | 2.69 Hz | 372 ms | 0.510 | 1.53 |
| 48 kHz | 4096 | 11.72 Hz | 85 ms | 0.184 | 0.55 |
| 48 kHz | **8192** | 5.86 Hz | 171 ms | 0.325 | 0.97 |
| 48 kHz | 16384 | 2.93 Hz | 341 ms | 0.541 | 1.62 |
| 96 kHz | 4096 | 23.44 Hz | 43 ms | 0.165 | 0.49 |
| 96 kHz | 8192 | 11.72 Hz | 85 ms | 0.322 | 0.97 |
| 96 kHz | **16384** | 5.86 Hz | 171 ms | 0.485 | 1.45 |

Why these: 4096 cannot resolve two low tones 15 Hz apart (40 / 55 Hz: its two "peaks" are 35 and 61 Hz - an artefact of both tones
sharing bins); 8192 resolves them at 44.1 / 48 kHz with a ~170 ms window (the spectrum still follows a beat); 16384 at 48 kHz
resolves finer but doubles the window to 341 ms (a sluggish display) for ~1.6 % of a core. At 96 kHz, 16384 gives the same 5.86 Hz
bins and 171 ms. The previous analyser: 4096 with a 1/6-octave average per column (and a naive double-precision FFT allocating per
call). The native profile comes from the next native run's ui2_test log (the same lines).

**MF-004:** per processed built-in effect, 12 relaxed atomic stores and one stamp per audio block (no allocation, no lock); the UI
reads them at 30 frames a second while the effect page is up, repainting a knob only when its value moves. **MF-003:** one relaxed
store per mode change. **MF-006 / MF-002:** layout only.

## 5. Screenshots

`evidence/mac_tb6_feedback_2026-12-14/`: `before/before_*` and `after/after_*` for the transport (SONG, BLOCK), the mixer (1-8,
9-16, after: ALL 16), PARAMS (filter OFF, LOW), the EQ page and its graph fed one test signal (two tones 5 Hz apart at 50 / 55 Hz -
unresolvable by any of these sizes, on purpose the same input - plus 110 Hz, 440 Hz, 2.5 kHz, 9 kHz and noise), the MORPH page (after:
each shape) and a modulated MORPH (two routes) - each at the four sizes. `poc/`: before | after sheets at 1440 (and PARAMS at 1024).
Linux renders by the app's own drawing, not native screenshots: the native GUI step's images come with the next native run.

**Minimum viewports.** ALL 16: every strip legible from 1024 x 700 (50 px, names set smaller to fit); full detail from 1280 x 800.
PARAMS: the 12-unit dial from 1280 x 800 (1440 x 940: 11.4 units - the cells shrink 5 % to fit the page's width); at 1024 x 700 the
cells are at the dial standard of that size's UI unit and the number boxes lose their - / + keys.

## 6. Shared code and Windows

**Rechecked for the review** against the latest Windows branch (b3.1/checkpoint-7 at `548e371`, unchanged since; evidence
`windows_recheck_548e371.txt`): their two commits since `ca931bc` (`f4bd394` corrections, `548e371` Candidate 2's results) touch no
source file; two files overlap - `tools/gui_audit/ui2_test.cpp` (their NEW-054 wait in TB7; this candidate's `macFeedback` section) and
`CMakeLists.txt` (their ASIO `iasiodrv.h` pin; this candidate's `app.mftelemetry` test). A local trial merge (`2e3ef10` + `548e371`;
deleted, nothing pushed) **merges without conflict and builds**; on it, Linux (not native): **ui2_test 1504 / 1504** (their 1351 + this
candidate's 153) and **ctest 40 / 40**. Their `build.yml` (5 lines, reporting) is what the `[mac only]` proposal (s9) is written against. Integration still waits for the independent compatibility review. What is shared (compiled into
the Windows app and tests too):

| Change | Windows implication | Regression requirement at integration |
|---|---|---|
| `Player::setMode` / `uiMode` | None in sound; one atomic | ctest (heritage 152, engine) on Windows |
| `modWaveShape` (Modulation.cpp) | ModEngine's LFOs through it | `mod_legacy_trace` (Linux reference) + the cross-platform tolerance check |
| MORPH LFO SHAPE (StudioFx2, MixerTypes) | SINE path unchanged; MORPH has 12 controls (was 11): any Windows check counting controls sees one more | The legacy FX hashes judge only on Linux / GCC (NEW-052): on Windows, the `fxtol` cross-platform comparison of the MORPH cases |
| `morphShapeOn`; song format **v42** (gated; Song, SongFile, Mixer) | Songs: as s3 - a Windows build of `b3.1/checkpoint-7` without this candidate refuses a v42 song | FileTest on Windows |
| `MixerEngine::uiFxEff` / `uiFxEffAt` (+12 KB of atomics) | Display only | ctest app.* timing tests (idle) |
| `AudioTap::kSize` 8192 -> 32768 (two taps, +192 KB in the Player, heap) | Display only | None beyond ctest |
| `PixSlider` rotary: range arc, marker, text fit | POLAR knobs everywhere (FX page too): a too-long name / value is set smaller instead of overflowing | ui2_test's POLAR FX checks (TB11 etc.) natively |
| ui2_test `macFeedback` (153 checks) runs in the native GUI step on both platforms | POLAR layout at four sizes: Windows' fonts may differ (NEW-043's lesson: margins) | Read its lines in both native logs |

## 7. Limitations and outstanding

- **Not native, not reviewed, not owner-confirmed.** Native checks (macOS: Retina, the analyser's CPU, the layouts in the native GUI
  step) need a native run - **not made** (owner approval of its scope first; s9).
- **Owner layout sign-off** on the ALL 16 and PARAMS proof-of-concept (the brief: before final layout acceptance).
- MF-001: song format **v42** (gated) - the owner's approval before packaging (s3).
- MF-004 covers the built-in effects' rotaries; the strips' VOLUME / SEND modulation is not drawn (faders / bars, not rotaries).
- MF-006: the filter scope is in the FILTER module only where it has the width (1440 x 940: beside the knobs; 1024 / 1280: the strip
  under the page shows the same curve).
- Registers: MF-001..MF-006 are recorded here; their entries in `paula_beta_feedback.json` (generated registers) are proposed for the
  integration with `b3.1/checkpoint-7` to avoid colliding with the Windows session's register edits.
- Sanitizers: ASan + UBSan on the engine, file and the new ui2 checks (0 reports, at `2ef95d2`; v42 not re-run under ASan); TSan on the
  new telemetry (0 reports; its control reports). Not the whole ui2_test or every ctest suite under sanitizers (s2.1).

## 8. Owner testing checklist (incremental: only what is new or changed; POLAR)

| # | What's new | Do | Expected |
|---|---|---|---|
| 1 | SONG / BLOCK lit (MF-003) | Click SONG, then BLOCK; press SPACE, SHIFT+SPACE; STOP; turn LOOP on with a marked loop | The key of the mode playing glows like LOOP; never both; STOP: neither; LOOP lit on its own |
| 2 | MORPH LFO SHAPE (MF-001) | A MORPH FILTER on a track with LFO DEPTH up; click each of the six shape keys while it plays; UNDO | The preview shows the shape; the sound follows (SINE as before); UNDO goes back a shape at a time |
| 3 | Songs old and new (MF-001) | Open a song saved before this build that uses MORPH; then save a song with a MORPH on SAW UP and open it in Test Build 6 | The old song plays exactly as before (its selector SINE); Test Build 6 refuses the new song ("saved by a newer version") - never plays it wrong |
| 4 | ALL 16 (MF-002) | A 16-track song: MIXER, the tabs 1-8, 9-16, ALL 16; mute / solo / fader / pan / sends / an insert in ALL 16 | All 16 strips with SEND A, SEND B, MASTER at one width; each control works as in 1-8 / 9-16 |
| 5 | Live modulation (MF-004) | An LFO (MODULATION) on a MORPH's MORPH and FREQ; play | A violet arc round each knob shows the reach; a dot moves where the sound is; the knob's own pointer stays where you set it |
| 6 | EQ spectrum (MF-005) | An instrument's EQ page while a bassy break plays | A fine continuous spectrum with low notes separated; the EQ points, curves and sound as before |
| 7 | PARAMS (MF-006) | PARAMS of a sample instrument: each knob, the filter types, TUNE TO C, BEAT SYNC, KEEP PITCH, PHRASES, AMIGA L/R, RESET ALL, LEARN A / B | Every control as before, now as knobs in modules with ADSR graphs; values and UNDO as before |
| 8 | Sizes | Repeat 4 and 7 at a small window and full screen (Retina) | Nothing cut or overlapping; text readable |

## 9. Build scope - approved (option B) and made: run 49382975310 (s11)

One consolidated **Mac** test build of this candidate (owner-testing; the previous Test Build 6 kept as the fallback). The workflow
builds Mac and Windows on an `integration/**` push; it can skip macOS (`[windows only]`) but has no way to skip Windows. Options:
- **A** - an `integration/mac-feedback-1` push as it is: Mac and Windows both build (Windows minutes too; Windows not for distribution
  from it).
- **B** - the prepared `[mac only]` workflow change first (the Windows job skipped on an integration push whose newest commit says
  `[mac only]`, the mirror of `[windows only]`): Mac only. Prepared against the Windows branch's workflow (`548e371`):
  `docs/tasks/MAC_FEEDBACK_MAC_ONLY_WORKFLOW_PROPOSAL.diff` (actionlint 0). **It cannot bypass release validation**, checked by
  `tools/ci/check_platform_markers.py`, which evaluates the workflow's own job conditions for every kind of run and marker
  (`evidence/.../platform_markers_check.txt`): main, release/**, tags, pull requests and manual runs build both platforms whatever the
  message says; a marker only skips the other platform on an integration branch, never both (both markers: Windows still builds); the
  release job runs on main only and needs both jobs passed (no `always()`). Its planted control - the same change without the
  integration-branch guard - fails 4 checks. This changes the build workflow (the Windows candidate's area): **applied only with the
  owner's approval.**
Not before the Windows session has finished with Candidate 2's run (it has: 49319731886 completed) and its own pushes are in.

## 10. ChatGPT's review (14 Dec 2026, 19:06) - answered

| Review point | Done | Where |
|---|---|---|
| MF-001: older builds must not silently play new MORPH shapes; v42 against the v41 bit | **Gated v42** (`49c17d8`): Test Build 6 refuses such a song instead of playing SINE; every other song as before | s3; FileTest COMPAT-010 |
| Keep the EQ analyser configuration | Unchanged: 8192 points at 44.1 / 48 kHz, 16384 at 88.2 / 96 kHz | s4 |
| Keep the mixer routing and the two send returns | ALL 16 is a view: both returns and the master shown with the tracks; ui2 checks at four sizes that switching views changes no slot's type or bypass and no track's two sends (level, pre / post) | s1 MF-002; ui2 macFeedback |
| ALL 16 and PARAMS screenshots for layout acceptance | The implementation at 1024 x 700, 1280 x 800, 1440 x 940, 2560 x 1440 (Linux renders; native images come with the build) | s5; `evidence/.../after/` |
| Live modulation indicators against the engine's values | EngineTest `testLiveModTelemetry`: 400 / 400 blocks equal to the engine's rule, clamp, SYNC, automation, bypass | s2 |
| Concurrency and TSan for the new telemetry | TSan 0 reports; planted control 1 report | s2.1; `sanitizers.txt` |
| Recheck with the latest Windows branch | `548e371`: clean trial merge; Linux ui2_test 1504 / 1504, ctest 40 / 40 | s6 |
| Prepare the `[mac only]` workflow | Diff against `548e371`'s workflow, actionlint 0 - not applied (owner approval) | s9 |
| Markers can't bypass full release validation | `tools/ci/check_platform_markers.py` on the workflow's own conditions: all hold; planted unsafe variant: 4 failures | s9; `platform_markers_check.txt` |

## 11. Mac feedback testing build - run 49382975310 (owner-authorised 14 Dec 2026 20:16; `docs/tasks/MAC_FEEDBACK_CANDIDATE_APPROVAL.md`)

The one owner-authorised Mac-only validation and packaging run. Described as an **owner-testing build**: the independent review
accepted the candidate's Linux results; the native results below have not been reviewed yet.

- Branch `integration/mac-feedback-1` at `f674ff3` = the approved `1bdc359` + the `[mac only]` workflow commit (option B). macOS job
  only; **the Windows job skipped** (the marker working as designed). Run green, 27 min (20:17-20:44 UTC).
- **Mandatory macOS gates - all passed (native, macos-latest runner):**

| Gate | Result |
|---|---|
| Build (universal) | passed |
| Engine tests (`ctest -L engine`) | **17 / 17 passed** - incl. `files.robustness` (the whole FileTest: COMPAT-010, gated v42), `engine.all` (MF-001 `testMorphLfoShapes`, MF-004 `testLiveModTelemetry`, the legacy FX cases judged by the cross-platform tolerance - the Linux hashes NOT JUDGED here, NEW-052), `heritage.baseline` |
| Sign | ad-hoc (no Developer ID secrets - as every earlier test build) |
| Check the app starts | passed |
| Package (zip) and disk image | `hdiutil verify`: checksum VALID |
| Native GUI (`ui2_test`) | **1515 / 1515 PASSED**, exit status 0 (the summary printed; the 153 `macFeedback` checks included; 11 more than Linux: the Apple AU checks) |

- **Not run natively:** `app.mftelemetry` (the telemetry concurrency stress) - registered without a ctest label, so the `-L engine`
  step did not select it (**NOT RUN** on macOS - never counted as a pass). Its Linux and TSan results stand (s2.1). Corrected on
  `fix/macos-tb6-feedback` (labelled `engine;quick`, `ctest -N -L engine` now lists it) for the next native run; no build made for it.
- **Profile (environment-sensitive, reported, never judged)** - `evidence/.../native_run_49382975310/lock-profile.txt`: profile 13 / 13
  passed; the voice matrix 96 rows, **0 missed blocks**; MORPH FILTER 0.29 % of real time at 48 kHz / 256 with smoothing (0.287 off).
- **Packages (artifacts of this run only; download from the run page; not opened or installed by this session):**
  - `TwistedTracker-macOS-DMG` - `TwistedTracker-macOS.dmg`, 60,251,373 bytes, SHA-256 `04172d7c32d99b3963444ada8eda47fa2ba3952b27696b85a2d416caa3719e50`
  - `TwistedTracker-macOS` - the zip, SHA-256 `4f3dd4bce08e16a003babf571d60df5207edf7a8505f5edad51d7dbf60ab343b`
  - `native-gui-macos` (ui2_test's log and the native screenshots, the new section's included), `engine-tests-macos`
- **Fallback:** Test Build 6 stays as it was - its packages are the artifacts of its own run, 49193381669; this run wrote only its own.
- Owner testing: the 8-step checklist in s8.


## 12. R2 - the owner's visual corrections (MF-002, MF-006) and the sequencer's 16 tracks (14 Dec 2026, evening)

The owner rejected MF-006's look ("the previous interface with miniature knobs") and reported a dark band on the ALL 16 fader caps;
ChatGPT's combined instruction is in the task record. The owner also asked for the sequencer's 16 tracks (21:09) - a proof of
concept, then (22:46) 16 CH beside the side panels and FULL at the window's width, both into the build - and chose PARAMS beside the
side panels (22:41: the instruments in view). One work package, one build (the owner's choice 21:03: after these corrections).
MF-002 and MF-006 stay visually unaccepted until the owner accepts the screenshots. Linux renders of the app (Xvfb); the native Mac
images come with the build.

### 12.1 MF-002 - the dark band on the ALL 16 fader caps: the cause, from the code

`FaderMeter::paint` (POLAR / MUTATOR) draws `modern::paint::fader` in the strip's left half, then the meter in the right half. The
fader's cap is a fixed 30 x 44 units, centred on the channel; the channel sits in the room right of the dB scale (at least 34 units).
In ALL 16 the strip's fader half is ~38 px at 1440 x 940, so the cap ran ~15 px into the meter's column - and the meter's plate (black at
55%), painted after it, darkened the cap's right third: the band. The cap also covered the scale's marks (the 0 dash touched it). Not
clipping, gradients or scaling sums: bounds and drawing order. Measured in 1-8 too: 1 px into the plate from 1280 x 800 up (invisible),
**7 px at 1024 x 700** (the same defect, smaller).

**Correction** (one fader component for every view; `modern::paint::faderFit`, `fader (... fit)`): a fader whose cap clears the meter's
plate (within the 1.5 units 1-8 / 9-16 always touched it by) and its marks is drawn exactly as before; otherwise its room ends 3 units
before the meter's plate and the cap, channel and scale shrink together (fit = room / 68 units), the cap keeping its proportions,
metal finish and cyan line; the scale's numbers a size smaller (not under 8 units), only the 0 where they don't all fit; every mark
drawn. All 19 strips (16 tracks, SEND A, SEND B, MASTER) at one fit: 0.39 (1024 x 700), 0.52 (1280 x 800), 0.51 (1440 x 940), 0.61
(2560 x 1440). Routing, gain mapping, automation, sends, the meters and DSP untouched.

### 12.2 MF-006 - PARAMS rebuilt to the approved concept (02)

Modules with a header (lamp, title left, keys right) on a dark plate with a lit outline; the concept's knob (`PixSlider::nameBelow`:
dial, then name, then value; the arc in the module's colour with a glow; a lit pointer on a metal face; MF-004's modulation arcs kept)
- CUT, RES and VOL large; ADSR graphs as curves with points, a soft fill and a faint grid; the filter's spectrum display across the top
where the page has the height. FILTER (TYPE keys; MODEL and SLOPE in its header; seven knobs) | FILTER ENVELOPE; VOLUME (VOL WIDTH
MONO PAN; STEEP over MONO, AMIGA L/R over PAN) | VOL ENVELOPE (its ON key the title) | PITCH AND TIME. Every function kept (the same
controls: ranges, defaults, undo, keys); EQ and FX on their own pages; nothing of the concept's EQ / LFO / MOD rows added. Beside the
side panels (owner, 22:41; PANELS off: the window's width); the knobs as large as that room allows, names and values never under 17
units, the chrome tightened a little only at 1024 x 700. The FX page's knob is unchanged (IA-032).

| Size (beside the panels) | Knobs (medium / large) against the rejected 12-unit dial | Of the concept's size | Names, values |
|---|---|---|---|
| 1024 x 700 | 1.37x / 1.77x | 59% | 17 units |
| 1280 x 800 | 1.35x / 1.75x | 73% | 17 units |
| 1440 x 940 | 1.29x / 1.67x | 75% | 17 units |
| 2560 x 1440 | 1.96x / 2.53x | 112% | 18.4 units |

### 12.3 The sequencer's 16 tracks (owner's requests; POLAR)

1-8 | 9-16 | 16 CH | FULL in the transport row. **16 CH**: every track beside the side panels (the instruments in view to pick
from): note and instrument, the effect columns folded to a dot, a slim gutter and meter, the headers' numbers - the text 0.98x today's
8-track view at 1440 x 940 and 2560 x 1440, 0.86x at 1280 x 800; **at 1024 x 700 there is no room for note and instrument beside the
panels: the note alone** (the instrument in 1-8 / 9-16 / FULL). **FULL**: every track at the window's width (the panels folded, as the
mixer's ALL 16): the text 1.0x (1024), 1.2x (1280), 1.36x (1440), 1.25x (2560) today's 8-track view. The cursor on note and
instrument; 1-8 / 9-16, BIG VIEW and the other skins as before.

### 12.4 Screenshots (evidence/mac_tb6_feedback_2026-12-14/r2_visual_corrections/)

`comparisons/` - concept / rejected / corrected sheets (PARAMS 1440 and 2560, ALL 16 1440, the caps 3x close-up, SEND A / SEND B /
MASTER at the four sizes); `params/`, `mixer/`, `sequencer/` - every view at 1024 x 700, 1280 x 800, 1440 x 940 and 2560 x 1440.

### 12.5 Regression (Linux, this VM - not native; `r2_visual_corrections/regression.txt`)

- ui2_test, full, idle: **1562 / 1562 PASSED** (the Mac feedback section 211 / 211: the faders read back as drawn - 1-8 / 9-16 at full size
  from 1280 x 800, every ALL 16 cap clear of its meter and marks at one fit; PARAMS beside the panels, every control inside its module,
  nothing overlapping, the modules filling 94-96% of the page, knobs and text as in 12.2, PANELS off never smaller; 16 CH and FULL as in
  12.3, the cursor on note and instrument; the other skins as before). The bank-bar checks of 16 tracks in POLAR now expect four keys
  (1-8, 9-16, 16 CH, FULL - the owner's request); MUTATOR and DARK two, as before. A first full run ended with SIGSEGV inside
  `juce::AlertWindow` (no screen list): Xvfb and its window manager had stopped during a long wait; restarted, the run above.
- ctest, full, -j1, idle: **40 / 40** (heritage 152 renders unchanged; the 67 legacy FX cases; app.mftelemetry). No engine or DSP file
  changed in R2; song format, v42 and slice points untouched.

### 12.6 Owner testing checklist for this build (only what is new since run 49382975310; POLAR)

| # | What's new | Do | Expected |
|---|---|---|---|
| 1 | Fader caps (MF-002) | MIXER, 16 tracks: 1-8, 9-16, then ALL 16; look at the caps of the tracks, SEND A, SEND B, MASTER | ALL 16: every cap whole (metal, cyan line), no dark band, a gap to its meter and its 0 mark; all 19 the same size. 1-8 / 9-16 as before |
| 2 | PARAMS (MF-006) | An instrument's PARAMS: each knob, the filter types, MODEL, SLOPE, STEEP, AMIGA L/R, TUNE TO C, BEAT SYNC, STRETCH..., KEEP PITCH, PHRASES, RESET ALL, LEARN A / B, HOLD TO PLAY | The concept's modules beside the side panels; knobs larger, names and values readable; every control as before |
| 3 | PARAMS graphs | Move ATK / DEC / SUS / REL of both envelopes; turn the filter OFF and LOW | The curves follow with their points; the filter envelope dims with the filter OFF |
| 4 | PARAMS with PANELS off | PANELS off on PARAMS, then on | The page takes the width (larger knobs; the spectrum band where there's height), then back beside the panels |
| 5 | Sequencer 16 CH | 16 tracks; press 16 CH; pick another instrument in INSTRUMENTS; enter notes on tracks 10-16 | All 16 tracks beside the panels; note and instrument (a small window: the note alone); entering and the cursor work |
| 6 | Sequencer FULL | Press FULL, then 1-8 | All 16 tracks across the window, larger text; the panels fold, then come back with 1-8 |

## 13. Mac feedback testing build R2 - run 49418381697 (the owner's choice 14 Dec 2026 21:03: one Mac-only build after the corrections)

An **owner-testing build**: the R2 corrections have not had the independent review yet. `integration/mac-feedback-2` at `6506819`
(`fix/macos-tb6-feedback`; the tip marked `[mac only]`): macOS job only, the Windows job skipped. Run green, 27 min (23:20-23:47 UTC).

| Mandatory macOS gate (native, macos-latest) | Result |
|---|---|
| Build (universal) | passed |
| Engine tests (`ctest -L engine`) | **18 / 18** - now with `app.mftelemetry` natively (labelled at `30cb98e`), `files.robustness`, `engine.all`, `heritage.baseline` |
| Sign | ad-hoc (no Developer ID secrets - as every earlier test build) |
| Check the app starts | passed |
| Package and disk image | `hdiutil verify`: checksum VALID |
| Native GUI (`ui2_test`) | **1573 / 1573 PASSED**, exit status 0 (the summary printed) |

- Profile (environment-sensitive, never judged): `evidence/.../native_run_49418381697/lock-profile.txt`.
- Packages (artifacts of this run; not opened or installed by this session): `TwistedTracker-macOS-DMG` - `TwistedTracker-macOS.dmg`,
  60,283,864 bytes, SHA-256 `aa780a0168569a37bc8d9bce6df54c7d5eb57086c9ff571a90f3ae23df0fba51`; `native-gui-macos` (the native screenshots).
- Fallbacks kept: the first Mac feedback build (run 49382975310) and Test Build 6 (run 49193381669) - this run wrote only its own artifacts.
- Owner testing: the checklist in 12.6. MF-002 and MF-006 stay visually unaccepted until the owner accepts them.


## 14. MF-007 - spectrum analysers held their last frame; the FILTER spectrum modernised (owner, 15 Dec 2026 00:23 and 00:25)

One consolidated correction (IA-035). No build started for it: it goes into the next authorised Mac testing candidate.

### 14.1 What the owner saw and why (from the code)

Spectrum levels and peak marks stayed on screen after an instrument stopped, on the FILTER spectrum and the EQ pages. Five causes:

1. **The frame froze.** `Spectrum::tick` and `EqGraph::tick` returned early when the tap had nothing new ("stopped: it stays as it
   was"), so the last frame - its columns and its peak marks - stayed indefinitely.
2. **Tails never arrived.** The player wrote its taps only while the song played, a jam voice sounded or a note was held
   (`tapsLive`). After STOP or the last voice the taps stopped at once, so a release, delay or reverb tail was never analysed.
3. **Leaks on a switch.** The EQ page didn't reset the analyser's power average when its instrument or track changed.
4. **A shared tap.** The instrument tap is shared. A display that came back after another display had used it analysed that
   other source's samples.
5. **A song load cleared nothing.** The displays kept the old song's frame.

### 14.2 The correction

- **One analyser, one source, one set of ballistics for every display** (`SpectrumAnalyser.h`). These are the EQ page's (MF-005,
  unchanged): FFT 8192 at 44.1 / 48 kHz (16384 at 88.2 / 96 kHz), Hann, power averaging, a column per pixel, +4.5 dB/oct tilt.
  - `SpectrumSource` takes only the tap's new samples. With nothing new, it moves the history on into silence at the real rate
    (silence that arrives as samples counts as silence).
  - `SpectrumBallistics`: up at once, down 1.2 dB a frame, the peak hold 45 frames (1.5 s) then 0.6 dB a frame, never under the
    floor. These are the EQ page's values, now shared, so every display decays the same way.
  - Displays covered: the main strip, PARAMS' strip and its FILTER SPECTRUM band, the instrument effect page, the instrument and
    track EQ pages.
- **Tails reach the displays.** The player keeps its taps live while the output is heard (peak above -96 dBFS) and 0.25 s more
  (`Player::tapTail`, from the output peaks it already measures). This is two integer operations on the audio thread: no
  allocation, no lock, no change to the sound. A note-off never clears anything. The tail is sound and is shown until it ends.
- **Starting again empty.** A display starts again (history, average, columns and peak hold) when:
  - its instrument or track is chosen,
  - its page is shown again,
  - another display takes the shared tap,
  - or a song is loaded or exchanged. The taps are cleared in the load's locked section by resetting their count (constant
    time), and `PaulaProcessor::songLoads` is counted on the message thread.
- **POLAR: the FILTER spectrum in the EQ page's rendering** (the mockup as the visual reference).
  - An instrument's own spectrum is the EQ page's continuous trace with its translucent fill and faint peak hold (the same painter,
    `paintSpectrumTrace`), over an octave grid from 20 Hz to 16 kHz. The dB and frequency labels appear where the height allows.
  - The cyan filter curve is drawn over it, on the same axis, in silence too, with its model / type / cutoff at the right. The
    "INSTRUMENT nn ONLY" label sits at the top left, and the band is titled FILTER SPECTRUM.
  - No PRE / POST / DECAY / PEAK HOLD / SPECTRUM keys were added.
  - The approved PARAMS layout, the filter's DSP, the envelopes, the EQ's processing, the song format and heritage are unchanged.
- MUTATOR and the other skins keep their bars and line in look, on the same source and ballistics.

### 14.3 Audit - every spectrum-based display

| Display | Before | Now |
|---|---|---|
| PARAMS strip and FILTER SPECTRUM band (POLAR) | bars and white peak marks, held after the sound | the EQ page's trace; falls to the floor; tails; clears on a switch or a load |
| Instrument effect page (`instSpectrum`) | as PARAMS (a `Spectrum`) | as PARAMS |
| Instrument EQ, track EQ (`EqGraph`) | held; no average reset on a switch | shared source and ballistics; restarts on a switch, a return or a load |
| Main strip (the output) | fed every block (froze only without blocks) | shared source and ballistics; clears on a song load |
| SEND A / B, MASTER EQ | not applicable: no EQ page (their strips show RETURN / OUT) | - |
| VISUALS page, LOW-END CHECK | not spectrum displays (an animation; text advice) | unchanged |

### 14.4 Measured decay (Linux ui2_test MF-007; deterministic: frames of 1/30 s, the real player behind each display)

From the moment the output fell silent (-96 dBFS) to the display's floor. The bound is the shared ballistics' own: the tap's
0.25 s, the analyser's window leaving, then the fall. Every row passed its bound.

| Display | Sound | Columns to floor | Peak hold to floor | Tail shown while heard (others: the brief end of the sound) |
|---|---|---|---|---|
| PARAMS strip | short drum | 0.83 s | 3.33 s | - (0.23 s) |
| PARAMS strip | sustained bass | 1.20 s | 3.97 s | - (0.27 s) |
| PARAMS strip | long release (3 s) | 0.60 s | 2.43 s | 3.07 s |
| PARAMS strip | looping sample | 1.03 s | 3.80 s | - (0.17 s) |
| PARAMS strip | reverb tail after STOP | 0.00 s | 2.27 s | 1.70 s |
| PARAMS strip | delay tail | 0.00 s | 1.83 s | 1.07 s |
| FILTER SPECTRUM band | short drum | 0.80 s | 3.27 s | - (0.23 s) |
| FILTER SPECTRUM band | sustained bass | 1.17 s | 3.83 s | - (0.27 s) |
| FILTER SPECTRUM band | long release (3 s) | 0.57 s | 2.47 s | 3.10 s |
| FILTER SPECTRUM band | looping sample | 1.00 s | 3.50 s | - (0.17 s) |
| FILTER SPECTRUM band | reverb tail after STOP | 0.00 s | 2.20 s | 1.67 s |
| FILTER SPECTRUM band | delay tail | 0.00 s | 1.90 s | 1.10 s |
| instrument effect spectrum | short drum | 0.83 s | 3.37 s | - (0.23 s) |
| instrument effect spectrum | sustained bass | 1.17 s | 3.83 s | - (0.27 s) |
| instrument effect spectrum | long release (3 s) | 0.57 s | 2.50 s | 3.07 s |
| instrument effect spectrum | looping sample | 0.93 s | 3.40 s | - (0.17 s) |
| instrument effect spectrum | reverb tail after STOP | 0.00 s | 2.27 s | 1.70 s |
| instrument effect spectrum | delay tail | 0.00 s | 1.90 s | 1.10 s |
| instrument EQ | short drum | 0.80 s | 3.30 s | - (0.23 s) |
| instrument EQ | sustained bass | 1.20 s | 3.97 s | - (0.27 s) |
| instrument EQ | long release (3 s) | 0.57 s | 2.40 s | 3.10 s |
| instrument EQ | looping sample | 0.97 s | 3.67 s | - (0.17 s) |
| instrument EQ | reverb tail after STOP | 0.00 s | 2.13 s | 1.70 s |
| instrument EQ | delay tail | 0.00 s | 1.87 s | 1.07 s |
| track EQ | song, then STOP | 0.87 s | 3.67 s | - (0.40 s) |
| main strip | song, then STOP | 1.07 s | 3.90 s | - (0.40 s) |

- Shared ballistics alone: 74 dB down in **62 frames (2.07 s)**. The peak hold stays 45 frames, then falls: **169 frames (5.63 s)**.
- Control: a display held on its last frame (the reported fault) stays up, so these checks can fail.

### 14.5 CPU and the audio thread

- GUI, this machine (environment-sensitive, never judged): a PARAMS strip frame with sound **0.185 ms** (analysis 0.173 ms);
  silent at the floor **0.0024 ms**.
  - In silence at the floor no analysis runs at all (checked: 0 analyses in 30 s on PARAMS, 0 in 10 s on the EQ page).
- Audio thread: `app.mf007taps` (plain build) counted **0 allocations and 0 blocking locks** over 934 tail and silence blocks.
  - The existing RT sweep and lock profile still cover `processBlock`.

### 14.6 Tests (Linux, this VM - not native validation)

- `ui2_test` MF-007 (in `macFeedback`, so it runs natively in the next build): **121 / 121**.
  - Shared ballistics, with a control.
  - The source on a real tap: the skipped block, new samples only, silence at the real rate, a cleared tap, silence as
    samples, with a control.
  - Each of six displays with a short drum, sustained bass, a long release (3 s), a looping sample, a reverb tail after STOP and
    a delay tail. For each: shown while it sounds; the tail shown, not cut on note-off; the columns and peak hold reach the floor
    within the bound.
  - Instrument switching and track switching: no leak, at the floor at once.
  - Another display taking the tap.
  - Song loads: the PARAMS strip, the track EQ and the main strip are cleared at the next frame.
  - 30 s of silence.
  - MUTATOR's bars.
- `app.mf007taps` (ctest, labelled `engine;quick`, so it runs natively): **6 / 6**.
  - After STOP the reverb tail is heard for 246 blocks and the tap takes every one.
  - The output falls silent 1.77 s after the tail began; the tap stops 0.251 s later and stays stopped.
  - 0 allocations and 0 locks.
  - A song load clears both taps.
  - **Control:** on the previous tap rule the same test FAILS: the tap took **0 of the 246** audible tail blocks
    (`mf007_spectrum/control_previous_tap_rule.txt`).
- Full regression: s14.9.

### 14.7 Screenshots (`evidence/mac_tb6_feedback_2026-12-14/mf007_spectrum/`)

Before: the previous code. After: MF-007. The same scenario on both: a note of instrument 01, a screenshot just after it, and
another 3 s later with the player silent.

- `mf007_params_spectrum_1440.png` and `_2560.png`: the PARAMS filter spectrum.
- `mf007_eq_spectrum_1440.png`: the instrument EQ page.
- `mf007_main_strip_1440.png`: the main strip.
- `after_params_held_*` at 1024 x 700, 1280 x 800, 1440 x 940 and 2560 x 1440, plus PANELS off.

At standard window sizes PARAMS has no spare height for its FILTER SPECTRUM band, so the strip under PARAMS is its filter
spectrum. The band appears on taller windows.

### 14.8 Owner testing checklist - MF-007 (only what is new; POLAR)

| # | Test | Expected |
|---|---|---|
| 1 | PARAMS: play a note of an instrument with a filter, then let it stop | The spectrum is a continuous trace with a soft fill (as the EQ page), the cyan filter curve over it; after the sound ends the trace and its faint peak line fall to the bottom within a few seconds and stay there |
| 2 | Same with a reverb or delay on the instrument, press STOP while it rings | The tail stays visible while you hear it, then falls to the floor; nothing is left on screen |
| 3 | Instrument EQ and a track's EQ page, play then stop | Same: falls to the floor after the sound; no peak marks left |
| 4 | While one instrument plays, look at another instrument's PARAMS or EQ; switch instruments or tracks | Nothing of the other instrument appears; on a switch the old picture is gone at once |
| 5 | Load a song while a spectrum shows the old one | The old picture is gone at the next frame |
| 6 | A long, looping or sustained sound | The spectrum stays up for as long as it sounds and only falls after it ends |

### 14.9 Regression and delivery

Linux, this VM - not native validation (`mf007_spectrum/regression.txt`):

- `ui2_test` full run, idle: **1683 / 1683 PASSED** (1562 before MF-007; +121).
- `ctest` full run, idle: **41 / 41** (1075 s), including `app.mf007taps` and `heritage.baseline`: **152 cases, 0 changed**.
- After the last engine change (`AudioTap::clear` resets only the count, so the load's locked section stays as short as before:
  no 128 KB fill inside the audio lock), rebuilt and rerun: `app.processor`, `app.mf007taps`, `profile.lockholds`,
  `heritage.baseline` and `engine.all` all passed, and MF-007 passed 121 / 121 with the same decay table.
- Natively, the next authorised Mac build runs MF-007 inside `ui2_test` and `app.mf007taps` in the engine step (labelled
  `engine;quick`).

MF-007 changes shared code (the player's taps, `AudioTap`, the spectrum displays), not only POLAR's look. Windows takes it only
through the reviewed integration, where its own gates run; a Mac-only build marks its tip `[mac only]` when that build is authorised.

**No build has been started for MF-007.** It is committed to `fix/macos-tb6-feedback` for the next authorised Mac testing
candidate (the owner's instruction: no separate paid build). The last Mac testing build (run 49418381697) does not contain it.

## 15. Mac feedback testing build R3 - run 49445325025 (owner-authorised 15 Dec 2026 02:06 / 02:11; `docs/tasks/MAC_FEEDBACK_R3_APPROVAL.md`)

The one owner-authorised consolidated Mac-only run: every R2 correction and MF-007. An **owner-testing build**: the independent
review supported MF-007's Linux results; the native results below have not been reviewed yet. This replaces s14.9's "no build".

- `integration/mac-feedback-3` at `eca0bfa` = `3173331` (MF-007) + documents + the build label. Tip marked `[mac only]`: macOS job
  only, the Windows job skipped. Run green, 27 min (02:16-02:43 UTC).
- **Label `beta.3.1-mac.3`** (CMakeLists.txt; a routine build-configuration correction, nothing else in the code changed). R1 and R2
  carried `beta.3.1-test.3`, so an installed R3 would have shared R2's autosave and crash-recovery folder (`Autosave::folderFor`).
  R3 has its own; R2's recovery copies stay with R2.
- Before the push: a Clang 18 syntax check of the files MF-007 changed (clean) and `check_platform_markers.py` (all checks hold).

| Mandatory macOS gate (native, macos-15) | Result |
|---|---|
| Build (universal) | passed |
| Engine tests (`ctest -L engine`) | **19 / 19** - `app.mf007taps` natively for the first time; `app.mftelemetry`, `files.robustness`, `engine.all`, `heritage.baseline` |
| Sign | ad-hoc (no Developer ID secrets - as every earlier test build) |
| Check the app starts (the workflow's step: both architectures, the bundled ONNX Runtime and its path) | passed |
| Package and disk image | `hdiutil verify`: checksum VALID |
| Native GUI (`ui2_test`) | **1694 / 1694 PASSED**, exit status 0 (the summary printed; 11 more than Linux, as in R2) |

- Profile (environment-sensitive, never judged; `evidence/.../native_run_49445325025/lock-profile.txt`): 13 / 13 ran. Voice matrix,
  128 rows: 0 missed blocks at 44.1 / 48 / 96 kHz; 11 at 192 kHz with 32-sample blocks (flood 10, 400 ms tails 1; worst 154.8 %).
  The same area as before (R2: 31, worst 243.4 %; R1: 1, 126.0 %). s11's "96 rows, 0 missed" is R1's 44.1-96 kHz rows.
- Packages (artifacts of this run, kept to 15 Mar 2027; not opened or installed by this session): `TwistedTracker-macOS-DMG` -
  `TwistedTracker-macOS.dmg`, 60,299,261 bytes, SHA-256 `ac8229af77b8d3abab64908f42d64f243ae2931a728f63c610acafe9be25ee0b`;
  `TwistedTracker-macOS` (zip), SHA-256 `409a11328c6f07dff2c2e8fc4704217eb726877e337e0757466ced063f2451c3`; `native-gui-macos`
  (the native screenshots and ui2_test's log, with the native MF-007 decay table: not read here); `engine-tests-macos`.
- Fallbacks kept: R2 (run 49418381697), R1 (run 49382975310), Test Build 6 (run 49193381669) - this run wrote only its own artifacts.
- **Owner testing: MF-007's checklist, s14.8.** R2's checklist (s12.6) applies to this build too where not done yet. MF-002, MF-006,
  IA-034 and MF-007 stay unaccepted until the owner accepts them.
