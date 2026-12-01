# MUTATOR & POLAR: stage UI-1, the design system, components and proposed layout

Branch `gui/mutator-polar` (from `main` at `e9348ec`). Authorised: UI-1 only. Stopped here for visual approval;
UI-2 has not been started.

## What UI-1 adds

| File | What it is |
|---|---|
| `Source/ui/modern/ModernTheme.h/.cpp` | **Design tokens** (one `Tokens` per skin: palette, type faces, radii, spacing unit, materials, state colours, track colours, scale) and **painters**. Every component draws through these and nothing else |
| `Source/ui/modern/ModernControls.h/.cpp` | **Component library** (real `juce::Component`s with live hover, focus, pressed and disabled states, plus `forceState` for the gallery). See the list below |
| `Source/ui/modern/ModernGallery.h/.cpp` | **Component gallery** (a development screen): the component sheet rebuilt with the real components, and a states page |
| `Source/ui/modern/ModernMainPreview.h/.cpp` | **Modern layout policy** (`fitRow`, the regions, the compact rule) and the **proposed main window** rendered with the real components |
| `Resources/fonts/Montserrat-Medium.ttf` | MUTATOR's second weight (the concept's subtitles and labels), from MUTATOR X, under the same OFL as the Bold already shipped |
| `tools/gui_audit/` | `gui_audit <out> gallery` / `layout`: the headless renders behind every image here |

**Components:**
- **Knob:** standard, bipolar, stepped, modulation range with a live dot; small, medium and large.
- **Key:** toggle or momentary; normal, secondary (ON-B) and record kinds.
- **Tab:** POLAR angled, with a lit foot line.
- **HSlider:** with a modulation range.
- **Fader:** recessed channel, dB scale, unity line, metal (POLAR) or matte (MUTATOR) cap.
- **Meter:** segmented, peak hold, amber and hot top segments.
- **Led**, **NumberBox** (− well +), **Dropdown** (a real popup menu), **Spectrum** (bars with peak caps), **Waveform**,
  **Plate** (with a section title), **Text**.

**What is unchanged:**
- No existing source file changed. `CMakeLists.txt` only gains the four new sources and the font.
- The 21 retro skins never reach this code, and nothing is connected to the editor yet.
- No DSP, audio, preset or project-format change. CHOPPAGE is not touched.

## Evidence

All images are real renders by the compiled code (`createComponentSnapshot`, Linux x86_64, release build), at the
concepts' pixel size: 1440 × 940 at 2×.

| Image | What |
|---|---|
| [ui1/compare_components.jpg](ui1/compare_components.jpg) | The component sheet against the gallery's rebuild of it, annotated |
| [ui1/gallery_states.jpg](ui1/gallery_states.jpg) | Every state for both skins:<br>• knobs: normal, hover, focus, turning, disabled, bipolar, stepped, modulated; three sizes<br>• keys: OFF / ON / ON-B / REC / DISABLED × normal, hover, focus, pressed<br>• sliders: normal, hover, dragging, disabled, modulated<br>• faders: normal, hover, moving, disabled, with meters; L / R meters<br>• tabs: on, off, hover, focus<br>• value boxes and dropdowns: normal, focus, disabled<br>• LEDs in the track colours; spectrum and waveform |
| [ui1/compare_main_mutator.jpg](ui1/compare_main_mutator.jpg), [ui1/compare_main_polar.jpg](ui1/compare_main_polar.jpg) | Each concept against the proposed modern main window, annotated |
| `ui1/layout_<skin>_<size>.jpg` | The layout at 1280 × 800, 1440 × 940, 1920 × 1080, 2560 × 1440 and 3840 × 2160 |

## How the owner decisions are met

- **D1 (extra controls), all kept:**
  - The input group (FULL VEL, NOTE-OFFS, CAPTURE) joins the file row, and MIXER the transport row.
  - SHOW ALL sits in the SEQUENCE title, and GRID is a dropdown in the BLOCK title.
  - EDIT ▾ in SEQUENCE holds cut, copy, paste, duplicate and loop selection; MORE ▾ in BLOCK holds delete and
    renumber.
  - EQ/FX joins the instrument keys, and the app's own view switches become tabs.
  - The concept's SAVE MOD, RENDER WAV and EXPORT SAMPLES are the app's own File commands. Its 8 TRK, view NAME,
    HOST PLAY and HOST BPM are not app features and are left out.
  - **Responsive rows:** each row's keys have an order of importance. When a row is too narrow, the least-used keys
    move into its MORE ▾; labels never shrink.
- **D2:**
  - The CPU read-out is in the title, and SEP and master VOL are sliders as in the concept.
  - **The measurement** (implemented in UI-2): the fraction of each block's real-time budget that `processBlock`
    takes. The audio thread reads a steady clock twice per block and stores one atomic float: no lock, no allocation,
    no system call beyond the clock read. The message thread averages it over about a second and shows the peak of
    the last few seconds as well. It is documented in the manual.
  - Its cost on the audio thread will be measured, not assumed.
- **D3:** spectrum bars with white peak caps in each skin's gradient, used when the user has no saved spectrum
  preference.
- **D4:**
  - No waveform strip in the modern layout; it becomes an option.
  - The TRACKS 5-8 panel is gone. In its place: a track read-out under BLK ("1-4 / 8"), the TRK box (cursor to any
    track), and more tracks across as the window widens (4 at 1440, 5 at 3840).
- **D5:** the synth pages are UI-4. Their components (knobs, keys, LEDs, wells, displays, section titles) are the ones
  shown here.
- **D7, sizes:**
  - **Scale:** the layout scales with the window, never below 0.9, so the type stays at least as large as the concept's.
  - **Compact mode:** below the concept's height (1280 × 800), the instrument waveform folds away and the sequence list
    keeps two rows. Nothing is clipped or overlapped.
  - **High-DPI:** checked at 2× (the 1440 renders). Normal DPI is covered by the size renders.
- **D8:** the tokens and components have no Paula-specific dependencies beyond the font data, so they can move into a
  shared module for Twisted-Helix and Crafty-Synth at UI-6. Nothing in those repositories was touched.

## Remaining discrepancies (open for review)

**Component sheet**
1. **MUTATOR knob caps:** the concept's inner glow is broader and softer, and its ridges coarser.
2. **POLAR knobs:** the concept's cyan arc is slightly thicker relative to the dome.
3. **The REC key's ● dot** is a touch larger than the concept's.
4. **Track tiles:** the concept's hex text is slightly brighter.
5. **MUTATOR wordmark:** renders a little larger than the concept's.

**Main window**
6. **The instrument list** has less height than the concept's, because of the extra EQ/FX key in its row. POLAR's
   list text is therefore smaller than the concept's (about 17 px against 22). Options for UI-2:
   - move NAME / CLEAR into a menu, which keeps the full list height;
   - or accept the smaller list.
7. **The spectrum** is a real analysis of a test signal (bass-heavy), so its outline differs from the concept's
   illustration. In UI-2 it shows the app's own analysis.
8. **The pattern rows are demo data** drawn by the preview. UI-2 draws the real pattern editor in this style.
9. **Compact mode:** at 1280 × 800 the ▲ ▼ / CLONE row is shorter than the other rows (24 px).
10. **The LUNARIS 2 reference has still not arrived.** It was not attached to the latest message, and the earlier
    directive's images are the component sheet and app screenshots. POLAR's materials, shadows and depth are
    therefore taken from the POLAR concept and the component sheet only.

## Source commit

This report and the code are in the commit that adds them on `gui/mutator-polar`. The UI-0 audit is `097a496`.
