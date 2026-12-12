# Twisted Tracker — Beta 3.1 owner-testing build 5, replacement run (Paula's Revenge)

12 December 2026. **An owner-testing build, not a release candidate.** The Test Build 5 review (TASK.md, "TASK UPDATE",
12 Dec 19:30) chose option B: correct NEW-040, NEW-041, NEW-042 and NEW-031, validate them, then make **one** consolidated
replacement packaging run. The first run (48991934233, BETA_3_1_TEST_BUILD_5.md) is **not** distributed as an accepted build.
Written by engineering (Claude): nothing here is independently verified, and nothing an owner reported is resolved until the
owner says so. **Test Builds 1-4 and the first Test Build 5 run's artifacts are kept** (section 6).

**Replacement run 49026099317: macOS passed every mandatory gate** - engine 16 / 16, profile 9 / 9, DMG built and verified
(VALID), **native GUI ui2_test 1117 / 1117 PASSED, exit 0** (TB5-TB9, real Apple AU and VST3 editors included). **The Mac DMG
is the Test Build 5 owner-testing build** (section 6). **Windows: engine 16 / 16 and, for the first time since NEW-031 was
found, ui2_test ran to its end (no stack overflow) - 1103 / 1107: 4 Windows-only failures (NEW-043, new) and ASIO off, so
Windows is withheld** (section 3).

## 1. The corrections (source `1093d1d` on `b3.1/checkpoint-7`)

### NEW-040 / NEW-041: one rule for a plug-in editor that doesn't fit (effects and instruments; AU, AUv3, VST3)

`Source/ui/PluginEditorArea.{h,cpp}`, the two pages' wiring (`MixerPage.cpp`, `SynthPage.cpp`: `canExpand`, `expandPage`).

Whenever a plug-in's editor is to be in its page (loaded, replaced, loaded in the background, the page entered, ATTACH, the
editor's own size arriving or changing late), the same three steps, in this order:

1. **In the page if it fits** (at its own size; a resizable one made smaller in proportion by the plug-in itself).
2. **Else the page's expanded view, by itself** (the same as pressing EXPAND: EXPAND lights; EXPAND again gives the page
   exactly as it was). If it still doesn't fit there, the page is put back exactly as it was.
