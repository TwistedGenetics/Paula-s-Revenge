# GUI completion plan — MUTATOR and POLAR (Private Beta 2: GUI Edition)

Workstream C. Branch `gui/mutator-polar`. Design evidence lives on that branch under `docs/gui/`; this plan is the canonical status.

## 1. Where the branch stands (confirmed 1 December 2026)

| Stage | Commit | State |
|---|---|---|
| UI-0 visual discrepancy audit | `097a496` | done |
| UI-1 design system: tokens, component library, gallery, proposed main layout | `044abe9` | **accepted** by the owner (renders archived in `docs/gui/accepted/ui1/`) |
| UI-2 the approved design in the running main window | `16216de` | **submitted, awaiting the owner's confirmation** (§3) |
| UI-3 mixer | — | not started |
| UI-4 the 13 built-in synthesiser pages | `942d37c` | **first increment done** — all 13 pages drawn modern; evidence and open items in GUI_VALIDATION_REPORT |
| UI-5 remaining editors and dialogues | — | not started |
| UI-6 CRAFTY / HELIX AU-VST3 interfaces (separate repositories) | — | integration plan only (§6); needs those repositories' authorisation |

The branch is based on `main` `e9348ec` and has **none** of the `engineering-audit` reliability work; integration is a separate,
reviewed step (§7). Its UI-2 evidence: 120 / 120 acceptance checks; the 21 retro skins pixel-identical at six sizes (126 screenshots).

## 2. Inventory: built-in synthesiser pages (confirmed)

All 13 are drawn by one page, `Source/ui/EnginePage.cpp`, from each synth's parameter list, with a vintage panel per synth
(`EnginePage::lookFor`). **13 pages still use vintage drawing under MUTATOR / POLAR** — the count recorded earlier is still correct.

| Synth (key) | Vintage look today | Panel name | Special parts beyond knobs / switches |
|---|---|---|---|
| SUB | Cream | TG SUB-1 | display |
| REESE | Walnut | REESE RZ-2 | display |
| RAVE | Membrane | RV-9 RAVE KEYS | display |
| ROM | Sampler | ROM-4 | display; four tone slots with load / ROM browser; ROM folder |
| MORPH | Sampler | MF-12 MORPH | display |
| ACID | Cream | BL-3 BASS LINE | display |
| TG101 | Walnut | TG 101 | display |
| PAD | Walnut | PD-4 PAD | display; four layers; sample load buttons |
| GRAIN | Sampler | GR-8 GRANULAR | waveform with position (no display box) |
| HELIX | Rack | HELIX | display; wavetable per oscillator, table folder |
| CRAFTY | Sampler | CRAFTY | display; arp / sequencer |
| 808 | DrumBlack (look B) | TG RHYTHM 8 | 12 drum pads, per-voice sections |
| 909 | DrumCream | TG RHYTHM 9 | 12 drum pads, per-voice sections |

Not in scope: CHOPPAGE (protected, its own editor), third-party plug-in windows, sample instruments' pages (UI-5).

## 3. UI-2 acceptance — what the owner is asked

Comparison sheet: `docs/gui/ui2/owner/main_vs_ui2_1440.jpg` (branch `gui/mutator-polar`): today's `main` and the UI-2 proposal, both skins,
1440 × 940. Questions open since the UI-2 report, plus one new:

1. Does UI-2, as implemented, match the design you approved for UI-1? (The earlier approval covered the UI-1 renders, not this branch's
   implementation.)
2. **Text size (new).** UI-2's key labels are noticeably smaller than today's main window at the same window size (the approved UI-1
   design's type scale). You have asked for big, high-contrast text on screens. Keep the approved scale, or enlarge the labels (a
   token change; the layout would need rechecking at 1280 × 800)?
3. BIG VIEW on by default under MUTATOR / POLAR (4 tracks), or off (tracks by width)?
4. LUNARIS 2 reference: still not received — use it or not?
5. The status read-out's idle message ("SONG PLAY · LOOP 2 · POS …"): add it?

