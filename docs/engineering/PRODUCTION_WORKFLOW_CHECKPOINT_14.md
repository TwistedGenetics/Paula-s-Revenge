# Production Workflow Programme - Checkpoint 14 (22 Dec 2026)

Branch `pw/programme` (code f8e1f4e, 45c5c4b; docs after). Instructions: the CP13 independent review
(docs/tasks/PW_CP13_INDEPENDENT_REVIEW.md, recorded word for word, 193ef67) and the owner's authorisation of more Mac builds (22 Dec,
GOVERNANCE.md). Claude implements; this checkpoint is for independent review - nothing here is accepted by its author.

## Summary

| Area | State |
|---|---|
| CP13 Mac validation build | attempt 1 (run 50927776563) **failed to compile** - Apple clang refused an `int` narrowed into a `uint8_t` in my CP13 test code; attempt 2, owner-authorised (run 50937740186) **passed every mandatory gate** - s1 |
| Priority 1 - bounce modes A / B / C | **engine side implemented and tested on Linux**; AS RECORDED instruments so a bounce plays back as the original; stems named against doubling; **POLAR proof of concept for review** before the GUI integration - s2 |
| Priority 2 - NEW-062 Option B | **implemented and tested on Linux**: timing stored in the song, legacy kept bit-identical, opt-in from right-click SONG (asked, undoable) - s3 |
| Priority 3 | **not started** in this checkpoint (priorities 1 and 2 and the native build took it) - s6 |
| New findings | NEW-063 (bounce lanes held flat; corrected), NEW-064 (native profile: more missed deadlines at 96 / 192 kHz than Mac R3; observed) |
| Linux regression | ctest **41 / 41**, ui2_test **1808 / 1808**, prv_engine_test ALL PASSED, prv_file_test ALL PASSED, heritage **152 / 152, 0 changed** |

## 1. The CP13 Mac validation build

Budget: the repository is public and the job runs on GitHub's standard `macos-15` runner, which GitHub's documentation lists as free for
public repositories; the billing pages can't be read from this session, so the cost is **expected $0, not confirmed from the account**.

**Attempt 1 - run 50927776563** (`integration/pw-cp13-mac`, df693e5, 21 Dec 23:42): the macOS job failed in **Build** after 9 min 11 s:
`Tests/FileTest.cpp:1843: error: non-constant-expression cannot be narrowed from type 'int' to 'uint8_t'` (COMPAT-018's test song,
written in CP13). gcc only warns, so Linux never showed it. Nothing ran natively; no DMG. Reported at once; no retry without approval.

Before asking for a second build: a local `clang++ -fsyntax-only -Werror=c++11-narrowing` pass over all **186** project translation units
(both build trees' compile commands) found one more, `tools/gui_audit/ui2_test.cpp:7312` (item 9's test). Both fixed (casts, test code
only). The same check now runs over every changed file before a commit.

**Attempt 2 - run 50937740186** (`integration/pw-cp13-mac-2`, **a0aeada** = the reviewed CP13 baseline 193ef67 + the label df693e5 + the
two test-only fixes; nothing else), owner-authorised 22 Dec 00:41, macOS job 00:43:14 - 01:32:58 = **49 min 44 s** (the estimate was
35 - 45). Windows skipped (`[mac only]`); no packaging retry.

