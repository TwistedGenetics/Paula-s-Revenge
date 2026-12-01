# MUTATOR & POLAR: stage UI-0 visual discrepancy audit

Branch `gui/mutator-polar`, from `main` at `e9348ec` (the commit that added both skins). This stage contains no
implementation: it is the audit, the explanation and the proposal that the owner's *Mandatory Visual Fidelity Correction
Programme* (section 16) asks for before any further GUI code. It stops here for review.

## 1. The authoritative references

The three original concepts were embedded in the build-prompt doc
(*Paula's Revenge — MUTATOR & POLAR skins: Claude Code prompt*, 29 Nov). They are now in this branch, unaltered, as the
acceptance references:

| File | Pixels | SHA-256 |
|---|---|---|
| [reference/paulas-revenge-mutator-skin.png](reference/paulas-revenge-mutator-skin.png) | 2880 × 1880 (1440 × 940 at 2×) | `464509a62c2ef056ff68442fbf7ebd616132f86c9b683c78e52525aeff37c0f6` |
| [reference/paulas-revenge-polar-skin.png](reference/paulas-revenge-polar-skin.png) | 2880 × 1880 | `c9f81619946158e47764017f7103b7383c715ce20977fe31d35db45a641d7672` |
| [reference/paulas-revenge-skin-components.png](reference/paulas-revenge-skin-components.png) | 2880 × 1880 | `fa01bac1b24183dd8851a5adc6d0221a22694ba3df42fd2c08420b0c06609aea` |

The **LUNARIS 2 reference image** is not in the project, the repository or this workspace. It is needed only for
POLAR's material and glow detail, so the owner is asked to attach it again (section 7).

These images are the targets. The running-application screenshots below are evidence of the deficiencies; they are not
replacement targets.

## 2. Why the implementation deviated

The deviation was designed in, by the build prompt I wrote. It was not a rendering accident:

1. **The prompt forbade layout changes.** It said "skin only: no component moves, resizes, appears or disappears", and
   "where a mockup and the app's real layout disagree, the real layout wins". But the concepts are drawn on a
   different layout, with a different control set:
   - a separate file toolbar, a branded title area, and a SEP / VOL slider row;
   - four wide tracks, with no waveform strip and no TRACKS 5-8 panel;
   - a CPU read-out, which the app does not have;
   - and they leave out about 25 controls the app does have.

   Under that rule the only possible result was the concepts' colours and materials applied to the existing retro grid.
   The conflict between the concepts and the rule should have been raised before the concepts were presented as
   achievable. It was not.
2. **The prompt kept the vintage synth panels.** "Vintage panels (PanelLook) keep their own looks on top of either skin"
   is why SUB is the cream TG SUB-1 panel, and HELIX and CRAFTY are silver, under MUTATOR and POLAR.
   `EnginePage::lookFor()` chooses the panel by synth and never looks at the skin.
3. **The widgets are retro widgets with new paint.** Every control is a `PixButton`, `PixSlider` or `NumberBox` sized on
   the pixel font's grid: 6 px a character (`charsW`), rows of 11 units, all derived from one `Theme::px`. The new skins
   added drawing branches, but padding, type metrics and proportions stayed the pixel font's. That is why the labels fill
   their keys edge to edge, and why plates touch.
4. **The secondary pages were never designed.** The mixer, effect editor, modulation, automation and sample-editor pages
   use the same generic widgets: no knobs, fader caps or segmented meters. The prompt's finish line was "every page
   restyled", not "every page redesigned to the component sheet".
5. **No fidelity check was made against the concepts.** The renders were taken, but never compared element by element
   with the reference images before the work was reported. This document is that comparison, made late.

## 3. Visual discrepancy report

**Method.**
- `tools/gui_audit` runs the real `PaulaEditor` headless.
- It loads a song like the concepts' ("AMEN DREAD", 174 BPM, an AMEN BREAK and a REESE, four tracks), plays it through
  `processBlock` so that the meters and spectrum show real analysis data, and captures each surface at the concepts'
  size: 1440 × 940 at 2×.
- The screenshots are in `ui0/mutator/` and `ui0/polar/`; window-size captures are in `ui0/sizes/`.

**Annotated side-by-side comparisons.** Concept on the left, app on the right; the numbered notes are below each image.

- Main window: [MUTATOR](ui0/compare/mutator_main.jpg) · [POLAR](ui0/compare/polar_main.jpg)
- SUB synthesiser against the component sheet: [MUTATOR](ui0/compare/mutator_synth_sub.jpg) · [POLAR](ui0/compare/polar_synth_sub.jpg)
- Mixer against the component sheet: [MUTATOR](ui0/compare/mutator_mixer.jpg) · [POLAR](ui0/compare/polar_mixer.jpg)

### 3.1 Main window (both skins)

| # | Element | Concept | Running app | Class |
|---|---|---|---|---|
| 1 | Title area | Helix logo, TWISTED GENETICS, gradient wordmark with glow, centred song-name box with amber unsaved dot, CPU read-out, ? | A small helix; the title row is full of buttons; the song name only appears when there is spare width (seen at 3840 wide, in small type) | Discrepancy (layout) |
| 2 | File toolbar | Own row: NEW … EXPORT SAMPLES, A− A+ | HELP … CAPTURE in the title row; SAVE MOD, RENDER WAV and EXPORT SAMPLES are not on the main window | Discrepancy (layout) |
| 3 | Transport row | Spaced rounded keys; SONG green, EDIT red, LOOP cyan (MUTATOR) / lit blue (POLAR); TRK box | Keys touch; labels fill the keys; FOLLOW and MIXER appended | Discrepancy (geometry, padding) |
| 4 | Panels | Three padded plates with gaps; LED titles (MUTATOR) / centred hairline titles (POLAR) | Titles correct in style, but plates touch and are filled to the edge with oversized type | Partly reproduced |
| 5 | Controls added after the concepts | — | About 25 controls kept but unplaced (SHOW ALL, ADD, CUT / COPY / PASTE, DUPLICATE, LOOP SELECTION, GRID, NUM ±, EQ/FX, A4000, 8CH GRIT, REC AUTO, GROOVE, RADIO, AUTOMATION, LIVE, FULL VEL, NOTE-OFFS, CAPTURE, HELP, MIXER …) | Needs a placement plan (decision D1) |
| 6 | Lists | Recessed navy / slate wells, tall rows, a 3 px glowing bar on the selection, BREAK as a coral / red line and tag | Rows clipped at the well's foot (half a row shows); retro scroll arrows; no BREAK tag at this size | Discrepancy |
| 7 | Track headers | LED, "Track 1", M and S keys, coloured AUTO bar | Filled colour box, AUTO slider; no LED, no M / S | Discrepancy |
| 8 | Waveform strip | — | App-only per-track waveform row | Decision D4 |
| 9 | TRACKS 5-8 panel | — | App-only panel, about 7 % of the width | Decision D4 |
| 10 | Spectrum | Discrete bars, gradient (A→B / blue→cyan), white peak caps | Filled curve (the app's default style); the concept's bars only appear in another style | Discrepancy (decision D3) |
| 11 | Output row | Model and option keys, then long segmented L / R meters | VOL number box; L / R as two small chips | Discrepancy |
| 12 | SEP / VOL | Slider row, colour gradient, white thumb (MUTATOR) / metal thumb (POLAR) | SEP lives in a menu; VOL is a number box | Decision D2 |
| 13 | View tabs and status | One row and a status read-out | Row runs edge to edge; status text cut off | Discrepancy (clipping) |
| — | Palette, track colours | Per the component sheet | Match (the hex values are implemented) | Correct |
| — | Typefaces | Montserrat / Barlow Condensed labels, JetBrains Mono data | Match | Correct |
| — | Pattern notes, cursor row, cell cursor | Track-coloured notes, colour-A / cyan cursor band | Match in colour; proportions follow the retro grid | Mostly correct |
| — | POLAR angled view tabs, pattern edge glow | Present | Present | Correct |

### 3.2 Other surfaces

| Surface | Screenshot (MUTATOR / POLAR) | Main discrepancies |
|---|---|---|
| Mixer | `02_mixer` | Plain vertical lines with flat caps for faders; solid bars for meters, with no segments, scale or peak; generic keys and `---` slots; no knobs; send, return and master hardly distinguished |
| Effect editor (SEND A REVERB) | `03_effect_editor` | Long plain sliders across the page, no knobs, a large empty area; header controls as plain text keys |
| Modulation | `04_modulation` | A column of 16 numbered rows and a mostly empty page; no knob, ring or source visual |
| Automation | `05_automation` | Panel restyled in palette only; its hint text is cut off ("…LE-CLICK TO ADD A POINT, OR") |
| SUB / HELIX / CRAFTY | `06`–`08` | Vintage cream / silver panel looks with brass knobs, coloured header bars and lever switches; none of the concept's knobs, keys, LEDs or value wells |
| Sample editor | `09_sample_editor` | Waveform colours follow the skin, but the toolbar is a grid of identical retro keys with no grouping |
| Dialogue (LOAD) | `10_dialog_load` | A plain full-width text list over the page; no plate, keys or hierarchy |

### 3.3 Window sizes

`ui0/sizes/` holds both skins at 1280 × 800, 1440 × 940, 1920 × 1080, 2560 × 1440 and 3840 × 2160 (at 1×):

- **Scaling.** `Theme::px` is capped at 5, so at 2560 and 3840 the chrome stops growing while the pattern grows. The
  window becomes a few huge tracks framed by small toolbars, and the title wordmark is tiny.
- **Small windows.** At 1280 × 800 everything fits but is cramped.
- **Minimum size.** The current limit is 1000 × 640 (`setResizeLimits`). High-DPI was captured at 2× through the
  snapshot scale.

## 4. Architecture findings: what bypasses the skin

| Finding | Where | Effect |
|---|---|---|
| One geometry for all 23 skins | `PaulaEditor::resized()` (`Source/PluginEditor.cpp` 1111+): 79 `setBounds` calls on the pixel-font grid | No skin can change layout; the modern skins inherit retro proportions |
| Panel looks chosen by synth, not skin | `EnginePage::lookFor()` | SUB / ACID are Cream, REESE / TG101 / PAD Walnut, HELIX Rack, CRAFTY / ROM / MORPH / GRANULAR Sampler, 808 / 909 their drum looks, under every skin |
| Hard-coded colours | ARGB literals: `Widgets.cpp` 225 (most of them the 21 retro skins' palettes, as intended), `EnginePage.cpp` 21, `VisualsPage.cpp` 18, `PluginEditor.cpp` 10, `ChordsPage.cpp` 11 (`Colour (0x…)` and `Colours::` uses) | The panel looks, drum caps and visuals draw their own colours |
| MUTATOR / POLAR code exists in only 5 files | `Widgets.cpp` (22 references), `Widgets.h` (5), `PluginEditor.cpp` (2), `Panels.cpp` (2), `PatternEditor.cpp` (1), `MeterColours.h` (1) | Nothing skin-specific in `MixerPage`, `EnginePage`, `SynthPage`, `SamplePage`, `ModPage`, the automation panel, the HELIX or CRAFTY displays, or dialogues |
| No modern components | `Widgets.h`: `PixButton`, `PixSlider` (dial and fader in one class), `NumberBox`, `LeverSwitch` | No ring knob, modulation ring, fader with caps and scale, segmented meter, dropdown, numeric well or tab component to build the concepts from |
| Type tied to the pixel grid | `PixelFont` metrics; `charsW` = 6 px a character | Smooth faces are drawn into boxes sized for the pixel font: no padding, oversized-looking caps |
| Spectrum style is a user preference, curve by default | `MeterColours.h`, `Spectrum` | The concept's bar style is not the default |

**Conclusion:** the existing components cannot reproduce the concepts. MUTATOR and POLAR need their own layout policy,
their own component set and their own page layouts. The 21 retro skins keep today's code paths unchanged.

## 5. Proposed architecture

1. **A design-token layer**, `Source/ui/modern/Tokens.h`. One `ModernTokens` per skin holds:
   - the palette (all hex values from the component sheet and the prompt's tables);
   - the type scale: label, value, title and wordmark sizes in points, scaled by one UI scale, independent of the pixel
     font;
   - the spacing scale (4 / 8 / 12 / 16 / 24 units), corner radii, border widths;
   - the materials: plate gradient, key gradient, well inner shadow, rim light, glow radius and strength;
   - per-state colours: off, on, on-B, rec, disabled, focus, hover.

   MUTATOR and POLAR share the structure but have different values.
2. **A modern component library**, `Source/ui/modern/`:
   - rotary knob, with value arc, bipolar, and a modulation ring (MUTATOR encoder / POLAR dome);
   - horizontal slider and vertical fader, with cap, recessed track, scale and glow;
   - toggle and momentary keys;
   - navigation tabs, with POLAR's angled style;
   - numeric entry well;
   - dropdown;
   - LED;
   - segmented level meter, with peak hold, driven by the existing meter data;
   - waveform display and spectrum analyser (bars with peak caps), both drawing the existing analysis data;
   - section header (LED title / hairline title);
   - recessed display panel.

   Each component draws only from tokens, caches its static layers (`juce::Image` keyed by size, state and scale), and
   is High-DPI-correct through the graphics context's scale. They wrap the existing controllers and callbacks, so no
   behaviour moves.
3. **A layout policy.** The editor asks `LayoutPolicy` for geometry:
   - `RetroLayout` is today's `resized()` code, moved unchanged, so the 21 skins stay pixel-identical (checked by the
     regression test, item 6).
   - `ModernLayout` places the concept's regions: title area, file row, transport row, three panels, pattern,
     spectrum, output and meter row, SEP / VOL row, view row and status read-out. It has breakpoints: a compact mode
     below about 1440 wide, and growth of the chrome and type with the window, not only the pattern.
4. **Pages.** The mixer, effect editor, modulation, automation, sample editor and dialogues each get a modern layout
   built from the components when `Theme::isModern()`.
   - The synth pages get `PanelLook::Modern`: one shared modern panel (section headers, knobs, keys, value wells,
     displays) laid out from each synth's existing parameter list.
   - Each synth keeps its own display content: HELIX's wavetable view, CRAFTY's waves, SUB's scope.
   - CHOPPAGE is not touched.
5. **No DSP or format change.** Everything is GUI-side. The skin id stays the saved int; MUTATOR = 21 and POLAR = 22
   already exist.
6. **Tests:**
   - The visual regression test renders the 21 retro skins at fixed sizes headlessly and compares them pixel for pixel
     with baselines taken from `e9348ec`.
   - The modern skins get approved screenshots once the owner accepts them.
   - A GUI timing harness measures paint time and CPU with meters, spectrum, mixer, several synth pages, fast parameter
     moves and automation playback.
   - The audio thread stays covered by the existing real-time sweep: 0 allocations, 0 locks.

## 6. Branch, stages and acceptance

- **Branch:** `gui/mutator-polar` (this one), from `main` `e9348ec`. It is separate from `engineering-audit` and
  `engineering/dsp-held`. Nothing merges into `main` without the owner's approval.
- **Stages,** each a review stop:
  - **UI-0** (this document)
  - **UI-1:** tokens and a component gallery rendered by the real code next to the component sheet, plus the modern
    main layout as a running render
  - **UI-2:** main tracker
  - **UI-3:** mixer
  - **UI-4:** the 13 synths
  - **UI-5:** remaining editors and dialogues
  - **UI-6:** plug-in versions, where authorised (below)
  - **UI-7:** performance, usability, sizes and DPI, and regression
  - **UI-8:** owner acceptance
- **How the concepts are used for acceptance:**
  - Every stage renders the affected surfaces at 1440 × 940 at 2×, the concepts' exact pixel size, with the same
    demonstration song, and produces annotated side-by-side images like these.
  - Each numbered element in section 3 becomes a checklist line, marked Correct, Remaining discrepancy, or Unavoidable
    (with the reason).
  - A stage is not reported complete until its checklist is clear, or every remaining line has an owner decision.
  - Pages the concepts do not show (mixer, synths, editors) are judged against the component sheet's materials and
    components.

## 7. Decisions for the owner

| | Decision | Proposal |
|---|---|---|
| D1 | Where the ~25 controls added since the concepts go | Keep all on the main window. UI-1 shows a placement plan as a real render (for example FULL VEL / NOTE-OFFS / CAPTURE beside the transport, block-editing keys as a grouped row in the BLOCK plate), for approval before UI-2 |
| D2 | Concept elements that are not features today: a live CPU read-out; SEP and master VOL as sliders on the main window | Add the CPU read-out (measured off the audio thread) and move SEP to the main window as in the concept, keeping the menu entry too |
| D3 | Spectrum default under MUTATOR / POLAR | Bars with peak caps when the user has not chosen a style; saved choices still win |
| D4 | The waveform strip and TRACKS 5-8 panel (not in the concepts) | Keep the strip as an option, default off in the modern layout; replace the 5-8 panel with header page arrows |
| D5 | 808 / 909 (look B, chosen earlier) and the other vintage panels under MUTATOR / POLAR | The modern panel under MUTATOR / POLAR, as the programme requires; the vintage looks stay for the 21 retro skins |
| D6 | The LUNARIS 2 reference | Please attach it again (POLAR material and glow detail only) |
| D7 | Minimum window for the modern layout | 1280 × 800, with the compact breakpoint; the current 1000 × 640 limit stays for the retro skins |
| D8 | Plug-in versions | Paula itself is standalone only (`PRV_FORMATS Standalone`). Only HELIX (TwistedGenetics/Twisted-Helix) and CRAFTY (TwistedGenetics/Crafty-Synth) have their own plug-ins; the other 11 synths exist only in Paula; CHOPPAGE is excluded. Reusing the design system in Twisted-Helix or Crafty-Synth needs your authorisation per repository |

## 8. Reproducing the evidence

```sh
cmake -G Ninja -S tools/gui_audit -B build-gui -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=<juce>
ninja -C build-gui gui_audit
build-gui/gui_audit out/mutator 21          # every surface at 1440x940 @2x
build-gui/gui_audit out/mutator-sizes 21 sizes
build-gui/gui_audit out/polar 22
python3 tools/gui_audit/make_compare.py      # (edit its paths) the annotated side-by-sides
```
