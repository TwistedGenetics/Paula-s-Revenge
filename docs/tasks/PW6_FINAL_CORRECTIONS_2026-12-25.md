PAULA PW.6 — Revised Final Correction Package

Branch: pw/mod-v4
Reviewed checkpoint: 6dc5c53037b9afea3a2fcdf60cd753f9f9979bd9

1. Owner authorisation

PW.6 is provisionally accepted, subject to the following corrections.

This instruction supersedes the previous PW.6 R01–R05 independent review prompt.

Jamie approves the current unified modulation design, permanent POLAR navigation bar, project modulation matrix and hosted parameter interface.

Do not redesign the interface again.

The priority is to complete PW.6 efficiently and deliver one consolidated Mac studio candidate.

2. R01 — Instrument filter and envelope modulation

Implement modulation of applicable continuous instrument PARAMS controls, including:

* Filter cutoff and resonance.
* Filter envelope amount.
* Filter drive, mix and character where supported.
* Filter envelope ADSR.
* Amplitude envelope ADSR.
* Other compatible continuous parameters.

Use the instrument’s existing shared modulation bank.

Ensure consistency with the approved modulation workflow:

* Drag-and-drop assignment.
* Right-click assignment.
* Coloured modulation rings.
* Mouse-adjustable per-destination signed depth.
* Live modulation indication.
* Project matrix integration.
* Individual route removal.
* Undo/redo and save/reopen.

The modulation must affect the actual DSP, not merely the graphical controls.

Preserve existing project sound, envelope behaviour and heritage compatibility. Avoid unnecessary DSP rewrites.

Clearly identify any parameter that genuinely cannot support safe modulation.

3. R02 — Legacy modulation: reduced scope

Owner decision: full legacy modulation interface integration is no longer required.

Jamie has only one completed song with minimal legacy modulation assignments.

The following requirements remain:

* Preserve existing project playback.
* Retain the legacy compatibility engine where necessary.
* Display existing legacy assignments in the project modulation matrix.
* Allow individual legacy routes to be removed through the matrix.
* Ensure removed routes stop contributing to the destination.
* Preserve unrelated modulation and automation.

The following requirements are withdrawn:

* Full legacy modulation ring integration.
* Full legacy right-click integration on every parameter.
* Automatic conversion of legacy assignments to the new modulation system.
* Extensive development of legacy-specific editing functionality.

The owner accepts the limited legacy workflow. Do not perform an unnecessary migration or major engineering overhaul to modernise the historical modulation system.

All newly created modulation assignments must use the approved unified modulation system and provide its complete functionality.

4. R03 — Reliable AU/VST parameter LEARN

Improve the reliability of the five assignable hosted parameter dials.

LEARN must capture the intended parameter when the owner moves a control in the native floating plug-in editor.

Where supported, use reliable parameter-change gesture notifications rather than relying exclusively on the largest parameter-value change.

Prevent existing modulation or automation from causing an unrelated parameter to be learned.

Provide:

* Clear armed learning state.
* Cancellation.
* Stable parameter identity.
* Automatic disarming after successful learning.
* Manual parameter selection as an alternative.

Verify learning with playback stopped and running, including while another parameter is being modulated or automated.

Avoid unnecessary changes to the existing plug-in hosting architecture.

5. R04 — Intermittent allocation test

Review PR-AUD-009 and its existing evidence.

Maintain strict audio-thread allocation protection.

Distinguish unrelated JUCE timer-thread allocations from genuine real-time audio-thread allocations where this can be done reliably.

Do not weaken tests simply to obtain a passing result.

Keep genuine unresolved failures documented.

6. R05 — Modulation performance

Retain the completed unused-source optimisation.

Prioritise realistic studio workloads, particularly the owner’s MacBook Pro M2 Max configuration:

* 48 kHz.
* 256-sample buffer.
* Multiple instruments.
* Built-in and hosted effects.
* Mixer and subgroup modulation.
* Active automation.

Document existing extreme-case performance limitations.

Do not undertake a major engine redesign to optimise hypothetical projects with every available modulation source and destination active unless there is evidence of an actual production problem.

Do not compromise existing project sound or modulation behaviour.

7. Preserve completed PW.6 functionality

All previously implemented and approved functionality must remain intact:

* Eight standard LFOs per bank.
* Four drawable LFOs per bank.
* Eight envelopes per bank.
* Independent instrument and mixer-channel banks.
* Shared instrument modulation across EDIT, PARAMS and FX.
* FREE, SONG, TRACK, INSTRUMENT and MANUAL triggering.
* Independent rate and trigger configuration.
* Unified fixed-bottom modulation dock.
* Thick interactive modulation rings.
* Project modulation matrix.
* Five assignable AU/VST dials.
* Sequencer automation and visual indicators.
* Permanent POLAR navigation bar.
* Floating native plug-in editors.
* Hidden-by-default hosted parameter list.
* Full mixer fader travel when modulation is closed.
* BLOCK page arrow correction.
* Cmd+I correction.
* Direct mixer FX opening and Shift-click settings.
* Built-in synth PARAMS default page.
* Independent MONITOR volume.
* Correct master metering.
* Existing project compatibility.

POLAR remains the sole interface development priority.

8. Final validation

Run the appropriate final regression checks:

* GUI suite.
* Engine suite.
* Heritage compatibility.
* File-format tests.
* Clang/FMA preflight.
* Relevant sanitizers.
* Modulation mapping and route removal.
* Persistence and undo/redo.
* Real-time safety.
* Representative performance workloads.

Update the engineering report, roadmap, defect register and owner acceptance checklist.

Clearly identify results that require native macOS testing.

9. Delivery discipline

Continue development immediately in one continuous stream.

Do not introduce additional features, redesigns, speculative architecture changes or unnecessary approval checkpoints.

Complete these corrections and return the exact candidate commit for independent engineering review.

The next objective is one consolidated PW.6 Mac studio build following owner authorisation.

Preserve the existing PW.5 DMG as a fallback.

No paid Mac build, production merge or release is authorised by this instruction.