Work continues while the answers come (the instruction allows preparation): UI-4 does not depend on the main window's answers, except
question 2, which would apply to the synth pages too through the shared tokens.

## 4. UI-4 approach (the 13 synth pages)

- **One modern renderer for the page, not 13 repaints.** Under MUTATOR / POLAR, `EnginePage` keeps the same rows, controls and
  parameter indices (so mapping, ranges, automation, presets and state cannot change) and draws:
  sections as modern plates with titles; knobs with `modern::paint::knob` (value arc, bipolar from centre, stepped ticks, modulation range
  and live value where the matrix modulates the parameter); two-to-three-way levers as segmented keys; rotary switches as stepped
  knobs with the chosen value written under; the display as a modern screen well with the synth's existing display content in the
  skin's colours; drum pads as modern keys with an LED; the synth's name and tagline in the page header.
- **Not a recolour.** No wood, cream, membranes, rack ears or screws under MUTATOR / POLAR; each skin's own materials, type and states
  (POLAR its own design language, not an inverted MUTATOR).
- **Identity per synth** through one accent per synth inside the skin's palette (e.g. HELIX's wavetable position, ACID's filter), not
  through vintage materials.
- **The 21 retro skins and their vintage panels stay exactly as they are** (the modern path runs only for MUTATOR / POLAR).
- **No DSP change.** Only `Source/ui/*` and the modern painters.

## 5. UI-4 validation (per synth × per skin)

Automated (a `ui4_test` beside `ui2_test`): every parameter has exactly one visible, enabled control; controls inside the page and not
overlapping at 1280 × 800 to 3840 × 2160 and 1× – 3×; a drag / wheel / keyboard change on each control changes exactly its parameter by
the expected amount; right-click menus; preset load and `getStateInformation` / reload restore the same values; skin switching mid-page;
the 21 retro skins pixel-identical on all 13 pages; whole-page paint time within 3× the retro page (set before measuring).
Evidence per page: before (vintage under MUTATOR / POLAR today), after (MUTATOR, POLAR), the original retro skin, a functional
checklist. Not automatable here: real macOS / Windows rendering and high-DPI monitors (owner), tooltips' look on a real display.

## 6. CRAFTY / HELIX AU-VST3 interfaces (UI-6) — plan only

Reusable pieces: `ui/modern/ModernTheme.*` (tokens and painters) has no dependency on Paula's engine and can be copied or shared as a
small library. Each plug-in repository needs its own authorisation; Paula's GUI does not wait for them.

## 7. Integration with the reliability work

At the GUI completion checkpoint: name the exact GUI commit and the exact `engineering-audit` checkpoint; merge both into a new
candidate branch (`integration/beta-2`), review every conflict (shared files: `PluginEditor.*`, `PluginProcessor.*`, `CMakeLists.txt`,
`Widgets.*`); check that the GUI branch changes no DSP file and the reliability branch no GUI drawing; re-run the 21-skin pixel
comparison and the CHOPPAGE unchanged check; then build Beta 2 from it. Never on `main`, never on `release/private-beta-1`.

## 8. Order and estimate (no completion percentages; effort is active work, not elapsed time)

| Step | Depends on | Estimate | Uncertainty |
|---|---|---|---|
| UI-2 owner confirmation | owner | — | text-size answer may cost 0.5–1 day of re-layout |
| UI-4 generic modern synth page + all 13 synths | — | first increment done (`942d37c`) | — |
| UI-4 remaining: MORPH / GRAIN clipping at 1440, per-synth accents, high-DPI, focus, tooltips, paint timing | the first increment | 1–2 days | medium |
| UI-4 validation and evidence | the above | 1 day | low |
| UI-3 mixer, UI-5 remaining pages (if Beta 2 is to include them — owner decision) | — | 3–6 days | high: many pages |
| Integration candidate + Beta 2 packaging | all above, reviews | 1–2 days | medium |
