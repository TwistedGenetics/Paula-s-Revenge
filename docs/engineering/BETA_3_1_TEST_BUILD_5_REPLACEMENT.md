# Twisted Tracker — Beta 3.1 owner-testing build 5, replacement run (Paula's Revenge)

12 December 2026. **An owner-testing build, not a release candidate.** The Test Build 5 review (TASK.md, "TASK UPDATE",
12 Dec 19:30) chose option B: correct NEW-040, NEW-041, NEW-042 and NEW-031, validate them, then make **one** consolidated
replacement packaging run. The first run (48991934233, BETA_3_1_TEST_BUILD_5.md) is **not** distributed as an accepted build.
Written by engineering (Claude): nothing here is independently verified, and nothing an owner reported is resolved until the
owner says so. **Test Builds 1-4 and the first Test Build 5 run's artifacts are kept** (section 6).

**Status: the replacement run 49026099317 is in progress** (section 3).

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

NATIVE_RESULTS

## 4. Screenshots

SHOTS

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

DOWNLOADS

## 7. Outstanding

OUTSTANDING
