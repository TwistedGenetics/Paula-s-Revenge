# Paula's Revenge — Beta 3.1 Checkpoint 14: the Checkpoint 13 review's work, and the Test Build 5 candidate (Linux)

12 Dec 2026 · branch `b3.1/checkpoint-7` · task: docs/tasks/BETA_3_1_TB4_OWNER_FEEDBACK_EDITORS.md (formerly TASK.md; TB4 owner feedback) and its update, the Checkpoint 13 independent
review (docs/tasks/BETA_3_1_CP13_INDEPENDENT_REVIEW.md, run continuously) · for ChatGPT's independent engineering review.
**Not accepted by Claude.** **No native build has been made**: the Test Build 5 candidate is prepared (s6); packaging waits for
its approval. Everything below is Linux evidence only; nothing here is claimed as native validation.

## Summary

| Item | What | Status (Linux) | Commits | Tests |
|---|---|---|---|---|
| **PG-026** (CP13 review) | The expanded editor view: EXPAND on the FX page and the plug-in instrument page | Implemented; normal layout unchanged | `ccc9ed8` | ui2_test TB9 (10) |
| **NEW-039** (registered at CP13) | AUv3 instruments couldn't load | Reproduced with a background-only test instrument; corrected through the effects' own path (no architecture change) | `16bcf47` | ui2_test TB8 (7) |
| Window behaviour (CP13 review, decision 5) | DETACHed windows: placement over the app wherever it is, focus, app switching, another display, full screen | Focus corrected (the keyboard returns to the app); checks added - Linux: placement and focus; the rest on the Mac / owner | `88a793e` | ui2_test TB7 (+3 here; the Mac more) |
| Regression | ctest deterministic; whole ui2_test; ASan + UBSan | s5 | | |

Kept as the review decided: KNOBS AND AUTO, EDIT opening the instrument page (POLAR), the shared editor host, the real VST3 /
Apple AU tests (not disabled to save time), plug-in windows kept in front of the app.

## 1. The expanded editor view (PG-026)

The review: the FX editor area (823 x 256 at 1440 x 940) is too small for many commercial plug-ins; improve it inside the
existing POLAR pages, with collapsible non-essential controls and a reversible expanded view, every control still reachable,
the approved design and normal layout kept, no stretching or cropping, no wider redesign.

- **EXPAND** - an illuminated toggle key, lit while on. FX page: in the DETACH row's free room, left of DETACH. Instrument page:
  in the title row's free room, left of BACK (the key row below keeps CHANGE PLUG-IN... / KNOBS AND AUTO / DETACH exactly as
  Checkpoint 13 had them - TB9 checks EXPAND takes no room from them).
- **FX, expanded:** the EFFECT / PRESETS / PLUG-IN row, the BYPASS / DEFAULTS row, the TRACK LEARN / MODULATE row and the
  instrument spectrum fold away; BYPASS moves into the DETACH row; the three slots, DETACH / EXPAND, the four MACROs and SIGNAL
  PATH stay. Editor area **823 x 256 → 823 x 457** at 1440 x 940.
- **Instrument, expanded:** the two info lines, OUTPUT / BEND, FILTER AND ENVELOPES, UTILITY, its FX row and BACK TO A SAMPLE /
  CHORDS fold away; ON moves beside EXPAND; KNOBS AND AUTO still shows every knob and TRACK AUTO row. **823 x 263 → 823 x 526**.