3. **Else its own window, visible**, in front of the app's; the page says why (`IN ITS OWN WINDOW: ITS EDITOR IS BIGGER THAN
   THIS PAGE`) and the key reads ATTACH.

- **ATTACH** decides from the editor as it is in its window (the owner may have resized it there) before closing anything:
  it comes into the page (expanded if that is what it needs), or, too big even expanded, **its window stays** and the page
  says why. An editor is never left out of reach.
- **The page made smaller** (EXPAND turned off by the owner, the app's window made smaller) with an editor that no longer
  fits: its own window (the page is not expanded again against the owner's choice).
- **A late size** (an AU view arriving, a plug-in resizing itself): the same rule, decided just after the size change (never
  from inside a layout); the editor is unseen for that moment rather than shown cropped.
- **Only a window the owner closed by hand** is not opened again unasked: the page says the editor is bigger than the page
  and DETACH opens it (as before).
- Never: the plug-in made again, reset or changed (only its editor comes and goes); an editor stretched, cropped or scaled
  from outside.
- **NEW-040's cause is gone with this**: there is no "just loaded" bookkeeping any more (the instrument page had no editor
  place before its first plug-in, so a just-loaded instrument was never recognised as such).

### NEW-042: the TABLE BANK COPY / PASTE check (an asynchronous test-timing cause)

- **Evidence.** The native FAIL line is this check's complete record (the check prints no values); the `native-gui-macos`
  artifact's `ui2_test.txt` adds only the PASS lines around it. **It was not retrieved**: this environment refuses artifact
  downloads (the owner can download it from run 48991934233).
- **Cause (by reading JUCE 8.0.4's source, `juce_MessageManager_mac.mm`):** the check pressed COPY and PASTE with
  `Button::triggerClick`, which JUCE delivers later as a message, and waited `pump (1)`. On macOS
  `runDispatchLoopUntil (1)` stops as soon as its millisecond clock ticks over, possibly before running anything, so the
  PASTE could be checked before it happened. The application code is unchanged since Test Build 4 (`TablePage` and the
  engine: `git diff 95bb0d1 1931edb`), and the same check passed at the other sizes in the same run and at every size in Test
  Build 4. **Classified: asynchronous test timing, not an application defect.**
- **Correction (test only):** `settle()`: a marker message posted after the click runs after it (JUCE's queue keeps order),
  and the test waits for exactly that: a deterministic completion condition, no fixed delay (a 10 s limit only turns a lost
  message into a failure instead of a hang). The assertion is unchanged and now also requires that both clicks were handled.
- Not changed: 14 other `triggerClick` sites wait 3-20 ms for their own reasons (playback, timers); listed for review.

### NEW-031: the Windows stack overflow (measured; corrected without any stack-size change)

Measured with GCC `-fstack-usage` (the Release flags, `-O3`, without LTO), every function of `ui2_test.cpp` and of all 108 app
sources (evidence `evidence/tb5_2026-12-12_replacement/stack_usage/`):

| Function | Before | After |
|---|---|---|
| `Ui2Test::audioDropdown` (the section where Windows stopped) | **1 398 288 bytes** (a whole `PaulaProcessor other` on the stack, ~1.1 MB, and a Song) | 1 KB-class (not in the top 8) |
| `Ui2Test::instrumentBackgroundLoad` / `instrumentsAndPurge` / `automationManagement` / `editorPresentation`, `Rig::Rig` | 265-267 KB each (a Song: `song()`, copies) | ≤ 2.2 KB |
| `Ui2Test::tableBank` | 136 KB (two TABLE BANK copies) | 1.8 KB |
| app: `std::swap<prv::Song>` in `PaulaProcessor::replaceSong` / `exchangeSong` | **265 KB** (the app's largest) | gone (`SongSwapSpace`) |

- **The Windows failure explained:** audioDropdown's frame (1.4 MB) is larger than Windows' 1 MB main-thread stack, so the
  stack probe at the function's entry fails: the native run printed no line of section T, exactly as observed. **The cause was
  the test program's own frames, not the app's.** Corrected in the test: those objects live on the heap (as the app's own
  Songs have since Test Build 4, NEW-036).
- **The app (production):** its largest frame was `std::swap` of two Songs in the song-replace path (265 KB). Corrected:
  `SongSwapSpace` takes the temporary's space on the heap before the audio lock; under the lock, exactly `std::swap`'s three
  moves, with no allocation and no free (the moved-from temporary's destructor frees nothing); the space is released after
  the lock. Lock hold unchanged in kind (section 3, the profile run).
- **After:** the app's largest frames are ~97 KB (MixerSettings temporaries: `Song::reset`, `MixerSettings::setUpDub`, two
  `MixerPage` menu lambdas, `PatternEditor::ensureDubEcho`, History's mixer swap), then `applyInstrumentPurge` 77 KB and
  `megaFilterResponse` 73 KB; everything else under 25 KB. These are left as they are (listed for review), each under a tenth
  of Windows' main-thread stack.
- **No stack size was changed** (neither the app's nor ui2_test's). Production safety rests on this measurement (GCC, Linux);
  MSVC's frames are not measured here: the replacement run's Windows ui2_test is the native check.
- **Windows stays withheld** until every Windows gate passes, ASIO included (ASIO: the Steinberg SDK downloads still fail in the
  workflow; not addressed here).

## 2. Validation before packaging (Linux, this cloud VM; not native validation)

Evidence `evidence/tb5_2026-12-12_replacement/`.

- **ctest, the deterministic set (`-E "profile\.|study\.|lab\.calibrate"`): 22 / 22** (`ctest_linux.txt`); heritage.baseline
  passed: the 152 reference renders unchanged; files.robustness, app.* (stack512, table publish ...), beta.journeys included.
- **ui2_test, the whole run (Release): 1107 / 1107**, twice (before and after the NEW-031 stack changes; `ui2_test_linux_full.txt`
  is the second) = Checkpoint 14's 1102 - 2 replaced + 7 new: TB9 FX and instrument "the expanded view by itself" (the
  instrument one loads into a sample instrument: NEW-040's native case), EXPAND off "in its own window", ATTACH "back by the
  expanded view" (FX and instrument), TB6 "ATTACH, too big even expanded: its window stays". Replaced (old behaviour): "FX: a
  760 x 400 editor doesn't fit the normal page ... EXPAND off" and "the page says so again (no window opened unasked)". TB7's
  two load checks renamed (they now also require the editor inside the area, untransformed). None weakened; TB7 on Linux: the
  VST3 test plug-ins; 3 NOT RUN (app switching, another display, full screen: the Mac / the owner), none counted.
- **ASan + UBSan: 1107 / 1107, no sanitizer report** (`sanitizers/`); planted control `UI2_PLANT_EDITOR_UAF=1`: ASan's
  heap-use-after-free (freed in `PluginEditorArea::releaseEditor` on the DETACH path), exit 1.
- **Lock profile** (`lockprofile_song_swap_before_after.txt`): replaceSong, the whole call, p50 5.4 / 5.0 ms before and 4.3 /
  7.8 ms after (max 9.5-12.0 and 9.6-10.3), audio wait 0 in every round: no change beyond this VM's noise.
- **Stack usage** (`stack_usage/`): section 1, NEW-031.
- Screenshots (Linux, after): `shots/tb9_fx_expanded_polar.png` and `shots/tb9_instrument_expanded_polar.png` (the expanded
  view chosen by the page itself, EXPAND lit), `shots/tb6_fx_too_big_polar.png` (ATTACH on a 1300 x 900 editor: ATTACH still
  on the key, "IN ITS OWN WINDOW: ITS EDITOR IS BIGGER THAN THIS PAGE"). Before: Checkpoint 14's
  `evidence/tb5_2026-12-12/shots/tb9_*` (the same views reached by pressing EXPAND).

## 3. The replacement run

| | |
|---|---|
| Version and label | **1.01.0-beta.3.1-test.5** |
| Source | **`1695a8a`** on `integration/beta-3.1-test-5r` (a new branch made for this run) = `1093d1d` (the corrections, on `b3.1/checkpoint-7`) + the build label (CMakeLists.txt only). **No merge to main** |
| Build | GitHub Actions run **[49026099317](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/49026099317)** (push, 12 Dec 21:04 UTC); before it, `gh run list`: nothing queued or running; one run started. (The Mac's checkout failed once on a network error and GitHub's checkout retried it: the same commit) |
| Sound | Production DSP unchanged; every study off; heritage 152 / 152 (natively: `heritage.baseline` passed); no experimental DSP |
| Song format | Unchanged since Test Build 4 (v40 gated; other songs open in Test Builds 1-4) |

Evidence `evidence/tb5_2026-12-12_replacement/native/` (engine tests, the full profile output, the GUI step's output, gates,
the nine macOS screenshots from the log).

| Check | macOS | Windows |
|---|---|---|
| Engine tests (ctest `-L engine`, 16) | **16 / 16 passed** (heritage.baseline, files.robustness, app.*, beta.journeys, engine.all ...) | **16 / 16 passed** (files.robustness 50.9 s) |
| Profile run (9) | 9 / 9 ran (saved) | 9 / 9 ran (saved) |
| Sign; app check; package; DMG `hdiutil verify` | ad-hoc; passed; done; **VALID** | Sign and Package passed (not distributed) |
| Native GUI (`ui2_test`, incl. TB5-TB9; TB7 with Apple's AUDelay / DLSMusicDevice and the VST3 test plug-ins) | **PASSED: 1117 / 1117, summary printed, exit 0** | **FAILED: 1103 / 1107, summary printed, exit 1** - it ran to its end for the first time since NEW-031 was found: **no stack overflow**. 4 failures: NEW-043 (below) |
| ASIO | - | **off** (no Steinberg SDK download succeeded) |

- **The four Test Build 5 failures, natively:** NEW-040 / NEW-041's TB7 checks (AUDelay and DLSMusicDevice: loaded, DETACH,
  ATTACH) and NEW-042's TABLE BANK check at 2560 x 1440 all passed in this run. Which path each Apple AU took (in the page,
  the expanded view, or its own window) is in the `native-gui-macos` artifact's `ui2_test.txt` and TB7 captures (the log
  carries only failures and the summary); engineering has not downloaded the artifact.
- **Windows, NEW-043 (new; the first Windows run to reach these checks):** `NEW-037: a plug-in loaded on the FX page - its
  editor in the page at once, no leaving and coming back`; `NEW-037: (the owner's way round it: leave the page and come back -
  the editor is there)`; `NEW-038: DETACH - the editor in a window of its own, on the screen`; `VST3 PRV Test FX: ATTACH - the
  app's window has the keyboard again`. The same checks pass on the Mac and on Linux. **Cause not established** (the detail is
  in the `native-gui-windows` artifact, not downloaded). Noted, not concluded: those TB5 checks wait only 3-5 ms where
  Windows' millisecond clock is coarse (NEW-042's class); the keyboard check may meet Windows' foreground rules. Not
  corrected here (no change without evidence; no further build without approval).
