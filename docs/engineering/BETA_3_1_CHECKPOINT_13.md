# Paula's Revenge — Beta 3.1 Checkpoint 13: Test Build 4 owner feedback — native plug-in editors (Linux)

12 Dec 2026 · branch `b3.1/checkpoint-7` · task: docs/tasks/BETA_3_1_TB4_OWNER_FEEDBACK_EDITORS.md (formerly TASK.md; "Test Build 4 — Owner Feedback: Native Plugin Editor Corrections and
Instrument Plugin Integration", owner-authorised, run continuously, s9) · for ChatGPT's independent engineering review.
**Not accepted by Claude** (Claude never accepts its own work). **No native build has been made**: everything here goes into
the next consolidated owner-feedback build, whose scope is approved first (s8a). Both FX defects and the instrument editor stay
subject to native validation and the owner's acceptance.

## Summary

| Item | What | Status (Linux) | Commits | Tests |
|---|---|---|---|---|
| **NEW-037** (owner, H) | FX editor appeared only after leaving the FX page and coming back | Reproduced (TB5: FAIL on the unchanged code), root cause found, corrected | `97deb8b` | ui2_test TB5, TB6 |
| **NEW-038** (owner, H) | DETACH: the editor disappeared and did not come back | Two causes reproduced and corrected; the window's placement / order corrected, checked natively at the build (TB7) | `97deb8b`, `ed79700` (the Mac) | TB5, TB6, TB7 |
| **PG-025** (owner-approved feature, linked to PG-022 / issue #6) | The instrument plug-in page embeds the plug-in's native editor with DETACH / ATTACH | Implemented, automated validation complete on Linux | `97deb8b` | TB6, TB7 |
| Shared mechanism (brief s4) | One editor host for effects and instruments: `PluginHost::Presenter` + `Source/ui/PluginEditorArea` | Implemented | `97deb8b` | TB6 (s6 list), TB7 |
| Native tests (brief s6) | Real hosted AU / VST3: two VST3 test plug-ins built with ui2_test; Apple AUs on the Mac | Linux: 8 / 8 with the VST3s (X11 views); Mac / Windows at the build | `fc9ed3e`, `b3bed20` | TB7 |
| Regression (Linux) | ctest deterministic set; whole ui2_test; ASan + UBSan | ctest **22 / 22**; ui2_test **1082 / 1082**; ASan + UBSan **1082 / 1082, no report**, planted controls caught | | s6 |

## 1. The owner's report and the root causes

**NEW-037 — the FX editor did not appear until the page was left and re-entered.** The editor was put in the page only by
`MixerPage::updateEmbed`, which ran when the page was laid out for a slot (`updateVisibility`), on DETACH / ATTACH and when the
page itself became visible. Loading a plug-in (`choosePlugin` → `edit` → `refresh` → `refreshEffect`), a background load
finishing (an AUv3: `onAsyncReady` → `reloadMixerSlot`), DEFAULTS (a new processor) and UNDO of a plug-in change never called
it: the page showed nothing until `visibilityChanged` ran on re-entry - the owner's way round it. The slot's key (still
"1: EMPTY") and DETACH (not shown) had the same cause. Reproduced on Linux with the window on the screen and in-process test
plug-ins (one loading only in the background, as an AUv3): `evidence/tb4_editors_2026-12-12/ui2_reproduction_before_fix.txt`
- three NEW-037 checks FAIL on the unchanged code, the leave-and-return check PASSES. No earlier test could have seen it: none
put the window on the desktop (an editor only embeds in a page that is showing) and none hosted a plug-in.

**NEW-038 — DETACH: the editor disappeared.** Found by reading and reproduction:
1. Closing the floating window left the slot marked detached with the editor nowhere: no window, nothing in the page, and
   re-entering did not bring it back (only ATTACH did). Reproduced (TB5 FAIL).
2. The window's close was posted with the plug-in's address and handled later by `closeEditor (plug-in)`, which also deleted
   any editor of that plug-in embedded since: an ATTACH just after a close lost its new editor (and the address could by then
   be a new plug-in's). Reproduced (TB5 FAIL) - "a destruction callback invalidating a newly attached editor" (brief s2).
3. The window was centred on the main screen, unrelated to the app's window, and nothing kept it in front of it: on a second
   display, or behind the app, it is out of sight. This is display- and macOS-dependent; it cannot be reproduced on Linux.
   It is corrected and checked natively (TB7 reads the window's level, order, space and occlusion from the window server).

Which of these the owner saw is not established from Linux. A further finding while laying out: TB4 scaled a too-big
embedded editor with an `AffineTransform`. A native view (NSView / HWND) is not scaled by a JUCE transform - its frame is
set to the scaled box and its content cropped or spilled - so that path is gone (s2.4).

## 2. The shared editor host (brief s4)

`PluginHost` keeps the rules; a page's `PluginEditorArea` is a `PluginHost::Presenter`. The FX page (place = the FX slot) and
the instrument plug-in page (place = the instrument) each own one. Instrument and effect processors, their routing and
processing are untouched: only editors are presented.

1. **One editor per plug-in at a time.** An editor is made (`PluginHost::makeEditor`: its own, or the generic one) only when
   none of that plug-in exists; before a page embeds one, its window closes and any other page lets go (`prepareEmbed`);
   before a window opens, any embedded editor goes. Editors go before their plug-in (`closeEditor`, called by the plug-in's
   wrapper, tells every presenter first). The processor is never made again, reset or changed by presentation: ten DETACH /
   ATTACH cycles keep the same processor, its state and parameters, and audio is processed throughout (TB6).
2. **Event-driven, no polling or delays.** The processor tells the host whenever plug-in instances are made, replaced or
   removed - `updateMixerEffects`, `replaceSong`, `exchangeSong` - after the old ones have gone (an RAII notice declared
   before them); the area looks again. The area also follows its own on-screen state through any parent (a
   `ComponentMovementWatcher`: the page shown or hidden, the view switched, the window minimised, a new native window under
   it). The page calls `refresh` when it switches slot / instrument or lays out. A background load: its completion goes
   through `reloadMixerSlot` → the notice.
3. **Windows (NEW-038).** One window class for every plug-in window (DETACH, and OPEN PLUG-IN WINDOW elsewhere): placed over
   the app's window and on its screen; kept in front of it before it is first shown (`Source/PluginWindowFront`: the Mac - a
   child window of the app's window: always in front of it, on its space, full screen included, minimised with it, movable
   on its own, other apps not covered; Windows - owned by the app's window; Linux - brought to the front); `toFront`. Its close is handled after the click and
   found by the window itself (a `SafePointer`; a stale close is counted, `staleWindowCloses`, and dropped). Closing it puts
   the editor back in the page. A detached plug-in that is replaced gets its window again; one removed: the slot is attached
   again; a new song: every place attached. OPEN PLUG-IN WINDOW for a plug-in embedded in a page DETACHes it there (the page
   knows where its editor is).
4. **Size (brief s3).** The editor's own size when it fits, centred; a resizable editor bigger than the area is resized by the
   plug-in itself, in proportion (whatever size it answers with is kept if it fits); a hosted editor too big that can't be
   resized: just loaded (or replaced) it opens in its own window at once; picked later (another slot, the page re-entered,
   the window made smaller) the page says "ITS EDITOR IS BIGGER THAN THIS PAGE - DETACH SHOWS IT IN ITS OWN WINDOW" and no
   window opens unasked. It is tried in the page again when the page grows enough. Never stretched, cropped or scaled from
   outside; only the generic editor (drawn by the app) is still scaled. An editor that resizes itself later (its view
   arriving, its own resize corner) is laid out again; a plug-in that answers every size with another one, more than six
   times in a row, goes to its window (a posted move, generation-checked: a stale one is counted, `staleCallbacks`).
5. **Keys and focus.** Keys typed in an embedded editor reach the app exactly as from its window (the same key router:
   computer-keyboard notes, Cmd+Alt+A). DETACH brings the window to the front with the keyboard; ATTACH leaves it with the app.
6. **Retina / HiDPI.** No transform is applied to a hosted view; JUCE sizes native views in points and the platform draws
   them at the display's scale. Verified only natively (TB7 captures on the Mac; the owner's Retina display).
7. **Shutdown.** A page going (`PluginEditorArea::stop`, called first in the page's destructor) deletes its editor and closes
   the windows it opened, while the page is whole; the host closes any remaining window before the plug-ins go.

Files: `Source/PluginHost.{h,cpp}` (Presenter, windows, `makeEditor`, `prepareEmbed`, `openWindow`, `instancesChanged`;
`embedEditor` / `releaseEmbedded` / `onEmbedGone` removed), `Source/ui/PluginEditorArea.{h,cpp}` (new),
`Source/PluginWindowFront.{h,cpp}` and `Source/mac/PluginWindowFront.mm` (new), `Source/PluginProcessor.cpp` (the notice),
`Source/ui/MixerPage.*`, `Source/ui/SynthPage.*`, `Source/PluginEditor.cpp`. No DSP, audio-thread, format, song-data or
default change; no new lock; nothing allocated or locked on the audio thread.

## 3. The FX page (NEW-037 / NEW-038)

The embed host is the shared area. The slot keys and DETACH follow every load / replacement / removal. DETACH / ATTACH and
the note under the plug-in's name say where its editor is ("IN ITS OWN WINDOW - ATTACH BRINGS IT BACK HERE"; too big, s2.4).
The editor area sits in a recessed panel (the approved design's look; IA-015). The status line and the effect description say
the editor is on the page (they said "open plug-in window"). Layout, keys, MACROs, SIGNAL PATH, other skins and the mixer's
own effect pages unchanged. At 1440 x 940 the editor area is 823 x 256: editors bigger than that open in their own window when
loaded (s2.4); the area grows with the window, but so do the page's rows (the UI scales), so the proportion stays (s8).

## 4. The instrument plug-in page (PG-025)

POLAR only (other skins, built-in synths and CHOPPAGE as before; IA-015):

- The plug-in instrument's native editor in the page when the instrument is loaded or selected (switching instruments shows
  each one's editor; EDIT on a plug-in instrument opens this page, where it used to open the window).
- **DETACH / ATTACH** (an outlined cyan key, as on the FX page) on the right of the CHANGE PLUG-IN... row, in place of OPEN
  PLUG-IN WINDOW; its own window, in front of the app; ATTACH or closing the window brings it back.
- To make room, the KNOBS L Q H W and TRACK AUTO A / B rows (six rows) fold behind a **KNOBS AND AUTO** key: opened, they are
  shown where the editor was (the editor goes; nothing is lost); LEARN there shows the plug-in in its window so a control can
  be moved. ATTACH folds them again. Without this fold there is no room for an editor at any window size (the rows scale with
  the window). A layout decision for review (s8).
- The page is drawn as a POLAR module with the editor in a recessed panel; illuminated keys and section borders as
  everywhere in POLAR. Before / after: `shots/tb6_instrument_page_before_polar.png` (the page as Test Build 4 draws it - the
  same code with the embedded editor switched off), `tb6_instrument_embedded_polar.png`, `tb6_instrument_detached_polar.png`;
  with a real VST3 (X11): `tb7_vst3_instrument_embedded.png`, `tb7_vst3_instrument_detached_window.png`, `..._page.png`.
- MIDI, note triggering, automation and modulation unchanged: the plug-in's processor and its listeners are untouched; a note
  plays it embedded and detached (TB6); its knob LEARN works with the rows open (TB6).

## 5. Automation and modulation (brief s5)

Recorded plug-in moves (PF-026) come from the processor's own listener (one per plug-in, added when it is made), not from an
editor: the same in the page and in a window, never twice - TB6 moves a control once embedded and once detached and finds one
event each time; a MACRO route to the plug-in is unchanged by presentation. Cmd+Alt+A typed in the embedded editor opens the
host's automation menu for the control last moved (TB6, through the window's key handling). Stars stay in the AUTOMATION
list only (no change there). Command-backed automation and song data are untouched: no data is converted, the song format is
not touched (v40 gating unchanged). Graphical editing, BYPASS / ENABLE, CLEAR and UNDO / REDO of lanes are the AUTOMATION
panel's, unchanged; they are not re-tested here (incremental testing; nothing they use changed).

## 6. Tests and evidence (Linux, this cloud VM; Xvfb + openbox, which JUCE's windows need)

Evidence: `docs/engineering/evidence/tb4_editors_2026-12-12/`.

- **TB5 (reproduction, 7 checks):** FAIL 4 / 7 on the unchanged code (`ui2_reproduction_before_fix.txt`); 7 / 7 after.
- **TB6 (the brief's s6 list, 36 checks, in-process test plug-ins):**

| s6 | What | TB6 |
|---|---|---|
| 1, 2 | AU / VST3 insertion | TB7 (real plug-ins) |
| 3 | Editor at once | FX and instrument, loaded and picked; background (AUv3-like) load |
| 4, 5 | Switching slots / instruments | six switches each: the right editor, one alive |
| 6, 7 | DETACH / ATTACH, close and reopen | ten cycles FX, ten instrument; close → back in the page; DETACH again |
| 8 | Leaving and returning | editor goes and comes back; a detached window stays while the page is left |
| 9, 10 | Remove / replace embedded and detached | replace, UNDO, DEFAULTS, remove; detached: the new one's window, removal attaches |
| 11 | A song while detached | old windows gone; the new song's editors in their pages |
| 12 | Shutdown, attached and detached | every editor, then every plug-in, gone; none left |
| 13 | Settings kept | the same processor, a marker and a parameter kept through the cycles |
| 14 | Automation / modulation | one event per move embedded and detached; MACRO route unchanged; Cmd+Alt+A |
| 15 | Retina / resizing | window 1280 x 800, 2560 x 1440, 1440 x 940: editors inside their areas, in proportion (Retina: native) |
| 16 | MIDI / notes | a note plays the instrument embedded and detached |
| 17 | Audio uninterrupted | blocks processed through every presentation change |
| 18, 19 | Instrument and FX editors together, switching | ten switches |
| 20 | Stale async callbacks | a background load overtaken (dropped); a late window close (dropped); posted moves generation-checked |

- **TB7 (real hosted plug-ins, native views):** the VST3 test effect and instrument (built with ui2_test) - loaded, native
  editor in the app's window at once; DETACH (window showing); ATTACH; close → back. **Linux 8 / 8** (X11 views;
  `ui2_tb7_native_vst3_linux.txt`, captures `shots/tb7_*`). On the Mac TB7 also hosts Apple's AUDelay and DLSMusicDevice and
  checks, from the window server, that the native NSView is in the app's window and not hidden, and that the detached window
  is visible, on the active space, unobscured and in front of the app's window; it captures the windows with
  `screencapture -l` (if the runner allows it, else it says so). **Not yet run natively.**
- **ctest (deterministic set, `-E "profile\.|study\.|lab\.calibrate"`): 22 / 22** (`ctest_linux.txt`), heritage.baseline
  152 / 152 unchanged, app.* (NEW-030 lifetime, table preview, stack512, table publish) included.
- **ui2_test whole run (Release): 1082 / 1082** (`ui2_test_linux_full.txt`): the 1031 earlier checks unchanged (other skins,
  CHOPPAGE, EQ / FX pages, Feature Update 5 included) + TB5 7 + TB6 36 + TB7 8.
- **ASan + UBSan** (clang 18, `-O1 -g`; `sanitizers/README.txt`): TB5 7 / 7, TB6 36 / 36, TB7 8 / 8 (the real VST3s, loaded
  from the normal build: a VST3 module can't link the sanitizer runtime) - **no sanitizer report**. Planted controls:
  `UI2_PLANT_EDITOR_UAF=1` (an editor read after DETACH deleted it) - UBSan's vptr check stops it, and with UBSan not halting
  ASan reports the heap-use-after-free freed in `PluginEditorArea::releaseEditor` ← `PluginHost::openWindow` (exit 1);
  `UI2_PLANT_END=access` - ASan's SEGV report (exit 1). The whole ui2_test under the sanitizers: s6.1.
- TSan: not run for this change - presentation runs on the message thread only and shares no new state with the audio
  thread (the processor's notice runs after its existing swap, outside the lock; a notice from another thread is posted).

### 6.1 The whole ui2_test under the sanitizers

**1082 / 1082 PASSED under ASan + UBSan, no sanitizer report, exit 0** (`sanitizers/ui2_test_asan_ubsan_full.txt`; every
section, TB7 with the real VST3s). Linux only: the native GUI step at the next build runs the Release ui2_test on the Mac.

## 7. The brief's restrictions (s7)

POLAR appearance, glowing keys and section borders kept (the instrument page now drawn as a POLAR module); EQ and FX layouts
kept (the FX editor area only gains its recessed panel); instrument functionality kept (every row and key is still there: the
knob rows fold); third-party editors never redrawn, stretched, cropped or scaled; processors never recreated by presentation;
no audio-thread allocation, blocking or new locking (presentation runs on the message thread; the processor's notice is made
after its existing swap, outside the lock); automation and modulation unchanged; song compatibility and format unchanged; the
152 heritage renders unchanged; CHOPPAGE unchanged (its dock is separate and not a presenter); other skins unchanged (the
shared host only changes where plug-in windows open and that they stay in front); no experimental DSP; no test weakened or
removed (ui2_test grows by TB5 / TB6 / TB7; every earlier check still runs); no unused experimental controls.

## 8. Decisions and questions for the review / the owner

1. **Instrument page: KNOBS AND AUTO fold** (s4). The alternative - every row shown - leaves no room for an editor at any
   window size. Alternatives if not wanted: put the rows beside a narrower editor area (most instrument editors would then
   open in their window), or keep the rows and show the editor only in its window under POLAR.
2. **Too-big editors** (s2.4): just loaded → their own window at once; otherwise the page says so and DETACH opens it. At
   1440 x 940 the FX area is 823 x 256 and the instrument area about 820 x 260, so many plug-ins will open in their window.
   Whether the FX page should give the editor more room (e.g. folding the LEARN row and the instrument spectrum while a plug-in
   editor is shown) is a layout change to the approved FX page: not made; for the owner.
3. **Plug-in windows in front (the Mac)**: a child window of the app's window (always in front of it, on its space and over it
   in full screen; it moves with the app's window when that is moved). Every plug-in window now behaves so (the shared window),
   including OPEN PLUG-IN WINDOW under other skins. Alternative: a floating window of the app (above all its windows, hidden
   when the app is not in front; does not move with it).
4. **EDIT on a plug-in instrument (POLAR)** opens its page (with the editor), not its window.
5. **Actions minutes**: the two VST3 test plug-ins are built with ui2_test on each native GUI step (no workflow change). If
   that is unwanted, `-DPRV_TEST_VST3=OFF` on the configure line (a workflow change, for approval) leaves them out and TB7
   then hosts only the Mac's AUs.
6. **Not seen natively yet**: whether the Mac TB7 checks pass on the runner (window server access; `screencapture`
   permission), Retina sharpness, a real AU's view arriving late (AUv3), VST3 / AU resizing and DPI on Windows.

## 8a. Proposed build scope (for approval; nothing is built until then)

One consolidated owner-feedback build of `b3.1/checkpoint-7` at the reviewed commit (this checkpoint plus any further approved
Test Build 4 feedback), on a new `integration/**` branch made for it (no build while another runs; `gh run list` first), with
its own label (proposed `beta.3.1-test.5`, or as the owner names it). Test Build 4 (run 48912515205) and Test Builds 1-3 kept as
fallbacks. Its native GUI step runs TB5 / TB6 / TB7 on the Mac (Apple AUs and the VST3 test plug-ins; captures in the
native-gui artifact) - the first native evidence for these changes; a missing ui2_test summary is a finding, not a pass. Windows:
as before (NEW-031, its file test, ASIO): no Windows package unless its gates pass. No merge to main; no experimental DSP; no
format change.

## 9. Owner checklist for the next consolidated owner-feedback build (draft; only what changed)

What's new: the FX page's plug-in editor appears at once and DETACH is reliable (NEW-037, NEW-038); plug-in instruments get
the same editor in their page (PG-025). POLAR, on the Mac. These replace Test Build 4 checklist rows 20-21; the rest of that
checklist stands.

1. On an instrument's FX page, load an AU into an empty slot (PLUG-IN..., double-click). Expected: its editor appears in the
   page at once; the slot key shows its name; DETACH is there. No leaving the page.
2. Load a second plug-in (a VST3 if you have one) into another slot; click between the slots. Expected: each slot shows its
   own editor at once.
3. DETACH. Expected: the editor opens in its own window in front of Twisted Tracker, over its window (also in full screen);
   the page says it is in its own window; the key reads ATTACH.
4. Move the window, resize it if the plug-in allows, then ATTACH. Expected: back in the page, settings as you left them.
5. DETACH, then close the plug-in window with its red button. Expected: the editor is back in the page; DETACH opens it again.
6. DETACH / ATTACH quickly several times while the song plays. Expected: the sound never stops or changes; no empty window.
7. With an editor detached: leave the FX page (pattern), come back; replace that plug-in; then load another song. Expected:
   the window stays while you are away; a replacement opens in its window; a new song closes the windows and its own effects
   appear in their pages.
8. A plug-in whose editor is bigger than the page. Expected: when loaded it opens in its own window; later the page says it
   is bigger than the page and DETACH shows it. Never cut off or stretched.
9. Load a plug-in instrument (an AU instrument, and a VST3 instrument if you have one). Expected: its editor appears in the
   instrument page at once; DETACH / ATTACH as on the FX page; sharp on the Retina screen.
10. Pick another plug-in instrument in INSTRUMENTS, then back. Expected: each one's own editor at once.
11. Play notes from the keyboard with the instrument's editor in the page and detached. Expected: the same sound both ways;
    Cmd+Alt+A after moving one of its knobs offers that knob's automation.
12. KNOBS AND AUTO on the instrument page: LEARN a knob, move a control in the plug-in's window. Expected: the knob learns it;
    ATTACH brings the editor back and folds the rows.
13. Quit Twisted Tracker with one editor detached and one in a page. Expected: it quits normally.

## 10. Outstanding

- Native validation: TB7 on the Mac (Apple AUs and the VST3s) and the owner's checklist (s9); Windows as before (NEW-031,
  file test, ASIO), so no Windows evidence for these changes yet.
- Screenshots of a real **AU** editor (instrument and effect) embedded and detached come from the next native build's TB7
  captures (if the runner allows `screencapture`) or the owner; the Linux captures are of the VST3 test plug-ins (X11).
- GitHub issue #6: linking PG-025 and these corrections needs a GitHub write, which this environment refuses - for Jamie /
  ChatGPT.
- **NEW-039** (registered, open): AUv3 **instruments** load only synchronously (`createSynth` has no background path, unlike
  effects), so an AUv3 instrument fails to load ("COULDN'T LOAD"). Found while reading; not changed here (outside this brief).