| Delivery | |
|---|---|
| Version | `1.01.0-beta.3.1-pw.1` (build label `beta.3.1-pw.1`) |
| Source commit | a0aeada (code baseline 75f7b70 + 8dc6539, CP13) |
| DMG | artifact **TwistedTracker-macOS-DMG**: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/50937740186/artifacts/17498581691 (58.9 MB; the zip: .../artifacts/17498646542) |
| SHA-256 (from the run's log) | `TwistedTracker-macOS.dmg` **b9569edc5935a02fc4ad83b913d2e0b29d137312c79c7ad3ad50bbfb51ffbb43**; `TwistedTracker-macOS.zip` 423140d1199326c30377d26b7331064469405a73d717e7bb69a1e0bf3fc933f5 |
| Signing | ad-hoc (no Developer ID secrets in the repository) - as Mac R3: Control-click > Open the first time |
| Fallback | Mac R3, run 49445325025: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/49445325025/artifacts/16836737475 |

The artifacts were **not downloaded or opened** here (the session's proxy refuses artifact downloads); the checksums are the ones the
run's own `shasum -a 256` step printed.

**Native results (macOS 15, GitHub-hosted):**

| Mandatory (gates) | Result |
|---|---|
| Engine-labelled suites (`ctest -L engine`) | **19 / 19 passed**: files.robustness, app.processor, app.pb002, app.pb004, app.new022, app.new030, app.new030lifetime, app.tablepreview, app.stack512, app.tablepublish, app.tb6browse, app.mf007taps, app.mftelemetry, study.pb008sr, instruments.integration, beta.journeys (66 s), drums.rehit, heritage.baseline, engine.all (267 s) |
| CP1-13 engine regressions and testLatencyOverLimit | inside engine.all (passed); testLatencyOverLimit has run in engine.all since 8dc6539 - its printed lines are in the engine-tests-macos artifact's report, which this session can't download |
| Project compatibility and file robustness | files.robustness = prv_file_test (every COMPAT check up to COMPAT-018, damaged / cut-off files, the backup and save failure paths) - passed |
| Native GUI (ui2_test, incl. the real VST3 test plug-ins and the Apple AU checks, TB7) | **1818 / 1818 PASSED**, exit 0 (the summary printed - not inferred) |
| App bundle present and executable; DMG and zip made | yes |

| Diagnostic (not gates) | Result |
|---|---|
| Profiling suites (`ctest -L profile`, `|| true`) | 13 / 13 completed. Saved: evidence/pw_2026-12-22/mac_cp13_run50937740186_profile.txt. **NEW-064**: profile.matrix shows missed deadlines in 36 of 128 rows, all at 96 kHz (95) or 192 kHz (1,231), none at 44.1 / 48 kHz; Mac R3 showed 11 (192 kHz / 32 samples only). Mean block times about 12 - 14 % higher at 48 kHz / 128. A shared runner - not yet separated from runner variance; owner checklist step 12 (CPU at 96 kHz) matters more now |
| lab.smoke / lab.calibrate / lab.gate | **NOT RUN** (deferred to final release validation, as the review directed) |
| Native device latency, CoreAudio with a real interface | **NOT RUN** (no audio device on the runner) - owner checklist steps 1, 2, 23 |

**Owner testing checklist:** docs/engineering/PW_NATIVE_VALIDATION_CHECKLIST.md, "Owner checklist" (23 steps, each with its expected
result; What's New = Checkpoints 1-13). Note: this build is the CP13 code - none of Checkpoint 14 (bounce modes, NEW-062, stem names) is in it.

**Known limitations of this build:** ad-hoc signed; Windows not built; lab suites deferred; device latency, plug-in latency switching,
CPU / memory over time and real projects are the owner's checklist (not automated); NEW-064 unexplained; everything since CP13 not included.

## 2. Priority 1 - bounce and resampling (PW08, item 8, PF-032)

Definition document: **docs/engineering/BOUNCE_MODES.md** (modes, scope, processing boundaries, timing, tails, latency, automation,
C's scope check, options, stems, validation). Requirement by requirement:

| Requirement (brief s12, CP13 review s6) | State |
|---|---|
| A: render the instrument's performance with its processing printed; new instrument; nothing else changed; nothing copied | **done (engine)**: `onlyInstrument` + `instrumentFx`, `instrumentFromBounce` |
| B: raw render; copy compatible EQ / FX / plug-in states; original and notes preserved | **done (engine)**: `instrumentEq = false`, `copyInstrumentProcessing` (EQ, UTILITY, inserts with new ids, MACROs) |
| B: a hosted synth rendered, never left as a second active source | by design (s1 of BOUNCE_MODES.md); **not yet tested with a hosted synth** |
| C: raw render, processing kept, replaced in its slot where safe, notes -> one note, others untouched | **done (engine)**: `oneNotePlace`, `replaceScopeWithOneNote` (other instruments' notes and commands kept; notes after the scope keep their instrument) |
| C: detect use outside the scope; clone-and-remap or explicit confirmation | **done (engine)**: `instrumentOutsideScope` (blocks, this block, LAYER, PHRASES, tables, positions; note-started modulators); clone-and-remap = `replaceScopeWithOneNote` into a new slot |
| Instrument EQ / FX / plug-in state handling | done for EQ / UTILITY / inserts / MACROs; modulators and automation reported per mode (`instrumentProcessingMoves`) |
| Non-destructive bounce | A / B never change notes or the source (D4) |
| Track and group selection | tracks: the range; groups: `group` (after its effects and fader) |
| Normalisation | done: OFF or a peak level (`normaliseDb`), gain reported |
| Output format | session rate, stereo (mono when both sides match); the bounce's sample is 16-bit (as today's BOUNCE). Multi-lane file export of a range: **not yet** |
| PDC-aware rendering; tails preserved | unchanged from CP13 (bouncelive: 0 difference, tails in); NEW-063 corrected the lanes at the range's end |
| Clearly identified stems (no duplication in a DAW) | **done**: "- IN GROUP n" in the names of what is inside a group's file; `00 STEMS GUIDE.txt` (tested by summing its list against the master) |
| Progress and cancellation; rendering away from the playback callback | **done (engine)**: progress per 1024 samples, CANCEL makes nothing; its own Player on a copy |
| Atomic, undoable replacement | the engine operations are single calls on a song copy; the undo step is part of the GUI integration (**not yet**) |
| POLAR proof of concept before the final GUI | **done**: docs/design/production-workflow/PW08_bouncing/poc/ (6 states x 2 sizes, engine-fed; questions for the review in its README) |
| Validation: deterministic projects, mixed-instrument tracks, hosted instruments, high-latency effects, save / reopen | deterministic + mixed tracks + clean and heritage models: **done**; IREC save / reopen: **done** (COMPAT-019); hosted instruments and high-latency effects in the A / B / C comparisons: **not yet** |

**Why AS RECORDED was needed (found while testing, not assumed):** played back as an ordinary sample, a bounce got the track's Amiga side,
the 0.7 stereo law and the machine's voice model a second time (0.27 from the original, and 1.2e-2 under 8CH GRIT). An instrument made by
the modes now plays straight - full level, centred, no voice model, no GRIT, C-3 at exactly its own rate. Results (whole song against the
original): A 4.2e-5, B 1.3e-4, C 1.3e-4 (clean); A 3.6e-5, B / C 3.0e-5 (A500, 8-bit, 8CH GRIT). It is new song data: the REQUIRED v43
chunk IREC, only when such an instrument exists (COMPAT-019: read back, played the same, older reader refuses, damaged 6 / 6 refused).
Nothing changes for any other instrument (heritage 152 / 152; routinglegacy and modext legacy traces unchanged).
**This is a song-format addition for review** (the CP2 review asks for significant format changes to be reviewed before production
integration).

## 3. Priority 2 - NEW-062 Option B (automation lane timing)

| Requirement (CP13 review s2) | State |
|---|---|
| Store the timing in the project | `Song::automationLegacy`; REQUIRED v43 chunk **ATIM** written only by a corrected song with lanes; read without it: legacy when the song has lanes (a song from before), corrected when it has none |
| Name legacy and corrected modes | right-click SONG: "AUTOMATION LANES: LEGACY TIMING - A TICK EARLY, AS THIS SONG WAS SAVED" / "CORRECTED TIMING - AT THE TICK YOU HEAR"; DIAGNOSTIC: AUTOMATION LANE TIMING |
| Never change existing projects silently | a song from before opens legacy; render hash **e53431477af8893b** = the code before the change (judged on Linux x86-64 GCC only, NEW-052) |
| Undoable opt-in | asked first; one undo step ("AUTOMATION TIMING: CORRECTED"), undone and redone; back to legacy the same way (ui2 NEW-062) |
| Document compatibility | a corrected song with lanes is v43 and needs this version or later (an older reader refuses it rather than play the lanes a tick early); legacy songs save as before (COMPAT-020: same bytes, v37) - README, MIXER_TRANSITIONS.md |
| Test across ticks, rows, pattern boundaries, tempo changes, transport jumps, offline rendering | PRV_ONLY=autotiming: 9,000 chunks of 32 samples through speeds 6 and 3, a break, 5 block changes, a tempo change and the jump back to the first position - corrected **4.7e-7 lines** from the heard position, legacy up to a tick (0.333 lines at speed 3); a bounce = live in both modes (0), the modes differ offline (0.388) |
| Legacy projects keep their playback | hash above; COMPAT-020 renders identical after save / read in each mode |

Effect elsewhere: the NEW-061 tolerance check with a lane moving a link's AMOUNT drops from 0.0012 to 0.0006 for new songs. Tests that
stand for songs from before (the file test's golden song) are marked legacy, as reading their file would; the GUI notes check clears the
lane an earlier check left in its song, so it still checks the notes' own version.

## 4. Findings

- **NEW-063** (L, corrected): a bounce held a lane flat after its last point inside the range when the lane went on past it (0.39 against
  live); now followed to the range's end (0).
- **NEW-064** (M, observed): s1's profile; to repeat on the next native build and on the owner's Mac before any conclusion.
- Apple clang narrowing errors in test code (not registered as an issue: build failure caught by the native build; the local clang pass
  is now part of the routine before commits).

## 5. Regression evidence (Linux, docs/engineering/evidence/pw_2026-12-22/)

| Suite | Result | File |
|---|---|---|
| CTest (run in four idle parts: 1-20, 21-34, 35, 36-41) | 41 / 41 | ctest_linux_full_cp14.txt |
| ui2_test, full | 1808 / 1808 (first run: 4 failures - the notes-version check met a lane left by the purge check in a corrected song; isolated, rerun) | ui2_test_linux_full_cp14.txt, ..._first_run_4_failed.txt |
| ui2_test productionWorkflow | 117 / 117 | (in the full run) |
| prv_engine_test (all) | ALL PASSED | - |
| bounce modes / automation timing | 0 failed | bouncemodes_cp14.txt, autotiming_cp14.txt |
| prv_file_test (COMPAT-019, COMPAT-020, PW08 stems) | ALL PASSED | prv_file_test_cp14.txt |
| heritage | 152 / 152, 0 changed | (ctest heritage.baseline) |
| clang syntax (narrowing as an error) | 186 / 186 translation units clean at the baseline; changed files clean | - |
| Native (CP13 code) | engine 19 / 19, GUI 1818 / 1818, profile diagnostic | mac_cp13_run50937740186_engine.txt / _profile.txt |

Screenshots: PW08_bouncing/poc/ (12 POC images); PW01_audio_timing/poc/new062/ (3 after images; before: the CP13 DIAGNOSTIC image).

## 6. Remaining work (in dependency order) and risks

1. The POC's review, then the bounce GUI (from BOUNCE THE HIGHLIGHTED NOTES; undo step; plug-in instrument release in C), hosted
   instruments and high-latency effects in the A / B / C tests, multi-lane export of a range.
2. Priority 3, not started: EQ A/B + named presets; instrument MONO / POLY; note-triggered FX envelopes; instrument volume after EQ and FX;
   instrument-based solo; non-destructive note muting; triplet editing and per-track grids; fill operations; section jumping and pattern
   switching; multi-position clone in place; instrument-column editing; keyboard shortcuts and focus; REPLACE INSTRUMENT - KEEP SETTINGS;
   Twisted Drum Lab; BUGS & REQUESTS; configurable storage locations; COLLECT ALL & SAVE; cloud project folders and independently editable
   song notes; every remaining PDF requirement (all 57 positions kept, 19 blank).
3. Risks: two new REQUIRED chunks (IREC, ATIM) - a corrected song with lanes no longer opens in Mac R3 or the CP13 build (by design of
   Option B); NEW-064 unexplained; SAVE INSTRUMENT files don't carry AS RECORDED yet (an exported bounce instrument would replay with the
   sides / voice model) - to do with the GUI integration.

## 7. Decisions needed

- **Review (ChatGPT):** the AS RECORDED instrument and its chunk IREC (s2); the POC's three questions (PW08_bouncing/poc/README.md).
- **Owner:** testing of the CP13 Mac build with the checklist (step 12 with NEW-064 in mind). Nothing else needs a decision now.
