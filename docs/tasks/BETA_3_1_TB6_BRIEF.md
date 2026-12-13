# TWISTED TRACKER — TABLE & FX MODERNISATION PROGRAMME

## Beta 3.1 — Test Build 6 Development Brief

### Programme objectives

The owner requires a significant upgrade to the TABLE system, built-in effects engines, FX interfaces, modulation capabilities and factory preset libraries.

The objectives are:

- Unified sequencer and TABLE FX command entry.
- Expanded TABLE FX command functionality.
- Standardised compact built-in FX interfaces.
- Consistent coloured POLAR module borders.
- Editable LFOs and envelopes for compatible effects.
- Expanded built-in effect modulation capabilities.
- 512 factory TABLE presets.
- 512 factory FX presets.
- Integration between TABLE, FX, automation and modulation.
- Independent DSP-Lab validation.
- Preservation of existing sound engines and song compatibility.

This brief supersedes the previous individual TABLE and built-in FX development prompts.

Keep the corrected Test Build 5 available as a fallback. Do not modify its integration branch or replace its artifacts.

---

# WP1 — Unified TABLE and sequencer FX command entry

The TABLE editor must provide the same FX command entry experience as the main sequencer.

Implement consistency across:

- Keyboard command entry.
- Right-click command selection.
- Command categories.
- Command symbols and names.
- Hexadecimal parameter entry.
- Parameter navigation and editing.
- Context-sensitive help.
- Valid parameter ranges.
- Clearing commands.
- Copy and paste.
- Undo and redo.
- Keyboard shortcuts.
- Command selection and highlighting.

Reuse the existing shared command registry, menu components and input-handling infrastructure wherever practical.

Do not unnecessarily duplicate command definitions.

The TABLE editor should feel like an extension of the main sequencer rather than a separate editing system.

---

# WP2 — Expanded TABLE FX command support

Audit every existing sequencer FX command.

Produce a complete compatibility matrix documenting:

- Command symbol and name.
- Existing sequencer functionality.
- Existing TABLE functionality.
- Parameter ranges.
- Execution timing.
- Voice, instrument and track scope.
- Compatibility with TABLE.
- Interaction with automation and modulation.
- Existing regression coverage.
- Required implementation changes.

Classify commands as:

A. Already fully supported.

B. Directly compatible.

C. Requires TABLE-specific execution semantics.

D. Inappropriate for TABLE execution.

Implement all compatible commands.

Evaluate:

- Pitch slides.
- Portamento.
- Vibrato.
- Tremolo.
- Arpeggiation.
- Volume control.
- Volume slides.
- Panning.
- Sample offset.
- Sample playback direction.
- Retriggering.
- Rolls.
- Note gating.
- Filter cutoff.
- Filter resonance.
- Instrument modulation.
- FX parameter modulation.
- Macro commands.
- Compatible automation commands.
- Other existing sequencer commands.

These are candidate functionalities, not authorisation to invent arbitrary new command symbols.

Reconcile the implementation with the existing command registry and previously reserved command codes.

Commands affecting global transport, song position, pattern flow or unrelated tracks must not be blindly enabled.

Document why any command cannot be supported.

---

# WP3 — TABLE command execution and precedence

Establish deterministic execution rules for interactions between TABLE commands, sequencer commands, modulation and automation.

Define:

- Row and tick execution order.
- Command precedence.
- Parameter persistence.
- Parameter reset behaviour.
- Note triggering.
- Note retriggering.
- Note OFF.
- Table termination.
- Table looping.
- Instrument TABLE execution.
- TABLE BANK execution.
- $xx instrument table selection.
- &xx TABLE BANK selection.
- External plugin parameter interaction.
- MIDI instrument interaction.
- Existing automation interaction.
- FX modulation interaction.

Preserve the existing approved $xx and &xx behaviour.

Previously saved songs and tables must continue to sound as intended.

Do not silently reinterpret existing commands.

Any incompatible command semantics or necessary file-format changes require separate owner approval.

---

# WP4 — Standardised POLAR built-in FX interface

## Owner feedback

The built-in FX interfaces currently have inconsistent knob sizes and layouts between effects.

