TWISTED TRACKER — Test Build 6

Checkpoint 3 Independent Engineering Review and Continuous Development Instruction

Reviewed checkpoint: 951c6d5
Implementation commit: c5f77a4
Programme: Beta 3.1 Test Build 6 — TABLE and FX Modernisation

1. Checkpoint 3 engineering acceptance

Provisional engineering acceptance is granted for continued development of:

* Extended shared ModEngine.
* ADSR envelope engine.
* Multi-stage envelope engine.
* Custom drawn LFO waveforms.
* LFO offset, delay and fade-in.
* Unipolar and bipolar modulation.
* One-shot modulation.
* Extended 32-step modulation.
* Swing.
* Rhythmic GATE engine within TREMOLO.
* Extended gated v41 song compatibility.
* Modulation capacity study.

Reported engineering evidence:

* GUI regression: 1151/1151 passed.
* Heritage reference renders: 152/152 unchanged.
* Legacy modulation comparison: 24600/24600 identical values.
* Targeted ASan and UBSan: no sanitizer findings.
* Planted sanitizer controls successfully detected.
* COMPAT-006 passed.
* COMPAT-001 remains passing.

The initial two CTest failures were reportedly corrected and passed individually. A complete clean regression run remains mandatory before packaging.

The WORKBENCH audio-lock timing failure under parallel compilation must remain recorded as an environment-sensitive performance finding.

Do not weaken or remove the timing threshold.

This acceptance is provisional and does not constitute native platform validation, final owner acceptance or packaging approval.

⸻

2. D8 — Modulation capacity: 32 FORMALLY APPROVED BY OWNER

The owner has reviewed the 16, 32 and 64-modulator capacity comparison and explicitly selected 32 modulators.

Implement the following production capacity:

* 32 simultaneous modulators per song.
* Eight routing destinations per modulator.
* 256 maximum modulation routing destinations.

The existing 16-modulator limit is superseded by this decision.

Do not implement 64 modulators during this development cycle.

Engineering justification

The reported Linux measurements demonstrate:

* 48 kHz / 256 samples: approximately 0.110% of one CPU core at the measured worst-case modulation load.
* 192 kHz / 32 samples: approximately 1.28% of one CPU core.
* Modulation settings memory: approximately 24.6 KB.
* Mixer settings memory: approximately 114.2 KB.
* No reported audio-thread allocations.

These measurements apply to the modulation engine, not the total application processing load.

Verify the production implementation against the study configuration.

Implementation requirements

Update all relevant:

* ModEngine storage.
* Song modulation storage.
* Modulation routing.
* Modulation source selectors.
* Destination selectors.
* Device modulation panels.
* MODULATION page.
* Automation integration.
* Serialization.
* Undo and redo.
* Preset loading.
* Parameter validation.
* Internal indexing.
* Regression tests.
* Documentation.

Audit the complete codebase for hardcoded assumptions of 16 modulators.

Ensure that all 32 modulators are accessible, editable and correctly restored.

Do not introduce audio-thread allocation or blocking operations.

Maintain bounded, predictable processing costs.

Song compatibility

Integrate the increased capacity into the existing unreleased gated v41 format.

Requirements:

* Songs using only legacy-compatible functionality and modulators 1–16 must retain their existing compatible format wherever possible.
* Songs using modulators 17–32 require v41.
* Earlier builds must reject unsupported files safely.
* A reader must never silently truncate modulation assignments.
* Preserve existing modulator identifiers and routes.
* Preserve existing modulation automation.
* Preserve legacy preset behaviour.
* Validate malformed modulation indices and counts.
* Do not introduce v42 merely for this approved capacity increase.

Ensure the additional capacity cannot cause silent data loss during save, reload, import, export or preset loading.

Modulator management

Never silently overwrite or steal an existing modulator.

When all 32 slots are occupied:

* Clearly report that the modulation capacity has been reached.
* Allow the user to inspect existing assignments.
* Allow unused assignments to be removed deliberately.
* Preserve existing routing until the user explicitly changes it.

