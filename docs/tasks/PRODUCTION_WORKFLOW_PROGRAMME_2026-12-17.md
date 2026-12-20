# TWISTED GENETICS
# PAULA'S REVENGE / TWISTED TRACKER
## Owner-Approved Production Workflow, Feature Expansion and Audio Architecture Development Programme

**Date:** 17 December 2026  
**Project:** Paula's Revenge — desktop application branded Twisted Tracker  
**Repository:** https://github.com/TwistedGenetics/Paula-s-Revenge  
**Requirements source:** Twisted Tracker Bugs Features.pdf — 18 pages, numbered items 1–57  
**Owner decisions:** D1–D16 approved  
**Development strategy:** Continuous parallel development  
**Engineering authority:** ChatGPT — independent technical reviewer  
**Implementation authority:** Claude  
**Final product approval:** Product owner

---

# 1. PRIMARY INSTRUCTION

Begin the next comprehensive development programme for Paula's Revenge / Twisted Tracker.

The product owner has been actively using the application to produce music and has compiled an extensive list of bugs, workflow improvements, interface changes and new functionality.

All 56 nonblank requirements in the attached owner feedback document must be registered, assessed, tracked and addressed.

Do not confuse the desktop Twisted Tracker application with the Twisted-PolyEnd-Tracker hardware firmware project.

This programme must extend the existing development roadmap rather than replace it.

Existing functionality, approved development packages, outstanding engineering investigations, Windows validation and release commitments remain in force.

The objective is to improve Twisted Tracker as a complete professional music production environment, particularly for Jungle, Drum & Bass and electronic music production.

The application must remain recognisably a tracker while providing modern DAW functionality.

---

# 2. INITIAL RECONCILIATION AND BASELINE AUDIT

Before modifying application code:

1. Read the existing CLAUDE.md, TASK.md and STATUS.md.
2. Identify the latest valid integration branch and commit.
3. Identify the latest distributed macOS and Windows owner-testing builds.
4. Determine which build the owner is most likely testing. The owner reports using the latest build, but has not supplied an exact build identifier.
5. Review all active branches, worktrees and development packages.
6. Identify existing uncommitted changes.
7. Preserve active Windows validation and packaging work.
8. Read the original owner PDF, including every screenshot.
9. Audit the existing implementations against the new requirements.
10. Establish a dependency and shared-file ownership matrix before starting parallel work.

Review at minimum:

- docs/engineering/ROADMAP.md
- docs/engineering/GOVERNANCE.md
- docs/engineering/PAULA_BETA_FEEDBACK_REGISTER.md
- docs/engineering/ENGINEERING_ISSUE_REGISTER.md
- docs/engineering/INTERFACE_ALIGNMENT_REGISTER.md
- docs/engineering/BETA_3_1_TB6_WORK_PACKAGES.md
- docs/engineering/BETA_3_1_TB6_PHASE1_SPECIFICATIONS.md
- docs/engineering/PARALLEL_PROGRAMME.md
- Existing DSP-Lab submissions and independent engineering reviews.
- Current Windows candidate approval documents.
- Existing test matrices, feature inventories and documentation.

The currently inspected roadmap contains Beta 3.1 through Beta 6, pre-release interface alignment and release candidate stages. Preserve this structure unless a reviewed architectural reason requires revision.

Do not assume an item is unimplemented merely because it appears in this document.

Classify every requirement as:

- Existing functionality.
- Existing functionality requiring correction.
- Regression.
- Extension of an existing feature.
- New feature.
- Architectural change.
- Requires reproduction.
- Requires design or proof-of-concept approval.
- Blocked by dependency.
- Awaiting independent verification.
- Awaiting owner acceptance.

Maintain a permanent mapping between the original PDF numbers and existing or newly assigned engineering IDs.

Do not duplicate existing issues.

Where a previous issue has been marked corrected but the owner is still experiencing it, reopen or extend the appropriate issue with new reproduction evidence.

Preserve item 19 as blank. Do not invent a requirement for it.

---

# 3. APPROVED OWNER DECISIONS

The following decisions are explicitly approved and do not need to be asked again.

| Decision | Approved requirement |
|---|---|
| D1 | Adaptive FX control sizes using available screen space |
| D2 | Each mixer track or bus has one primary destination: master or a subgroup. No duplicated main signal |
| D3 | Selectable pre-fader or post-fader FX sends |
| D4 | Non-destructive bounce modes create a new instrument without changing the existing sequencer |
| D5 | Project archive may include the historical installer, enabled by default when available, with an option to exclude it |
| D6 | Configurable mono/poly playback per instrument, applying to auditioning and normal playback |
| D7 | Both selected-note triplet editing and independent per-track triplet grids |
| D8 | Modulation of compatible modulator parameters, including depth, rate and envelope parameters |
| D9 | Drum sequencer supports multi-lane tracker export and rendered audio export |
| D10 | Dedicated note per drum pattern, with immediate or quantised switching |
| D11 | Immediate and end-of-current-block song jumps, selectable by the user |
| D12 | EQ A/B comparison and named EQ presets |
| D13 | Automatic instrument selection disabled by default, with dedicated AUTO INST toggle |
| D14 | Cloud project folders and remotely editable notes first; mobile companion later |
| D15 | Running playback time and total song duration |
| D16 | Studio, Performance and Diagnostic latency modes, plus manual visual offset calibration |

These decisions define approved product behaviour.

They do not waive independent review requirements for architecture migration, song format changes, protected DSP changes, major new interface designs, release integration or additional expenditure.

---

# 4. ROADMAP AND PARALLEL DEVELOPMENT STRUCTURE

Create a new development programme containing twelve work packages.

Use a unique programme prefix such as PW so that these work packages do not conflict with the existing TB6 WP1–WP15 identifiers.

| Package | Scope | Original PDF numbers |
|---|---|---|
| PW01 | Audio timing, plugin delay compensation and visual synchronisation | 55 |
| PW02 | POLAR interface refinements | 1, 3, 4, 18, 25, 26, 37, 44, 51, 53, 56 |
| PW03 | Instrument workflow | 17, 22, 28, 30, 31, 41, 52, 54, 57 |
| PW04 | FX and EQ workflow | 2, 5, 12, 14, 15, 35, 36, 40 |
| PW05 | Mixer, subgroups and gain structure | 10, 11, 13, 29, 39 |
| PW06 | Sequencer editing and keyboard focus | 20, 21, 23, 24, 27, 38, 48, 49 |
| PW07 | Song arrangement and block management | 9, 16, 42, 43, 50 |
| PW08 | Bouncing and resampling | 8 |
| PW09 | Modulation and automation expansion | 32, 33 |
| PW10 | Integrated Drum Lab instrument | 34 |
| PW11 | Project storage, archives and cloud notes | 6, 7, 46, 47 |
| PW12 | Illustrated bug and feature reporting | 45 |

## Parallel development streams

### Stream A — POLAR interface

PW02 and PW04.

### Stream B — Instrument and sequencer workflow

PW03, PW06 and PW07.

### Stream C — Audio architecture and mixer

PW01 and PW05.

### Stream D — Rendering and modulation

PW08 and PW09.

### Stream E — Project management and reporting

PW11 and PW12.

### Stream F — Drum Lab research and prototype

PW10.

Use isolated branches and worktrees wherever appropriate.

Do not have multiple agents independently modifying the same shared engine, mixer, song model, editor or serialisation code.

Assign ownership of shared components and coordinate interfaces before integration.

In particular:

