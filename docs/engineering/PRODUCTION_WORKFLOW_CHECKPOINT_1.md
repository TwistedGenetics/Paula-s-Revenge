# Production Workflow Programme — Checkpoint 1 (reconciliation, plans, first corrections)

20 Dec 2026. Brief: [docs/tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md](../tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md)
(word for word). Register: [PRODUCTION_WORKFLOW_REGISTER.md](PRODUCTION_WORKFLOW_REGISTER.md). Owner PDF and images:
[docs/design/production-workflow/](../design/production-workflow/README.md). For ChatGPT's independent review; Claude does not
accept its own work. Every result below is Linux unless it says otherwise; nothing here was built or run natively.

## Summary

| | |
|---|---|
| Branch | `pw/programme` (new), from `fix/macos-tb6-feedback` at `495575e` (Mac R3's code `3173331` + label `eca0bfa` + evidence) |
| Owner decisions received in this session | **D1 supersedes TB6 D4 option B** (owner, 20 Dec 2026, option 1) - CLAUDE.md, GOVERNANCE.md, ROADMAP.md updated, D4-B kept as history |
| Register | all 57 PDF positions mapped (19 blank); 56 requirements -> 52 rows + 4 combined; existing IDs reused, new ones reserved |
| Corrections made (Linux) | item 2 **NEW-055** (regression from MF-001), item 3 (PG-024 extended), item 4 **PG-029**, item 1 **PG-028** proof of concept (adaptive FX controls, D1) |
| Tests | ui2_test: new PW section (items 2, 3, 4); TB11 rewritten from D4-B's rule to D1's (s16); results in s20 |
| Blocked / waiting | owner: item 26's meaning; reviewer: architecture proposals s11-s14, the ID mapping; POC approval for item 1's layout |

## 1. Current branch and commit

- Programme work: `pw/programme` (this checkpoint's commits on top of `495575e`). Its own records; TASK.md is not touched.
- Base chosen: the Mac feedback branch, because it holds the code of the build the owner is testing (s2) - every owner
  screenshot is of that code (item 2's LFO SHAPE selector only exists since MF-001, `2ef95d2`).
- Not in the base: `b3.1/checkpoint-7`'s two Windows-candidate-2 commits after the merge-base `ca931bc` (`f4bd394` NEW-054
  test / app correction, `548e371` evidence). They touch `.github/workflows/build.yml`, `CMakeLists.txt` and
  `tools/gui_audit/ui2_test.cpp`, which the Mac branch also changed. The Mac -> `b3.1/checkpoint-7` integration stays a reviewed
  step (CLAUDE.md: integrate only after the compatibility review); PW work integrates after it, never around it.

## 2. Latest distributed builds (from STATUS.md and the run list; no artifact opened here)

| Platform | Build | Run | State |
|---|---|---|---|
| macOS | **Mac feedback R3** `beta.3.1-mac.3`, `integration/mac-feedback-3` (`eca0bfa`) | 49445325025 (15 Dec) | owner-authorised, every Mac gate passed; **the current Mac owner-testing build - most likely what the owner used for the PDF** (PDF dated 17 Dec; its item 2 image shows MF-001's selector, so R2 or R3) |
| macOS fallbacks | R2 (49418381697), Test Build 6 (49193381669) | | kept |
| Windows | none distributed in Beta 3.1: TB3 (NEW-031), TB4 (failed), TB5 / TB6 (NEW-043, no ASIO) withheld; Windows candidate 1 (49276934790) and 2 (49319731886: ASIO on, ui2_test 1357 / 1359) not distributed | | the last Windows package made for the owner: Private Beta 3 (run 48192702517, `e638d0b`, 9 Dec) |

The owner did not name the build; R3 is an inference, recorded as such. The first owner checklist will ask for the build
label (About / title) so every PDF item is tied to a build.

## 3. Protected work (unchanged by this programme)

The Windows task (TASK.md; Windows candidate 2 approvals, NEW-043 / NEW-053 / NEW-054, ASIO pinning and licence); the Mac
feedback work MF-001..MF-007 and its pending review; TB6 WP1-WP15 and its reviews; heritage DSP (152 renders, 8-bit / Akai,
CHOPPAGE, slices); song-format gating (v40 / v41 / v42); PR-AUD-001 restrictions; DSP-Lab read-only; Actions budget and Music
Production Protection; POLAR-first (every POLAR-only change in INTERFACE_ALIGNMENT_REGISTER.md - IA-036..IA-038 added).

## 4. Reconciliation of the 57 PDF positions

In the register (summary table + item detail). Item 19 is blank and kept blank. Combined as the brief asks: 16 + 50, 22 + 54,
23 + 49, 31 + 52. The PDF's numbers were read from the rendered pages (the list numbers are not in the PDF's text layer).

Audit findings that change what an item needs (source on `495575e`):

| Item | The brief assumed / asked | The source shows |
|---|---|---|
| 2 | investigate stale state | a regression from MF-001: the selector is hidden only by `refreshEffect()` - corrected (NEW-055) |
| 4 | make the zero line clearer | a zero line exists (`sk.rule`, 1 px, drawn **under** the wave): invisible under POLAR - corrected (PG-029) |
| 8 | extend bounce | BOUNCE THE HIGHLIGHTED NOTES already makes a new sample instrument with NO FX / INSTRUMENT FX / MIXER FX / ALL FX; modes A / B / C extend it |
| 10, 15 | 8 mixer inserts, 4 instrument slots | `kInserts = 3` is shared by instruments and mixer, and **slot numbers are global and saved in songs** (automation, modulation, the 9-16 track slots after the instruments'): one reviewed slot-numbering migration for both (s15) |
| 13 (D3) | selectable pre / post sends | a per-send PRE toggle already exists (`sendPre`, owner image p05_12) |
| 20 | add CLEAR BLOCK | it exists in the Block panel's right-click (with undo); missing from the EDIT menu, the hamburger menu and the commands |
| 29 | where is instrument volume | applied at the voice (`in.volume / 64`), **before** the instrument's EQ / inserts - consistent with the report |
| 31 / 52 | add AUTO INST | FOLLOW INSTRUMENT exists (pref `followInstrument`, default ON, hidden in the CAPTURE menu): D13 = a key + default OFF + the instrument-digit click |
| 48 | fill | "FILL WITH THE FIRST NOTE, EVERY..." exists in the highlighted-notes menu |
| 55 | PDC exists | yes; the display reads the **scheduling** position (`Player::uiLine`) - first lead (s11) |

## 5. Existing engineering ID mappings

Register, column "Existing IDs" and the item detail. Reopened: **PB-010** (item 38: arrows in the INSTRUMENTS list still move
the sequencer; PB-002 extended). Extended without a new ID: **PG-024** (item 3). Parents kept with new children: PF-022 -> PF-051,
PF-021 -> PG-041 / PF-052, PF-003 -> PF-038, PF-008 -> PF-033 / PG-042, PF-016 / PG-005 -> PF-050 / PF-039, PG-027 -> PG-028.

## 6. Reproduction priorities

1. **55** (NEW-056) - timing: display vs audible, key-to-sound (s11).
2. **17** (PB-011) - sample replacement resetting settings: a deterministic before / after field comparison of the load path.
3. **38** (PB-010) - focus: the INSTRUMENTS list's arrows, then every area in the brief's list (ui2_test focus routing).
4. **29** (PB-012) and **39** (PB-015) - gain stage and meter taps: numerical, with a limiter on the track.
5. **35** (PB-014) - starring a plug-in resets the list.
6. **2** - done (NEW-055).

## 7. Proposed new identifiers

Reserved in the register: PB-011..PB-015, PF-029..PF-057, PG-028..PG-043, NEW-056. Registered now: **NEW-055** (register_data.py,
regenerated). The reserved IDs go into paula_beta_feedback.json (generated register) once the review accepts the mapping.
Searched first: no reservation of these numbers in the design docs (PF-007's 42 / `~`, PF-013's 43 / `&` are command codes, not IDs).

## 8. Branch / worktree plan

One implementer (CLAUDE.md: no subagents), so "parallel" = independent branches and CI in flight while local work continues
(PARALLEL_PROGRAMME.md s1). Branches, each from `pw/programme`, integrated back into it after review:

| Stream | Branch | Packages | Starts |
|---|---|---|---|
| A POLAR | `pw/a-polar` | PW02, PW04 | now (low-risk corrections on `pw/programme` itself until the first package needs isolation) |
| B Editing | `pw/b-editing` | PW03, PW06, PW07 | after the song-data steward's format proposal (s15) for 24 / 27 / 9 |
| C Audio architecture | `pw/c-audio` | PW01, PW05 | investigation now; engine changes after the routing review |
| D Rendering / modulation | `pw/d-render-mod` | PW08, PW09 | after C's event / latency interfaces are agreed |
| E Project / reporting | `pw/e-project` | PW11, PW12 | after the storage review (s13); PW12's attachments may start earlier |
| F Drum Lab | `pw/f-drumlab` | PW10 | research and an isolated prototype now (no song format) |

## 9. Shared components: ownership and dependencies

| Component | Owner | Others change it only through |
|---|---|---|
| `engine/Mixer*`, `MixerTypes.h` (slots, routing, latency) | C | the reviewed routing graph (PW05) and the slot migration (s15) - incl. PW04's 4th slot |
| `engine/Player*` (voices, events, positions) | C | agreed interfaces: mono / poly (28), instrument solo (41), note events for modulation (32), queued jumps (16) |
| `engine/Song.h`, `SongFile.cpp` (format) | song-data steward (`pw/programme`) | one gated-format proposal covering every PW persistence change (24, 27, 40, 15 / 10, 9, 47) |
| `ui/MixerPage*` | A (FX / EQ pages), C (strips, GROUPS page) | sequenced: A's item 1 / 5 / 12 / 14 / 36 / 40 first, C's mixer work after the review |
| `ui/PatternEditor*`, `History*` | B | B owns selection, track identity and undo |
| `engine/Modulation*`, `DeviceMods*`, `ui/DeviceModPanel*` | D | extends TB6's ModEngine (no second engine) |
| `engine/Bounce*` | D | reuses the render path (PR-AUD-024 / 025) |
| `EditorPolarR2.cpp`, `ui/Panels*` (main layout, instrument panel) | A | B / E add keys through A's layout (AUTO INST, NOTES, HOME, clock, SOLO) |
| `ui/NotesPanel*`, prefs, sidecars, archives | E | file I/O never on the audio thread |

## 10. Revised roadmap

ROADMAP.md: the PW items added to Beta 3.1, 4, 5 and 6 as the brief's s17 proposes, nothing removed; the D1 rule change noted.
GOVERNANCE.md decisions log: the programme (17 Dec) and D1 superseding D4-B (20 Dec).

## 11. PW01 audio timing / PDC investigation plan (item 55, NEW-056)

Facts from the source: tracks are aligned to the slowest (`trackAlign`), returns per PR-AUD-013, `Mixer::totalLatency()`
includes the master's inserts; the GUI's playing line (`Player::uiLine` / `uiSeqPos` / `uiBlock`) is stored when the audio thread
**schedules** the line. Hypothesis: display = scheduling position, sound = scheduling + compensated latency (78.3 ms with
FASTERMASTER on the master, owner image p18) + the device's output latency.
Plan, in order, each with evidence before any engine change:
1. Deterministic test: a song with a known-latency test insert on the master (the VST3 test plug-in can report latency) -
   record (block, uiLine) and the sample where a click appears in the output: the offset should equal the reported latency.
2. Key-to-sound: the jam path's added latency from the same insert (a MIDI note in, the sample index of its onset out).
3. Device latency: what JUCE reports (`getOutputLatencyInSamples`) per platform, logged natively in the next scheduled build
   (diagnostic only, no build for it alone).
4. Design (for review): timestamped GUI positions - the audio thread publishes (sample time, line) pairs in a bounded ring;
   the GUI shows the line for `now - (compensated latency + device latency) + manual offset` (D16 STUDIO); PERFORMANCE and
   DIAGNOSTIC as the brief's s5.3; meters / scopes already measured after compensation are not delayed twice.
Acceptance (brief s5.5): within one sample at summing points for reported latency; visual within one display refresh after
calibration, measured, never claimed; errors in ms and in sixteenths at 170 BPM (88.24 ms).

## 12. PW05 subgroup architecture proposal (items 10, 11, 13, 39; D2, D3)

- One directed acyclic routing graph: nodes = 16 tracks, 8 groups, 2 returns, master; each node exactly one primary
  destination (master or a group; D2) - no copy of the signal. Sends are separate edges (pre / post, D3 - per send, as today's
  `sendPre`). Cycle check on every edit (including through returns); a refused edit says why; the own-group key disabled.
- Evaluation order: a topological order computed off the audio thread when routing changes, swapped in atomically (no lock,
  no allocation on the callback); unused groups cost nothing (no buffers processed, no effects instantiated).
- PDC: each node's latency = its inserts + the longest input path; every summing point aligns its inputs to the slowest
  (generalises today's track / return alignment); the master's latency reported once; sidechain sources aligned to the
  ducked node's input.
- Inserts: 8 per channel (item 10) needs the slot migration in s15; groups get their own slot range.
- Gain / meters (29, 39): one documented signal-path diagram with tap points; the tracker header meter and the mixer meter read
  the same post-fader tap by default, with optional pre-insert / pre-fader diagnostic taps.
For independent review before any engine change; worst-case CPU / RAM / instance analysis comes with the prototype.

## 13. PW11 project storage and archive proposal (items 6, 7, 46, 47; D5, D14)

- Storage locations (6): an app setting per content kind (list in the brief), each with browse / reset / open; unavailable or
  read-only destinations stop the save with a message (no silent fallback); changing a default never moves files.
- Project folder (47): optional `<Name>/` with `<Name>.prv` (still self-contained), `Song Notes.md` (UTF-8), `Project.json` (stable
  project ID, notes revision, content hashes), `Exports/`, `Versions/`, `Images/`, `References/`, `Presets/`. Create Project /
  Convert Song to Project copy, never move, the original.
- Notes sync: on open, the sidecar's hash vs the last synchronised revision decides: unchanged / external newer (load) / both
  changed since the same revision (keep both, offer merge); atomic writes (temp + rename); never timestamps alone; file watching
  off the audio thread.
- Archive (7): ZIP with a manifest (SHA-256 per file), the song, used samples, user instruments / presets, notes, optional stems
  / mixdown / preview, and the **installer only when its exact file is available and verified** (D5 default on; the app records
  its own version, platform, commit and checksum; it never builds or claims an installer it can't verify). Third-party plug-ins:
  identity, version and state only, never binaries. Restore: to a new folder, path-traversal rejected, a missing-dependency
  report.
Format: no change to `.prv` needed for 6 / 7 / 47 (sidecars); any later change goes through the gated-version rule.

## 14. PW10 Twisted Drum Lab proof-of-concept plan (item 34; D9, D10)

Isolated prototype (no song format): a POLAR page component driven by a standalone data model (16 lanes x 8 banks, 2 / 4 / 8
bars) reusing the Player's sample voice, envelope and filter code through the existing instrument structures. Deliverables as the
brief's s14.8, in this order: POLAR mock-up from the running component (concept E as the guide) -> 16-lane layout and bank editing
-> step editing with tracker command semantics -> MIDI pattern switching (immediate / quantised) -> tracker export (multi-lane,
capacity warning, no overwrite) with the Jungle example (kick, snare, ghost snare, closed / open hat, percussion) -> rendered
export through the bounce engine -> resource assessment and a format proposal. Owner approval before any production integration.

## 15. Compatibility risks

1. **Slot numbering** (items 10, 15): slot numbers are positional and saved in automation / modulation; adding inserts must append
   new ranges (as tracks 9-16 did) with a mapping, never renumber - old songs must load and sound the same.
2. Track reordering (9): every track-indexed field and slot range remapped atomically; ordering-dependent behaviour named.
3. Note mute (24), triplets (27), EQ A / B (40), mono / poly (28): new song data -> one gated format proposal (v43 or later),
   written only by songs that use it.
4. Instrument volume stage (29): moving the gain changes old songs' level into their effects -> per-song opt-in or an exact
   equivalent, measured.
5. AUTO INST default OFF (D13): a behaviour change for existing users (the pref key keeps their explicit choice).
6. Adaptive FX layout (1): a layout change only; no parameter, range or saved value changes.

## 16. Test strategy

Deterministic first (engine tests, ui2_test sections named by PDF item), timing measurements separate (CLAUDE.md), native
checks in the next **scheduled** build only, DSP-Lab for audio-path changes (s17), owner checklists incremental with the PDF
number beside each test (brief s23). The one test whose rule changed: **TB11** (fxDeviceStandard) encoded D4-B ("every effect's
knobs 12 units"); rewritten to D1's rule - one size within an effect, every effect within the limits, fewer controls never
smaller, DIMENSION larger than VAST at 1440 x 940, nothing overlapping and clear of the modulation section. This follows the
owner's decision; it is not a weakened test (the old expectation is no longer the product's rule).

## 17. Independent review requirements

ChatGPT: the ID mapping (s4, s5, s7); PW01 plan (s11); PW05 architecture (s12); PW11 architecture (s13); PW10 POC plan (s14); the
slot migration (s15.1); the corrections in s20 and the TB11 change. DSP-Lab: PW01 / PW05 measurements, item 29, mono / poly, bounce
alignment, modulation evaluation - each through the existing request process (no DSP-Lab product development).

## 18. Owner decisions already approved

D1-D16 (brief s3) and, this session, **D1 supersedes D4-B** (option 1, 20 Dec 2026: min / max sizes, concept A).

## 19. Genuinely unresolved decisions

1. *(Answered by the owner, 20 Dec 2026, 20:59: the song name stays on the main bar; done - s20b.)* **Item 26 - which "track name" goes from which title bar.** Two candidates: (a) the in-app title strip's centred song name
   capsule ("AMEN DREAD" with the unsaved dot), or (b) the window title (`Twisted Tracker - <song> * [BLOCK 003: NAME]`, the
   macOS / Windows title bar), whose block name changes as you move. The owner calls songs "tracks", and his screenshots show
   only the in-app strip. Proposal: (b) drop the song and block from the window title, keep "Twisted Tracker"; leave (a), which
   is where the song is named and its unsaved state shows. To confirm before changing.
2. (For the reviewer, not the owner) whether the reserved IDs should enter paula_beta_feedback.json now or after the review.

## 20. Approved work started (evidence)

| Item | ID | Change | Evidence |
|---|---|---|---|
| 2 | NEW-055 | `MixerPage::updateVisibility` hides MF-001's LFO SHAPE selector with the other effect controls | before / after: `docs/design/production-workflow/PW04_fx_eq_workflow/poc/`; ui2_test PW checks |
| 3 | PG-024 ext. | POLAR: LOAD / EDIT / PARAMS lit while their page is up; one key (the one that opened the page); other skins unchanged (IA-036) | `PW02_polar_interface/poc/item03_*`; ui2_test PW (POLAR and MUTATOR) |
| 4 | PG-029 | POLAR: a light zero line over the wave in each lane, every zoom (IA-037) | `PW02_polar_interface/poc/item04_*`; ui2_test PW (silent stereo sample: a line per lane) |
| 1 | PG-028 | POLAR: adaptive dial 10-26 units, columns spread, grid centred, modulation section kept below (IA-038) - **POC for the owner's approval before integration**; graphs / envelopes inside the modulation section still at their fixed body (next step) | `PW02_polar_interface/poc/item01_*` (6 effects x 3 sizes, before = D4-B, after = D1); TB11 |

### 20a. Linux results (20 Dec 2026; Xvfb + openbox; `PRV_DEV_FAST` Release build of the GUI tools; nothing else running)

- **ui2_test full run: 1701 / 1701 PASSED** (output: `evidence/pw_2026-12-20/ui2_test_linux_full.txt`), including the new PW
  section (15 checks) and TB11 under D1 (13 checks). ctest not run: no engine or DSP file changed (only `Source/ui/*`,
  `PluginEditor.*`).
- **Planted controls**: with item 2's line and item 4's POLAR line removed, the PW checks for items 2 and 4 FAIL (3 failures:
  "selector 1" on the EQ page at both sizes; "0 lines"), so the checks can fail.
- An earlier full run (same day, before two layout corrections) had **4 failures**, kept on record: MF-001's "selector right
  after LFO DEPTH, nothing overlapping" at 1024 / 1280 / 1440 - item 1's first layout counted MORPH FILTER's rows in a
  different order from the one it places them in, so its fourth row ran into the instrument spectrum; corrected (the count uses
  the placement's order and the on / off keys' span on the same width) and passing (macFeedback 332 / 332); and TB7 "DETACH with
  the app's window moved - its window opens over the app's window (centre 65, 84 in 325 160 1440 940)" once - the known
  environment-sensitive **NEW-050** (Linux / Xvfb), passing in the next full run; threshold unchanged.
- A test-harness detail found and fixed in the PW section: the editor's timer does the page keys every other call (30 a
  second), so the checks call it twice; and MF-001's overlap check now evaluates before its message is built (argument order is
  unspecified, so its overlaps were never printed).
- Screenshots: `docs/design/production-workflow/PW02_polar_interface/poc/` and `PW04_fx_eq_workflow/poc/` (READMEs there).
- **Not done**: anything native (no build started - the next scheduled build carries these, after review); DSP-Lab (no audio
  change); owner confirmation. None of this is in an owner build.

### 20b. After the owner's answers (20 Dec 2026, 20:59)

Owner: **item 1's POC approved; item 26 - the song name stays on the main bar** (GOVERNANCE.md decisions log).

| Item | ID | Change | Evidence |
|---|---|---|---|
| 26 | PG-035 | the window title is `Twisted Tracker` only (was `Twisted Tracker - <song> * [BLOCK nnn: NAME]`); the main bar's song box unchanged | compiled (`StandaloneApp.cpp`); no automated check (the standalone window isn't in the test harness) |
| 31 / 52 | PG-037 | **AUTO INST**: new setting `autoInst`, off by default (D13); off - only a click on a note's instrument number picks the instrument; on - FOLLOW INSTRUMENT as before; POLAR key beside NOTE-OFFS (IA-039), the CAPTURE menu and the View menu's Auto Instrument in every skin; manual (index / print) updated | ui2_test PW (POLAR, MUTATOR); `PW03_instrument_workflow/poc/` |
| 17 | PB-011 | **root cause found, not yet corrected**: the load replaces the whole instrument (register item detail); correction designed - the loop / slice / stretch rules go to the reviewer first | source |

### 20c. Linux results after 20b

**ui2_test full run: 1713 / 1713 PASSED** (`evidence/pw_2026-12-20/ui2_test_linux_full_2.txt`; the PW section now 27 checks, with
AUTO INST in POLAR and MUTATOR). Idle machine, Xvfb + openbox. Not native; nothing built for the owner.

### 20d. Item 17 (owner, 20 Dec 2026, 21:10: "no that's fine" - clear the old sample's loop, START / END and slices, say so, UNDO)

| Item | ID | Change | Evidence |
|---|---|---|---|
| 17 | PB-011 | `prv::loadSampleInto` / `sampleLoadClears` (SongOps): replacing a sample keeps every instrument setting; the old sample's START / END, loop and slices cleared and named in the status line; UNDO restores; the stretch refits; an empty slot / synth / plug-in gets a new instrument as before; both load paths | ui2_test PW (5 checks; planted control: 2 fail with the old swap) |

### 20e. Linux results after 20d

**ui2_test full run: 1718 / 1718 PASSED** (`evidence/pw_2026-12-20/ui2_test_linux_full_3.txt`; PW section 32 checks). Idle machine.
Not native; nothing built for the owner.

