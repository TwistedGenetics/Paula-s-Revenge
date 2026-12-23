# PAULA — PW.4 AUTHORISATION AND MODULATION V4 CONTINUATION

## 1. Owner authorisation

Proceed with the following decisions:

- Approve PW.4 Mac owner-testing build.
- Approve the complete Modulation V4 implementation, packages A–D.
- No intermediate modulation build is required.
- Approve the revised floating VST3/AU editor policy.
- C21-1: Mixer and subgroup MUTE takes priority over instrument SOLO.
- C21-2: Preserve existing TRACK-specific modulation behaviour. AUTO handles instrument-aware keyboard and MIDI triggering.
- Approve keyboard shortcuts K1–K10 as proposed.
- Item 24: Approve option A, non-destructive note muting. Suppress the muted note and its associated effect commands.
- Item 27: Implement selected-note triplets first. Retain independent per-track grids as an outstanding D7 requirement; do not mark that part complete.

## 2. PW.4 preparation and build

The independent review provisionally accepts the CP21 AUTO gate corrections and the reported WP1/WP2 implementation.

Before packaging, correct the song-jump thread-safety issue identified during independent review:

- `volatile` fields are not sufficient for safe communication between the audio and message threads.
- Use appropriate atomic state or the established thread-safe snapshot mechanism.
- Ensure queued position and jump mode remain consistent.
- Test cancellation, replacement of pending jumps, STOP, arrangement changes and rapid successive requests.
- Preserve existing timing, PDC, VDC and playback behaviour.

Perform focused regression validation.

Then authorise one consolidated Mac-only PW.4 build containing CP21, the AUTO corrections, WP1 and WP2.

Estimated runner time: approximately 55 minutes.

Preserve PW.3 as the fallback.

Do not delay PW.4 to include the modulation overhaul or other outstanding functionality.

Provide the downloadable artifact, exact version, commit reference, test results and incremental owner-testing checklist.

## 3. Proceed directly with Modulation V4

Once PW.4 has been submitted for compilation, continue approved development on the separate development branch without modifying the build's pinned source.

The owner authorises all four Modulation V4 packages.

- A — Engine and persistence.
- B — Complete POLAR interface.
- C — Floating plugin and hosted parameter integration.
- D — Consolidated validation.

Use the V4 interactive HTML and the complete written specification already stored in `docs/design/modulation-v4/` as the authoritative references.

Reuse the existing proven engine and interface components wherever possible.

The primary requirements remain:

- Five LFOs and four envelopes per instrument.
- Shared instrument bank across EDIT and FX.
- Dedicated editing pages with a fixed bottom modulation dock.
- No instrument browser, sequence, block or pattern panels alongside the dock.
- Existing POLAR instrument and effect appearance preserved.
- Right-click compatible parameters to assign modulation or sequencer automation.
- Drag the coloured outer dial ring to change modulation depth.
- Drag the centre of the dial to adjust the ordinary parameter value.
- Separate mixer modulation page with no reduction in fader travel.
- Project-wide overview reflecting every instrument using modulation.
- Floating VST3/AU editors only.
- Hosted parameter learning, modulation and sequencer automation.
- Existing project compatibility and legacy modulation capabilities preserved.

Do not improvise alternative interface layouts.

## 4. Accelerated development policy

Continue through packages A–D without stopping for approval after each package or individual feature.

Routine technical decisions and corrections are authorised.

Stop only for genuine blockers involving significant design changes, project compatibility, data integrity, audio reliability or unresolved mandatory test failures.

Use focused tests throughout implementation and consolidated regression validation before delivery.

The revised 27-hour implementation estimate is a planning estimate, not a reason to slow progress or impose artificial waiting periods.

Commit completed work progressively.

Prepare one consolidated Modulation V4 owner-testing candidate following independent review and native build authorisation.

## 5. Roadmap reconciliation

Update the roadmap summary to reflect actual WP1/WP2 progress. The individual register entries show approximately 43 of 52 requirements implemented, rather than the previous summary of 38.

Do not mark partially delivered requirements complete without identifying their remaining scope.

In particular, retain:

- Item 48 random-value fills and preview, pending owner direction.
- D7 independent per-track grids.
- Outstanding keyboard shortcut work.
- Note muting.
- All remaining approved roadmap requirements.

POLAR remains the only active interface target. All deferred appearance work remains deferred.

## 6. Delivery priority

The owner wants a reliable working PW.4 build quickly, followed by continuous progress towards the complete Modulation V4 candidate.

Maintain the accelerated development policy.

Do not introduce unnecessary administrative gates or repeated build cycles.

Deliver working software.