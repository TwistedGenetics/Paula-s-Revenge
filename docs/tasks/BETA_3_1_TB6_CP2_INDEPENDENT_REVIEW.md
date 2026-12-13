# TWISTED TRACKER — Test Build 6
## Checkpoint 2 Independent Engineering Review and Continuous Development Instruction

Checkpoint 2 at commit 1826a8b, implementation commit d48253f, has been reviewed.

Provisional engineering acceptance is granted for:

- D1 — Expanded TABLE commands.
- NEW-044 — Legacy TABLE compatibility protection.
- D2 — Gated v41 song format.
- D4 — Option B compact 12-unit / 36 px rotary controls.
- Unified TABLE command entry.
- Coloured POLAR module borders.

Reported Linux validation:

- CTest: 33/33.
- GUI regression: 1144/1144.
- Heritage reference renders: 152/152 unchanged.
- COMPAT-005 passed.

These results do not constitute native platform or final owner acceptance.

All seven previously approved engineering decisions remain in force.

## 1. TABLE command implementation

Retain the new TABLE commands:

- 0xy — Arpeggio.
- 3xx / Gxx — Pitch glide.
- 4xy — Vibrato.
- 7xy — Tremolo.
- 5xy / 6xy — Combined pitch and volume effects.
- Axy — Volume slide.
- EDy — Delayed table row.
- Kxx — Probability.
- X0y / X3y — Random pitch and sample position.
- Yxx — Macro glide.
- !xy — Dub delay throw.

Preserve existing E9 and EC semantics, TABLE execution timing, note OFF behaviour, and $xx / &xx selection and precedence.

Retain the NEW COMMANDS compatibility switch.

Existing songs must not change their sound merely because previously unsupported commands have become available.

Extend deterministic regression coverage for every new command, including parameter boundaries, combined commands, overlapping voices, table termination and interaction with sequencer effects.

Specifically verify the newly introduced behaviour of synth and sample voices, delayed table rows, probability, pitch offsets and macro interpolation.

Do not silently alter any command semantics already approved.

## 2. Shared modulation engine — next priority

Proceed with extending the existing ModEngine.

Do not introduce a duplicate modulation framework.

Implement the approved functionality:

- ADSR envelopes.
- Editable multi-stage envelopes.
- LFO offset.
- LFO delay and fade-in.
- Unipolar and bipolar operation.
- One-shot operation.
- Editable LFO waveforms.
- Extended step modulation.
- 8, 16 and 32-step patterns.
- Swing and smoothing.
- Tempo synchronisation.
- Retrigger behaviour.

Maintain deterministic modulation execution and clearly defined parameter precedence.

Reuse the existing modulation routing, automation and undo infrastructure.

Preserve the existing behaviour of songs that do not use these new capabilities.

## 3. Modulation capacity evaluation

Complete the previously requested comparison of 16, 32 and 64 modulators.

Measure:

- CPU usage.
- Memory consumption.
- Maximum routing capacity.
- Worst-case processing load.
- Audio-thread safety.
- Song-format implications.
- Performance at different sample rates and buffer sizes.

The proposed new FX devices will make greater use of LFOs and envelopes, so the current 16-modulator limit must be properly evaluated.

Do not silently increase the capacity.

Do not steal or overwrite existing modulation assignments.

Present the recommended capacity with engineering evidence while continuing all other approved work.

## 4. POLAR built-in FX modulation panels

Implement the editable modulation panels within the standardised POLAR FX device interface.

Maintain the owner's explicitly approved Option B design:

- 36 logical pixel knobs at the reference window size.
- Identical knob dimensions across built-in effects.
- Consistent device layouts.
- Subtle coloured metallic module borders.
- Recessed backgrounds.
- Consistent parameter labels and values.
- Collapsible modulation sections.

Provide appropriate editable tabs:

- LFO 1.
- LFO 2.
- ENV 1.
- ENV 2.
- FOLLOWER.
- STEP.

Only display functionality supported by the selected effect.

Use consistent waveform and envelope graph dimensions.

All graphical editing must correspond to actual DSP functionality.

Retain the existing three FX slots, macros, automation, routing and native AU/VST3 editor functionality.

## 5. Built-in FX modernisation

Continue the previously approved WP7 effect upgrades.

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

Reconcile every upgrade against the existing DSP implementation.

Do not unnecessarily replace working algorithms or duplicate existing functionality.

Apply parameter-specific smoothing only where appropriate and consistent with D3.

Preserve legacy playback and intentional vintage DSP characteristics.

Do not activate experimental DSP.

## 6. Rhythmic GATE

Implement the approved D7 rhythmic GATE mode within TREMOLO.

Provide editable rhythmic step patterns, tempo synchronisation, swing, depth, smoothing, retriggering and loop behaviour.