- **Reversible:** EXPAND again puts every control of the page back exactly where it was and as visible as it was (TB9
  compares every child's place and visibility before and after). Everything folded is one click away; DEFAULTS, LEARN,
  MODULATE, the effect chooser and the instrument's own rows are not removed, only folded. The setting lasts while the app runs
  (a view setting: not saved in songs, no format change).
- **Size rules unchanged:** an editor that only fits expanded is shown at its own size there; back in the normal view the page
  says it is bigger than the page (no window opened unasked). Never stretched, cropped or scaled.
- Screenshots (Linux, test editors drawn by the app): `evidence/tb5_2026-12-12/shots/tb9_fx_expanded_polar.png`,
  `tb9_instrument_expanded_polar.png`; normal pages as in Checkpoint 13. POLAR only (IA-016).

Not done (beyond the review's scope, for the owner): a larger editor by default, or folding rows in the normal view.

## 2. NEW-039 — AUv3 instruments (background loading)

Cause (Checkpoint 13, by reading): instruments were only made synchronously; JUCE refuses an AUv3 there. Reproduced on Linux
with an in-process test instrument that loads only in the background, as an AUv3 does.

Correction, reusing the effects' mechanism (no architecture migration): `PluginHost::instanceFor` is now the single
background-load path for effects (id = the slot) and instruments (id = 2^20 + the instrument). Made now if it can be; else
started in the background with a generation number, the page saying it is loading; when it finishes, the instrument is reloaded
(`onAsyncSynthReady` → `reloadInstrumentPlugin` → the synth rack's existing invalidate / plan) and takes it, with its settings
from the song as before. Processor ownership (the rack), MIDI routing, knob mappings, automation and song data are unchanged.

- **Replacement / cancellation / another song while loading:** the completion nobody takes any more is let go at once and counted
  stale (before, an effect's such plug-in was kept until the host went - corrected for both).
- **Stale completions:** a newer request (or a synchronous load) bumps the generation; the older completion is dropped.
- **Failure:** shown on the page, silent, not retried in a loop.
- **Shutdown while loading:** dropped (the host's alive flag; JUCE drops a posted creation whose format has gone).
- **Renders** make their own copies synchronously only (never a background load of the live one's).
- **TB8, 7 / 7:** load (LOADING at first, then its editor and a note playing it), settings and knob mapping kept on a reload,
  replacement, cancellation (BACK TO A SAMPLE), failure, another song, shutdown - with no test plug-in left alive.

Native: an AUv3 instrument on the owner's Mac (Apple ships none as AUv3; TB7 hosts Apple's AUv2 DLSMusicDevice).

## 3. DETACHed windows: placement, displays, app switching, focus, full screen (review decision 5)

- **Focus (corrected):** when a plug-in window that has the keyboard goes (ATTACH, its close key), the app's window takes the
  keyboard back, rather than whatever the system picks next (found by TB7 on Linux: after ATTACH the keyboard was nowhere).
  DETACH gives the plug-in window the keyboard (`toFront (true)`).
- **TB7 additions** (the first real effect plug-in found): DETACH with the app's window moved off the middle of its screen - the
  window opens centred over the app's window, on its screen (Linux PASS); DETACH - the plug-in window has the keyboard (Linux
  PASS); ATTACH - the app's window has it again (Linux PASS after the correction); **the Mac only:** another app (Finder)
  brought forward and back - the plug-in window still there and in front of the app's (child windows are not hidden with the
  app); the app's window in macOS full screen - DETACH opens over it on the same space, captured; ATTACH back. **Another display:**
  checked wherever there is more than one (the runner has one: the owner's checklist). Where a platform can't show something
  the line says NOT RUN or NOT JUDGED - never a pass.

## 4. Restrictions kept

No DSP, heritage, default, song-format or audio-thread change; no new lock (a background load's reload is the existing
invalidate + plan on the message thread); CHOPPAGE and other skins unchanged (EXPAND exists only on POLAR's embedded-editor
pages); the normal POLAR pages unchanged (TB9 compares them); no experimental controls; no test weakened or removed.

## 5. Regression (Linux, this cloud VM)

Evidence: `docs/engineering/evidence/tb5_2026-12-12/`.

- **ctest (deterministic set, `-E "profile\.|study\.|lab\.calibrate"`): 22 / 22** (`ctest_linux.txt`); heritage.baseline
  152 / 152 unchanged; app.* (NEW-030 lifetime, table preview, stack512, table publish) included.
- **ui2_test whole run (Release): 1102 / 1102** (`ui2_test_linux_full.txt`) = Checkpoint 13's 1082 (unchanged, none weakened)
  + TB7 window behaviour 3 + TB8 7 + TB9 10. TB7 on Linux: 11 checks run, 3 NOT RUN (app switching, another display, full
  screen: the Mac / the owner), none of them counted.
- **ASan + UBSan: 1102 / 1102, no sanitizer report, exit 0** (`sanitizers/ui2_test_asan_ubsan_full.txt`; TB7 with the real
  VST3s). Planted control `UI2_PLANT_EDITOR_UAF=1`: ASan's heap-use-after-free, freed in `PluginEditorArea::releaseEditor` on
  the DETACH path (exit 1).
- Captures: `shots/tb9_*` (the expanded views), `shots/tb7_*` (the VST3 test plug-ins' native X11 editors, embedded and
  detached). The Mac's captures (AU and VST3, full screen) come from Test Build 5's GUI step.

## 6. Test Build 5 candidate (for packaging approval)

One consolidated owner-feedback build of `b3.1/checkpoint-7` at the reviewed commit, on a new `integration/**` branch made for
it (a commit no other branch has; `gh run list` first; no build while another runs), label **`beta.3.1-test.5`**, version
1.01.0-beta.3.1-test.5. Contents: Checkpoint 13 (NEW-037, NEW-038, PG-025, the shared editor host) and Checkpoint 14 (PG-026,
NEW-039, the window focus correction), on top of Test Build 4. **Test Build 4 (run 48912515205) and Test Builds 1-3 are kept as
fallbacks.** Its native GUI step is the first native evidence for all of this: ui2_test TB5-TB9 on the Mac, including TB7 with
Apple's AUDelay / DLSMusicDevice and the VST3 test plug-ins, the window behaviour checks and their captures (`native-gui`
artifact). A missing ui2_test summary is a finding, not a pass. Windows: as before (NEW-031, its file test, ASIO) - no Windows
package unless its gates pass. No merge to main; no experimental DSP; no format change. Actions: one build; the VST3 test
plug-ins add their build time to each GUI step (kept, review decision 4).

## 7. Test Build 5 owner checklist (draft; only what is new or changed since Test Build 4)

On the Mac, POLAR. Replaces Test Build 4 rows 20-21; the rest of Test Build 4's checklist stands for anything not yet tested.

**Effect plug-in editors (NEW-037, NEW-038)**
1. On an instrument's FX page load an AU into an empty slot. Expected: its editor in the page at once; the slot key shows its
   name; DETACH and EXPAND are there.
2. A second plug-in (a VST3 if you have one) in another slot; click between the slots. Expected: each slot's own editor at once.
3. DETACH. Expected: its own window, centred over Twisted Tracker and in front of it; the page says it is in its own window;
   ATTACH on the key. Typing goes to the plug-in window.
4. Move it, resize it if the plug-in allows, ATTACH. Expected: back in the page, settings as left; the keyboard back with
   Twisted Tracker.
5. DETACH, then close the plug-in window with its red button. Expected: the editor back in the page; DETACH opens it again.
6. DETACH / ATTACH quickly several times while the song plays. Expected: the sound never stops or changes; no empty window.
7. With an editor detached: switch to another app and back (Cmd+Tab); put Twisted Tracker in full screen and DETACH there; if
   you have a second display, move Twisted Tracker onto it and DETACH. Expected: the plug-in window is always with Twisted
   Tracker, in front of it, on the same screen / space.
8. With an editor detached: leave the FX page and come back; replace that plug-in; then load another song. Expected: the window
   stays while you are away; a replacement opens in its window; a new song closes the windows and its own effects appear in
   their pages.
9. A plug-in bigger than the page. Expected: when loaded it opens in its own window; later the page says it is bigger than the
   page and DETACH shows it. Never cut off or stretched.

**Expanded editor view (PG-026)**
10. On the FX page press EXPAND. Expected: the editor gets much more room (the effect chooser, DEFAULTS, LEARN rows and the
    spectrum fold away; BYPASS moves up beside EXPAND); slots, MACROs and SIGNAL PATH stay. A plug-in that was too big may now
    fit. EXPAND again: the page exactly as before.
11. The same on a plug-in instrument's page (EXPAND beside BACK): the rows under the editor fold away, ON moves beside EXPAND;
    EXPAND again: as before.

**Plug-in instruments (PG-025, NEW-039)**
12. Load a plug-in instrument (an AU instrument, and a VST3 if you have one). Expected: its editor in the instrument page at
    once; DETACH / ATTACH as on the FX page; sharp on the Retina screen.
13. If you have an **AUv3** instrument: load it. Expected: "LOADING IN THE BACKGROUND" for a moment, then its editor and sound;
    saving and reopening the song keeps its sound settings.
14. Pick another plug-in instrument in INSTRUMENTS, then back. Expected: each one's own editor at once.
15. Play notes with the editor in the page and detached. Expected: the same sound both ways; Cmd+Alt+A after moving one of its
    knobs offers that knob's automation.
16. KNOBS AND AUTO: LEARN a knob and move a control in the plug-in's window. Expected: the knob learns it; ATTACH brings the
    editor back and folds the rows.

**Reliability**
17. Quit Twisted Tracker with one editor detached and one in a page. Expected: it quits normally.

## 8. Outstanding

- Native validation of everything in Checkpoints 13 and 14 (Test Build 5's GUI step and the owner's checklist).
- An AUv3 instrument natively (the owner); another display (the owner); Retina (the owner).
- Windows: as before (no Windows evidence for these changes).
- GitHub issue #6: linking PG-025 / PG-026 and these corrections needs a GitHub write this environment refuses.
