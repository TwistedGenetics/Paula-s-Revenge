# Paula's Revenge - Production Workflow Programme, Checkpoint 7

21 Dec 2026, after the CP5 / CP6 independent review and the owner's decisions (docs/tasks/PW_CP5_CP6_INDEPENDENT_REVIEW.md).
**Linux only - nothing here is native validation. No GitHub Actions build; nothing merged to main; TASK.md untouched; the deferred
appearance programme untouched; POLAR the only interface target.**

## Summary
- **Item 30 - sample origins kept in the song (owner-approved):** each instrument keeps where its sample was loaded from - the full
  path and, when the song is saved inside that folder's tree, the path from the song's folder (found first, so a project folder moved
  with its samples still works - ready for COLLECT ALL & SAVE and cloud folders). Only a hint: the sample is always in the song, so no
  song depends on the file. Undo, instrument copy and clear carry or drop it; a disk-image import has none.
  **Song format v43 (gated):** written only by a song that has such a path; its new section is a list of tagged chunks (tag, flags,
  length) - an unknown optional chunk is passed over, an unknown REQUIRED one refuses the song - so later data that doesn't change the
  sound needs no further version; the first chunk is SRCP. The first v43 save over an older file keeps that file beside it
  ("... (before sample folders).prv", the same safeguard as track names and notes). Songs without paths are written exactly as before.
- **Item 11 (owner-approved):** the arranger's block previews now name their lanes' tracks (tooltip) - one name in the pattern, mixer
  and arranger.
- **Items 22 + 54 and 43 (owner-approved designs) integrated:** activity tested further - a held note and a release tail (sounding
  through its release, then not); the planted note-on-counter control now fails 5 checks. Reused-block marks checked after CLONE IN
  PLACE, DEL, a move and UNDO. Subgroup routing does not exist yet: its activity check goes with the routing work.
- **D16 DIAGNOSTIC (new):** a timing and latency page (SONG's right-click or the command list): scheduling and audible positions and how
  far apart; the device's reported latency and its buffer shown apart with the sum the play line uses (so a double count is visible in
  the native check); calibration; load, blocks, missed deadlines, xruns; delay compensation in total and per track, instrument, effect,
  return and master, with any effect over the compensation limit. Read only.

Screenshots: `docs/design/production-workflow/PW01_audio_timing/poc/d16_diagnostic/` (before: none - a one-line summary in a menu).
Item 30 and the CP7 test additions change no screen.

## 1. Branch and commits
`pw/programme`, after `d4915c5` (the review recorded): the CP7 code commit and this `[skip ci]` documentation commit.

## 2. Tests
- FileTest **COMPAT-011** (new): no paths -> written as before (v37 for the golden song); with paths -> v43, both strings back, the
  sample intact; a 916-letter path whole; an unknown optional chunk passed over, an unknown required chunk refused ("saved by a newer
  version"). The three existing "newer than this build" checks now use v44 (one past this build's version, as before - tightened to
  the new version, not removed).
- Engine `PRV_ONLY=activity`: + the release tail and held note; planted control `PRV_PLANT_ACTIVITY=counter` fails 5 checks.
- ui2_test PW **97 / 97**: item 30 rewritten (origin kept, undo, save v43 with the song-relative path, reopen, project moved, folder gone,
  embedded / cleared, a song without origins still v37); item 11 + arranger; item 43 marks through clone / delete / move / undo; D16
  page (lines, device parts apart, read only, Esc).
- Full suites (idle): ctest **41 / 41** incl. heritage 152 / 152 (`evidence/pw_2026-12-21/ctest_linux_full_cp7.txt`), ui2_test **1788 / 1788**
  (`ui2_test_linux_full_cp7.txt`).

