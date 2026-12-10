# Twisted Tracker — Checkpoint 5 Engineering Review and Next Development Instructions

## 1. Checkpoint 5 review

The independent reviewer has verified the successful GitHub Actions build and the availability of the macOS and Windows application artifacts.

The following progress is acknowledged:

- Beta 3.1 owner-testing build 1 delivered.
- macOS DMG packaging implemented.
- Native engine tests passed on macOS and Windows.
- Native GUI validation passed 760/760 on both platforms.
- POLAR layout measurements consistent across platforms.
- Heritage DSP preserved.
- Corrected listening examples prepared.
- PF-007 mapping specification prepared.
- Audio edit-queue prototype extended.
- NEW-026 Windows performance investigation registered.

Continue from Checkpoint 5 without repeating completed work.

## 2. Beta 3.1 owner testing

The current owner-testing build is:

Version: 1.01.0-beta.3.1-test.1

Source: 151d43450aa34e5926d79f366b9f0bad732d9d66

GitHub Actions run: 48410084649

Keep this build available for owner testing.

Do not trigger another application build unless necessary.

Do not mark owner-reported issues resolved solely because automated tests have passed.

Retain the current testing checklist and incorporate subsequent owner feedback into the existing feedback register.

PB-002 native keyboard focus and deletion testing remains mandatory.

## 3. POLAR interface

POLAR Design A Revision 2 remains provisionally accepted, pending owner testing.

Freeze the current POLAR layout while the owner evaluates it.

Preserve:

- Rotary master volume.
- Compact stereo meters.
- Integrated track banking.
- Rectangular bottom buttons.
- Categorised hamburger menu.
- Audio model dropdown.
- All existing track controls.
- Recovered sequencer space.
- Recent Projects.
- Existing keyboard shortcuts.

Investigate the delayed TRK display observed in the headless macOS screenshots if it occurs during actual owner testing.

Do not assume that the delay is caused by macOS timer throttling without evidence.

Do not roll out the new design to MUTATOR or the remaining skins until owner approval.

Keep the mixer and CHOPPAGE unchanged.

## 4. PB-008 — Coordinate DSP-Lab Round 13 and Round 14 findings

DSP-Lab has completed significant additional research that must now be incorporated into the product's experimental development.

Review:

- DSP-Lab ROUND_13_REPORT.md.
- PRODUCT_TEST_TWISTED_TRACKER_07.md.
- tail_active_candidate.diff.
- PF_007_REVIEW_R13.md.
- The forthcoming Round 14 product handover when available.

The preferred experimental approach remains a fixed raised-cosine outgoing release.

Retain 0.5, 2 and 3 ms candidates for comparison.

Use 2 ms as the primary experimental candidate and 3 ms as the alternative, pending listening and independent approval.

Do not select a production default yet.

Real breakbeat testing has confirmed that the original hard-cut behaviour causes measurable discontinuities at slice points and mid-sound cuts.

Investigate the reported short flam introduced by overlapping the outgoing break's next transient.

Preserve the incoming sample attack and exact note timing.

## 5. Active-tail experimental integration

Review DSP-Lab's active-tail candidate for test-only integration.

Investigate:

- Busy-mask tracking.
- Preallocated release-tail storage.
- Keyboard voice takeover.
- One-millisecond takeover fades.
- Deterministic processing order.
- Tail-pool saturation.
- Maximum simultaneous voice count.
- Rapid MIDI bursts.
- Worst-case real-time processing requirements.

The current DSP-Lab candidate significantly reduces unnecessary idle processing.

However, a fallback remains where an existing tail can be abruptly cut if all quick takeover slots are occupied.

Do not declare this problem universally solved until saturation behaviour has been validated.

No memory allocation or blocking locks are permitted in the audio-processing path.

No production activation is authorised.

## 6. Natural sample termination

Coordinate with DSP-Lab's output-time end guard investigation.

Prepare an experimental in-engine implementation that considers the final waveform value and slope.

Investigate:

- Forward and reverse playback.
- Sample START and END offsets.
- Different sample pitches.
- Pitch slides and modulation.
- Extremely short samples.
- Quantisation order.
- Band-limited step settling.

Requirements:

- Preserve the original sample data.
- Do not alter samples that already terminate cleanly unnecessarily.
- Do not apply termination fades to valid continuous loops.
- Preserve drum transients.
- Keep heritage protection disabled by default.

Review the reported energy changes in extremely short samples before accepting the proposed quarter-length fade cap.

## 7. Browser and keyboard audition protection

Investigate the remaining independent browser playback path.

Prepare test-only protection covering:

- Stop.
- Pause.
- Switching samples.
- Restarting samples.
- Changing playback position.
- Rapid sample navigation.

Compare 3 ms and 5 ms raised-cosine releases.

Ensure safe sample-buffer lifetime management.

Coordinate keyboard release and voice takeover protection with DSP-Lab.

Audition protection must remain separate from intentional heritage sequencer behaviour.

## 8. Pre-roll release investigation

The proposed pre-roll release is acknowledged as an interesting alternative for scheduled sequencer events.

Investigate it separately from the primary outgoing release candidate.

Evaluate:

- Whether pre-roll removes overlap peaks.
- Whether it audibly shortens the outgoing sample.
- Effects on sustained bass.
- Effects on breakbeat chops.
- Pattern boundaries and looping.
- Tempo changes.
- Live edits.
- Note scheduling.
- Delayed notes.
- Retrigger commands.
- Consistency between live playback and offline rendering.

Do not introduce additional audio latency.

Do not compromise incoming sample timing.

Do not use pre-roll as a replacement for live MIDI and keyboard protection, where the next note cannot be predicted.

The existing fixed outgoing release remains the primary experimental approach.

## 9. OctaMED authenticity

DSP-Lab has created a separate experimental OctaMED-style mixing model.

Review its findings regarding:

- Four-channel playback without software mixing.
- Correct channel splitting in five to eight-channel modes.
- Shared hardware volume registers.
- Quantisation before stereo separation.
- Post-mix volume control.
- Standard and HQ mixing rates.

The existing A500 and 8CH GRIT implementations must remain unchanged.

Prepare for potential future integration of a separate OctaMED-authentic playback option, subject to historical verification, listening comparisons and owner approval.

Do not modify existing projects or heritage reference renders.

## 10. PF-007 — Per-step creative fade-out

The independent reviewer provisionally supports using a distinct v40 song format for projects containing the new fade commands.

Final owner approval remains outstanding.

Review the mapping against DSP-Lab's latest recommendations.

EFx proposed durations:

1 = 1 ms  
2 = 2 ms  
3 = 3 ms  
4 = 4 ms  
5 = 5 ms  
6 = 8 ms  
7 = 12 ms  
8 = 20 ms  
9 = 30 ms  
A = 50 ms  
B = 75 ms  
C = 100 ms  
D = 150 ms  
E = 250 ms  
F = 400 ms

Retain E3x for tempo-relative fades, subject to final specification review.

Explicitly define EF0 and E30.

Compatibility requirements:

- Legacy MOD imports must not accidentally activate custom fade commands.
- Older project files must retain their previous playback behaviour.
- Preserve the original imported files.
- Avoid unnecessarily deleting or rewriting legacy effect data.
- Custom effects must not be exported with incompatible ProTracker meanings.
- Report unsupported effects during MOD export.
- Warn the owner before saving a project in a newer incompatible format.
- Preserve an appropriate backward-compatible backup.
- Projects without the new commands must continue using their existing compatible formats wherever possible.

Review whether a format-gated interpretation of legacy effects is preferable to removing them during loading.

Keep creative fade-out commands separate from automatic anti-click protection.

Validate long fades and tail saturation before implementation approval.

## 11. NEW-026 — Windows song-loading performance

Continue investigating the Windows performance regression.

The reported stress-test results are:

- Beta 3: approximately 3.2 ms.
- Beta 3.1: approximately 740–998 ms.
- Audio-thread waits up to 110 ms.