Deleting a device-created modulator must not accidentally remove routes used by another effect or instrument.

Capacity validation

Test:

* Modulator slots 1, 16, 17, 31 and 32.
* All 32 modulators active.
* All 256 routes assigned.
* Multiple routes to one parameter.
* Modulator deletion.
* Modulator reassignment.
* Preset loading at maximum capacity.
* Undo and redo.
* Song save and reload.
* Legacy song compatibility.
* Full-capacity processing at supported sample rates and buffer sizes.

Repeat the capacity measurements on the native platforms during the consolidated validation.

⸻

3. POLAR device modulation panels — immediate priority

Complete WP8 using the extended ModEngine and approved 32-modulator capacity.

Implement editable device-level modulation panels as views of the existing shared modulation engine.

Do not introduce a second modulation framework.

Provide supported tabs for:

* LFO 1.
* LFO 2.
* ENV 1.
* ENV 2.
* FOLLOWER.
* STEP.

Only show tabs and controls supported by the selected effect.

POLAR design requirements

Retain the owner’s approved Option B design:

* 12 POLAR units.
* Approximately 36 logical pixel rotary knobs at the 1440 × 940 reference window size.
* Consistent knob sizes across all built-in effects.
* Consistent spacing and labels.
* Subtle coloured metallic module borders.
* Recessed dark backgrounds.
* Consistent graph dimensions.
* Collapsible modulation sections.

Do not increase knob sizes simply to occupy unused panel space.

Do not redesign third-party AU/VST3 native editors.

Preserve the existing three-slot FX architecture, macros, automation and routing.

Modulator editing

Provide meaningful access to:

* Modulation source.
* Destination.
* Amount.
* Polarity.
* Enable and bypass.
* Rate.
* Depth.
* Offset.
* Phase.
* Delay.
* Fade-in.
* BPM synchronisation.
* Trigger mode.
* Clear assignment.
* Undo and redo.

The device panel and MODULATION page must remain synchronised.

Editing a modulator in either location must update the same underlying settings.

Do not create duplicated or hidden modulation assignments.

⸻

4. Editable LFO waveform editor

Complete the graphical editor for the implemented LFO functionality.

Support applicable existing waveforms and the new DRAWN waveform mode.

Provide:

* Editable waveform points.
* Add and remove points.
* Drag positioning.
* Curve shaping.
* Appropriate snapping.
* Reset.
* Undo and redo.
* Clearly displayed rate and synchronisation.
* Bipolar and unipolar visualisation.
* One-shot and retrigger operation.

The graphical waveform must correspond accurately to the implemented DSP.

Do not add decorative controls that do not affect processing.

Avoid unnecessary continuous repainting.

⸻

5. ADSR and MSEG envelope editors

Complete the graphical editing interfaces for ENV and MSEG.

ADSR

Provide editable:

* Attack.
* Decay.
* Sustain.
* Release.
* Amount.
* Trigger source.
* One-shot operation.

The displayed envelope must accurately reflect the actual implemented envelope curves and timing.

Specifically review and document the existing behaviour when a note ends during attack and the envelope completes its attack before entering the subsequent release behaviour.

Do not silently change this behaviour without determining its musical and compatibility implications.

MSEG

Provide:

* Up to 16 editable points.
* Adjustable segment timing.
* Editable curve shaping.
* Sustain point.
* Looping.
* Retrigger.
* Tempo synchronisation.
* Free-running duration.
* Undo and redo.

Ensure the graphical editor cannot create invalid or unordered points.

Maintain deterministic interpolation and processing.

⸻

6. Rhythmic GATE and STEP editors

Complete the POLAR graphical interface for the implemented D7 GATE engine.

Provide:

* 8, 16 and 32-step gate patterns.
* Click or drag step editing.
* Loop.
* Retrigger.
* One-shot.
* Rate.
* BPM synchronisation.
* Swing.
* Depth.
* Edge smoothing.
* Pattern reset.
* Copy and paste where appropriate.
* Undo and redo.
* Playback position indication.