Some devices use excessively large rotary controls.

The owner dislikes this oversized appearance and requires a compact, consistent professional interface.

The owner particularly likes the coloured modular borders used throughout the POLAR synthesizer interface.

## Mandatory design system

Introduce a shared built-in FX device component and visual standard.

Proposed reference measurements:

- Rotary knob diameter: approximately 36 logical pixels.
- Consistent knob spacing.
- Consistent parameter label sizes.
- Consistent numerical value displays.
- Fixed device header height.
- Consistent preset selector position.
- Consistent bypass and enable controls.
- Consistent modulation controls.
- Consistent section padding.
- Consistent envelope and LFO graph heights.

Treat these dimensions as a proposed design baseline and verify them against the existing POLAR proportions before final implementation.

All controls may scale uniformly with the application's supported display scaling, but individual effects must never arbitrarily resize their knobs according to the number of available parameters.

A device with three knobs must use the same knob dimensions as a device with eight knobs.

Use additional rows, tabs or collapsible sections for devices with more parameters.

Do not enlarge controls simply to fill unused space.

## POLAR visual appearance

Retain:

- Dark recessed metallic panels.
- Subtle coloured module borders.
- Cyan illuminated selected controls.
- Existing POLAR typography.
- Existing modular section styling.
- Existing hover, pressed and disabled states.
- Existing keyboard focus indication.

Evaluate restrained effect-category accent colours, using the same visual language as the existing synthesizer modules:

- Filters: cyan.
- Distortion and saturation: amber.
- Delays: blue.
- Reverb: violet.
- Modulation effects: turquoise.
- Dynamics: muted gold.
- EQ: blue-green.
- Vintage degradation: muted orange.

These are proposed accents, not a requirement to introduce excessively bright rainbow styling.

The borders should remain subtle and metallic, with stronger illumination reserved for selected or active controls.

## Layout restrictions

Preserve:

- Existing three FX slots.
- Existing signal routing.
- Existing macro functionality.
- Existing automation functionality.
- Existing EQ page.
- Existing instrument workflow.
- Existing native AU/VST3 editor presentation.

Do not introduce additional FX slots or a new routing architecture merely because a design mockup depicts them.

The standardised control sizes apply to Twisted Tracker's built-in effects, not the native graphical interfaces of third-party AU/VST3 plugins.

Do not stretch, crop or redesign third-party plugin editors.

---

# WP5 — Built-in FX capability audit

Before implementing new modulation features, audit every existing built-in effect.

Document:

- Existing DSP algorithm.
- Existing parameters.
- Parameter ranges.
- Existing modulation capabilities.
- Existing LFO functionality.
- Existing envelope functionality.
- Existing preset support.
- Parameter smoothing.
- Automation compatibility.
- Stereo behaviour.
- Processing latency.
- CPU consumption.
- Stability limitations.
- Existing DSP-Lab evidence.
- Compatibility risks.

Determine which proposed features already exist, which are partially implemented and which require new DSP development.

Do not duplicate existing capabilities unnecessarily.

Do not replace existing sound algorithms merely to modernise their interfaces.

Where appropriate, preserve the original algorithm as the default mode and add enhanced modulation as an optional capability.

---

# WP6 — Shared FX modulation infrastructure

Introduce a reusable modulation framework for compatible built-in effects.

Target up to:

- Two independently editable LFOs.
- Two independently editable envelopes.
- Audio envelope follower where appropriate.
- Editable rhythmic step modulation where appropriate.

The exact number of modulators per effect must be justified by its functionality, CPU requirements and available destinations.

Not every effect requires every modulation source.

## LFO functionality

Support where applicable:

- Sine.
- Triangle.
- Saw.
- Reverse saw.
- Square.
- Sample-and-hold.
- Smooth random.
- Free-running frequency in Hz.
- BPM synchronisation.
- Straight timing.
- Dotted timing.
- Triplet timing.
- Rate.
- Depth.
- Phase.
- Offset.
- Delay.
- Fade-in.
- Bipolar modulation.
- Unipolar modulation.
- Free-running mode.
- Note retrigger mode.
- One-shot mode.