- PW01 and PW05 must share one routing and latency architecture.
- PW02 and PW04 must share POLAR layout components.
- PW03, PW06 and PW07 must coordinate changes to editor selection, track identities, undo and song data.
- PW08 and PW10 must reuse the existing playback and rendering engines.
- PW09 must extend the existing modulation framework.
- PW11 and PW12 must coordinate file management and attachment storage without introducing unnecessary coupling.

Do not delay independent approved work merely because a different package is awaiting an owner decision.

---

# 5. PW01 — AUDIO TIMING, PDC AND VISUAL SYNCHRONISATION

**Original PDF item 55**

**Priority: Critical investigation**

The owner reports that the audio sounds rhythmically correct but the sequencer display does not match the audible playback position.

The owner also experiences noticeable latency between pressing a MIDI keyboard key and hearing the instrument.

The supplied screenshot shows Mastering the Mix FasterMaster on a master insert reporting approximately 78.3 ms of compensated latency.

This is evidence of reported latency, not proof of the underlying cause of the graphical or playing delay.

## 5.1 Audit existing PDC

Paula already contains plugin delay compensation.

Do not build a duplicate PDC system or replace functioning compensation unnecessarily.

Review existing implementations and evidence associated with:

- PR-AUD-008 — latency limits and reporting.
- PR-AUD-012 — PhatCrusher latency reporting.
- PR-AUD-013 — return-bus compensation.
- PR-AUD-019 — musical transport timeline.
- PR-AUD-025 — offline latency alignment.
- PR-AUD-026 — buffered synth event timing.
- PR-AUD-032 — synth decimator latency.
- PR-AUD-001 — real-time architecture and callback reliability.

Audit MixerEngine, Player, PluginHost, PluginProcessor, instrument processing and visual timing.

Determine precisely:

- Where processing latency originates.
- How plugin latency is reported.
- How serial and parallel paths are compensated.
- Whether instrument, track, send, return and master latency are included correctly.
- Whether bypass changes reported or effective latency.
- How changes in plugin latency are handled.
- How audio interface and driver buffering contribute to the audible delay.
- Which transport position the graphical interface currently uses.

Reproduce the owner's symptoms before changing the engine.

## 5.2 Visual Delay Compensation (VDC)

Introduce a coherent visual timing system based on the estimated audible playback position.

Distinguish:

1. Musical event scheduling position.
2. Audio processing position.
3. Output-device sample position.
4. Estimated audible playback position.
5. Graphical presentation position.

Synchronise the appropriate visual elements:

- Tracker playback row highlighting.
- Sequencer scrolling.
- Song and block position.
- Arranger playhead.
- Instrument activity indicators.
- Sample playback cursors.
- Mixer and track meters.
- Spectrum analysers.
- Oscilloscopes.
- Playback-related modulation and automation displays.

Do not delay immediate editing actions, mouse feedback, keyboard navigation or parameter manipulation.

The display must remain responsive even where playback indicators are deliberately aligned with delayed audio.

Do not apply compensation twice to meters or scopes already measured at a compensated output point.

Use timestamped data and bounded communication between audio and GUI threads.

No additional locking, allocation or blocking operations on the real-time audio callback.

## 5.3 Operating modes

Implement the following approved product modes, following architecture review.

### STUDIO

- Full audio compensation.
- Full visual compensation.
- Sample-accurate alignment of supported signal paths.
- Suitable for editing, playback and mixing.

### PERFORMANCE

- Prioritise responsive MIDI and keyboard playing.
- Reduce additional monitoring compensation where routing permits.
- Report remaining unavoidable latency.
- Warn if a monitored signal is temporarily not aligned with prerecorded material.
- Do not silently bypass plugins, change plugin settings or alter the sound.
- Any optional temporary bypass of high-latency processing must be explicit and reversible.

### DIAGNOSTIC

Display:

- Total processing latency.
- Audio device latency.
- Estimated audible latency.
- Individual instrument and insert latency.
- Track and bus compensation.
- Master latency.
- Live monitoring latency.
- Processing and audible transport positions.
- Visual timing offset.
- Unsupported or over-limit latency warnings.

Provide manual graphical offset calibration, expressed in milliseconds, with automatic compensation as the default baseline.

Manual visual calibration must not alter audio timing.

## 5.4 Future subgroup compatibility

PW01 must support the subgroup routing architecture in PW05.

Use a directed, cycle-free routing graph or another reviewed equivalent architecture.

Compensate all relevant summing points, including nested groups and FX returns.

Sidechain alignment must also be assessed.

Do not confuse intentional echo, reverb predelay, tracker note delay or creative timing with processing latency.

## 5.5 Acceptance

Test:

- Zero-latency projects.
- Mixed-latency instruments.
- Mixed-latency track inserts.
- High-latency master plugins.
- FX send and return combinations.
- Nested subgroup paths.
- Changes in plugin latency.
- Bypass and plugin removal.
- MIDI input and keyboard audition.
- Looping, seeking, stopping and restarting.
- Tempo changes.
- Different sample rates and buffer sizes.
- Long-running playback.

For deterministic, correctly reported latency paths, demonstrate alignment at relevant summing points within one sample.

Measure real-world key-to-audio latency.

Use deterministic visual timestamp tests and physical audio/display capture for final graphical verification.

Proposed visual alignment target: within one display refresh interval under normal operating conditions after calibration. Measure and report actual results rather than claiming guaranteed timing.

At 170 BPM, one sixteenth note is approximately 88.24 ms. Express timing errors in both milliseconds and musical subdivisions.

Submit audio measurements to independent DSP-Lab review.

---

# 6. PW02 — POLAR INTERFACE REFINEMENTS

## Item 1 — Adaptive FX controls

The PARAMS page is the preferred reference for efficient use of available screen space.

Redesign built-in FX interfaces to use appropriately sized:

- Rotary controls.
- Envelopes.
- LFO displays.
- Steppers.
- Filter graphs.
- Parameter sections.
- Modulation panels.

Implement adaptive sizing rather than forcing every effect into the same compact dimensions.

Effects with few parameters should use the available space effectively.

Complex effects must remain readable and retain all controls.

Reconcile this requirement with PG-022, PG-024, PG-027 and TB6 WP4/WP8.

Preserve the approved POLAR visual identity.

Native AU/VST3 interfaces must retain their existing aspect-ratio, embedded-editor and detach behaviour.

Provide screenshots before integrating a materially changed layout.

## Item 3 — Selected instrument page buttons

LOAD, EDIT and PARAMS must show the same selected-state outline and glow as EQ and FX.

Exactly one applicable page should appear selected.

Preserve distinct hover, focus, disabled and pressed states.

## Item 4 — Waveform zero-crossing line

Make the horizontal zero-amplitude reference substantially clearer in the instrument waveform editor.

Support stereo waveforms with independent channel centre lines.

Maintain visibility at all zoom levels.

Do not move sample start points, loop points or manual slice markers.

## Item 18 — Popup drawing order

Correct the popup layering problem shown in the PDF.

The popup must appear above the red selection or recording outline and other underlying editor elements.

Audit popup z-order and clipping.

## Item 25 — Animated Twisted Genetics genome

Animate the existing DNA/genome logo using colour movement inspired by the MUTATOR screensaver.

Retain the existing logo identity.

Use lightweight GUI animation, not audio-thread processing.

Provide an animation enable/disable setting.

Stop unnecessary animation when the application is minimised, hidden or subject to a reduced-motion setting.

Do not introduce measurable audio performance degradation.

## Item 26 — Title bar

Remove the current track name from the title bar.

Preserve the application branding and appropriate project identity.

