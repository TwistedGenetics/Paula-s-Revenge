# TWISTED TRACKER — Test Build 6
## Phase 1 and Checkpoint 1 Independent Engineering Review

The Phase 1 specifications and Checkpoint 1 at commit fed512f have been reviewed.

Provisional engineering acceptance is granted for WP1 TABLE command entry integration and WP4 standardised POLAR built-in FX controls, subject to consolidated validation.

This instruction supplements the existing WP1–WP15 TABLE and FX Modernisation Programme. All previously approved requirements remain in force.

## D1 — Expanded TABLE commands: APPROVED

Implement expanded TABLE commands with compatibility protection.

- Use the same command entry system as the main sequencer.
- Use the shared command registry.
- Implement compatible Class B and Class C commands.
- Preserve existing TABLE command semantics.
- Preserve E9 and EC behaviour.
- Preserve $xx and &xx functionality and precedence.
- Existing songs containing previously inert commands must retain their original playback unless the owner explicitly enables the new behaviour.
- Make the new command behaviour opt-in where compatibility could be affected.

Document command execution, timing, precedence and modulation interactions.

## D2 — Gated v41 song format: APPROVED

Implement gated v41 song data where required by the new functionality.

- Only write v41 when a song uses functionality requiring it.
- Songs that do not use new functionality retain their existing compatible format.
- Earlier builds must reject unsupported formats safely.
- Do not silently migrate or reinterpret existing song data.
- Preserve existing factory and user presets.
- Validate save, reload and backward compatibility.

## D3 — FX parameter smoothing: APPROVED WITH RESTRICTIONS

Implement appropriate parameter smoothing and interpolation for enhanced FX modulation.

- Preserve legacy song playback.
- Preserve original effect behaviour when enhanced modulation is disabled.
- Avoid introducing a universal arbitrary 5 ms smoothing constant.
- Use parameter-specific smoothing appropriate to the DSP algorithm.
- Validate through DSP-Lab.
- Preserve intentional vintage degradation.
- Preserve intentional tape-delay pitch movement.
- Prevent unwanted zipper noise, instability and discontinuities.

Do not modify the protected vintage playback engines.

## D4 — POLAR rotary knob size: OPTION B FORMALLY APPROVED BY OWNER

The owner has reviewed the available size options and explicitly selected Option B.

The mandatory built-in FX knob standard is:

- 12 POLAR units.
- Approximately 36 logical pixels at the 1440 × 940 reference window size.
- Identical rotary knob sizes across all built-in FX devices at the same application scale.
- Consistent spacing, typography and parameter-value positioning.

Do not use Option A's 57 px knobs.

The owner dislikes excessively large rotary controls.

Devices containing fewer parameters must never enlarge their knobs to fill unused space.

Devices containing more parameters should use additional rows, tabs or collapsible sections.

Maintain a consistent device layout, header height and visual hierarchy across all 25 existing built-in effects and any approved extensions.

Ensure that controls remain legible at all supported application window sizes.

This decision applies to built-in FX controls only. Do not modify third-party AU/VST3 native editor dimensions.

## D5 — Coloured POLAR module borders: APPROVED

The owner particularly likes the coloured module borders used throughout the POLAR synthesizer interface.

Apply the same design language consistently across built-in effects.

Use restrained metallic category accents:

- Filters: cyan.
- Distortion and saturation: amber.
- Delay: blue.
- Reverb: violet.
- Modulation: turquoise.
- Dynamics: muted gold.
- EQ: blue-green where applicable.
- Vintage degradation: muted orange.

Maintain subtle outlines and recessed dark metallic backgrounds.

Reserve stronger cyan illumination for active and selected controls.

Avoid excessive brightness, oversized borders or distracting animation.

Reuse existing POLAR styling components wherever practical.

## D6 — PF-013 reverb throws: DEFERRED

Keep PF-013 reverb throws outside this development cycle.

Preserve existing delay throw functionality and command mappings.

Do not reuse reserved command codes or introduce conflicting symbols.

Continue with the approved delay modulation improvements.

## D7 — Rhythmic gate: APPROVED

Implement rhythmic GATE as a mode of the existing TREMOLO effect where technically appropriate.

Provide:

- Editable rhythmic step patterns.
- 8, 16 and 32-step operation.
- BPM synchronisation.
- Swing.
- Smoothing.
- Depth.
- Retrigger.
- Looping.
- One-shot operation where appropriate.

Preserve existing TREMOLO and AUTO-PAN functionality.

## Shared modulation architecture

Extend the existing ModEngine.

Do not create a duplicate modulation framework.

Implement editable device-level modulation panels as views of the shared modulation engine.

Provide compatible effects with:

- Editable LFOs.
- ADSR envelopes.
- Multi-stage envelopes.
- Envelope followers.
- Rhythmic step modulation.
- Modulation destination selection.
- Depth and polarity.
- Tempo synchronisation.
- Retrigger and one-shot modes.
- Automation integration.

Only expose modulation sources and parameters that are actually supported by the selected device.

