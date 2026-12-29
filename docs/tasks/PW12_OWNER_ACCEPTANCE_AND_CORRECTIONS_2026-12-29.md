# PAULA — PW.10 / PW.11 OWNER ACCEPTANCE AND PW.12 CONTINUATION

## 1. Owner studio acceptance

Build: 1.01.0-beta.3.1-pw.11 / 7584661

**18 PASS | 2 FAIL | 0 SKIP | 0 UNTESTED**

The owner accepts the passed functionality, subject to the additional corrections and refinements below.

The two failed tests are:

- Test 03 — Keyboard navigation.
- Test 18 — Animated logo.

The following functionality has passed owner studio acceptance:

- Serum AU preset loading.
- Master and toolbar metering.
- Duplication of modulated instruments.
- Saving and restoring modulated instruments.
- Instrument replacement and navigation.
- Drum Lab sample loading.
- Drum Lab pattern creation and switching.
- Drum Lab tracker drag/export.
- Drum Lab lane effects and modulation.
- Conventional tracker note export.
- Pattern bounce and stem export.
- Saving kits, patterns and projects.
- Delayed note volume.
- Micro-timing collision.
- Existing project compatibility.
- Custom colour schemes.
- Audio stability and dropouts.

Record these results in the project acceptance register. Retain all additional observations as open correction items.

Do not require the owner to repeat the complete PW.10/PW.11 acceptance suite.

## 2. Keyboard navigation — actual reported failure

This problem has survived multiple builds. The latest owner screenshot establishes an important distinction that previous corrections may have missed.

The screenshot shows:

- KEYS: SEQUENCE.
- The sequence panel has keyboard focus.
- Multiple sequence positions reference the same block, 000.
- The owner cannot navigate up and down using the keyboard.

The problem is not necessarily navigation between unique block numbers. It is navigation between sequence occurrences.

Investigate the actual keyboard event dispatch and focus ownership.

Required behaviour:

- Clicking the sequence list gives it keyboard focus.
- Up and Down select the previous and next sequence positions.
- Navigation works even when consecutive positions reference the same underlying block.
- The selected sequence position remains visible and the pattern view follows the selected block.
- Navigation does not reorder the sequence, change notes or create blocks.
- Existing playback, queued jumps, FOLLOW and arranger behaviour remain intact.
- Distinct block navigation in the BLOCK panel must also continue to work.

Reproduce the owner's exact example with six sequence positions referencing block 000.

Do not establish success merely by directly invoking a BlockPanel keyboard handler. Exercise keyboard dispatch after actual UI focus acquisition.

## 3. Tooltip drawing order

Owner screenshots show cyan panel focus borders drawn across the white tooltip and its text.

Correct the layer ordering.

Tooltips must:

- Appear above all underlying panels, focus borders, selection highlights and controls.
- Have an opaque background.
- Keep text unobstructed.
- Remain within the available window bounds.
- Not interfere with ordinary mouse interaction.

When the tooltip disappears, the normal focus indication must remain intact.

Preserve the approved POLAR visual design.

## 4. Instrument panel keyboard functionality

When the instrument list is highlighted and KEYS: INSTRUMENTS is displayed, the owner cannot audition the selected instrument using the MacBook keyboard.

Restore keyboard audition in this focus state.

Requirements:

- Musical keys audition the currently selected instrument.
- Existing octave, velocity and audition routing behaviour is preserved.
- Sample instruments, built-in synths and hosted AU/VST instruments are supported.
- Key release sends the appropriate note-off.
- Changing focus must not leave hanging notes.
- Auditioning in the instrument list does not write notes into the pattern unintentionally.
- Up/Down navigate the instrument list.
- Existing Delete behaviour is preserved.

Additionally, implement or correct:

- Cmd+C — Copy instrument.
- Cmd+X — Cut instrument.
- Cmd+V — Paste instrument.

Use the existing instrument clipboard and replacement operations wherever possible.

Preserve instrument settings, FX, modulation and supported plug-in state. Retain existing overwrite safeguards and Undo.

When a text-entry field has focus, normal text clipboard operations take precedence.

Do not accidentally invoke sequence or pattern clipboard commands when the instrument list owns keyboard focus.

## 5. Modulation visual feedback while stopped

The owner reports that modulation continues to affect sound when the song is stopped, but the modulation rings on the instrument controls do not show movement.

Correct the visual feedback.

The displayed modulation position must reflect the actual active modulation during:

