# Twisted Tracker — Checkpoint 7 Engineering Review and Next Development Programme

## 1. Development continuity

Continue from `b3.1/checkpoint-7`.

Latest owner-testing build:

- Version: 1.01.0-beta.3.1-test.2
- Source: b341dba0946f1476425f731d90c24d5ef1fa4767
- GitHub Actions run: 48530277931

Read the existing STATUS.md, standing engineering rules and outstanding instructions.

All previous owner decisions, approved specifications, engineering restrictions and unresolved findings remain in force.

Do not treat this instruction as replacing outstanding work from previous checkpoints.

## 2. Independent review of Test Build 2

The independent reviewer acknowledges the reported results:

- macOS GUI validation: 777/777.
- Windows GUI validation: 778/778.
- Native engine suites: 10/10 on both platforms.
- Heritage reference renders: 152/152 unchanged.
- Successful macOS and Windows packaging.
- Native execution of the experimental DSP measurement tools.

PG-016 through PG-019 have been implemented and are awaiting owner acceptance.

Automated validation does not constitute final acceptance of owner-reported issues.

Keep Test Builds 1 and 2 available.

## 3. Outstanding AUDIO dropdown correction — approved for implementation

The owner has identified that the following controls remain on the main bottom toolbar:

- STEPPED
- 8-BIT
- 8CH GRIT
- LED

These must be moved into the existing AUDIO dropdown.

### Menu organisation

Separate the AUDIO dropdown into logical groups.

Playback models:

- A500
- A1200
- A4000
- S950
- S1000
- CLEAN

Playback options:

- STEPPED
- 8-BIT
- 8CH GRIT
- LED

Retain all other existing audio models and options, where applicable.

The playback models remain mutually exclusive where they currently operate that way.

Playback options must retain their existing independent toggle behaviour and model-specific restrictions.

Display the current enabled or disabled state with appropriate checkmarks.

### Implementation requirements

- Remove the four corresponding permanent toolbar buttons.
- Do not remove their functionality.
- Preserve existing project settings.
- Preserve automation and playback behaviour.
- Preserve all existing DSP implementations.
- Retain model-specific option availability.
- Ensure menu selections update correctly when projects are loaded.
- Ensure the menu reflects the actual current audio state.
- Preserve RADIO as a permanently visible toolbar button.
- Keep GROOVE and LIVE in MORE.
- Do not add another toolbar row.
- Preserve rectangular POLAR styling.
- Apply this design to the modernised skins.

Allow for the future inclusion of OctaMED Standard and OctaMED HQ.

This is a GUI-only correction. Do not modify DSP behaviour while relocating these controls.

Register the correction under a new feedback ID.

Provide before-and-after screenshots and functional tests.

## 4. POLAR and MUTATOR GUI validation

Continue evaluating Test Build 2's four implemented corrections.

### RADIO

Verify:

- Permanent toolbar visibility.
- Operation at minimum window size.
- Correct active-state indication.
- Opening and closing the radio page.
- No layout overlap.

### Arranger scrolling

Retain the new controlled scrolling system pending owner feedback.

Verify:

- Horizontal and vertical navigation.
- Conventional mouse wheels.
- Magic Mouse.
- Trackpads.
- Windows precision touchpads.
- Long arrangements.
- Drag-and-drop edge scrolling.
- Different window sizes.
- Full-screen operation.

Review whether gesture axis locking interferes with legitimate diagonal movement.

Do not unnecessarily change the newly implemented scrolling behaviour before owner testing.

### Track headers

Verify:

- PAN removed from POLAR and MUTATOR sequencer headers.
- Track names displayed in normal eight-track view.
- Double-click renaming.
- Correct names in all track banks.
- Long-name truncation.
- Mute and solo.
- Automation indicators.
- Activity indicators.
- Meters.
- BIG VIEW.
- Existing project panning and mixer operation.

Retain the current retro skin headers until the owner explicitly approves changing them.

### Layout safeguards

The recovered toolbar space must not result in unnecessary additional controls.

Preserve sequencer visibility, pattern height and the approved POLAR proportions.

## 5. Skin modernisation programme

Continue preparing the wider skin modernisation work.

