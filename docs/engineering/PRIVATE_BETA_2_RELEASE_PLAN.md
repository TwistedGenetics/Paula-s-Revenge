# Private Beta 2 — GUI Edition: release plan

Provisional version **1.01.0-beta.2** (the app's version stays 1.01.0; the label `beta.2` goes in DIAGNOSTICS and the tag, as for Beta 1).
To be confirmed before packaging: if Beta 2 changes the project file format (not planned), the release notes must say so and Beta 1
compatibility must be re-checked (BETA_COEXISTENCE.md). Governance: [GOVERNANCE.md](GOVERNANCE.md).

## Scope

| In | Source | State |
|---|---|---|
| MUTATOR and POLAR main window (UI-2) | `gui/mutator-polar` | awaiting the owner's confirmation |
| The 13 built-in synth pages under MUTATOR / POLAR (UI-4) | `gui/mutator-polar` | in development |
| Mixer (UI-3) and remaining pages (UI-5) | `gui/mutator-polar` | **owner decision:** in Beta 2, or Beta 3? |
| The 21 other skins unchanged; CHOPPAGE unchanged | both branches | pixel comparison at each step |
| Reviewed reliability corrections from `engineering-audit` | `engineering-audit` | 63 corrected findings awaiting / under review; new since Beta 1: beta coexistence (`ad0d040`), NEW-020 recovery extension |
| Owner-reported bugs approved for this milestone | feedback register | none received yet |
| Updated diagnostics and known issues | both | — |

| Out | Why |
|---|---|
| `PRV_DSP_BLEP_OSC`, `PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4` | held; DSP edition later (Beta 4), after DSP-Lab validation |
| Feature requests not explicitly approved for this milestone | instruction §23 |
| CRAFTY / HELIX AU-VST3 interfaces | separate repositories and authorisation |

## Branches

`gui/mutator-polar` (GUI) and `engineering-audit` (reliability) → **`integration/beta-2`** (a new branch; conflicts reviewed; GUI_COMPLETION_PLAN §7)
→ after review, **`release/private-beta-2`** from it, plus a label commit (`beta.2`). `release/private-beta-1` is never touched; `main` only
on the owner's approval.

## Acceptance requirements (instruction §24) and how each will be shown

| Requirement | Evidence planned |
|---|---|
| macOS Universal and Windows x64 builds | CI on `release/private-beta-2` |
| Full regression suite; instrument integration | ctest (13 tests today, + any new), CI engine tests both platforms |
| Project save and recovery | FileTest, ProcessorTest, JourneyTest (incl. NEW-019/020/021) |
| GUI visual regression | 21 retro skins pixel-compared on the main window and on all 13 synth pages; CHOPPAGE window compared |
| Parameter interaction | `ui2_test` (main window), `ui4_shots` checks (every synth parameter has one control, in the page, no overlaps, edits move only their parameter) |
| Beta 1 projects | the four Beta 1 fixtures + the owner's v32 project + projects the owner sends from Beta 1 use: open, play, save, reopen in Beta 2 |
| Beta 1 settings retained or migrated | BETA_COEXISTENCE: shared settings compatible; autosaves separated per label |
| Preset compatibility | factory and "MY" synth presets load identically (`ui4_shots` + engine tests) |
| Representative soak | 60-minute real-time soak on the candidate, profiled (§ below) |
| Release notes, unresolved issues, packages, hashes, provenance | as for Beta 1 |

## Open reliability items to carry or resolve before Beta 2

PR-AUD-001 (lock; P2 proposed, not accepted) and the unexplained CPU-time overruns (investigation in REALTIME_SAFETY_REPORT §7); NEW-014
(older formats: the repository's `v032`…`v051` branches are a possible source of older writers); real-device and plug-in evidence from
the owner's use of Beta 1.

## Estimate

See GUI_COMPLETION_PLAN §8 for the GUI. Integration, packaging and evidence: 1–2 days of active work after the GUI checkpoint, plus review
turnaround and the owner's approval. No dates are promised.
