# PAULA — PW.18: Final Anti-Click Investigation and RC1 Preparation

## 1. Review of PW.17

ChatGPT has independently reviewed PW.17, commit `31589d9`, including the retired skin cleanup, acceptance register, release preparation and PB-008 DSP investigation.

The development direction is accepted.

- 174 of 176 wanted features implemented.
- 102 owner-accepted entries.
- 68 entries awaiting acceptance through normal studio use.
- All 23 PW.15 studio tests passed.
- All four outstanding PW.8 design approvals received.
- Retired skin cleanup completed.
- POLAR and TG CHROMA retained.

Do not reopen accepted functionality or introduce new roadmap features.

The objective is now **1.01.0 RC1**, followed by 1.01.0 Stable.

## 2. Complete the anti-click investigation

The first PB-008 investigation produced useful evidence, but the owner wants the remaining sample-start and sample-end possibilities investigated.

Treat these as three distinct problems:

### A. Sample-start clicks

Investigate optional microscopic fade-ins for samples that begin with an abrupt waveform discontinuity.

Compare:

- OFF.
- 0.1 ms.
- 0.2 ms.
- 0.5 ms.

Compare linear, raised-cosine and fast-rise curves.

Establish whether these can remove unwanted clicks without compromising percussion transients.

Include:

- Tightly trimmed kicks, snares and hi-hats.
- Breakbeat slices.
- Sustained bass.
- Samples beginning away from zero.
- Stereo samples.
- Sample-offset commands.

Do not apply automatic fade-ins universally. Do not assume a zero crossing guarantees continuity.

### B. Retriggering and voice interruption

Retain the outgoing-voice approach established by PB-008.

Existing evidence at 44.1 kHz:

- 0.5 ms leaves some measurable clicks.
- 1 ms raised cosine reduced the high-frequency click of an interrupted 55 Hz sub to approximately −47 dBFS.
- 2 ms reduced it to approximately −49 dBFS.
- Worst peak increase for an ordinary kick was approximately +1.2 dB at 1 ms, versus +4.3 dB at 2 ms.
- Incoming drum attacks were not directly attenuated.

The recommended working choices are OFF, 1 ms and 2 ms.

Preserve the already accepted NOTE RELEASE system for sustained bass instruments.

### C. Natural sample endings

Investigate the existing 2 ms natural-end fade against:

- OFF.
- 0.2 ms.
- 0.5 ms.
- 1 ms.
- 2 ms.

Compare linear and cosine curves.

Distinguish between:

- Samples ending naturally near silence.
- Abruptly trimmed sample endings.
- Samples interrupted while still sounding.
- Loop boundaries.

Do not apply unnecessary processing to clean sample endings.

Do not redesign looping as part of this task.

## 3. NEW-117 — Tracker retrigger correction

The investigation identified that E9x and R retriggers bypass anti-click.

The experimental correction reduced measured high-frequency clicking from approximately −23 dBFS to −47 dBFS.

Prepare the focused production correction for independent review.

Requirements:

- Fade the outgoing sound only.
- Preserve the incoming transient.
- Preserve retrigger timing, roll velocity and fade commands.
- Respect the selected anti-click duration.
- Preserve existing behaviour with anti-click OFF.
- Preserve heritage playback.
- Avoid duplicate tails.
- Maintain bounded real-time processing.

Keep ECx intentional hard cuts unchanged for now.

Explicitly document any audible behaviour changes in existing CLEAN projects that already have anti-click enabled.

## 4. Proposed instrument-level controls

The owner is interested in treating percussion and sustained bass differently.

Investigate the feasibility of these compact controls within the existing sample/instrument interface:

- START SMOOTHING: OFF / 0.1 / 0.2 / 0.5 ms.
- END SMOOTHING: AUTO / 0.5 / 1 / 2 ms.
- RETRIGGER SMOOTHING: inherit song setting / OFF / 1 / 2 ms.

These are proposed design controls, not approved production settings.

Determine whether the measurements justify all three controls or whether a simpler implementation would achieve the same result.

Provide a POLAR mock-up showing the precise proposed location before implementation.

Do not clutter the existing Params or Edit pages. Do not create another full settings page.

Maintain existing project compatibility and the established song-level anti-click controls.

## 5. Evidence and listening package

Reuse the existing DSP-Lab and PB-008 study infrastructure.

Provide matched listening comparisons using authorised samples or synthetic test material.

Include:

1. Drum transient comparisons for microscopic start fades.
2. Bass retrigger comparisons.
3. Natural sample-end comparisons.
4. E9x and R retriggers before and after the correction.
5. A mixed drum and bass example.

Use the same playback levels for comparable versions. Avoid clipping or independent normalisation.

Report:

- Click reduction.
- Incoming transient preservation.
- Peak changes.
- Overlap behaviour.
- CPU implications.
- Any audible compromises.
- Recommended fade durations and shapes.

Clearly distinguish measured findings from actual listening approval.

The owner can provide examples of real samples that still click if additional evidence is required.

Do not introduce an elaborate adaptive anti-click system unless the results demonstrate a compelling need.

## 6. Remaining engineering review points

Resolve these small review findings as part of existing work:

- Verify SAVE fails safely when an existing file cannot be read or fingerprinted.
- Describe the historical project-format coverage accurately: the selected stored values and playback were tested, not every possible project setting.
- Ensure the forthcoming release documentation reflects the latest acceptance register and skin cleanup.
- Ensure the native test plan reflects the reduced POLAR-only interface test count.

Do not introduce a new test framework to address these points.

## 7. Release scope freeze

The following work is deferred until after the first stable release:

- Performance optimisation branch `pw/perf-1`.
- JUCE upgrade.
- Windows-specific development.
- OctaMED playback research.
- Exact modulation timing research.
- Additional speculative features.

The independent track grid remains permanently withdrawn.

Preserve all approved visual designs, instruments, effects, project formats and workflows.

## 8. Prepare RC1 in parallel

While the anti-click investigation is underway, continue all unrelated release preparation.

The agreed target is:

- Version: **1.01.0 RC1**.
- macOS first.
- Private owner use initially.
- Public distribution, licensing and notarisation addressed separately later.
- Retain the previous working build as a rollback option.

Prepare the existing release-route build, documentation, manual, native regression plan and consolidated readiness report.

Do not wait for routine decisions already covered by this authorisation.

## 9. Build restrictions

No separate Mac build for the anti-click investigation.

Do not merge experimental DSP changes into the release candidate until independently reviewed and approved.

Do not change anti-click defaults without the owner's decision.

Once the anti-click design is agreed, consolidate the final production changes into **one RC1 Mac build**, subject to explicit owner authorisation.

Use the existing successful build infrastructure.

No uncontrolled retries, additional testing frameworks or unnecessary architectural changes.

## 10. Required delivery

Return:

1. Final anti-click investigation report.
2. Downloadable listening comparisons.
3. NEW-117 correction evidence.
4. Recommended final anti-click settings.
5. POLAR mock-up of any recommended new controls.
6. Remaining release blockers.
7. RC1 readiness report.
8. A focused studio checklist containing only new or materially changed functionality.

Proceed now with the investigation and parallel release preparation. Stop for approval only when a genuine audio design decision or final paid build authorisation is required.