The existing approved design direction remains:

- POLAR revision 2 as the modern clean interface.
- MUTATOR as a distinctive modern alternative.
- Original retro skins retaining their individual visual identities.
- Heritage variants preserving the classic tracker experience.
- CHOPPAGE unchanged.

Prepare an inventory of the remaining skin work, shared components and outstanding approvals.

Identify opportunities to reuse common layout components without forcing every skin into the same appearance.

Prepare MUTATOR modernisation design specifications and visual references for review.

Do not begin an unrestricted redesign of all skins.

Final POLAR acceptance remains dependent on native owner testing.

## 6. DSP-Lab Round 14 handover

Review:

`DSP-Lab/docs/product/TWISTED_TRACKER_HANDOVER_R14.md`

Also review subsequent DSP-Lab findings if available.

Reconcile the laboratory candidates with Twisted Tracker's existing Checkpoint 6 experimental implementations.

Do not blindly apply patches against older source versions.

In particular, preserve existing product-side experimental work involving:

- skipUnsounded.
- stopAtOnset.
- Active-tail processing.
- Natural termination protection.
- Browser audition release.
- NEW-026 diagnostics.

Produce an incremental integration plan identifying differences, overlapping implementations and any conflicts.

The product and laboratory specifications must remain aligned.

DSP-Lab remains read-only from the Twisted Tracker development session.

## 7. PB-008 — Sample anti-click development

Retain the experimental fixed raised-cosine candidates:

- 0.5 ms comparison.
- 2 ms primary.
- 3 ms alternative.

The incoming sample's attack, timing, pitch and amplitude must remain unchanged.

Do not introduce automatic limiting or gain reduction to conceal overlapping peaks.

Continue validation of skipUnsounded.

A note that has rendered no audio must not generate an outgoing release tail.

Validate:

- Simultaneous MIDI notes.
- Dense chords.
- Rapid note replacement.
- Keyboard audition.
- Deterministic rendering.
- Voice-stealing behaviour.
- Sequencer retriggers.
- Live and offline rendering.
- Different playback models.
- Different sample rates and audio buffer sizes.

No final release duration is approved.

## 8. Active-tail saturation and processing performance

Review DSP-Lab's improved 32-slot quick takeover candidate.

The previous 24-slot implementation can saturate during certain long creative fades and dense simultaneous events.

The 32-slot candidate is provisionally supported for further experimental integration.

Requirements:

- Preserve busy-mask optimisation.
- Preserve deterministic rendering order.
- Correct undefined bit-shift behaviour.
- Preserve skipUnsounded.
- No additional audio-thread allocation.
- No additional audio-thread blocking locks.
- Bounded voice processing.
- Safe saturation fallback.
- Diagnostic saturation counters.

Compare the 24-slot and 32-slot implementations.

Investigate the reported high processing utilisation at 192 kHz.

Analyse the native measurement evidence already generated by Test Build 2 before requesting another build.

Coordinate with DSP-Lab on measurements covering:

- 44.1 kHz.
- 48 kHz.
- 96 kHz.
- 192 kHz.
- Small and normal audio buffers.
- Maximum track count.
- Dense MIDI events.
- Long creative fades.
- Worst-case callback processing.
- Audio deadline misses.
- Saturation events.

Do not increase voice-pool capacity indefinitely.

The remaining possibility of abrupt tail termination must be documented accurately.

## 9. Pre-roll release investigation

Complete the previously outstanding pre-roll work package.

This remains a separate experimental investigation.

Compare a release ending at the scheduled note onset against the existing outgoing release beginning at the onset.

Evaluate:

- Breakbeat flams.
- Bass continuity.
- Overlap peaks.
- Outgoing sample shortening.
- Retrigger commands.
- Delayed notes.
- Pattern boundaries.
- Song loops.
- Tempo changes.
- Live editing.
- Pattern edits during playback.
- Live and offline rendering consistency.

No additional latency is permitted.

Incoming note timing must remain unchanged.

Pre-roll must not replace live keyboard or MIDI anti-click protection.

Review whether the remaining breakbeat issues justify the complexity of pre-roll before recommending implementation.

## 10. Breakbeat slicing accuracy

