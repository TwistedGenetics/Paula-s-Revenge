# PAULA PW.8 — AUTHORISED DEVELOPMENT CONTINUATION

## 1. Objective

Continue development of Paula's Revenge (Twisted Tracker) with the consolidated PW.8 correction package.

The owner is very happy with the overall direction of the new POLAR interface. The task is to refine the existing design, not redesign it.

Proceed continuously through the authorised work below while the owner continues PW.7 studio testing. Do not stop for routine intermediate approvals.

## 2. Starting point

The latest successfully delivered version is:

- Version: 1.01.0-beta.3.1-pw.7
- Delivery commit: `a364082aba2cf153f9007785b6e7f854aa88e638`
- Delivery branch: `integration/pw7-mac-r2`
- Programme branch: `pw/pw7-polar`
- Successful delivery run: 51993812106
- Successful native preflight: 51990834841

Reconcile the programme branch with the exact successful delivery source, including all build reliability corrections, before beginning development. Preserve the existing documentation and subsequent owner-approved design additions.

Do not accidentally revert any corrections introduced during the PW.7 native build recovery.

Preserve PW.7 as the downloadable fallback.

## 3. Binding POLAR design references

Read the original approved POLAR implementation brief in:

`docs/design/approved-polar-v3-2026-12-25/`

The existing V2/V3 approved design remains the visual standard throughout the application.

The following additional owner-approved designs are binding:

**Mixer alignment:**

`docs/design/approved-polar-mixer-alignment-2026-12-26/`

- `Paula_POLAR_Aligned_Mixer_POC.html`
- `Paula_POLAR_Full_Mixer_Grey_Spacers_POC.html`
- `README.md`

**DRAW LFO improvements:**

`docs/design/approved-polar-draw-lfo-2026-12-26/`

- `Paula_POLAR_Draw_LFO_Grid_Curves_POC.html`
- `README.md`

**Direct insert loading:**

`docs/design/approved-polar-direct-insert-loading-2026-12-26/`

- `Paula_POLAR_Direct_Insert_Loading_POC.html`
- `README.md`

Open and interact with the actual HTML references. Do not simply read their descriptions and invent an alternative interpretation.

Use existing native controls and real application functionality. Do not introduce demonstration controls or simulated functionality from the prototypes.

## 4. PW8-A — Fixed mixer geometry

Implement the approved aligned mixer design.

### COMPACT mode

- Three permanently visible insert slots.
- One fixed overflow row for slots 4–8.
- Empty slots retain their allocated space.
- Display hidden occupied insert counts and relevant automation/modulation indicators.
- Adding or removing effects must never alter fader travel.

### FULL mode

- Eight permanently visible insert slots per applicable channel.
- Identical fader travel across all channels.
- Identical meter height.
- Identical physical positions for corresponding dB values.
- No channel-specific resizing based on populated effects.

### FADERS mode

- Maximise fader and meter travel.
- Retain channel identification, level readouts and applicable mute/solo controls.

### Return and master alignment

Implement the approved grey spacer design.

- SEND A and SEND B have a neutral grey, non-interactive spacer immediately below PAN.
- Reserve the space occupied by the two missing send rows and their internal gap.
- Align their destination labels, G1–G8 routing buttons, faders and meters with the corresponding track and subgroup controls.
- Preserve the return PAN position above the spacer.
- Reserve the unsupported routing area on the master using the approved grey panel.

These areas must not introduce new routing controls or interactive targets.

Apply the alignment rules consistently to tracks, subgroups, returns and master.

Preserve 4 WIDE, 8 CHANNELS, ALL 16, bank navigation, modulation, automation, routing and existing mixer workflows.

## 5. PW8-B — DRAW modulation editor

Implement the exact approved DRAW LFO enhancements.

### Grid

- Selectable 8, 16 and 32 divisions per modulation cycle.
- Default to 16 divisions for new DRAW editors.
- Clearly distinguish major beat divisions and minor subdivisions.
- Grid resolution remains independent of the LFO's playback rate.

