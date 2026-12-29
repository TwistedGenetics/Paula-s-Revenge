# PAULA PW.10 — FINAL OWNER DECISIONS AND DEVELOPMENT CONTINUATION

The owner authorises the following revised development plan. This supersedes previous conflicting instructions.

## 1. MANDATORY — DROP THE ENTIRE INDEPENDENT TRACK GRID FEATURE

The owner has decided to permanently abandon the entire independent per-track grid feature.

**This is a cancellation, not a deferral.**

This includes ALL independent grid ratios, independent track timing modes, experimental playback changes, associated song-format extensions and interface developments.

- Stop all independent track grid development immediately.
- Do not merge the experimental `pw/pw10-grid-study` branch into Paula.
- Archive that branch for historical reference only.
- Remove the independent track grid requirement from the active roadmap.
- Cancel all associated design approvals, implementation stages and testing.
- Update STATUS.md, ROADMAP.md, CLAUDE.md and the engineering registers as appropriate.
- Record this requirement as withdrawn by the owner.
- Do not revisit or reintroduce independent track grids without an explicit new owner request.

Retain existing conventional tracker sequencing, selected-note triplets, micro-timing, groove and all other established timing functionality.

Drum Lab must use the existing song clock and must not depend on the abandoned independent track grid architecture.

Redirect development resources towards PW.10 delivery, outstanding bug corrections, Twisted Drum Lab and exact modulation improvements.

## 2. Outstanding PW.10 corrections

Retain completed work and address outstanding confirmed defects:

- NEW-100 delay, chorus and synthesizer memory boundary corrections.
- NEW-101 instrument copying, saving, loading and modulation assignments.
- Address ChatGPT's remaining NEW-101 finding concerning instrument-specific envelope trigger reassignment when loading saved instruments.
- Serum AU slow preset loading. Preserve the working VST3 implementation.
- Master mixer and toolbar metering alignment.
- Instrument replacement protection.
- Non-destructive instrument navigation.
- BLOCK page Up/Down keyboard navigation.
- Custom POLAR colour scheme compatibility.
- Optional animated logo, disabled by default.

For NEW-102, ChatGPT recommends correcting micro-timed note collisions in new projects and offering existing projects an explicit option to enable corrected playback. Preserve existing project playback pending the owner's decision.

Do not reopen completed work without evidence of a remaining defect.

## 3. TWISTED DRUM LAB — OWNER DESIGN APPROVAL

The owner approves the existing interactive POLAR Drum Lab design, subject to the additional workflow requirements specified below.

Approved visual reference:

`docs/design/production-workflow/PW10_drum_lab/poc/Twisted_Drum_Lab_POLAR_POC.html`

Preserve its appearance, colours, step sequencer layout and controls.

Do not redesign it, invent another interface or substantially alter the approved visual design.

Drum Lab must integrate naturally into Paula.

## 4. Native Drum Lab instrument

Drum Lab must operate as a native instrument inside Paula rather than as a separate application.

Support:

- Up to 16 sample lanes.
- Eight independently editable patterns.
- Two-, four- and eight-bar pattern lengths.
- Conventional sixteenth-note step sequencing.
- Synchronisation with Paula's existing master song clock.
- Per-step velocity.
- Per-step pitch.
- Rolls and retriggers.
- Note delays.
- Compatible tracker FX commands.
- Immediate and quantised pattern switching.
- Active and queued pattern indication.
- Individual lane mute and solo.

Reuse Paula's existing sample playback, DSP, effects, modulation, routing and rendering infrastructure wherever practical.

Do not create a separate timing architecture or resurrect independent track grids.

## 5. Real sample loading

The current proof of concept uses synthesised demonstration sounds.

The production Drum Lab must support real sample loading.

Each sample lane must support:

- Browsing through Paula's existing sample browser.
- Dragging audio files from Finder.
- Loading samples from instruments already present in the project.
- Sample replacement.
- Sample auditioning.
- Sample name display.
- Waveform display where appropriate.

Loading a sample from an existing instrument must not unexpectedly change that original instrument.

Reuse sample data safely where practical while allowing Drum Lab lane parameters to be independently edited.

All samples must be preserved through project saving and Collect All & Save.

## 6. Sample lane parameters

Each Drum Lab lane must support appropriate existing Paula instrument functionality:

- Pitch.
- Fine tuning.
- Volume.
- Pan.
- Sample start and end.
- Loop settings where applicable.
- Amplitude ADSR.
- Filter.
- Resonance.
- Filter envelope.
- EQ.
- Insert FX.
- Unified modulation.
- Mute.
- Solo.

Reuse the approved POLAR interface components.

All eligible parameters must support the existing unified modulation system and automation functionality.

Do not introduce a separate modulation implementation.

## 7. PRIMARY WORKFLOW — DRAG DRUM LAB INTO ONE TRACKER CHANNEL

This is the owner's preferred workflow.

The owner must be able to drag a Drum Lab pattern directly into a tracker channel at a selected position.

Paula must:

1. Create or assign the appropriate Drum Lab instrument.
2. Insert the corresponding pattern-trigger note.
3. Preserve the kit's samples, lane settings, filters, effects and modulation.
4. Synchronise the pattern with the existing song.
5. Play simultaneous drum hits correctly.
6. Route the kit's combined output through the selected tracker channel.

A complete 16-lane Drum Lab pattern must be capable of playing through one tracker channel without consuming 16 individual tracker channels.

The eight patterns use the established trigger-note assignments:

| Note | Pattern |
|---|---|
| C-3 | Pattern 1 |
| C#3 | Pattern 2 |
| D-3 | Pattern 3 |
| D#3 | Pattern 4 |
| E-3 | Pattern 5 |
| F-3 | Pattern 6 |
| F#3 | Pattern 7 |
| G-3 | Pattern 8 |

Support the approved pattern switching options:

- Immediate.
- Next bar.
- End of current pattern.

Define consistent behaviour for note-off, STOP, block playback, block looping, song jumps and pattern retriggering.

Do not duplicate an entire kit simply because another pattern from the same Drum Lab instance is inserted into the sequencer.

Double-clicking the Drum Lab instrument or selecting EDIT must reopen its editor.

All patterns remain editable after insertion.

## 8. EXPORT TO TRACKER — SINGLE TRACK

The owner also wants the option to convert a Drum Lab pattern into conventional Paula instruments and tracker notes on a single tracker channel.

Automatically create the required instruments in unused instrument slots.

For example:

- 08 — Kick.
- 09 — Snare.
- 0A — Ghost snare.
- 0B — Closed hi-hat.
- 0C — Open hi-hat.
- 0D — Percussion.

Populate the destination tracker channel with the relevant instrument numbers, notes and commands.

This export mode must only proceed where the original rhythm and playback can be represented faithfully in a single ordinary tracker channel.

Acknowledge the existing tracker limitation: simultaneous independent drum events cannot always be represented by one ordinary note/instrument cell.

Do not silently discard simultaneous hits, alter timing, discard FX commands or shorten sample tails to force the export.

Where faithful single-track conversion is impossible, offer:

- Live Drum Lab instrument on one tracker channel.
- Separate-track export.
- Bounce to sample.

Do not redesign the tracker engine to overcome this limitation as part of this feature.

## 9. EXPORT TO TRACKER — SEPARATE TRACKS

Provide a second export option that converts the selected Drum Lab pattern into conventional Paula instruments across multiple tracker channels.

Automatically calculate the required number of instruments and tracks.

Preserve:

- Samples.
- Simultaneous hits.
- Note timing.
- Velocity.
- Pitch.
- Compatible tracker commands.
- Instrument parameters.
- Effects.
- Modulation.

Show the proposed destination track and instrument allocation before completing the operation.

Use available instrument slots and tracker channels.

Do not overwrite existing project material without explicit permission.

The original Drum Lab kit and patterns remain available.

## 10. Audio rendering and bouncing

Provide the following export options using Paula's existing rendering and bounce infrastructure:

### Bounce to sample

Render the selected Drum Lab pattern as a complete drum loop and load it into a new Paula instrument.

The owner can then chop, repitch, reverse, loop and retrigger it like any other sampled jungle break.

### Export loop

Render the complete selected pattern as an audio file.

### Export stems

Render individual Drum Lab lanes as separate audio files.

### Export selected lanes

Render only the selected lanes.

Provide an option to preserve appropriate effect tails.

All rendered audio must follow Paula's existing export and monitoring rules.

Monitor volume must not alter exported audio levels.

## 11. Mixer integration

A live Drum Lab instrument uses the mixer channel associated with its tracker channel.

Individual sample lanes have independent volume, pan, filtering, envelopes, effects and modulation before their combined output reaches the mixer channel.

