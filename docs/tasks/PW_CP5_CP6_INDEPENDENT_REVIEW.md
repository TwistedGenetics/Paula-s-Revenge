PAULA’S REVENGE — CHECKPOINTS 5 AND 6 INDEPENDENT REVIEW

1. Owner approval

Checkpoints 5 and 6, including the subsequent item 51 implementation, are provisionally accepted as development progress.

Continue the complete Production Workflow Programme without unnecessary interruptions.

The following owner decisions are confirmed:

Item 30 — Persistent sample source paths: APPROVED

Remember each instrument’s original sample source location when saving and reopening a project.

Requirements:

* Open the sample browser at the current instrument’s original sample folder.
* Persist the source path across application restarts.
* Support project-relative paths where appropriate.
* Provide sensible fallbacks for moved files, disconnected drives, embedded samples and missing folders.
* Preserve existing embedded audio.
* Do not make existing songs dependent on external sample files.
* Use a gated song-format extension where required.
* Preserve compatibility with existing projects.
* Test save, reopen, relocation, undo and missing-file scenarios.
* Ensure compatibility with the future COLLECT ALL & SAVE and cloud project storage features.

Item 11 — Shared track names: APPROVED

* Single-click the mixer track name to select its track.
* Double-click to rename it.
* Names remain synchronised throughout the sequencer, mixer and arranger.
* Retain the EQ button as access to the channel.
* Renaming is undoable.
* Future track reordering must preserve stable track identities and names.

Items 22 and 54 — Instrument activity: APPROVED

Approve the existing POLAR proof of concept.

Retain the five distinct states:

* Selected instrument.
* Used anywhere in the song.
* Used in the current block.
* Triggered instrument.
* Currently sounding instrument.

Keep the track and bank indicators.

Sounding status must reflect actual rendered audio and audible playback timing, not simply note-on events.

Test muted tracks, zero-volume notes, sustained instruments, release tails, plugin instruments and future mixer subgroup routing.

Measure the additional audio-thread CPU overhead during the next authorised native build.

Item 43 — Reused-block indicators: APPROVED

Approve the existing POLAR proof of concept.

Retain:

* Chain-link symbol.
* Occurrence count, e.g. x3.
* Sequence and arranger indicators.
* SHOW ALL OCCURRENCES.
* GO TO ITS NEXT OCCURRENCE.
* Existing arrangement colours.
* Correct behaviour following cloning, deletion, reordering and undo.

Proceed with final development integration of these approved designs.

2. Independent engineering review

Provisionally accept the following implementations for continued development:

* Adaptive FX controls and expandable modulation workspace.
* Visual delay compensation.
* Live instrument audition improvements.
* CLEAR BLOCK.
* HOME and FOLLOW navigation.
* Current/total playback clock.
* Plugin favourite scrolling correction.
* Shared track names.
* FX slot context menus.
* Plugin removal.
* EQ hover readout.
* Recording track outline.
* Song NOTES access.
* Scrolling track names in 16-channel view.

Accept the CP5 regression-test updates moving FOLLOW from the bottom row into the transport row. The updated tests correctly reflect the approved layout rather than removing coverage.

Native testing and final owner acceptance remain outstanding.

3. Current validation baseline

Latest reported Linux results:

* GUI: 1,786/1,786 passed.
* Engine: 41/41 passed.
* Heritage reference renders: 152/152 preserved.
* Targeted activity memory and thread safety checks passed.
* Planted failure controls correctly detected.

Correct stale checkpoint and test-count references in STATUS.md.

Update ROADMAP.md, GOVERNANCE.md, the production workflow register and interface alignment register.

Preserve all previous test evidence, including failed runs and subsequent corrections.

4. Next major development priorities

Give priority to delivering the outstanding functionality.

A. Mixer routing and expanded inserts

Continue the reviewed routing architecture.

Implement:

* Eight mixer subgroups.
* Eight inserts per mixer channel, including master.
* Four instrument inserts.
* Dedicated GROUPS page.
* One primary destination per channel.
* Selectable pre/post-fader sends.
* Circular routing prevention.
* PDC throughout tracks, groups, returns and master.
* Consistent track and mixer metering.
* Stable FX identifiers.
* Existing automation and modulation compatibility.