Do not remove access to song naming, saving or existing project status indications.

## Item 37 — Recording indication

When recording is enabled, display a clearly recognisable red outline or flashing red outline around the active recording track.

Provide a setting to enable or disable the flashing behaviour.

Distinguish recording from selection, mute and solo.

## Item 44 — FOLLOW button

Move FOLLOW to the top transport area beside LOOP.

Preserve all existing FOLLOW functionality and shortcuts.

## Item 51 — Scrolling track names

In 16-channel view, long track names must scroll or marquee where necessary.

Avoid excessive continuous animation.

Prefer scrolling the selected, hovered or otherwise relevant name where this achieves readability.

Preserve full names in tooltips.

## Item 53 — HOME button

Add a HOME button beside MIXER in the upper navigation area.

Return to the main tracker production screen.

Do not close the song or interrupt playback merely because the user navigates home.

## Item 56 — Playback clock

Add a clock near the CPU display.

Display:

CURRENT PLAYBACK TIME / TOTAL SONG DURATION

Example: 02:34 / 05:42

Update duration after arrangement or tempo changes.

Respect song and block playback contexts.

Use a suitable indication for looping or arrangements without a finite calculable duration.

The playback position must follow the audible transport where applicable.

---

# 7. PW03 — INSTRUMENT WORKFLOW

## Item 17 — Preserve settings when replacing samples

The owner reports that replacing a sample can disable the amplitude envelope, enable Amiga playback or reset other settings.

Investigate this as a potential regression.

Replacing the sample in an existing instrument must not reset unrelated instrument settings.

Preserve:

- Amplitude envelope.
- Filter and filter envelope.
- Playback model.
- EQ.
- FX.
- Modulation.
- Volume.
- Pan.
- Tuning and transpose.
- TABLE configuration.
- Automation references.
- Instrument identity.

Only sample-dependent properties that are invalid for the replacement sample may require adaptation.

Do not silently move manual slice markers.

If existing loop or slice positions cannot be preserved meaningfully with the replacement sample, provide an explicit safe resolution.

Keep ordinary new-instrument creation separate from sample replacement.

## Item 22 — Track usage highlighting

When an instrument is selected, show a cyan/blue outline around the headers of all tracks that use that instrument anywhere in the current song.

This is a song-wide usage indication, not merely a current-pattern indication.

Support track banking and 16-channel view.

## Item 28 — MONO/POLY playback

Add per-instrument MONO/POLY control in PARAMS.

MONO must prevent overlapping voices of that instrument, including keyboard and sample auditioning.

POLY preserves overlapping playback.

Define voice replacement, note-off and release behaviour clearly.

Ensure intentional FX tails are not accidentally truncated merely because source voice allocation is monophonic.

Preserve existing project playback behaviour by default.

Do not modify protected vintage playback characteristics without separate review.

## Item 30 — Sample replacement directory

When replacing a sample, open the browser in the original sample's source directory where available.

Handle missing files, moved folders, embedded samples, unavailable external drives and cloud paths.

Provide a sensible fallback to the last valid sample directory.

## Items 31 and 52 — Automatic instrument selection

Unify these two requirements.

Add AUTO INST near FULL VIEW and NOTE OFFS.

Default: OFF.

With AUTO INST disabled:

- Selecting the note C3 must not automatically select instrument 07.
- Selecting the instrument number 07 must select instrument 07.

With AUTO INST enabled:

- Selecting a note may select its associated instrument.

Preserve keyboard focus and editing behaviour.

Store the preference appropriately.

## Item 41 — Instrument SOLO

Add SOLO beside LOOP in the instrument panel.

Allow auditioning and working on the selected instrument without navigating to the mixer.

Instrument solo must operate by instrument identity, not simply by one track, because the instrument may be used across several tracks.

Preserve mixer mute/solo state and restore it correctly when instrument solo is disabled.

Define how sends and effect tails behave.

## Item 54 — Instrument activity indicators

Combine with item 22.

Provide distinct indicators for:

- Instrument used anywhere in song.
- Instrument used in current block or arrangement section.
- Instrument currently triggering.
- Instrument currently sounding.
- Selected instrument.

Suggested concept:

A restrained activity LED, optional track-usage numbers and a tooltip listing relevant tracks.

Use VDC timing for playback indicators.

Provide a POLAR proof of concept before final interface integration.

## Item 57 — Replace instrument while retaining processing

Add a right-click action:

REPLACE INSTRUMENT — KEEP SETTINGS

Allow a sample, built-in synthesiser or supported hosted instrument source to be replaced while preserving compatible host-owned instrument settings.

Preserve EQ, inserts, levels, modulation and automation where compatible.

Do not apply incompatible synth-specific parameter IDs to a replacement engine.

Present a clear summary of settings that cannot be retained.

Make the operation undoable.

Combine with item 17 using a shared non-destructive replacement workflow where appropriate.

---

# 8. PW04 — FX AND EQ WORKFLOW

## Item 2 — Morph Filter LFO appearing in EQ

Reproduce:

1. Open the instrument FX page.
2. Select MORPH FILTER.
3. Return to the EQ page.
4. Observe the Morph Filter LFO appearing in the EQ spectrum display.

Selecting another effect before returning reportedly clears the problem.

Investigate stale component state, drawing ownership and view visibility.

Correct the issue without changing DSP.

Ensure the EQ page only draws the relevant EQ and spectrum information.

Add a regression test for this exact navigation sequence.

## Item 5 — FX right-click menu

Provide consistent context menus for FX slots.

Include where applicable:

- Copy effect.
- Cut effect.
- Paste effect.
- Duplicate effect.
- Clear/remove effect.
- Bypass.
- Replace effect.
- Save preset.
- Load preset.
- Reset parameters.
- Automation access.
- Modulation access.

Preserve existing PF-025 automation functions.

Clearly distinguish clearing an effect from clearing its automation.

Validate clipboard contents and incompatible destinations.

Every destructive operation must be undoable where feasible, or explicitly confirm limitations.

## Item 12 — Mixer EQ page

The mixer EQ page must follow the instrument EQ page design.

Only show EQ-specific controls, spectrum and relevant analysis.

Remove unrelated FX or routing content from that page.

Maintain access to mixer FX through the correct separate interface.

## Item 14 — EQ frequency inspection

Hovering over the EQ spectrum in any EQ page should display:

- Frequency in Hz.
- Associated musical note.
- Optional cents deviation.
- Relevant dB value.

Distinguish EQ curve gain from spectrum magnitude where both are displayed.

Use accurate frequency-to-note conversion.

Keep the tooltip readable and inside the window.

## Item 15 — Four instrument FX slots

Increase the instrument FX page to four insert slots.

Audit:

- Song serialisation.
- Processing chains.
- Existing effects.
- Automation targets.
- Modulation targets.
- Undo.
- Presets.
- Bounce.
- Plugin state.
- Old-song compatibility.

Existing three-slot projects must migrate without changing their sound.

Do not change mixer insert counts through an unrelated second implementation; coordinate with PW05.

## Item 35 — Plugin favourites navigation

Adding an AU/VST3 plugin to favourites must not reset the browser scroll position or jump to the beginning of the list.

Preserve search text, filters, selected plugin and list position.

## Item 36 — Remove plugin

Provide a clear method to remove a plugin from an occupied slot.

Coordinate with item 5.

Safely release plugin editors and instances.

Handle automation, modulation and latency changes.

Do not leave dangling references or lose unrelated slot state.

## Item 40 — EQ bypass, A/B and presets

