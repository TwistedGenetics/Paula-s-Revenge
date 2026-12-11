# Paula's Revenge — Beta 3.1 Checkpoint 12: Test Build 4 consolidated engineering candidate (Linux)

11 Dec 2026 · branch `b3.1/checkpoint-7` · task: docs/tasks/BETA_3_1_TB4_BRIEF.md, run continuously as the owner instructed
(docs/tasks/BETA_3_1_TB4_OWNER_INSTRUCTION_CONTINUOUS.md) · plan and progress: BETA_3_1_TB4_PLAN.md s5 · for ChatGPT's
independent engineering review. **Not accepted by Claude** (Claude never accepts its own work). **No native build has been
made**: the brief's release gate (s8) puts packaging after this review and the packaging approval.

## Summary

| Area | Status (Linux) | Commits | Tests |
|---|---|---|---|
| WP2 keyboard focus, PB-010 (issue #5) | Done before this session (CHECKPOINT_11 era) | `e1d1b98`, `d4278da` | ui2_test K |
| WP9 TABLE key (PG-023 part 1) | Done before this session | `d0863d2` | ui2_test T |
| WP6 TABLE BANK, `&xx`, song format v40 (PF-027, issue #7) | Implemented, automated validation complete | `841e490`, `0d87b66` | EngineTest `testTableBank`, FileTest COMPAT-004, ui2_test TB |
| WP9 TABLE views and ? help (PG-023 parts 2-3) | Implemented, automated validation complete | `841e490`, `0d87b66`, `13ee3fc` | ui2_test TB |
| WP1 automation management (PF-025, issue #3) | Implemented, automated validation complete | `13ee3fc`, `cc8001f` | ui2_test TB1, EngineTest (bypass), FileTest COMPAT-004 |
| WP1 recorded automation (PF-026, issue #4) | Implemented, automated validation complete; native reporting unconfirmed | `13ee3fc` | ui2_test TB1 |
| WP3 / WP5 / WP4 EQ and FX redesign (PG-022, issue #6) | Implemented; native editors unverifiable on Linux | `63124f8` | ui2_test TB2 |
| **Feature Update 5 (PG-024)**: POLAR illuminated keys and modular section borders (owner, 11 Dec 17:38) | Implemented throughout POLAR, automated validation complete | `f504a65` | ui2_test TB3 + every earlier section |
| NEW-033 negative NOTE entry (found writing the help) | Corrected | this checkpoint's code commit | ui2_test TB |
| WP7 existing work | See s5: most items wait on decisions or DSP-Lab; none progressed this session | — | — |
| WP8 integration | Linux regression complete (s3); sanitizers, before images and the native build outstanding (s6) | — | — |

## 1. What was built

**TABLE BANK (PF-027).** `Song::tableBank`: 255 slots (01-FF), each a name (<= 24), a category (<= 16), SPEED and 16 rows;
preallocated in the song; names never read by the audio thread. `&xx` = internal code 44 (`commandKnown()`; 42 and 43 stay
non-commands for PF-007's and PF-013's unapproved reservations). `Player::tableSource`: `&01`-`&FF` with rows wins over `$xx`
and the instrument's own table, for that note only; `&00` or a slot with no rows = as without `&`; nothing is written (TABLE
ON, the bank). Voice table source `kTableSourceBank + n`; `Song::tableAt`. Audition: `Player::previewBankTable` (the preview
voice, no song write). Bank undo: `History::bank` (a slot, or the whole bank for IMPORT BANK), swapped under the lock without
allocation. Instrument purge counts a bank row's `$xx`. `.ttable` / `.ttbank` files: JSON, commands written as typed.

**Song format v40 (owner-approved, gated).** `Song::needsV40()`: a filled bank slot, `&` anywhere (cells, instrument or bank
table rows) or a bypassed AUTOMATION lane. A v40 file carries the v38 / v39 sections (possibly empty), then the bank and the
bypassed lanes (block, target, parameter). Every other song is written byte-for-byte as before: COMPAT-001 (frozen v37 golden
file), COMPAT-002 / 003 and COMPAT-004 pass. Test Build 3 refuses a v40 file with its existing message. A v39-labelled file
holding code 44 reads it as nothing, as the v39 reader always did. MOD export drops `&` (non-ProTracker).

**TABLE page (PG-023).** Two views; switching never changes a TABLE ON, the song or playback. TABLE BANK: list (number,
name, category), SEARCH (name / category / number), SHOW (category), EMPTY SLOTS, ADD / EDIT / CLONE / RENAME / CATEGORY /
DELETE (a question naming how many notes use the slot), IMPORT / EXPORT, PRESETS, COPY / PASTE across views, TO BANK / TO
INSTRUMENT (the instrument's ON kept), HOLD TO PLAY / Space with the instrument shown. Keys: list Up / Down / Page / Home /
End, Tab or Right into the editor, Esc back; Delete never deletes in the list (PB-002); unused keys stop in the list (PB-010).
**? help:** docs/design/table-help/TABLE_HELP.txt built in (`PrvDocs::TABLE_HELP_txt`); `{{TABLE_COMMANDS}}` and
`{{BANK_COMMAND}}` filled from the command registry at display time; sections 1-7, bank section written against the
implementation; scrollable, CLOSE HELP / Esc, tooltip and accessible name; wrapped by the rendered text width. README Tables
section and command table updated. `&` in the pattern's right-click list: the examples are the bank's tables by name; the
status line names the table.

**Automation (PF-025 / PF-026).** `AutoLane::bypass` (v40): kept, saved, not played (`Player::applyEnvelopes` skips it; the
control returns to its own setting). Stars drawn in the AUTOMATION list only (`PixList::getRowStar`): cyan active, grey
bypassed; a bypassed envelope is drawn grey with a note. Right-click a list row, a mixer control (sends, fader, effect
parameters) or an instrument-page control: EDIT / BYPASS or ENABLE / CLEAR (undoable). Host-owned fallback: Cmd+Alt+A (heard
in plug-in windows too) opens the same menu for the last control moved. Recorded automation: `PluginHost::ParamWatch` keeps a
hosted plug-in's own control moves made on the message thread only (never the player's envelopes or commands, which run on
the audio thread); the AUTOMATION list follows; REC AUTO + EDIT + playing writes envelope points in the block playing (one
undo step per block per pass, the pass's span replaced, thinned). A control learned as V / J / L / Q / H / W is recorded as
its command only (no double application).

**EQ and FX (PG-022).** POLAR's instrument keys: LOAD | EDIT | PARAMS | EQ | FX | LOOP | MORE (MUTATOR and retro keep EQ/FX).
EQ page: the EQ and spectrum full width, nothing beside them. FX page: three slots across (the first holding an effect
picked), the slot's editor, four MACROs, foldable SIGNAL PATH (sample / plug-in, filter, utility, EQ, FX 1-3, mixer; lit
when active). Built-in effects: rotary knobs (`PixSlider::rotary`: charcoal knob, magenta arc, name, value and unit; drag up
/ down; same parameters, ranges, defaults, automation and undo as the sliders). Plug-in slots: the plug-in's own editor in
the page (`PluginHost::embedEditor`: its window closes first, so one editor at a time; the processor is never remade),
DETACH / ATTACH to its own resizable window; aspect kept (resized when the plug-in allows, else scaled); the page lets go of
the editor before it is deleted (`onEmbedGone`) and when it hides.

**Feature Update 5 (PG-024; docs/design/polar-fx/button-glow/, the pack's README is the addendum to issue #6).** Done in
the shared POLAR painters, so it reaches every POLAR key, list and section (navigation incl. TABLE, slots, toggles,
transport, selected SEQUENCE / BLOCK / INSTRUMENTS / list rows, the mixer, TABLE page, AUTOMATION): POLAR tokens (slate
#2E3A47 keys with a muted outline; selected dark blue-teal with cyan #00D6FF; ON a step quieter; REC red #FF3B3B; corners
5-6 px); `polarKey` (normal, hover: lighter outline + weaker glow, pressed: darker + inset, selected / ON: 1.75 px cyan
outline + a halo sized to the key so dense rows glow less, keyboard focus: an ice-white ring outside the key, disabled:
muted, no glow, `KeyKind::Outline` for DETACH / ATTACH: a thin cyan outline, never a selected face); selected list rows
in the restrained selected treatment; `plate` (every POLAR module: a quiet cyan section border with a faint halo; the
instrument's EQ / FX page framed as a module too); EQ / FX keys lit from the mixer's real page state. Glows are stroked
layers (no blur, no animation), painted only when a component repaints. Unchanged: positions, sizes, labels, hit areas,
states, keyboard routing, magenta knob arcs, automation stars, other skins (their tokens and painters), CHOPPAGE, hosted
native editors, DSP, audio thread, file format. Linking the addendum from issue #6 needs a GitHub write, which this
environment refuses: left for Jamie / ChatGPT (recorded in the plan and PG-024).

## 2. Corrections and findings

- NEW-033 (corrected): a negative NOTE typed over a value lost its minus (-12 over +05 gave +12) - traced in the code; its
  ui2_test check (3 sizes) passes with the correction and was not run against the old code.
- NEW-034 (reproduced, then **corrected** on the Checkpoint 12 review's approval in principle, `6d32ff2`): after note OFF a
  table's E90 row played the sample again at full level (rms 0.2744 / 0.0000 / 0.2745). Now a voice ended on purpose (OFF,
  Nxx, a live key or HOLD TO PLAY let go, the table preview stopped) keeps stepping its table, but no E9 / 9 / P / S or R row
  starts it again. `testTableAfterOff` asserts: OFF then E90 / ROLL / HOP silent (0.0000); no OFF still retriggers (0.4575);
  two tracks, the other unchanged; a bank table (`&01`) the same; a released note's table still steps (7 semitones); live
  key and preview let go silent. Heritage 152 / 152 unchanged (no table in them). Help and README say so.
- NEW-032 (**corrected**, the review's minimal publication, `6d32ff2`): the player publishes each voice's table row / source
  as relaxed atomics at the end of the block; the TABLE page reads only those. `app.tablepublish`; TSan clean, planted
  control caught (s6).
- NEW-035 (**corrected**): the cell help and status line now give the table meaning of E9Y / ECY / 9XX / 1XX / 2XX, and the
  E commands a table doesn't use say NOT USED IN A TABLE (`tableAllows` checks the sub-command); ui2_test TB check.
- Plan s6 also notes: SPEED 0-16 on the page vs 0-64 in the engine / file (documented as the page shows it); presets with a
  separate HOP row hold the last step one row longer (asserted by EngineTest; documented).

## 3. Regression (Linux, this cloud VM, PRV_DEV_FAST)

- **Final candidate (`6d32ff2`, after the review): ctest 21 / 21** (`app.tablepublish` added; heritage.baseline 152 / 152
  unchanged; files.robustness COMPAT-001..004 incl. v40 gating; engine.all incl. NEW-034, TABLE BANK, bypass), **ui2_test
  1031 / 1031** (other skins and CHOPPAGE checks included), **ASan + UBSan ui2_test 1031 / 1031, no report**, **TSan
  app.tablepublish clean**; evidence tb4_2026-12-11/final/.
- ctest on the Feature Update 5 code (NEW-034 characterised, NEW-035): **20 / 20** (heritage.baseline unchanged).
- ctest (deterministic set, `-E "profile\.|study\.|lab\.calibrate"`): **20 / 20** after WP1 (`13ee3fc`) and again **20 / 20**
  after WP3 / WP4 / WP5 (`63124f8` + NEW-033); evidence tb4_2026-12-11/wp6_wp9/ctest_linux.txt, wp3_wp5_wp4/ctest_linux.txt. Includes `heritage.baseline` (the 152 reference renders, unchanged), `files.robustness`
  (COMPAT-001..004), `engine.all` (table bank, bypass), `app.*` (NEW-030 lifetime, table preview).
- ui2_test: **1031 / 1031 PASSED** on the final code (with the NEW-035 check); 1028 / 1028 with Feature Update 5 (TB3: 14 checks - state sheet read back, label contrast 9.0:1 /
  9.8:1, focus apart from selection, outlined DETACH, lit page keys, hit areas unchanged, other skins untouched); 1014 / 1014 with NEW-033 (1011 / 1011 after WP3 / WP4 / WP5 (TB 81 lines, TB1 23 checks, TB2 29 checks); evidence
  tb4_2026-12-11/wp6_wp9/ and wp3_wp5_wp4/). The E section (paint / tick timing) passed on this VM; native timing at the build.
- No `Source/engine` DSP change: the player reads a different table source and skips bypassed lanes; no heritage path,
  default or experimental switch changed. DSP-Lab: nothing new submitted (no DSP change to measure).

## 4. Screenshots (POLAR, Linux, 1440 x 940)

- Feature Update 5 (tb4_2026-12-11/fu5/): `tb4_fu5_button_states_polar.png` (normal, hover, pressed, selected, ON, REC,
  disabled, focus, DETACH outline, empty slot - drawn by the app's own painter in a module), `tb4_fu5_main_polar.png`
  (pattern, navigation, AUTOMATION, side modules), `tb4_fu5_eq_polar.png`, `tb4_fu5_fx_polar.png` (built-in rotary),
  `tb4_fu5_table_bank_polar.png`, `tb4_fu5_table_help_polar.png`, `tb4_fu5_mixer_polar.png`, `hidpi_3x_polar.png` (3x).
  The embedded native editor can't be shown on Linux (no AU / VST3): native step. Minimum window (1024 x 700) and 2560 x
  1440: the TB / TB2 layout checks (inside, no overlap). Paint / tick cost: fu5/paint_tick_before_after.txt (this VM is
  noisy; POLAR's ratio to the retro skins moved 1.74 -> 1.88 at 1440 and 1.56 -> 1.37 at 4K, within its variance; the
  60 Hz tick is unchanged at about 1 ms).

- After: tb4_2026-12-11/wp6_wp9/tb4_table_instrument_polar.png, tb4_table_bank_polar.png, tb4_table_help_polar.png;
  tb4_2026-12-11/wp3_wp5_wp4/tb4_eq_page_polar.png, tb4_fx_page_polar.png.
- Before (`4be0b9d`, the commit before this session, same rig: POLAR 1440 x 940, built locally from a throwaway worktree
  whose ui2_test only took these shots): tb4_2026-12-11/before_4be0b9d/before_table_page_polar.png,
  before_eqfx_page_polar.png (the combined EQ / FX page, EQ/FX key), before_fx_insert_page_polar.png (slider controls).
  Also docs/design/polar-fx/current/ (the owner's references, incl. the AUTOMATION list).
- Approved-design comparison (docs/design/polar-fx/approved/): the FX page follows 02's structure (slots across, editor,
  macros, signal path). Differences, by the README's precedence rule (written requirements win): the instrument keys stay
  under INSTRUMENTS (the image draws them over the page); the slot's BYPASS / LEARN / MODULATE row is the existing effect
  page's; the macros are bars with TARGETS... (not knobs); a native editor's own look is the plug-in's.

## 5. WP7 existing work (brief s4)

| Item | State |
|---|---|
| NEW-031 Windows GUI run | Evidence from the consolidated TB4 build (option B is in it); no build for it alone |
| Misleading GUI workflow success | Done (option B, `c3502cc`) |
| NEW-029 limiter reset | Experimental, off; owner decision outstanding (after ChatGPT's view) |
| DSP-Lab R16 / end guard / slicing | Waiting on DSP-Lab's definitions and evaluations |
| PR-AUD-001 | Stage 2 (player-only command queue) proposed; NEW-032's atomic publication fits it - not applied (needs a TSan build with a planted control) |
| NEW-027 reverse | Measured (CHECKPOINT_11); heritage decision outstanding |
| PF-013 throws | Design for review; needs a symbol other than `&` (owner question, not blocking) |
| PF-007 fades / PF-023 OctaMED | Owner approval / DSP-Lab validation outstanding; nothing implemented |
| PF-024 documentation | On the roadmap; README and the TABLE help updated for TB4 |
| Anti-click studies | Studies stay test-only; no production default |

## 6. Outstanding before packaging (WP8)

0. **Final candidate `6d32ff2`:** ASan + UBSan ui2_test **1031 / 1031, no report** (planted control in final/); TSan
   (clang 18, `-fsanitize=thread`) `prv_processor_test table-publish`: 1,500 reads against the rendering audio thread, **no
   report, exit 0**; planted control `PRV_PLANT_RACE=1` (the voices read directly): **TSan reports the data race** at
   Player.cpp `startTable` against the read, exit 66.
1. **ASan + UBSan (at 1014): done.** ui2_test built with clang 18 (`-fsanitize=address,undefined`, `-O1 -g`, errors stop the run) under
   Xvfb: **1014 / 1014 PASSED, no sanitizer report**; planted control (`UI2_PLANT_END=access`): ASan reports the SEGV at the
   planted line, exit 1 (evidence wp3_wp5_wp4/ui2_test_asan_ubsan_summary.txt, asan_planted_control.txt). The plug-in
   editor's embed / detach lifetime cannot run without a real AU / VST3 on Linux: native check at the build.
2. **Before images: done** (s4).
3. Native-only checks (the build): Feature Update 5 at Retina / Windows DPI and over real plug-in editors; AU / VST3 editor embedding, DETACH / ATTACH, resizing, DPI and focus; Cmd+Alt+A and the
   right-click in plug-in windows; recorded automation from real AU / VST3; Windows ui2_test summary (NEW-031).

## 7. Proposed Test Build 4 packaging scope (for approval after this review)

One consolidated build of `b3.1/checkpoint-7` at the reviewed commit, label `beta.3.1-test.4`, on a new integration branch
(no build runs while another is in progress; check `gh run list` first). Test Builds 1-3 kept as fallbacks. Contents: s1 and
s2. No merge to main; no experimental DSP; song format v40 as approved.

## 8. Decisions for the owner

- Linking Feature Update 5's addendum (docs/design/polar-fx/button-glow/README.md) from issue #6: a GitHub write this
  environment refuses.

- Settled by the Checkpoint 12 independent review (11 Dec 19:05): PF-013 - `&xx` stays the bank's, REVERB THROW's symbol
  deferred (not asked again); NEW-034 corrected (s2); NEW-032 corrected (s2); one packaging run authorised on successful
  final validation (s7); issue #6 updated by ChatGPT.

## 9. Test Build 4 owner checklist (draft; final with the build's downloads)

What's new: TABLE BANK and `&xx`, the TABLE page's views and ? help, automation BYPASS / stars / right-click / Cmd+Alt+A /
recorded plug-in moves, separate EQ and FX pages with knobs and an in-page plug-in editor, keyboard focus fixes.

1. TABLE key (bottom row) opens the page on INSTRUMENT TABLE; TABLE BANK switches; nothing changes in the song. Expected: the
   same table, ON and playback.
2. TABLE BANK: ADD, type rows, RENAME, CATEGORY, CLONE, DELETE (the question), UNDO / REDO each. Expected: slot numbers never move.
3. In the pattern type `&01` on a note (Shift+7); right-click an FX cell > & TABLE BANK picks by name. Expected: that note
   only plays the bank table; the next note doesn't; the instrument's ON unchanged.
4. `&` and `$` on one note: `&` wins; `&00` or an empty slot: as without `&`.
5. Save, reopen: bank and `&` kept. Open that song in Test Build 3: refused with "newer version". A song without them opens
   in Test Build 3.
6. EXPORT a table / the bank, IMPORT into another song (ADD and REPLACE). Expected: numbers kept where free.
7. HOLD TO PLAY in TABLE BANK: the instrument shown plays the bank table.
8. ? help: opens, scrolls, Esc / CLOSE HELP close it; the command list matches the right-click list.
9. Typing -12 over a NOTE that holds +05 gives -12 (NEW-033).
10. AUTOMATION: draw an envelope; right-click its name > BYPASS (grey star, not heard), ENABLE (cyan), CLEAR, UNDO.
11. Right-click a mixer send / fader / effect parameter with an envelope: EDIT / BYPASS / CLEAR there too.
12. In a plug-in's own window: move a knob (the AUTOMATION list picks it); press Cmd+Alt+A (the menu); with REC AUTO + EDIT
    + playing, move a knob: points appear in that block's envelope; one UNDO removes the pass.
13. INSTRUMENTS keys: LOAD | EDIT | PARAMS | EQ | FX | LOOP | MORE. EQ: full-width EQ. FX: three slots, the first holding an
    effect opens; built-in effects as knobs (same sound and ranges); MACROs; SIGNAL PATH folds.
14. A plug-in in an FX slot: its editor in the page; DETACH (own window, resizable), ATTACH (back); its settings kept throughout.
15. Keyboard (PB-010): AUTOMATION list arrows; nothing leaks to the SEQUENCE list.
16. Feature Update 5 (POLAR): selected keys and rows glow cyan, hover is lighter, pressed darker, disabled flat; REC stays
    red; DETACH is an outline; each section has a quiet border; EQ / FX lit for their page. Expected: easy to see what is
    selected, nothing else lit, every key where it was. Other skins look as before.
17. NEW-034: a sample with its TABLE on and an E90 (or R) row, OFF in the pattern before that row. Expected: silent after
    the OFF (Test Build 3 played it again); without the OFF the row still retriggers; a synth's release still steps.
18. NEW-032: TABLE page while the song plays. Expected: the playing-row light follows as before.