DSP-Lab Round 14 identified that some automatically generated slice points fall inside a transient rather than at its beginning.

Investigate a possible slicer improvement independently of PB-008.

Compare:

- Existing slice detection.
- Backtracking from a detected transient to its onset.
- Different breakbeat material.
- Ghost notes.
- Closely spaced drum hits.
- Quiet transients.
- High-energy transients.

Assess whether the resulting slices are musically more useful for Jungle and Drum & Bass production.

Do not automatically modify existing saved slice positions.

Do not compromise manual slicing or CHOPPAGE.

Any proposed algorithm must remain experimental pending listening and owner approval.

## 11. Natural sample termination protection

Continue evaluating the experimental in-engine termination guard.

Reconcile the existing product implementation with DSP-Lab's latest candidate.

Retain:

- Output-time operation.
- Non-destructive processing.
- Gain after quantisation.
- Common stereo gain.
- Protection disabled on valid continuous loops.
- Region-end protection disabled by default.
- Heritage protection disabled by default.

Compare the quarter-length cap with DSP-Lab's proposed exclusion of notes shorter than four guard durations.

Retain 1 ms and 2 ms candidates.

Investigate:

- Extremely short percussion.
- High playback pitches.
- Pitch slides.
- Vibrato.
- Arpeggios.
- Reverse playback.
- START and END offsets.
- Band-limited step settling.
- A500 low-pitch behaviour.
- Stereo samples with different ending characteristics.
- Gapped slice boundaries.

Do not promote provisional measurement thresholds to binding acceptance criteria.

Preserve clean sample endings and intentional vintage playback characteristics.

## 12. CLEAN reverse interpolation

Register the previously identified missing interpolation in CLEAN reverse playback as a separate engineering investigation.

Establish:

- Existing forward playback behaviour.
- Existing reverse playback behaviour.
- Whether the difference is intentional or an implementation omission.
- Audible consequences.
- Performance implications.
- Project compatibility implications.
- Appropriate regression coverage.

Do not silently correct reverse playback.

No production behaviour change until independently reviewed and approved.

## 13. Sample browser audition protection

Retain the experimental 3 ms and 5 ms raised-cosine releases.

The 3 ms implementation currently handles rapid navigation better with existing release-slot storage.

Evaluate DSP-Lab's proposed improved takeover design.

Investigate:

- Rapid sample switching.
- Stop and pause.
- Restarting.
- Seeking.
- Keyboard audition.
- MIDI audition.
- Simultaneous preview events.
- Release-slot saturation.
- Buffer lifetime management.
- Deferred buffer reclamation.
- Read-after-free prevention.

No allocation or destruction on the audio thread.

New auditions must begin immediately at their existing level.

Compare native results from Test Build 2 before requesting further native computation.

No production activation.

## 14. STOP button anti-click protection

Register the hard-cut behaviour identified by DSP-Lab.

Investigate a short outgoing release when pressing STOP.

Requirements:

- Transport stops immediately.
- No additional sequencer notes are triggered.
- Existing effects-tail behaviour is preserved.
- No unexpected continued playback.
- No additional latency.
- No modification to intentional heritage behaviour.

Evaluate:

- STOP during sustained bass.
- STOP during breakbeats.
- STOP during long creative fades.
- Repeated STOP.
- Rapid STOP/PLAY.
- Song replacement.
- Existing audition playback.

Keep this separate from production behaviour until reviewed.

## 15. PF-007 — Creative fade commands

Continue finalising the engineering specification.

Retain the proposed EFx millisecond mapping:

1, 2, 3, 4, 5, 8, 12, 20, 30, 50, 75, 100, 150, 250 and 400 ms.

Retain the proposed E3x tempo-relative mapping.

Provisionally retain:

- EF0 as no-operation.
- E30 as remainder-of-step duration determined at activation.
- Format-gated legacy compatibility.
- Song format v40 proposal.
- Pre-save warnings.
- One-time backward-compatible project backup.
- MOD export reporting.

Reconcile the product and DSP-Lab specifications.

Review:

- Legacy E3x and EFx preservation.
- Inert legacy command encoding.
- Potential effect-code conflicts.
- Legacy MOD import.
- MOD round-trip compatibility.
- Distinguishing legacy commands from custom fade commands.
- Creative fade interaction with automatic release protection.
- STOP behaviour.
- Long fade saturation.
- Undo and redo.
- Pattern editing and project loading.

Do not unnecessarily discard legitimate legacy command data.

Songs without newly programmed creative fades must retain existing playback behaviour.

Final production implementation remains subject to specification approval.

## 16. PF-023 — OctaMED Standard and HQ

Continue coordinating the proposed authentic OctaMED playback models with DSP-Lab.

Historical source evidence has substantially improved.

The proposed Standard and HQ models must eventually appear in the existing AUDIO dropdown.

Continue reviewing:

- PAL standard mixing at approximately 15,625 Hz.
- PAL HQ mixing at approximately 28,604 Hz.
- NTSC alternatives.
- Paired-channel operation.
- Sample halving and rounding.
- Eight-bit wrapping addition.
- Non-interpolated mixing.
- Fractional-position truncation.
- Shared volume registers.
- Volume-slide behaviour.
- One-shot termination.
- Player-version differences.

Retain experimental comparison of:

A. Authentic shared pair volume.

B. Independent track volume as a documented modern departure.

PAL is provisionally preferred for experimental evaluation.

Final volume behaviour and clock defaults remain owner decisions.

Preserve A500, A1200, A4000, S950, S1000, CLEAN and 8CH GRIT.

Do not alter existing vintage models to accommodate OctaMED.

No production integration until DSP-Lab validation and approval.

## 17. PR-AUD-001 — Audio reliability architecture

Continue developing the proposed published song-version architecture.

The existing design is promising but requires detailed independent review before migration.

Prepare the staged migration specification covering:

- Immutable published song states.
- Atomic publication.
- Copy-on-write behaviour.
- Safe reclamation.
- Complete editing transactions.
- Undo and redo.
- Song replacement.
- Sample and instrument ownership.
- Audio-thread object lifetime.
- Queue saturation.
- Shared-object reference counting.
- Memory consumption.
- Worst-case processing latency.

Pay particular attention to:

- Avoiding object destruction on the audio thread.
- Avoiding hidden allocations.
- Avoiding unbounded retry loops.
- Preserving complete edit transactions.
- Preventing partially applied song states.
- Project loading during playback.
- Safe shutdown.
- Regression compatibility.

Prepare measurable acceptance criteria for each migration stage.

The previous try-lock approach remains rejected.

Do not begin a large-scale production refactor until the architecture is approved.

## 18. NEW-026 — Windows performance

Test Build 2 did not reproduce the earlier severe Windows song-loading delay.

This does not close NEW-026.

Retain the paced and unpaced diagnostics.

Analyse the existing native measurements.

Investigate the effect of:

- CPU contention.
- Realistic callback pacing.
- Windows timer accuracy.
- Large projects.
- Audio buffer sizes.
- Concurrent editing.
- Undo history.
- High callback utilisation.

Do not trigger a dedicated build.

Keep the issue open until the mechanism is established or sufficient owner and native evidence supports closure.

Coordinate with PR-AUD-001.

## 19. Windows ASIO and build reproducibility

Review the existing workflow change that avoids incompatible ASIO SDK versions.

ASIO SDK 2.3.4 successfully compiled with the existing JUCE 8.0.4 framework.

Preserve Windows ASIO support.

Investigate whether a reproducible, pinned SDK dependency is preferable to relying on changing upstream latest-download links.

Review:

- SDK version identification.
- Download provenance.
- Licensing.
- Integrity verification.
- Reproducible build inputs.
- Clear failure reporting.

Do not introduce a JUCE upgrade solely to follow the newest ASIO SDK.

Do not change infrastructure or introduce additional workflows without approval.

Prepare a concise reproducibility recommendation.

## 20. Outstanding product features

Review the existing feedback and feature registers.

Continue progressing approved independent specifications where practical.

Retain outstanding work including:

- PF-009 MUTATOR shared DSP engine.
- PF-013 creative delay and reverb throw functionality.
- PF-020 MP3 export.
- NEW-024 exact-end loop behaviour.
- Remaining original and heritage skin modernisation.
- Outstanding plugin hosting and instrument workflow validation.
- PB-009 Amiga playback investigation.
- Remaining Beta 3.1 owner-reported issues.