Provide:

- EQ bypass.
- EQ A/B comparison.
- Copy A to B.
- Copy B to A.
- Named EQ presets.
- Save and recall.
- Reset.
- Appropriate undo support.

Maintain the selected EQ state after save/reopen.

Preserve automation semantics when changing presets or switching A/B.

Use one shared EQ implementation for instrument, track, subgroup, return and master EQ wherever appropriate.

---

# 9. PW05 — MIXER ARCHITECTURE, SUBGROUPS AND GAIN STRUCTURE

This package contains major audio routing changes and requires an independently reviewed architecture before engine integration.

## Item 10 — Eight mixer inserts

Provide eight inserts on applicable mixer channels, including master.

Coordinate with subgroup and return processing.

Preserve legacy insert chains and their ordering.

Unused slots must not consume unnecessary processing CPU or instantiate unused plugins.

Maintain stable plugin instance and parameter identities.

## Item 11 — Shared track names

Sequencer and mixer tracks must share the same canonical track name.

Renaming in either interface updates the other immediately.

Double-clicking the mixer track name must open the inline name editor, not EQ.

The dedicated EQ button opens the EQ page.

Extend PG-006 and PG-019.

## Item 13 — Eight subgroups

Provide eight mixer subgroups.

### Main mixer interface

Under PAN, display eight subgroup routing buttons in two rows.

Scale these appropriately in 8-channel and 16-channel mixer views.

One primary routing destination is permitted per channel:

- Master.
- Group 1–8.

Selecting a subgroup redirects the channel's primary output rather than duplicating the signal.

### Subgroup mixer page

Provide a GROUPS navigation control near DUCK.

The separate subgroup mixer must provide access to:

- Eight subgroups.
- Two FX send/return channels.
- Master.

Each subgroup must support:

- Name.
- EQ.
- Eight inserts.
- Pan.
- Volume.
- Mute.
- Solo.
- FX sends.
- Primary output routing.
- Metering.

Rename subgroups by double-clicking their names.

### Routing

Tracks may route to master or one subgroup.

Subgroups may route to master or another valid subgroup.

Return channels may route to master or a subgroup.

The main channel signal must be routed after its own insert FX processing.

Sends remain independently routed to their FX destinations.

Provide selectable pre-fader and post-fader send operation, with clearly documented tap positions.

Do not create an additional copy of the primary signal when assigning a subgroup.

Disable the subgroup's own destination button.

Also prevent indirect feedback cycles, including those involving return paths, rather than merely preventing self-routing.

Do not permit a routing topology that can cause uncontrolled feedback.

### Ducking

All eight subgroups must be available as eligible destinations within the DUCK interface.

Allow drums, pads, bass and other instrument groups to be processed together.

Audit sidechain trigger selection, latency and timing alignment.

### Engineering

Develop one reviewed signal-routing graph and compensation architecture jointly with PW01.

Analyse worst-case CPU, RAM, latency and plugin-instance capacity.

Avoid allocating full delay and effect resources for unused buses.

Use safe graph changes without blocking audio callbacks.

Provide deterministic routing tests.

## Item 29 — Instrument output volume

The owner reports that the instrument volume set to 10 can still produce unexpectedly high track levels.

Audit the current signal path.

Determine the exact position of instrument volume relative to:

- Sample or synthesiser output.
- Amplitude envelope.
- EQ.
- Instrument inserts.
- Automation.
- Mixer channel input.
- Track inserts.
- Track fader.
- Subgroups.
- Master.

The required instrument output level is the final instrument-level gain after its EQ and FX processing.

Provide an appropriate implementation that preserves the intended behaviour of existing projects.

Do not silently change the sound of old songs through a gain-stage migration.

Provide before/after numerical measurements and a documented signal-path diagram.

## Item 39 — Consistent track and mixer meters

The owner observes the tracker track meter showing red while the corresponding mixer meter remains below clipping because a limiter is present.

Investigate meter tap locations, scales, ballistics and peak detection.

The tracker and mixer channel meters should normally display the same relevant final channel signal.

Provide optional diagnostic pre-insert or pre-fader metering where useful.

Do not hide genuine internal overloads.

Distinguish intermediate clipping from final output clipping.

Synchronise meters with audible playback through PW01.

---

# 10. PW06 — SEQUENCER EDITING AND KEYBOARD FOCUS

## Item 20 — Clear block

Add CLEAR BLOCK to:

- Block edit menu.
- Appropriate right-click menu.
- Hamburger menu.
- Command and shortcut registry.

Do not confuse clearing block contents with deleting a block or removing a song position.

Show confirmation where appropriate.

Warn if the block is referenced elsewhere in the arrangement.

Support undo.

## Item 21 — Missing keyboard shortcuts

Audit all application actions.

Create a command inventory containing:

- Action.
- Existing shortcut.
- Missing shortcut.
- Context.
- Conflict.
- Proposed shortcut.

Implement sensible shortcuts for supported editing actions.

Provide discoverability in menus and the manual.

Respect macOS Command and Windows Ctrl conventions.

Do not override existing approved shortcuts without reviewing conflicts.

Assess a user-configurable shortcut system.

## Items 23 and 49 — Instrument-column editing

Allow the instrument-number column to be selected independently from note and FX columns.

Support:

- Shift selection.
- Range selection.
- Keyboard navigation.
- Batch change instrument.
- Increment/decrement instrument number.
- Instrument selection menu.
- Transposition of selected notes.

Changing instrument numbers must not change pitches, FX commands, note timing or other unselected data.

Transposing notes must not alter instrument numbers or NOTE OFF commands.

Prevent invalid instrument numbers and out-of-range note values.

All batch operations must be undoable.

## Item 24 — Non-destructive note muting

Allow individual notes and groups of notes to be muted.

Provide:

- Right-click MUTE/UNMUTE.
- Keyboard shortcut.
- Clear visual distinction.
- Persistent state.
- Undo/redo.
- Save/reopen support.

Muting must not delete notes.

Define whether associated FX commands remain active and provide a clear distinction if note-only and complete-event muting are supported.

Submit any required new song data representation for review before implementing persistence.

## Item 27 — Triplets

Provide both approved forms.

### Selected-note triplet editing

Apply musical triplet spacing to selected notes.

### Independent track triplet grid

Allow an individual track to operate using a triplet subdivision while other tracks retain their existing timing.

Assess existing tracker timing resolution, ticks, microtiming and pattern representation.

Do not force triplets into an inaccurate grid.

Preserve note ordering, automation, FX timing, looping and song structure.

Demonstrate simultaneous straight and triplet rhythms.

## Item 38 — Keyboard focus

Reopen and extend PB-002 and PB-010.

The owner reports that arrow keys can still move the sequencer when the instrument list has focus.

Audit every keyboard-focusable area, including:

- Instrument list.
- Sequencer.
- Arrangement.
- Block list.
- Mixer.
- Automation list.
- TABLE.
- File browser.
- Plugin browser.
- Notes editor.
- Native plugin editor.
- Floating plugin windows.
- Dialogues.
- Context menus.

Only the relevant focused component should consume its navigation commands.

Text entry and plugin controls must not accidentally trigger tracker editing commands.

Global transport shortcuts must follow an explicit focus policy.

Add deterministic focus-routing tests and native Mac/Windows checks.

## Item 48 — Fill operations

Implement comprehensive note and FX Fill functions inspired by useful Polyend Tracker editing workflows.

Assess existing commands before creating new ones.

Support appropriate combinations of:

