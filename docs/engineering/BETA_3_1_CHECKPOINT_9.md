# Paula's Revenge — Beta 3.1, checkpoint 9: owner acceptance, POLAR-first, integrated EQ / FX, studies for review

10 December 2026. Engineering (Claude) wrote this report in answer to "Paula's Revenge — Checkpoint 8 Engineering Review,
Owner Acceptance and Combined Development Instructions". That review is kept word for word in `TASK.md` until the wrap, then
under `docs/tasks/`. Engineering does not certify its own work: ChatGPT's independent review and the owner's acceptance remain
mandatory. No owner-reported issue is called resolved because a test passes.

The work is on branch `b3.1/checkpoint-7`, continuing from checkpoint 8 (`9f05862`):
- **Code:** `a67d409` (PG-021, GUI under POLAR) and `6fa313f` (test-only studies and a read-only audit tool).
- **Documents:** the commits that carry this report.

What this checkpoint did not do:
- **No build was started.** Pushes to `b3.1/**` build nothing, and Test Builds 1 and 2 stay available.
- **The app's sound is unchanged.** The only engine change is a study switch (NEW-029) that nothing in the app sets. The 152
  heritage renders are bit-identical (s7).
- **Nothing was decided on the owner's or the reviewer's behalf.** No production DSP, default or format change, no
  architecture migration, no merge to `main`.

## Summary (the review's s30)

| # | Deliverable | Where | State |
|---|---|---|---|
| 1 | Naming convention | s1 | Recorded (CLAUDE.md, GOVERNANCE.md, STATUS.md) |
| 2 | Test Build 2 owner acceptance | s2 | Registers updated; **PB-002 stays open** (s2) |
| 3 | POLAR-first policy | s3 | Recorded (CLAUDE.md, GOVERNANCE.md, STATUS.md, ROADMAP.md) |
| 4 | Deferred interface alignment register | s3 | `INTERFACE_ALIGNMENT_REGISTER.md`, IA-001 to IA-008 |
| 5 | Integrated EQ and FX | s4 | PG-021 implemented under POLAR; automated validation complete (Linux) |
| 6 | Before-and-after screenshots | s4 | `evidence/beta3_1_cp9_2026-12-10/pg021/` |
| 7 | GUI regression evidence | s4, s7 | ui2_test 822 / 822; 52 before/after renders identical where nothing should change |
| 8 | Incremental owner-testing policy | s5 | Recorded; the Test Build 3 checklist follows it (s19) |
| 9 | Feedback and engineering registers | s6 | Regenerated; PG-021, PF-024, NEW-030 added |
| 10 | DSP-Lab round 16 reconciliation | s8 | Part 2 read and answered; the note for DSP-Lab is ready |
| 11 | Breakbeat slicing | s9 | No new product work; DSP-Lab coordination (not accepted for production) |
| 12 | NEW-029 limiter investigation | s10 | Controlled comparison built and run (test-only) |
| 13 | Audition take-over validation | s11 | No new work this checkpoint (native at Test Build 3) |
| 14 | Natural termination comparison | s12 | R16 s3.6 shortRule table done; R14 table and 1e-5 check need DSP-Lab's definitions |
| 15 | PR-AUD-001 | s13 | Stage 1 per-category count done; `previewTable` alternative prepared (not applied) |
| 16 | NEW-026 | s14 | No new measurement; stays open |
| 17 | PF-007 and PF-023 | s15 | PF-007: the arpeggio risk specified (spec s10); PF-023 unchanged (blocked) |
| 18 | Previously outstanding independent work | s16 | On the roadmap; not progressed this checkpoint (stated) |
| 19 | ASIO reproducibility | s17 | Unchanged: patch proposed, not applied; requirements restated |
| 20 | Manual and documentation automation | s18 | PF-024 registered; `DOCUMENTATION_AUTOMATION_SPEC.md` |
| 21 | Development roadmap | s3 | `ROADMAP.md` (new) |
| 22 | Test Build 3 scope | s19 | Proposed; needs approval |
| 23 | Incremental owner-testing checklist | s19 | Drafted |
| 24 | Risks and limitations | s20 | |
| 25 | Owner decisions outstanding | s21 | |