This is a significant regression under the tested conditions, even though its effect during normal audio-device operation remains unconfirmed.

Investigate:

- Lock contention.
- Thread scheduling.
- Undo-history destruction.
- Memory deallocation.
- Message-thread starvation.
- Windows-specific runtime behaviour.
- Differences between artificial stress testing and realistic audio callback intervals.

Retain the existing diagnostic instrumentation.

Add realistic audio callback pacing to the experimental profile where useful.

Include the diagnostic in the next scheduled native build.

Do not trigger a separate expensive build solely for this investigation unless there is a compelling engineering reason.

Do not dismiss the finding as a CI artefact without evidence.

## 12. PR-AUD-001 — Audio reliability architecture

Continue the separate edit-queue development package.

The try-lock approach remains rejected.

The extended edit-queue prototype is promising, but production integration requires a proper design for the real song structure.

Prepare the architecture covering:

- Immutable or safely owned audio-thread data.
- Complete atomic user-edit transactions.
- Undo and redo.
- Pattern and block editing.
- Song replacement.
- Instrument and sample lifetime management.
- Queue saturation.
- Burst editing.
- Edit application latency.
- Safe reclamation of old objects.
- Shutdown and project loading.
- Error recovery.

No blocking locks or memory allocation on the audio thread.

Do not introduce skipped sequencer processing.

Coordinate NEW-026 with this investigation.

Keep the architectural changes separate from the current Beta 3.1 owner-testing build.

## 13. MP3 export

Retain PF-020 as pending licensing approval.

Keep the existing disabled menu entry.

No external dependency or production implementation is authorised yet.

## 14. 808 and 909 engines

Retain the existing 3 ms correction.

DSP-Lab Round 13 found no compelling improvement from the 2 ms raised-cosine alternative.

Do not repeat completed investigations without a new engineering reason.

Preserve intentional drum attacks and heritage characteristics.

## 15. Remaining development roadmap

Prepare existing approved work packages for progression after Beta 3.1 acceptance.

These include:

- MUTATOR interface modernisation.
- All 21 original skin modernisations.
- Corresponding Heritage variants.
- PF-007 creative fades.
- PF-020 MP3 export.
- Reverb throw and delay improvements.
- MUTATOR shared-core integration.
- Audio reliability and performance improvements.
- Documentation and release preparation.

Do not treat this roadmap as blanket approval to implement previously unapproved features.

Do not begin wider skin modernisation before POLAR acceptance.

## 16. Build and development efficiency

Reuse the existing GitHub Actions workflow and existing infrastructure.

Batch related changes where practical.

Avoid redundant builds and unnecessary CI expenditure.

Coordinate DSP-Lab native verification with the next required product build.

Preserve Music Production Protection.

Do not interfere with the owner's music workstation.

Do not introduce unnecessary infrastructure.

## 17. Session continuity

Preserve these instructions in the permanent engineering record.

When /wrap is used, record:

- Current branch and commit.
- Completed tasks.
- Outstanding tasks.
- Uncommitted changes.
- Experimental findings.
- Failed tests.
- Owner decisions.
- Independent review requirements.
- Exact continuation instructions.

When /start is used, resume from the documented checkpoint.

Do not repeat completed work because a new session has started.

## 18. Engineering governance

Claude remains the implementation engineer.

ChatGPT remains the independent engineering authority and technical reviewer.

The owner retains final approval.

No production DSP changes, heritage baseline modifications or unapproved default changes are authorised.

Report at the next meaningful checkpoint with:

- Experimental anti-click integration progress.
- DSP-Lab coordination.
- Natural termination protection.
- Active-tail performance and saturation results.
- Browser audition findings.
- PF-007 compatibility review.
- NEW-026 investigation.
- Audio edit-queue architecture.
- Regression results.
- Remaining limitations.
- Decisions requiring owner approval.

Continue productive engineering work while the owner tests Beta 3.1. Do not unnecessarily interrupt owner testing with frequent replacement builds.