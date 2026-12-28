PAULA PW.10 — INDEPENDENT ENGINEERING REVIEW AND CONTINUATION

The owner has reviewed ChatGPT’s independent engineering assessment of commit dd0826d and authorises continued PW.10 development within the following scope.

1. Retain completed work

Retain:

* The optional animated logo, disabled by default.
* NEW-100 delay, chorus and synthesizer memory boundary corrections.
* All approved POLAR interface designs.
* The unified modulation system.
* The existing successful PW.9 build and DMG delivery process.

Do not reopen completed work unnecessarily.

2. Independent track grids — Option B

ChatGPT approves the single-song-clock architecture with independent track subdivisions.

Continue development on the existing grid study branch.

Address the following engineering findings:

* Delayed EDx notes must correctly trigger layered instruments.
* Negative micro-timing must not overwrite pending delayed notes.
* Validate the number of stored grid cells against the associated block length and grid ratio.
* Check that active independent grids do not unintentionally alter probability-based playback on neighbouring ordinary tracks.
* Preserve existing behaviour for projects that do not use independent grids.

Complete the integration preparation, including:

* Pattern editing.
* Undo and redo.
* Copy and paste.
* Block cloning.
* Save and reopen.
* Grid conversion options.
* MOD export compatibility.
* Protection against incompatible song-level commands.
* Compatibility with existing modulation, automation and instrument layering.

Preserve the original tracker and arranger appearance.

Provide the owner with the existing interactive POLAR prototype showing the current row height, 25% taller and 50% taller alternatives, including optional enlargement of the selected row.

Do not assume the owner has approved the final grid interface. Obtain visual approval before production integration.

3. Exact modulation timing

Do not implement whole-engine 32-sample processing.

ChatGPT’s recommendation is:

* Investigate destination-level processing on a consistent absolute sample timeline.
* Preserve the existing full-buffer processing of hosted AU/VST plug-ins.
* Keep exact modulation optional per project.
* Preserve backwards compatibility.
* Investigate consistency between realtime playback and offline rendering.
* Establish whether improvements are possible without significant additional CPU consumption.

Keep this work in the existing research branch until the approach is proven.

Do not introduce another modulation system or redesign the approved modulation interface.

4. Outstanding owner-reported issues

Investigate and correct confirmed outstanding issues:

A. Serum AU preset loading

Serum’s AU version changes presets noticeably more slowly in Paula than in Ableton.

The VST version works perfectly.

Investigate the AU-specific hosting behaviour, including unnecessary parameter refreshes, state synchronisation, editor updates and plug-in callbacks.

Do not make speculative changes to the working VST implementation.

B. Mixer and master metering

Investigate the discrepancy between individual channel meters, the master meter and the toolbar master-output meter.

Preserve the agreed signal path:

Instrument → Mixer channel → Groups/sends where applicable → Master → Monitor volume → Audio device.

Confirm metering tap points, gain scaling and peak-hold behaviour.

MONITOR must remain independent of master metering and audio exports.

C. BLOCK page keyboard navigation

The owner previously reported that Up/Down arrows remain non-functional in the BLOCK page.

Correct the actual keyboard-focus behaviour rather than merely testing the underlying command.

D. Instrument navigation and data protection

BACK TO SAMPLE must never silently remove a loaded built-in synthesizer or AU/VST instrument.

Navigation should return to the appropriate instrument editor.

Replacing an instrument must remain an explicit operation, with the existing Keep Settings, Clear Settings and Cancel choices.

E. Colour schemes

Preserve custom POLAR colour scheme functionality.

Ensure imported schemes are correctly applied throughout the approved interface.

POLAR remains the sole active interface architecture. Do not restore retired skins or create separate layout implementations for colour schemes.

5. Twisted Drum Lab

Prepare the existing interactive prototype for owner review.

No substantive Drum Lab implementation until the owner approves the design and workflow.

Existing Paula sampling, sequencing and instrument functionality must remain unaffected.

6. Development and testing policy

The owner wants development to proceed efficiently.

Repeated build failures and unnecessary testing have previously consumed considerable time and money.

Therefore:

* Retain the successful PW.9 delivery pipeline.
* Do not introduce new build infrastructure.
* Do not reinstate retired skin testing.
* Do not repeat extensive checks of unchanged functionality.
* Use inexpensive, focused Linux tests during development.
* Test genuine regressions directly.
* Do not treat performance telemetry or cosmetic snapshot variations as automatic delivery blockers.
* Do not ignore genuine compilation failures, crashes, data loss or broken functionality.
* Avoid additional approval checkpoints for routine implementation decisions.

The objective is a reliable, usable application, not an increasingly elaborate verification system.

7. Scope and delivery

Continue the independent development tasks in parallel where practical.

Do not trigger a paid Mac build yet.

Prepare one consolidated PW.10 studio candidate after the relevant design approvals and implementation work are complete.

Use the existing successful delivery process for that candidate.

Do not merge to main or publish a production release.

8. Completion report

Return:

* Completed changes and commit references.
* Independent grid integration readiness.
* Interactive grid and Drum Lab design references.
* Findings from the Serum AU investigation.
* Status of outstanding owner-reported defects.
* Focused test results.
* Updated production workflow roadmap.
* Remaining genuine owner decisions.

Keep the report concise.

Proceed now.