Provide an editable waveform display using the standard POLAR modulation panel.

## Envelope functionality

Evaluate and implement appropriate envelope types:

### ADSR

- Attack.
- Decay.
- Sustain.
- Release.
- Amount.
- Supported curve controls.
- Retrigger behaviour.

### Multi-stage envelopes

- Editable control points.
- Adjustable segment timing.
- Curve shaping.
- BPM synchronisation.
- Looping.
- One-shot operation.
- Defined retrigger behaviour.

### Audio envelope follower

- Input sensitivity.
- Attack.
- Release.
- Amount.
- Positive and negative modulation.
- Appropriate source selection.
- Optional sidechain input where supported by the existing architecture.

### Rhythmic modulation

- 8, 16 and 32-step patterns.
- Adjustable step values.
- BPM synchronisation.
- Swing.
- Smoothing.
- Depth.
- Pattern reset.
- Looping.
- One-shot operation.

## Triggering and scope

Define how note-triggered modulation works when multiple voices play simultaneously.

Distinguish between:

- Per-voice modulation.
- Per-instrument modulation.
- Per-FX-instance modulation.
- Track-level modulation.
- Audio-driven modulation.

Do not incorrectly apply per-note envelopes to shared post-mix effects.

Do not introduce a major voice-processing architecture migration without approval.

## Modulation routing

Provide:

- Modulation source.
- Destination.
- Amount.
- Polarity.
- Enable and bypass.
- Clear assignment.
- Undo and redo.
- Visual indication of modulated parameters.

Where practical, allow several destinations to use the same modulation source without duplicating the modulator.

Define deterministic interaction with TABLE commands, sequencer FX commands, macros and existing automation.

---

# WP7 — Built-in FX engine upgrades

The following requirements are proposed upgrades to be reconciled with the actual existing effects inventory.

Prioritise musical usefulness, reliability and CPU efficiency.

## 7.1 MOD FILTER — Very high priority

Evaluate:

- Additional appropriate filter modes.
- Cutoff modulation.
- Resonance modulation.
- Drive modulation.
- Editable LFOs.
- Note-triggered envelopes where technically appropriate.
- Audio envelope follower.
- Tempo-synchronised rhythmic filter movement.
- Modulation depth and polarity.

Target applications:

- Reese bass movement.
- Jungle basslines.
- Neuro-style modulation.
- Garage filter movement.
- Rhythmic breakbeat filtering.
- Acid-style sequences.

Validate filter stability, resonance limits, coefficient smoothing and behaviour at different sample rates.

## 7.2 MOD DELAY — Very high priority

Evaluate:

- Delay-time modulation.
- Feedback modulation.
- Wet/dry modulation.
- Stereo and pan modulation.
- Tempo-synchronised delay.
- Tape-style modulation.
- Ducking using an envelope follower.
- Envelope-controlled send or wet level.
- Feedback filtering.
- Ping-pong movement.
- Dub-style delay throws.

Reconcile delay throws with the existing PF-013 engineering work.

Do not repurpose reserved TABLE command symbols or conflict with previously approved command mappings.

Validate feedback stability, delay-buffer bounds, smoothing and intentional tape-style pitch movement.

## 7.3 MOD DISTORTION — High priority

Evaluate:

- Drive modulation.
- Tone modulation.
- Wet/dry modulation.
- Envelope-controlled saturation.
- Transient-sensitive drive.
- LFO-driven distortion movement.
- Appropriate level compensation options.

Preserve original distortion modes.

Any oversampling or anti-aliasing changes must be optional where necessary to preserve intentional vintage sound.

## 7.4 MOD CRUSHER — High priority

Evaluate:

- Bit-depth modulation.
- Sample-rate reduction modulation.
- Envelope-controlled degradation.
- LFO-controlled sample-rate movement.
- Wet/dry modulation.
- Transient-sensitive crushing.
- Tempo-synchronised degradation.

This effect is especially important for Jungle and old-school tracker production.

Preserve intentional aliasing, quantisation and vintage sampler characteristics.

Do not alter the protected 8-bit, Amiga or Akai playback engines.

## 7.5 MOD REVERB — High priority

