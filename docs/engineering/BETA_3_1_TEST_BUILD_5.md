# Twisted Tracker — Beta 3.1 owner-testing build 5 (Paula's Revenge)

> **Superseded (12 Dec, 19:30): the Test Build 5 review chose option B** (s7): NEW-040 / NEW-041 / NEW-042 / NEW-031
> corrected and one replacement run made - **BETA_3_1_TEST_BUILD_5_REPLACEMENT.md**. This first run (48991934233) is not
> distributed as an accepted build; its record below is kept as it was.

12 December 2026. **An owner-testing build, not a release candidate.** One consolidated packaging run, authorised by the owner
with the Checkpoint 14 independent review (TASK.md, 12 Dec 15:29): run **48991934233**. **macOS: engine 16 / 16, profile
9 / 9, DMG built and verified (VALID), but the mandatory native GUI gate FAILED: ui2_test 1106 / 1110, 4 failures (section
4), all in plug-in editor size handling (TB7, Apple's AUs) and one TABLE BANK check.** The DMG is therefore **not** reported as
a passing Test Build 5; whether the owner tests it as it is, or a correction and one replacement run are made, is the owner's
decision (section 7). **Windows: engine 16 / 16 (the Test Build 4 file-test failure is gone), but the native GUI run stopped with a stack overflow (NEW-031) and ASIO is off: no Windows package.** Written by engineering (Claude): nothing here is independently verified, and
nothing an owner reported is resolved until the owner says so. **Test Builds 1-4 stay available** (section 2).

## 1. Identification

| | |
|---|---|
| Version and label | **1.01.0-beta.3.1-test.5** |
| Source commit | **`a131744`** on `integration/beta-3.1-test-5` (a new branch, made for this run only) = `b3.1/checkpoint-7` at `4c5ad95` + the build label (CMakeLists.txt only). `4c5ad95`'s source is the reviewed candidate **`1931edb`** exactly (`git diff 1931edb 4c5ad95` outside docs and `*.md`: nothing). **No merge to main.** |
| Build | GitHub Actions run **[48991934233](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48991934233)** (push, 12 Dec 15:31 UTC); before it, `gh run list`: nothing queued or running; one run started |
| Contents | Checkpoint 13 (NEW-037, NEW-038, PG-025, the shared editor host) and Checkpoint 14 (PG-026 EXPAND, NEW-039, window focus), on top of Test Build 4 (with the Windows file-test thread, `6c18c11`). Nothing else: no new feature or change was made for packaging |
| Sound | Production DSP unchanged since Test Build 4; every study off; heritage 152 / 152 (natively: `heritage.baseline` passed); drum correction 3 ms; held DSP off; no experimental DSP |
| Song format | Unchanged since Test Build 4 (v40 gated; other songs open in Test Builds 1-4) |

## 2. Downloads

Run 48991934233's page (Artifacts; GitHub sign-in; they expire on **12 March 2027**):
https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48991934233

| For | Artifact | Size | GitHub's SHA-256 of the download |
|---|---|---|---|
| Mac - disk image | TwistedTracker-macOS-DMG (id 16624792138) | 57 437 969 bytes | `2f20078418802e44d88025684becbf46cb303d92f64ec35727365273943d8e4d` |
| Mac - zip (same app) | TwistedTracker-macOS (id 16624751834) | 54 209 317 bytes | `ae0d2fc380c1e0f1e402b152d972c528180929b4ae428563adcd6b7574155ba8` |
| Mac - native GUI results (ui2_test.txt, TB7 / TB9 captures of the real AU / VST3 editors) | native-gui-macos (id 16624718595) | 68 676 182 bytes | `5954904ab251c3cbe10357129cc6f9035c7750ebabba359b76fa1d0c5e1f2cd3` |
| Windows | **none distributed** (TwistedTracker-Windows, id 16625998604, exists in the run: native GUI gate INCOMPLETE, ASIO off) | 22 482 242 bytes | - |

The runner's own checks of the DMG: `hdiutil verify` VALID; SHA-256 of the DMG file inside the artifact
`fc1f6065671d896739c3a573704f3d91035e1a9b119a8757417aaae9b39e67a7`. Ad-hoc signed (no Developer ID), not notarised, as
before. **Engineering has not downloaded or opened any artifact** (the environment refuses downloads): the per-check detail of
the four failures and the TB7 / TB9 captures are only in `native-gui-macos`.

**Fallbacks, unchanged:** Test Build 4 (`1.01.0-beta.3.1-test.4`), run 48912515205 (Mac DMG; BETA_3_1_TEST_BUILD_4.md s2),
Test Build 3 run 48665048347, Test Build 2 run 48530277931, Test Build 1 run 48410084649.

## 3. Internal validation before packaging (Linux; Checkpoint 14 s5, not repeated)

ctest 22 / 22 (heritage 152 / 152), ui2_test 1102 / 1102, ASan + UBSan 1102 / 1102 with the planted control caught
(evidence `tb5_2026-12-12/`). Linux only; not native validation.

## 4. Native results (run 48991934233)

Evidence: `evidence/tb5_2026-12-12_run/native/` (engine tests, the full profile output, the GUI step's output, gates, the nine
macOS screenshots from the log).

| Check | macOS | Windows |
|---|---|---|
| Engine tests (ctest `-L engine`, 16) | **16 / 16 passed** (files.robustness, app.processor, app.stack512, app.tablepublish, heritage.baseline, beta.journeys, engine.all ...) | **16 / 16 passed**, incl. `files.robustness` (52.9 s): Test Build 4's Windows failure is gone with the file tests' own 64 MB thread (`6c18c11`, natively confirmed) |
| Profile run (9) | 9 / 9 ran (saved: lock-profile.txt) | 9 / 9 ran (saved) |
| Sign; app check; package; DMG `hdiutil verify` | ad-hoc; passed; done; **VALID** | Sign and Package steps passed (not distributed) |
| Native GUI (`ui2_test`, incl. TB5-TB9, TB7 with Apple's AUDelay / DLSMusicDevice and the VST3 test plug-ins) | **FAILED: 1106 / 1110, 4 failures, summary printed, exit 1** (below) | **INCOMPLETE: run guard "ABNORMAL END - stack overflow, exception 0xC00000FD" in section audioDropdown after 474 checks, exit 127** (planted control reported, exit 139) |
| POLAR screenshots (gui_audit, in the log) | 9 (normal and BIG VIEW 1440 x 940, VIEW 1, MASTER 140, BIG VIEW 1280 x 800, menu, AUDIO dropdown, EQ and FX pages) | 4 (1x: normal and BIG VIEW, EQ and FX pages) |
| ASIO | - | **off** (none of the Steinberg SDK downloads succeeded) |

**The four macOS failures** (the log carries each FAIL line; the detail is in the artifact):

1. `AU DLSMusicDevice (INSTRUMENT): loaded - its native editor in the page at once: too big for the page, in its own window`.
   Apple's DLSMusicDevice editor does not fit the instrument page's editor area at 1440 x 940, and the page did **not** open it
   in its own window. Cause by reading (**NEW-040**): the instrument page has no editor place until the instrument holds a
   hosted plug-in (`SynthPage::editorPage`), so `PluginEditorArea` never recorded the place before the load and did not treat
   the plug-in as just loaded; it showed "too big" in the page instead of opening the window (the FX page does open it). Linux
   never ran this path (the VST3 test instrument fits).
2. `AU DLSMusicDevice: ATTACH - back in the page: (too big: in its window again)`, and
3. `AU AUDelay: ATTACH - back in the page: (too big: in its window again)`. AUDelay is also too big for the FX page at 1440 x
   940 (it opened in its own window at load, as designed: that check passed, as did DETACH for both). By reading (not seen:
   the detail is in the artifact), on ATTACH the implementation closes the window, tries the page again and, still too big,
   the page says so (DETACH opens it again: `setDetached(false)` -> `leaveTooBig`); TB7 expected the window to stay. **The implementation and the test disagree (NEW-041)**; which is intended is for review.
   Related, by reading: an editor whose size arrives late (`componentMovedOrResized`) is moved to its window instead, so the
   same ATTACH can end either way depending on when a plug-in reports its size.
4. `COPY a bank table, PASTE into instrument 03: rows in, its ON kept (POLAR, 2560 x 1440)` (a Test Build 4 check; passed at
   the other sizes here and at every size in Test Build 4; TablePage and the engine are unchanged since Test Build 4).
   **Cause not established (NEW-042).** Noted, not concluded: the check presses COPY and PASTE with `triggerClick`, which is
   delivered asynchronously, and waits 1 ms after each.

**Distribution gates: macOS fails (native GUI); Windows: fails (native GUI INCOMPLETE, NEW-031; ASIO off).** Nothing is distributed as Test Build 5 until the owner decides
(section 7).

## 5. What the owner would see (from the failures, by reading; not seen natively by engineering)

- Apple's AUDelay opens in its own window when loaded, not in the FX page (too big for the page at 1440 x 940; EXPAND may make
  room). Pressing ATTACH on it: the window goes and the page says it is too big; DETACH brings the window back.
- A plug-in instrument too big for its page (DLSMusicDevice): the page says it is too big; DETACH shows it (it does not open in
  its own window by itself, as an effect does).
- The sound is not affected: an editor's presentation never touches its processor.

## 6. Test Build 5 owner checklist (only what is new or changed since Test Build 4; the Mac, POLAR)

Replaces Test Build 4 rows 20-21; the rest of Test Build 4's checklist stands for anything not yet tested. **For this run's DMG
only if the owner decides to test it as it is** (section 7); expected results reflect what the native run found.

**What's new:** plug-in editors appear in the page at once (NEW-037); DETACH / ATTACH keep the editor (NEW-038); plug-in
instruments show their editor in the instrument page (PG-025); EXPAND gives an editor more room (PG-026); AUv3 instruments load
in the background (NEW-039); typing returns to Twisted Tracker when a plug-in window goes.

**Effect plug-in editors (NEW-037, NEW-038)**
1. On an instrument's FX page load an AU that fits the page (a small one; Apple's AUDelay does **not** fit at 1440 x 940).
   Expected: its editor in the page at once; the slot key names it; DETACH and EXPAND are there.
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
9. **Apple's AUDelay** (bigger than the page). Expected: when loaded it opens in its own window, never cut off or stretched.
   Press ATTACH: the window goes and the page says it is bigger than the page (NEW-041: say whether that is what you want, or
   whether it should stay in its window); DETACH shows it again.

