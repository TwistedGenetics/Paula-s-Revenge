# PAULA — PW.15 OWNER CORRECTIONS AND RELEASE-CANDIDATE CONTINUATION

Continue from the latest PW.14 source, including corrections committed after the studio DMG.

The owner has tested:

- Version: 1.01.0-beta.3.1-pw.14
- Build commit: cd074f5
- MacBook Pro M2 Max
- POLAR

## 1. Record the studio acceptance results

PW.14 results:

- 1 PASS
- 0 explicitly recorded FAIL
- 8 UNTESTED

Test 09 — 8CH GRIT muted group leakage: **OWNER ACCEPTED.**

Retain the corrected behaviour for new songs and the existing compatibility behaviour for older songs.

Tests 01–08 remain outstanding. Test 08 additionally contains an adverse audio observation which requires investigation and correction.

Do not mark these tests as passed or reopen previously accepted features unnecessarily.

## 2. Priority audio correction — sampled bass POLY and MONO behaviour

The owner confirms the affected instrument is a sampled bass.

Observed behaviour:

- Playing the bass using the computer keyboard produced clicks.
- Setting the instrument to POLY with a short amplitude envelope release eliminated the clicks during keyboard audition.
- Playing the same notes from the sequencer causes the clicks to return.

ChatGPT's independent source inspection identified a likely explanation in Source/engine/Player.cpp:

- jamNoteOn uses separate sample audition voices.
- jamNoteOff calls releaseVoice, allowing the amplitude envelope to release.
- triggerNoteInner replaces the active sequencer voice and restarts note shaping.
- Existing startTail behaviour is not equivalent to allowing the instrument's configured release envelope to finish.
- monoTakeOver excludes the voice being replaced, so its behaviour alone does not resolve same-track retriggering.

Investigate and reproduce this using a looping sampled bass.

### Required behaviour

**POLY:**

- A new note on the same tracker track must start at its correct time.
- The outgoing note should enter its configured amplitude envelope release where applicable.
- The new note and the outgoing release tail should overlap naturally.
- Keyboard audition and conventional sequencer notes should follow equivalent envelope behaviour.
- The previous note must not continue indefinitely.

**MONO:**

- A new note takes over from the previous note.
- The transition must be smooth and avoid unnecessary clicks.
- Do not permit uncontrolled overlapping bass notes.

**OFF:**

- Respect the configured amplitude release.

**Intentional CUT commands:**

- Preserve their tracker-specific behaviour.

Investigate built-in and hosted instruments for equivalent inconsistencies, but do not rewrite correctly functioning synth or plug-in voice handling.

Preserve deliberate tracker commands, retriggers, sample offsets, slices, portamento, tables, groove and micro-timing.

Preserve older projects' intended sound. If the corrected behaviour requires a narrowly scoped compatibility distinction for older songs, document the approach rather than silently changing their playback.

Reuse the existing bounded voice and tail infrastructure wherever practical. Do not introduce a second playback engine or another modulation system.

### Verification

Compare keyboard and tracker playback using the same sampled bass, envelope and equivalent note durations.

Include:

- Repeated notes.
- Different pitches.
- Looped bass samples.
- Short release settings.
- POLY and MONO.
- Explicit note-off and note-cut commands.
- Live playback and WAV export.
- CLEAN and relevant heritage playback modes.

Confirm that note attacks are preserved, timing does not shift, tails end correctly and the audio thread does not allocate memory or accumulate voices.

The actual source of the audible click must be established before declaring this fixed.

## 3. PB-008 anti-click decision

Keep the existing OFF / 1 MS / 2 MS song options.

The owner has not selected a preferred time and has not approved enabling anti-click by default.

Therefore:

- Keep anti-click OFF by default.
- Retain its existing CLEAN-only scope.
- Do not extend it to heritage playback models as part of this correction.
- Do not use the anti-click option to conceal incorrect sample envelope or voice handling.

The owner will reconsider the listening approval once the sampled bass correction is available.

## 4. Priority audio correction — latency retained after changing projects

The owner discovered an important additional symptom which may explain earlier Drum Lab latency reports.

Reproduction:

1. Open and play a busy existing project.
2. Open or create another project without quitting Paula.
3. Load and play a single sample.
4. Audio is noticeably delayed despite the simplicity of the new project.
5. Quit Paula completely and reopen it.
6. The delay disappears.

A completely new project opened after a fresh application launch works correctly.

Investigate the entire project-switch lifecycle, including:

- Plug-in delay compensation.
- Reported plug-in latency.
- Mixer routing and compensation caches.
- Delay-line buffers.
- Old project playback and scheduled events.
- Drum Lab audition routing.
- Hosted plug-in teardown and asynchronous latency notifications.

These are investigation candidates, not a confirmed root cause.

Ensure the new project inherits no stale compensation or playback delay from the previous project.

Do not disable legitimate PDC or clear required compensation simply to make the symptom disappear.

Reproduce with a high-latency plug-in project followed by an empty project containing one sample. Compare sample onset against a fresh application launch.

Repeat through NEW, LOAD and successive project switches.

Include the existing NEW-109 correction, but establish whether it is related to this new report rather than assuming it fixes the problem.

## 5. Correct the animated Twisted Tracker logo

The owner supplied screenshots showing that the animated logo now displays a large rectangular gradient across its header area, obscuring the branding.

The owner wants the animation across both:

- The Twisted Tracker symbol.
- The TWISTED TRACKER lettering.

