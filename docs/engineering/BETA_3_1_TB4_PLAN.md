# Paula's Revenge — Beta 3.1 Test Build 4: plan, file ownership and compatibility gates

11 Dec 2026, from the owner's Test Build 4 brief (TASK.md). Working branch `b3.1/checkpoint-7` (builds nothing); one
consolidated native build at the end, its scope approved first. No merge to main.

## 1. Registered

| ID | Issue | WP | What |
|---|---|---|---|
| PF-025 | #3 | WP1 | Automation right-click (EDIT / BYPASS / ENABLE / CLEAR), stars only in the AUTOMATION list, host-owned fallback |
| PF-026 | #4 | WP1 | Recorded AU / VST3 gestures visible and editable in AUTOMATION |
| PB-010 | #5 | WP2 | AUTOMATION list arrows leaked to the SEQUENCE list; application-wide focus audit |
| PG-022 | #6 | WP3 / WP4 / WP5 | Separate EQ and FX pages, embedded native editor with DETACH / ATTACH, rotary built-in FX |
| PF-027 | #7 | WP6 | Global TABLE BANK (01–FF) and a per-note bank command |
| PG-023 | #7 (addition) | WP9 | Permanent TABLE key on the bottom bar, INSTRUMENT TABLE / TABLE BANK views, ? help |

Test Build 3's owner acceptance is recorded (PB-002, PG-020, PG-021 closed for macOS / POLAR; NEW-030 and the TABLE
preview confirmed on macOS; NEW-031 open).

## 2. Work packages: order and file ownership

Owner, 11 Dec 2026: at most two concurrent subagents for independent packages (a temporary Test Build 4 exception in
CLAUDE.md); coupled packages stay in the primary session. Each package owns its files; a shared file is changed by its owner package only, the others go through the interface named here.

| Order | WP | Owns | Shared interface |
|---|---|---|---|
| 1 | WP2 focus | `PaulaEditor::FocusClicks` / `keyPressed` routing, each panel's `keyPressed` | the focus-section rule (PB-002): a key a focused part doesn't use stops there |
| 2 | WP9 TABLE navigation and help | bottom-row TABLE key (`EditorPolarR2.cpp`), `TablePage` view switch, help panel | command text from `Commands.cpp` (`commandList`, `describeCommand`) |
| 3 | WP3 EQ / FX pages | instrument row (Panels), `MixerPage` inset layout under POLAR | `MixerPage` effect-page API used by WP4 / WP5 |
| 4 | WP5 rotary FX | a shared POLAR rotary control (new, `ui/modern/`), the built-in effect pages' layout | parameter ranges, defaults and mapping read from the existing effect tables, never redefined |
| 5 | WP4 native editors | editor ownership in `PluginHost` / the FX page: embed, DETACH / ATTACH, lifetime | the processor is never recreated; only the editor |
| 6 | WP1 automation | `AutomationPanel` (list, stars, menu), `Song.h` `AutoLane` (bypass) | right-click menu offered by WP3–WP5's controls through one callback |
| 7 | WP6 TABLE BANK | `Song.h` bank, `Player` table source, `SongFile.cpp`, `SongOps.cpp`, `CommandPicker` | `TablePage`'s editor (WP9) shows a bank table the same way as an instrument's |
| 8 | WP7 existing work | as the registers and STATUS.md list it | — |
| 9 | WP8 integration | `ui2_test`, `gui_audit`, heritage, ctest, sanitizers, the report | — |

## 3. Compatibility gates (owner, 11 Dec 2026: v40 approved as proposed; `&xx` approved)

**3.1 A song-format increment.** The format is one versioned stream (`SongFile.cpp`, `kVersion` 39); a reader rejects a
newer version ("This song was saved by a newer version"). Two Test Build 4 features have nowhere to go in v39:

- PF-025: a bypassed automation lane (`AutoLane` has no bypass field; issue #3 asks for save / reopen with the bypass state);
- PF-027: the TABLE BANK (255 named, categorised tables) and the new command in cells and table rows (a v39 reader turns any
  command ≥ 42 into 0).

Proposed: **v40, written only by a song that uses one of these** (a bank entry, the bank command, a bypassed lane), the same
gate as v38 / v39. Every other song is saved as today and still opens in Test Build 3; a v40 song is refused by Test Build 3
with the existing message, never silently cut. Backups and autosaves as today. A .MOD export drops the command like every
other non-ProTracker command. PF-007's pending v40 / format gate is separate and nothing of it is implemented: if both are
approved, PF-007 takes the next number.

**3.2 The bank command.** Audit of the registry (`Song.h`, `Commands.cpp`): 0–F (ProTracker), G–Z (16–35), `#` 36 CHORD,
`?` 37 CONDITION, `@` 38 PHRASE, `!` 39 DUB THROW, `$` 40 TABLE, `>` 41 HOP (tables only): all taken. `$xx` beyond 3F is
not usable (instruments stop at 3F) and would change `$`. **Correction (11 Dec, after the owner's approval):** this audit
missed two unapproved proposals: PF-007 reserves code 42 and `~`, and PF-013's design (CHECKPOINT_11 s7, for review)
proposes `&xy` REVERB THROW as code 43. The owner approved `&xx` for the bank; so the bank takes **code 44** (clear of
both reservations; the code is internal), and PF-013 needs another symbol at its review (flagged to Jamie). Proposed: **`&xx`**:
Shift+7 on both UK and US layouts with no dead key (`#` needs a Shift+3 special case on a UK Mac); not bound in the
pattern editor or the window. `&01`–`&FF`: that bank slot's table for this note's voice only; `&00`: no effect.
Rules proposed for review: `&` and `$` on the same note: `&` wins; a missing or empty slot: the note plays as it would
without `&` (the validator lists it, like a `$` past 3F); note OFF, voice stealing, HOP and SPEED as for an instrument
table; editing a bank table while it plays: as editing an instrument's table today. Storage: 255 slots preallocated in the
song (no audio-thread allocation; names and categories never read by the audio thread).

## 4. Limits known now

- Native AU / VST3 embedding, detaching, DPI and the host-owned right-click fallback can only be shown on macOS / Windows
  (the consolidated native build and the owner's Mac); Linux checks cover layout, lifetime and the editor-only recreation.
- NEW-031 (Windows GUI run) is evidence for the same consolidated build; no build for it alone.
- Workflow change: approved (option B, 11 Dec 2026) and applied: a FAILED or INCOMPLETE GUI run turns the run red.

## 5. Progress

- **Owner, 11 Dec 14:07: continuous development** (docs/tasks/BETA_3_1_TB4_OWNER_INSTRUCTION_CONTINUOUS.md): carry on
  through every work package without stopping or asking; owner interrupted only for a genuine blocking decision
  (compatibility, security, data loss, significant architecture, spending beyond budget); next delivery: the integrated
  Test Build 4 candidate. Progress is recorded here.

- PB-010 (WP2): corrected (`AutomationPanel::keyPressed`: Up / Down / Page Up / Page Down / Home / End move the list; Delete
  with no point, Left / Right, Tab, Insert stop there; a click in the AUTOMATION strip gives the page the keyboard).
  `e1d1b98`; `ui2_test` K section (three skins): 843 / 843 on Linux, 15 of the new checks fail without the correction
  (evidence/tb4_2026-12-11/). Audit done (PB_010_FOCUS_AUDIT.md): plug-in window, NOTES and name-box Tab routes
  corrected (`d4278da`; 6 checks, all failing before). PB-010 complete pending the native build and the owner.
- PG-023 part 1 (WP9): the TABLE key on POLAR's bottom row (`d0863d2`; IA-009; ui2_test T section). Still to do: the
  INSTRUMENT TABLE / TABLE BANK views and the ? help panel (draft text: docs/design/table-help/).
- Workflow option B applied (`.github/workflows/build.yml`).
- Linux totals now: ui2_test 864 / 864. No `Source/engine` change yet: heritage and ctest not affected (rerun at integration).
- **WP6 TABLE BANK, done (Linux)** (`841e490`): `Song::tableBank` (255 `BankTable`: name <= 24, category <= 16, SPEED + 16
  rows; preallocated, names never read by the audio thread); `&xx` = code 44 (`commandKnown()`: 42 / 43 stay non-commands);
  `Player::tableSource`: `&01`-`&FF` wins over `$` and the own table, `&00` / a slot with no rows = as without `&`; voice
  table source `kTableSourceBank + n`; `previewBankTable` (audition); nothing written (TABLE ON, bank). Song format **v40**
  gated by `Song::needsV40()` (bank, `&` anywhere, a bypassed lane): v38 / v39 sections written (possibly empty) when v40;
  every other song byte-identical (COMPAT-001 golden file and COMPAT-002 / 003 pass). Bank undo (`History::bank`, one slot
  or the whole bank), purge keeps instruments named by a bank row's `$`. `.ttable` / `.ttbank` JSON files
  (`TableBankFile.cpp`). Command registry: `& TABLE BANK` (picker examples = the bank's tables by name; status line
  names the table). Tests: EngineTest `testTableBank`, FileTest COMPAT-004, ui2_test TB section.
- **WP9 views and help, done (Linux)** (`841e490`, `0d87b66`): INSTRUMENT TABLE / TABLE BANK views (switching changes
  nothing); bank list with SEARCH, SHOW (category), EMPTY SLOTS, ADD / EDIT / CLONE / RENAME / CATEGORY / DELETE (with a
  question naming the notes that use it; the Delete key never deletes: PB-002), IMPORT / EXPORT, PRESETS, COPY / PASTE
  across views, TO BANK / TO INSTRUMENT (ON kept), HOLD TO PLAY / Space audition; keys: list Up / Down, Tab / Right into the
  editor, Esc back, letters stop in the list (PB-010). ? help: `docs/design/table-help/TABLE_HELP.txt` built in
  (`PrvDocs::TABLE_HELP_txt`), `{{TABLE_COMMANDS}}` / `{{BANK_COMMAND}}` filled from the registry, sections 1-7, bank
  section final; scrollable, CLOSE HELP / Esc, tooltip + accessible name. README Tables section updated. IA-010.
  Screenshots: evidence/tb4_2026-12-11/wp6_wp9/. Linux: ctest 20 / 20 (heritage 152 / 152 inside `heritage.baseline`),
  ui2_test 959 / 959.
- **WP1 automation, done (Linux)** (`13ee3fc`; ui2_test TB1 23 checks, total 982 / 982; EngineTest: bypassed envelopes play
  exactly as no envelopes): lane BYPASS (v40, the player
  skips it; undoable), cyan / grey stars drawn in the AUTOMATION list only (`PixList::getRowStar`), right-click a list row
  or a mixer / instrument-page control: EDIT / BYPASS or ENABLE / CLEAR; Cmd+Alt+A (also in a plug-in's window, whose keys
  the host hears first): the same for the last control moved - the host-owned fallback; recorded automation (issue #4):
  `PluginHost::ParamWatch` keeps a hosted plug-in's own control moves made on the message thread (never the player's own
  envelopes / commands, which run on the audio thread); the AUTOMATION list follows them; REC AUTO + EDIT + playing writes
  them as envelope points in the block playing (one undo step a pass, the pass's span replaced, thinned); a control learned
  as a V / J / L / Q / H / W knob is recorded as its command only (no automation twice). IA-011. ui2_test TB1 section.
- Native-only for WP1: the right-click on a hosted plug-in's own interface (Cmd+Alt+A is the fallback; to check on the
  owner's Mac), and whether each AU / VST3 reports its own control moves on the message thread (JUCE's AU / VST3 hosting
  does for edits in their windows; a plug-in that reports from another thread is followed and recorded by its knob
  commands only) - both on the TB4 checklist.
- Parallel work: the owner allows up to two subagents for TB4, but starting one was refused by this environment's
  permission check (11 Dec); the work packages ran in the primary session, in order. Not routed around.
- **WP3 / WP5 / WP4 EQ and FX, done (Linux)** (`63124f8`; ui2_test TB2, total 1011 / 1011): POLAR keys LOAD | EDIT | PARAMS
  | EQ | FX | LOOP | MORE; EQ page full width; FX page (three slots, editor, MACROs, SIGNAL PATH); rotary built-in controls
  (`PixSlider::rotary`); plug-in editor in the page with DETACH / ATTACH (`PluginHost::embedEditor`). IA-012, IA-013.
- **NEW-033** and **NEW-035** corrected; **NEW-034** reproduced by render (owner's decision). Registers regenerated.
- Final Linux validation (with Feature Update 5): ctest 20 / 20, ui2_test 1031 / 1031.
- **Feature Update 5 (PG-024, owner 11 Dec 17:38; addendum to issue #6):** POLAR illuminated keys and modular section
  borders throughout POLAR - docs/design/polar-fx/button-glow/ (README = the addendum; references 01-04). Shared painters
  (`ModernTheme.cpp`); IA-014; tests ui2_test TB3. Linking it from issue #6 needs a GitHub write (refused here): for Jamie.
- **Consolidated report: BETA_3_1_CHECKPOINT_12.md** (for ChatGPT's review; packaging scope s7; checklist draft s9).
- **Checkpoint 11-12 independent review (11 Dec 19:05; docs/tasks/BETA_3_1_CP12_INDEPENDENT_REVIEW.md):** provisional
  acceptance; FU5 kept; issue #6 updated by ChatGPT; PF-013 not a blocker (`&xx` the bank's, REVERB THROW deferred).
  NEW-034 corrected (`6d32ff2`: an ended note's table steps on but no row restarts it; instrument and bank tables, two
  tracks, release, live and preview asserted; heritage 152 / 152). NEW-032 corrected (`6d32ff2`: published atomics;
  `app.tablepublish`; TSan clean, planted control caught). Final validation of `6d32ff2`: ctest 21 / 21, ui2_test 1031 /
  1031, ASan + UBSan 1031 / 1031 (planted SEGV caught), evidence tb4_2026-12-11/final/. Then the one authorised packaging
  run: `integration/beta-3.1-test-4`, label `beta.3.1-test.4`; results in BETA_3_1_TEST_BUILD_4.md.
- **Packaging run 48865063311 (`2f7c620`): failed the engine gate on both platforms, nothing packaged.** macOS
  `app.processor` bus error = NEW-036 (the autosave thread's read-back held two 265 KB Songs on a 512 KB stack; the app
  would have crashed at its first autosave); Windows `files.robustness` = the test program's own stack; Windows ASIO off
  (downloads failed). Corrected `95bb0d1` (Songs on the heap; app.stack512 with planted control; prv_file_test /STACK on
  MSVC; app.tablepublish labelled). Replacement run: awaits the owner's approval (BETA_3_1_TEST_BUILD_4.md s7).

## 6. Findings from the Test Build 4 work (by reading; to register in the issue register with reproductions)

From writing the TABLE help against the source (`docs/design/table-help/TABLE_HELP_DRAFT.txt`, its SOURCES CHECKED and
UNCERTAIN sections):
- **Note OFF does not end a table on a sample:** a later E9 / 9 / P / S row starts the cut sound again (Player.cpp
  ~738, ~1153, ~1313–1326). Registered NEW-034; corrected after the Checkpoint 12 review's approval (s5).
- **TABLE cell help shows the pattern meaning:** E9Y / ECY ignore Y in a table, 9, 1 and 2 act differently there, and
  `tableAllows()` accepts every E command though only E1 / 2 / 8 / 9 / A / B / C do anything (no "not used" warning).
- **Negative NOTE entry:** typing -12 over a NOTE cell that has a value gives +12 (TablePage.cpp ~452–461).
- **HELP's text pipeline** (`HelpPage.cpp` `helpText()`) turns `$` into S, `@` into AT: the TABLE help must not go
  through it (WP9 design note).
- **SPEED** is 0–16 on the page, 0–64 in the engine and the file (documented as the page shows it).
- Presets with a separate HOP row hold the last step one row longer (EngineTest.cpp asserts it): documented, not changed.