The rhythmic GATE remains a mode of the existing TREMOLO effect.

Preserve existing TREMOLO, AUTO-PAN and HARMONIC behaviour.

The GATE’s packed pattern data must not appear as ordinary knobs or modulation targets.

Preserve legacy TREMOLO presets and song playback.

Provide appropriate trigger restrictions for instrument inserts, track inserts, returns and master effects.

⸻

7. WP7 — Built-in FX engine upgrades

Continue through the previously approved priority order.

Filters

FILTER, AUTO-FILTER and MORPH:

* Enhanced cutoff modulation.
* Resonance modulation.
* Appropriate drive modulation.
* Envelope and LFO integration.
* Rhythmic modulation.
* Stability protection.
* Parameter-specific smoothing.

Delays

DELAY, DUB, TAPE, BBD and MULTI-TAP:

* Appropriate delay-time modulation.
* Feedback modulation.
* Stereo movement.
* Mix modulation.
* Envelope follower ducking.
* Tempo-synchronised modulation.
* Stable interpolation.

Preserve intentional tape-style pitch movement and existing dub throw functionality.

PF-013 reverb throws remain deferred.

Distortion and crushing

DRIVE and PHAT CRUSHER:

* Drive modulation.
* Tone modulation.
* Bit-depth modulation.
* Sample-rate reduction modulation.
* Mix modulation.
* Envelope-controlled degradation.
* Appropriate level compensation options.

Preserve intentional vintage aliasing and quantisation.

NEW-046’s sample-rate dependence must be measured and documented rather than silently corrected.

Reverbs

REVERB, VAST, SPACE, ROOMS and SPRING:

* Appropriate decay modulation.
* Damping modulation.
* Mix modulation.
* Envelope-controlled ducking.
* Rhythmic gating.
* Stable feedback behaviour.

Preserve existing approved algorithms and tail behaviour.

Modulation effects

FLANGER, PHASER, CHORUS, ENSEMBLE and DIMENSION:

* Editable modulation waveforms where supported.
* Tempo synchronisation.
* Rate and depth modulation.
* Stereo movement.
* Appropriate feedback modulation.
* Envelope integration.

Preserve existing algorithms and default sounds.

Frequency and ring modulation

FREQ SHIFTER and RING MOD:

* Appropriate carrier waveform selection.
* Frequency modulation.
* Envelope modulation.
* Mix modulation.
* Stability and aliasing assessment.

Dynamics

COMPRESSOR and compatible existing functionality:

* Appropriate detector controls.
* Sidechain filtering.
* Envelope follower integration.
* Gain reduction indication.

Do not activate the experimental production limiter.

Do not unnecessarily duplicate existing DSP functionality.

⸻

8. D3 — Parameter smoothing

Complete NEW-045 in accordance with the approved compatibility restrictions.

Use parameter-specific smoothing and interpolation appropriate to each effect.

Do not apply an arbitrary universal 5 ms smoothing constant.

Maintain legacy playback when enhanced modulation is not being used.

Preserve:

* Intentional tape-delay pitch movement.
* Intentional vintage degradation.
* Existing automation behaviour where compatibility requires it.
* Existing static parameter output.

Measure:

* Zipper noise.
* Parameter discontinuities.
* Modulation bandwidth.
* Filter stability.
* Feedback stability.
* Transient preservation.
* CPU overhead.

Reconcile findings with DSP-Lab.

⸻

9. Factory TABLE preset library

Continue towards the approved target of 512 musically useful factory TABLE presets.

Retain existing factory presets and all user-created tables.

Use the expanded TABLE command set, including:

* Arpeggiation.
* Pitch glide.
* Vibrato.
* Tremolo.
* Volume slides.
* Delayed table rows.
* Probability.
* Random pitch.
* Random sample position.
* Macro glide.
* Dub delay throws.
* Existing retrigger and rhythmic commands.

Prioritise:

* Jungle.
* Drum & Bass.
* Amen break manipulation.
* Apache break manipulation.
* Speed Garage.
* UK Garage.
* Reese bass modulation.
* Breakbeat fills.
* Ghost notes.
* Retriggers.
* Stutters.
* Vintage tracker techniques.

Provide meaningful names, categories, descriptions and appropriate instrument recommendations.

Avoid inflated preset counts, meaningless variations and near-identical duplicates.

Keep the factory library separate from the 255 per-song TABLE BANK slots.

Never silently overwrite an occupied bank slot.

Validate each preset against the actual command registry and supported TABLE semantics.

⸻

10. Factory FX preset library

Continue towards the approved target of 512 musically useful factory built-in FX presets.

Combined factory preset target: 1024.

Use the new modulation engine, envelopes, editable LFOs and rhythmic GATE throughout the library where musically appropriate.

Prioritise:

* Bristol-style dark Drum & Bass.
* Reese bass movement.
* Classic Jungle break processing.
* Dub delay.
* Old-school sampler degradation.
* Rhythmic bass modulation.
* Speed Garage.
* UK Garage.
* Tech House.
* Deep House.
* Atmospheric effects.
* Creative stereo movement.
* Analogue-style saturation.

Each preset must contain meaningful metadata and valid effect and modulation settings.

Validate:

* Parameter ranges.
* Modulation routes.
* Output levels.
* Feedback stability.
* Preset loading.
* Compatibility.
* Modulator capacity requirements.
* Duplicate or near-duplicate settings.

FX presets containing modulation assignments must load safely without overwriting existing song modulators.

If insufficient modulation capacity exists, clearly notify the user and preserve existing assignments.

Do not claim that presets have been manually auditioned unless this has actually occurred.

⸻

11. Preset browser

Complete WP11.

Provide consistent TABLE and FX browsing with:

* Text search.
* Category filtering.
* Factory and user distinction.
* Meaningful descriptions.
* Compatible device or instrument identification.
* Preview where appropriate.
* Safe loading.
* User preset saving.
* Existing import and export functionality.

Loading a factory preset must create an independent editable copy.

Previewing or loading a preset must not unexpectedly change unrelated song settings.

Preserve existing user data.

⸻

12. TABLE and FX integration

Complete WP12 and the outstanding Checkpoint 2 command coverage.

Validate interactions between:

* Pattern FX commands.
* TABLE commands.
* Instrument TABLE.
* TABLE BANK.
* $xx.
* &xx.
* Automation.
* Macros.
* LFOs.
* Envelopes.
* Envelope followers.
* STEP modulation.
* Built-in FX parameters.

Verify deterministic precedence and parameter persistence.

Test overlapping voices, note OFF, retriggering, probability, simultaneous commands, table termination and delayed rows.

Preserve existing TABLE compatibility switches and command mappings.

⸻

13. DSP-Lab coordination

The DSP_LAB_REQUEST_TB6.md document has been prepared.

Continue with all approved implementation work that does not depend on unresolved DSP-Lab findings.

Do not claim DSP-Lab acceptance until actual evidence is available.

Reconcile the new functionality against existing DSP-Lab standards.

Required measurements include:

* LFO accuracy.
* Envelope timing.
* MSEG interpolation.
* Modulation accuracy.
* Tempo synchronisation.
* Rhythmic GATE timing.
* Parameter smoothing.
* Aliasing.
* Filter stability.
* Delay and reverb feedback stability.
* Audio continuity.
* Transient preservation.
* CPU and memory consumption.
* Real-time safety.

Include the approved 32-modulator configuration in relevant validation.

Keep deterministic tests separate from timing and performance measurements.

Do not modify DSP-Lab production code without separate authorisation.

⸻

14. Outstanding reliability work

Retain all existing engineering issue register entries.

Specifically:

* NEW-043: Windows native plugin editor failures.
* NEW-045: classic FX smoothing.
* NEW-046: DRIVE sample-rate dependence.
* PR-AUD-001: outstanding audio reliability investigations.
* Existing ASIO distribution restrictions.

Investigate independent outstanding work where practical without unnecessarily delaying Test Build 6.

