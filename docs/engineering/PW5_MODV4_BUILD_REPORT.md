# PW.5 + Modulation V4 — consolidated Mac build `1.01.0-beta.3.1-pw.5` (24 Dec 2026)

Owner authorisation: "PAULA — CONSOLIDATED PW.5 + MODULATION V4 MAC BUILD AUTHORISATION" (24 Dec 2026, 09:14). One Mac-only
studio-testing candidate from the latest `pw/mod-v4`. It contains PW.5 C01-C11, MOD-V4 A-D with M-5, items 21, 24, 27 and 45,
NEW-066, and every PW feature approved before it. It is not merged into a release branch and nothing is published. PW.3 (run
51194705217) and PW.4 (run 51349989728) stay as the fallbacks.

## 1. The build

| | |
|---|---|
| Version | `1.01.0-beta.3.1-pw.5` (label `beta.3.1-pw.5`) |
| Source | `pw/mod-v4` at `fb2bc12` (pinned; code `055cbe6`) |
| Build branch / commit | `integration/pw5-mac` at `14e706f` (the label commit alone on top of the source; `[mac only]`) |
| Run | [51568794160](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51568794160) (started 24 Dec 2026 10:47 UTC; macOS only - the Windows job skipped by `[mac only]`) |
| Artifacts | **None.** The run failed its engine gate (s7), so the app was not signed, packaged or put in a disk image. PW.4 and PW.3 remain the builds you can test. |
| **Replacement run** (owner-authorised after the NEW-069 review, s7A) | [51600291308](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51600291308), `integration/pw5-mac-r2` at `1032bd0` (the label commit alone on source `pw/mod-v4` `ffdf591`; the app's code as `055cbe6`, plus the test and workflow change `de05d0a`); started 24 Dec 2026 14:02 UTC; results in s7B |

## 2. M-5: the V4 interface is POLAR's default (done before the build, as the authorisation asked)

- **The dock is fixed** along the bottom of the focused **EDIT** page (a built-in synth) and the **FX** pages (an instrument's
  inserts). The SEQUENCE, BLOCK and INSTRUMENTS panels are hidden while those pages are open and come back when you leave.
  Five LFOs and four ENVs per instrument. There is no SHOW / HIDE THE MODULATION DOCK any more.
- **The instrument's EQ page keeps the panels.** The approved plan names EDIT and FX. EQ points are still mapped from
  their right-click.
- **The instrument and effect designs are kept.** The effect's own page, macros and signal path are unchanged; the dock takes the
  bottom. A complex effect's knobs shrink with the window there. VAST is ~9 units at 1440 x 940, against 9.6 beside the panels; DIMENSION
  is 19. The last-resort size now fits the rows the effect really needs. Before, it shrank every cell for the full-size rows and
  left rows empty (6.4 units).
- **MIXER MODULATION is its own page.** It opens from the MODULATION page's **MIXER MODULATION** key, or from a mixer control's
  right-click **OPEN MIXER MODULATION**. **CLOSE** in the dock goes back. The normal mixer has no dock, and its fader travel is as before.
- **Right-click mapping and the ring**, the **project-wide overview** (OVERVIEW: THE BANKS), **floating VST / AU editors only**, and
  **hosted parameter LEARN / MAP / AUTOMATE** are as packages B-D delivered them.
- **The legacy sources stay reachable through SONG MODULATORS (the MODULATION page).** The TB6 device section is folded away by
  default, so it no longer clutters the effect page. Its code is kept until the owner retires it.
  - The MODULATION page still lists and edits all 32 song modulators.
  - A new key, **ALL SETTINGS...**, opens the effect a song modulator moves with the TB6 section on that modulator, in the dock's
    place. It carries PHASE, OFFSET, DELAY, FADE, SYNC, the trigger, UNIPOLAR, DRAWN waves, MSEG, WHOSE NOTES and D8 links. The
    section folds again when you leave the page.
  - A knob's right-click still offers the song's modulators (MOVES IT TOO / STOPS MOVING IT, EDIT MOD n). It no longer offers
    A NEW ... MOVES IT.
  - A TREMOLO's GATE keeps its steps on its page, alone.
- Files: `Source/PluginEditor.*`, `Source/ui/BankEdit.*`, `Source/ui/BankDock.*`, `Source/ui/MixerPage.*`,
  `Source/ui/DeviceModPanel.*`, `Source/ui/ModPage.*`, `Source/ui/EqGraph.cpp`.
- Register: IA-086. Before / after screenshots: `m5_before_*` / `m5_after_*` (EDIT, FX VAST / DIMENSION, EQ / FX, the mixer,
  SONG MODULATORS at 1440 x 940 and 2056 x 1224) and `m5_all_settings_1440.png`.

## 3. Defects found in this preflight and corrected (registered)

- **NEW-067 (H): MAP MODULATION on a hosted plug-in instrument's parameter moved nothing.** The new native check found it on
  Linux with the real VST3 test synth. The synth's GAIN stayed at 0.900 while LFO 1 was mapped; the effect's GAIN moved 0-1.
  - Cause: the player skipped synths that can't report their own setting, and package C then offered mapping on them.
  - Fix: the offset now carries the route's picked value; a hosted synth swings from it and returns to it when unmapped.
  - Built-in synths are unchanged (modgolden and heritage unchanged).
  - EngineTest `modbank` part 5 had asserted the skip. Its failing run is kept
    (evidence/pw5_build_2026-12-24/modbank_part5_before_hosted_instrument_fix.log), and it now asserts exact values.
- **NEW-068 (M): bank routes on a plug-in parameter swung from 0.5, not the value the parameter had when mapped.** Corrected for
  MAP MODULATION and the ring drag, matching the MODULATION page's routes.
- **Test fixture (NEW-043 kind):** on X, a plug-in window made again lands offset by the window manager's frame (1 x 20 px). The
  check moves the window 97 x 71 px and allows only the frame on Linux. It is exact on the Mac and Windows.

## 4. Validation before the build (Linux; never native validation)

| Suite | Result | Notes |
|---|---|---|
| ui2_test, complete, idle | **2006 / 2006 PASSED** | evidence/pw5_build_2026-12-24/ui2_test_linux_full_2006.txt. The run before the fixes (50 failed, then 25) is kept beside it |
| ctest (all suites, idle) | **43 / 43 passed** (1132 s) | evidence/pw5_build_2026-12-24/ctest_linux_43.txt |
| heritage renders | 152 / 152 unchanged (largest difference 0) | |
| file tests | ALL PASSED, incl. **COMPAT-031** | older projects, s6 |
| engine groups | modgolden, modbank, modv4dsp, modlinks, modbuffers, notemute, instworkflow: 0 failed | |
| clang check of the changed files | 10 / 10 clean | PluginEditor, BankEdit, BankDock, MixerPage, DeviceModPanel, ModPage, EqGraph, Player, Modulation, Mixer |

**The three GUI failures from the changed context menus (item 24's run) are resolved.** patternLanes now expects the 16
answers and checks TRIPLETS... and MUTE / UNMUTE by name. The complete suite then ran: 2006 / 2006.

**How the layout tests changed (no threshold weakened, nothing disabled; automated coverage grew from 1978 to 2006):**
- The tests of the new default were rewritten to check it. U (PG-021) checks the EQ page beside the panels and the inserts'
  pages focused above the dock. TB11 checks the effect's page above the dock. modv4Map checks the fixed dock with no SHOW / HIDE, the
  normal mixer without a dock, and MIXER MODULATION opening and closing.
- Tests of code still in the product run where that code is reached:
  - item 1's every effect x every tab x 5 sizes now runs with the section opened from SONG MODULATORS (175 layouts per size), plus the
    plain V4 default (25 per size) and the earlier layout at 1440 x 940;
  - TB14 (the TB6 section), item 33, D8 and item 32's AUTO run in the earlier layout, which they were written for;
  - new M-5 checks cover the default and SONG MODULATORS' access to the same modulators (list, edit, ALL SETTINGS, an MSEG made
    there, folded again).
- The historical plug-in editor sections (TB6, TB9, TB7 native, NEW-041) run in their historical presentation and layout. They
  check the code they were written for; the real VST3 test plug-ins and Apple's AU checks are untouched.
- **New native section TB7F**: the product's floating presentation on the real plug-ins. Details are in s5.

## 5. Native validation this build carries (the owner's "not just the historical embedded editor")

TB7F (`nativeFloating`) runs in the native GUI step on the VST3 test FX and synth (both platforms) and on Apple's AUDelay and DLS
synth (the Mac). It checks:
1. the editor in its own window at once, not in the page, at its own size, unscaled, in front of the app (the native view inside it
   on the Mac / Windows);
2. closed with its close key and reopened with OPEN PLUG-IN WINDOW: the same processor, with its value kept;
3. the parameter list complete, and LEARN from a control moved in its window;
4. MAP MODULATION by the parameter's ID, one undo step, found again when renumbered, and the parameter moving while the song plays;
5. AUTOMATE: the lane carries the ID and plays into the plug-in (0.700 for 0.700).

Linux, as a functional run only: 8 / 8 on the VST3 pair (after NEW-067's fix). The Mac result is in s7B.

## 6. Older projects keep their settings and playback

- **COMPAT-031 (new):** the five beta fixtures and the frozen v37 file are read by this build and written again.
  - Each stays v37, so earlier builds still open it, with the same song data byte for byte.
  - Each plays the same after reopening, built-in synths included (every one sounds; plug-in instruments can't be hosted there).
  - No instrument or mixer bank is switched on.
- **Against PW.3 (the owner's fallback build):** the same six projects rendered by PW.3's source (`d83f759`) and by this build's
  (`fb2bc12`) are **bit-identical**. Each render is 8.5 s with built-in synths, on the same machine, compiler and CPU, the only place a
  bit-exact judgement holds (evidence/pw5_build_2026-12-24/older_projects_pw3_vs_pw5_renders.txt).
- **Against output written by earlier code:** the 152 heritage renders, the legacy FX renders and the modulation golden trace
  (modgolden) are unchanged.
- COMPAT-001-030 keep every newer format gated: a song is written at a new version only when it uses the new data.
- Under the new default, an older song's 32 song modulators are listed and edited on SONG MODULATORS and opened with ALL
  SETTINGS (TB14's M-5 checks use such a song). Each instrument's bank starts empty.

## 7. Native results

**Run 51568794160 FAILED at its engine gate. No DMG was made.** Evidence: evidence/pw5_build_2026-12-24/native_run51568794160/.

| Step | Result |
|---|---|
| Build (macOS universal) | passed |
| Engine tests (`ctest -L engine`) | **19 / 20 suites passed; engine.all FAILED on one check** - EngineTest.cpp:16650, C03's "instrument OUT to -INF: silent once settled (largest sample 1.6e-08)". heritage.baseline, beta.journeys, files.robustness, app.* and the rest passed |
| Lock profile (`ctest -L profile`) | **14 / 14 passed**, profile.modbank included; full output kept (lock_profile_full.txt) |
| Sign / check the app starts / package / disk image | **NOT RUN** (skipped after the failure) |
| Native GUI checks (ui2_test, TB7 and TB7F) | **NOT RUN** (skipped), so there is no `N / N PASSED` summary. The floating presentation, LEARN and automation on the Mac are not natively validated yet |
| Windows | skipped by `[mac only]` (not part of this build) |

**The failure, investigated (NEW-069):**
- **The figure is reproduced exactly on Linux** with clang `-mfma -ffp-contract=on` (FMA contraction, Apple clang's default): 1.6e-08. GCC leaves 0, which is why Linux passed.
- **Cause.** On a sample voice, OUT is a level inside the Amiga band-limited steps. Their held level is the running sum of every
  change, so the glide's small steps leave a float rounding there. This is the C03 residue the PW.5 report already states for VOL 0
  (-153 dBFS, bounded at -140 dBFS).
- **What is exact.** The faders, and OUT on an instrument's own bus, are exactly 0 with FMA too.
- **Impact:** -156 dBFS while the note lasts, inaudible. Not a fault in OUT, and nothing was mis-built.
- **Options for the owner:**
  - **A.** Bound the voices' case like VOL 0 (-140 dBFS, printed) and add an exact-zero check for OUT on a bus. This is a threshold
    change, so it is not applied. It is verified on both Linux builds: NEW069_PROPOSED_TEST_CORRECTION.diff.
  - **B.** Snap the held level in the band-limited steps. That changes the heritage path, so it needs ChatGPT's DSP review and your approval.
- **A corrected rebuild** is one more Mac run (~55-60 min) and needs your authorisation. The failed run is not repeated without it.

## 7A. The review and the replacement build's preflight (24 Dec 2026)

The owner, with ChatGPT's independent review, approved option A (docs/tasks/PW5_BUILD_FAILURE_REVIEW_2026-12-24.md). Applied
in `de05d0a`, test only:
- **The -140 dBFS bound covers only the band-limited sample voice path.** OUT -> -INF now has two checks: on an instrument's bus it
  must be exactly 0 (new), and on its voices the steps' residue must be at most -140 dBFS (printed). The track and master faders
  keep exact zero.
- **Planted controls show a real residual is still rejected.** OUT at -59 dB leaves 4.5e-04, which is rejected. The settled -INF
  render with a -134 dBFS offset planted in it is rejected. The -INF render itself is accepted.
- **No change to the production engine or heritage DSP, and no test disabled.**

**Preflight (Linux; never native validation):**

| Build | Result |
|---|---|
| GCC (the usual Linux build) | gainglide 0 failed; `engine.all` passed; the voices' -INF residue is 0 here |
| Clang `-mfma -ffp-contract=on` (Apple's rounding) | **`ctest -L engine` 20 / 20**, the Mac gate's own set; the voices' residue is 1.6e-08 (accepted), the planted controls are rejected; heritage baseline unchanged (largest difference 8.94e-08) |

Evidence: fma_preflight_ctest_engine_20.txt, fma_preflight_gainglide_optionA.txt, gcc_preflight_gainglide_optionA.txt.

**The exact-zero audit of the new glide and modulation work:**
- **Engine.** The new checks hold 13 exact float comparisons: gainglide 3, modbank 4, instworkflow 7 and modlinks 1, with the
  rest of the new groups holding none. All of them passed natively on the Mac in run 51568794160 except NEW-069's, and all pass
  under Clang / FMA. They compare renders of the same code path, or silence made by an exact zero gain.
- **GUI.** The new sections compare audio values with tolerances. Their exact comparisons are on stored settings (outDb set or
  undone, a box value rounded with `roundToInt`).
- **Result: no other defect found, and no unrelated threshold changed.**

**The workflow change (`.github/workflows/build.yml`, applied under your direction; the diff in short):**
```
       - name: Build
+        id: build
 ...
       - name: Native GUI checks            (macOS, and the same on Windows)
+        if: ${{ !cancelled() && steps.build.outcome == 'success' }}
 ...
+          if [ "${{ job.status }}" != "success" ]; then echo "::warning title=Native GUI checks (macOS): diagnostic only::..."; 
+            echo "**Native GUI checks (macOS): DIAGNOSTIC ONLY - an earlier gate failed; this run is not a validated candidate**" >> "$GITHUB_STEP_SUMMARY"; fi
```
Signing, packaging, the DMG and the job's failure status are unchanged. A run with a failed gate still fails and makes no package.

**Permanent requirement:** Clang / FMA preflight for audio-engine changes (GOVERNANCE permanent policy 9; CLAUDE.md standing rules).

## 7B. The replacement run's native results (run 51600291308)

**The macOS engine and profile gates passed, and the DMG was made. The native GUI gate failed on one check (2024 / 2025), so this
is not a validated candidate.** Evidence: evidence/pw5_build_2026-12-24/native_run51600291308/.

| Step | Result |
|---|---|
| Build (macOS universal) | passed |
| Engine tests (`ctest -L engine`) | **20 / 20 passed** - NEW-069's corrected check included |
| Lock profile (`ctest -L profile`) | **14 / 14 passed**; full output kept (lock_profile_full.txt) |
| Sign (and notarise) / check the app starts | passed |
| Package / disk image | passed: **TwistedTracker-macOS** (56.8 MB) and **TwistedTracker-macOS-DMG** (60.3 MB), kept until 24 Mar 2027 |
| Native GUI checks (ui2_test) | **FAILED: 2024 / 2025** - the `N / N PASSED` summary printed, exit status 1 |
| Windows | skipped by `[mac only]` |

- **The one failure is NEW-070** (modv4Floating, M-9, with the in-process test plug-in): "OPEN brings it back where it was NO".
  "Closed by hand it stays closed" and "the plug-in never made again" both passed.
  - The positions it printed are in the native-gui-macos artifact's ui2_test.txt, which this session can't download (the proxy
    refuses artifact downloads). It doesn't fail on Linux at 2600 x 1600, 1920 x 1080 or 1280 x 800.
  - **Explanation 1, a fixture fault:** the test moves the window itself, and the host keeps a reopened window inside the
    display's usable area.
  - **Explanation 2, a product drift:** the window reopens offset by the macOS title bar.
  - **Neither is confirmed.** The check now puts the positions and the display area in its own line, so a future log carries them.
- **No other check failed**, so none of TB7F's checks on the real VST3 / AU plug-ins failed (the floating editor, close and reopen with
  the processor kept, the parameter list, LEARN, MAP by ID, AUTOMATE). Which of them ran on each plug-in, and any NOT RUN line (e.g. a
  plug-in with no automatable parameter), is listed only in the artifact's ui2_test.txt.
- **Links:** [the run](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51600291308) · artifacts on the run page
  (TwistedTracker-macOS-DMG, TwistedTracker-macOS, engine-tests-macos, native-gui-macos). No artifact was downloaded or opened in
  this session.

## 8. C01 / C02 and NEW-065

- **C01 (dropouts, double hits): still open.** It isn't reproduced, and the diagnostic (DELAY CHANGES WHILE PLAYING) is in this build. Owner confirmation is needed.
- **C02 (key latency):** the correction is in (DIRECT keys no longer wait for the returns). DIRECT AUDITION and STUDIO / PERFORMANCE are
  kept. **The default audition routing is unchanged** (keys go through the selected track's effects). Nothing bypasses effects
  unless you choose DIRECT AUDITION.
- **NEW-065** (8CH GRIT's -36 dB through a muted group) stays a separate heritage decision, not changed.

## 9. Owner testing — only what is new or changed since PW.4

### What's new

- **Modulation V4 as the default:** banks on every instrument (LFO 1-5, ENV 1-4) and the mixer's own; the dock fixed on EDIT and FX;
  right-click MAP MODULATION; the ring; PREVIEW; MIXER MODULATION; the overview; SONG MODULATORS with ALL SETTINGS.
- **Plug-ins:** floating editors only; the parameter list with SEARCH, LEARN, MAP MODULATION and AUTOMATE; mappings and lanes
  remember the parameter by its ID. A plug-in instrument's mapped parameter now moves (NEW-067).
- **PW.5 corrections C02-C11, and C01's diagnostic.**
- **Item 21** keys K1-K10, **item 24** note mute, **item 27** TRIPLETS on selected notes, **item 45** BUGS & REQUESTS.
- **NEW-066:** OUT reads 0.0 DB at unity on the Mac.

### Checklist

| # | Do this | Expected |
|---|---|---|
| 1 | Open an older song. Instrument 01 → **FX**, open an insert | The page is focused: no sequence, block or instrument list. The dock along the bottom shows instrument 01's bank, empty. The song plays as in PW.4 |
| 2 | Same song: **MIXER** → **MODULATION** page | Every song modulator is listed as before. A modulator on an effect shows **ALL SETTINGS...** |
| 3 | **ALL SETTINGS...** on that modulator | Its effect's page opens with the TB6 section on that modulator (PHASE ... DRAWN, MSEG, the trigger), in the dock's place. Leave the page and come back: the section is folded, the dock is back |
| 4 | An effect knob: right-click → **MAP MODULATION... → LFO 1** | It maps in one undo step, the knob shows its reach and the dock lights LFO 1 |
| 5 | With **LFO 2** picked in the dock, drag a knob's outer ring, then its centre | The ring changes LFO 2's depth; the centre changes the value |
| 6 | Song stopped: **PREVIEW** in the dock | The markers move, with no sound |
| 7 | A built-in synth (e.g. SUB): **EDIT**, map a control | Only the synth's editor is above the dock. A mode or switch never offers MAP |
| 8 | The instrument's **EQ** page | Beside the panels, no dock. Right-click an EQ point: MAP MODULATION |
| 9 | **MODULATION** page → **MIXER MODULATION** | The strips with the mixer's bank under them. **CLOSE** goes back to the plain mixer, where the faders are as long as before |
| 10 | **OVERVIEW: THE BANKS**, then **OPEN** on a bank | Every bank that moves something is listed. OPEN goes to its page with its dock |
| 11 | Load an AU / VST3 effect | Its own window at its own size, in front. No ATTACH / DETACH / EXPAND |
| 12 | Move the window, close it, leave the page, come back, press **OPEN PLUG-IN WINDOW** | Closed stays closed. It reopens where it was, with its settings |
| 13 | **LEARN**, then move a knob in the plug-in's window | That parameter is picked in the list |
| 14 | Right-click it → **MAP MODULATION → LFO 1**, play | The plug-in's control moves (marked M). It swings round where it was when you mapped it |
| 15 | Right-click it → **AUTOMATE**, draw an envelope, play | The control follows the envelope |
| 16 | Repeat 11-15 on a **plug-in instrument** | The same. A mapped instrument parameter now moves (NEW-067) |
| 17 | Save, close, reopen | Every mapping, depth, envelope and plug-in parameter is as it was |
| 18 | A TREMOLO with its GATE on | Its GATE STEPS on its page, alone. A step click works (one undo step) |
| 19 | C02: a project with a late plug-in on a return. Right-click **EDIT** → **KEYS: ... (CHANGE TO: DIRECT AUDITION)**, play keys | DIRECT keys sound at once, not waiting for the return. Through the track (the default) still waits the track's compensation, by design |
| 20 | C03-C11 | As PW5_CORRECTION_PACKAGE_REPORT.md s1, one test each (levels glide, MONITOR, list OUT, KEEP / CLEAR / CANCEL on load, Cmd-click cloning, FX entry, FX column selection, SELECT ALL MATCHING, focus) |
| 21 | Item 21: Cmd+L with a marked loop, and the other K-keys | As PW_WP1_REMAINDER_REPORT.md |
| 22 | Item 24: highlight notes → **MUTE / UNMUTE THE NOTES** (Cmd+Shift+U), play, save, reopen | Dimmed and struck. Silent, with their effect commands. Kept on reopening |
| 23 | Item 27: select notes → **TRIPLETS...** | Spaced as triplets (Mxx), one undo step |
| 24 | Item 45: notebook **BUGS & REQUESTS**: + BUG, CAPTURE, paste an image (Cmd+V), **EXPORT FEEDBACK ZIP** | The entry has its images. The ZIP holds the text and images |
| 25 | Instrument OUT at 0 dB (NEW-066) | It reads **0.0 DB** |

### If a dropout, double hit or slow audition happens (C01 / C02 evidence)

1. **Note it straight away.** Note the time, the song, the position (block and line), the instrument and track, and what you
   heard (a gap, a doubled hit, a late key). Then save the song (SAVE AS, a new name).
2. **The DIAGNOSTIC page.** Right-click **▶ SONG**, choose **DIAGNOSTIC: TIMING AND LATENCY...**, and take a screenshot. The lines that
   matter: TRANSITIONS (**DELAY CHANGES WHILE PLAYING: PAUSES / SKIPS** - a pause is a gap you'd hear), LOAD and MISSED DEADLINES,
   DELAY COMPENSATION, and the device's latency and buffer.
3. **The diagnostics report.** Use the **Help** menu → **Save Diagnostics Report...**; a text file lands on the desktop (dropouts,
   the audio device, the log).
4. **Keys that feel late:** right-click **EDIT**. The KEYS line says whether keys go through the track's effects or DIRECT.
   Try DIRECT AUDITION and PERFORMANCE mode (right-click ▶ SONG → MODE). Note what changes. The default stays as it is unless you
   change it.
5. **Send it in one place:** notebook → **BUGS & REQUESTS** → **+ BUG**. Describe it, **CAPTURE** the screen or paste the DIAGNOSTIC
   screenshot (Cmd+V), and **ADD IMAGE** for anything else. Then **EXPORT FEEDBACK ZIP**, and send the ZIP with the diagnostics report
   and the saved song.

## 10. Outstanding (nothing closed by this build; owner confirmation is mandatory for every item)

- C01 open (diagnostic in), NEW-065 (heritage decision), NEW-064 (with C01).
- Partition-independent modulation timing: a documented follow-up (DSP_LAB_SUBMISSION_MOD_V4.md item 4).
- The D7 per-track triplet grid (item 27): OUTSTANDING. Also item 21 F1, item 48's random / preview, PW-WP3 (Beta 6), item 25.
- The focused FX page's knob size for complex effects with the dock (s2): for owner testing, with no change proposed until then.
- Retiring the TB6 section's code (kept behind SONG MODULATORS' ALL SETTINGS and the earlier layout) is the owner's later call.
- NEW-067 / NEW-068: corrected, awaiting the owner's confirmation; NEW-069 corrected and confirmed by the Mac engine gate (20 / 20).
- NEW-070: the reopen position on the Mac - classification open (s7B).