- Constant fill.
- Linear interpolation between two values.
- Ascending and descending values.
- Every second, third or nth event.
- Alternating values.
- Random fill within boundaries.
- Note fill.
- Instrument fill.
- Volume fill.
- FX command/value fill.
- Fill existing notes only.
- Fill empty cells only.
- Entire selection.
- Preview and undo.

Example:

Apply alternating hi-hat velocity values or create a gradual FX parameter change over a selected range.

The interface must clearly identify the affected columns and preserve unselected data.

---

# 11. PW07 — ARRANGEMENT AND BLOCK MANAGEMENT

## Item 9 — Track reordering

Allow tracks to be dragged into a new order in the sequencer.

Example:

Move Track 8 containing hi-hats to position 2.

It becomes Track 2 and intervening tracks are renumbered accordingly.

Move every associated reference correctly:

- Notes.
- Track names.
- Mixer settings.
- EQ.
- Inserts.
- Automation.
- Sends.
- Subgroup destinations.
- Ducking relationships.
- MIDI mappings.
- Modulation targets.
- Explicit track-number references.
- Track-specific project data.

Use stable internal identity or an atomic remapping operation.

Do not merely reorder the visual headers.

Support undo and redo.

Verify playback remains equivalent before and after reordering, except for intended ordering-dependent behaviour.

## Items 16 and 50 — Song section jumping

Combine into one transport feature.

While the song is playing, clicking a section or block in the arrangement can schedule a playback jump.

Provide two selectable modes:

- IMMEDIATE.
- END OF CURRENT BLOCK.

Show the queued destination clearly.

After jumping, continue normal song playback from that location.

Do not unintentionally switch to block-loop playback.

Define behaviour for repeated blocks, looped sections and additional destination selections.

Ensure compatibility with PDC and VDC.

## Item 42 — Multi-block Clone in Place

Extend existing Clone in Place to multiple selected song positions.

Make selected positions independently editable from unselected references.

Preserve arrangement ordering and section names.

Present understandable clone semantics when multiple selected positions reference the same source block.

Ensure undo can restore the original arrangement and remove newly created unused blocks where safe.

## Item 43 — Reused block indications

Provide a visible indication when a block is used more than once.

Recommended design:

- Chain-link symbol.
- Usage count, such as ×4.
- Tooltip identifying other arrangement positions.

Apply to the sequence window and arranger.

Offer:

- Show all occurrences.
- Clone in Place.
- Navigate to another occurrence.

Do not unnecessarily replace existing arrangement colours.

Provide a POLAR concept screenshot before final integration.

---

# 12. PW08 — BOUNCING AND RESAMPLING

**Original PDF item 8**

Extend the existing bounce engine.

Review PR-AUD-024 and PR-AUD-025, existing bounce tests, plugin hosting and stem export.

Implement three explicit bounce modes.

## Mode A — Processed bounce to new instrument

- Render the selected instrument performance.
- Print the selected instrument processing into the waveform.
- Create a new sample instrument.
- Leave the original instrument unchanged.
- Leave all existing sequencer notes unchanged.
- Avoid copying processing already printed into the sample.

## Mode B — Raw bounce to new instrument

- Render the selected instrument source without the designated instrument EQ and insert processing.
- Create a new sample instrument.
- Copy compatible EQ, FX and plugin states to the new instrument.
- Preserve the original instrument.
- Preserve all existing sequencer notes.

The hosted source synthesiser is rendered into audio; it must not accidentally be duplicated as an additional active sound source.

## Mode C — Replace performance with bounced audio

- Render the selected instrument performance as raw audio.
- Preserve compatible EQ, FX and plugin states.
- Replace the instrument in its existing slot where safe.
- Replace the relevant original notes with a single note triggering the bounced sample.
- Leave notes belonging to other instruments untouched.

If the instrument is referenced outside the selected bounce scope, detect this before replacement.

Do not silently alter other song sections.

Provide a safe clone-and-remap alternative or explicit confirmation of the affected scope.

## General bounce requirements

Define:

- Selected range.
- Instrument identity.
- Block or song scope.
- Render start.
- Render end.
- Effect tail behaviour.
- Processing boundaries.
- Normalisation options.
- Output sample rate.
- Channel count.
- Plugin latency trimming.

Preserve automation and document whether each automation source is printed, copied or remains outside the bounce boundary.

Do not double-apply processing.

Do not introduce timing errors.

Do not silently truncate tails.

Provide progress and cancellation.

Keep rendering away from the real-time playback callback.

Make destructive replacement atomic and undoable, subject to documented memory limits.

Validate all three modes using deterministic projects, mixed-instrument tracks, hosted instruments, high-latency effects and save/reopen tests.

---

# 13. PW09 — MODULATION AND AUTOMATION EXPANSION

## Item 32 — Instrument envelope triggering

The owner reports that FX envelopes configured to trigger from notes do not respond correctly during MIDI or computer-keyboard auditioning.

Correct this behaviour.

Envelope and compatible note-triggered modulation must respond to:

- Sequenced notes.
- MIDI keyboard notes.
- Computer keyboard audition.
- Recorded performance notes.
- Notes from every track using the associated instrument.

Provide AUTO as the normal trigger-source option.

AUTO must resolve triggering by actual instrument identity.

Example:

If instrument 07 appears on Tracks 2 and 5, both tracks can trigger instrument 07's envelope, but notes belonging to other instruments on those tracks must not trigger it.

Preserve manual trigger-source selection where useful.

Define overlapping note, gate, retrigger and note-off behaviour.

Reuse the existing TB6 ModEngine and note-event infrastructure.

## Item 33 — Modulator-to-modulator routing

Extend the existing modulation system.

Do not introduce a separate modulation engine.

The existing TB6 programme already contains a 32-modulator architecture. Preserve that approved capacity and assess compatibility with the proposed routes.

Support compatible destinations such as:

- LFO rate.
- LFO depth.
- LFO offset.
- Modulation amount.
- Envelope attack.
- Envelope decay.
- Envelope sustain.
- Envelope release.
- Stepper rate.
- Compatible stepper parameters.
- Other supported modulator controls.

Allow right-clicking an FX parameter knob to select a modulation source.

Provide a clear indication of modulation assignments.

Allow compatible modulation parameters to be automated from the sequencer AUTOMATION page using drawn curves.

Define:

- Stable parameter identities.
- Evaluation order.
- Scaling.
- Bipolar and unipolar behaviour.
- Clamping.
- Smoothing.
- Automation precedence.
- TABLE interaction.
- Note-trigger interaction.

Prevent invalid and circular modulation dependencies.

Do not introduce uncontrolled recursive feedback or unstable modulation evaluation.

Demonstrate, for example:

An envelope modulates PHAT CRUSHER filter cutoff while an LFO modulates the envelope's cutoff modulation amount.

Provide deterministic tests and submit relevant DSP changes for independent review.

---

# 14. PW10 — TWISTED DRUM LAB

**Original PDF item 34**

**Working feature name: TWISTED DRUM LAB**

This is a major new creative instrument.

The owner requires a proof of concept and detailed specification before production integration.

Begin research and an isolated prototype in parallel.

Do not integrate it into the production song format before design approval.

## 14.1 Concept

An FL Studio-inspired step sequencer instrument presented in the existing POLAR visual style.

It must integrate with the main tracker rather than operate as an unrelated standalone drum machine.

## 14.2 Sample lanes

Support up to 16 sample lanes.

Each lane should provide appropriate existing instrument functionality:

