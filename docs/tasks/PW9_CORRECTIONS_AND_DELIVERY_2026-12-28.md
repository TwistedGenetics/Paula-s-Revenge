PAULA PW.9 — ENGINEERING CORRECTIONS AND CONSOLIDATED DELIVERY

Following ChatGPT’s independent engineering review of commit 238a949 on pw/pw9-beta4, proceed with the following corrections.

1. Retain completed development

Retain the existing PW.9 implementations, including:

* Non-destructive Back to Instrument navigation.
* Quarter and half block navigation shortcuts.
* Copying sample selections to new instruments.
* TG CHROMA integration.
* POLAR colour scheme customisation, import and export.
* Restoration of the original POLAR appearance.
* Fade-out FX commands.
* Reverb throw FX command.
* All previously approved mixer, modulation and navigation improvements.

POLAR remains the only application skin. Do not reinstate legacy skins or redesign approved interfaces.

Do not unnecessarily refactor working functionality.

2. Engineering correction E01 — Project compatibility and backup

ChatGPT identified a compatibility risk in Source/PluginEditor.cpp, in the startSaving implementation.

The decision to create a compatibility backup relies on the project format version increasing.

Existing PW.8 projects may already use version 43. Introducing the new required FADE or RTHR chunks can therefore introduce backward incompatibility without increasing that version.

Correct this so that:

* Compatibility is determined by the newly required capabilities, not solely by the numeric format version.
* An existing PW.8-compatible project receives a recoverable backup before being overwritten with an incompatible format.
* The backup is verified before the original is overwritten.
* Backup failure prevents the destructive overwrite.
* Compatibility warnings identify the correct affected versions.
* Subsequent ordinary saves do not create unnecessary duplicate compatibility backups.

Test an existing version 43 PW.8 project which subsequently uses the new fade and reverb throw features.

Preserve the established project loading behaviour.

3. Engineering correction E02 — Copy sample to new instrument

Review SampleEditor::copyToNewInstrument() and its interaction with fxid::ensure().

The current implementation copies effect slots, including their effect identities. Depending on instrument slot order, duplicate identity resolution could change the original effect’s identity.

Requirements:

* The original instrument remains completely unchanged.
* Copied effects receive independent identities.
* Existing source modulation, automation and macro assignments remain intact.
* Capture current hosted plug-in settings using the established safe mechanism if effect settings are copied.
* Do not accidentally share modulation assignments between instruments.
* Define clearly what instrument settings are copied.
* Retain the single-step undo operation.

Test copying into both an earlier and a later empty instrument slot, including instruments containing built-in and hosted effects.

Verify save, reopen, undo and independent adjustment of both instruments.

4. Engineering correction E03 — POLAR colour scheme readability

Retain the approved TG CHROMA and POLAR implementation.

Review Source/ui/PolarScheme.cpp, particularly settle().

Sequential contrast corrections can potentially correct text against one background while making it unreadable against another.

Requirements:

* Validate all relevant text and background combinations after adjustment.
* Preserve coherent colours across the application.
* Ensure selected, focused, disabled, recording and warning states remain distinguishable.
* Preserve user-imported palette information.
* Do not unnecessarily alter colours that already satisfy readability requirements.
* Test dark, light and deliberately mixed-background schemes.
* Restoring original POLAR must reproduce its approved appearance.

Do not redesign the theme editor or introduce another colour scheme architecture unless genuinely necessary.

5. Owner-reported bug — Serum AU preset loading

The owner has identified a significant performance difference on his MacBook Pro M2 Max.

Configuration	Observed behaviour
Serum AU in Ableton Live	Instant preset changes
Serum VST3 in Paula	Works perfectly
Serum AU in Paula	Slow preset changes

The VST3 implementation must remain unchanged unless evidence identifies a genuinely shared defect.

Investigate the AU hosting path, including:

* Excessive parameter enumeration during preset changes.
* Repeated plug-in state retrieval or serialisation.
* AU parameter notification storms.
* Modulation and automation parameter refreshes.
* GUI thread blocking.
* Audio processing locks.
* Unnecessary hosted-control reconstruction.
* Differences between AU and VST3 handling.