Use collapsible modulation sections to maintain the compact POLAR appearance.

Investigate the practical limitations of the existing 16-modulator capacity.

Compare 16, 32 and 64 modulators, documenting:

- CPU requirements.
- Memory requirements.
- Song-format implications.
- Real-time safety.
- Maximum simultaneous routing capacity.
- Worst-case processing load.
- Compatibility.

Do not silently increase capacity or steal existing modulation slots.

## Built-in FX upgrades

Continue the approved effect modernisation programme covering the existing 25 built-in FX devices.

Prioritise:

1. FILTER, AUTO-FILTER and MORPH.
2. DELAY, DUB, TAPE, BBD and MULTI-TAP.
3. DRIVE and PHAT CRUSHER.
4. REVERB, VAST, SPACE, ROOMS and SPRING.
5. FLANGER and PHASER.
6. CHORUS, ENSEMBLE and DIMENSION.
7. FREQ SHIFTER and RING MOD.
8. TREMOLO, AUTO-PAN and rhythmic GATE.
9. COMPRESSOR and compatible dynamics improvements.

Reconcile all proposed functionality against the existing implementation.

Do not duplicate existing DSP capabilities or unnecessarily replace working algorithms.

All new modulation must remain disabled by default for legacy songs.

## Factory TABLE preset library

Continue development towards 512 musically useful factory TABLE presets.

Retain the existing factory presets and user tables.

Prioritise:

- Jungle.
- Drum & Bass.
- Speed Garage.
- UK Garage.
- Breakbeat manipulation.
- Retriggering.
- Pitch movement.
- Reese bass modulation.
- Rhythmic gating.
- Vintage tracker techniques.

Use newly supported TABLE commands wherever musically appropriate.

Provide searchable categories, meaningful names, descriptions and appropriate instrument recommendations.

Keep the factory library independent of the 255 per-song TABLE BANK slots.

Do not silently overwrite occupied bank slots.

## Factory FX preset library

Continue development towards 512 musically useful factory built-in FX presets.

Retain existing factory and user presets.

Use the new modulation capabilities throughout the library.

Prioritise musical usefulness over numerical targets.

Avoid near-identical presets, arbitrary random variations and unsupported parameter combinations.

Provide category filtering, search, descriptions and compatible effect identification.

Validate preset values, output levels, feedback stability and modulation behaviour.

Combined factory preset target: 1,024.

## DSP-Lab validation

Coordinate all new DSP work with DSP-Lab.

Reuse existing research and validated algorithms wherever appropriate.

Measure:

- Modulation timing and accuracy.
- Envelope accuracy.
- Parameter smoothing.
- Filter stability.
- Delay and reverb feedback stability.
- Aliasing.
- Audio continuity.
- CPU overhead.
- Memory requirements.
- Real-time safety.

Test supported sample rates and buffer sizes.

Keep deterministic regression tests separate from timing measurements.

Do not weaken existing tests or thresholds.

Do not claim native platform validation from Linux-only evidence.

## Mandatory protections

- Preserve all 152 heritage reference renders.
- Preserve intentional Amiga, Akai and 8-bit playback behaviour.
- Preserve existing song compatibility.
- Preserve CHOPPAGE.
- Preserve all manually saved slice points.
- Preserve other skins.
- Preserve approved POLAR styling.
- Preserve Test Build 5's native plugin editor corrections.
- Preserve existing automation and modulation.
- Preserve existing three-slot FX architecture.
- Do not activate experimental DSP.
- Do not add unused experimental controls.
- Do not introduce audio-thread allocation or blocking operations.
- Do not introduce unnecessary architecture changes.
- Do not weaken regression tests.

## Continuous development instruction

All seven outstanding Phase 1 decisions have now been addressed within this brief.

Continue autonomously through the approved WP1–WP15 programme.

Do not stop after individual work packages.

Do not request further routine implementation approval.

Do not reopen settled decisions.

Do not repeatedly return progress reports instead of continuing development.

Only escalate genuine unresolved compatibility, architecture, DSP, reliability, licensing or budget decisions.

Complete the implementation, factory preset libraries, documentation, regression testing, sanitizer testing, heritage validation and DSP-Lab reconciliation.

Respect Music Production Protection and the existing GitHub Actions budget.

## Test Build 6 delivery

Prepare one consolidated Beta 3.1 Test Build 6 candidate.

Do not create separate builds for individual effects or work packages.

Keep Test Build 5 and earlier builds untouched as fallbacks.

Provide:

- Final source commit.
- Completed work-package register.
- TABLE command compatibility matrix.
- Built-in FX capability matrix.
- Modulation destination matrix.
- Factory preset inventory.
- DSP-Lab evidence.
- Regression and sanitizer results.
- CPU and memory measurements.
- Actual POLAR screenshots showing the approved Option B controls.
- One incremental owner-testing checklist.
- Any outstanding limitations.

Submit the consolidated candidate for independent engineering review and packaging approval.

Do not merge to main.

Proceed immediately and continuously.