Preserve the routing graph’s audio-thread lifetime guarantees.

Validate nested routing, mute, solo, send levels, automation, undo, latency changes, legacy project loading and save/reopen.

Submit significant audio architecture and song-format changes for independent review before production integration.

B. STUDIO, PERFORMANCE and DIAGNOSTIC modes — D16

STUDIO:

* Full plugin delay compensation.
* Correct audible-position visual synchronisation.

PERFORMANCE:

* Minimum practical live playing latency.
* Existing sequenced tracks remain aligned.
* Selectable high-latency plugin bypass with user consent.
* Restore previous plugin states when leaving the mode.
* Effective live playing latency displayed.
* Suitable buffer recommendations.

DIAGNOSTIC:

* Scheduling and audible playback positions.
* Individual plugin and routing latency.
* Track, instrument, group, return and master latency.
* Device latency and visual calibration.
* Buffer size, processing time and missed audio deadlines.

Native CoreAudio and ASIO latency verification remains mandatory. Check for double counting of audio-device buffers.

Do not silently bypass effects or change the sound.

C. Modulation — D8

* Implement ordered modulator-to-modulator routing.
* Reject dependency cycles.
* Support compatible rate, depth, envelope and other parameters.
* Retain 32 modulators.
* Allow compatible modulation parameters to be automated.
* Verify consistency across audio buffer sizes.
* Preserve existing modulation behaviour.

D. Track reordering — approved Option A

Implement drag-and-drop display ordering with stable track identities.

Synchronise order across:

* Sequencer.
* Mixer.
* Arranger.
* Track selection.
* Automation.
* Modulation.
* Routing.
* Track names.

Reordering must preserve playback, be undoable and persist when the project is reopened.

E. Bounce and resampling — D4

Implement the approved bounce modes.

Creating a bounced instrument must not automatically:

* Replace sequencer notes.
* Mute the original track.
* Delete the original instrument.
* Change existing routing.

Any destructive replacement must be an explicit, separately selected and undoable operation.

5. Remaining production workflow requirements

Continue all outstanding PW01–PW12 work packages, including:

* User-configurable storage locations.
* COLLECT ALL & SAVE.
* Project bundles.
* Song section switching, immediate or quantised.
* Keyboard shortcut inventory.
* Comprehensive keyboard focus corrections.
* Instrument-column selection and batch editing.
* Non-destructive note muting.
* Triplets and track-specific grids.
* Per-instrument MONO/POLY operation.
* Final instrument output gain stage.
* Note-triggered FX envelopes.
* Twisted Drum Lab.
* Instrument SOLO.
* EQ A/B comparison and named presets.
* Multiple-position cloning.
* Illustrated bugs and requests reporting.
* Cloud project folders and editable notes.
* Fill operations.
* Replacement of instruments while retaining compatible settings.
* All other unfinished registered requirements.

Retain all 56 non-blank original PDF requirements and all owner decisions D1–D16.

Do not treat a prototype, partial implementation or automated test pass as final owner acceptance.

6. Deferred appearance programme

POLAR remains the ONLY active interface development target.

Do not begin work on:

* DARK III SILVER.
* DARK III GRAPHITE.
* Heritage presentation variants.
* Application colour customisation.
* Legacy skin retirement.

The approved appearance programme takes place after Beta 3.1, Beta 4, Beta 5 and Beta 6, before the release candidate.

The approved conceptual references remain in:

docs/design/deferred-appearance/

Keep existing skins functional and log POLAR-specific changes in the interface alignment register.

7. Engineering safeguards

* Preserve all 152 Heritage reference renders.
* Protect all approved audio algorithms and existing project behaviour.
* Preserve CHOPPAGE.
* Retain native plugin hosting and editor rules.
* Document the limitations of shared synth and plugin output routing during live audition.
* No unapproved DSP changes.
* No unrelated production changes.
* No redundant investigations.
* No weakened regression tests.
* No paid GitHub Actions builds.
* No merge to main.
* No unnecessary pauses for routine engineering decisions.

Continue development continuously within the approved scope.

If a significant architecture decision requires review, record it and continue independent approved work rather than stopping the entire programme.

Prepare the next consolidated checkpoint with implementation progress, test evidence, relevant screenshots, outstanding risks and updated requirement-by-requirement status.