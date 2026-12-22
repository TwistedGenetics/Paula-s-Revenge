# CP16 owner-approved POLAR mixer refinement — visual handover
Owner instruction (22 Dec 2026): complete the fader-travel improvement before the next downloadable Mac build. This branch is documentation only: no production code, no packaging run.

These are **original design mock-ups**, not native screenshots or proof of implementation. They illustrate the same FULL / FADERS decision approved in the owner chat. The screen content, meter values, track names and effects are illustrative. Retain Paula's existing POLAR component styling and real engine semantics; do not copy simulated data or change DSP.

## Visual references
| View | FULL (8 visible inserts) | FADERS (hide insert rack) |
|---|---|---|
| Main 1–8, 2056 × 1224 | [FULL](1-8_full_2056x1224.png) | [FADERS](1-8_faders_2056x1224.png) |
| GROUPS, 2056 × 1224 | [FULL](groups_full_2056x1224.png) | [FADERS](groups_faders_2056x1224.png) |
| ALL 16, 1440 × 940 | [FULL](all_full_1440x940.png) | [FADERS](all_faders_1440x940.png) |

[Interactive HTML concept](Paula_CP16_Mixer_Fader_Concept.html): download and open locally. It demonstrates view switching, bank switching, fader dragging, and simple routing choices. It is a non-audio prototype; it has not been executed in a browser here. The PNGs are the verified static visual reference, not browser captures.

## Implementation intent
- FULL is the initial/default mode; compact, consistent insert rows, all eight visible when space permits; all G1–G8 buttons under PAN; allocate spare vertical space to fader and meter, not enlarged control rows.
- FADERS hides the insert rack **only**. Preserve EQ access, sends, pre/post indication, PAN/BAL, G1–G8, faders, meters, mute and solo. Keep returns and master aligned alongside tracks/groups. Do not move selection, change routing, bypass FX or change audio when toggling.
- A single toolbar FULL / FADERS selector applies across 1–8, 9–16, ALL 16 and GROUPS. Default FULL; remember last selected display mode as an application preference independent of the project. Reuse shared MixStrip and POLAR layout components.
- In FULL, reserve a minimum practical fader length and adapt row height only as needed; retain legibility and hit targets, respect UI scale. Use the existing +N overflow only if the minimum practical size makes eight slots impossible. On larger displays cap insert row height and allocate extra height to fader and meter. Existing actual meter behaviour, colour settings and PDC/VDC remain untouched.
- Static illustrations at 2056 × 1224 show approximately 465 px fader track in FULL and 697 px in FADERS; at 1440 × 940 ALL 16, ~395 and ~563 px. These are layout illustrations, **not native measured fader travel, hard pixel requirements or promised exact sizes**. Use actual logical size and device scale; measure actual slider travel separately from track height.
- Provide native/app-generated before/after screenshots and actual fader travel measurements at 1280 × 800, 1440 × 940, 2056 × 1224 and 2560 × 1440; exercise all banks and both modes, display scaling and resize. Verify no clipping, state changes, unexpected audio changes, or loss of existing meter / routing / insert access. Keep legacy skin work deferred.
- Do not start a chargeable Mac build without explicit owner authorisation. Add to active roadmap and owner testing checklist. Continue the existing review gates and single development stream.

## Handover
Read this README and review all six PNGs before adjusting the current production branch. This branch is a standalone documentation reference so that ongoing Claude work is not overwritten. No merge of source code is required.