Identify the actual bottleneck before making architectural changes.

Where appropriate, coalesce redundant notifications and defer unnecessary GUI refreshes without losing the final parameter values.

Acceptance requirements:

* Serum AU preset changes should approach the responsiveness observed in Ableton.
* No audio dropouts or unnecessary interruption.
* Hosted parameter assignments remain intact.
* Floating plug-in windows continue operating correctly.
* VST3 responsiveness does not regress.
* Existing projects retain their plug-in states and automation.

If Serum is unavailable on the GitHub runner, be explicit about this limitation. Use targeted diagnostics and suitable test plug-ins where useful, but do not present simulated results as proof that Serum itself has been fixed.

Include a focused Serum AU studio test in the next owner checklist.

6. Reconcile outstanding owner feedback

Check the existing task documents and bug register against the previously submitted owner feedback.

Ensure none of the following are lost:

* BLOCK page Up/Down arrows previously reported as still failing.
* Master, channel and top-bar metering discrepancies.
* Collect All & Save clarification regarding embedded sample storage and .prvi files.
* Approved mixer strip alignment and consistent fader travel.
* Approved DRAW grid divisions, snap and independent concave/convex curve editing.
* Keyboard Shortcuts reference window.
* Double-clicking empty FX slots to load effects.
* Approved transport button positioning.
* Non-destructive instrument navigation.
* POLAR colour scheme customisation.

Where an item has already been implemented and verified, retain it without repeating the development.

Distinguish between implemented, verified and owner-accepted items.

7. Continue roadmap preparation in parallel

The remaining production workflow requirements are:

1. Independent per-track rhythmic grids.
2. Drum Lab.
3. Animated Twisted Tracker logo.

Continue design preparation for these features separately from the PW.9 delivery work.

For independent track grids, retain a single authoritative song clock and investigate per-track rhythmic subdivisions without destabilising the engine, existing projects, FX timing or exports.

For Drum Lab, retain the existing proof of concept for owner review. Do not invent a replacement design.

Do not commit unapproved roadmap features into the PW.9 delivery branch.

8. Build and testing strategy

We have spent too much time and money on failed builds.

The objective is a usable studio application, not an increasingly elaborate testing infrastructure.

* POLAR is the only supported application skin.
* Do not test or restore removed legacy skins.
* Run inexpensive targeted Linux tests first.
* Retain existing successful build infrastructure.
* Reuse compiler caches.
* Do not introduce another testing framework.
* Investigate intermittent failures rather than concealing them through repeated attempts.
* Preserve the working native window implementation.
* Do not require development software installation on the owner’s MacBook.

Once the corrections and targeted Linux validation are complete, proceed with one consolidated PW.9 Mac preflight and, if successful, one delivery build through the established authorised process.

Do not trigger separate Mac builds for individual corrections.

If a mandatory gate fails, preserve the evidence and report the precise failure. Do not launch uncontrolled paid retries.

9. Owner studio testing

Provide a short, focused acceptance checklist covering:

1. Serum AU preset loading compared with VST3.
2. Back to Instrument navigation without data loss.
3. Copying a sample selection to a new instrument.
4. Quarter and half block keyboard navigation.
5. Custom POLAR colour scheme import and restoration.
6. Fade-out and reverb throw commands.
7. Any previously failed owner tests corrected in this build.
8. Saving and reopening an existing project.

Do not ask the owner to repeat dozens of previously accepted tests unless a specific regression risk justifies it.

10. Delivery

Return:

* Current version and source commit.
* Engineering correction results.
* Actual Serum AU investigation findings.
* Native Mac validation results.
* Verified downloadable DMG.
* SHA-256 checksum.
* Focused studio acceptance checklist.
* Updated roadmap and open issue register.
* Any genuine remaining limitations.

Do not merge to main or publish a production release without owner approval.

The priority is to finish PW.9, deliver a stable build and maintain progress towards completing Paula without further unnecessary delays.

Proceed.