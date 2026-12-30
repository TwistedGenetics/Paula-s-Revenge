# PAULA PW.13 — Additional Owner Feedback (29 December 2026, 23:38)

Continue the current PW.13 development phase as planned. Incorporate the following PW.12 studio feedback into the existing work. Do not restart the phase or trigger a separate build.

## 1. PW.12 owner acceptance
Build: `1.01.0-beta.3.1-pw.12 / 48feb75`. **17 PASS | 0 FAIL**

All 17 checklist items have passed owner studio testing. Record these results in the engineering documentation.
Do not require Jamie to repeat previously passed studio tests unless a subsequent change directly affects that functionality.
The following additional observations and enhancements remain outstanding.

## 2. Drum Lab latency in existing projects — priority correction
The owner has confirmed:
- Drum Lab plays without noticeable delay in a new, empty project.
- Drum Lab introduces noticeable audio delay when added to an existing project.
- Playback is behind the other tracker channels.
- Auditioning is delayed.
- Visual step indicators are ahead of the audible playback.

Investigate the actual cause, particularly plug-in delay compensation, internal buffering, routing and latency reporting.
Do not apply an arbitrary timing offset or require the owner to remove existing plug-ins.
Drum Lab must remain synchronised with the tracker, including in projects containing latency-inducing effects.

## 3. Expanded Drum Lab rolls
The existing roll implementation has passed studio testing. Extend it rather than replacing it. Add:
- More selectable roll hit counts, ideally 2–16.
- Greater flexibility over roll duration.
- FLAT — consistent velocity.
- FADE UP — progressively increasing velocity.
- FADE DOWN — progressively decreasing velocity.
- Adjustable start and end velocities.
- A clear visual indication of the selected roll and velocity shape.

Each roll hit must genuinely retrigger the sample. Preserve existing roll behaviour, patterns, timing and project compatibility.
Ensure the enhanced rolls work correctly with live playback, pattern duplication, bar copying, saving, reloading, bouncing and stem export.
Conventional tracker export must faithfully represent the roll where supported. Do not silently discard hits.

## 4. Drum Lab custom skin colours
Drum Lab currently uses hardcoded lane colours that are subsequently interpreted by the skin colour replacement system. This causes multiple lanes to share colours incorrectly when a custom colour scheme is loaded.
Correct the implementation so that:
- Lane 1 uses the skin's track colour 1. Lane 2 uses the skin's track colour 2. Continue this mapping for all available lanes.
- Use the same semantic colour system as the mixer.
- Apply these colours consistently to lane indicators, steps, waveforms and other lane-specific visual elements.
- Colour changes appear immediately when switching skins.
- Original POLAR retains its established appearance.

Do not introduce another independent colour palette or rely on approximate RGB matching. This is a presentation correction only and must not affect audio, samples or saved patterns.

## 5. Animated logo
The animated logo has passed testing. Extend the existing animation to include the TWISTED TRACKER text alongside the logo symbol. Retain the existing animation setting, typography, positioning and colour scheme.

## 6. Development and delivery
- Incorporate these changes into the current PW.13 development phase. Continue the already authorised roadmap work.
- Preserve the approved POLAR designs. Do not introduce unrelated redesigns or additional testing infrastructure.
- Use focused regression checks for the affected functionality. Retain the successful PW.11/PW.12 delivery approach.
- Do not trigger a separate paid Mac build for these corrections. Include these changes in the next authorised consolidated delivery.

The next owner studio checklist should cover only new functionality, these corrections and any directly affected previously accepted features. Continue development without stopping for routine approval.
