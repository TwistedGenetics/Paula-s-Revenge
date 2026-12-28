# PW.9: consolidated report (28 Dec 2026)

**For ChatGPT's independent review. Linux only: nothing here has run on a Mac, and no Mac run was started or asked for.** PW.8 is untouched and still being tested in the studio.
Brief: docs/tasks/PW9_BETA4_CONTINUATION_2026-12-27.md. Numbered as its section 12 asks.

## 1. Baseline and commits
From PW.8's delivery (`f1d1951`, docs `57012eb`) on `pw/pw9-beta4`. Label 1.01.0-beta.3.1-pw.9. Code head: `d71c4fb`.

| Commit | What |
|---|---|
| `32b19a3` | BACK TO INSTRUMENT, page keys, highlight to a new instrument |
| `2657cd1` `17dc84e` `f285cf1` | Colour schemes |
| `5d141d9` | FADE OUT (PF-007) |
| `13b0671` | REVERB THROW (PF-013) |
| `115ad31` | HELP and the label |
| `d71c4fb` and the one before | Tests only |

## 2. Corrections
**BACK TO A SAMPLE wiped the synth or plug-in: corrected.** The key is now BACK TO INSTRUMENT and only goes back. 17 instruments (every built-in synth, CHOPPAGE, a hosted plug-in, MIDI OUT, CV OUT): the whole
song is byte for byte the same afterwards, also saved and opened again. What does replace a synth or plug-in asks first and is one undo step.

**The studio corrections in brief s3.** All were corrected in PW.6 to PW.8. Each check ran again on this code. No fault was found, so nothing was reopened. "Owner" is what Jamie has confirmed so far.

| Correction | Evidence (ui2_test) | Owner |
|---|---|---|
| BLOCK Up / Down, playing with FOLLOW | pw7Faults A2, pw8rBlock (7 cases) | pending, PW.8 list 2 |
| Cmd+I, other shortcuts | pw6Corrections, pw8Keys: all 140 listed shortcuts | A3 passed in PW.6 |
| Track, MASTER and top-bar meters agree | pw7Faults A9 (4), pw8rMeters with a control | pending, PW.8 list 3 |
| MONITOR moves no meter and no export | A9, AUDIO-01, pw8rMeters | pending, PW.8 list 4 |
| Collect All & Save, embedded sample text, originals optional | wp3Journeys, prv_project_test | passed, subject to E03 |
| Plug-in window: minimise, focus, restore | pw7Faults A8 (simulated), pw8rWindow. Real only on a Mac | pending |
| LEARN cancelled | pw7Faults D3 | passed |
| Strips aligned, fader travel | pw8Mixer, pw8rMixer | pending, PW.8 list 5 |
| FULL: returns, master, grey areas | pw8Mixer | pending, PW.8 list 5 |
| Effects loaded from an empty slot | pw8Inserts (13) | pending, PW.8 list 6 |
| A click on a loaded effect opens it | pw8Inserts | pending, PW.8 list 6 |
| DRAW 8 / 16 / 32, snap, bends | pw8Draw (22), pw8rDraw (8) | pending, PW.8 list 7-9 |
| Keyboard Shortcuts | pw8Keys | pending, PW.8 list 10 |
| Transport after REDO | pw8rTransport, 80 views | pending, PW.8 list 11 |

No PW.8 studio result has reached this session yet.

## 3. New
- **Page keys:** Alt+Left / Right shows the tracks before / after. Alt+Shift+Left / Right moves through the block's halves or quarters. Works in every view, playing or not; writes nothing.
- **Highlight to a new instrument:** Cmd+D, right-click, or TOOLS. Exactly the highlighted samples, with settings, effects, slices and loop, in the first free slot. One undo step. The original isn't touched.
- **Colour schemes:** section 4.
- **FADE OUT, `E3x` and `EFx` (PF-007):** fades what is already sounding, over ticks or milliseconds. A note on the same step starts untouched over it.
  - With no note it equals the plain sound times a raised cosine. Under a note it equals the faded old sound plus the new one alone, to 1e-5 of full level in CLEAN. On the A500 and A1200 the 8CH GRIT mixes
    the two in 8 bits together, so it differs by up to one step of that.
  - A MOD's own E3x / EFx never become fades. They show as `~3x` / `~Fx`, play nothing, and go back into a saved MOD.
- **REVERB THROW, `%xy` (PF-013):** DUB THROW's twin into SEND A. With the two returns changed over it is bit-identical to `!`. The design's `&` had gone to TABLE BANK since, so it uses `%`.
- **Song files:** a song with a fade or a reverb throw is saved in the current gated format with a required chunk (`FADE`, `RTHR`), and PW.8 and earlier refuse it. The older file is kept beside it at the first
  save. Every other song is written as before.
- **An unknown command in a damaged file** no longer plays as an arpeggio (PF-007 spec s10).