- Sample browser.
- Sample replacement.
- Preview.
- Pitch.
- Fine tuning.
- Volume.
- Pan.
- ADSR.
- Filter.
- Filter envelope.
- Compatible FX.
- Compatible modulation.
- Mute.
- Solo.

Reuse existing playback, envelope, filter and effect code.

## 14.3 Pattern banks

Provide eight independent pattern banks.

Support pattern lengths of:

- Two bars.
- Four bars.
- Eight bars.

Assess useful shorter editing views without removing the requested pattern lengths.

Provide appropriate scrolling, zoom and bar navigation.

## 14.4 Step editing

Support:

- Note entry.
- Per-step velocity.
- Pitch changes.
- Compatible tracker FX commands.
- Rolls.
- Retriggers.
- Note delays.
- Other approved per-step functions.

Reuse the existing tracker command semantics where technically possible.

Do not invent incompatible duplicate command meanings.

## 14.5 Pattern triggering

Assign a dedicated MIDI or tracker note to each of the eight patterns.

Support:

- Immediate pattern switching.
- Quantised pattern switching.

Show the active and queued patterns.

Define behaviour on note-off, transport stop and retrigger.

Synchronise with the master transport.

## 14.6 Export to tracker

Provide EXPORT TO TRACKER.

Export the selected pattern bank — not a fixed bank number.

The owner PDF gives conflicting example bank numbers; interpret the workflow as exporting whichever bank is selected.

The user selects a destination or receives a suggested available track allocation.

The export should create between one and sixteen instruments as required by the used sample lanes.

Transfer compatible:

- Samples.
- Pitch.
- Volume.
- Pan.
- ADSR.
- Filters.
- FX.
- Modulation.
- Per-step note data.
- Velocity.
- Tracker commands.

Preserve the original rhythm and simultaneous hits.

A single monophonic tracker lane cannot represent independent simultaneous drum events.

Therefore support multi-lane export, allocating sufficient tracker lanes without overwriting existing content.

If insufficient free lanes or instrument slots exist, show a clear capacity warning and available alternatives.

Do not silently discard notes.

## 14.7 Rendered audio export

Provide an alternative export mode that renders the drum pattern to audio.

Assess appropriate options for:

- Complete drum loop.
- Individual stems.
- Selected sample lanes.
- Effect tails.

Integrate with the existing bounce engine.

## 14.8 Proof-of-concept deliverables

Provide:

1. Detailed POLAR mock-up.
2. Interactive or executable isolated prototype.
3. Sixteen-lane layout demonstration.
4. Eight independently editable pattern banks.
5. Sample browser workflow.
6. Parameter editor demonstration.
7. MIDI pattern switching demonstration.
8. Tracker export example.
9. Simultaneous-hit handling example.
10. Resource and architecture assessment.
11. Song-format proposal if required.
12. Acceptance test specification.

Demonstrate a representative Jungle rhythm with kick, snare, ghost snare, closed hi-hat, open hi-hat and percussion.

Submit the proof of concept for owner approval before full production integration.

---

# 15. PW11 — PROJECT STORAGE, PRESERVATION AND CLOUD NOTES

Combine items 6, 7, 46 and 47 into one coherent project-management architecture.

## Item 6 — User-configurable storage locations

Introduce a STORAGE or FILE LOCATIONS section in Settings.

Allow the user to choose default destinations for applicable user-created content:

- Projects.
- Songs.
- Instruments.
- Synth presets.
- FX presets.
- EQ presets.
- TABLE presets.
- Sample libraries.
- Sample bundles.
- Drum kits.
- Bounces.
- Rendered audio.
- Stems.
- Mixdowns.
- Project bundles.
- Backups.
- Project versions.
- Song previews.
- User notes.
- Feedback reports.
- Feedback images.

Allow internal drives, external drives, USB storage and user-selected synchronised folders.

Provide browse, reset-to-default and open-folder actions.

Handle unavailable, removed, read-only and permission-restricted destinations.

Do not silently write to unexpected fallback locations.

Separate configurable user content from mandatory operating-system application data.

Existing files must not be moved or deleted automatically merely because a default destination changes.

Provide safe optional migration where appropriate.

## Item 7 — Complete project archive

Introduce:

COLLECT ALL & SAVE / EXPORT PROJECT BUNDLE

The objective is long-term preservation of a production project.

The owner wants to reopen a song years later even if the latest application is incompatible with the original project.

Include applicable:

- Self-contained song file.
- Samples used in the project.
- User instruments.
- Built-in synth presets or embedded synth state.
- FX presets.
- EQ presets.
- TABLE data.
- Automation.
- Modulation.
- Song notes.
- Project metadata.
- User-selected reference images.
- Optional rendered audio stems.
- Optional mixdown.
- Optional preview audio.
- Historical application installer.

Include the exact original application installer when available.

Installer inclusion is enabled by default but may be disabled to reduce archive size.

For macOS, preserve the actual historical DMG or other verified installer where available.

For Windows, preserve the corresponding installer or portable package where available.

Do not construct or claim an exact historical installer that cannot be verified.

Record version, platform, commit/build identity and checksums.

### Third-party plugin preservation

Preserve plugin identification and state wherever technically possible:

- AU/VST3 format.
- Vendor.
- Plugin name.
- Stable identifier.
- Version, where available.
- Preset/state data.
- Automation parameter mapping.
- Instance information.
- Relevant routing.

Do not automatically copy or redistribute third-party plugin binaries, licences or credentials.

Plugin licensing and future operating-system compatibility cannot be guaranteed.

Offer rendered stems or processed audio as an additional long-term preservation safeguard.

### Archive integrity

Provide a manifest with checksums.

Validate archive contents before declaring export successful.

Restore to a new location without overwriting existing files.

Reject invalid archive paths and unsafe extraction.

Provide a human-readable missing-dependency report.

## Item 46 — SONG NOTES navigation

Add a dedicated NOTES button on the main screen near EDIT in the BLOCK section.

Open the existing song notes system.

Do not introduce a second unrelated notes editor.

Keep SONG NOTES separate from global BUGS & REQUESTS.

Extend PF-021.

## Item 47 — Optional cloud project folders and remote notes

Implement the previously proposed architecture in the owner PDF.

Preserve standalone .prv songs and existing Save/Save As functionality.

Do not require cloud storage.

Provide optional project folders.

Suggested structure:

Dark Bristol Roller/
- Dark Bristol Roller.prv
- Song Notes.md
- Latest Preview.wav
- Project.json
- Images/
- References/
- Exports/
- Versions/
- Presets/

The .prv file remains self-contained wherever possible.

Do not unnecessarily duplicate embedded sample data.

### Cloud providers

Support normal user-selected synchronised folders, including:

- Dropbox.
- iCloud Drive.
- OneDrive.
- Google Drive.
- Other suitable synchronised directories.

The first implementation should use normal filesystem access rather than requiring proprietary cloud-provider integration.

### Remote notes

Use a UTF-8 Markdown sidecar:

Song Notes.md

Allow the owner to edit notes using a compatible phone, tablet or desktop editor.

On project reopening, load the latest valid external notes.

While the project is open, detect external changes and offer reload or merge.

### Conflict protection

Use:

- Stable project ID.
- Content hashes.
- Last-synchronised revision.
- Atomic writes.
- Conflict detection.
- Keep-both or merge options.

Do not rely on timestamps alone.

If the desktop and mobile versions have changed since the same revision, preserve both.

Never silently overwrite newer external notes.

Preserve embedded notes as a portable snapshot.

Handle missing sidecars, external folder renaming, incomplete uploads and unavailable cloud files.

### Project migration

Provide:

- Create Project.
- Convert Song to Project.
- Export Portable Archive.
- Restore Project Archive.

Conversion must preserve the original standalone song.

Any song-format changes require independent review and separate approval.

### Remote review

Support exporting a project preview so the owner can listen while travelling and update notes.

Use WAV or another supported format initially.

MP3 remains subject to the existing PF-020 licensing decision.

### Future development — Twisted Companion

Register, but do not prioritise ahead of core project-folder and remote-note functionality:

- Mobile project browser.
- Preview audio.
- Remote notes.
- Production checklists.
- Ideas.
- Timestamped audio comments.
- Voice notes.
- Reference images.
- Arrangement planning.
- Project status.
- Version history.
- Global ideas notebook.
- Project dashboard.
- Export history.

A dedicated mobile app or PWA requires a separate secure architecture proposal.

The owner has approved cloud folders and editable notes first.

### Acceptance

Test:

- Existing .prv round-trip.
- Safe project conversion.
- Original file preservation.
- Save/reopen.
- Remote edits while closed.
- External edits while open.
- Concurrent edits.
- Offline editing and reconnection.
- Missing notes sidecar.
- Partially synchronised files.
- Unicode notes.
- Renamed project folders.
- External drive removal.
- Archive creation and restoration.
- Checksums.
- Missing plugins.
- Mac and Windows compatibility.

All file operations must remain off the audio callback.

---

# 16. PW12 — ILLUSTRATED BUG AND FEATURE REPORTING

**Original PDF item 45**

Extend the existing PF-022 application-wide feedback notebook.

Rename:

FEEDBACK — ALL SONGS

to:

BUGS & REQUESTS

Keep SONG NOTES separate.

## Report structure

Provide clear numbered entries.

Support:

- BUG.
- FEATURE.
- GUI.
- Optional severity.
- Title.
- Description.
- Reproduction steps.
- Expected behaviour.
- Actual behaviour.
- Attachments.

Automatically capture relevant build, platform, skin, song name and date information.

Allow several issues under one feedback session without requiring repeated unnecessary headers.

Improve the existing +BUG / +FEATURE / +GUI workflow.

Preserve existing feedback text and copy/export functionality.

## Image attachments

Support:

- Clipboard image paste.
- Drag and drop.
- Image file selection.
- PNG.
- JPEG.
- WebP where supported.
- Thumbnails.
- Enlarge.
- Remove.

Add in-app screenshot capture and annotation as a separately staged extension if needed.

Annotations should preserve original images.

Allow arrows, boxes, circles and text.

Store images as files associated with stable issue and attachment IDs.

Do not embed large image payloads in the active song.

Do not consume significant audio-production memory.

Load thumbnails on demand and bound image caching.

Handle image size limits and malformed files safely.

## Export

Provide:

EXPORT FEEDBACK ZIP

Example:

Twisted_Tracker_Feedback.zip
- Feedback.txt
- Report_Metadata.json
- Images/BUG_001_Mixer.png
- Images/BUG_002_Sample_Editor.png
- Images/GUI_003_PARAMS.png

Each image must be traceable to the associated issue.

Verify the ZIP before reporting success.

Provide an optional plain-text export.

Never automatically upload or share feedback.

The owner controls distribution.

---

# 17. EXISTING ROADMAP RECONCILIATION

Extend existing items rather than create redundant development frameworks.

At minimum, reconcile the following:

| Existing ID or area | New requirements |
|---|---|
| PB-002 / PB-010 | Item 38 keyboard focus regression |
| PF-003 | Items 16 and 50 song/arrangement navigation |
| PF-008 | Items 9 and 51 track ordering and 16-channel presentation |
| PF-010 | Item 25 genome animation |
| PF-011 | Items 6, 7 and 57 preset and instrument preservation |
| PF-012 | Item 33 live FX and modulation control |
| PF-015 / PF-016 | Items 7, 9, 20, 42 and 57 reference integrity |
| PF-019 | Items 6, 7 and 47 backups and storage |
| PF-020 | Project preview export formats |
| PF-021 | Items 46 and 47 song notes |
| PF-022 | Item 45 illustrated feedback |
| PF-024 | Documentation for all new functionality |
| PF-025 / PF-026 | Items 5 and 33 automation |
| PF-027 / PF-028 | Items 1, 15, 32, 33 and 48 TABLE, FX and modulation |
| PG-005 | Items 20, 42 and 43 context menus and cloning |
| PG-006 / PG-019 | Item 11 shared track names |
| PG-015 / PG-024 | POLAR visual changes |
| PG-021 / PG-022 | Items 1, 2, 5, 12, 14 and 15 EQ and FX pages |
| PG-025 / PG-026 | Preserve embedded and detachable plugin editors |
| PG-027 | Item 1 adaptive FX control sizes |
| PR-AUD-008 / 012 / 013 | Items 13 and 55 latency architecture |
| PR-AUD-019 | Items 16, 50, 55 and 56 timing and transport |
| PR-AUD-024 / 025 | Item 8 bounce engine |
| PR-AUD-026 / 032 | Items 32 and 55 instrument event timing |
| PR-AUD-001 | Real-time safety and architecture dependencies |

These mappings are starting points for the source audit, not instructions to combine unrelated issue histories or close unverified issues.

Also consider related concepts from the separate Twisted Tracker ideas register:

https://chatgpt.com/space/page_b8ca72d4c9e8819192eb453fce3d5645

Particularly:

- TG-004–009: project protection and notes.
- TG-069–088: advanced sequencer tools.
- TG-089–102: Song Mode and arrangement.
- TG-114–117: modulation and visual feedback.
- TG-126–135: ducking, metering, freezing and bouncing.
- TG-136–147: interface workflow.
- TG-148–151: PDC, visual compensation and latency diagnostics.

These TG identifiers belong to a separate ideas register and are not native Paula engineering issue IDs.

Do not assume hardware firmware functionality is available in the desktop application.

## Proposed stage allocation

### Beta 3.1 — Stability and workflow

- Reproduce and correct owner-reported regressions.
- Existing PDC and display timing audit.
- Keyboard focus.
- Sample replacement preservation.
- POLAR corrections.
- Plugin browser and slot management.
- Continue existing Windows validation.

### Beta 4 — Functional development

- Sequencer editing tools.
- Instrument workflows.
- EQ and FX extensions.
- Modulation enhancements.
- Bounce modes.
- Arrangement operations.
- Approved independent creative functionality.

### Beta 5 — POLAR and production workflow

- Complete adaptive interfaces.
- Mixer interface.
- Instrument activity.
- Reused block indicators.
- Navigation consistency.
- Approved Drum Lab interface development.

### Beta 6 — Audio architecture and compatibility

- Reviewed subgroup routing architecture.
- Complete PDC/VDC integration.
- Performance monitoring modes.
- Reviewed project storage architecture.
- Shared DSP integration.
- Expanded compatibility and performance testing.

Cloud notes, illustrated feedback, Drum Lab prototyping and other independent packages may begin earlier in parallel.

### Pre-release

Align MUTATOR and the remaining applicable skins with POLAR after the POLAR implementation is substantially complete.

### Release candidate

Full validation, compatibility testing, documentation and final product-owner approval.

---

# 18. ENGINEERING GUARDRAILS

The following restrictions are mandatory.

## Protected audio behaviour

Preserve:

- Amiga playback.
- Akai playback.
- Existing 8-bit processing.
- Other approved heritage engines.
- Intentional DSP character.
- Existing manual sample slice positions.
- Sample start positions.
- Approved timing behaviour.
- Existing musical projects.