Evaluate:

- Decay modulation where stable.
- Damping modulation.
- Wet-level modulation.
- Audio envelope-controlled ducking.
- Envelope-controlled reverb level.
- Gated reverb.
- Tail movement.
- Tempo-synchronised spatial effects.

Preserve existing approved reverb algorithms and tail behaviour.

Do not implement unrestricted unstable feedback modulation.

## 7.6 CHORUS — Medium priority

Evaluate:

- Editable modulation rate.
- Modulation waveform.
- Depth.
- Phase.
- Stereo width.
- Tempo synchronisation.
- Envelope-controlled depth.
- Envelope-controlled mix.

Preserve existing chorus modes and sound.

## 7.7 FLANGER — High priority

Evaluate:

- Editable LFO waveform.
- Rate.
- Depth.
- Phase.
- Feedback modulation.
- Tempo synchronisation.
- Envelope-controlled feedback.
- Envelope-controlled mix.

Validate delay-line modulation and feedback stability.

## 7.8 PHASER — High priority

Evaluate:

- Centre-frequency modulation.
- Editable LFO waveform.
- Rate.
- Depth.
- Feedback.
- Stereo phase.
- Tempo synchronisation.
- Envelope-controlled frequency and mix.

Validate stability at extreme modulation settings.

## 7.9 RING MODULATION — High priority

Where already supported or justified as an extension, evaluate:

- Carrier-frequency modulation.
- Carrier-waveform selection.
- Tempo-synchronised modulation.
- Envelope-controlled carrier frequency.
- Wet/dry modulation.
- LFO-controlled metallic movement.

Validate aliasing and document intentional vintage degradation separately from unintended DSP defects.

## 7.10 AUTO-PAN AND RHYTHMIC GATE — High priority

Evaluate:

- Editable LFOs.
- BPM-synchronised stereo movement.
- Phase.
- Depth.
- Stereo positioning.
- Rhythmic step patterns.
- Adjustable smoothing.
- Swing.
- Gate amount.
- Pattern reset and retrigger.
- Envelope-controlled movement.

Target:

- Garage bass rhythms.
- Jungle breaks.
- Trance-style gating.
- Stereo percussion.
- Syncopated rhythmic modulation.
- Stutter-style volume modulation.

## 7.11 COMPRESSOR AND DYNAMICS — Medium priority

Prioritise useful dynamics control rather than adding LFOs unnecessarily.

Evaluate:

- Editable attack and release.
- Detector behaviour.
- Sidechain filtering.
- Envelope follower.
- Gain-reduction display.
- Appropriate sidechain functionality.
- Parallel compression where supported.

Do not activate the experimental production limiter or modify approved dynamics algorithms without authorisation.

## 7.12 EQ — Medium priority

Evaluate:

- Modulated band frequency.
- Modulated band gain.
- Appropriate bandwidth or Q modulation.
- LFO-controlled spectral movement.
- Audio envelope-controlled dynamic EQ.

Preserve the existing dedicated EQ page and its normal functionality.

Avoid unnecessary complexity or unstable coefficient modulation.

---

# WP8 — POLAR modulation interface

All upgraded built-in effects should use a consistent compact presentation.

## Standard layout

Device header:

- Effect name.
- Enable or bypass.
- Preset selector.
- Existing applicable device controls.

Main parameter section:

- Standardised compact rotary knobs.
- Parameter names.
- Numerical values.
- Consistent positions and spacing.

Modulation section:

- LFO 1.
- LFO 2.
- ENV 1.
- ENV 2.
- FOLLOWER or STEP where applicable.

Use collapsible sections or tabs so the main effect panel remains compact.

Only show modulation sources that the effect supports.

Do not display unused placeholder controls.

## Graphs

Provide appropriately editable graphical representations for:

- LFO waveforms.
- ADSR envelopes.
- Multi-stage envelopes.
- Rhythmic modulation patterns.

Maintain consistent graph dimensions, grid styling, handles, labels and interaction conventions.

Graphical envelope editing must correspond to actual DSP behaviour.

Support appropriate parameter value editing, reset and undo.

Avoid expensive continuous repainting.