**Expanded editor view (PG-026)**
10. On the FX page press EXPAND. Expected: much more room for the editor (the effect chooser, DEFAULTS, LEARN rows and the
    spectrum fold away; BYPASS beside EXPAND); slots, MACROs and SIGNAL PATH stay. With AUDelay attached and saying it is too
    big, EXPAND: say whether it now fits. EXPAND again: the page exactly as before.
11. The same on a plug-in instrument's page (EXPAND beside BACK). EXPAND again: as before.

**Plug-in instruments (PG-025, NEW-039, NEW-040)**
12. Load a plug-in instrument that fits the page (and a VST3 if you have one). Expected: its editor in the instrument page at
    once; DETACH / ATTACH as on the FX page; sharp on the Retina screen.
13. Load **Apple's DLSMusicDevice** (too big for the page). Expected in this build: the page says it is too big and DETACH
    shows it (NEW-040: it does not open in its own window by itself). Its sound plays either way.
14. If you have an **AUv3** instrument: load it. Expected: "LOADING IN THE BACKGROUND" for a moment, then its editor and sound;
    saving and reopening the song keeps its sound settings.
15. Pick another plug-in instrument in INSTRUMENTS, then back. Expected: each one's own editor at once.
16. Play notes with the editor in the page and detached. Expected: the same sound both ways; Cmd+Alt+A after moving one of its
    knobs offers that knob's automation.