## 1. Naming convention (review s1)

- **Paula's Revenge** names the engineering programme: reports, tasks, STATUS, the roadmap, the registers and DSP-Lab
  submissions.
- **Twisted Tracker** stays the application's branding, unchanged: logo, title graphics, executable, installation identity,
  bundle identifiers and project compatibility.
- **Twisted-PolyEnd-Tracker** is the separate hardware firmware project.

Recorded in CLAUDE.md (its title and a rule), GOVERNANCE.md (decisions log) and STATUS.md (title and header line). This
clarifies the owner's 10 Dec decision to keep Twisted Tracker as the product name. Headings are corrected only in documents
being updated anyway: STATUS, CLAUDE.md, this report, the DSP-Lab note.

## 2. Test Build 2: owner acceptance (review s3)

| Owner's result (10 Dec) | Register | Recorded |
|---|---|---|
| PG-016 RADIO button, POLAR: PASS | PG-016 | **Closed** (POLAR change; MUTATOR's equivalent is IA-002) |
| PG-017 Arranger scrolling: PASS | PG-017 | **Closed** |
| PG-018 / 019 Track headers, POLAR: PASS; mixer panning: PASS | PG-018, PG-019 | **Closed for POLAR only.** MUTATOR's built implementation is not accepted (IA-003 / IA-004) |
| MUTATOR track headers: NOT TESTED | — | Deferred to the interface alignment programme (IA-008) |
| Track banks and BIG VIEW: PASS | PG-013, PF-008, PB-003 | **Closed** on that result. Mapping the test to these three IDs is engineering's: **for the reviewer to confirm** |
| Keyboard sample triggering (listed in the review as "PB-002 Keyboard sample triggering: PASS") | — | **A separate successful owner test** (playing samples from the computer keyboard). No register item is closed by it; it is recorded in BETA_3_1_TEST_BUILD_2.md s8 |
| PB-002 Delete-key targeting | PB-002 | **Not tested; stays open.** The owner confirmed (start of this checkpoint) that the PASS above was keyboard sample triggering. The native macOS Delete test is on Test Build 3's checklist (s19) |
| General playback: PASS | — | Noted; no register item |

Every closure records the owner's wording and ChatGPT's acceptance (review s3) as the independent verification. The
owner-testing dependency for Test Build 3 is met within the tested scope.

## 3. POLAR-first, the alignment register and the roadmap (review s4, s23, s26)

- **Policy.** New GUI features, layouts and interface corrections go into POLAR only. POLAR is the owner-testing,
  screenshot and documentation skin. Shared functionality, DSP, security, reliability and compatibility stay reusable across
  skins. Other skins keep working, with nothing removed and existing MUTATOR work kept. CHOPPAGE is unchanged unless
  authorised.
- **Where it is recorded:** CLAUDE.md, GOVERNANCE.md (decisions log, and a "Checkpoint 8 review" standing-instruction table),
  STATUS.md, ROADMAP.md.
- **`INTERFACE_ALIGNMENT_REGISTER.md`** (new, hand-maintained) holds IA-001 to IA-008:
  - POLAR revision 2;
  - RADIO;
  - PAN off the headers;
  - track names;
  - the AUDIO options;
  - PG-021;
  - OctaMED models (when approved);
  - the deferred MUTATOR owner tests.
  The other skins' alignment is one pre-release programme that keeps each skin's visual identity.
- **`ROADMAP.md`** (new): Beta 3.1, Beta 4, Beta 5, Beta 6, pre-release alignment and release candidate, as the review gives
  them. It also lists the independent packages that stay on it (s16).
- **Deferred, and not asked of the owner** while POLAR is in development: MUTATOR M1 / M2 and PAN in the retro headers.
  SKIN_PROGRAMME_CP8.md stays as the groundwork.

## 4. PG-021: EQ and FX in the window (review s5; IA-006)

**Registered** as PG-021, approved by review s5. **Implemented** in `a67d409`, under POLAR and POLAR HERITAGE (which has POLAR's
window):
- **Placement.** An instrument's EQ / FX page and its inserts' effect pages go in PARAMS' place, beside the SEQUENCE, BLOCK and
  INSTRUMENTS panels. They have the same left, top and width as PARAMS. They also take the spectrum strip's height, because EQ
  has its own SPECTRUM and an insert has its INSTRUMENT ONLY analyser.
- **Navigation.** No CLOSE or BACK. The instruments panel's EDIT, EQ/FX and PARAMS keys, Tab / Shift+Tab and Esc move between
  the pages: Esc on an insert goes to its EQ / FX page, and Esc on EQ / FX goes to the page it came from. `<` `>` are kept.
- **MIXER** on these pages opens the MIXER itself, full width as before, and is lit only for it.
- **Selection.** Picking another instrument in the panel, now in view, takes the page to that instrument: its EQ / FX page, or
  the same insert.
- **Live and history.** Adjusting during playback, automation (the last control touched, AUTOMATE) and undo / redo work as
  before.
- **Layout.** The narrower page keeps its keys' height and type; only spare width is trimmed. EQ FLAT and SPECTRUM get a row of
  their own when they don't fit. Overlapping EQ graph labels are left out. Nothing is shrunk past what the existing scaling
  does.
- **Not changed:** EQ or effect processing, the song format, the sound, the MIXER's own pages, and MUTATOR, MUTATOR HERITAGE and
  the 21 retro skins.

**Validation (Linux, headless):**
- **ui2_test "U" (28 checks):**
  - POLAR at 1280 × 800, 1440 × 940, 1920 × 1080, 2560 × 1440, 3840 × 2160, and A+ at two sizes: in place, panels shown, no
    CLOSE / BACK, nothing overlapping or outside;
  - POLAR HERITAGE;
  - Tab, the panel keys, Esc and MIXER;
  - instrument selection;
  - GAIN changed while playing, with undo / redo;
  - automation;
  - a bit-identical song render after visiting every page;
  - MUTATOR, MUTATOR HERITAGE and WORKBENCH unchanged.
- **Whole suite:** 822 / 822 (794 before, plus these 28). The resizing, high-DPI and keyboard sections all pass.
- **Screenshots** (`evidence/.../pg021/`):
  - before and after, EQ and FX at 1440 × 940;
  - EQ and FX at the minimum 1280 × 800;
  - full screen at 1920 × 1080 and 2560 × 1440;
  - PARAMS and EDIT for comparison.
- **`pixel_compare.txt`:** EDIT, PARAMS and the MIXER under POLAR, and every page under MUTATOR and DARK, at four sizes: 52
  renders identical before and after. Only POLAR's EQ and FX pages changed.
- **Not yet:** a native screen and the owner. The GUI step's native images come with Test Build 3.
- **For review:** engineering reads "the EQ and FX pages" as the instrument's own pages, the ones that sit beside EDIT and
  PARAMS. The MIXER and its track channel pages stay full width.

## 5. Incremental owner testing (review s7)

Recorded in CLAUDE.md, GOVERNANCE.md and ROADMAP.md. Each owner build carries What's New and a short checklist of what is new,
changed, corrected or directly affected, with an expected result each. Accepted items keep their acceptance unless affected.
Full manual acceptance happens only at major milestones and release candidates. Automated coverage is not reduced (this
checkpoint added 28 UI checks and two study tests). The documentation specification (s18) makes What's New and the checklist
from the registers.

## 6. Registers (review s3, s29)

- **Feedback (`paula_beta_feedback.json` → PAULA_BETA_FEEDBACK_REGISTER.md, 54 items):**
  - Test Build 2's closures (s2) and PB-002's history;
  - PG-021 (Automated validation complete);
  - PF-024 (Triaged: the specification now, the manual later);
  - history notes on PG-020, PF-023, PF-009, PF-013 and PF-020.
- **Engineering (`register_data.py` → ISSUE_REGISTER.md, STATUS_REGISTER.md, issues.json, 151 items):**
  - NEW-030 added (s8);
  - NEW-026, NEW-028, NEW-029 and PR-AUD-001 notes updated as the review asks.
- **Not regenerated: `ENGINEERING_ISSUE_REGISTER.md`.** It needs the full branch history, and this clone is shallow. The
  limitation stands, as review s29 asks it to be stated.

## 7. Regressions (Linux, a shared 2-CPU machine)

| Suite | Result |
|---|---|
| ui2_test (UI-2 acceptance, both modern skins) | 822 / 822 |
| heritage.baseline | 152 cases, 0 changed, largest difference 0 (run at `a67d409` and again with `6fa313f`) |
| engine.all, engine.helix, .tg101, .ring, .studio, .audit; files.robustness; app.processor, app.pb002, app.pb004, app.new022; drums.rehit; study.pb008sr; study.new029; profile.endguard | all pass (16 / 16 at `6fa313f`) |

The native runs come with Test Build 3.

## 8. DSP-Lab coordination (review s9)

The note for the owner to pass on is `DSP_LAB_NOTE_PAULAS_REVENGE_CP9.md`. It uses Paula's Revenge as the project identifier and
covers:
- the corrected STOP handling;
- the 17.6 ms row as the historical control path, not the product;
- the slice-onset early-point regression and the review's evaluation list;
- the R16 s3.6 results;
- the R16 part 2 answers;
- NEW-029 for information.

**Round 16 part 2** (read at DSP-Lab `afaead8`), reconciled:
- **Candidate in checkpoint 7:** confirmed. Test Build 3's results will be labelled by their source commit.
- **Properties (a)–(d)** (incoming note independent, the change inside its window, live = offline at four block sizes, no
  allocation or lock in `render`): planned for the study tool before Test Build 3, for the native run at no extra build. Not
  done here.
- **Request 1** (`static_assert` that the stats atomics are lock-free): agreed. It goes in with the next engine change, and it
  changes no sample.
- **Request 2:** there is no in-app study switch (review s21), so it does not arise.
- **Request 3:** LOAD INSTRUMENT frees the old instrument inside the lock. **Confirmed** in `SongFile.cpp placeInstrument` and
  registered as **NEW-030** (OUTSTANDING 7). The proposed fix is a swap, with the old instrument freed after the lock. Not
  applied: it is PR-AUD-001's area, for review.
- **C14:** no change, as DSP-Lab proposes. **C15:** a listening item.

## 9. Breakbeat slicing (review s12)

No product change this checkpoint. `refineSliceOnsets` stays experimental and is **not accepted for production**. The
regression (points moved back by up to 19 ms) and the review's evaluation list go to DSP-Lab (note s3). The synthetic
known-onset tests are retained. Real breakbeats wait for appropriately licensed material, from DSP-Lab or the owner. Saved
points are never moved, manual slicing and CHOPPAGE are untouched, and pre-roll stays deferred.

## 10. NEW-029: the limiter across a song load (review s15)

**Study:** `Player::setLimiterResetStudy`, off by default and in the app. It resets the limiter on `replaceSong` only, not on
`exchangeSong`, which serves whole-song undo of the same project. Test: `prv_processor_test new029-limiter` (ctest
`study.new029`); evidence in `new029_limiter_study.txt`.

| Measured (CLEAN, 48 kHz; A: 8 full-scale subs, limiter gain 0.259 = −11.7 dB; B unrelated, loaded and played 10 ms later) | Retained (today) | Reset (study) | Cold (A stopped 2 s earlier) |
|---|---|---|---|
| Limiter gain at the load | 0.259 | 1.000000 | 0.999785 |
| B's first 150 ms, RMS | −20.31 dB (−5.50 against cold) | −14.80 dB | −14.81 dB |
| B's 150–500 ms, RMS | −15.77 dB | −14.79 dB | −14.79 dB |
| Largest difference from cold | 0.19 | 0.000055 (−85 dB: the cold limiter's unfinished recovery) | — |
| Output between load and PLAY | exactly 0 | exactly 0 | — |

Also measured:
- **STOP / PLAY of the same song** keeps the gain reduction, study on or off (0.259 both): the study touches only a load.
- **A whole-song undo** (`exchangeSong`) keeps it, study on.
- **Five loads 5 ms apart:** finite, peak 0.900, identical twice.
- **Offline renders** start from a fresh player, so with the reset a load's live start matches what an offline render of
  that song starts with.
- **Interaction with master settings:** the reset sets only the limiter's gain and hold. Thresholds, release, the master
  level and the heritage engines are untouched.

**Engineering's reading, for review:** reset on `replaceSong` only matches the review's preferred direction:
- unrelated songs no longer inherit gain reduction;
- no step is possible, because the output is silent at a load;
- a project's own STOP / PLAY and undo are unaffected.

Not yet examined:
- **Loading during playback with PB-008 tails:** tails are cut at a load (SR-01), so the result is the same.
- **Listening.** It needs the owner's ears.

**Nothing changes in production** before review and the owner's approval.

## 11. Audition take-over (review s13)

No new work this checkpoint. Checkpoint 8's test-only design and its validation list stand, with 3 ms the primary candidate
and 5 ms for comparison. Not wired into the browser. To come:
- the native stress run at Test Build 3;
- the review of the processor-lock dependency (PR-AUD-001 must replace it);
- a future ownership design compatible with PR-AUD-001.

## 12. Natural termination: R16 s3.6 (review s14)

`prv_end_guard_study` section 5 (new; evidence in `end_guard_study_cp9.txt`) compares `shortRule` 0, the quarter-length cap,
with 1, no guard under 4 G. It uses very short percussion and high pitches at 1 and 2 ms, where the two rules differ:
- **Rule 1** leaves every note shorter than 4 G with today's corner. A 6 ms hat keeps +1.8 / +2.0 dB at C-4 / C-5, and a
  20 ms blip at C-5 with 2 ms keeps +11.8 dB.
- **Rule 0** brings those corners to about 0 dB (−1.4 dB for the blip) at a cost of 0.6–0.9 dB of the note's energy.
- **The two rules agree** on every note of 4 G or longer.
- **All invariants hold:** attacks untouched where the note is longer than 10 ms, loops and clean endings bit-identical, and
  heritage models untouched without heritageToo.

**Not done:** round 14's end-guard table (DSP-Lab product test 08 s3) and round 13's 1e-5 tolerance check. Neither is defined
in the handovers the product holds (R14 refers to them, and the R13 report has neither). DSP-Lab is asked to restate them
(note s4).

Unchanged:
- region-end protection off;
- heritage protection off;
- no rule or duration approved;
- the guard never touches valid loops.

## 13. PR-AUD-001 (review s16)

- **Stage 0 is not marked accepted.** Its native validation goes in Test Build 3's profile run (s19).
- **Stage 1, the per-category count.** `tools/lock_categories.py` (new, read-only) sorts the 297 `withLock` sites. The sheet is
  `pr_aud_001_stage1_withlock_categories.md`, and the summary is in PR_AUD_001_ARCHITECTURE.md s8.1:

  | Category | Sites |
  |---|---|
  | pattern | 56 |
  | instrument | 56 |
  | mixer | 40 |
  | structure | 29 |
  | sample | 25 |
  | automation | 8 |
  | player-only | 79 |
  | devices | 3 |
  | read-only | 1 |

  - 62 sites name more than one category.
  - A random 20 were read by hand, and all 20 were placed correctly.
  - The whole-song replacement is not a `withLock` site: it is the processor's ScopedLock swap.

  **Finding for the design:** the player-only group, the largest, needs a bounded command queue to the audio thread, not
  song versions. That is proposed as an addition to stage 2's scope, for review.
- **`Player::previewTable`:** the alternative is prepared as `proposals/PR_AUD_001_previewTable.patch` (architecture s8.2).
  `triggerNote (…, bool ownTable)` makes the TABLE page's preview play its table without writing the song. A test is
  included: the preview renders identically with the table on or off, and the switch is untouched. It was applied to the
  working copy and tested: the engine suite passed, including the new check, and the 152 heritage renders were unchanged. It
  was then taken out. **Not applied:** for the reviewer, before stage 2.
- **No migration.** The try-lock approach stays rejected.

## 14. NEW-026 (review s17)

No new measurement this checkpoint, and it stays open. Kept: the deterministic tests are separate from the
environment-sensitive timing checks, no threshold is weakened, and failing evidence is preserved. Checkpoint 8's one Linux
failure under a parallel build stays recorded. `app.processor` passed here, with nothing else running. The paced study runs
natively at Test Build 3, with no separate build.

## 15. PF-007 and PF-023 (review s18, s19)

**PF-007.** PF_007_FADE_COMMAND_SPEC.md s10 (new) addresses the **unknown-command arpeggio risk** the review confirms:
- **The risk:** two of the three cell loaders keep an unknown command's parameter, so the cell plays as arpeggio 0xy.
- **What already limits it:** an older build refuses a newer file ("saved by a newer version", `SongFile.cpp` line 781), so a
  v40 file is never misread by a pre-v40 build.
- **Specified:**
  - every cell reader clears the parameter with an unknown command, through one shared helper;
  - fade commands exist only at v40;
  - an unmapped MOD import effect is reported and inert;
  - the tests that come with it.
  Nothing is implemented, and no format increment is made before approval.

Retained: the R15 reconciled specification, the PF007-C01..C03 fixtures, the duration mappings and the v40 gate, for review.

**PF-023** is unchanged: blocked on DSP-Lab validation and owner approval. When integrated, its models go in POLAR's AUDIO
dropdown (IA-007).

## 16. Previously outstanding independent work (review s22)

None of these progressed this checkpoint. They are on ROADMAP.md and in their registers, not deferred or closed:
- **PF-009:** the MUTATOR shared DSP architecture, through TG-Development;
- **PF-013:** creative delay and reverb throws;
- **PF-020:** the MP3 specification, subject to licensing;
- **NEW-024:** exact-end loop behaviour, a heritage decision;
- **NEW-027:** the CLEAN reverse interpolation measurement;
- **PB-009:** the Amiga investigation;
- **plug-in hosting validation;**
- **instrument workflow validation.**

This checkpoint's time went to the review's owner-facing items (PG-021) and the studies above. NEW-027's measurement and
PF-013's design are the next candidates.

## 17. Windows ASIO reproducibility (review s20)

Unchanged. `proposals/ASIO_PINNING_build_yml.patch` is not applied. Before it can be applied:
- the SDK's provenance and licence;
- the exact archive version (2.3.4);
- a trusted SHA-256, established apart from the first download, with trusted acquisition kept separate from later
  verification;
- explicit failure of a distribution build without ASIO;
- the version and checksum reported.

It is presented for approval as it stands. No JUCE upgrade, no new workflow, no ASIO-less Windows package.

## 18. Manual and documentation automation (review s24, s25)

- **PF-024** is registered: Integrated Illustrated User Manual and Documentation Automation.
- **`DOCUMENTATION_AUTOMATION_SPEC.md`** (new) specifies:
  - Markdown chapters with reusable feature descriptions;
  - generated command, shortcut and model tables;
  - POLAR screenshots with stable IDs, made by `gui_audit` (a `GA_MANUAL` mode modelled on this checkpoint's `GA_PG021`) and
    re-rendered only when their pages change;
  - versioned HTML / PDF built locally with the existing stylesheet and `pdf_index.py`;
  - change tracking;
  - per-build What's New and owner checklists generated from the registers;
  - reuse through TG-Development.
- **No new CI workflows** or infrastructure.
- **No manual rewrite now:** that is Beta 6.

## 19. Test Build 3: proposed scope and checklist (review s27; for engineering and owner approval)

**Owner-facing (POLAR):**
- PG-020, the AUDIO dropdown;
- PG-021, EQ and FX in the window;
- the corrections from this review's tested scope (none outstanding).

**Engineering-only (in the build, every study off in the app):**
- round 15 with 32 slots;
- the STOP correction;
- the idle `publishTailStats`;
- the audition take-over and retire list;
- the NEW-029 study switch.

**Native measurements, in the existing profile run:**
- `profile.matrix` (R16 s3: 44.1 / 48 / 96 / 192 kHz, blocks 32–512, mean / p99 / worst, deadline misses, voices, saturation,
  release cuts; labelled by source commit; 192 kHz not classed as accepted);
- `study.pb008sr`;
- `study.new029`;
- the audition stress section;
- `profile.endguard`, with R16 s3.6;
- the paced NEW-026 study;
- the PR-AUD-001 stage 0 prototype run natively, if it can join the profile run without an app change.

**Before packaging:**
- R16 part 2's properties (a)–(d) in the study tool;
- request 1's `static_assert`;
- the review of this checkpoint;
- the scope approved;
- running or queued jobs checked;
- the local regressions and the 152 heritage renders;
- studies confirmed off;
- Test Builds 1 and 2 kept.

**Only if approved first:**
- the `previewTable` patch;
- NEW-030's fix;
- the ASIO patch.

**Not in it:** MUTATOR redesign, unused experimental controls, and any production limiter, DSP or format change.

**Incremental owner checklist (draft; POLAR only):**

| # | What's new / still to test | Do this | Expected |
|---|---|---|---|
| 1 | EQ and FX in the window (PG-021) | Pick a sample instrument and press EQ/FX on the instruments panel | The EQ page sits where PARAMS does. The SEQUENCE, BLOCK and INSTRUMENTS panels stay in view, with no CLOSE / BACK |
| 2 | ... while playing | Play the song and drag the EQ point, or its GAIN | Heard at once, playback never stops; UNDO puts it back |
| 3 | ... the inserts | Click insert 1 (an effect), then press Esc | The effect page in the same place; Esc returns to the EQ page |
| 4 | ... getting around | From EQ/FX press PARAMS, EDIT, Tab, then MIXER | Each page opens; MIXER shows the full mixer as before |
| 5 | ... another instrument | On the EQ page, click another instrument | The page shows that instrument's EQ and effects |
| 6 | ... sizes | Smallest window, then full screen | Nothing clipped or overlapping; keys readable |
| 7 | AUDIO dropdown (PG-020) | Open AUDIO; switch a model and an option (STEPPED / 8-BIT / 8CH GRIT / LED); reopen a saved song | The options are in the list with ticks; restrictions greyed per model; the song's settings come back |
| 8 | **PB-002 (outstanding, macOS)** | Select a position in SEQUENCE, then in the ARRANGER, then a BLOCK, and press Delete each time | Only what is selected in that section goes (BLOCK asks first); no note anywhere else is deleted |
| 9 | Sound unchanged | Play an existing project | Sounds exactly as in Test Build 2 |

Not on it: MUTATOR (deferred), and the items accepted in Test Build 2 unless something above affects them.

## 20. Remaining limitations and risks

1. **Nothing has been seen natively or heard.** Every figure is from a shared 2-CPU Linux machine with headless renders.
2. PG-021's layout under the owner's fonts and display scaling is checked only by the Linux renders and the overlap tests.
3. Mapping "Track banks and BIG VIEW" onto PG-013 / PF-008 / PB-003 is engineering's reading.
4. The stage 1 count is mechanical (names, not proven writes), with a 20-site manual sample.
5. Round 14's end-guard table and round 13's 1e-5 check are not reproduced (their definitions are missing).
6. R16 part 2's properties (a)–(d) are not yet in the study tool.
7. NEW-030 (an instrument freed inside the lock) is open and only proposed.
8. The s16 work packages have not progressed.
9. `ENGINEERING_ISSUE_REGISTER.md` was not regenerated.
10. The ASIO patch is unexecuted, and its hash unrecorded.

## 21. Owner decisions outstanding

1. **Test Build 3's scope** (s19).
2. **NEW-029:** reset the limiter on a song load (replaceSong only), after the reviewer's view (s10).
3. **ASIO:** approve the patch and confirm the licence (s17).
4. **Listening, when Test Build 3 is in hand:**
   - PB-008: 2 or 3 ms (or 0.5), skipUnsounded, stopAtOnset;
   - the STOP release;
   - audition 3 or 5 ms;
   - the slicing sets.
5. **The end-guard rule:** quarter cap or < 4 G, 1 or 2 ms (s12 has the new data).
6. **PF-007:** v40, the format gate, SAVE MOD. **PF-023:** OctaMED volume and PAL.
7. **POLAR revision 2's final approval; a Developer ID.**

**Deferred, and not asked now** (review s23): MUTATOR M1 / M2, PAN in the retro headers, and MUTATOR's own owner tests.