- Song playback.
- Block playback.
- Keyboard audition.
- Modulation preview.
- Free-running and triggered modulators, where applicable.

Preserve the distinction between the base parameter value, modulation depth and instantaneous modulated value.

Do not generate artificial animation disconnected from the actual modulation engine.

Do not change existing audible modulation behaviour solely to resolve this visual issue.

## 6. Default file locations

Add a dedicated FILE LOCATIONS section in Settings.

The owner wants to choose a default storage location for everything Paula can save or export.

Provide:

- A common default storage root.
- Individual folder overrides for each save/export category.
- Browse buttons using the normal operating system directory picker.
- Persistent application preferences.
- Reset-to-default functionality.

Include, wherever applicable:

- Projects.
- Project archives and collected projects.
- Saved instruments.
- Drum Lab kits.
- Drum Lab patterns.
- Built-in synth presets.
- Effect presets.
- Samples and recorded audio.
- Pattern and block files.
- Tables, table banks and phrases.
- WAV and mixdown exports.
- Individual track exports and stems.
- Wavetables.
- POLAR colour schemes.
- Feedback and diagnostic exports.
- Any other existing user-facing save operation.

Audit all existing save dialogs to ensure no relevant category is omitted.

Support normal filesystem paths, including Dropbox, iCloud Drive, external drives and mounted network locations.

No proprietary cloud integration is required.

Rules:

- Previously saved projects continue saving to their existing location.
- New projects, new files and applicable Save As operations start in the configured location.
- The owner can always browse to another location.
- Missing, unavailable or read-only directories must produce a clear explanation and safe alternative.
- Never silently relocate existing files.
- Never overwrite or delete existing owner data.
- Existing project compatibility must be maintained.

Use the approved POLAR appearance.

## 7. Expand sample browser favourites

Four favourite sample locations are no longer sufficient.

Replace the fixed four-location limitation with an expandable, named list of favourite directories.

Allow:

- Add.
- Rename.
- Reorder.
- Remove.
- Scroll through larger lists.
- Quickly navigate to a saved location.

Preserve the owner's existing four favourites and their paths during migration.

Favourites must be shared consistently between the conventional sample browser and Drum Lab sample loading.

Removing a favourite removes only its reference, not the underlying files.

Avoid filling the interface with excessive permanently visible favourite buttons.

## 8. Drum Lab — double-click sample loading

Allow the owner to double-click a Drum Lab lane's sample name, lane label or empty sample slot to open the sample browser.

The browser must load the selected sample into that specific lane.

For occupied lanes:

- Preserve programmed steps.
- Preserve lane settings where appropriate.
- Use existing replacement safeguards.
- Support Undo.

Do not interfere with step-grid editing, existing single-click selection or drag-and-drop workflows.

## 9. Drum Lab — one-bar patterns

Add a 1 BAR pattern-length option alongside the existing supported pattern lengths.

A one-bar pattern should provide the appropriate 16-step grid at the standard resolution.

This is an additional pattern length, not an independent tracker timing system.

Check:

- Pattern looping.
- Pattern switching.
- Sample playback.
- Rolls and micro-timing.
- Save and reload.
- Tracker export.
- Bounce and stem export.

When shortening an existing pattern would discard programmed steps, use an appropriate confirmation and Undo mechanism.

Existing Drum Lab patterns must remain compatible.

## 10. Rolls, retriggering and sample duration

The owner has noticed unexpected behaviour in both Drum Lab and the existing tracker FX commands.

Increasing the roll count does not appear to retrigger the complete note as expected. The owner reports that the audible sample duration remains unchanged whether there are no rolls or six rolls.

Investigate this using actual rendered audio, not solely inspection of scheduling code.

Distinguish between:

- Sample-position retrigger.
- Full note retrigger, including envelope restart.
- Stutter and fragment-repeat effects.
- Drum Lab roll events.

Review sample-region start, voice allocation, envelope restart, note-on timing, note-off timing and final-hit playback.

For Drum Lab, genuine roll hits should restart the sample at the intended start point, with the final hit allowed to continue naturally according to the instrument's normal playback and envelope settings.

The rolls must not change the pattern's tempo or duration.

Use an isolated transient-heavy sample with a sufficiently long tail to compare:

- Ordinary single hit.
- Two hits.
- Three hits.
- Six hits.
- Relevant existing tracker retrigger commands.

Verify onset spacing, sample restart behaviour, envelope behaviour and the final audible tail.

Compare live playback, bounce and exported tracker representations.