The existing mixer operates normally, including:

- Channel gain.
- EQ.
- Insert FX.
- Sends.
- Groups.
- Master routing.
- Mixer modulation.
- Sequencer automation.

Do not automatically allocate additional mixer channels when creating a Drum Lab instrument.

Independent routing of individual live Drum Lab lanes to separate mixer channels may be considered later, but must not complicate or delay the initial implementation.

Preserve the approved mixer layout.

## 12. Kit and pattern management

Provide:

- Save Drum Lab kit.
- Load Drum Lab kit.
- Save pattern.
- Load pattern.
- Copy pattern.
- Paste pattern.
- Duplicate pattern.
- Clear pattern.
- Undo and redo.
- Individual sample replacement.

Saved kits must preserve samples, pattern data, parameters, effects and modulation.

Complete Drum Lab instances must survive project save and reopen.

Avoid unnecessary duplication of sample data.

## 13. Project protection

All Drum Lab insertion and export operations must preserve existing project content.

Before writing anything, calculate whether sufficient instrument slots and tracker channels exist.

If resources are insufficient:

- Explain the limitation clearly.
- Offer an appropriate alternative.
- Do not overwrite existing instruments.
- Do not partially export the pattern.
- Do not silently discard notes.

All committed insertion and export operations must support undo.

Existing projects that do not use Drum Lab must continue to load and play normally.

## 14. Exact modulation research

Continue the destination-level exact modulation work independently.

ChatGPT approves the research direction, not production integration yet.

Address the remaining findings:

- Correctly restore destination parameters to their base values when modulation offsets reach zero.
- Avoid dynamic memory allocations on the realtime audio thread.
- Resolve remaining buffer-dependent behaviour.
- Investigate consistency between realtime playback and offline rendering.
- Preserve full-buffer processing of hosted AU/VST3 plug-ins where possible.

Do not implement whole-engine 32-sample processing.

Do not create a separate modulation system.

Keep the existing approved modulation interface.

Exact modulation should remain optional per project when eventually integrated, with existing songs retaining their established playback behaviour.

## 15. Development priorities

The owner wants efficient parallel development where practical.

### Priority A — PW.10 studio delivery

Complete the outstanding PW.10 corrections and prepare a consolidated studio candidate.

Do not delay PW.10 waiting for Drum Lab or exact modulation research.

### Priority B — Drum Lab

Begin implementation on an isolated development branch using the approved design and the explicit workflows in this brief.

Reuse existing components wherever practical.

### Priority C — Exact modulation

Continue isolated research and optimisation without disrupting PW.10 delivery.

The independent track grid feature is cancelled and is no longer a development priority.

## 16. Build reliability and efficiency

The owner does not want a return to the previous prolonged build recovery cycle.

- Retain the successful PW.9 delivery pipeline.
- Do not introduce new build infrastructure.
- Do not reinstate retired skins or their associated testing.
- Do not repeatedly test unchanged functionality without a genuine reason.
- Use focused regression checks for changed functionality.
- Use inexpensive Linux development validation wherever practical.
- Report genuine compilation failures, crashes and data loss.
- Do not treat unrelated cosmetic differences or optional performance telemetry as automatic delivery blockers.
- Avoid unnecessary checkpoints and routine approval requests.

Do not initiate a paid Mac build without the owner's authorisation.

The owner does not authorise installing development dependencies on his personal MacBook.

## 17. Roadmap reconciliation

Update the project documentation to reflect:

- Independent track grid feature: permanently withdrawn by owner.
- Existing selected-note triplets: retained.
- Existing groove and micro-timing: retained.
- Drum Lab visual design: approved.
- Drum Lab single-track live workflow: approved.
- Drum Lab conventional tracker exports: approved.
- Drum Lab audio bounce and stem exports: approved.
- Exact modulation: continued independent research.
- PW.10 delivery: immediate priority, independent of Drum Lab completion.

Do not count withdrawn functionality as an implemented feature.

## 18. Completion report

Return a concise report containing:

- Completed corrections.
- Commit references.
- Updated roadmap.
- Confirmation that independent track grid development has stopped.
- Drum Lab implementation progress.
- Outstanding genuine blockers.
- Focused test results.
- PW.10 studio build readiness.
- Any genuine decisions still required from the owner.

Do not merge to main or publish a production release without authorisation.

**Proceed now with the revised scope. Do not spend any further development time on independent track grids.**