### Snap

- Independent horizontal SNAP ON/OFF.
- Optional Y SNAP, off by default.
- Grid and snap changes must not reposition existing points or alter playback.

### Editing

- Drag existing points.
- Double-click to add points.
- Right-click to delete interior points.
- Protect cycle endpoints.
- Retain free drawing and point editing modes.
- Preserve native capacity limits and valid point ordering.

### Individual curve adjustment

- Each non-flat segment has its own visible diamond curvature handle.
- Drag vertically to bend the slope upwards or downwards.
- Support ascending and descending slopes.
- Independent signed curvature for every segment.
- Reset an individual segment to linear.
- Preserve exact endpoints without unintended overshoot.
- Provide the approved selected-segment inspector controls.

The displayed curve must represent the actual evaluated modulation signal, not merely a visual approximation.

Apply the same editor to DRAW 1–4 across all instrument and mixer modulation banks.

Preserve:

- Eight standard LFOs.
- Four drawn LFOs.
- Eight envelopes.
- Shared instrument modulation banks.
- Independent mixer modulation banks.
- Existing trigger, sync, phase and polarity options.
- Drag-and-drop assignment.
- Right-click mapping.
- Per-destination depth.
- Modulation rings.
- Project-wide modulation matrix.
- Automation lanes.

Ensure undo/redo, project persistence and compatibility with existing saved shapes.

No modulation engine redesign unrelated to this enhancement.

## 6. PW8-C — Keyboard shortcuts reference

Add **Keyboard Shortcuts…** directly beneath **All Commands…** in the existing Help menu.

Provide a searchable POLAR pop-up containing the actual implemented shortcuts, grouped by:

- Transport.
- Pattern editing.
- Sequence and blocks.
- Instruments.
- Mixer.
- Modulation and automation.
- Navigation.
- Project and file operations.
- Other supported commands.

Display the correct macOS and Windows key combinations and identify context-dependent shortcuts.

Use the existing shortcut inventory and actual keyboard handlers as the source of truth.

Do not invent shortcuts or create another unrelated shortcut system.

Opening, searching or closing this reference must not execute commands, alter the project or interrupt playback.

Escape and Close must restore the previous keyboard focus.

Retain F1 Help and the existing All Commands command palette.

## 7. PW8-D — Direct effect and plug-in loading

Implement the approved direct insert loading workflow.

Remove the redundant:

- EFFECT selector button.
- PLUG-IN loader button.

Retain the effect name, PRESETS, BYPASS, DEFAULTS, navigation and applicable floating plug-in controls.

The agreed interaction is:

- Single-click an empty slot: select it.
- Double-click an empty slot: open the existing effect browser.
- Enter on a focused empty slot: keyboard equivalent.
- Single-click a populated editor slot: show its controls.
- Right-click a populated slot: existing effect management menu.

Retain replacement, bypass, copy, cut, paste, duplicate, presets and removal where applicable.

The browser must support built-in effects and AU/VST plug-ins through the existing unified loading workflow.

Apply consistently to:

- Instrument FX.
- Track FX.
- Subgroup FX.
- Send A and B FX.
- Master FX.

Preserve the previously agreed mixer click and Shift-click behaviour.

Do not change effect identities, existing assignments, audio processing or project compatibility. Cancellation must leave the original effect and its settings unchanged.

## 8. PW8-E — Outstanding studio feedback

The owner is continuing PW.7 testing.

Keep a consolidated register of new feedback and incorporate confirmed corrections into PW.8 where appropriate.

Do not mark previously reported faults as owner-accepted merely because an automated test passed.

In particular, retain the owner-confirmation status of A2, A8, A9 and D3.

NEW-079 and NEW-087 remain deferred under their existing decisions unless the owner explicitly changes their priority.

Do not undertake speculative changes to correct faults that have not been reproduced or understood.

## 9. Engineering and regression protection

Preserve all accepted PW.7 functionality.