MP3 export remains pending licensing approval.

The shared DSP engine must follow the Twisted Genetics Shared Development Architecture programme.

Do not duplicate DSP implementations unnecessarily.

Do not integrate unapproved shared-core dependencies.

Do not silently close or deprioritise registered issues.

## 21. Feedback management and owner testing

Keep the existing feedback register authoritative.

Register the AUDIO dropdown correction.

Update the consolidated owner-testing checklist.

Clearly distinguish:

- Implemented.
- Awaiting independent review.
- Awaiting owner testing.
- Experimentally validated.
- Blocked.
- Approved.
- Resolved.

Do not mark an owner-reported issue resolved solely because automated tests pass.

Record any further owner feedback against the correct build and skin.

## 22. Development roadmap

Prepare an updated roadmap covering the remaining path to release.

Use the previous provisional programme as the starting point:

### Beta 3.1

- Owner feedback.
- GUI corrections.
- POLAR acceptance.
- Outstanding reliability investigations.
- Experimental DSP validation.

### Beta 4 — Proposed

- Approved anti-click protection.
- Creative fade commands.
- OctaMED playback models.
- Creative delay and reverb functionality.
- MP3 export, subject to licensing.

### Beta 5 — Proposed

- MUTATOR modernisation.
- Original skin modernisation.
- Heritage skin programme.

### Beta 6 — Proposed

- Audio reliability architecture.
- Shared DSP integration.
- Performance optimisation.
- Extended compatibility testing.

### Release candidate

- Feature freeze.
- Regression validation.
- Installation and documentation.
- Project compatibility.
- Owner acceptance.
- Release packaging.

These are proposed work packages, not fixed release commitments.

Identify dependencies, independent tasks and opportunities for safe parallel development.

Do not unnecessarily delay unrelated approved work while awaiting decisions elsewhere.

## 23. Next build strategy

Do not trigger a separate build solely for the AUDIO dropdown correction.

Implement and validate the correction locally.

Continue the other approved engineering and experimental work.

Collect additional owner feedback from Test Build 2.

Prepare a consolidated Test Build 3 candidate when sufficient meaningful changes justify another native build.

Before requesting the build:

- Review outstanding owner feedback.
- Confirm the intended scope.
- Check existing running and queued jobs.
- Avoid redundant builds.
- Verify local regressions.
- Preserve the 152 heritage reference renders.
- Confirm all experimental DSP remains disabled in the application.
- Retain Test Build 2 as the fallback.

Obtain approval for the consolidated build scope rather than repeatedly generating small updates.

When the build is authorised, verify macOS and Windows artifacts, installation packages and download accessibility as far as the environment allows.

Do not claim that artifact downloads have been independently opened unless they actually have.

## 24. Resource and token management

Follow the established CLAUDE.md rules.

Use STATUS.md as the session entry point.

Read detailed documents only where required.

Avoid repeating completed research.

Batch related commits and CI activity.

Respect the GitHub Actions budget.

Respect Twisted Genetics Music Production Protection.

Do not enable unauthorised local computing.

Do not create new runners, infrastructure, workflows or repositories without approval.

## 25. Next checkpoint deliverables

At the next meaningful engineering checkpoint, provide:

1. AUDIO dropdown implementation and screenshots.
2. Updated feedback register.
3. Updated owner-testing checklist.
4. DSP-Lab handover reconciliation.
5. Analysis of existing native DSP measurements.
6. Updated experimental anti-click findings.
7. Pre-roll investigation results.
8. PF-007 compatibility progress.
9. OctaMED research coordination.
10. PR-AUD-001 architecture progress.
11. Windows ASIO reproducibility recommendation.
12. Updated development roadmap.
13. Outstanding decisions and limitations.
14. Proposed consolidated Test Build 3 scope.

Preserve outstanding requirements through /wrap and /start.

The priority is sustained development across the existing approved programme, not stopping after one small GUI correction.

No production DSP activation, heritage modification, unauthorised architecture migration or merge to main is approved by this instruction.