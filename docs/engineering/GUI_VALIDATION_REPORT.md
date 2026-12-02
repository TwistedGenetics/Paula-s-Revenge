# GUI validation report — MUTATOR / POLAR

Canonical record of GUI evidence. Branch `gui/mutator-polar`; screenshots and tools are on that branch under `docs/gui/` and
`tools/gui_audit/`. Nothing here is accepted until the owner (design) and the reviewer (function) say so.

## UI-2 — main window (submitted earlier; awaiting the owner's confirmation)

Evidence unchanged from `docs/gui/UI2_REPORT.md`: 120 / 120 acceptance checks; 21 retro skins pixel-identical at six sizes.
New: the owner comparison sheet `docs/gui/ui2/owner/main_vs_ui2_1440.jpg` and the questions in GUI_COMPLETION_PLAN §3 (text size is new).

## UI-4 — the 13 built-in synth pages (first increment, 1 December 2026)

**What changed** (`Source/ui/EnginePage.*`, `Source/ui/Widgets.cpp`, one line in `Source/PluginEditor.cpp`; no DSP, no engine, no
file format):
- Under MUTATOR / POLAR the page draws itself from the design system: the skin's window, a plate with a section title per box, the
  synth's name / line and the instrument in a screen in the header, the display in a screen well in the skin's colours, GRAIN's
  waveform in a screen.
- Knobs, faders, levers (now a vertical segmented selector) and the drum pads (keys with an LED) have modern painters; value text in the
  mono face in the accent colour, names in the bold face in full-contrast text.
- Same rows, same controls, same parameter indices, same mouse and keyboard handling: only drawing changed. The vintage panels remain
  for the 21 retro skins.
- Under MUTATOR / POLAR the synth page also takes the spectrum strip's height (the pages did not fit; re-layout on entering / leaving).
- The box-title logic was moved into `EnginePage::boxHead` (shared by both painters; retro output verified identical below).

**Checks** (`tools/gui_audit/ui4_shots.cpp`, per synth, per skin, per size; visiting each synth's tabs and sub-pages):

| Check | Result |
|---|---|
| The modern page keeps exactly the vintage page's controls (which parameters have one, which are ever shown) | **identical** — MUTATOR and POLAR, 13 synths (MAP lines, before vs after) |
| Setting each parameter through the page moves no other parameter | 13 / 13 synths, both skins, every size |
| Controls inside the page, 1440 × 940 | **before (UI-2 with vintage panels): 66 controls cut off on 8 synths; after: 6 on 2 synths** (MORPH 2, GRAIN 4) |
| Controls inside the page, 1280 × 800 / 1920 × 1080 / 2560 × 1440 | 1 cut off (MORPH) / 0 / 0 |
| Controls overlapping | 0 at every size, both skins |
| Parameters the page shows only in some states (by the page's design, same before and after) | SUB's BEAT rows (BEAT on), PAD's sample controls (a layer set to SAMPLE), GRAIN's SAMPLE (source SAMPLE), 808 / 909 voices 5–12 (the VOICES tabs, which the harness does not press) |
| **21 retro skins: all 13 synth pages pixel-identical before / after (1440 × 940)** | see the result line below |
| Parameters with no control on any page (the page's own design, unchanged) | listed in the logs, e.g. HELIX's OSC A, OSC B, SUB, NOISE, FILTER 1, FILTER 2, SYNC switches (where the page offers them instead was not checked here) |

Retro-skin comparison: **273 screenshots (21 skins × 13 synth pages) compared, 0 differ** (`docs/gui/ui4/retro_skins_unchanged.txt`).

**Screenshots** (`docs/gui/ui4/compare_<synth>.jpg`, 13 sheets): before (vintage panel under MUTATOR, UI-2), after MUTATOR, after POLAR,
and the original retro skin. Window shots at 1280 × 800, 1920 × 1080 and 2560 × 1440 in both skins are in `docs/gui/ui4/sizes/`.

**Not yet done for UI-4** (honest list, not a completion claim):
- MORPH (2) and GRAIN (4) still have controls cut off at 1440 × 940 (MORPH 1 at 1280 × 800); a page-specific layout is needed.
- Not tested: high-DPI scale factors on the synth pages; tooltips; disabled states; keyboard focus order; real macOS / Windows rendering;
  automation and preset round trips driven through the GUI (the mapping check uses the page's own `setValue`); paint-time measurement.
- Per-synth identity accents (e.g. HELIX's wavetable position) are not in yet: every synth uses the skin's accent.
- The modern knob's dial size follows the vintage layout's rows; the knob is drawn smaller than it could be in some boxes.
- Owner's design confirmation: none yet for UI-4.

**CHOPPAGE:** no CHOPPAGE file changed on `gui/mutator-polar` (`git diff --stat` lists none); its window is its own editor and is not
drawn by any code touched here.

## Beta 1.1 GUI Preview (integration `ba779fa`, 2 December 2026)

| Check | Result |
|---|---|
| Inaccessible controls (MORPH, GRAIN under MUTATOR / POLAR at 1280×800, 1440×940) | fixed: 0 outside the page, all 13 synths, 3 sizes, skins 0 / 21 / 22 (39 / 39 each) |
| Conditional controls (SUB BEAT, GRANULAR SAMPLE, PAD layer SAMPLE, 808 / 909 voice groups) | each reached in its state; same control set as skin 0 |
| Retro skins 0–20, synth pages | 273 / 273 pixel-identical to `gui/mutator-polar` |
| CHOPPAGE | 23 / 23 skins pixel-identical to Private Beta 1 |
| ui2_test | 120 / 120 |

Still not claimed: the GUI is **not complete** (mixer, remaining editors, dialogs, menus are retro-styled under the modern skins), and
no real-screen / high-DPI look by the owner yet. Evidence: `evidence/beta-1.1_2026-12-01/gui_checks_ba779fa.txt`, `docs/gui/beta-1.1/`.