Pay particular attention to:

- Existing songs, instruments and effect presets.
- Legacy modulation compatibility.
- Existing automation.
- Keyboard focus.
- Floating AU/VST windows.
- Mixer routing and subgroup behaviour.
- Master and monitor separation.
- Audio timing and latency.
- Heritage DSP protection.
- Project save, load and undo.
- CPU and rendering performance.

No unnecessary project format changes, dependency upgrades or architectural refactoring.

Use appropriate gated compatibility mechanisms if the new curve representation requires additional saved data.

## 10. Visual acceptance

The owner must not receive another interpretation of the approved designs.

Capture actual application screenshots and compare them against the binding HTML references at matching viewport sizes.

Include:

- 1280 × 800.
- 1440 × 940.
- 1920 × 1080.
- 2056 × 1224.
- Minimum supported viewport.

Verify mixer alignment with varying numbers of occupied inserts, including empty slots and gaps.

Verify DRAW editing at both 16 and 32 divisions, with snap enabled and disabled, and independent curved segments.

Verify the shortcut reference and direct loading workflow.

Check for clipping, overlapping controls, poor readability and inconsistent spacing.

Screenshots alone do not constitute functional validation.

## 11. Permanent build reliability

The repeated PW.7 DMG failures were unacceptable. Do not repeat that development process.

Retain every successful safeguard introduced during PW.7 recovery:

- GitHub-hosted Apple Silicon runners.
- Compilation caches.
- Compile once and isolated native test jobs.
- Build identity matching.
- Mandatory preflight job and artifact verification.
- Dependency mismatch failure.
- Workflow negative-control tests.
- Resource and progress monitoring.
- Immediate diagnostic evidence retention.
- Crash and subprocess handling.
- Prevention of recursive plug-in scanning test processes.
- Native application launch verification.
- DMG verification, mounting and application comparison.

Do not redesign the working pipelines without demonstrated necessity.

Run inexpensive Linux, GUI, compatibility and workflow validation first.

Do not weaken tests, increase limits simply to obtain a pass, suppress failures or count skipped checks as successful.

Do not install development software on the owner's MacBook.

**This instruction authorises development and inexpensive validation, not a new paid Mac build.**

Prepare one consolidated PW.8 candidate for ChatGPT's independent engineering review. Following review and the owner's build approval, use the established successful preflight and delivery procedure.

## 12. Roadmap reconciliation

ChatGPT's latest assessment is that approximately 49 of the 52 distinct original requirements are implemented at engineering level.

Reconcile the production workflow register against the latest code and evidence rather than relying on its outdated totals.

Keep separate statuses for:

- Implemented.
- Engineering validated.
- Native validated.
- Owner accepted.
- Partial.
- Deferred.
- Not started.

Preserve the remaining original requirements:

- Item 25: animated genome logo.
- Item 27: independent per-track grid.
- Item 34: Twisted Drum Lab.

Prepare the recommended next implementation sequence for remaining Beta 4, Beta 5 and Beta 6 work.

Do not begin unrelated roadmap features or additional skins within PW.8.

Graphite, Silver, Dark III, Heritage variants and custom application colours remain deferred until the main development stages are complete.

## 13. Delivery to ChatGPT for independent review

At the end of the consolidated development cycle, provide:

1. PW.8 candidate commit and branch.
2. Changes implemented under PW8-A to PW8-E.
3. Actual screenshot comparisons against the approved mock-ups.
4. Automated test results and regression evidence.
5. Project compatibility evidence.
6. Performance findings.
7. All unresolved, failed, deferred or untested areas.
8. Updated roadmap and requirements register.
9. A focused owner studio checklist covering changes and directly affected existing functionality.
10. A recommendation on native build readiness.

Update STATUS.md and the appropriate engineering records.

Work continuously in one development stream. Do not create unnecessary checkpoints, repeat already completed research or request routine approvals.

No merge to main, production release or replacement of the verified PW.7 download.

Proceed with PW.8 now.