Do not introduce decorative animation that consumes unnecessary CPU.

## Automation

Retain existing host automation behaviour.

Support compatible modulation depth and rate controls through the existing automation infrastructure.

Preserve automation stars exclusively within the AUTOMATION parameter list.

Do not create conflicting or duplicated automation assignments.

---

# WP9 — Factory TABLE preset library

Create a factory library targeting 512 musically useful TABLE presets.

Category allocation:

- Jungle and breakbeat manipulation: 64.
- Retrigger, roll and glitch: 64.
- Pitch and arpeggiation: 64.
- Bass and Reese modulation: 64.
- Volume and rhythmic gating: 48.
- Filter modulation: 48.
- FX and spatial movement: 48.
- Garage and rhythmic movement: 48.
- Experimental and creative: 32.
- Vintage tracker techniques: 32.

Total: 512.

Include presets suitable for:

- Amen break manipulation.
- Apache break manipulation.
- Classic jungle programming.
- Rapid retriggers.
- Ghost notes.
- Pitch-stepped breaks.
- Reese bass movement.
- Rhythmic bass modulation.
- Stuttering.
- Glitch effects.
- Filter movement.
- Dub-inspired effects.
- Syncopated Garage rhythms.
- Classic tracker arpeggios.
- Experimental modulation.

Each preset must include:

- Meaningful name.
- Category.
- Short description.
- Suitable instrument types.
- Supported command information.
- Required FX routing where applicable.

Use newly supported TABLE commands throughout the library.

Avoid meaningless random presets, near-identical duplicates and inflated preset counts.

Validate command values, lengths, execution behaviour and dependencies.

Presets must not require specific commercial AU/VST3 plugins.

The factory library must remain separate from the 255 TABLE BANK slots available per song.

---

# WP10 — Factory built-in FX preset library

Create a separate factory library targeting 512 musically useful built-in FX presets.

Proposed category allocation:

- Filters and bass modulation: 96.
- Delay and dub effects: 64.
- Reverb and atmospheric effects: 64.
- Distortion and saturation: 64.
- Chorus, flanger and phaser: 64.
- Bitcrushing and vintage degradation: 48.
- Rhythmic gating and movement: 80.
- Dynamics and EQ: 32.

Total: 512.

Prioritise Jungle, Drum & Bass, Speed Garage, UK Garage, Tech House, Deep House and vintage tracker production.

Include presets covering:

- Bristol-style dark bass movement.
- Reese bass modulation.
- Jungle drum processing.
- Old-school sampler degradation.
- Dub delay movement.
- Atmospheric pads.
- Rhythmic gates.
- Syncopated filter movement.
- Garage bass processing.
- Stereo movement.
- Metallic effects.
- Subtle analogue-style saturation.
- Creative breakbeat processing.

Each preset must have:

- Meaningful name.
- Category.
- Short description.
- Compatible effect type.
- Intended musical application.
- Defined modulation settings.
- Safe parameter ranges.

All presets must use actual implemented functionality.

Do not invent presets for effects or parameters that have not been implemented.

Validate output levels, feedback stability, modulation ranges and CPU requirements.

Where possible, audition representative presets with licensed or internally generated test material.

Do not claim all presets have been manually auditioned unless that has actually happened.

Do not compromise quality merely to achieve the numerical target.

---

# WP11 — Preset browser integration

Provide consistent preset browsing for TABLE and built-in FX libraries.

Support:

- Category filtering.
- Text search.
- Preset names.
- Descriptions.
- Factory and user distinction.
- Preview where appropriate.
- Loading.
- Saving user presets.
- Existing import and export compatibility.

## TABLE-specific requirements

- Preview using the current instrument.
- Load into an instrument TABLE.
- Load into an available TABLE BANK slot.
- Never silently overwrite occupied slots.
- Preserve existing user tables.

## FX-specific requirements

- Filter presets by compatible effect.
- Preserve complete modulation settings.
- Provide appropriate preview behaviour.
- Avoid unexpected output level changes during preset selection.
- Avoid resetting unrelated instrument parameters.

Loading any factory preset must create an independent editable copy.

Editing a loaded preset must not modify the factory original.

