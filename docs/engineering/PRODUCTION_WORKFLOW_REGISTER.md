# Production Workflow Register (PW01-PW12)

Programme: [docs/tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md](../tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md) (owner-approved
brief, 17 Dec 2026; decisions D1-D16). Owner PDF and images: [docs/design/production-workflow/](../design/production-workflow/README.md).
First checkpoint: [PRODUCTION_WORKFLOW_CHECKPOINT_1.md](PRODUCTION_WORKFLOW_CHECKPOINT_1.md).

**This file is the permanent map from the owner PDF's item numbers (1-57) to engineering IDs.** The PDF number never changes
meaning; item 19 is blank and stays blank. Hand-maintained (unlike the generated registers): an item's row changes only with
evidence, and nothing is deleted.

## How to read it

- **Class** (brief s2): EX existing functionality · EXC existing, needs correction · REG regression · EXT extension of an existing
  feature · NEW new feature · ARCH architectural change · REPRO requires reproduction · POC requires design / proof-of-concept
  approval · BLK blocked by a dependency or decision · AIV awaiting independent verification · AOA awaiting owner acceptance.
  An item can carry several.
- **Existing IDs**: what the source and registers already hold (checked on `pw/programme`, base `495575e` = the Mac feedback R3
  code, the build the owner is most likely testing). Mapped, never merged: their histories stay where they are.
- **New ID**: `NEW-0xx` for engineering defects (register_data.py); `PB-` / `PF-` / `PG-` for owner bugs / features / GUI items
  (paula_beta_feedback.json). **All registered 20 Dec 2026** after the PW Checkpoint 1 review (s4): PB-011..PB-015, PF-029..PF-057,
  PG-028..PG-043 in paula_beta_feedback.json, NEW-055 / NEW-056 in register_data.py (generated registers regenerated). Conflict
  check first: the highest in use on `b3.1/checkpoint-7`, `integration/windows-candidate-2`, `integration/mac-feedback-3` and
  `fix/macos-tb6-feedback` were PB-010, PF-028, PG-027, NEW-054.
- **Status** (brief s18): Not started · Audit done · Reproduced · Implemented · Compiled · Automated tests passed (Linux) · Native
  tests passed · Independently verified · Owner accepted. Linux results are never native validation.
- **Pri**: P0 critical investigation / regression the owner hits now · P1 workflow blocker · P2 planned feature · P3 later / research.
- **Stage** (brief s17): B3.1 · B4 · B5 · B6 · PRE (pre-release) · RC.

## Summary

