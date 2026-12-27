# The original instrument designs, archived
Owner, 27 Dec 2026 (docs/tasks/PW8_POLAR_ONLY_AND_DELIVERY_2026-12-27.md s2). The app has one look, POLAR. The built-in synths' original hardware-style panels are kept here for a
possible later choice **inside an instrument's page**: POLAR (the modern page) or HERITAGE (the original panel). That is a future feature. The app around it stays POLAR.

**Commit with every original in working order: `0e20fec`** (branch `pw/pw8-polar`, 27 Dec 2026; the last before POLAR only). `git show 0e20fec:Source/ui/heritage/Heritage.cpp`.
These are looks only. The synths, effects, Paula, A1200 and Akai sound and the song format don't depend on them and are untouched.

| What | Where |
|---|---|
| Pictures of all 13 synths and their tabs at 1440 x 940 | `screenshots/original_hardware_panels` (as in every retro skin; the panel has its own colours), `screenshots/heritage_in_mutator`, `screenshots/heritage_in_polar` |
| The source, as at `0e20fec` | `source/`: Heritage (the panels' materials, trim, knobs), EnginePage (`lookFor`: which synth has which panel; the layout of every page), Widgets (`PanelLook` / `PanelSkin`: the eight panels' colours, wood, rack ears, displays) |
| Artwork | There are no picture files: every panel, knob and display is drawn by that code. The typefaces are in `Resources/fonts` (still in the app) |
| Layout references | The pictures, and `docs/gui/beta-2/heritage_*` (the Beta 2 sheets and notes) |
| The later idea of modern / heritage per instrument | `docs/design/deferred-appearance/` (its three app themes are superseded) |

**Panels:** Cream, Walnut, Membrane, Sampler, Rack, DrumWood, DrumCream, DrumBlack.
**To take the pictures again:** `ui4_shots <folder> <skin>` with `UI4_ALL_PAGES=1` (skin 1 the originals, 23 heritage in MUTATOR, 24 heritage in POLAR).
**Known:** heritage in POLAR doesn't fit above the modulation dock for 7 of the 13 (SUB, REESE, ROM, MORPH, GRANULAR, 808, 909): some controls fall below the page. It needs its own layout before it could
be offered. The originals and heritage in MUTATOR pass all 52 layout checks each.
**Until the clean-up after PW.8's studio acceptance** the old code is still in the app's source, shut out (`Theme::retiredSkins`, tests only). This archive must exist before any of it is removed.