Reuse existing browser infrastructure wherever practical.

Maintain the approved POLAR interface design.

---

# WP12 — Integration between TABLE, FX and modulation

Where technically appropriate, allow the expanded TABLE command system to control compatible built-in FX parameters and modulation destinations.

Evaluate:

- LFO depth.
- LFO rate.
- Envelope amount.
- Filter cutoff.
- Filter resonance.
- Delay feedback.
- Delay mix.
- Reverb mix.
- Distortion drive.
- Bitcrusher parameters.
- Rhythmic gate depth.
- Compatible macro controls.

Do not introduce arbitrary new command codes.

Use existing compatible commands and routing infrastructure wherever practical.

Establish a documented parameter precedence model covering:

- Base parameter values.
- Manual adjustment.
- Sequencer FX commands.
- TABLE commands.
- Automation.
- LFOs.
- Envelopes.
- Envelope followers.
- Macros.

Preserve existing behaviour when the new modulation capabilities are disabled.

Test simultaneous modulation sources and conflicting commands.

Avoid discontinuities, zipper noise, uncontrolled gain changes and unstable feedback.

---

# WP13 — Help and documentation

Update the TABLE question-mark help system.

Include:

- Supported command list.
- Command descriptions.
- Parameter ranges.
- TABLE-specific differences.
- Command precedence.
- Practical examples.
- Instrument TABLE usage.
- TABLE BANK usage.
- $xx and &xx examples.
- Factory TABLE preset usage.

Provide appropriate contextual help for upgraded built-in FX.

Document:

- Effect parameters.
- LFO controls.
- Envelope controls.
- Modulation routing.
- Trigger modes.
- BPM synchronisation.
- Preset usage.
- Relevant safety limits.
- Differences between original and enhanced effect functionality.

Generate command documentation from the shared registry wherever practical.

The full product manual rewrite remains deferred until the interface stabilises.

---

# WP14 — DSP-Lab research and validation

Coordinate this programme with DSP-Lab.

Do not blindly apply research findings without reconciling them against the current Twisted Tracker implementation.

Reuse existing validated research rather than duplicating work.

Evaluate:

- Modulation accuracy.
- LFO frequency accuracy.
- Envelope timing accuracy.
- Tempo synchronisation.
- Parameter smoothing.
- Filter coefficient stability.
- Resonance stability.
- Delay feedback stability.
- Reverb feedback stability.
- Aliasing.
- Intentional versus unintended distortion.
- Stereo behaviour.
- Phase behaviour.
- Gain changes.
- Transient preservation.
- Audio continuity.
- Parameter boundary conditions.
- Worst-case processing load.
- Memory consumption.
- Real-time safety.

Measure at:

- 44.1 kHz.
- 48 kHz.
- 96 kHz.
- 192 kHz where supported.

Evaluate different buffer sizes and realistic dense song arrangements.

Report unsupported or impractical operating conditions accurately.

Keep deterministic tests separate from timing and performance measurements.

Do not weaken thresholds or remove tests to obtain passing results.

Do not modify DSP-Lab production code without separate approval.

---

# WP15 — Regression and compatibility

Create deterministic regression coverage for every new command and modulation capability.

Test:

- Command execution.
- Parameter boundaries.
- Tick and row order.
- TABLE execution.
- Conflicting commands.
- Automation interaction.
- Multiple modulation sources.
- Note triggering.
- Retriggering.
- Note OFF.
- Table loops.
- Table termination.
- Instrument switching.
- TABLE BANK selection.
- Factory preset loading.
- User preset saving.
- Song save and reload.
- Existing song compatibility.
- Native plugin editor functionality.
- Audio-thread safety.
- Processing performance.

Add targeted tests for:

- Modulation disabled reproducing existing behaviour.
- LFO timing.
- ADSR timing.
- Multi-stage envelope execution.
- Envelope follower behaviour.
- Feedback stability.
- Extreme parameter combinations.
- Repeated preset switching.
- Undo and redo.
- Preservation of existing modulation mappings.
- Preservation of instrument ON states.
- Preservation of automation.

Include ASan, UBSan and appropriate thread-safety testing.