Preserve existing TREMOLO and AUTO-PAN functionality.

The GATE mode must be particularly suitable for Jungle, Drum & Bass, Speed Garage and UK Garage.

## 7. Factory preset libraries

Continue development towards:

- 512 factory TABLE presets.
- 512 factory built-in FX presets.

Total target: 1024 factory presets.

Retain the existing factory and user presets.

Use the newly implemented TABLE commands and FX modulation features throughout the libraries.

Prioritise genuinely useful musical variations, including:

- Amen and Apache break manipulation.
- Classic Jungle drum programming.
- Retriggers, rolls and stutters.
- Reese bass modulation.
- Bristol-style dark bass movement.
- Dub delay effects.
- Rhythmic gating.
- Garage bass movement.
- Vintage sampler degradation.
- Atmospheric modulation.
- Creative pitch and filter movement.

Avoid near-identical duplicates and arbitrary random variations.

Provide meaningful names, descriptions, categories and compatible instrument or effect identification.

Implement the approved preset browser improvements, including search, category filtering, preview and safe loading.

The factory TABLE library must remain independent of the 255 per-song TABLE BANK slots.

Never silently overwrite occupied slots or existing user presets.

Validate every preset against actual supported functionality.

## 8. Song-format compatibility

Extend the approved gated v41 format to support the new modulation data.

Maintain the existing compatibility gates.

Songs that do not use new functionality must retain their existing compatible format.

Older versions must reject unsupported song formats safely.

Test existing song loading, saving, reopening, modulation routing, factory preset loading, undo and redo.

Do not introduce further format increments without approval.

## 9. DSP-Lab coordination

Complete the DSP-Lab request and reconcile all relevant existing research.

Validate:

- LFO frequency and timing accuracy.
- Envelope timing and curve accuracy.
- Parameter smoothing.
- Filter stability.
- Delay and reverb feedback stability.
- Aliasing.
- Audio continuity.
- Transient preservation.
- Output levels.
- CPU and memory consumption.
- Real-time safety.

Keep deterministic regression tests separate from timing measurements.

Do not weaken performance thresholds to achieve passing results.

Do not modify DSP-Lab production code without separate approval.

## 10. Outstanding reliability issues

Keep the existing engineering issue register current.

Retain NEW-043 as an outstanding Windows plugin editor issue.

Investigate and correct it where practical without disrupting the approved Test Build 6 development programme.

ASIO remains a mandatory Windows distribution gate.

Do not delay a successful macOS build because of unrelated Windows failures.

Do not reopen deferred PF-013 reverb throws during this development cycle.

## 11. Mandatory regression and heritage protection

Preserve:

- All 152 heritage reference renders.
- Intentional Amiga, Akai and 8-bit playback behaviour.
- Existing TABLE behaviour and compatibility.
- Existing song compatibility.
- CHOPPAGE.
- All manually saved slice points.
- Other interface skins.
- Approved POLAR styling.
- Test Build 5 native plugin editor corrections.
- Existing automation and modulation functionality.

Complete the outstanding ASan, UBSan and appropriate TSan validation.

Retain meaningful planted controls.

Do not introduce audio-thread allocation, blocking operations or unnecessary locking.

Do not weaken or remove existing regression tests.

## 12. Continuous development

Checkpoint 2 has received provisional engineering acceptance.

There are no new routine implementation approvals required.

Continue autonomously through the remaining approved WP1–WP15 programme.

Do not stop after each modulator, effect, preset category or development checkpoint.

Do not repeatedly return progress reports instead of progressing implementation.

Commit and document completed work packages, then continue directly to the next approved task.

Escalate only genuine compatibility, architecture, DSP, reliability, licensing or budget decisions.

If an individual work package encounters a blocker, continue independent approved work elsewhere.

Respect Music Production Protection and existing GitHub Actions budget restrictions.

## 13. Consolidated Test Build 6 delivery

Prepare one consolidated Test Build 6 candidate containing the approved TABLE and FX Modernisation Programme.

Keep Test Builds 1–5 untouched as fallbacks.

Do not initiate individual packaging runs for intermediate work packages.

Provide:

- Final source commit.
- Completed work-package register.
- TABLE command compatibility matrix.
- Built-in FX capability matrix.
- Modulation routing matrix.
- Modulator capacity evaluation.
- Factory TABLE preset inventory.
- Factory FX preset inventory.
- DSP-Lab evidence.
- Regression and sanitizer results.
- CPU and memory measurements.
- Actual POLAR application screenshots.
- Outstanding limitations.
- One consolidated incremental owner-testing checklist.

Submit the completed candidate for independent engineering review and packaging approval.

Do not merge to main.

Proceed immediately and continuously.