Windows failures must not prevent independent macOS delivery when all mandatory macOS gates have passed.

Do not distribute Windows builds until the applicable Windows gates, including ASIO, pass.

⸻

15. Mandatory regression and compatibility

Complete a full clean regression run after all approved functionality is implemented.

Required validation:

* Complete CTest suite.
* Complete GUI regression.
* Full-app ASan.
* Full-app UBSan.
* Appropriate TSan.
* Meaningful planted sanitizer controls.
* File compatibility tests.
* Legacy modulation comparison.
* 152 heritage reference renders.
* 32-modulator capacity tests.
* Preset library validation.
* Native macOS validation.
* Native Windows validation where applicable.

Do not represent individually rerun failed tests as a complete clean suite.

Retain the WORKBENCH timing finding and investigate it appropriately.

Do not weaken existing tests, thresholds or acceptance criteria.

Heritage protection

Preserve:

* Intentional Amiga playback characteristics.
* Intentional Akai playback characteristics.
* Intentional 8-bit playback characteristics.
* Existing song compatibility.
* Existing TABLE behaviour.
* CHOPPAGE.
* All manually saved slice points.
* Existing native plugin editor corrections.
* Existing automation.
* Existing user presets.
* All 152 protected heritage reference renders.

Do not activate experimental DSP.

Do not introduce unused experimental controls.

Do not introduce audio-thread allocation, blocking operations or unnecessary locking.

⸻

16. Documentation and contextual help

Update the help system for implemented functionality.

Include:

* Expanded TABLE commands.
* TABLE command compatibility switch.
* 32-modulator capacity.
* Device modulation panels.
* LFO waveform editor.
* ADSR editing.
* MSEG editing.
* Rhythmic GATE.
* STEP modulation.
* Preset browsing.
* Modulator assignment and removal.
* Capacity limitations.
* Song compatibility.

Keep documentation accurate to the actual implementation.

The full illustrated product manual remains scheduled for the appropriate roadmap stage after the interface stabilises.

⸻

17. Continuous development instruction

The owner has formally approved D8: 32 modulators.

All previously approved D1–D7 decisions remain in force.

Checkpoint 3 has received provisional engineering acceptance.

Continue autonomously through the remaining WP1–WP15 programme.

Do not stop after individual features, effects, editors, preset categories or routine development checkpoints.

Do not repeatedly request approval for work already authorised.

Record completed work, commit it and continue directly to the next approved work package.

If a work package encounters a genuine blocker, continue independent approved work elsewhere.

Only escalate:

* Unapproved architecture changes.
* Incompatible song-format decisions.
* Heritage DSP changes.
* Material reliability or performance regressions.
* Licensing or security concerns.
* Budget overruns.
* Genuine unresolved engineering decisions.

Respect Music Production Protection.

Do not initiate unauthorised local compilation or DSP testing on the owner’s music production MacBook.

Respect the existing GitHub Actions budget.

⸻

18. Consolidated Test Build 6 delivery

Prepare one consolidated Beta 3.1 Test Build 6 candidate.

Do not produce separate owner builds for individual modulation sources, effects or preset categories.

Keep Test Builds 1–5 untouched as fallbacks.

Do not initiate packaging until the consolidated candidate has received independent engineering review and packaging approval.

Provide:

* Final source commit.
* Completed work-package register.
* TABLE command compatibility matrix.
* Built-in FX capability matrix.
* Modulation destination matrix.
* 32-modulator capacity evidence.
* Factory TABLE preset inventory.
* Factory FX preset inventory.
* DSP-Lab reconciliation and evidence.
* Full regression results.
* Full sanitizer results.
* CPU and memory measurements.
* Actual POLAR application screenshots.
* Remaining limitations.
* One consolidated incremental owner-testing checklist.

The owner checklist must cover only new, changed or directly affected functionality, rather than requiring repetition of previously accepted tests.

Do not merge to main.

Register D8 in GOVERNANCE.md and the appropriate engineering registers.

Proceed immediately and continuously.