Preserve deliberately different vintage tracker retrigger and stutter semantics where appropriate. Do not silently redefine established FX commands or change how older songs sound.

If a separate full-note retrigger mode is needed, implement it clearly and preserve existing behaviour.

## 11. Drum Lab — additional compact tracker export option

Retain all existing Drum Lab playback and tracker export modes.

Add a compact conventional tracker export mode:

**KICK + SNARE / PERCUSSION LANES**

The purpose is to avoid unnecessarily using a separate tracker channel for every Drum Lab lane.

Required behaviour:

- Kick and snare share the same conventional tracker lane.
- Their respective instrument numbers distinguish the samples.
- Other overlapping percussion notes are assigned additional tracker lanes as required.
- Non-overlapping additional percussion may share lanes where this is completely safe and musically faithful.
- The exported notes start at the selected destination tracker channel.
- Required sample instruments are created or safely reused.
- Existing project content is not silently replaced.
- Export remains a single undoable operation.
- The original Drum Lab instrument, kit and pattern remain unchanged.

Provide a clear way to identify kick, snare and percussion lane roles. Do not rely exclusively on guessing from sample filenames.

Example:

Track 2 — Kick and snare.
Track 3 — Hi-hats.
Track 4 — Additional overlapping percussion.

Retain the existing option to export separate lanes.

Also retain the ability to trigger Drum Lab as a single instrument on one tracker track.

Important limitation:

If simultaneous kick/snare events, overlapping sample tails or other playback constraints make faithful representation on a shared conventional tracker lane impossible, report that specific conflict before exporting.

Do not silently discard notes, truncate sounds or split the kick/snare pair against the owner's request.

Offer an appropriate existing alternative, such as live Drum Lab playback, bounce or separate-track export.

Preserve supported velocity, pitch, effects and timing information. Clearly identify any settings that conventional tracker notes cannot represent faithfully.

## 12. Drum Lab AU/VST effect scrolling

The owner cannot scroll through the complete AU/VST effect selection and can only access the portion currently visible on screen.

Investigate the actual Drum Lab effect selection and hosted parameter views.

Correct:

- Mouse-wheel scrolling.
- Trackpad scrolling.
- Scrollbar operation.
- Keyboard navigation.
- Access to all available plug-ins and parameters.

Check with a large plug-in collection and a restricted window height.

Retain existing search, selection and floating plug-in editor behaviour.

## 13. Animated logo

Owner test 18 failed because no animation was visible.

Investigate the actual displayed logo animation on macOS.

Check:

- Animation setting and its persistence.
- Timer activity.
- Visibility and redraw conditions.
- Frontmost application behaviour.
- Actual visual change over a complete animation cycle.

Respect macOS Reduce Motion and existing performance safeguards.

If animation is intentionally paused, the reason must be understandable.

Do not claim this is resolved based solely on a test of the animation policy without confirming visible animation.

This is cosmetic and must not unnecessarily delay delivery of functional studio corrections.

## 14. Scope and architectural restrictions

Preserve:

- Approved POLAR interface and visual standards.
- Unified modulation architecture.
- Existing instrument and mixer modulation ownership.
- Approved Drum Lab design.
- Existing project compatibility.
- All previously accepted functionality.

The entire independent track grid feature remains permanently cancelled.

Do not reintroduce independent per-track timing, independent track grids or their associated complexity.

Do not restore removed legacy application skins.

Do not introduce unrelated interface redesigns.

## 15. Development and build strategy

The owner is satisfied with the overall progress of PW.11 and wants development to continue.

Incorporate these corrections into the next planned PW.12 development and delivery package.

Do not trigger an additional standalone paid Mac build solely for these corrections.

Continue authorised roadmap work where it does not conflict with these changes.

Use focused, inexpensive verification during development.

Retain essential build, packaging and application-launch checks. Do not expand the verification process into another unnecessarily elaborate infrastructure project.

Previously passed owner tests remain accepted unless an actual regression is discovered.

Do not introduce repeated manual approval checkpoints for routine implementation work.

Use GitHub-hosted Apple Silicon runners for the next owner-authorised Mac delivery.

Do not require the owner to install development software on his MacBook.

## 16. Next delivery

Return:

- Version and source commit.
- Implementation summary.
- Correction register with status for every item above.
- Any genuine unresolved technical limitations.
- Updated roadmap status.
- Verified DMG when the next combined build is authorised.
- A short, focused owner acceptance checklist covering only new functionality, the two failed tests and the additional reported defects.

Continue development without reopening previously accepted features unnecessarily.