**Existing songs sound the same:** 300 random songs with every old command, six models, envelopes, tables, effects and throws: bit-identical between PW.8's engine and this one
(tools/legacy_compare, evidence/pw9). Heritage 152 / 152.

## 4. TG CHROMA
- The file is TG CHROMA 1.3's own: `Paula POLAR palette`, version 1, name, all 89 `colours`. The registry in the app is generated from the tool's (tools/scheme/make_roles.py); the tool itself is kept in
  docs/design/tg-chroma.
- **In:** five palettes made by the tool's own code read whole. **Out:** the tool's own import test, run on six files the app exported, takes all six.
- **Shades:** the design has far more than 89 colours. 747 shades in three dark palettes come out as the tool's own preview shows them.
- **Light palettes differ from the preview on purpose.** The tool's sum turned some panels muddy grey, so in the app a light panel's shades stay nearer to it.
- **Nothing moves:** 17 pages in a dark and a light scheme, every control in the same place and size. Original POLAR afterwards is pixel for pixel as before, and it matches PW.8's 20 page pictures at two sizes (only the
  menu differs: it has one more line).
- **Bad files:** 12 kinds refused with the reason; the colours and the list stay as they were. A saved scheme that can't be read at the start opens Original POLAR and says so.
- **Readability:** if a palette would hide words, recording or clipping, the screen's colour is made clearer and the page says which. The palette isn't changed. TG CHROMA's own palettes don't need it.
- Plug-ins' own windows keep their colours.

Screenshots from the app (evidence/pw9): `before_after_pattern.jpg`, `scheme_sandstone.jpg`, `scheme_rosewood_light.jpg`, `colour_scheme_page.jpg`, `fades_and_throws.jpg`.

## 5. Roadmap
**49 of 52 stays.** PRODUCTION_WORKFLOW_REGISTER.md, "Reconciliation, PW.9".

| Item | Now |
|---|---|
| 27, a track's own grid (D7) | Review written, no code: PW9_PER_TRACK_GRID_REVIEW.md |
| PF-007 fades, PF-013 reverb throw | Implemented on Linux |
| PF-023 OctaMED models | Blocked: DSP-Lab's validation |
| PF-020 MP3 | Blocked: the owner's agreement to ship LAME |
| PB-008 automatic anti-click | Unchanged, off |
| Modulation timing by block size (s7) | Investigated; a small opt-in correction proposed, not built: PW9_PREPARATION.md s1 |
| 34, Twisted Drum Lab | Playable proof of concept and workflow: PW9_PREPARATION.md s7 |
| 25, animated logo | Specified, about 3 hours: PW9_PREPARATION.md s6 |
| Retired skins' code | Removal planned, not started: waits for PW.8's acceptance (PW9_PREPARATION.md s5) |

## 6. Decisions wanted
**ChatGPT:** the per-track grid's approach B and its chunk; the seven differences from PF-007's specification (its s11); `%` and the ducking note in PF-013 (its s6); whether to build the opt-in modulation timing.
**Jamie:** whether a track's own triplet grid is still wanted; the Drum Lab's workflow after trying it; LAME for MP3. None of these holds this package up.

## 7. Tests and limits
| Check (Linux) | Result |
|---|---|
| Interface suite, all sections, full display | 2357 / 2357 |
| The same at the two Mac display heights, 743 and 681 | 2357 / 2357 each |
| Engine, file and project suites (ctest) | 30 / 30: 29 in the full run; engine.all on its own rerun, see below |
| Engine suites built with Clang and FMA, as Apple's compiler does | 21 / 21 |
| 300 songs against PW.8's engine | identical |

- Tests changed on purpose: the frozen PF-007 fixtures (their own text said they would change with PF-007), and the test song that held E3x / EFx cells now holds them as marks, as reading its file gives them.
- engine.all stopped on one old line in the full run: it said that codes 42 and 43 are not commands, which PF-007 and PF-013 change. That line now names the two new commands, and the whole of engine.all passed after it,
  with GCC and with Clang.
- app.processor failed its timing check once while other work ran beside it, and passed on its own afterwards (PR-AUD-018's known behaviour).
- **Not tested:** anything on macOS, among it Alt+arrow keys, `%` on a UK keyboard, trackpads, Retina and the file dialogs; real plug-ins; Windows; how the fades sound to a musician.
- In phrases and TABLEs a fade does nothing. Synths and plug-ins ignore it.

## 8. The next Mac build, when it is wanted
One preflight, about 30 minutes, then one delivery build, about 65: some 1 h 40 if both pass the first time. On past runs GitHub showed 0 billable minutes, as the repository is public. Not requested here.

## 9. Readiness
Ready for ChatGPT's independent review. Best built together with any corrections PW.8's studio test brings, so one build covers both.

## 10. Jamie's checklist
PW9_OWNER_CHECKLIST.md: 9 short tests, only for what is new. For the build, once there is one.
