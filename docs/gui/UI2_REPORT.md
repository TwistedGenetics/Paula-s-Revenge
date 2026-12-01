# MUTATOR & POLAR — UI-2 report: the approved design in the running application

Branch `gui/mutator-polar`. Built on UI-1 (044abe9). Not merged to `main`. No DSP, CHOPPAGE, file-format or DSP-Lab
changes. **Stopped at the UI-2 acceptance checkpoint; UI-3 has not started.**

## 1. What was done

**UI-1 archived.** The accepted renders are in `docs/gui/accepted/ui1/`, with `SHA256SUMS`:
- the component gallery and its states;
- both layouts at all five sizes.

These are the permanent visual acceptance references.

**The main window is built from the application's own controls.** Under MUTATOR and POLAR, the main window uses the
UI-1 layout (`Source/EditorModern.cpp`). Every key is the existing control with its existing callback. Only placement
and drawing change. So these are untouched:
- the commands;
- the keyboard;
- undo;
- the saved state.

**How the modern drawing is switched on.** The main-window controls carry a `prvModern` property. Their painters
(PixButton, NumberBox, PixSlider, PixList, PixLabel, FoldBar, WaveView, Spectrum, OutputMeter, PatternEditor) take the
modern path only when two things are both true:
- the skin is MUTATOR or POLAR;
- the property is set.

The other 21 skins run the unchanged retro code. The other pages (mixer, params, synths…) keep their current drawing
until UI-3 to UI-5.

| Requirement | How it is met |
|---|---|
| Controls connected | All 43 window keys, the value boxes and the sliders are the existing controls. Tests: section A. |
| Real tracker pattern | The real PatternEditor draws the approved style: <br>• track keys with LED, name, M / S, AUTO / pan bar and a lit foot <br>• BLK and a page read-out <br>• segmented VU per track <br>• cursor row band and lit cell outline (red in EDIT) <br>• mono cells in track colours <br>The same cell geometry drives mouse hits. M mutes, S solos, the pan bar pans, a click on a cell moves the cursor, and the page read-out shows the next page of tracks. |
| Spectrum and meters | Driven by the existing FFT, at 104 bands, gathered into bars at the approved bar width. <br>• Bars with peak caps are the default (D3). LINE is available from the spectrum's right-click menu. <br>• A colour picked earlier is still used. <br>• L / R and the pattern VU read the player's real levels. |
| Responsive layout | UI-1's rules: <br>• the approved scale (fit to 1440 × 940, 0.9–3.0); A− / A+ still zoom (±6 % a step) <br>• rows overflow into MORE ▾ in priority order (file row: EXPORT SAMPLES, SAVE MOD, RENDER WAV first) <br>• 4–8 tracks by width <br>• the compact rule at 1280 × 800 <br>• lists gain rows as the window grows <br>Minimum window 1280 × 800 (D7); retro skins keep 1000 × 640. |
| Keyboard and workflows | Unchanged code paths. Section D runs 26 key presses under WORKBENCH, DARK, MUTATOR and POLAR, and the results are identical. |
| SEP / VOL sliders | Shown in the sepRow with name and value. They drive `stereoSep` and `master` exactly as the hidden sliders did. |
| CPU read-out | See §3. |
| NAME / CLEAR | In the instrument panel's MORE ▾ menu. Also moved: <br>• the sequence's CUT / COPY / PASTE / DUPLICATE / LOOP SELECTION into EDIT ▾ <br>• the block panel's DEL / NUM − / NUM + into MORE ▾ <br>All of them keep their commands and shortcuts. |
| New keys | ☰ (command palette), SAVE MOD, RENDER WAV, EXPORT SAMPLES, MORE ▾, and TRK (the cursor's track; it reaches every track, D4). |

## 2. UI-1 discrepancies resolved

| UI1_REPORT item | Resolution |
|---|---|
| 1 MUTATOR knob caps | Broader, softer inner glow. 36 coarser ridges (was 48). |
| 2 POLAR knob arc | Value arc 0.045 d (was 0.035 d). |
| 3 REC dot | Drawn at 72 % of the label size. |
| 4 Track tile hex text | White. |
| 5 MUTATOR wordmark | 31 px (was 33). |
| 6 Instrument list height | NAME / CLEAR moved to MORE ▾. The list keeps its rows. |
| 7 / 8 Spectrum and pattern were illustrations | They now show the application's real analysis and real pattern. |
| 9 Compact ▲▼ row short | Both button rows share one height at every size. |
| 10 LUNARIS 2 reference | **Still not received** (see §6). |

The new gallery is in `docs/gui/ui2/gallery_sheet.png` and `gallery_states.png`.

## 3. CPU read-out (D2)

**What it shows.** The share of each audio callback's time budget that `processBlock` used, averaged over about a
second. Colours:
- muted below 70 %;
- amber from 70 %;
- red from 90 %.

It shows `CPU --` when no audio device is running.

**Where it comes from.** It reads DIAGNOSTICS' existing per-block measurement (`Diagnostics::avgLoad`, two clock reads
already in `processBlock`). **The audio thread does nothing new.** `PluginProcessor.cpp`'s only change is the
`modernScopes` state property.

**Cost on the message thread:**
- 3–4 ns to read;
- about 12 µs to draw;
- polled 7.5 times a second and repainted only when the figure changes.

## 4. Evidence

**Running-application screenshots** of both skins at the five sizes are in `docs/gui/ui2/app/`:
- 1280×800, 1440×940, 1920×1080, 2560×1440 and 3840×2160;
- plus 1440×940 at 2×.

The song is mock data, played for real so the meters and spectrum carry real analysis.

