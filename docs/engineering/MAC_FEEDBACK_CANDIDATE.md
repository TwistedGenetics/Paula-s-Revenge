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
- **Decision requested** (s3): MF-001 uses one new bit of v41's switches byte, as D7's GATE does.

## 1. Acceptance register (per item)

| Item | What was asked | What is implemented (POLAR unless said) | Evidence (Linux) | State |
|---|---|---|---|---|
| **MF-001** MORPH FILTER LFO shapes | Sine, triangle, rising / falling ramp, square, S&H; a waveform preview; rate, depth, sync kept; reuse the modulation code; old songs unchanged | The slot's twelfth control **LFO SHAPE** (a setting: never automated or modulated). SINE is the LFO exactly as before (the same call); the others are the ModEngine's waveforms through **one shared function** `modWaveShape` (ModEngine's `modLfoWave` now calls it) at the same phase, carried across a change of shape; the stepped shapes pass a 1 ms corner. S&H: a repeatable sequence after each reset. **A song switch** (`MixerSettings::morphShapeOn`, v41 switches bit 4) as D7's TREMOLO GATE: a song from before plays SINE whatever its MORPH's twelfth place holds, kept as saved. POLAR: `LfoShapeSelector` - a well with three cycles drawn by `modWaveShape`, six keys with each waveform, after LFO DEPTH in the effect's module; other skins: an ordinary LFO SHAPE knob | Legacy: `fx_legacy_hashes` 67 / 67 identical (MORPH's three cases included), `mod_legacy_trace` 24600 / 24600 values identical (all six LFO shapes through the shared function); EngineTest `testMorphLfoShapes`; FileTest COMPAT-010 + COMPAT-001 (the frozen v37 file still re-writes byte for byte); ui2_test MF-001 (4 sizes); `after/after_morph_shape{1..5}_*.png` | Implemented, Linux |
| **MF-002** ALL 16 mixer view | 1-8 \| 9-16 \| ALL 16; all 16 strips with sends and returns scaled to one width; routing, sends, meters, M / S, names, FX access kept; reference 01 the direction | Three mutually exclusive tabs in place of the TRACKS key (more than 8 tracks). ALL: the 16 track strips, both returns and the master side by side at one width; nothing in the mixer settings changes with the view; a narrow strip's name is set smaller rather than cut (SEND A, MASTER). The real app's 2 sends and 2 returns (the concept's 3 sends and EQ-curve bus are not added). Other skins: the TRACKS key and its two views | ui2_test MF-002: tabs exclusive, the shown tracks per view, one width, inside, no overlap, M on track 12 in ALL, the mixer unchanged by switching; strip width **50 px at 1024 x 700, 63 at 1280 x 800, 70 at 1440 x 940, 127 at 2560 x 1440**; `after/after_mixer_all16_*.png` | Implemented, Linux; **layout sign-off pending** |
| **MF-003** BLOCK / SONG illumination | Lit with LOOP's glow / outline while their mode plays, keyboard too; playback unchanged | `Player` publishes its mode (`uiMode`) at every change (`setMode`: SONG, BLOCK, a cued block taking over, STOP); the window lights SONG or BLOCK from it - never from the last click, never both - with LOOP's key kind. LOOP independent. Other skins: unlit as before | ui2_test MF-003 (click, SPACE / SHIFT+SPACE, the player switched without a click, a cued block's take-over, LOOP on with and without playback, stop / restart, MUTATOR and DARK unlit) | Implemented, Linux |
| **MF-004** Live modulation on rotaries | Coloured range arcs, the effective value animated, the original value shown separately, +/- / bipolar, several sources, bypass / removal; actual engine values; no audio-thread allocation / locking, no excess repaint | `MixerEngine` publishes each processed built-in effect's controls as the effect got them (after automation, modulation, MACROs and the clamp) with a block stamp: relaxed stores, no locks, nothing allocated. The FX page's knobs (shared POLAR rotary) draw the routes' combined reach as a violet arc round the dial and the engine's value as a marker on it; the pointer and the magenta arc stay the knob's own value (never written back); automation alone: the marker only; an effect not playing (bypassed, switched off, its instrument silent): the range, no marker. Repaint only when a value moves (as before) | ui2_test MF-004: the range from two LFOs (+0.4, -0.2), the marker equal to the engine's value block after block, the knob and the song unchanged, one bypassed, one removed, FREQ automated, the effect bypassed, the pixels drawn, MUTATOR as before; `after/after_modulated_fx_*.png` | Implemented, Linux (built-in effects; see the audit) |
| **MF-005** High-resolution EQ spectrum | Continuous, log-mapped, fine detail, accurate low end, translucent fill, smooth curves, bands kept; 4096 / 8192 / 16384 evaluated; no interpolation of the old spectrum; CPU and resolution measured; before / after | `SpectrumAnalyser`: Hann, a frame each display frame over the latest N (overlapped ~80 % at 48 kHz), 0 dB = a full-scale sine, power averaged per bin (up quickly, down slower), a column per pixel - several bins: the highest (peak-preserving); under a bin (the low end): the cubic through the real bins round it - then the +4.5 dB / octave tilt as before. **N by rate: 8192 at 44.1 / 48 kHz, 16384 at 88.2 / 96 kHz** (~170 ms window). Drawn as a continuous trace with a restrained translucent fill and the peak hold faint above, behind the EQ's own curves and points (unchanged). The EQ's processing untouched | ui2_test MF-005: 1 kHz at -6 dBFS reads -6.6 dB (Hann scalloping, < 1 dB); **40 / 55 Hz resolved at 8192 and 16384, not at 4096** (peaks found, each within half a bin, >= 3 dB between); silence at the floor; noise finite; resize; **output identical with the analyser running**; MUTATOR as before; the profile (s4); `poc/MF005_eq_spectrum_1440.png` | Implemented, Linux |
| **MF-006** PARAMS modernisation | Rotaries at the 12-unit standard; ADSR graphs; modules; every existing function kept; EQ / FX stay separate; references 02 / 05 | Five modules - **VOLUME ENVELOPE** (its VOL ENVELOPE key the title; the ADSR graph; ATK DEC SUS REL), **FILTER** (OFF LOW HIGH BAND MORE; MODEL, SLOPE; CUT RES AMT KEY DRV MIX CHAR in a row; the filter scope beside them where the width allows), **FILTER ENVELOPE** (graph; four knobs), **PITCH AND TIME** (PITCH, FINE, TUNE TO C, BEAT SYNC, LINES, STRETCH..., KEEP PITCH, SEMI, PHRASES...), **STEREO AND VOLUME** (AMIGA L/R its title key; PAN beside WIDTH MONO / VOL STEEP). The FX page's dial (12 units) - cells shrink together only when the page is too small; a narrow page drops the number boxes' - / + keys (dragged, wheeled or typed, as POLAR's transport boxes). HOLD TO PLAY, RESET ALL, PLUG-IN / MIDI OUT, ON, TRACK, LEARN A / B, CLOSE as before. Nothing added (no synth features, LFOs, EQ or FX here). Other skins: the page as before | ui2_test MF-006 (4 sizes): every control shown, inside the page, nothing overlapping; rotaries at 12 units (11.4 at 1440 x 940); each module holds its controls; the graphs; ATK / CUT mappings, ranges (1 ms .. 10 s), double-click default, LOW / OFF dimming, AMIGA L/R, RESET ALL, PHRASES; MUTATOR and DARK as before; `after/after_params_filter_{off,low}_*.png` | Implemented, Linux; **layout sign-off pending** |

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
| FileTest | ALL PASSED (COMPAT-010 new; COMPAT-001's frozen v37 file reads and re-writes byte for byte) |

### 2.1 Sanitizers (`sanitizers.txt`)
ASan + UBSan builds (`-fsanitize=address,undefined`): EngineTest `macfb` (MF-001 and the 67 legacy FX renders) and `modext` (the
ModEngine with its legacy trace), FileTest, and ui2_test's `macFeedback` section (153 / 153) - **0 sanitizer reports in each**. The
planted control (the same flags) reported both a UBSan signed overflow and an ASan heap-buffer-overflow. TSan was not run: the new
cross-thread values (`Player::uiMode`, `MixerEngine::uiFxEff` / `uiFxEffAt` / `uiBlocks`) are atomics stored and loaded relaxed, with
no locks and nothing allocated; the existing TSan suites (app.tb6browse, app.tablepublish) are unchanged.

## 3. Compatibility - decision requested (MF-001)

The LFO SHAPE is the MORPH's twelfth control, saved where every effect's controls are. A song written before it may hold anything
there: the frozen test song `Tests/data/golden_v37.prv` has 0.3125 (SAW UP now). Two ways were possible:
- **as WP7's new controls** - an earlier song's value read as 0: that song then plays as before, but its file no longer re-writes byte
  for byte (COMPAT-001 would change); or
- **as D7's TREMOLO GATE (chosen)** - a song switch, `morphShapeOn`, saved as **bit 4 of v41's switches byte**: off in every song from
  before (the shape inert, kept as saved: the file re-writes exactly); on once a shape is picked (selector, knob, a preset holding one);
  a song is v41 only when it is on and a MORPH uses a shape other than SINE. No new file record, no new version: one bit in v41's
  existing byte.

Test Build 6 (and anything built from `b3.1/checkpoint-7` before this) reads such a v41 song and plays its MORPHs with SINE (it
doesn't know the bit or the control). **For ChatGPT / Jamie:** confirm bit 4, or ask for the other way (or for v42).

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

Checked again at the end (b3.1/checkpoint-7 at `548e371`): the Windows session's two commits since `ca931bc` (`f4bd394` corrections,
`548e371` Candidate 2's results) change **one file this candidate also changes, `tools/gui_audit/ui2_test.cpp`** (their NEW-054 wait in
TB7; this candidate's new `macFeedback` section) - a **trial merge is clean** (no conflict; not committed, not pushed). They also
changed `CMakeLists.txt` and `.github/workflows/build.yml` (ASIO pins), which this candidate doesn't touch; the `[mac only]` proposal
(s9) still applies to their workflow. Integration still waits for the independent compatibility review. What is shared (compiled into
the Windows app and tests too):

| Change | Windows implication | Regression requirement at integration |
|---|---|---|
| `Player::setMode` / `uiMode` | None in sound; one atomic | ctest (heritage 152, engine) on Windows |
| `modWaveShape` (Modulation.cpp) | ModEngine's LFOs through it | `mod_legacy_trace` (Linux reference) + the cross-platform tolerance check |
| MORPH LFO SHAPE (StudioFx2, MixerTypes) | SINE path unchanged; MORPH has 12 controls (was 11): any Windows check counting controls sees one more | The legacy FX hashes judge only on Linux / GCC (NEW-052): on Windows, the `fxtol` cross-platform comparison of the MORPH cases |
| `morphShapeOn`, v41 bit 4 (Song, SongFile, Mixer) | Songs: as s3 | FileTest on Windows |
| `MixerEngine::uiFxEff` / `uiFxEffAt` (+12 KB of atomics) | Display only | ctest app.* timing tests (idle) |
| `AudioTap::kSize` 8192 -> 32768 (two taps, +192 KB in the Player, heap) | Display only | None beyond ctest |
| `PixSlider` rotary: range arc, marker, text fit | POLAR knobs everywhere (FX page too): a too-long name / value is set smaller instead of overflowing | ui2_test's POLAR FX checks (TB11 etc.) natively |
| ui2_test `macFeedback` (153 checks) runs in the native GUI step on both platforms | POLAR layout at four sizes: Windows' fonts may differ (NEW-043's lesson: margins) | Read its lines in both native logs |

## 7. Limitations and outstanding

- **Not native, not reviewed, not owner-confirmed.** Native checks (macOS: Retina, the analyser's CPU, the layouts in the native GUI
  step) need a native run - **not made** (owner approval of its scope first; s9).
- **Owner layout sign-off** on the ALL 16 and PARAMS proof-of-concept (the brief: before final layout acceptance).
- MF-001 format choice (s3) for the reviewer / owner.
- MF-004 covers the built-in effects' rotaries; the strips' VOLUME / SEND modulation is not drawn (faders / bars, not rotaries).
- MF-006: the filter scope is in the FILTER module only where it has the width (1440 x 940: beside the knobs; 1024 / 1280: the strip
  under the page shows the same curve).
- Registers: MF-001..MF-006 are recorded here; their entries in `paula_beta_feedback.json` (generated registers) are proposed for the
  integration with `b3.1/checkpoint-7` to avoid colliding with the Windows session's register edits.
- Sanitizers: ASan + UBSan on the engine, file and the new ui2 checks (0 reports); not the whole ui2_test or every ctest suite under
  sanitizers, and no TSan run (s2.1).

## 8. Owner testing checklist (incremental: only what is new or changed; POLAR)

| # | What's new | Do | Expected |
|---|---|---|---|
| 1 | SONG / BLOCK lit (MF-003) | Click SONG, then BLOCK; press SPACE, SHIFT+SPACE; STOP; turn LOOP on with a marked loop | The key of the mode playing glows like LOOP; never both; STOP: neither; LOOP lit on its own |
| 2 | MORPH LFO SHAPE (MF-001) | A MORPH FILTER on a track with LFO DEPTH up; click each of the six shape keys while it plays; UNDO | The preview shows the shape; the sound follows (SINE as before); UNDO goes back a shape at a time |
| 3 | An old song with a MORPH (MF-001) | Open a song saved before this build that uses MORPH | Plays exactly as before (SINE); its selector shows SINE |
| 4 | ALL 16 (MF-002) | A 16-track song: MIXER, the tabs 1-8, 9-16, ALL 16; mute / solo / fader / pan / sends / an insert in ALL 16 | All 16 strips with SEND A, SEND B, MASTER at one width; each control works as in 1-8 / 9-16 |
| 5 | Live modulation (MF-004) | An LFO (MODULATION) on a MORPH's MORPH and FREQ; play | A violet arc round each knob shows the reach; a dot moves where the sound is; the knob's own pointer stays where you set it |
| 6 | EQ spectrum (MF-005) | An instrument's EQ page while a bassy break plays | A fine continuous spectrum with low notes separated; the EQ points, curves and sound as before |
| 7 | PARAMS (MF-006) | PARAMS of a sample instrument: each knob, the filter types, TUNE TO C, BEAT SYNC, KEEP PITCH, PHRASES, AMIGA L/R, RESET ALL, LEARN A / B | Every control as before, now as knobs in modules with ADSR graphs; values and UNDO as before |
| 8 | Sizes | Repeat 4 and 7 at a small window and full screen (Retina) | Nothing cut or overlapping; text readable |

## 9. Build scope - for Jamie's approval (no build made)

One consolidated **Mac** test build of this candidate (owner-testing; the previous Test Build 6 kept as the fallback). The workflow
builds Mac and Windows on an `integration/**` push; it can skip macOS (`[windows only]`) but has no way to skip Windows. Options:
- **A** - an `integration/mac-feedback-1` push as it is: Mac and Windows both build (Windows minutes too; Windows not for distribution
  from it).
- **B** - a one-line workflow change first (the Windows job skipped on an integration push whose message has `[mac only]`, the mirror of
  `[windows only]`; only the main-branch release job needs both, so nothing else changes): Mac only. This touches the build workflow (the
  Windows candidate's area), so it is a diff for approval, not applied: `docs/tasks/MAC_FEEDBACK_MAC_ONLY_WORKFLOW_PROPOSAL.diff`.
Not before the Windows session has finished with Candidate 2's run (it has: 49319731886 completed) and its own pushes are in.
