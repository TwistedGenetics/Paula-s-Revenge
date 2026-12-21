# Paula's Revenge - Production Workflow Programme, Checkpoint 6

21 Dec 2026, continuing under the owner's instruction of 21 Dec ("proceed continuously with Checkpoint 5 and the remaining approved
roadmap requirements ... focus on delivering new functionality ... work exclusively on POLAR ... do not initiate paid builds").
**Linux only - nothing here is native validation. No GitHub Actions build; nothing merged to main; TASK.md untouched; the deferred
appearance programme untouched.** Checkpoint 5 is awaiting its review; this checkpoint builds on it.

## Summary - new functionality
- **Items 22 + 54 - instrument usage and activity (POLAR proof, for the owner's approval before final integration):** the five states
  apart, as the CP2 review asks - selected (the row), the tracks that play it in the song and in this block (the row's numbers, bright
  for this block; the selected instrument's track headers and banks outlined), triggered (a ring, 120 ms) and sounding (a lamp). Sounding
  is measured on what the Player renders for that instrument, after the mute, at the heard time (VDC) - never counted from note-ons:
  a volume-0 note and a muted track trigger without sounding, a one-shot stops sounding when it ends, a plug-in sounds by its output.
- **Item 46 - NOTES** beside EDIT (POLAR) opens SONG NOTES (the existing PF-021 page), lit while open; too narrow (1024): it leads
  EDIT's menu.
- **Item 35 - plug-in favourites** (bug, reproduced): starring a plug-in moved it to the top and the refresh scrolled there. The list
  now keeps its place (anchored on a plug-in that doesn't move), the selection and the search - instrument and effect browsers.
- **Item 30 - replace sample:** the browser opens where the instrument's sample was loaded from (this session), on its file; a folder
  gone (drive not connected, moved): the last folder, said. **Saving the path in the song is a format change - left for a decision.**
- **Item 11 - shared track names (POLAR):** the mixer strips show the song's track names (the pattern's); a click picks the track, a
  double-click types the name there (one undo; the pattern shows it at once); EQ opens the channel.
- **Items 5 + 36 - one FX-slot menu** on the strips' inserts, the channel inserts, the effect tabs and an instrument's FX row, one
  clipboard: OPEN, REPLACE..., BYPASS, COPY / CUT / PASTE, DUPLICATE, RESET, PRESETS, MODULATION, CLEAR ITS AUTOMATION / MODULATION (the
  effect stays), REMOVE THE EFFECT / PLUG-IN (its automation and modulation stay, counted); one undo each.
- **Item 14 - EQ hover (POLAR):** Hz, the nearest note and its cents (A4 = 440), the curve's gain and - apart - the spectrum's level
  (1/6 octave, untilted), inside the graph.
- **Item 37 - recording track (POLAR):** while EDIT is on, a red outline round the recorded track's header and column, flashing once a
  second or steady (EDIT's right-click: RECORDING TRACK OUTLINE); apart from the cursor (cyan), MUTE and SOLO.

Screenshots (before pointers in each README): `docs/design/production-workflow/PW03_instrument_workflow/poc/items22_54/`,
`PW02_polar_interface/poc/items46_11/` (and item 37's shot), `PW04_fx_eq_workflow/poc/items5_36_14/`.

## 1. Branch and commits
`pw/programme`, after `04c305f` (Checkpoint 5): the CP6 code commit(s) and this `[skip ci]` documentation commit. Pushes to `pw/**`
start no build.

## 2. Tests
- Engine `PRV_ONLY=activity`: usage (song / block / TABLE command / LAYER); triggered vs sounding (looped note to its OFF, one-shot end,
  volume 0, muted track, built-in synth, keys); a reader on another thread while it renders. **Planted control**
  `PRV_PLANT_ACTIVITY=counter` (sounding from note-ons) fails 4 checks. ASan / UBSan and TSan: 0 reports; the builds' own planted
  control (`PRV_PLANT_ROUTING=uaf`) is caught by both (`evidence/pw_2026-12-21/sanitizers_cp6_activity.txt`).
- Audio unchanged: `heritage.baseline` (the 152 reference renders written before) passes - the activity code only reads the output.
- ui2_test PW (Linux, Xvfb + openbox) **94 / 94**: header outline on track 1 and not track 3 (pixels), bank 9-16 outlined (pixels),
  tooltips, states while playing, MUTATOR unchanged; NOTES at 3 sizes; favourites keep the list (control: the old refresh jumps to
  row 0); replace-sample origin / gone / stale; mixer rename (MUTATOR: a click still opens the channel); the slot menu's lines and
  actions, one clipboard across strip and instrument, undo; EQ hover text, notes and cents, box inside at both edges, MUTATOR none;
  the recording outline on the recorded track only (red pixels), steady / flashing, none with EDIT off, out of view or in MUTATOR.
- Full suites (idle), on the final state: ctest **41 / 41** (`evidence/pw_2026-12-21/ctest_linux_full_cp6.txt`), ui2_test
  **1785 / 1785** (`ui2_test_linux_full_cp6.txt`); the intermediate states passed too (`*_cp6_items22_54*`, `*_cp6_items_to_14*`).

## 3. Decisions for the owner
1. **Item 30:** keep the sample's original path in the song so the browser finds the folder after the song is reopened? That is new
   song data (gated: only a song that has it is written at a new version). Until then it works within a session.
2. **Item 11:** under POLAR a click on a strip's name now picks the track instead of opening its channel (needed for the double-click
   rename); the EQ key opens the channel. Confirm.
3. **Items 22 + 54 and 43:** the POLAR proofs (screenshots above) - approve for final integration, or change.

## 4. Requirement-by-requirement progress (all 57 positions; item 19 blank)
| Item | Requirement | WP | ID | State at Checkpoint 6 (Linux only; none owner-accepted) |
|---|---|---|---|---|
| 1 | Adaptive FX control sizes (D1) | PW02 | PG-028 | In progress: option B implemented, Linux-tested; native / owner pending |
| 2 | Morph Filter LFO SHAPE shown on the EQ page | PW04 | NEW-055 | Implemented, Linux-tested; native / review / owner pending |
| 3 | LOAD / EDIT / PARAMS selected outline like EQ / FX | PW02 | (PG-024 extended) | Implemented, Linux-tested; native / review / owner pending |
| 4 | Clear zero-amplitude line in the waveform editor | PW02 | PG-029 | Implemented, Linux-tested; native / review / owner pending |
| 5 | FX slot right-click menu (copy / cut / paste / clear ...) | PW04 | PF-029 | Implemented in CP6, Linux-tested; native / owner pending |
| 6 | User-configurable storage locations | PW11 | PF-030 | Not started |
| 7 | COLLECT ALL & SAVE / project bundle (installer, D5) | PW11 | PF-031 | Not started |
| 8 | Three bounce modes A / B / C (D4) | PW08 | PF-032 | Audit done; not implemented |
| 9 | Drag tracks to reorder (all references move) | PW07 | PF-033 | Not started |
| 10 | Eight inserts per mixer channel, master included | PW05 | PF-034 | Architecture: isolated prototype, Linux-tested; integration after review |
| 11 | Shared track names; double-click mixer name = rename | PW05 | PG-030 | Implemented in CP6 (POLAR), Linux-tested; native / owner pending |
| 12 | Mixer EQ page shows only EQ | PW04 | PG-031 | Reproduced from the owner image; not implemented |
| 13 | Eight subgroups, GROUPS page, single destination, no cycles (D2, D3) | PW05 | PF-035 | Architecture: isolated prototype, Linux-tested; integration after review |
| 14 | EQ hover: Hz, note, cents, dB | PW04 | PF-036 | Implemented in CP6 (POLAR), Linux-tested; native / owner pending |
| 15 | Four instrument FX slots | PW04 | PF-037 | Audit done; not implemented |
| 16 + 50 | Song section jump: IMMEDIATE / END OF BLOCK (D11) | PW07 | PF-038 | Not started |
| 17 | Replacing a sample resets envelope / Amiga / settings | PW03 | PB-011 | Implemented, Linux-tested; native / review / owner pending |
| 18 | Popup drawn under the red outline | PW02 | PG-032 | Implemented, Linux-tested; native / review / owner pending |
| 19 | (blank in the PDF) | - | - | Blank in the PDF (kept) |
| 20 | CLEAR BLOCK in block edit menu, right-click, hamburger, commands | PW06 | PF-039 | Implemented in CP5, Linux-tested; native / review / owner pending |
| 21 | Missing keyboard shortcuts: audit and inventory | PW06 | PF-040 | Not started |
| 22 + 54 | Instrument usage highlight + activity indicators | PW03 | PG-033 | POLAR proof implemented in CP6, Linux-tested; owner approval before final integration |
| 23 + 49 | Instrument-column selection, batch change, transpose | PW06 | PF-041 | Not started |
| 24 | Non-destructive note mute | PW06 | PF-042 | Not started |
| 25 | Animated genome logo (setting, reduced motion) | PW02 | PG-034 | Not started |
| 26 | Remove the track name from the title bar | PW02 | PG-035 | Implemented, Linux-tested; native / review / owner pending |
| 27 | Triplets: selected notes + per-track grid (D7) | PW06 | PF-043 | Not started |
| 28 | MONO / POLY per instrument (D6) | PW03 | PF-044 | Not started |
| 29 | Instrument volume = final instrument output after EQ / FX | PW05 | PB-012 | Audit done; not implemented |
| 30 | Replace sample opens the original sample's folder | PW03 | PG-036 | Implemented in CP6 (session origin; saving the path needs a format decision), Linux-tested |
| 31 + 52 | AUTO INST toggle, default OFF (D13) | PW03 | PG-037 | Implemented, Linux-tested; native / review / owner pending |
| 32 | Note-triggered FX envelopes from MIDI / keyboard audition; AUTO by instrument | PW09 | PB-013 | Audit done; not implemented |
| 33 | Modulator-to-modulator routing, knob right-click, automate mod params (D8) | PW09 | PF-045 | Not started |
| 34 | Twisted Drum Lab (D9, D10) | PW10 | PF-046 | Concept received; not implemented |
| 35 | Plugin favourite resets the browser scroll | PW04 | PB-014 | Corrected in CP6, Linux-tested; native / owner pending |
| 36 | Remove a plugin from a slot | PW04 | PF-047 | Implemented in CP6, Linux-tested; a real plug-in's editor release NOT RUN natively |
| 37 | Red (optionally flashing) outline on the recording track | PW02 | PG-038 | Implemented in CP6 (POLAR), Linux-tested; native / owner pending |
| 38 | Keyboard focus: each area consumes its own keys | PW06 | (PB-010) | In progress: INSTRUMENTS list corrected, Linux-tested; wider audit continues |
| 39 | Track meter vs mixer meter disagree | PW05 | PB-015 | Not started |
| 40 | EQ bypass, A / B, named presets (D12) | PW04 | PF-048 | Audit done; not implemented |
| 41 | Instrument SOLO by instrument identity | PW03 | PF-049 | Not started |
| 42 | Clone in Place for several selected positions | PW07 | PF-050 | Audit done; not implemented |
| 43 | Reused-block indicators (link, xN, occurrences) | PW07 | PG-039 | POLAR proof (CP5), Linux-tested; owner approval before final integration |
| 44 | FOLLOW moves to the top transport beside LOOP | PW02 | PG-040 | Implemented in CP5, Linux-tested; native / review / owner pending |
| 45 | BUGS & REQUESTS: numbered entries, images, ZIP export | PW12 | PF-051 | Not started |
| 46 | NOTES button next to EDIT in the BLOCK section | PW11 | PG-041 | Implemented in CP6 (POLAR), Linux-tested; native / owner pending |
| 47 | Optional cloud project folders + remote Song Notes.md (D14) | PW11 | PF-052; companion PF-053 (deferred, D14) | Not started |
| 48 | Fill operations (notes and FX) | PW06 | PF-054 | Audit done; not implemented |
| 49 | (combined with 23) | PW06 | PF-041 | Combined (row 23) |
| 50 | (combined with 16) | PW07 | PF-038 | Combined (row 16) |
| 51 | 16-channel track names scroll | PW02 | PG-042 | Not started |
| 52 | (combined with 31) | PW03 | PG-037 | Combined (row 31) |
| 53 | HOME button beside MIXER | PW02 | PG-043 | Implemented in CP5, Linux-tested; native / review / owner pending |
| 54 | (combined with 22) | PW03 | PG-033 | Combined (row 22) |
| 55 | Display vs audible position; key-to-sound latency; PDC / VDC (D16) | PW01 | NEW-056 (investigation); PF-055 (VDC + modes) | In progress: VDC + live audition implemented, Linux-tested; modes next; native NOT RUN |
| 56 | Playback clock CURRENT / TOTAL (D15) | PW02 | PF-056 | Implemented in CP5, Linux-tested; native / review / owner pending |
| 57 | REPLACE INSTRUMENT - KEEP SETTINGS | PW03 | PF-057 | Not started |

## 5. Still open (carried, not dropped)
PERFORMANCE / STUDIO / DIAGNOSTIC (D16); native VDC checks; routing production integration (8 mixer inserts, 4 instrument inserts,
8 groups) after review; ordered mod-to-mod (D8); track reorder (option A); non-destructive bounce / resample (D4); item 38's wider
audit; the items above marked not started / audit done. Item 5: slot-type restrictions (none exist today, so no paste is refused for
its destination).

## 6. Risks
1. Items 22 + 54 add a per-chunk stamp and a per-sample comparison for each sounding voice on the audio thread (reads only; no
   allocation, no lock); its cost is in the CPU of the next native build's profile (NOT RUN here).
2. The shared slot menu now also serves MUTATOR and the retro skins (shared functionality; their menus gained lines).
3. Item 30's origin is lost when the song is reopened (see decision 1).

## Addendum (after the CP6 commit) - item 51
Item 51 (PG-042, POLAR): in 16 CH the selected / hovered track's long name of its own scrolls (pauses at both ends), the others show
their start cut with ".." where two letters fit; the header's tooltip has the whole name; only the header is redrawn, only while a name
scrolls. Screenshots `docs/design/production-workflow/PW02_polar_interface/poc/item51/`. Tests: ui2_test PW **95 / 95**; full suites in
`evidence/pw_2026-12-21/*_cp7_item51.txt`.
