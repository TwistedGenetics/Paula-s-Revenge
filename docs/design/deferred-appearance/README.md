# Deferred appearance programme — owner direction (20 December 2026)

**SUPERSEDED (owner, 27 Dec 2026): the app is POLAR only. Kept as a record. What may still come is a POLAR / HERITAGE choice inside an instrument's page: docs/design/legacy-instruments/.**

Status on 20 Dec 2026: **approved design direction, deferred implementation**. Complete Beta 3.1, Beta 4, Beta 5 and Beta 6 first; this is the pre-RC appearance phase. Do not start it now. POLAR is the only active GUI development target. This supersedes the older proposal to modernise all legacy app skins; historical decisions and register entries remain intact.

## Six combinations, not six independent GUI implementations

| App theme | Modern instrument/plugin presentation | Heritage instrument/plugin presentation |
|---|---|---|
| POLAR | Current POLAR appearance | Current POLAR host plus original-style built-in plugin panels |
| DARK III SILVER | Modern controls in the Silver host | Silver host plus original-style built-in plugin panels |
| DARK III GRAPHITE | Modern controls in the Graphite host | Graphite host plus original-style built-in plugin panels |

[Interactive proof of concept](Paula_Approved_Appearance_Concepts.html) — download and open the HTML locally in a browser. Select a theme and Modern/Heritage independently, click Preview synth, inspect Pattern / Mixer / FX / EQ / Params / Sample / Arranger / Notes and Colour settings. Simulated transport, graphs and meters are illustrative only; this is not a DAW build and does not define DSP or a replacement POLAR layout. The original current POLAR implementation is the authoritative layout. The concepts are references for Silver/Graphite palette and identity, not permission to overwrite approved screens. The demo initially selects POLAR/Modern (demo assumption only; production migration/defaults reviewed later). The prototype uses named colour roles (86 in the reference), not a required ceiling on the production palette.

## Later implementation brief

- One shared functional/layout standard derived from the completed POLAR UI, rather than parallel copies; theme and presentation are orthogonal preferences. Preserve POLAR typography, spacing, controls, sizing, page structure and current owner approvals; Silver/Graphite modernise to that standard. Heritage uses existing original-style approved instrument artwork/panels — not a different audio path.
- Settings expose editable colours for every app role (backgrounds, panels, text, grid, notes, track colours, selections/cursor, active/disabled/focus, meters, graph/envelope/waveform, controls and app chrome). Use named semantic tokens, accessible contrast checks/warnings, live preview, reset current theme and named user schemes, import/export with validation/versioning, persist separately from songs. Modern built-in panels inherit theme tokens; Heritage panels and hosted third-party editors do not. No global recolour or scaling of hosted editors. Retain exact default POLAR colours.
- Changing theme, presentation or palette must not recreate instruments, change plugin parameters, stop playback, affect routing, alter project format or alter audio/DSP. Protect all 152 heritage reference renders, all audio models and existing instruments. CHOPPAGE unchanged unless separately authorised.
- Reconcile historical interface alignment entries to the three retained themes; never silently close unfinished functionality. Retire other skins only once equivalent shared functionality is available, preference migration/fallback is documented/tested, existing projects and old preferences still open, and independent review plus Jamie's approval is obtained.
- Test all six combinations on Mac/Windows at minimum, typical, large/resized windows; inspect every page, widgets, focus, keyboard and mouse navigation, meters, overlays, accessibility and settings; test palettes round-trip, reset isolation and corrupt/legacy data; verify no state/DSP changes and update screenshots/manual. Document limitations honestly. No new paid build or release without normal authorisation.

No changes to production or build workflows are authorised by this visual study.