## 3. Proposals for review (recorded; independent work continues - review s4 / s7)
1. **The v43 tagged-chunk section** (above): the container for later Production Workflow song data that doesn't change the sound
   (optional chunks), and for data that does (REQUIRED chunks, refused by a reader that doesn't know them). Please confirm.
2. **Routing (review s4A)** - 8 subgroups, 8 inserts per mixer channel and master, 4 instrument inserts, GROUPS page, one destination
   per channel, pre / post sends, cycle refusal, PDC throughout, stable FX identifiers: the isolated prototype (RoutingGraph.h) holds the
   graph and its audio-thread lifetime rules; production integration changes the song format (more insert slots, groups, sends' pre /
   post, FX identifiers) and the mixer engine. **Written proposal for review: docs/engineering/PW_ROUTING_INTEGRATION_PROPOSAL.md**
   (stable FX ids resolved at load, 8 / 4 inserts numbered after today's, groups with one destination each, the prototype's compiled
   plan and hand-over, PDC at every merge, solo / mute convention, bit-identical legacy playback; four questions).

## 4. Still open (carried, not dropped)
PERFORMANCE / STUDIO mode switch (D16: minimum live latency, high-latency plug-in bypass with consent and restore, effective latency
and buffer advice); routing (above); D8 mod-to-mod; track reorder (A); bounce (D4); item 38's wider audit; every item marked not started
/ audit done below; native: VDC, activity CPU, DIAGNOSTIC figures on CoreAudio / ASIO, plug-in editor release.

## 5. Requirement-by-requirement progress (all 57 positions; item 19 blank)
| Item | Requirement | WP | ID | State at Checkpoint 7 (Linux only; none owner-accepted as final) |
|---|---|---|---|---|
| 1 | Adaptive FX control sizes (D1) | PW02 | PG-028 | Option B implemented, Linux-tested; native / owner testing pending |
| 2 | Morph Filter LFO SHAPE shown on the EQ page | PW04 | NEW-055 | Implemented, Linux-tested; native / review / owner pending |
| 3 | LOAD / EDIT / PARAMS selected outline like EQ / FX | PW02 | (PG-024 extended) | Implemented, Linux-tested; native / review / owner pending |
| 4 | Clear zero-amplitude line in the waveform editor | PW02 | PG-029 | Implemented, Linux-tested; native / review / owner pending |
| 5 | FX slot right-click menu (copy / cut / paste / clear ...) | PW04 | PF-029 | Implemented (CP6), Linux-tested; native / owner testing pending |
| 6 | User-configurable storage locations | PW11 | PF-030 | Not started |
| 7 | COLLECT ALL & SAVE / project bundle (installer, D5) | PW11 | PF-031 | Not started |
| 8 | Three bounce modes A / B / C (D4) | PW08 | PF-032 | Audit done; not implemented |
| 9 | Drag tracks to reorder (all references move) | PW07 | PF-033 | Not started |
| 10 | Eight inserts per mixer channel, master included | PW05 | PF-034 | Architecture: isolated prototype, Linux-tested; production integration after its review (routing, review s4A) |
| 11 | Shared track names; double-click mixer name = rename | PW05 | PG-030 | Implemented (owner-approved), arranger names added in CP7, Linux-tested; native / owner testing pending |
| 12 | Mixer EQ page shows only EQ | PW04 | PG-031 | Reproduced from the owner image; not implemented |
| 13 | Eight subgroups, GROUPS page, single destination, no cycles (D2, D3) | PW05 | PF-035 | Architecture: isolated prototype, Linux-tested; production integration after its review (routing, review s4A) |
| 14 | EQ hover: Hz, note, cents, dB | PW04 | PF-036 | Implemented (CP6, POLAR), Linux-tested; native / owner testing pending |
| 15 | Four instrument FX slots | PW04 | PF-037 | Audit done; not implemented |
| 16 + 50 | Song section jump: IMMEDIATE / END OF BLOCK (D11) | PW07 | PF-038 | Not started |
| 17 | Replacing a sample resets envelope / Amiga / settings | PW03 | PB-011 | Implemented, Linux-tested; native / review / owner pending |
| 18 | Popup drawn under the red outline | PW02 | PG-032 | Implemented, Linux-tested; native / review / owner pending |
| 19 | (blank in the PDF) | - | - | Blank in the PDF (kept) |
| 20 | CLEAR BLOCK in block edit menu, right-click, hamburger, commands | PW06 | PF-039 | Implemented (CP5), Linux-tested; native / owner testing pending |
| 21 | Missing keyboard shortcuts: audit and inventory | PW06 | PF-040 | Not started |
| 22 + 54 | Instrument usage highlight + activity indicators | PW03 | PG-033 | Owner-approved design, integrated (CP6/CP7), Linux-tested; native CPU measurement pending |
| 23 + 49 | Instrument-column selection, batch change, transpose | PW06 | PF-041 | Not started |
| 24 | Non-destructive note mute | PW06 | PF-042 | Not started |
| 25 | Animated genome logo (setting, reduced motion) | PW02 | PG-034 | Not started |
| 26 | Remove the track name from the title bar | PW02 | PG-035 | Implemented, Linux-tested; native / review / owner pending |
| 27 | Triplets: selected notes + per-track grid (D7) | PW06 | PF-043 | Not started |
| 28 | MONO / POLY per instrument (D6) | PW03 | PF-044 | Not started |
| 29 | Instrument volume = final instrument output after EQ / FX | PW05 | PB-012 | Audit done; not implemented |
| 30 | Replace sample opens the original sample's folder | PW03 | PG-036 | Implemented, kept in the song (v43, owner-approved) in CP7, Linux-tested; native / owner testing pending |
| 31 + 52 | AUTO INST toggle, default OFF (D13) | PW03 | PG-037 | Implemented, Linux-tested; native / review / owner pending |
| 32 | Note-triggered FX envelopes from MIDI / keyboard audition; AUTO by instrument | PW09 | PB-013 | Audit done; not implemented |
| 33 | Modulator-to-modulator routing, knob right-click, automate mod params (D8) | PW09 | PF-045 | Not started |
| 34 | Twisted Drum Lab (D9, D10) | PW10 | PF-046 | Concept received; not implemented |
| 35 | Plugin favourite resets the browser scroll | PW04 | PB-014 | Corrected (CP6), Linux-tested; native / owner testing pending |
| 36 | Remove a plugin from a slot | PW04 | PF-047 | Implemented (CP6), Linux-tested; a real plug-in's editor release NOT RUN natively |
| 37 | Red (optionally flashing) outline on the recording track | PW02 | PG-038 | Implemented (CP6, POLAR), Linux-tested; native / owner testing pending |
| 38 | Keyboard focus: each area consumes its own keys | PW06 | (PB-010) | In progress: INSTRUMENTS list corrected, Linux-tested; wider focus audit continues |
| 39 | Track meter vs mixer meter disagree | PW05 | PB-015 | Not started |
| 40 | EQ bypass, A / B, named presets (D12) | PW04 | PF-048 | Audit done; not implemented |
| 41 | Instrument SOLO by instrument identity | PW03 | PF-049 | Not started |
| 42 | Clone in Place for several selected positions | PW07 | PF-050 | Audit done; not implemented |
| 43 | Reused-block indicators (link, xN, occurrences) | PW07 | PG-039 | Owner-approved design, integrated (CP5/CP7), Linux-tested; native / owner testing pending |
| 44 | FOLLOW moves to the top transport beside LOOP | PW02 | PG-040 | Implemented (CP5), Linux-tested; native / owner testing pending |
| 45 | BUGS & REQUESTS: numbered entries, images, ZIP export | PW12 | PF-051 | Not started |
| 46 | NOTES button next to EDIT in the BLOCK section | PW11 | PG-041 | Implemented (CP6, POLAR), Linux-tested; native / owner testing pending |
| 47 | Optional cloud project folders + remote Song Notes.md (D14) | PW11 | PF-052; companion PF-053 (deferred, D14) | Not started |
| 48 | Fill operations (notes and FX) | PW06 | PF-054 | Audit done; not implemented |
| 49 | (combined with 23) | PW06 | PF-041 | Combined (row 23) |
| 50 | (combined with 16) | PW07 | PF-038 | Combined (row 16) |
| 51 | 16-channel track names scroll | PW02 | PG-042 | Implemented (after CP6, POLAR), Linux-tested; native / owner testing pending |
| 52 | (combined with 31) | PW03 | PG-037 | Combined (row 31) |
| 53 | HOME button beside MIXER | PW02 | PG-043 | Implemented (CP5), Linux-tested; native / owner testing pending |
| 54 | (combined with 22) | PW03 | PG-033 | Combined (row 22) |
| 55 | Display vs audible position; key-to-sound latency; PDC / VDC (D16) | PW01 | NEW-056 (investigation); PF-055 (VDC + modes) | In progress: VDC + live audition + D16 DIAGNOSTIC page (CP7), Linux-tested; PERFORMANCE / STUDIO switch not yet; native NOT RUN |
| 56 | Playback clock CURRENT / TOTAL (D15) | PW02 | PF-056 | Implemented (CP5), Linux-tested; native / owner testing pending |
| 57 | REPLACE INSTRUMENT - KEEP SETTINGS | PW03 | PF-057 | Not started |

## 6. Risks
1. **v43:** a song that remembers a sample folder no longer opens in Test Build 6 or earlier; the first such save keeps the older file
   beside it. Every instrument loaded from a file now gives a song a path, so most new songs will be v43.
2. The DIAGNOSTIC page reads mixer latencies on the message thread (the only thread that changes the mixer's effects) - no lock taken.
3. Native figures (device latency, CPU of the activity measurement) remain to be seen in the next authorised build.