Retain meaningful planted controls for sanitizer and regression verification.

Do not claim native platform validation from Linux-only testing.

---

# Mandatory heritage protection

The following restrictions remain in force:

- Preserve all 152 protected heritage reference renders.
- Preserve intentional 8-bit, Amiga and Akai sound characteristics.
- Preserve existing vintage sampler inconsistencies where intentional.
- Preserve existing approved TABLE behaviour.
- Preserve existing song compatibility.
- Preserve all manually saved slice points.
- Preserve CHOPPAGE.
- Preserve existing POLAR styling.
- Preserve other skins.
- Preserve native AU/VST3 editor functionality.
- Preserve the corrected Test Build 5 plugin presentation behaviour.
- Do not activate experimental DSP.
- Do not introduce audio-thread allocation or blocking operations.
- Do not introduce unnecessary audio-thread locking.
- Do not weaken regression tests.
- Do not add unused experimental controls.
- Do not silently change existing song data.
- Do not change the song format without approval.

New modulation must be disabled by default when opening existing songs unless those songs already explicitly contain compatible modulation settings.

The introduction of new modulation features must not change existing songs simply because the application has been upgraded.

---

# Development sequence

## Phase 1 — Inventory and specifications

Complete:

- Existing sequencer command audit.
- TABLE compatibility matrix.
- Built-in FX capability audit.
- Shared modulation architecture assessment.
- POLAR device design standard.
- Compatibility risk assessment.

## Phase 2 — Interface and command integration

Implement:

- Unified TABLE FX command entry.
- Expanded compatible TABLE commands.
- Standardised compact built-in FX controls.
- Consistent coloured module borders.
- Shared modulation interface components.

## Phase 3 — DSP and modulation

Implement compatible:

- LFO infrastructure.
- Envelope infrastructure.
- Envelope followers.
- Rhythmic modulation.
- Individual effect upgrades.
- TABLE and FX modulation integration.

Prioritise high-value effects first.

## Phase 4 — Preset development

Implement:

- Factory TABLE preset library.
- Factory FX preset library.
- Preset browser integration.
- Preset validation.
- Representative musical auditioning.

## Phase 5 — Validation

Complete:

- Deterministic regression.
- DSP-Lab reconciliation.
- Memory-safety testing.
- Performance measurement.
- Compatibility validation.
- Documentation.
- POLAR interface screenshots.
- Independent engineering review preparation.

---

# Governance and continuous execution

The owner authorises investigation and implementation within the approved scope and existing engineering restrictions.

Continue autonomously through all compatible and non-breaking work.

Do not stop after every phase to request routine approval.

Do not repeatedly report progress instead of continuing development.

Escalate only genuine decisions involving:

- Significant architecture changes.
- Incompatible command semantics.
- Song-format changes.
- Heritage DSP changes.
- Material performance regressions.
- Licensing concerns.
- Security or reliability risks.
- Budget overruns.
- Unresolved engineering blockers.

Maintain the central engineering issue register and interface alignment register.

Keep the work organised into identifiable work packages and commits.

Coordinate with TG-Development and DSP-Lab.

Respect Music Production Protection.

Do not initiate unauthorised local compilation or DSP testing on the owner's music production MacBook.

Respect the existing GitHub Actions spending limit.

---

# Test Build 6 delivery

Prepare one consolidated Beta 3.1 Test Build 6 candidate, subject to independent engineering review and packaging approval.

Do not create separate owner builds for individual effects, TABLE commands or preset categories.

Preserve Test Builds 1-5 as fallbacks.

Do not merge to main.

Provide:

- Final source commit.
- Command compatibility matrix.
- Built-in FX capability matrix.
- Implemented modulation destination matrix.
- Preset library inventory.
- DSP-Lab validation evidence.
- Regression results.
- Sanitizer results.
- CPU and memory measurements.
- Actual POLAR application screenshots.
- Remaining limitations.
- One consolidated incremental owner testing checklist.

Prioritise macOS delivery independently of Windows.

Windows must not be distributed unless all mandatory Windows gates pass, including ASIO.

Register this programme and begin the approved development work.

Proceed continuously.