17. KNOBS AND AUTO: LEARN a knob and move a control in the plug-in's window. Expected: the knob learns it; ATTACH brings the
    editor back and folds the rows.

**TABLE BANK (NEW-042, a Test Build 4 function that a native check flagged once)**
18. In TABLE BANK, COPY a table; go to an instrument's table with its ON lit; PASTE. Expected: the rows arrive and ON stays lit.

**Reliability**
19. Quit Twisted Tracker with one editor detached and one in a page. Expected: it quits normally.

## 7. Decision needed (owner)

The run met every macOS gate except the native GUI gate. Options, for the owner (and ChatGPT's review):

- **A. Test this run's DMG as it is**, with the checklist above (rows 9, 13 and 18 cover the failures). No further build.
- **B. Corrections, then one replacement run:** NEW-040 (the instrument page treats a plug-in just loaded as new, as the FX page
  does: a one-line change in `PluginEditorArea::instancesChanged`, by reading), NEW-041 per the decision on ATTACH, NEW-042
  investigated (the artifact's detail is needed; the test's clicks made deterministic only if that is the cause). Linux
  validation, then one run on a new integration branch.

Windows, separately: NEW-031 now has a native cause class (a stack overflow on Windows' 1 MB main thread). A proposal (a stack
size for ui2_test as the other test programs have, and whether the app needs one) goes to review; Windows stays undistributed.

No second run is started without the owner's approval (one packaging run was authorised). Test Build 4 stays the fallback.

## 8. Outstanding

- The four macOS failures (NEW-040, NEW-041, NEW-042) and the owner's decision (section 7).
- TB7 / TB9 native captures: in the `native-gui-macos` artifact only (the workflow logs the POLAR screenshots, not those); a
  workflow change to log them would need the owner's approval.
- Windows: NEW-031 is now known natively as a stack overflow at the start of the AUDIO dropdown section (the place Checkpoint 11 narrowed it to). Neither ui2_test nor the app sets a Windows stack size (1 MB main thread; macOS and Linux 8 MB); whether the app itself is exposed is the question for review. ASIO off. No Windows package distributed.
- Native: an AUv3 instrument, another display, Retina (the owner).
