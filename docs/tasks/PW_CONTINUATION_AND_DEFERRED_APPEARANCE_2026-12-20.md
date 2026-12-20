# Claude handover — continue Production Workflow; defer appearance

**Owner direction, 20 December 2026.** Follow the existing Production Workflow programme, independent checkpoint reviews, standing CLAUDE.md rules and all owner decisions. This is a scope clarification and deferred roadmap addition, not a restart, new build approval, or licence to change unrelated sources.

## 1. Continue the main programme now — POLAR only

Read STATUS.md, TASK.md and the latest checkpoint, then the relevant approved specifications/registers. Reconcile the current working head (Checkpoint 2 was at 928a57b80a1ec9469de43ce173bd33e922ef2709) with any newer progress. Resume work rather than redo it. Apply the existing continuation instructions, including PW_CP1_INDEPENDENT_REVIEW.md. Keep every numbered owner PDF requirement (#1–57, #19 blank, 56 requirements) in PRODUCTION_WORKFLOW_REGISTER.md; keep D1–D16 and all unresolved findings. Do not silently close an item or accept your own work.

Preserve the latest review/owner choices, including adaptive built-in FX sizing (D1 supersedes the old fixed-size TB6 D4-B; retain modulation graphs), no rescaling hosted plugin editors, nonduplicating group routing, selectable pre/post-fader send placement, nondestructive bounce creation, configurable playback/audition behaviour, ordered modulation dependencies and stable slot IDs. Continue the measured PDC/VDC work with separate scheduled and audible visual positions, Studio/Performance/Diagnostic and manual visual calibration; submit architecture for independent review before integration. Retain all other prior architecture and testing constraints. If an earlier instruction conflicts, consult governance/latest explicit owner decision; ask only for a genuine unresolved consequential decision. Do not reinterpret this handover as approval for new architecture or production DSP beyond already approved scope.

- Finish Beta 3.1 → Beta 4 → Beta 5 → Beta 6, in accordance with the existing roadmap and PW order. The existing programme's independent work packages and full numbered requirements remain in scope.
- **POLAR is the sole active GUI target.** Do not expand skin styling, add palette settings/infrastructure, modernise DARK III, or remove any legacy skin during these main stages. Keep other existing skins functional, shared functionality reusable, and record POLAR-only changes in INTERFACE_ALIGNMENT_REGISTER.md.
- Protect heritage DSP and all 152 reference renders, CHOPPAGE, existing songs, saved slices, instruments and previous accepted behaviour. No unapproved DSP changes, native/package runs, paid CI, or merge to main. Run the already authorised deterministic tests and capture evidence; keep native NOT RUN distinct from Linux results. Submit consolidated checkpoint/candidate for independent review before packaging. Avoid repeat builds, preserve current checkpoint evidence and update STATUS/TASK/registers as work progresses.

## 2. Deferred appearance programme — do not start now

Jamie approved DARK III Silver and Graphite; both should have Heritage and non-Heritage variants. Together with POLAR and POLAR Heritage, the final offering is three themes × two independent built-in instrument/plugin presentation modes:

| Theme | Non-Heritage / Modern | Heritage |
|---|---|---|
| POLAR | Keep current POLAR | Same host, heritage panels |
| DARK III SILVER | Modernised to POLAR standard | Same Silver host, heritage panels |
| DARK III GRAPHITE | Modernised to POLAR standard | Same Graphite host, heritage panels |

Current POLAR remains as is; the modernised DARK III layouts must follow the final POLAR standard, not an older skin implementation. Project functionality is the same in all combinations. Treat Heritage as a visual option, never a DSP/audio-model change. Heritage built-in plugin colours stay original/fixed, and hosted third-party editors are not recoloured, cropped or scaled.

All three themes must later have Settings-based app colour customisation: all semantic roles, independent theme/presentation selectors, editable colour values with live preview, restore defaults, named profiles, save/load and validated versioned export/import, persistent preferences and contrast/readability checks. No user palette may recolour a Heritage plugin panel. Do not change POLAR defaults.

Other skins are to be retired only later, after alignment, equivalent functionality, old-preference fallback/migration and project compatibility are independently verified and retirement approved. Preserve historical IA rows, obsolete appearance-only targets marked superseded with reasons instead of falsely Done; retain MUTATOR shared DSP PF-009 and every unfinished nonappearance engineering item.

**Implementation gate:** after all main stages are complete and reviewed, request the normal scoped approval to start this pre-release appearance programme. Then provide a design/architecture plan, proof across representative pages and all six combinations, validation matrix, migration plan, before/after screenshots, and documentation updates. No separate paid build or premature skin removal.

## 3. Concept files (already in the repository)

- docs/design/deferred-appearance/Paula_Approved_Appearance_Concepts.html — self-contained interactive visual reference. Download and open in a browser. Choose POLAR / Silver / Graphite and Modern / Heritage; use Preview synth and Colour settings. This is visual only, not an implementation baseline or audio test.
- docs/design/deferred-appearance/README.md — scope, acceptance and compatibility.
- docs/engineering/ROADMAP.md — authoritative stage placement.
- CLAUDE.md / docs/engineering/GOVERNANCE.md / docs/engineering/INTERFACE_ALIGNMENT_REGISTER.md — owner policy and preserved history.

Acknowledge the deferral in the next checkpoint; then continue the main PW work. Do not spend development time on the appearance programme now.
