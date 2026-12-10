Twisted Tracker — Checkpoint 6 Review and Next Development Instructions

Continue from b3.1/checkpoint-6.

All existing standing instructions, owner approvals and engineering restrictions remain in force.

1. Priority — Beta 3.1 Test Build 2

Prioritise implementing the four registered owner-requested GUI corrections.

PG-016 — RADIO

* Move RADIO out of MORE.
* Restore it as a permanently visible bottom toolbar button.
* Retain rectangular button styling.
* Keep GROOVE and LIVE within MORE.
* Do not introduce another toolbar row.
* Preserve RADIO functionality at narrower window sizes.

PG-017 — Arranger scrolling

Correct both horizontal and vertical scrolling sensitivity.

* Reduce excessive scrolling speed.
* Support precise navigation using conventional mice, Apple Magic Mouse and trackpads.
* Prevent unexpected jumps and excessive acceleration.
* Preserve independent horizontal and vertical navigation.
* Review drag-and-drop edge scrolling.
* Review SEQUENCE and BLOCK scrolling for similar problems.
* Test long arrangements and different window sizes.

Prioritise natural, controlled scrolling rather than adding unnecessary configuration options.

PG-018 — Remove sequencer PAN control

* Remove PAN from the sequencer track headers.
* Retain full panning functionality in the mixer.
* Preserve existing panning values and automation.
* Retain mute, solo, automation, activity indicators and meters.

PG-019 — Track names

Use the recovered PAN control space to display track names in normal eight-track view.

* Preserve editable track names.
* Retain track identification.
* Preserve BIG VIEW.
* Do not increase track header height.
* Test long names and narrow window sizes.

These four corrections are approved for implementation.

Preserve the remaining approved POLAR layout. Do not redesign the mixer or CHOPPAGE.

Provide actual before-and-after screenshots.

2. PB-008 — Experimental anti-click integration

Checkpoint 6 demonstrates promising progress.

Continue coordinating with DSP-Lab.

Retain the fixed raised-cosine candidates:

* 0.5 ms.
* 2 ms primary.
* 3 ms alternative.

No production release duration is approved.

The skipUnsounded correction is provisionally supported for further experimental validation.

A note that has not rendered any audio should not generate an outgoing release tail.

Validate:

* Simultaneous MIDI notes.
* Dense chord events.
* Rapid note replacement.
* Deterministic event ordering.
* Existing voice-stealing behaviour.
* Unchanged incoming attacks and timing.

Continue investigating the remaining saturation fallback where all 24 quick takeover slots are occupied.

Do not introduce unbounded processing or memory allocation to eliminate an extreme-event failure.

3. Pre-roll release

Complete the outstanding pre-roll investigation as a separate experimental package.

Compare against the existing outgoing release approach.

Evaluate:

* Overlap peak reduction.
* Breakbeat flams.
* Outgoing sample shortening.
* Bass continuity.
* Delayed notes.
* Retrigger commands.
* Pattern boundaries.
* Looping.
* Tempo changes.
* Live editing.
* Offline rendering consistency.

Pre-roll must not introduce latency or alter incoming note timing.

It must not replace live MIDI or keyboard anti-click protection.

Review DSP-Lab’s latest findings before selecting an implementation direction.

4. Natural sample termination

Continue validating the experimental in-engine guard.

The quarter-length cap requires further review, particularly for extremely short percussive samples.

Preserve clean endings, valid continuous loops and original sample data.

Investigate remaining discontinuities under:

* High playback pitches.
* Pitch modulation.
* Reverse playback.
* Band-limited step settling.
* Different quantisation models.

Register the observed missing interpolation in CLEAN reverse playback as a separate investigation.

Do not silently change existing reverse playback behaviour.

5. Browser audition protection

Use 3 ms raised cosine as the primary experimental candidate.

Retain 5 ms for comparison.

The 3 ms candidate currently handles rapid sample navigation better with the existing release-slot capacity.

Investigate safe behaviour when both audition release slots are occupied.

Preserve buffer lifetime safety and avoid audio-thread allocations or deallocations.

No production activation until review and listening approval.

6. PF-007 — Creative fade-out commands

The proposed format-gated compatibility approach is preferred in principle over removing legacy effect data when loading older songs.

Retain:

* EFx millisecond mapping.
* E3x tempo-relative mapping.
* EF0 as no-operation.
* Proposed E30 remainder-of-step behaviour.
* Legacy command preservation.
* v40 format warning.
* Backward-compatible backup.
* MOD export compatibility warnings.

Review the proposed inert legacy command encoding for potential conflicts and round-trip compatibility.

Do not implement the final production commands until the specification and owner decisions are approved.

7. PF-023 — OctaMED playback models

Retain this registered feature.

The proposed OctaMED Standard and OctaMED HQ playback models must appear in the existing AUDIO dropdown after DSP-Lab validation and owner approval.

Preserve all existing audio models and 8CH GRIT behaviour.

Do not add permanent toolbar buttons or additional rows.

Continue historical verification with DSP-Lab.

No production integration yet.

8. PR-AUD-001 — Audio reliability

The published song-version architecture is promising but requires independent review.

Continue preparing a staged migration specification covering:

* Atomic publication.
* Copy-on-write ownership.
* Safe reclamation.
* Complete edit transactions.
* Undo and redo.
* Audio-thread lifetime safety.
* Queue saturation.
* Instrument and sample references.
* Song replacement.
* Memory consumption.
* Worst-case processing latency.

Pay particular attention to shared-object reference counting and preventing destruction on the audio thread.

Retain the existing architecture until the migration design is approved.

9. NEW-026 — Windows performance

Retain the paced and unpaced diagnostic measurements.

The Linux findings support lock starvation as a likely mechanism but do not establish the Windows-specific cause.

Include the existing diagnostics in Test Build 2.

Do not trigger a separate investigation build.

10. Next native build

Once PG-016 through PG-019 are implemented and validated locally, prepare one consolidated Beta 3.1 Test Build 2.

Include:

* The four GUI corrections.
* Existing approved Beta 3.1 functionality.
* Native NEW-026 diagnostics.
* Test-only DSP-Lab measurement tools.
* Experimental anti-click code disabled in the production application.

Before triggering the build, check for existing queued or running jobs.

Run the established macOS and Windows regression suites.

Verify all 152 heritage reference renders.

Provide:

* Verified macOS DMG download link.
* Windows download link.
* Exact source commit.
* Native regression results.
* Updated owner-testing checklist.
* Actual interface screenshots.
* Known limitations.

Keep Test Build 1 available as a fallback.

11. Development continuity

Review DSP-Lab Round 14’s product handover when available.

Do not repeat completed research or expand the development scope unnecessarily.

Preserve all outstanding requirements through /wrap and /start.

Report at the next meaningful checkpoint.

The immediate priority is delivering the four requested GUI improvements in Beta 3.1 Test Build 2 while continuing the remaining experimental DSP and reliability work separately.