| PDF | Requirement (short) | WP | Class | Existing IDs | New ID | Pri | Stage | Depends on | Status |
|---|---|---|---|---|---|---|---|---|---|
| 1 | Adaptive FX control sizes (D1) | PW02 | EXT, POC | PG-027, PG-022, PG-024, TB6 WP4 / WP8 | PG-028 | P1 | B3.1 (POC) / B5 | owner approval of the POC; PW04 item 15 | Knobs: POC approved by the owner (20 Dec). Modulation section adaptive (CP2). **Option B approved (PW CP2 review, relayed by the owner 20 Dec) and implemented (CP3)**: EXPAND gives the section the whole FX workspace where not all fits; `< EFFECT CONTROLS` back; tab / values kept; graph at 1440. Validation repeated: every built-in effect x tab x 5 sizes, in place and expanded (Linux 5 / 5; planted control fails). Native, owner pending |
| 2 | Morph Filter LFO SHAPE shown on the EQ page | PW04 | **REG** (MF-001) | MF-001 (`2ef95d2`) | **NEW-055** | P0 | B3.1 | - | **Reproduced (Linux), corrected, automated tests passed (Linux)**; native / review / owner pending |
| 3 | LOAD / EDIT / PARAMS selected outline like EQ / FX | PW02 | EXC | PG-024, PG-022 | (PG-024 extended) | P1 | B3.1 | - | **Implemented, automated tests passed (Linux)**; native / review / owner pending |
| 4 | Clear zero-amplitude line in the waveform editor | PW02 | EXC | existing faint line under the wave | PG-029 | P1 | B3.1 | - | **Implemented, automated tests passed (Linux)**; native / review / owner pending |
| 5 | FX slot right-click menu (copy / cut / paste / clear ...) | PW04 | EXT | PF-025 (automation menu) | PF-029 | P1 | B3.1 | item 36; PW09 (modulation entry) | **Implemented, automated tests passed (Linux)** (CP6): one menu on every FX slot (strips, channel inserts, effect tabs, instrument FX row), one clipboard; effect vs automation vs modulation kept apart; one undo each; native / owner pending |
| 6 | User-configurable storage locations | PW11 | NEW | PF-019 (autosave settings) | PF-030 | P2 | B6 | PW11 architecture review | **PW-WP3: implemented, automated tests passed (Linux)** (25 Dec, `pw/wp3-storage` 2520179; PW_WP3_PACKAGE_REPORT.md); native / independent review / owner pending |
| 7 | COLLECT ALL & SAVE / project bundle (installer, D5) | PW11 | NEW, ARCH | PF-011, PF-015 / PF-016, PF-019 | PF-031 | P2 | B6 | items 6, 47; installer provenance | **PW-WP3: implemented, automated tests passed (Linux)** (25 Dec, `pw/wp3-storage` 2520179; PW_WP3_PACKAGE_REPORT.md); native / independent review / owner pending |
| 8 | Three bounce modes A / B / C (D4) | PW08 | EXT | existing BOUNCE (highlighted notes -> new instrument, 4 FX choices); PR-AUD-024 / 025 | PF-032 | P2 | B4 | PW03 item 57 (shared replacement); PW01 latency trim | Audit done; **CP13 (CP12 review priority 2, part 1)**: stems per group (after its fader, lined up), a bounce with the mixer through the group that reaches the master, bounce = live playback (latent plug-ins, tails, nested groups); **CP14 (CP13 review priority 1)**: modes A / B / C on the engine side (one instrument alone, raw / processed, a group, NORMALISE, progress / cancel, scope check with clone-and-remap, the one note's place, what moves its effects - printed / not copied / live), AS RECORDED instruments (A / B / C in the whole song within 1.3e-4 of the original; IREC), stems named against doubling with 00 STEMS GUIDE.txt, NEW-063 (lanes to the range's end); POLAR POC for review (PW08_bouncing/poc/); final GUI after the review; BOUNCE_MODES.md; Linux only **CP19: implemented** (every bounce responsive and protected, plug-in safeguards, the range export's mix check; D3 = A) - automated tests passed (Linux); native / owner pending |
| 9 | Drag tracks to reorder (all references move) | PW07 | NEW, ARCH | PF-008 | PF-033 | P2 | B4 | PW05 (routing refs), PW09 (mod targets) | **Implemented (CP13, CP12 review priority 1)**: drag a track's name or MOVE THIS TRACK LEFT / RIGHT; every reference moves, each track keeps its Paula channel (TCHN), the engine's state moves with it, one undo step, refused while playing; Linux only - native / owner pending |
| 10 | Eight inserts per mixer channel, master included | PW05 | ARCH, NEW | - (kInserts = 3) | PF-034 | P2 | B6 | slot-numbering migration (s4 of the checkpoint) | Audit done. **Isolated routing prototype (CP3)** - Source/engine/RoutingGraph.h, engine tests (PRV_ONLY=routing): destinations, groups, pre / post sends, loops refused, PDC at every summing point, the compiled graph's lifetime across threads. Identifier architecture approved (PW CP2 review s5). **Mixer architecture approved (CP7 review, decisions 1-4, 13 stages).** **CP8: stage 1 persistent FX ids (FxIdentity.h, required FXID chunk only when ids differ from the legacy mapping; COMPAT-013, ui2_test) and stage 2 hardened chunk reader (COMPAT-012), Linux-tested**; **CP9: stages 3-5 - track destinations, 8 nested groups in the mixer (no routing: the unchanged path, hash-checked), ROUT chunk, GROUPS page (POLAR)**; stages 6-13 next; **CP10**: FX ids per song (clipboard), strict FXID, targets bound at once, lock holds measured; **CP11 (stage 6): 8 inserts on every track, return, group and the master (new slot numbers after the old ones, REQUIRED INS8 only when used); adaptive POLAR strips (as many as fit with a useful fader, +n / LESS for all 8), channel page 8, A / M marks; every built-in effect and a plug-in in every new kind of slot tested; Linux - native NOT RUN, owner testing pending** **CP16 (CP15 review s2)**: the strips' rows adapt - all 8 inserts on every strip whenever they fit with a practical fader (at 1280 x 800, 1440 x 940, 2056 x 1224 and 2560 x 1440 in all three views); +n only for less room - implemented, Linux-tested; native / owner pending |
| 11 | Shared track names; double-click mixer name = rename | PW05 | EXT | PG-006, PG-019 | PG-030 | P1 | B3.1 / B4 | - | **Implemented, automated tests passed (Linux)** (CP6, POLAR; **owner-approved 21 Dec**): strips show the song's names, click picks, double-click renames (one undo), EQ opens the channel; CP7: the arranger's lanes name the tracks (tooltip); native / owner pending |
| 12 | Mixer EQ page shows only EQ | PW04 | EXC | PG-021, PG-022 | PG-031 | P1 | B3.1 | - | **Outstanding until 22 Dec 2026** (owner testing of PW.1: the mixer EQ page still showed inserts, sends, fader and AUTO knobs). **CP15: implemented, provisional pending review** - POLAR: a track's channel page is its EQ only (the EQ across the page, spectrum, hover readout, point controls, < >); inserts / sends / fader on the strips; AUTO knobs' CLEAR on the strip name's menu; other skins keep the combined page; group EQ pages follow item 13's group EQ (proposal). Linux (ui2 item 12 at three sizes); before / after screenshots; native NOT RUN; owner acceptance pending **CP16 (CP15 review s7)**: the same EQ-only page for a group's, a return's and the master's EQ (on any skin), hover readout kept - implemented, Linux-tested; native / owner pending |
| 13 | Eight subgroups, GROUPS page, single destination, no cycles (D2, D3) | PW05 | ARCH, NEW, POC | pre / post send toggle exists (`sendPre`); PR-AUD-013 | PF-035 | P2 | B6 | PW01 routing graph; independent review | Audit done. Routing prototype as item 10 (CP3): 8 groups, one destination per channel, cycle prevention, PDC. **Approved (CP7 review decision 4: nested groups, 8 subgroups, one primary destination, no cycles / duplicated paths, pre / post sends, PDC, GROUPS page; decision 2: DAW-style group solo)**; integration from stage 3. **CP9: groups in the engine (fader, balance, mute, pre / post sends, nesting, loops refused), saved in ROUT, GROUPS page - Linux-tested**; group solo (stage 9), group inserts (stage 6) next; **CP10**: ROUT marked optional refused; **CP11: group inserts with delay compensation at every merge (stages 7 / 11), group SOLO (stage 9, DAW-style table MIXER_MUTE_SOLO.md), group meters from the shared heard meters (stage 10); Linux** **22 Dec 2026, owner testing of PW.1: PARTIALLY IMPLEMENTED** - missing: G1-G8 under PAN on every track, a GROUPS mixer like the main mixer (with the returns and the master) beside DUCK, group EQ, returns routed to groups, groups as DUCK destinations. **CP15**: G1-G8 under PAN on all 16 tracks (1-8 / 9-16 / ALL 16; one destination; again: the master; tooltip names the group; undo; saved) and the GROUPS view built from the main mixer's own strips (8 groups, SEND A / B, master; GROUPS beside DUCK; no track-destination panel) - **implemented, provisional pending review**; group EQ, return routing and group ducking - **architecture proposal for review** (PW_SUBGROUP_COMPLETION_PROPOSAL.md), not implemented; Linux only **CP16 (CP15 review s3-s6)**: group EQ (GREQ), returns' G1-G8 into groups in one topological graph with longest-path PDC, held sends and handover postponement (RDST), every group strip complete - implemented, Linux-tested; **subgroup ducking: measured, proposal C revised for review (PW_DUCK_PROPOSAL_C_REVISED.md) - not implemented**: item 13 stays **partially implemented** **CP19: implemented** (subgroup ducking - rule 1, exactly once, lined up, LINE UP / DKGR; D1 / D2 = A) - automated tests passed (Linux); native / owner pending |
| 14 | EQ hover: Hz, note, cents, dB | PW04 | NEW | - | PF-036 | P1 | B3.1 / B4 | - | **Implemented, automated tests passed (Linux)** (CP6, POLAR): Hz, note + cents (A4 = 440), curve gain and, apart, spectrum level; inside the graph; native / owner pending **CP16**: the hover readout on every EQ page (groups, returns, master too - the same graph) |
| 15 | Four instrument FX slots | PW04 | ARCH, EXT | - (kInserts = 3, shared with the mixer) | PF-037 | P2 | B4 | item 10 (one slot migration); format review | Audit done; **CP11 (stage 6): implemented - 4 per instrument (the row, the FX page tabs, the channel page; the 4th in INS8); Linux, owner testing pending** |
| 16 + 50 | Song section jump: IMMEDIATE / END OF BLOCK (D11) | PW07 | NEW | PF-003, PR-AUD-019 | PF-038 | P2 | B4 | PW01 (audible position) | **PW-WP2: implemented** (f72fb59, 7cb4306) - Player::cueSongPos (NOW at the next line from the position's top / when the block ends - last line, Dxx / Bxx, line loop end); while the song plays a click on a position (list / arranger) or a section's name jumps by the app setting (WHEN THIS BLOCK ENDS default / NOW / ONLY SELECTS), again calls it off; the position menu leads with both; the arranger rings the waiting one (NEXT / NOW); LOOP SECTION / SELECTION clicks unchanged. EngineTest songjump, ui2_test songJumps 8 / 8; heritage 152 / 152 unchanged; Linux; native / owner pending |
| 17 | Replacing a sample resets envelope / Amiga / settings | PW03 | EXC (not a regression) | - | PB-011 | P0 | B3.1 | - | **Implemented, automated tests passed (Linux)**; CP1 review's verification list covered by tests (CP2 s4) and an engine test replacing samples while they play - **ASan / UBSan clean, planted use-after-free reported**; native / review / owner pending |
| 18 | Popup drawn under the red outline | PW02 | EXC | PB-002 / PB-010 (the outline) | PG-032 | P1 | B3.1 | - | **Reproduced (Linux: the line crossed the open list), corrected (the focus line skips an open choice list), automated tests passed (Linux)**; planted control fails; native / review / owner pending |
| 19 | (blank in the PDF) | - | - | - | - | - | - | - | Kept blank |
| 20 | CLEAR BLOCK in block edit menu, right-click, hamburger, commands | PW06 | EXT | Block panel right-click already has CLEAR BLOCK (Panels.cpp); PG-005 | PF-039 | P1 | B3.1 | - | **Implemented (CP5), automated tests passed (Linux)**: CLEAR BLOCK... asks first, names the song's positions when the block is reused, clears notes and commands only (the block, lines, name, positions stay), one undo; block title menu, the block panel's MORE, the pattern's right-click, the command list (main menu). No shortcut assigned yet (item 21's audit). Native / review / owner pending |
| 21 | Missing keyboard shortcuts: audit and inventory | PW06 | EXT | tools/make_shortcuts.py, command registry | PF-040 | P2 | B4 | item 38 focus policy | **PW-WP1: audit done, proposal for the owner** (PW_WP1_SHORTCUT_AUDIT.md): 224 actions inventoried (ui2_test shortcutInventory); finding F1 - Cmd+K shows no keys for on-screen buttons; keys K1-K10 proposed (NEW, LOOP, CLONE IN PLACE, CHANGE INSTRUMENT, FILL, CONDITION, instrument SOLO, track MUTE / SOLO, ARRANGER, MODULATION); none wired in until the owner picks (~3 h after); then: **K1-K10 implemented, Linux-tested** (24 Dec, `34402eb` on `pw/mod-v4`; owner-approved as proposed 23 Dec; ui2_test keys21 2 checks; README Keys); F1 (Cmd+K showing buttons' keys) still open; native / owner pending · F1 proposal: PW_WP3_IMPLEMENTATION_PLAN.md s5 (25 Dec; to agree) · **F1 implemented** (25 Dec, PW-WP3, WP3-D5): Cmd+K shows and finds 56 shortcuts; native / review / owner pending |
| 22 + 54 | Instrument usage highlight + activity indicators | PW03 | NEW, POC | - | PG-033 | P2 | B5 | PW01 (VDC for "sounding") | **POLAR proof owner-approved (21 Dec) - integrated** (CP6; CP7: a release tail and a held note tested; planted counter control fails 5 checks): the five states, track and bank indicators; CPU overhead to measure in the next authorised native build; subgroup routing: with routing (not yet); native NOT RUN |
| 23 + 49 | Instrument-column selection, batch change, transpose | PW06 | EXT | PatternEditor column selection | PF-041 | P1 | B4 | PW07 (undo / song data) | **PW-WP1: implemented** (dc8d586) - the instrument numbers highlighted alone (Shift+Up / Down in them, a drag or Shift-click in them; outlined), Up / Down step them (01 - 3F, no wrap; the list follows), the lane's right-click with CHANGE INSTRUMENT... first, Delete / copy / paste / Alt+drag on the numbers alone; CHANGE INSTRUMENT... and TRANSPOSE... appended to the highlighted notes' menu, Cmd+Up / Down transpose a highlight (the track without one, as before); one undo step each; no song-format change. ui2_test patternLanes 19 / 19 (planted controls), Linux; native / owner pending |
| 24 | Non-destructive note mute | PW06 | NEW, ARCH (format) | - | PF-042 | P2 | B4 | format proposal review | **PW-WP1: proposal for review** (PW_WP1_NOTE_MUTE_TRIPLETS_PROPOSAL.md): option A - the note's top bit plus a REQUIRED NMUT chunk (gated); one owner question (does a muted note's effect column still apply?); ~8.5 h after approval; then: **option A implemented, Linux-tested** (24 Dec, `74e7e54` on `pw/mod-v4`; owner 23 Dec: option A, the note and its commands suppressed; PW_ITEM24_PACKAGE_REPORT.md; COMPAT-030, notemute, ui2 mute24); native / owner pending |
| 25 | Animated genome logo (setting, reduced motion) | PW02 | NEW | PF-010 (branding) | PG-034 | P3 | B5 | - | Implemented (PW.10; off unless switched on); in the PW.10 studio build; NEW-104 open (looks) |
| 26 | Remove the track name from the title bar | PW02 | EXC | PF-010, PF-019 (title status) | PG-035 | P2 | B3.1 | - | **Implemented** (owner 20 Dec: the window title only; the song name stays on the main bar); compiled; no automated check (the window title is the standalone app's); native / owner pending |
| 27 | Triplets: selected notes + per-track grid (D7) | PW06 | NEW, ARCH | - | PF-043 | P3 | B4 | timing-resolution study; format review | **PW-WP1: timing study done, proposal for review** (PW_WP1_NOTE_MUTE_TRIPLETS_PROPOSAL.md): option 1 TRIPLETS... on a lane's highlight with Mxx (format-free; error at most 1/256 line, 0.34 ms at 174 BPM), ~4 h; option 2 a lane in triplet time (Player architecture + format) after review; owner question on which is meant; then: **Option 1 (selected-note TRIPLETS...) implemented, Linux-tested** (24 Dec, `34402eb`; owner 23 Dec: triplets first; ui2_test triplets27 2 checks); **the D7 independent per-track grid: WITHDRAWN by the owner, 28 Dec 2026 (never implemented)** |
| 28 | MONO / POLY per instrument (D6) | PW03 | NEW | PB-008 (voice replacement study) | PF-044 | P2 | B4 | Player owner (Stream C); format review | **CP21: implemented** (`1aaaa25`) - POLY / MONO key on PARAMS (POLAR: the VOL ENVELOPE header), per instrument, sequenced and keys; a new note takes over across tracks and keys (samples fade 5 ms, synths get their note-off); IMNO (REQUIRED, v43) only when used; legacy renders bit-identical - automated tests passed (Linux); native / owner pending |
| 29 | Instrument volume = final instrument output after EQ / FX | PW05 | EXC, REPRO | - | PB-012 | P1 | B3.1 (audit) / B4 | gain-stage migration review; DSP-Lab | **CP21: implemented** (`95f4144`) - a separate OUT (-INF .. +12 dB, 0 dB start) after the instrument's EQ, UTILITY and inserts; VOL stays the drive into them (distortion / saturation / compression keep their character); ramped over a block; IOUT (REQUIRED, v43) only when moved - every older song plays bit-identically (no migration); finding: 8CH GRIT's shared rounding leaves -44 dBFS at OUT -INF on the paired track - automated tests passed (Linux); native / owner pending |
| 30 | Replace sample opens the original sample's folder | PW03 | EXT | - | PG-036 | P1 | B3.1 | - | **Implemented, automated tests passed (Linux)** (CP6 session; **CP7: kept in the song - v43, owner-approved 21 Dec**): full path + path from the song's folder; reopen, project moved, folder gone, undo, embedded; a first v43 save keeps the older file beside it; native / owner pending |
| 31 + 52 | AUTO INST toggle, default OFF (D13) | PW03 | EXC | existing FOLLOW INSTRUMENT (pref `followInstrument`, default ON, in the CAPTURE menu) | PG-037 | P1 | B3.1 | - | **Implemented, automated tests passed (Linux)**; native / review / owner pending |
| 32 | Note-triggered FX envelopes from MIDI / keyboard audition; AUTO by instrument | PW09 | EXC | TB6 ModEngine; "WHOSE NOTES TRIGGER IT?" (DeviceModPanel) | PB-013 | P1 | B4 | Player note events (Stream C) | **CP21: implemented** (`792dbcb`) - AUTO (ModExt notesInstr): an instrument's notes on any track and its keys trigger the modulator; retrigger per note, gate held while any holds it; a new modulator on an instrument's insert starts on AUTO; ANY TRACK / TRACK n bit-identical (keys reach ANY, as before); MNIN (REQUIRED, v43); its interface superseded later by Modulation V4 (plan for review) - automated tests passed (Linux); native / owner pending |
| 33 | Modulator-to-modulator routing, knob right-click, automate mod params (D8) | PW09 | EXT, ARCH | PF-012, PF-025 / PF-026, PF-028, ModRoute | PF-045 | P2 | B4 | 32-modulator capacity; review | **CP12: implemented** - any of the 32 modulators moves another's continuous controls or its routes' AMOUNTs (links: kModModBase targets); every modulator runs after the ones moving it (index order otherwise - a song with no links runs exactly as before); circles refused when editing, ignored (counted) when playing; right-click on a modulator's knob ("MOD n MOVES IT" / "STOPS MOVING IT", M mark) and on any effect knob (a new LFO / ENV / STEPPER, or a modulator in the song); AUTOMATION lanes and V / J knobs on modulators' controls; saved in a REQUIRED MODM chunk (v43) only when used, every route's place kept; undo / redo. Linux (engine modlinks 9 sections, COMPAT-017, ui2 D8 checks); screenshots PW09_modulation_automation/poc/d8_links/; native NOT RUN; owner confirmation pending **22 Dec 2026 (owner testing): implementation exists; the contextual workflow requires review** (open an effect, right-click a control, assign / create, edit in the effect, see what moves what). **CP15**: a control's tooltip names the modulators moving it and where to edit them; its menu's EDIT MOD n goes to the tab or the MODULATION page (kept as the overview); nothing moved or removed - further navigation changes only after review (PW_CP15 report s5) **CP16 (CP15 review s9)**: MORE n - the overflow tab in the effect's section: modulators no tab shows, edited there; tooltips / EDIT point to it; the MODULATION page kept - implemented, Linux-tested; native / owner pending |
| 34 | Twisted Drum Lab (D9, D10) | PW10 | NEW, POC | - | PF-046 | P1 | B4 | - | **Design and workflows approved by the owner, 28 Dec 2026** (docs/tasks/PW10_FINAL_DECISIONS_2026-12-28.md s3-s13); complete on Linux in `pw/pw11` (29 Dec 2026, PW11_REPORT.md); no Mac run, not reviewed, not owner-tested |
| 35 | Plugin favourite resets the browser scroll | PW04 | EXC, REPRO | PluginSearchBar (favourites) | PB-014 | P1 | B3.1 | - | **Corrected, automated tests passed (Linux)** (CP6): reproduced (the starred plug-in moves to the top and the refresh scrolled to it); the list now keeps its place, the selection and the search; native / owner pending |
| 36 | Remove a plugin from a slot | PW04 | EXT | "EMPTY (NO EFFECT)" in the effect menu | PF-047 | P1 | B3.1 | item 5 | **Implemented, automated tests passed (Linux)** (CP6): REMOVE THE PLUG-IN / EFFECT in the slot menu; automation / modulation kept and counted; one undo; a real plug-in's editor release: NOT RUN natively |
| 37 | Red (optionally flashing) outline on the recording track | PW02 | EXT | edit-mode red panel outline | PG-038 | P2 | B3.1 / B5 | item 18 (outline layering) | **Implemented, automated tests passed (Linux)** (CP6, POLAR): a red outline round the recorded track's header and column while EDIT is on; flashing (default) or steady - EDIT's right-click; native / owner pending |
| 38 | Keyboard focus: each area consumes its own keys | PW06 | **REG / EXC** | **PB-010 reopened**, PB-002 extended | (PB-010) | P0 | B3.1 | - | **PW-WP1: implemented** - every page and side section swept (focusSweep: 257 presses); the one leak found (BREAK's keys reaching the hidden pattern, notes deleted) corrected; ARRANGE / ENGINE / ARRANGER NOT RUN headless; native / owner pending. Earlier: **INSTRUMENTS list part reproduced and corrected** (a click there gave the page the keyboard: PB-002's design); the list now keeps it (arrows / Page / Home / End pick instruments, Return / Esc back to the page); automated tests (Linux), planted control fails. The audit of every other area (menus, lists, editors, plug-in windows) continues |
| 39 | Track meter vs mixer meter disagree | PW05 | EXC, REPRO | Mixer::trackPeak | PB-015 | P1 | B3.1 (audit) | PW01 (meter timing) | Not started; **CP11 (stage 10): implemented - one shared meter source for every view: a track after its strip (the pattern and the mixer read the same values), groups / returns after their faders, the output; the input kept apart (IN mark on the strip: an overload inside the channel shown, not mistaken for one at its output); each value lined up with the heard output (VDC); Linux - owner confirmation pending (owner-reported: not resolved until confirmed)**; **CP12 (CP11 review B): the meter history read corrected - older chunks heard later after the latency falls or a route hands over are no longer missed (NEW-058); the meter against the rendered output every frame through routing / latency / PERFORMANCE / stop / jump / buffer-size changes (meterhistory); Linux only** **22 Dec 2026 reconciliation: partial** - the optional pre-insert / pre-fader meter view the brief asks for is not there (only the IN overload mark) **CP16 (CP15 review s10)**: METER - POST FADER (default) / PRE FADER / INPUT on the mixer's strips, lit and labelled, measured only while chosen, every point lined up with what is heard (STUDIO and PERFORMANCE) - implemented, Linux-tested; native / owner pending |
| 40 | EQ bypass, A / B, named presets (D12) | PW04 | NEW | per-band ON, EQ FLAT exist | PF-048 | P2 | B4 | format review (A/B state saved) | Audit done **CP16 (CP15 review s8)**: one shared EQ (ChannelEq) for instrument, track, group, return and master: BYPASS, A / B, COPY A TO B / B TO A, RESET, named PRESETS (one store for every EQ page), undo, persistence (EQAB, gated) - implemented, Linux-tested; native / owner pending |
| 41 | Instrument SOLO by instrument identity | PW03 | NEW | - | PF-049 | P2 | B4 | Player / Mixer (Stream C) | **CP21: implemented** (`880d1b0`) - SOLO beside LOOP (POLAR; MORE / right-click everywhere): soloed instruments heard wherever they play, the rest silent after their own EQ / FX (ramped, notes run on), groups / sends / returns kept; click exclusive, CMD adds; mixer SOLOs wait, MUTEs win; external instruments send no notes; runtime only - automated tests passed (Linux); native / owner pending |
| 42 | Clone in Place for several selected positions | PW07 | EXT | SequencePanel::cloneInPlace, PF-016, PG-005 | PF-050 | P2 | B4 | - | **PW-WP1: implemented** (42e1345) - with positions highlighted (sequence list or arranger), CLONE IN PLACE gives each its own copy (two that played one block get a copy each), one undo step, all or nothing when blocks run short; no highlight: as before. EngineTest songops, ui2_test cloneRange 4 / 4 (planted control), Linux; native / owner pending |
| 43 | Reused-block indicators (link, xN, occurrences) | PW07 | NEW, POC | - | PG-039 | P2 | B5 | - | **POLAR proof owner-approved (21 Dec) - integrated** (CP5; CP7: marks checked after CLONE IN PLACE, DEL, a move and UNDO); native / owner pending |
| 44 | FOLLOW moves to the top transport beside LOOP | PW02 | EXC | FOLLOW key in the bottom row | PG-040 | P1 | B3.1 | - | **Implemented (CP5, POLAR), automated tests passed (Linux)**: FOLLOW in the transport row beside LOOP (a transport key); Cmd+F unchanged; MUTATOR keeps it in its bottom row. Native / review / owner pending |
| 45 | BUGS & REQUESTS: numbered entries, images, ZIP export | PW12 | EXT | PF-022 (FEEDBACK NOTES) | PF-051 | P2 | B4 (may start early) | PW11 file locations | **Implemented, Linux-tested** (24 Dec, `7976d8c` on `pw/mod-v4`; PW_ITEM45_PACKAGE_REPORT.md; ui2_test item45 4 checks); annotation is the brief's separately staged extension; clipboard paste native - NOT RUN; owner testing pending |
| 46 | NOTES button next to EDIT in the BLOCK section | PW11 | EXT | PF-021 (SONG NOTES) | PG-041 | P1 | B3.1 | - | **Implemented, automated tests passed (Linux)** (CP6, POLAR): NOTES beside EDIT opens SONG NOTES, lit while open; 1024 wide: SONG NOTES leads EDIT's menu; native / review / owner pending · kept as it is in the PW-WP3 design, with a strip for Song Notes.md (25 Dec) |
| 47 | Optional cloud project folders + remote Song Notes.md (D14) | PW11 | NEW, ARCH | PF-021, PF-019, PF-020 (preview format) | PF-052; companion PF-053 (deferred, D14) | P2 | B6 (may start early) | architecture review | **PW-WP3: implemented, automated tests passed (Linux)** (25 Dec, `pw/wp3-storage` 2520179; PW_WP3_PACKAGE_REPORT.md); native / independent review / owner pending |
| 48 | Fill operations (notes and FX) | PW06 | EXT | "FILL WITH THE FIRST NOTE, EVERY..." (selection menu) | PF-054 | P2 | B4 | - | **PW-WP1: implemented** (b37f6ca) - FILL... keeps the note FILL first (unchanged) and adds, per effect column (FX1; FX2 when shown), FADE ITS FIRST VALUE TO ITS LAST (every line / on the notes) and ALTERNATE ITS FIRST TWO VALUES (on the notes - the hi-hat's every other hit - / every line); each track on its own, one undo step, notes untouched. Not done (left for owner direction): random values and a preview before writing. ui2_test fillCommands 8 / 8 (the note FILL as control), Linux; native / owner pending · random fill and preview proposal: PW_WP3_IMPLEMENTATION_PLAN.md s5 (25 Dec; to agree) · **RANDOM and the preview implemented** (25 Dec, PW-WP3, WP3-D6); an audible preview deferred; native / review / owner pending |
| 49 | (combined with 23) | PW06 | - | - | PF-041 | - | - | - | see 23 |
| 50 | (combined with 16) | PW07 | - | - | PF-038 | - | - | - | see 16 |
| 51 | 16-channel track names scroll | PW02 | EXT | PF-008, PG-019 | PG-042 | P2 | B3.1 / B5 | - | **Implemented, automated tests passed (Linux)** (after CP6, POLAR): the selected / hovered long name scrolls with pauses, the others cut with ".." where two letters fit; tooltip with the whole name; native / owner pending |
| 52 | (combined with 31) | PW03 | - | - | PG-037 | - | - | - | see 31 |
| 53 | HOME button beside MIXER | PW02 | NEW | - | PG-043 | P1 | B3.1 | - | **Implemented (CP5, POLAR), automated tests passed (Linux)**: HOME beside MIXER - the pattern view and its panels from any page; playback untouched. Native / review / owner pending |
| 54 | (combined with 22) | PW03 | - | - | PG-033 | - | - | - | see 22 |
| 55 | Display vs audible position; key-to-sound latency; PDC / VDC (D16) | PW01 | REPRO, ARCH | PR-AUD-001 / 008 / 012 / 013 / 019 / 025 / 026 / 032 | **NEW-056** (investigation); PF-055 (VDC + modes) | **P0** | B3.1 (audit) / B6 | PW05 routing graph | **VDC implemented (CP3, Linux)** - approved direction (PW CP2 review s2): every row's first sample stamped on a sample clock; the play line, FOLLOW, the sequence / arranger / live / lane pads / break views show the heard row (delay compensation + the device's latency + calibration); scheduling kept apart; the one-tick lead gone; right-click SONG: timing and calibration. Live audition (review s3): sample keys through the selected track (DIRECT AUDITION setting). Linux: drawn line within a block of the sound at every latency placement; controls fail as they should. Native device latency NOT RUN; PERFORMANCE / DIAGNOSTIC modes next CP4: live audition alike for sample / built-in / hosted instruments, keys and MIDI (a key's track fixed at note-on; DIRECT AUDITION for all; a song-played synth's keys stay on the song's track - documented limitation); VDC Linux checks (44.1 kHz, latency added while playing, calibration kept).; **CP7: D16 DIAGNOSTIC page** (positions, device latency and buffer apart, PDC per track / instrument / effect / return / master, load and missed deadlines; read only); PERFORMANCE not yet; **CP11: delay compensation through the whole routed graph (groups nested / parallel, sends, returns, master; lines forgotten instantly when a path starts afresh), meters lined up with the heard output, D16 STUDIO / PERFORMANCE (keys DIRECT, high-latency effects out only with consent, by identity, everything back on leaving), DIAGNOSTIC: mode, playing latency, buffer advice, input latency, groups, uncompensated; Linux - native CoreAudio / ASIO NOT RUN**; **CP14: NEW-062 Option B** (CP13 review priority 2) - automation lane timing stored in the song: new songs read lanes at the heard tick, songs from before with lanes keep the legacy timing (bit-identical) until corrected from right-click SONG (asked, undoable), ATIM (v43) only for a corrected song with lanes; Linux only |
| 56 | Playback clock CURRENT / TOTAL (D15) | PW02 | NEW | PR-AUD-019 | PF-056 | P2 | B4 | PW01 (audible position) | **Implemented (CP5, POLAR), automated tests passed (Linux)**: CURRENT / TOTAL left of CPU; the heard row's time (VDC) against one pass (prv::songTimeline: tempo, speed, Fxx / F00, Bxx, Dxx, E6x, EEx - every line equal to the Player's to 1 sample); BLOCK play: the block's; LOOP / END marks; updates twice a second after edits. The brief's clipping / meter lines belong with PW01 metering (not started). Native / review / owner pending |
| 57 | REPLACE INSTRUMENT - KEEP SETTINGS | PW03 | NEW | PF-011 | PF-057 | P2 | B4 | item 17 (shared workflow) | **CP21: implemented** (`8b41d47`) - right-click / MORE: a sample, a built-in or a VST / AU synth in the slot, every non-source setting kept (inserts, automation, modulation, EQ, envelopes ...), the pattern untouched; learned knobs / lanes on the old source's own parameters cleared / bypassed only when the parameters differ; MIDI / CV OUT not offered; one undo step - automated tests passed (Linux); native / owner pending |

56 non-blank requirements: 52 rows of their own plus 4 combined (50 -> 16, 52 -> 31, 54 -> 22, 49 -> 23). Every PDF number 1-57 has
a row. Registered: PB-011..PB-015, PF-029..PF-057, PG-028..PG-043, NEW-055, NEW-056.

## Owner testing reconciliation (22 Dec 2026)

Instruction: docs/tasks/PW_OWNER_TESTING_CORRECTIONS_2026-12-22.md (owner testing of Beta 3.1 PW.1). Items 12, 13 and 33 corrected
above; every other item marked implemented was re-read against the brief's detailed section (not only its row here). Found, not
silently added to the scope - each listed for a decision or for the item it belongs to:

| Item | Detailed requirement | Finding |
|---|---|---|
| 10 | eight inserts per channel, master included | all 8 exist; at 1440 x 940 a strip shows 5 (now 3 with the G1-G8 rows) and "+n" for the rest - visible on request, not at once. For the owner's review with the G-key layout |
| 14 | the hover readout "in any EQ page" | track and instrument EQ pages; groups have no EQ yet (item 13, proposal) - follows it |
| 39 | "optional diagnostic pre-insert or pre-fader metering" | an input overload is shown (IN) but there is no selectable pre-insert / pre-fader meter view - **partial** **22 Dec 2026 reconciliation: partial** - the optional pre-insert / pre-fader meter view the brief asks for is not there (only the IN overload mark) |
| 40 | "one shared EQ for instrument, track, subgroup, return and master EQ" | not started (status unchanged); note: the returns and the master have no EQ at all today - part of item 40's audit, not added elsewhere |
| 13 | ducking: "audit sidechain trigger selection, latency and timing alignment" | today's track ducking applies the trigger curve at the aligned time without delaying it - to be measured (proposal C) |
| 1, 2, 3, 4, 5, 9, 11, 15, 17, 18, 20, 22 + 54, 26, 30, 31 + 52, 35, 36, 37, 43, 44, 46, 51, 53, 55, 56 | as in the brief | no omission found against the detailed sections (native validation and owner acceptance still pending for all) |

**Progress, recalculated** (57 positions: item 19 blank; 49, 50, 52, 54 combined with 23, 16, 31, 22 - 52 requirements):

| State | Count | Items |
|---|---|---|
| Implemented, Linux-tested (native / owner pending) | 27 | 1, 2, 3, 4, 5, 9, 10, 11, 14, 15, 17, 18, 20, 22 + 54, 26, 30, 31 + 52, 35, 36, 37, 43, 44, 46, 51, 53, 55, 56 |
| Implemented, provisional pending review (CP15) | 1 | 12 |
| Partially implemented | 5 | 8 (engine side; GUI after its POC review), 13 (keys and GROUPS view; EQ / returns / duck proposed), 33 (workflow under review), 38 (list part; wider audit), 39 (no optional pre-insert meter view) |
| Audit done / concept received | 6 | 29, 32, 34, 40, 42, 48 |
| Not started | 13 | 6, 7, 16 + 50, 21, 23 + 49, 24, 25, 27, 28, 41, 45, 47, 57 |

Before this reconciliation, items 13, 33 and 39 had been read as implemented and item 12 as only reproduced: 30 implemented of 52 then,
27 (+1 provisional) now. None is owner-accepted yet.

## Owner decisions of 22 Dec 2026 (Checkpoint 18; GOVERNANCE.md)

* **D1 = A** (item 13): conflicting ducking routings are prevented - rule 1 (PW_DUCK_RULE1_DESIGN.md), refused before applying, the parts named.
* **D2 = A** (item 13): songs saved before keep their ducking timing, with LINE UP to opt in; new songs line up; group ducking always lines up.
* **D3 = A** (item 8): the bounce interface as built (A / B / C, Mode A default, NORMALISE OFF, explicit CLONE AND REMAP / REPLACE EVERYWHERE,
  no destructive preselection, Cmd+B and the selection menu, WHAT HAPPENS, multi-lane export in RENDER WAV); D4 kept.

## Reconciliation, PW.8 (26 Dec 2026; the current count)

57 positions, 52 requirements (19 is blank; 49, 50, 52 and 54 are combined with 23, 16, 31 and 22). ChatGPT's estimate of 49 is right.
The first four rows are separate states of the same work; they don't add up. The last three are the requirements still to do.

| State | Count | Items |
|---|---|---|
| **Implemented** | **49** | all but 25, 27 and 34 |
| Engineering validated (Linux, automated) | 48 | the 49 without 26: the window title is only compiled, no check reads it |
| Native validated (macOS, Apple Silicon, automated) | 48 | the same 48, in PW.7's run 51993812106 (ui2_test 2297 / 2297, engine 21 / 21). The Intel half and real vendor plug-ins were not run |
| Owner passed in the studio | see text | 27 Dec 2026: LEARN cancel, POLAR's look and navigation (subject to PW.8), the mixer's modulation dock, Collect All & Save (subject to E03). These are areas, not the numbered requirements; no single requirement is formally accepted yet |
| Partial | 1 | 27: TRIPLETS on selected notes is done; the independent grid per track is **not**, and needs a timing and song format review first |
| Deferred | 1 | 34, Twisted Drum Lab: the owner's concept only; its proof of concept comes first (Beta 5) |
| Not started | 1 | 25, the animated genome logo (Beta 5) |

Since the count below (43): 6, 7 and 47 (PW-WP3), 21 (K1-K10), 24 and 45 became implemented; 48's random values and preview, listed there as
missing, came with PW-WP3. PW.8 improves pages of requirements already counted (1, 10, 13, 21, 33, 36), so it adds none; its own
changes are **not** native validated. The table below is kept as history.

## Status by category (Checkpoint 20A, 23 Dec 2026 - the native row updated by the pw.3 build)

52 requirements (57 positions: 19 blank; 49, 50, 52, 54 combined with 23, 16, 31, 22). Each requirement is counted once, at the furthest
stage it has really reached; the later columns are cumulative subsets of "Implemented" (no concept or partial work counted as done):

| Category | Count | Items |
|---|---|---|
| Not started | 8 | 6, 7, 21 (audit done; keys K1-K10 approved 23 Dec), 24 (option A approved 23 Dec), 25, 27 (selected-note triplets approved 23 Dec; the D7 per-track grid stays outstanding), 45, 47 |
| Audit / concept | 1 | 34 |
| Partially implemented | 0 | - |
| Implemented | 43 | 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 14, 15, 16 + 50, 17, 18, 20, 22 + 54, 23 + 49, 26, 28, 29, 30, 31 + 52, 32, 33, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 46, 48 (random values and a preview not done: pending owner direction), 51, 53, 55, 56, 57 |
| - of which automated tests passed (Linux) | 43 | all 43 (ctest 41 / 41, heritage 152 / 152, ui2_test 1935 / 1935 at PW-WP2 and the PW.4 preparation) |
| - of which native validation passed (automated) | 33 | the 33 before CP21 - **the pw.3 Mac build, run 51194705217** (ui2_test 1876 / 1876, engine 19 / 19, profile 13 / 13; 23 Dec 2026); CP21's 28, 29, 32, 41, 57: NOT RUN (a pw.4 build is proposed, not started). Earlier: 25 at the CP13 build (run 50937740186); pw.2 (run 51175282633) failed one check (a test wait, CHECKPOINT_20A) |
| - of which owner accepted | 0 | none yet (POC approvals - 1, 11, 22 + 54, 43, 26 - are design approvals, not acceptance) |

(23 Dec 2026, later: the PW.4 owner feedback C01-C11 is its own correction package - PW5_CORRECTION_PACKAGE_REPORT.md; the owner's new requirements C07-C10 (PF-060..063) extend items 42 and 48's area and are tracked in the feedback register, not counted below; nothing here changes.)
Progress: **43 of 52 implemented (82.7 %)**, 0 partial, 9 not started or at audit / concept (roadmap reconciliation, 23 Dec 2026, owner
direction s5). PW-WP1 completed 38 (the focus sweep), 23 + 49, 42 and 48 (its random values and preview stay outstanding, pending owner
direction); PW-WP2 completed 16 + 50. Still to do and kept: 21 keys K1-K10 (approved), 24 note mute (option A approved), 27 selected-note
triplets (approved) and the D7 per-track grid (outstanding, not marked complete), 6, 7, 25, 34, 45, 47. Earlier, CP21 completed items 28 (MONO / POLY), 29
(instrument OUT after EQ / FX), 41 (SOLO by instrument), 57 (REPLACE - KEEP SETTINGS) and 32 (AUTO note triggers, keys included) - the
CP21 target 38 / 52 - implemented and passing their automated tests on Linux; native validation and owner acceptance to come. CP20 / 20A
changed no requirement's category (the render worker lifecycle and a test correction, inside item 8). CP19 completed items 8 (every bounce responsive
and protected, plug-in safeguards, the range export's mix check; D3 = A) and 13 (subgroup ducking, rule 1, LINE UP; D1 / D2 = A) - implemented
and passing their automated tests on Linux; their native validation and owner acceptance are still to come. CP18 had 31 / 3 / 18: its work
was inside the partial items 8 and 13 (no requirement changed category). CP17 had the same counts: its work was inside the
partial items 8 and 13 and the owner's fader-travel request (items 10 / 13), so no requirement changed category. CP16 had: items 10, 12, 33,
39 and 40 completed against their detailed requirements; 13 moved forward but stayed partial.

## Item detail

Each entry: what the source shows today (audit), reproduction, what will prove it, and the review / native / owner state. "Not
started" items have their audit plan only.

### PW01 - Audio timing, PDC and visual synchronisation

**55 - NEW-056 / PF-055.** Audit lead (source, not yet measured): the GUI's playing line is `Player::uiLine` (`uiSeqPos`, `uiBlock`),
published when the audio thread *processes* the line - the scheduling position. Plug-in delay compensation (`Mixer`: tracks
aligned to the slowest, returns per PR-AUD-013, `totalLatency()` includes the master's inserts) delays the *sound*; nothing
subtracts that latency, or the device's output latency, from what the display shows. With FASTERMASTER on a master insert
(78.3 ms, owner image p18), the display would run about 78 ms + the device buffer ahead of the audio - 0.89 of a sixteenth at
170 BPM (88.24 ms). The same master latency sits between a key press and its sound. This is the first hypothesis to test, not a
finding. Reproduction plan: checkpoint s11. Tests: deterministic timestamp tests (scheduled vs audible position with a fake
latency), physical capture natively later. Review: architecture review required (VDC + modes). Native: NOT RUN. Owner: -.
*CP2 (20 Dec 2026): measured.* ui2_test (real processor, 48 kHz, 32-sample blocks, a test effect reporting 3,765 samples): the
display leads the sound by the compensated latency (master, instrument, track or return insert alike: 4,781 samples, 99.6 ms) and,
with no latency at all, by one tick (993 samples at 125 BPM speed 6 - `advanceLine()` publishes the next row before the last tick's
samples are rendered). A sample instrument's keys skip track inserts and track alignment (they join after the strips), so they wait
78.5 ms for a master / instrument / return plug-in but not for a track one. Proposal: PW_ITEM55_TIMING_ARCHITECTURE.md (VDC ring
stamped at each row's first sample; STUDIO / PERFORMANCE / DIAGNOSTIC; manual calibration; export / bounce untouched). Native: NOT RUN.

### PW02 - POLAR interface refinements

**1 - PG-028.** `MixerPage::layoutEffect` laid built-in FX controls at one dial size (PG-027; D4 option B). Owner, 20 Dec 2026
(option 1): **D1 supersedes D4-B** - CLAUDE.md, GOVERNANCE.md, ROADMAP.md updated, D4-B kept as history. POC on `pw/programme`:
dial 10-26 units, the largest that fits; the modulation section beside the knobs (concept A), under them, or keeping its header
on a crowded page; balanced rows, spread columns; `DeviceModPanel::preferredWidth` so its header keys stay whole. Tests: TB11
rewritten to D1's rule (13 / 13 Linux). Screenshots: `docs/design/production-workflow/PW02_polar_interface/poc/` (before = D4-B
drawn by the same build). Next: the modulation section's graphs / envelopes; owner approval of the POC before integration.
**3 - PG-024 extended.** The instrument panel's EQ / FX keys showed the selected state; LOAD / EDIT / PARAMS didn't (owner images
p01, p02_03). Done (POLAR only, IA-036): `showPageKeys (load, edit, params, eq, fx)`; the key that opened the page (EDIT and
PARAMS both open a plug-in's or a MIDI-out's page) else the page's own key; one at most. ui2_test PW: POLAR lit as expected,
MUTATOR unlit, none on the pattern.
**4 - PG-029.** A zero line existed (`sk.rule`, 1 px) but was painted **under** the wave and nearly invisible in POLAR (owner image
p03_04). Done (POLAR only, IA-037): a light line (text colour, 82 %, ~1.5 units) over the wave in each channel's lane, every zoom;
no marker moves. ui2_test PW: a silent stereo sample shows one line per lane (planted control: 0 lines without the change).
**18 - PG-032.** Owner image p07_18: the SEQUENCE panel's red edit / focus outline is painted over the arrangement menu. Audit the
outline's painter (drawn above children) against the menu's z-order.
**25 - PG-034.** Logo painted static. GUI-timer animation, setting, stops when hidden / minimised / reduced motion.
**26 - PG-035.** Two titles existed: the main bar's centred song box (EditorPolarR2, with the unsaved dot) and the window title
(StandaloneApp: `Twisted Tracker - <song> * [BLOCK 003: NAME]`). Owner, 20 Dec 2026 (20:59): keep the song name on the main bar -
so the window title now reads `Twisted Tracker` only (song and block gone); the main bar's song box, naming and unsaved state are
unchanged. Skin-independent (the window's own title), so no IA entry.
**37 - PG-038.** Today EDIT on draws a red outline round the focused panels (owner image p17_51), not round the recording track.
**44 - PG-040.** FOLLOW is in the bottom row (owner image p07_18). Moves beside LOOP in the transport row; shortcuts unchanged.
**51 - PG-042.** 16 CH headers cut names to the column (owner image p17_51); tooltip + scroll of the selected / hovered name.
**53 - PG-043.** No HOME key; to sit beside MIXER (top row) and return to the main tracker page without stopping playback.
**56 - PF-056.** No clock; CURRENT / TOTAL beside CPU; total from the arrangement and tempo map; the current time follows PW01's
audible position.

### PW03 - Instrument workflow

**17 - PB-011.** Root cause (source, `SampleBrowser::loadSelected`): loading a sample into a sample instrument imports it into a new
`Instrument` and **swaps the whole instrument** (`std::swap (song.instruments[idx], in)`), so every setting returns to a new
instrument's defaults - AMP ENV off (`volEnv` off) and AMIGA L/R on (`amigaPan = true`), exactly the owner's report - and also the
filter and its envelope, volume, pan, tuning, TABLE, the instrument's own EQ and UTILITY, its knobs and phrases. The instrument's
FX survive (they live in the mixer's slots). Not a regression: it has always been so (GRANULAR and PAD already keep their
settings). Owner, 20 Dec 2026 (21:10): approved the rule below. Done: `prv::loadSampleInto` (SongOps) - a sample instrument that
already has a sample keeps every setting; only the sample's own data is replaced (data / dataR, rate / natRate, name, the file's
loop); START / END, the old loop and the slices belonged to the old sample - cleared, and the status line names what was cleared
(`sampleLoadClears`, worked out outside the audio lock: under it only moves and swaps; the old data is freed after it); one UNDO
brings everything back; BEAT SYNC / STRETCH settings kept, the rendered stretch dropped (refreshStretches refits the new sample).
Both load paths (the sample browser, the instrument panel's file chooser). An empty slot, a synth or a plug-in still gets a new
instrument (item 57's workflow). ui2_test PW: settings kept through the browser, the sample replaced, UNDO, the cleared list, the
empty slot (planted control: with the whole-instrument swap back, 2 checks fail). ctest not run (an added function only; the
engine's playback code is unchanged).
**28 / 29 / 41 / 57 - PF-044, PB-012, PF-049, PF-057 (CP21).** Detail in PRODUCTION_WORKFLOW_CHECKPOINT_21.md s2 - s3: MONO (`Player::
monoTakeOver`, IMNO); OUT a separate final gain after EQ / UTILITY / inserts (VOL unchanged; IOUT; no migration; the 8CH GRIT residue
finding); SOLO by instrument (`Player::instSolo`, folded into OUT's ramped gain; runtime; decision C21-1 on MUTEs); REPLACE - KEEP
SETTINGS (`SongOps planReplaceKeep / applyReplaceKeep`; = item 17 for a sample; lanes on the old source's parameters bypassed).
**22 + 54 - PG-033.** Song-wide usage (a scan of blocks), current-block usage, triggering (`uiTrackInstr`, `uiNotes`), sounding
(voice state through VDC), selection: five states (concept D). POC before integration.
**28 - PF-044.** No per-instrument voice mode today. Default POLY = today's playback; MONO steals per instrument; FX tails stay.
**30 - PG-036.** Sample browser start folder: to read the instrument's source path; fallbacks for missing / moved / embedded.
**31 + 52 - PG-037.** FOLLOW INSTRUMENT existed (a click on any column of a non-empty cell picked its instrument; pref
`followInstrument`, default **ON**, only in the CAPTURE / View menus). Done (D13): **AUTO INST**, a new setting (`autoInst`, default
**off** for everyone; the old key is no longer read); off - a click on the note keeps the instrument, a click on its number (`07`)
picks it; on - as FOLLOW INSTRUMENT was. POLAR: an AUTO INST key beside NOTE-OFFS (IA-039; the MASTER meter 13 % of the row so no
key moves into MORE); every skin: the CAPTURE menu and the View menu's Auto Instrument; manual updated. ui2_test PW (POLAR and
MUTATOR): default off, the key, the two clicks off, the click on.
**41 - PF-049.** No instrument solo; must work by instrument identity across tracks and restore mixer mute / solo.
**57 - PF-057.** Shared non-destructive replacement workflow with item 17; undoable; summary of what can't be kept.

### PW04 - FX and EQ workflow

**2 - NEW-055 (regression).** The LFO SHAPE selector (MF-001, `2ef95d2`) is shown / hidden only by `MixerPage::refreshEffect()`.
The page switch hid the effect's dials and the modulation section but not the selector, so after a MORPH FILTER's FX page the
EQ page still showed it; picking another effect ran `refreshEffect()` and hid it - exactly the owner's description (p02_02).
Reproduced on Linux (gui_audit, base `495575e`). Corrected: `updateVisibility` hides it too (one line; no DSP). ui2_test PW: the
owner's exact sequence at 1024 x 700 and 1440 x 940, and the selector back on the FX page (planted control: fails without the
line).
**5 - PF-029.** No slot-tab context menu today; PF-025's automation entries are kept and listed separately from "clear effect".
**12 - PG-031.** Owner image p05_12: the mixer channel's EQ view keeps INSERTS / SENDS AND FADER / AUTOMATION KNOBS beside the
graph (MixerPage `insPage && ! eqView()` paths); the instrument EQ page (PG-022) already hides them. Same rule for the mixer.
**14 - PF-036.** `EqGraph::mouseMove` only tracks point hover; a readout box (Hz, note, cents, curve dB, spectrum dB) is new.
**15 - PF-037.** `kInserts = 3` is shared by instrument and mixer slots, and slot numbers are global and saved in songs
(automation, modulation): a fourth slot can't renumber existing ones. Joint migration with item 10 (checkpoint s4, s15).
**35 - PB-014.** Reproduce in the plug-in browser (PluginSearchBar): starring an entry rebuilds the list.
**36 - PF-047.** The effect menu has "EMPTY (NO EFFECT)"; a direct REMOVE on the slot (and in item 5's menu) is new; latency,
automation and modulation references handled.
**40 - PF-048.** Per-band ON and EQ FLAT exist; whole-EQ bypass, A / B and named presets are new (A / B state saved: format review).

### PW05 - Mixer, subgroups and gain structure

**10 - PF-034 / 13 - PF-035.** Today: tracks -> EQ -> 3 inserts -> pre sends -> fader -> post sends -> master; 2 returns, master 3
inserts (MixerTypes.h). Pre / post send toggle already exists per send (`sendPre`), so D3 is partly in place. Subgroups, the
GROUPS page and 8 inserts need the reviewed routing graph (checkpoint s12).
**11 - PG-030.** Mixer channel names vs sequencer names; double-click on a mixer name opens EQ today (to verify in MixerPage).
**29 - PB-012.** The instrument VOL is applied at the voice (`Player.cpp`: `in.volume / 64` in the voice gain), *before* the
instrument's EQ and inserts, so a compressor / drive / limiter after it can bring the level back up - consistent with the owner's
report. The required stage (after EQ / FX) changes old songs' gain structure: opt-in per song or an equivalent-gain migration,
measured before / after (DSP-Lab).
**39 - PB-015.** `Mixer::trackPeak` and the tracker header meter: tap points to compare.
**CP17 (CP16 review s3 - s7).** Owner-requested fader travel (concept `poc/cp16_fader_layout/`, reference branch `pw/fader-layout-concepts-2026-12-22`
64a10b3): compact fixed-unit strip rows (all 8 inserts in FULL) give a larger window's height to the faders and meters; **FULL / FADERS** in the
mixer toolbar (an app preference, FULL the first time, never song data; FADERS hides the insert rack only) in 1-8, 9-16, ALL 16, GROUPS, the
returns and the master; travel FULL 224 / 261 / 327 / 429 px and FADERS 368 / 437 / 559 / 685 px at 1280 / 1440 / 2056 / 2560 (CP16:
104 / 121 / 158 / 182) - `poc/cp17_full_faders/README.md`. Group **VOLUME / SEND A / SEND B / BALANCE** as automation and modulation targets
(kModGroupStripBase; GSTR, REQUIRED, gated); a group send automation or modulation can move is a routing edge even at zero (refused where
it would loop; engine order and PDC; files). Subgroup ducking: branching study (`PW_DUCK_BRANCHING_ANALYSIS.md`) - exactly-once is not
achievable for every routing; rule 1 (refuse) proposed for review. Linux only; owner testing pending.
**CP18 (CP17 review s3 - s5).** Every modulator's route on a group send is a routing edge, on or off; a modulator edit that would loop is
tried on a copy and refused (779aee3). Lined-up ducking for tracks in the engine (`DuckSettings::aligned`: the dip read at the tracks'
alignment, crossfaded when it changes; all 10 timing cases on time, 0 allocations) - **inactive and unsaved** until the owner's legacy-timing
decision (72db60a, ab4abb8). Rule 1's detailed design (`PW_DUCK_RULE1_DESIGN.md`: G1-G8 duck destinations, outermost placement after the
inserts, `duckrules::check` before every relevant edit incl. potential automation / modulation edges, specific messages naming the parts,
triggers kept out of ducked groups, DKGR; a conflicting file opens with the duck suspended, never called damaged) - **integration waits for
the owner's agreement to the routing restrictions**. Still partial. Linux only.
**CP19 (CP18 review s2 / s3; D1 / D2 = A) - implemented.** Subgroup ducking: G1 - G8 in the DUCK panel's DUCKED row; a ducked group dips
after its inserts, lined up at its output time (alignNow + gOut, through nested groups and returns), each path exactly once at its
outermost destination (`DuckRules.h`; the engine plays only routes it was checked against, never doubles); rule 1 checked before every mixer
edit, destination, a send raised from zero, a lane or modulator route on a send - refused with no undo step, the parts named in full under
the panel; suspended (kept, !G, named) on load, undo / redo or anything else; LINE UP (undoable) with DKGR: legacy songs keep their timing,
new songs line up. Every send counts when it is up or can move; DUB THROW counts as every track's way into return B. Measurements:
`duckgroups` (15 timing cases, the longest read, glides, 0 allocations), COMPAT-024, ui2 "CP18 review s2 / s3". Linux only; native and owner
acceptance pending.

### PW06 - Sequencer editing and keyboard focus

**20 - PF-039.** CLEAR BLOCK exists in the Block panel's right-click (with undo, `history.block`); add it to the block EDIT menu, the
hamburger menu and the command registry; warn when the block plays at several positions.
**21 - PF-040.** Command inventory from the registry (tools/make_shortcuts.py) with conflicts; proposals reviewed.
**23 + 49 - PF-041.** Instrument-column-only selection and batch operations; pitch / instrument independence.
**24 - PF-042.** No note-mute representation today; a format proposal before persistence.
**27 - PF-043.** Timing-resolution study first (lines, speed, ticks, delay commands).
**38 - PB-010 reopened.** The owner still sees arrows in the INSTRUMENTS list move the sequencer cursor. Reproduce with ui2_test
focus routing; extend PB_010_FOCUS_AUDIT.md to every area in the brief's list.
**48 - PF-054.** Existing "FILL WITH THE FIRST NOTE, EVERY..." in the highlighted-notes menu; extend with constant / ramp / nth /
alternate / random, note / instrument / volume / FX columns, preview and undo.

### PW07 - Arrangement and block management

**9 - PF-033.** Atomic track remap across every track-indexed field (notes, names, mixer strip, EQ, inserts' slot numbers,
automation, sends, ducking, MIDI maps, modulation targets). Slot numbers are positional (tracks 1-8 first, 9-16 after the
instruments): a remap table, not a rename.
**16 + 50 - PF-038.** Queued jump in the Player (immediate / end of block), shown in the arranger; song playback continues.
**42 - PF-050.** `SequencePanel::cloneInPlace` works on one position; extend to the selection.
**43 - PG-039.** Usage count per block across positions; link symbol + xN + tooltip; POC (concept C).

### PW08 - Bouncing and resampling

**8 - PF-032.** Existing: BOUNCE THE HIGHLIGHTED NOTES -> a new sample instrument with NO FX / INSTRUMENT FX / MIXER FX / ALL FX, then
"AND THEN?" (slice, granular, crunch, reverse, stretch). Mode A ~ INSTRUMENT FX ONLY with an explicit scope; B adds copying the
instrument's EQ / FX / plug-in states; C (replace in place, notes -> one trigger) is new and must detect use outside the scope.
**CP17 (CP16 review s8).** The BOUNCE dialog in the app (`Source/ui/BouncePanel.*`, from the PW08 POC): THE HIGHLIGHTED NOTES (the four
effect choices and RESAMPLE, as before), ONE INSTRUMENT in A / B / C, A GROUP; WHAT HAPPENS from the engine (scope check, the one note's
place, what moves its effects); A, B and a group change no note (D4); C's CLONE AND REMAP / REPLACE EVERYWHERE are listed and never
preselected - BOUNCE waits for the choice; renders on its own thread with progress and CANCEL (hosted plug-ins: the message thread); one
undo step; `applyBounce` in the engine. Screenshots `PW08_bouncing/app_cp17/`. Outstanding: the dialog's design review (the POC's four
questions), multi-lane export of a range to files. Linux only.
**CP18 (CP17 review s6 - s9).** Bounces with hosted plug-ins render on their own thread (made, prepared and destroyed on the message thread,
only played by the render; CANCEL answers at once and releases them - `RenderPlugins.h`); nothing is committed from a render the song changed
under (edits, undo, redo, a song loaded; the window closed: stopped, nothing left); NORMALISE OFF by default; the A / B / C order, Mode A
default, CLONE AND REMAP / REPLACE EVERYWHERE never preselected and Cmd+B kept as the review recommends (owner acceptance pending).
**Multi-lane export** in RENDER WAV - THE HIGHLIGHTED RANGE (`RangeExportPanel.*`, `rangeSong`, `RangeExport`): a WAV per track, the returns,
the groups the tracks reach and the master, lined up and one length (tails), 44.1 / 48 / 96 kHz or the session's, 16 / 24 / 32-bit float,
a new LANES folder (never overwriting), the files listed with what each holds and those inside a group marked, a guide, progress and CANCEL
(writes nothing), the song unchanged (EXPORT-001: the guide's files sum to the master within 2.4e-7). Screenshots `PW08_bouncing/app_cp18/`.
Outstanding: owner acceptance of the dialog recommendations; native AU / VST3 tests. Linux only.
**CP19 (CP18 review s6 - s9; D3 = A) - implemented.** The highlighted notes' four and RESAMPLE render in the dialog like every bounce
(progress, CANCEL, plug-ins made / released on the message thread, never two at once); job settings frozen; a late CANCEL makes nothing;
only the plug-ins a render needs are loaded - a needed one that can't load stops it (Mode C refused; BOUNCE / EXPORT ANYWAY - INCOMPLETE marks
the result); NaN or silent renders never taken in; the range export checks the mix files against MASTER while it renders and says EXACT or
MASTER IS THE MIX (naming what acts on the sum), names silent lanes. ui2 "CP18 review s6 / s7 / s8 / s7-s9", EXPORT-001. Linux (probe
plug-ins); native AU / VST3 and owner acceptance pending.
**CP20 (CP19 review s2 / s3) - implemented (reliability correction inside item 8).** The render workers (bounce, RESAMPLE, the highlighted
notes, the range export) are never killed: no `stopThread` timeout; CANCEL / quitting asks the thread to stop at its next block; the job (song
copy, hosted plug-ins, buffers) is destroyed only on the message thread after its thread ended; one let go while still in a plug-in (the window
closing) is kept until it ends (RenderJob). "Cancelled" is said only once it has stopped; a plug-in in one block over 2 s is named in amber;
CLOSE puts a stopping dialog away; one render at a time app-wide (RENDER WAV included); RENDER THE RANGE reopened keeps its export; a late
CANCEL removes only the folder the export made; quitting waits (non-blocking), names a stuck plug-in, and a second quit then saves and ends the
process (QuitWait). ui2 "CP19 review s2 / s3" (fault injection: stalled / slow probe released by the test), ASan + UBSan / TSan harness clean
with a planted use-after-free reported (tools/render_lifecycle_san). Limitation: a plug-in that never returns can't be recovered in-process
(no plug-in sandbox - not introduced). Screenshots `PW05_mixer/render_cp20/`. Native: its check passed in run 51175282633 (a run that failed
another check - item 13's); owner acceptance pending.
**CP20A (CP20 review) - test synchronisation, no production change.** Item 13's safety-net check (failed natively in run 51175282633)
classified as a test defect on evidence (the old wait, 15 - 46 ms, saw the 267 ms net in 2 / 16 phases; the net works at 16 / 16 phases
and not at all with the editor's timer stopped); the check now waits by a monotonic clock at all 16 phases with a negative control and the
state captured before G3 is cleared. Count-bounded render waits and PW-added click checks corrected (NEW-042). **pw.3 Mac run 51194705217:
every native gate passed** (1876 / 1876 GUI, engine 19 / 19) - items 8 and 13 natively validated (automated); owner acceptance pending.

### PW09 - Modulation and automation expansion

**32 - PB-013.** Trigger sources today: NOTES FROM ANY TRACK / TRACK 1-16 (DeviceModPanel). Audition (jam) notes go through a
separate path; whether they reach `Mixer::noteHit` / `ModEngine::noteOn` is the first thing to check. AUTO = by instrument identity.
CP21 (found): the keys reached only ANY TRACK. Done: AUTO (`ModExt::notesInstr`, MNIN) - the ModEngine's instrument note sources
(sequenced notes of the instrument on any track, its keys; retrigger per note; the gate held while any holds one); TRACK n / ANY
unchanged (decision C21-2); the default for new modulators on an instrument's insert. Superseded in its interface (not its engine)
by the Modulation V4 plan when that is authorised.
**33 - PF-045.** ModRoute targets parameters; modulator parameters as targets, cycle prevention, evaluation order.

### PW10 - Twisted Drum Lab

**34 - PF-046.** Research and isolated prototype only; no song-format integration before the owner approves the POC
(checkpoint s14).

### PW11 - Project storage, archives and cloud notes

**6 - PF-030**, **7 - PF-031**, **46 - PG-041**, **47 - PF-052 (+ PF-053 companion, deferred).** One architecture (checkpoint s13).
SONG NOTES (PF-021) is kept in the song today (up to 20 000 characters); FEEDBACK NOTES (PF-022) is one app-wide text file.

### PW12 - Illustrated bug and feature reporting

**45 - PF-051.** Extends PF-022: rename to BUGS & REQUESTS, numbered entries, image attachments as files with stable IDs, ZIP export
verified before success; never uploads anything.

## Reconciliation, PW.9 (28 Dec 2026)

The count stays **49 of 52**. PW.9 adds no numbered requirement; it moves the three that are left:

| Item | State now | Next |
|---|---|---|
| 27, per-track grid (D7) | Timing and format review written, PW9_PER_TRACK_GRID_REVIEW.md. No code | ChatGPT's review; Jamie: still wanted beside TRIPLETS? |
| 34, Twisted Drum Lab | Playable proof of concept and proposed workflow, PW9_PREPARATION.md s7 | Jamie tries it and decides |
| 25, animated logo | Specified: off by default, still with Reduce Motion, PW9_PREPARATION.md s6. About 3 hours | Any later package |

Roadmap features outside the 52: PF-007 (fades) and PF-013 (reverb throw) implemented on Linux; PF-020 and PF-023 blocked as before.

## Reconciliation, PW.10 (28 Dec 2026)

**50 of 52 on Linux**, item 25 awaiting the owner. PW10_REPORT.md.

| Item | State now | Next |
|---|---|---|
| 25, animated logo | In the app, off by default (`pw/pw10`, PF-074) | Owner's confirmation |
| 27, per-track grid (D7) | Engine, format and tests on `pw/pw10-grid-study`; interface prototype PW10_track_grid/poc (PF-075). Reviewed 28 Dec: Option B approved, five findings corrected, integration prepared (PW10_REPORT.md s3). Not in the app | Jamie's approval of the look, then the editor (8 to 12 hours) |
| 34, Twisted Drum Lab | Prototype with Jamie | His decision |

## Reconciliation, the owner's final PW.10 decisions (28 Dec 2026, 21:53)

docs/tasks/PW10_FINAL_DECISIONS_2026-12-28.md. Of the 52, **50 are implemented on Linux; one more, 27, is closed at a smaller scope; 34 is in development.**

| Item | State now |
|---|---|
| 27 | TRIPLETS on selected notes: implemented, kept. The per-track grid (D7): **withdrawn by the owner, permanently; not implemented and not counted**. Its branch is kept for history only |
| 34, Twisted Drum Lab | Approved: the look, one live instrument on one tracker channel, exports to tracks, bounce and stems. In development |
| 25, animated logo | In the app, off by default; owner's confirmation pending |

## Reconciliation, the PW.11 studio test (29 Dec 2026)

docs/tasks/PW12_OWNER_ACCEPTANCE_AND_CORRECTIONS_2026-12-29.md; the register of what came out of it: PW12_REPORT.md s2.

| Item | State now |
|---|---|
| 34, Twisted Drum Lab | **Accepted by the owner** (PW.11, run 52502560001). Its additions (one bar, long rolls, KICK + SNARE export, double-click loading) are implemented on Linux, PW.12 |
| 25, animated logo | Failed (test 18, no movement seen). Corrected on Linux, PW.12 (PB-041); owner's confirmation pending |
| 38, the lists' keys | Failed for SEQUENCE (test 03). Corrected on Linux, PW.12 (PB-035, PB-037); owner's confirmation pending |
| 6, storage locations | Extended: one default folder and the kinds that were missing (PF-076) |

## Reconciliation, PW.13 (29 December 2026)

The owner's recorded studio results, set against the items for the first time. **52 of 52 requirements implemented; 19 with a studio PASS.** The rest have passed their automated tests, on the Mac too (run 51993812106), but no result of his
names them: they stay "owner pending".

| Studio test | Items passed |
|---|---|
| PW.4, 36 of 38 (23 Dec; tests 14 and 36 failed, both corrected since) | 16 + 50, 23 + 49, 28, 29, 41, 42, 48, 57 |
| PW.5, 30 passed, 42 and 44 failed (24 Dec) | 21, 24, 27 (TRIPLETS), 45 |
| PW.6, 37 of 40 (26 Dec) | 32, 33 |
| PW.7, by area (27 Dec) | 7 |
| PW.11, 18 of 20 (29 Dec; tests 03 and 18 failed, both corrected in PW.12) | 34 |
| PW.12, 17 of 17 (29 Dec) | 6, 25, 38 |

Item 27's per-track grid: withdrawn, permanently.