**Comparisons against the accepted UI-1 renders** are in `docs/gui/ui2/compare/<skin>_<size>.jpg`: the accepted render
on the left, the application on the right, at all ten skin/size pairs.

**Remaining visible differences.** Most come from real data rather than the design:
- **Data:** the pattern shows the song's real lines, the spectrum is its real analysis, and the status line shows the
  app's real messages (the render showed "SONG PLAY · LOOP 2 · POS").
- **Undo state:** UNDO / REDO are dimmed when there is nothing to undo.
- **Track page:** at 1440 the pattern begins at line 000, because the cursor is there.
- **▲ ● ▼ column:** the pattern keeps its narrow column for paging the view and the + track key. These existing
  functions are not in the render.
- **Header gap:** the pattern rows start right under the headers. The render left a small gap.

**The 21 retro skins are unchanged.** All 21 skins were rendered at six sizes, by the UI-1 build (044abe9) and by this
one, with the window still. **126 screenshots, 0 pixels differ** (`docs/gui/ui2/retro_skins_unchanged.txt`,
`tools/gui_audit/compare_retro.py`).

**Acceptance tests.** `tools/gui_audit/ui2_test.cpp` passed **120 / 120**. The output is in
`docs/gui/ui2/ui2_test.txt`.

- **A. Controls.** Both skins:
  - every window key is modern, wired and reachable;
  - transport, BPM / OCT / STEP, TRK, SEP / VOL;
  - the moved menus;
  - M / S / pan / page read-out / cell clicks;
  - spectrum, L / R and VU carrying real levels;
  - the skin tab opens the skin menu instead of dropping back to WORKBENCH.
- **B. Resizing.** 12 sizes from 1280×800 to 3840×2160 in both skins. At every size:
  - no control is outside the window, overlapping another, or empty;
  - the pattern shows at least 8 rows, and each list at least 2;
  - A− / A+ work, and the minimum is 1280×800.

  WORKBENCH keeps its own layout, its own controls and its 1000×640 minimum.
- **C. High-DPI.** Both skins drawn at 1×, 1.5×, 2× and 3× (`dpi3x_*.png`). The layout is in logical pixels, and the
  text and lines are drawn as vectors.
- **D. Keyboard.** 26 shortcuts give identical results in all four skins (cursor, edit, notes, undo / redo, octave,
  play / stop, help, palette).
- **E. GUI performance.** On this cloud VM with software rendering, compare the skins with each other rather than
  reading the absolute times. The 60 Hz tick costs the same in every skin.

  | Window | WORKBENCH | DARK | MUTATOR | POLAR | 60 Hz tick (incl. 2 audio blocks) |
  |---|---|---|---|---|---|
  | 1440×940 | 3.0 ms | 3.2 ms | 5.9 ms | 5.4 ms | 0.57–0.62 ms |
  | 3840×2160 | 11.1 ms | 11.0 ms | 23.1 ms | 19.3 ms | 0.60–0.64 ms |

  The times are for a whole-window paint, which only happens on a resize or skin change. Per frame, only the pattern,
  the meters and the spectrum repaint.

  The first build painted 25 / 63 ms. Two changes brought it down:
  - the static background, the keys and the panels are now cached as images;
  - the instrument waveform's glow is lighter.

  The check (within 3× the retro skins) was set before measuring and was not changed.
- **F. Audio thread.** For two seconds each, `processBlock` ran flat out while the window painted continuously, in
  WORKBENCH and in MUTATOR. Results:
  - the longest lock wait was **0.000 ms** in both;
  - the longest block was 4.5 ms against a 10 ms budget. This VM shares cores, so the paint competes for CPU.

## 5. Compatibility

- **Songs and presets:** no change to any file format.
- **Plug-in state:** one new property, `modernScopes` (default off; older versions ignore it).
- **Prefs:** one new key, `spectrumBars` (default on).
- **Scopes (D4):** the modern layout has its own scopes setting, off at first, while the retro skins keep theirs. VIEW >
  TRACK SCOPES switches the one for the layout in use.
- **BIG VIEW:** keeps its meaning (4 tracks, large) and its saved value.

## 6. For the owner's decision

1. **BIG VIEW is on by default** (the app's existing default). In the modern layout that means 4 tracks at every width.
   The accepted renders, and these screenshots, have BIG VIEW off: tracks by width, up to 5 at 1920 and wider. Should
   BIG VIEW start off under MUTATOR / POLAR? Saved values would be kept either way.
2. **LUNARIS 2 has still not arrived.** POLAR's materials come from the POLAR concept and the component sheet only.
   Please attach it again if it should still be used.
3. **The status read-out** shows the app's messages (help, last action). The render's "SONG PLAY · LOOP 2 · POS 006/012"
   composite does not exist in the app yet. It could be added as the idle message, which would be a small change.
4. **Other pages** (mixer, params, synths, sample editor, dialogs) still use the e9348ec drawing inside the modern
   window, as planned for UI-3 to UI-5.

## 7. Files

| Area | Files |
|---|---|
| New | `Source/EditorModern.cpp`, `tools/gui_audit/ui2_test.cpp`, `make_ui2.py`, `compare_retro.py`, `docs/gui/accepted/ui1/*`, `docs/gui/ui2/*` |
| Changed | `PluginEditor.*` (the modern path beside the untouched retro layout), `PatternEditor.*`, `Panels.*`, `Widgets.*`, `Spectrum.*`, `modern/ModernTheme.*`, `modern/ModernGallery.cpp`, `PluginProcessor.*` (one state property), `CMakeLists.txt`, `tools/gui_audit/*` |