The gradient must be clipped to the actual symbol and text shapes.

There must be no visible rectangular gradient background.

Preserve the normal POLAR header background and ensure the animation works with imported custom colour schemes.

With animation disabled, the normal static logo must appear correctly.

This is a correction of the existing feature, not a new logo design.

## 6. Simplify project save warnings

The owner repeatedly receives a warning suggesting that a file was changed on another computer, despite working on one computer.

The supplied screenshot shows the CHOPPAGE save interface.

The owner requests a conventional save workflow.

When a destination filename already exists, use:

**A file with this name already exists.**

- OVERWRITE
- RENAME / SAVE AS
- CANCEL

Normal saving to the currently opened project should not repeatedly trigger this warning.

Investigate whether timestamps, cloud synchronisation or the application's own saves are producing false conflict detection.

Retain atomic saving and genuine data-loss protection internally.

Do not ask the owner to choose between machine-named conflict copies for ordinary filename collisions.

Apply the correction to the applicable Paula/embedded CHOPPAGE save workflow. Do not independently modify or release another product.

## 7. Approved recent-project LOAD screen

Implement the owner-approved LOAD browser design.

Clicking LOAD on the main toolbar should open a POLAR window containing:

- The ten most recently opened or saved projects.
- Most recently used project first.
- NEW PROJECT.
- BROWSE FILES.
- CANCEL / CLOSE.

Double-clicking a recent project opens it.

Keep the existing file browser accessible through BROWSE FILES.

Show missing recent projects clearly instead of attempting to load them silently.

Persist the recent-project list between application launches.

All ways of opening or creating a project must retain the existing unsaved-changes protection.

Follow the previously approved visual design. Do not invent a new interface.

## 8. Move PHRASES to the main playback workspace

PHRASES is currently located inside the instrument's Pitch and Time panel.

The owner considers this the wrong location.

Move PHRASES to the main HOME/sequencer bottom toolbar, alongside TABLE.

Remove the misplaced PHRASES button from Pitch and Time.

Opening the phrase editor should preserve the currently selected instrument context.

Do not redesign the phrase editor or alter phrase commands, storage or playback.

## 9. Navigation toolbar adjustment

Move PARAMS, EDIT and INSTR FX immediately beside HOME, so the main instrument pages are accessible without moving across the entire navigation bar.

Use this grouping:

HOME | PARAMS | EDIT | INSTR FX | Instrument selector | MIXER | GROUPS | MODULATION | MIXER FX

Retain the approved POLAR styling, existing button sizing and clear selected-page indication.

The instrument selector must stay in the same consistent location across pages.

Do not introduce overlapping controls, extra navigation rows or unnecessary redesigns.

## 10. Roadmap continuation

Continue towards the release candidate using the existing roadmap.

Do not restart completed development or initiate another large feature programme.

The current roadmap identifies 171 of 173 wanted features as implemented. Distinguish between implementation, automated verification, native verification and owner acceptance.

Continue the outstanding low-cost release preparation that does not depend on owner decisions, including documentation reconciliation and project-format compatibility work.

Keep the following restrictions:

- POLAR remains the only application skin.
- Retired instrument appearance references remain archived.
- Do not remove retired skin source until the existing archive and outstanding acceptance requirements are satisfied.
- Independent per-track grids remain permanently withdrawn.
- Exact modulation timing research remains separate.
- OctaMED playback research and the shared MUTATOR core remain separate until their existing requirements are satisfied.
- No unrelated architectural refactoring.

## 11. Build and delivery instructions

Combine these corrections into one PW.15 continuation package.

Do not trigger individual macOS builds for each correction.

Continue autonomously through implementation and focused Linux verification without asking for routine approval.

Use existing tests and infrastructure. Add only focused regression coverage needed to establish these corrections.

Do not introduce another elaborate preflight system or an unnecessarily expanded testing programme.

The previous PW.14 studio build authorisation has been used. Prepare the next consolidated candidate for independent review before requesting one further paid Apple Silicon studio build.

Retain the successful short studio delivery route.

Full native and universal release validation can be handled separately when the application reaches the release-candidate stage and the owner authorises it.

No merge to main or public release.

## 12. Next owner acceptance checklist

Prepare one concise, editable walkthrough covering only new, corrected or outstanding items.

Include:

1. Sampled bass release behaviour during sequencer playback.
2. POLY/MONO consistency.
3. Project-switch latency.
4. Animated logo.
5. Existing filename save warning.
6. Recent projects LOAD screen.
7. PHRASES location.
8. Navigation toolbar.
9. Remaining PW.14 CHOPPAGE export, bounce and missing-sample checks.
10. Export versus playback.
11. Drum Lab latency where still relevant.
12. Anti-click listening preference after the sampled bass correction.

Carry forward outstanding PW.13 checks without duplicating overlapping tests.

Preserve all previous owner passes unless directly affected by these changes.

Report the four outstanding PW.8 acceptance items separately; they are not a reason to delay this correction package.

## 13. Return for independent review

Provide:

- Source branch and commit.
- PW15_REPORT.md.
- Updated roadmap and issue register.
- Root causes established for the two audio issues.
- Focused regression results.
- Before/after interface screenshots.
- Any unresolved limitations.
- Updated owner checklist.
- Recommendation for the next consolidated studio build.

The priority is a reliable, enjoyable music-production application, not another prolonged cycle of development infrastructure changes.