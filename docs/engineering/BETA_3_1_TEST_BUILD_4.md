# Twisted Tracker — Beta 3.1 owner-testing build 4 (Paula's Revenge)

11 December 2026. **An owner-testing build, not a release candidate.** The one consolidated Test Build 4 packaging run was
authorised at the Checkpoint 11-12 independent engineering review (docs/tasks/BETA_3_1_CP12_INDEPENDENT_REVIEW.md) on
successful final internal validation. **That run (48865063311) failed its native engine-test gate on both platforms and
packaged nothing** (section 4); the cause is corrected and validated on Linux (section 4.2). A replacement run needs the
owner's approval (section 7). Written by engineering (Claude): nothing here is independently verified, and nothing
an owner reported is resolved until the owner says so. **Test Builds 1, 2 and 3 stay available** (section 2).

## 1. Identification

| | |
|---|---|
| Version and label | **1.01.0-beta.3.1-test.4** (DIAGNOSTICS, the diagnostics report and About show it) |
| Source commit | **`2f7c620`** on `integration/beta-3.1-test-4` (a new branch, made for this run only) = the final validated candidate **`925b913`** on `b3.1/checkpoint-7` (code `6d32ff2`; `925b913` adds documents only) + the build label (`2f7c620`, CMakeLists.txt only). **No merge to main.** |
| Build | GitHub Actions run **[48865063311](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48865063311)** (workflow "Build", push to `integration/beta-3.1-test-4`, started 20:05 UTC 11 Dec 2026) — **both jobs failed at Engine tests; nothing was signed, packaged or uploaded; the native GUI checks did not run** |
| Sound | Production DSP unchanged except the approved NEW-034 correction (an ended note's table no longer restarts it). Every Player study is off in the app; heritage 152 / 152 unchanged; drum correction 3 ms; held DSP off |
| Song format | v40, gated (owner-approved): only a song that uses the TABLE BANK, `&xx` or a bypassed automation lane is written at v40; every other song is saved as before and opens in Test Builds 1-3 |
| Not in it | The ASIO pinning patch, the MUTATOR redesign, PF-013 (REVERB THROW), PF-007, unused experimental controls, any production limiter or study DSP |

## 2. Downloads

**None from this run.** No platform passed its gates: macOS and Windows both stopped at the engine tests, before signing,
packaging and the native GUI checks (section 4). Nothing is to be installed from run 48865063311.

**Fallbacks, unchanged and still available:** Test Build 3 (`1.01.0-beta.3.1-test.3`), run 48665048347 (macOS accepted;
Windows not for distribution, NEW-031), artifacts until 10 March 2027 (BETA_3_1_TEST_BUILD_3.md section 2); Test Build 2,
run 48530277931; Test Build 1, run 48410084649.

## 3. Final internal validation (Linux, before packaging; the review's list)

Run on the final candidate (`6d32ff2` code; `925b913`), this cloud VM (Ubuntu, 2 cores), Xvfb. Evidence:
`evidence/tb4_2026-12-11/final/`.

| Check | Result |
|---|---|
| Deterministic tests (ctest `-E "profile\.\|study\.\|lab\.calibrate"`) | **21 / 21 passed** (new: `app.tablepublish`) |
| Heritage reference renders (`heritage.baseline`) | **152 / 152 unchanged** |
| Existing songs and v40 compatibility (`files.robustness`, COMPAT-001..004) | passed: songs without the new data written at their old version (37-39) and open in earlier builds; v40 only with bank / `&` / bypass; `&` read as nothing below v40 |
| GUI regression (`ui2_test`, every skin incl. CHOPPAGE, RETRO, MUTATOR checks) | **1031 / 1031 PASSED** |
| ASan + UBSan (clang 18, `ui2_test`, errors stop the run) | **1031 / 1031 PASSED, no report**; planted control (`UI2_PLANT_END=access`): ASan SEGV at the planted line, exit 134 |
| TSan, NEW-032 (`prv_processor_test table-publish`, 1,500 reads against the rendering audio thread) | **no report, exit 0**; planted control (`PRV_PLANT_RACE=1`, the voices read directly): **data race reported** (Player.cpp `startTable` write vs the read), exit 66 |
| NEW-034 (`engine.all` `testTableAfterOff`) | passed: OFF then E90 / ROLL / HOP silent (0.0000); no OFF still retriggers (0.4575); two tracks, the other unchanged; bank table `&01` the same; a released note's table still steps; live key and preview let go silent |
| Experimental DSP | off: no study switch, default or heritage path changed; the study tests (`study.*`) not run in the deterministic set, as before |
| Other skins and CHOPPAGE | other skins: POLAR-only changes (IA-010..IA-014), ui2_test's other-skin checks pass; CHOPPAGE: no file changed since Test Build 3 (`git diff 411fc73 6d32ff2`: nothing under third_party/, no slicer or CHOPPAGE source) |
| Workflow failure reporting | option B (11 Dec): a FAILED or INCOMPLETE `ui2_test` turns the job red (section 4) |

## 4. Native results from this build

Measured by the build machines (GitHub's macOS arm64 and Windows Server 2025 runners), read from the job logs by filtered
search. Engine and profile output saved: `evidence/tb4_2026-12-11/native/{macos,windows}/` (engine-tests.txt,
lock-profile.txt).

| Check | macOS | Windows |
|---|---|---|
| Build of `2f7c620` (label `beta.3.1-test.4` in CMakeLists.txt) | built | built (the ASIO SDK step passed) |
| Engine tests (ctest `-L engine`, 14) | **13 / 14: `app.processor` stopped, "Bus error"** in COEXIST-RECOVERY (the autosave thread) | **13 / 14: `files.robustness` stopped at start, "SegFault"** |
| Heritage 152 (`heritage.baseline`), `engine.all`, journeys, NEW-030, table preview | passed | passed |
| Profile run (9, measurements) | 9 / 9 ran | 9 / 9 ran |
| Sign, package, DMG, app start | **skipped** (the failed step stops the job) | **skipped** |
| Native GUI checks (`ui2_test`, POLAR screenshots) | **did not run** | **did not run: NEW-031 not validated** |
| ASIO (Windows) | — | **off: "No ASIO SDK - this build has no ASIO"**: none of the three Steinberg downloads answered (the step skips a failed download silently); a Windows package from this run would have had no ASIO (not distributable) |

Neither failure is passed over: a stopped test is a failure, and the gate held. `app.tablepublish` (NEW-032) was not in the
native run: it had no `engine` label (corrected, section 4.2).

### 4.1 NEW-036 (new, H): the macOS autosave thread overflowed its stack

The TABLE BANK holds 255 tables inline in the song, so `sizeof (Song)` grew from about 198 KB to **265,400 bytes**. The
autosave writes on a `std::thread`, and checks its file by reading it back: `readsAsSong` held one Song and `readSong`
another, **530 KB on a thread macOS gives 512 KB**. Linux (8 MB) and Windows (1 MB) threads hide it, so the Linux
validation passed. **In the app, the first autosave on macOS would have crashed Test Build 4.** Reproduced on Linux with a
preload shim that gives new threads macOS's 512 KB: SIGSEGV in `readSongLimited` <- `readsAsSong` <- `writeAutosave` <-
the autosave worker, the same test and place as on macOS.

Windows' `files.robustness` is the test program itself: its `main` holds many Songs on Windows' 1 MB main stack (the
engine test program already links with a 16 MB stack for the same reason). Every other Windows engine test passed.

### 4.2 Correction (after the run; `95bb0d1` on `b3.1/checkpoint-7`)

- Every Song local in `Source/` (autosave read-back, song / instrument / module reading, setStateInformation, bounce,
  render, purge, chords) is now held on the heap (`std::make_unique`); behaviour unchanged. No thread's stack holds a Song.
- New test `app.stack512` (`prv_processor_test stack-512`): autosave with its read-back, loading the file, reading it and the
  instrument file round trip, with all 255 bank slots filled, on a `juce::Thread` given **512 KB**. Passes; **fails
  (SIGSEGV) on the code before the correction**; planted control `PRV_PLANT_STACK=1` (two Songs on that stack) crashes.
- `prv_file_test` links with an 8 MB stack on Windows (`/STACK`, as macOS and Linux give a main thread; the engine test has
  16 MB). Test program only; the app's own stack is unchanged.
- `app.tablepublish` and `app.stack512` labelled `engine;quick`, so the native engine run includes them.
- Validation of `95bb0d1` (Linux, this VM; evidence `final/`): deterministic ctest **22 / 22** (incl. `app.stack512`,
  `app.tablepublish`, heritage 152 / 152, COMPAT-001..004); the same **22 / 22 with every new thread given 512 KB** (preload
  shim, macOS's default); `ui2_test` **1031 / 1031**; ASan + UBSan `ui2_test` **1031 / 1031, no report**. (A run with 1 MB
  main stacks under GCC was stopped: GCC's test `main` frames are ~4 MB, so it says nothing about Windows; Windows' own
  run passed every engine test but the file test.)

## 5. What is in Test Build 4 (since Test Build 3)

- **TABLE page** (PG-023): TABLE key on POLAR's bottom row; INSTRUMENT TABLE and TABLE BANK views; ? help in the page
  (command text from the command registry); table meanings of E9Y / ECY / 9 / 1 / 2 in the cell help (NEW-035);
  negative NOTE entry fixed (NEW-033).
- **TABLE BANK and `&xx`** (PF-027): 255 named, categorised tables per song; `&xx` on a note plays bank table xx for that
  note only (`&` wins over `$`); IMPORT / EXPORT (.ttable / .ttbank); song format v40, gated.
- **Automation management** (PF-025): BYPASS / ENABLE / CLEAR per lane, cyan / grey stars, right-click on the lane and on
  mixer and effect controls, Cmd+Alt+A for the last-touched control; **recorded plug-in automation** (PF-026).
- **EQ and FX pages** (PG-022): INSTRUMENTS keys LOAD | EDIT | PARAMS | EQ | FX | LOOP | MORE; full-width EQ; FX with three
  slot tabs, rotary knobs for built-in effects, MACROs, SIGNAL PATH; a plug-in's editor inside the page with DETACH /
  ATTACH.
- **Feature Update 5** (PG-024): illuminated POLAR keys and modular section borders throughout POLAR.
- **Keyboard focus** (PB-010).
- **Corrections after the review:** NEW-034 (an ended note's table no longer restarts it), NEW-032 (the TABLE page's
  playing-row light reads published values, no data race).

## 6. Test Build 4 owner checklist (one checklist, for the replacement build; nothing to test from run 48865063311)

What's new since Test Build 3: section 5. Test on the Mac with POLAR. Previously accepted Test Build 3 items are not
repeated unless a change touches them (incremental owner testing). Each row: what to do, then what you should see.

**TABLE page and TABLE BANK**
1. Click TABLE on the bottom row. Expected: the TABLE page opens on INSTRUMENT TABLE, showing the instrument's table as before; nothing in the song changes.
2. Switch to TABLE BANK: ADD, type a few rows, RENAME, CATEGORY, CLONE, DELETE (it asks first), then UNDO / REDO each. Expected: each step undoes and redoes; slot numbers never move.
3. In the pattern, type `&01` on a note (Shift+7 gives `&`); or right-click an FX cell > & TABLE BANK and pick by name. Expected: that note alone plays bank table 01; the next note doesn't; the instrument's own TABLE ON is unchanged.
4. Put `&01` and `$05` on one note; then `&00`, then `&` with an empty slot. Expected: `&` wins over `$`; `&00` or an empty slot plays as if there were no `&`.
5. Save, close, reopen. Expected: the bank and the `&` notes are kept. Open that song in Test Build 3: refused ("saved by a newer version"). A song without bank / `&` / bypassed lanes opens in Test Build 3 as before.
6. EXPORT a table and the bank; IMPORT them into another song (ADD and REPLACE). Expected: tables arrive with names and categories; numbers kept where free.
7. HOLD TO PLAY on TABLE BANK. Expected: the instrument shown plays the bank table; letting go stops it.
8. Press ? on the TABLE page: scroll, then Esc or CLOSE HELP. Expected: the help opens, reads at full size, scrolls, closes; its command list matches the right-click list.
9. In a table's NOTE column type -12 over a cell holding +05. Expected: -12 (NEW-033).
10. Hover or type E9 / EC / 9 / 1 / 2 in a table row; type an E command a table doesn't use (e.g. E5). Expected: the help on the right and the status line give the table meaning; E5 says NOT USED IN A TABLE (NEW-035).
11. A sample with its TABLE on and an E90 (or R) row, OFF in the pattern before that row. Expected: silent after the OFF (Test Build 3 played it again); without the OFF the row still retriggers; a synth note's release still changes with the table (NEW-034).
12. Play a song with the TABLE page open. Expected: the playing-row light follows the table as before (NEW-032).

**Automation**
13. Draw an envelope; right-click the lane name > BYPASS, then ENABLE, CLEAR, UNDO. Expected: BYPASS greys the star and the lane is not heard; ENABLE turns it cyan and heard again; CLEAR empties it; UNDO brings it back.
14. Right-click a mixer send, a fader and an effect parameter that have envelopes. Expected: EDIT / BYPASS / CLEAR there too.
15. Save and reopen a song with a bypassed lane. Expected: still bypassed (that song is saved at v40).
16. Open a plug-in's own window, move one of its knobs, press Cmd+Alt+A. Expected: the AUTOMATION list picks that parameter; the menu offers it (the fallback, since the plug-in owns its right-click).
17. REC AUTO + EDIT, play, move a plug-in knob (in the page and in a DETACHed window). Expected: points appear in that block's envelope; one UNDO removes the whole pass; playback then follows the points.

**EQ and FX pages, plug-in editor**
18. INSTRUMENTS keys: LOAD | EDIT | PARAMS | EQ | FX | LOOP | MORE. Expected: EQ opens a full-width EQ; FX opens three slot tabs, the first holding an effect selected.
19. A built-in effect on the FX page. Expected: rotary knobs with the same sound and ranges as before; MACROs along the bottom; SIGNAL PATH folds open and shut.
20. An AU (and a VST3, if you have one) in an FX slot. Expected: its editor appears inside the page at the right size, sharp on the Retina screen.
21. DETACH, resize that window, ATTACH; then DETACH and close the page, change instrument, remove the plug-in while detached, reopen the song. Expected: the editor moves between page and window with its settings kept; no crash, freeze or empty window at any step.
22. Keyboard (PB-010): click in the AUTOMATION list, use the arrows. Expected: the list moves; nothing leaks to the SEQUENCE list.

**POLAR look (Feature Update 5)**
23. Look across POLAR: selected keys and rows, hover, press, disabled, REC, DETACH, section borders, EQ / FX keys on their pages. Expected: selected glows cyan, hover is lighter, pressed darker, disabled flat; REC stays red; DETACH is an outline; each section has a quiet border; nothing else lit; every key where it was. Other skins look as before.
24. Use the app at full screen for a while (scroll the pattern, switch pages, play). Expected: as smooth as Test Build 3.

**Reliability (NEW-036)**
25. Edit a song for several minutes so autosave runs (with bank tables in it). Expected: no crash; after a forced quit the recovery offer appears with the song.

Windows: only if the replacement run passes every Windows gate (engine tests, `ui2_test` summary for NEW-031, ASIO on);
otherwise no Windows testing for Test Build 4.

## 7. Outstanding limitations and the next step

- **No Test Build 4 package exists yet.** Run 48865063311 stopped at the engine tests on both platforms (section 4). The
  correction (`95bb0d1`) is validated on Linux only; it is natively unproven until a run passes.
- **A replacement packaging run needs the owner's approval** (the authorisation covered one run; a further run is a repeat
  build under the standing rules). Proposed: the same scope plus the NEW-036 correction, label unchanged
  (`1.01.0-beta.3.1-test.4`), pushed to `integration/beta-3.1-test-4` (no run there now), one run.
- **Native validation not yet done** for everything the review lists (POLAR glow and borders at Retina / HiDPI, native GUI
  performance, TABLE BANK and help natively, NEW-031): the native GUI step did not run.
- **No automated native test embeds a real AU / VST3 editor.** DETACH / ATTACH, editor resizing and lifetime, plug-in
  automation recording and the Cmd+Alt+A fallback are checked by ui2_test's layout checks and by the owner (rows 16-21);
  the macOS runner's Apple AUs could carry such a test in a later build (not added: it would change the approved scope).
- **Windows:** ASIO depends on Steinberg's download servers at build time (none answered this run; the pinning patch is
  still unapproved); NEW-031 stays open until a Windows `ui2_test` prints its summary. Windows is not distributed unless
  every Windows gate passes.
- Engineering has not downloaded or opened any artifact (the environment refuses downloads).