- **Distribution gates: macOS passes. Windows fails (NEW-043; ASIO off): withheld, nothing distributed for Windows.**

## 4. Screenshots

- **The Mac, this run** (actual app, from the native GUI step's log; POLAR):
  `native/macos/screenshots/` - normal and BIG VIEW (1440 x 940, 1280 x 800), VIEW 1, MASTER 140, the menu, the AUDIO list,
  the EQ and FX pages. They show the app as built, not the plug-in editors: the TB7 captures of the real AU / VST3 editors
  (embedded, expanded, detached) are in the `native-gui-macos` artifact only.
- **The corrected behaviour (Linux, test plug-ins drawn by the app):** `shots/tb9_fx_expanded_polar.png`,
  `shots/tb9_instrument_expanded_polar.png` (the page expanded by itself, EXPAND lit), `shots/tb6_fx_too_big_polar.png`
  (ATTACH on an editor too big even expanded: still ATTACH, "IN ITS OWN WINDOW: ITS EDITOR IS BIGGER THAN THIS PAGE").
  Before: Checkpoint 14's `evidence/tb5_2026-12-12/shots/tb9_*`.

## 5. Test Build 5 owner checklist (replacement run; only what is new or changed since Test Build 4; the Mac, POLAR)

Replaces BETA_3_1_TEST_BUILD_5.md s6 and Test Build 4 rows 20-21; the rest of Test Build 4's checklist stands for anything
not yet tested.

**What's new:** plug-in editors appear in the page at once (NEW-037); DETACH / ATTACH keep the editor (NEW-038); plug-in
instruments show their editor in the instrument page (PG-025); EXPAND gives an editor more room (PG-026); **an editor too big
for the page uses the expanded view by itself, or its own window, and is never out of reach (NEW-040 / NEW-041)**; AUv3
instruments load in the background (NEW-039); typing returns to Twisted Tracker when a plug-in window goes.

**Effect plug-in editors (NEW-037, NEW-038)**
1. On an instrument's FX page, EXPAND off, load an effect whose editor is small. Expected: its editor in the page at once; the
   slot key names it; DETACH and EXPAND are there.
2. A second plug-in (a VST3 if you have one) in another slot; click between the slots. Expected: each slot's own editor at once.
3. DETACH. Expected: its own window, over Twisted Tracker and in front of it; the page says it is in its own window; ATTACH on
   the key. Typing goes to the plug-in window.
4. Move it, resize it if the plug-in allows, ATTACH. Expected: back in the page, settings as left; the keyboard back with
   Twisted Tracker.
5. DETACH, then close the plug-in window with its red button. Expected: the editor back in the page; DETACH opens it again.
6. DETACH / ATTACH quickly several times while the song plays. Expected: the sound never stops or changes; no empty window.
7. With an editor detached: Cmd+Tab away and back; full screen and DETACH there; a second display if you have one. Expected:
   the plug-in window stays with Twisted Tracker, in front of it, on the same screen / space.
8. With an editor detached: leave the FX page and come back; replace that plug-in; load another song. Expected: the window
   stays while you are away; a replacement opens in its window; a new song closes the windows and its effects appear in their
   pages.

**An editor bigger than the page (NEW-040 / NEW-041: one rule)**
9. EXPAND off, load **Apple's AUDelay** on the FX page. Expected: if its editor fits the expanded view, the page expands by
   itself (EXPAND lit) and shows it there at its own size; if not, it opens in its own window, visible, and the page says its
   editor is bigger than the page. Never cut off, stretched or missing.
10. With an editor that only fits expanded (as in 9): press EXPAND to turn it off. Expected: the editor moves to its own
    window (never out of reach). Press ATTACH: the page expands by itself and the editor comes back.
11. With an editor too big even expanded (in its own window): press ATTACH. Expected: the window stays open; the page says why.
    Close that window with its red button. Expected: the page says the editor is bigger than the page; DETACH opens it again.
12. Load **Apple's DLSMusicDevice** as a plug-in instrument into an instrument that held a sample. Expected: the expanded view
    by itself, or its own window if it is bigger still - never only a "too big" message. Its sound plays either way.

**Expanded editor view (PG-026)**
13. On the FX page press EXPAND with a small editor. Expected: much more room (the effect chooser, DEFAULTS, LEARN rows and the
    spectrum fold away; BYPASS beside EXPAND); slots, MACROs and SIGNAL PATH stay. EXPAND again: the page exactly as before.
14. The same on a plug-in instrument's page (EXPAND beside BACK).

**Plug-in instruments (PG-025, NEW-039)**
15. Load a plug-in instrument that fits the page (and a VST3 if you have one). Expected: its editor in the instrument page at
    once; DETACH / ATTACH as on the FX page; sharp on the Retina screen.
16. If you have an **AUv3** instrument: load it. Expected: "LOADING IN THE BACKGROUND" for a moment, then its editor and sound;
    saving and reopening the song keeps its sound settings.
17. Pick another plug-in instrument in INSTRUMENTS, then back. Expected: each one's own editor at once.
18. Play notes with the editor in the page and detached. Expected: the same sound both ways; Cmd+Alt+A after moving one of its
    knobs offers that knob's automation.
19. KNOBS AND AUTO: LEARN a knob and move a control in the plug-in's window. Expected: the knob learns it; ATTACH brings the
    editor back and folds the rows.

**Song replace (NEW-031's app change)**
20. Load a song, then another (and NEW). Expected: each opens as before, plays as before; nothing else changes.

**TABLE BANK (NEW-042: a test correction; a quick look only)**
21. In TABLE BANK, COPY a table; go to an instrument's table with its ON lit; PASTE. Expected: the rows arrive and ON stays lit.

**Reliability**
22. Quit Twisted Tracker with one editor detached and one in a page. Expected: it quits normally.

## 6. Downloads and fallbacks

Run 49026099317's page (Artifacts; GitHub sign-in; they expire on **12 March 2027**):
https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/49026099317

| For | Artifact | Size | GitHub's SHA-256 of the download |
|---|---|---|---|
| **Mac - disk image (Test Build 5)** | TwistedTracker-macOS-DMG (id 16639579593) | 57 463 284 bytes | `48f136a10a8c8633f6c7995aafcde4655105fb49de0e8dc1f6f0357ff5d3bd6f` |
| Mac - zip (same app) | TwistedTracker-macOS (id 16640216471) | 54 207 890 bytes | `a3248e34ebb0e3c0339bb7643236f5d48f4a1a73684231ae418c8d53173fb039` |
| Mac - native GUI results (ui2_test.txt, TB7 / TB9 captures) | native-gui-macos (id 16639299435) | 68 534 314 bytes | `2cd5ec5ee3035425b87d7bf110c93b50c218f7ab2eb9499f4dc508f67682da1c` |
| Windows | **none distributed** (TwistedTracker-Windows, id 16640848752, 22 485 780 bytes, exists in the run: gates failed) | - | - |

The runner's own checks: `hdiutil verify` VALID; SHA-256 of the DMG file inside the artifact
`f735762612fcf95e3fbe91e8672e7996b109f69e73eeb20da49591e7abe04aa6`. Ad-hoc signed (no Developer ID), not notarised, as before.
**Engineering has not downloaded or opened any artifact** (the environment refuses downloads).

**Fallbacks, unchanged:** Test Build 4 (`1.01.0-beta.3.1-test.4`), run 48912515205; Test Build 3 run 48665048347; Test Build
2 run 48530277931; Test Build 1 run 48410084649. The first Test Build 5 run's artifacts (48991934233) are kept as evidence, not
for testing.

## 7. Outstanding

- Owner testing of the Mac DMG (section 5); owner confirmation of NEW-037 / 038 / 039 / 040 / 041, PG-025 / 026 (nothing
  is resolved by automated results alone). Native: an AUv3 instrument, another display, Retina (the owner).
- ChatGPT's review of this report (the corrections, the measurements, the native results).
- **NEW-043** (Windows, new): read the `native-gui-windows` artifact (the owner can download it), then classify and correct;
  Windows withheld meanwhile. ASIO (the SDK download in the workflow) unchanged.
- Which path Apple's AUDelay / DLSMusicDevice took natively: the `native-gui-macos` artifact (the owner can download it).
- NEW-031: **corrected and natively confirmed**: Windows ui2_test ran to its summary (1103 / 1107), no stack overflow. Windows stays withheld: NEW-043 (below) and ASIO.
- For review, not changed here: the app's ~97 KB frames (MixerSettings temporaries; section 1); 14 other `triggerClick` waits
  in ui2_test; the load status line still says "its editor is on this page" when a too-big editor went to its window
  (pre-existing wording; the page's own note is right).
- Unchanged from before: every item in STATUS.md's open lists and the registers.
