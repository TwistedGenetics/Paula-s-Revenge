# PW02 proof-of-concept screenshots (POLAR, Linux, gui_audit)

Claude's screenshots from the running app's components, drawn headless on Linux (Xvfb) by `tools/gui_audit` with `GA_PW=<prefix>`
(and `GA_STILL=1`, skin 22 = POLAR). Not native macOS / Windows captures, not owner approval. 20 Dec 2026, branch `pw/programme`.

| Files | Item | Before | After | What to look at |
|---|---|---|---|---|
| `before_item03_keys_*.png`, `after_item03_keys_*.png` (2x) | 3 (PG-024 extended) | base `495575e` (Mac R3's code) | `pw/programme` | the instrument panel's key row with the LOAD / EDIT / PARAMS / EQ / FX page up: before, only EQ and FX lit; after, the key of the page that is up (LOOP is lit in both because the test sample loops) |
| `before_item04_*.png`, `after_item04_*.png` | 4 (PG-029) | base | `pw/programme` | a stereo sample in the sample editor, whole (`1_stereo_whole`) and zoomed to single samples (`3_stereo_samples`): the light zero line in each channel's lane |
| `item01/before_item01_<EFFECT>_<size>.png`, `item01/after_item01_...` | 1 (PG-028, D1) | **D4-B's layout drawn by the same build** (`GA_PW_FIXED=1`: one 12-unit dial; a shots-only switch, never set by the app) | D1's adaptive layout | six effects from 3 to 12 controls (DIMENSION, FILTER, COMPRESSOR, PHAT CRUSHER, MORPH FILTER, VAST) at 1440 x 940 and **2056 x 1224 (the owner's window in the PDF)**; other sizes (1024 x 700, 1728 x 1117, 2560 x 1440) are made by the same run and not stored here |

## Item 1 - what the POC does (for the owner's approval before integration)

- The dial is the largest between **10 and 26 units** (about 40-104 px at 2056 x 1224) for which the effect's controls fit.
- Three arrangements are tried and the one giving the larger knobs is used:
  1. **Beside** (concept A): the knobs at the left, the modulation section at the right at its full height - chosen for effects
     with few controls (DIMENSION, FILTER: 18.5 units at 2056 x 1224 against D4-B's 12).
  2. **Under**: the knobs above, the modulation section below taking at most half the page.
  3. **Crowded**: the knobs first, the modulation section keeping at least its header - complex effects (COMPRESSOR, PHAT
     CRUSHER, VAST: 10 units at 2056 x 1224). Under D4-B these effects' knobs pushed the modulation section's header off the
     page and MORPH FILTER's third row was cut off; now everything is visible (MORPH FILTER at 8.5 units, below the minimum,
     because its controls need three rows - the window's height, as D4-B's own fallback).
- Rows are balanced (4 controls: 2 + 2), columns spread across the width (a cell at most 1.5 x its knob), the grid centred.
- One size within an effect; names and values keep their UI-unit text; nothing else (ranges, values, modulation) changes.
- Dial sizes per effect and window (units): DIMENSION 21 / 20.5 / 20 / 18.5 / 26, FILTER 21 / 20.5 / 20 / 18.5 / 26,
  COMPRESSOR and PHAT CRUSHER 16 / 13 / 14.5 / 10 / 15.5, MORPH FILTER 10 / 9.6 / 9.9 / 8.5 / 15.5, VAST 10 / 9.6 / 9.9 / 10 / 15.5
  at 1024 x 700 / 1440 x 940 / 1728 x 1117 / 2056 x 1224 / 2560 x 1440 (D4-B: 12 everywhere).
- Not yet adaptive: the graphs and envelopes inside the modulation section (its body has a fixed height); next step of PG-028.
- Open for the owner: whether complex effects should rather keep D4-B's 12 units and push the modulation section down (as
  before) where the window is short.