Do not treat intentional vintage characteristics as defects.

Do not silently modernise protected DSP.

Keep CHOPPAGE unchanged unless separately authorised.

## POLAR-first

All new visual implementations are POLAR-first.

Record corresponding future skin work in INTERFACE_ALIGNMENT_REGISTER.md.

Shared functionality must remain reusable by other skins.

Do not redesign MUTATOR and the remaining skins during POLAR development.

## Compatibility

Never silently introduce incompatible song-format changes.

For any required persistence extension, provide:

- Schema specification.
- Format version.
- Migration strategy.
- Backward compatibility assessment.
- Forward compatibility behaviour.
- Legacy project fixtures.
- Downgrade limitations.
- Corruption handling.
- Independent engineering review.

Use existing representations where appropriate, but do not misuse spare fields or reserved command identifiers.

## Real-time safety

No new blocking operations on the audio callback.

Avoid:

- File I/O.
- Network I/O.
- Dynamic memory allocation.
- Blocking locks.
- Plugin scanning.
- Image processing.
- Archive compression.
- GUI rendering.
- Unbounded routing evaluation.

Measure performance before and after substantial changes.

## Regression protection

Never weaken existing tests simply to obtain a pass.

Use deterministic tests where possible.

Where numerical tolerances are required, justify them scientifically.

Retain existing Linux bit-exact heritage tests.

Distinguish:

- Implemented.
- Compiled.
- Automated tests passed.
- Native tests passed.
- Independently verified.
- Owner accepted.

Never report a test as passed without actual evidence.

---

# 19. DSP-LAB VALIDATION

Use the released DSP-Lab v1.0.0 baseline and existing approved integration methods.

Do not begin unapproved DSP-Lab product development merely to accommodate this programme.

Where the current DSP-Lab capability is insufficient, prepare a separately reviewed test extension or external measurement harness.

Submit relevant findings for independent review, especially:

- Plugin latency.
- Signal-path alignment.
- Subgroup summing.
- Return routing.
- Sidechain alignment.
- Instrument output gain.
- Meter correctness.
- Bounce alignment.
- Modulation evaluation.
- Mono/poly voice behaviour.
- Timing changes.
- Real-time allocations.
- CPU performance.
- Protected DSP regression hashes.

Physical display-to-audio verification is additionally required for VDC.

Do not claim that an offline audio test alone proves graphical synchronisation.

---

# 20. DEVELOPMENT INFRASTRUCTURE

Respect the Twisted Genetics shared development architecture.

Preserve existing Mac, Windows and Linux build infrastructure.

Respect Music Production Protection.

The MacBook Pro music-production workstation must not be used for managed local builds or tests while Music Production Mode is enabled.

Do not modify:

- Ableton Live settings.
- Core Audio settings.
- Audio interface drivers.
- Existing production plugins.
- Unrelated workstation settings.

Queue local builds where required.

Continue approved cloud-based development where appropriate.

Respect existing build-budget controls.

Avoid unnecessary duplicate GitHub Actions runs.

Do not package a separate application build for every small work package.

Use targeted tests during development and consolidated validation before integration.

Existing Windows-only validation and specifically authorised packaging runs retain their own scope.

Additional paid build usage or packaging outside existing approval requires the applicable authorisation.

---

# 21. CONTINUOUS DEVELOPMENT INSTRUCTIONS

Continue autonomously with approved work.

Do not stop after every routine implementation step.

Do not repeatedly request approval for decisions D1–D16.

Where a major architectural or visual design requires approval:

1. Prepare the necessary specification and evidence.
2. Mark only the affected work as blocked.
3. Continue other independent approved development.
4. Present genuine decisions requiring product-owner or independent-review approval.

Do not stop the entire programme because one package is blocked.

Use checkpoint reports for communication and evidence, not as artificial development barriers.

Persist progress so work can resume cleanly following a conversation or execution-session interruption.

Do not claim work is continuing when no actual execution session is active.

## Stop or seek approval only where necessary

Examples:

- Major unapproved song-format changes.
- Production DSP modifications outside approved scope.
- Architectural integration requiring independent review.
- Drum Lab production design approval.
- Destructive data migration.
- Additional expenditure.
- Legal or licensing commitments.
- Production integration or release approval.
- Merge to main.
- Genuine unresolved product decisions.

Routine implementation, testing, documentation and approved bug corrections should continue without unnecessary interruption.

---

# 22. DOCUMENTATION AND REPORTING

Create a new permanent programme brief, for example:

docs/tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md

Create a detailed engineering register:

docs/engineering/PRODUCTION_WORKFLOW_REGISTER.md

Maintain:

- Original PDF item number.
- Existing engineering ID.
- New engineering ID where necessary.
- Requirement.
- Work package.
- Priority.
- Dependency.
- Assigned branch/worktree.
- Implementation status.
- Reproduction evidence.
- Test evidence.
- Independent-review status.
- Native validation status.
- Owner acceptance.

Update ROADMAP.md without deleting unrelated existing commitments.

Do not overwrite TASK.md if it is still required for active Windows work. Preserve that task and link the new programme from the appropriate coordination documents.

Update STATUS.md with a concise summary and links to detailed records.

Record all deferred skin alignment.

Update the integrated HELP and illustrated manual as features are implemented.

For every new user-facing feature, provide:

- Purpose.
- Where to find it.
- How to use it.
- Keyboard shortcuts.
- Limitations.
- Relevant screenshots.
- Example workflow.

---

# 23. INCREMENTAL OWNER TESTING

The owner should not have to repeat the entire application acceptance checklist after every update.

For each consolidated owner-testing build, provide a persistent checklist covering:

- New features.
- Corrected bugs.
- Directly affected functionality.
- Relevant regressions.

Include the original PDF item number beside each test.

Record PASS, FAIL, SKIP and comments without losing previous results.

Provide suitable test projects for complex routing, automation, latency, bouncing and Drum Lab functionality.

Do not claim owner acceptance from automated test success.

Mac and Windows acceptance remain separate.

---

# 24. INITIAL DELIVERY REQUIREMENTS

Your first programme checkpoint must provide:

1. Confirmed current branch and commit.
2. Latest distributed Mac and Windows build identities.
3. Existing work that must remain protected.
4. Complete reconciliation of all 57 numbered PDF positions, with 19 marked blank.
5. Existing engineering issue mappings.
6. Reproduction priorities.
7. Proposed new issue identifiers.
8. Parallel worktree and branch plan.
9. Shared-component ownership and dependencies.
10. Revised roadmap.
11. Audio timing and PDC investigation plan.
12. Subgroup architecture proposal.
13. Project storage and archive architecture proposal.
14. Drum Lab proof-of-concept plan.
15. Compatibility risks.
16. Test strategy.
17. Independent engineering review requirements.
18. Owner decisions already approved.
19. Any genuinely unresolved decisions.
20. Evidence of straightforward approved work already started, where safe.

Do not wait for the major architecture reviews before beginning independent, low-risk approved corrections.

---

# 25. FINAL INSTRUCTION

Start the reconciliation and parallel development programme now.

The attached owner PDF is the primary visual and functional reference.

Retain every numbered requirement.

Do not omit features because they are difficult or belong to a later development stage.

Do not duplicate existing functionality.

Do not silently change approved sound engines, song formats or interface designs.

Protect the current working application and existing production projects.

Continue development across all unblocked approved work packages.

Maintain verifiable evidence and submit significant architectural work to ChatGPT for independent engineering review.

The product owner retains final approval.

**Proceed.**