# PAULA PW.16 — Owner Studio Acceptance and Consolidated Continuation

## 1. Official PW.15 owner results

Build: 1.01.0-beta.3.1-pw.15 / e017146  
Tester: Jamie  
Hardware: MacBook Pro M2 Max  
Interface: POLAR

**23 PASS | 0 FAIL | 0 SKIP | 0 UNTESTED**

The owner has successfully completed every scheduled PW.15 studio test, including the outstanding PW.13 and PW.14 checks.

### Accepted PW.15 corrections

1. Sampled bass — sequencer clicks.
2. POLY / MONO release consistency.
3. Heritage playback — sampled bass.
4. Latency after switching projects.
5. Animated Twisted Tracker logo.
6. Normal SAVE after reopening.
7. SAVE AS — existing filename.
8. LOAD — recent songs screen.
9. LOAD protects unsaved changes.
10. PHRASES on the playback screen.
11. Navigation toolbar order.

### Accepted outstanding PW.14 items

12. CHOPPAGE — WAV, MP3 and bounce.
13. CHOPPAGE — missing sample warning.
14. CHOPPAGE — recover chops and patterns.
15. Export matches live playback.
16. ANTI-CLICK — listening approval, subject to the additional investigation below.

### Accepted outstanding PW.13 items

17. Drum Lab — audition with plug-in latency.
18. Drum Lab — synchronisation with song.
19. Drum Lab — rolls and fade shapes.
20. Drum Lab — FOLLOW SONG GROOVE.
21. Drum Lab — custom skin track colours.
22. MP3 export / independent monitor volume.
23. Integrated help and PDF manual.

Record these results against the relevant roadmap IDs, bug reports and acceptance statements.

Do not ask the owner to repeat these tests unless a subsequent material change affects the accepted behaviour.

## 2. Final outstanding PW.8 design approvals

The owner explicitly accepts all four items:

- PG-044 — Mixer strips align regardless of loaded effects.
- PF-069 — DRAW modulation grid, SNAP and curve bends.
- PF-070 — Help > Keyboard Shortcuts searchable list.
- PG-045 — Double-click an empty insert to load an effect.

These approvals satisfy the previously outstanding owner acceptance conditions for retired skin cleanup.

## 3. Retired skin cleanup — authorised

Proceed with removing obsolete skin implementations in accordance with the previously agreed cleanup plan.

Requirements:

- POLAR remains the sole supported interface architecture.
- Preserve Original POLAR and the custom colour scheme functionality.
- Preserve TG CHROMA compatibility.
- Retain legacy built-in synth design references as documentation or archived assets for potential future use.
- Do not retain unnecessary executable legacy skin implementations.
- Preserve existing projects and instrument settings.
- Handle old skin preferences safely by falling back to POLAR.
- Do not redesign any accepted screens.
- Avoid unrelated refactoring.

The owner does not want multiple competing interface architectures reinstated.

## 4. Anti-click — accepted preference, further DSP investigation

Owner observation:

"There still some clicking on some samples, it goes with 2ms but this isnt good for drums so we are looking into it."

Owner's preferred existing anti-click duration: **2 ms**.

Enable by default in new CLEAN songs: **NOT DECIDED**.

The owner has accepted the PW.15 sampled bass and NOTE RELEASE corrections. Do not reopen those resolved issues without specific evidence.

However, further investigation into anti-click transparency is authorised.

Incorporate the previously supplied anti-click DSP investigation into PW.16.

Compare:

- OFF.
- 0.2 ms.
- 0.5 ms.
- 1 ms.
- 2 ms.

Compare linear and raised-cosine outgoing-voice fades, using existing DSP-Lab facilities.

Investigate:

- Drum transient preservation.
- Bass retriggering.
- Voice stealing and choking.
- MONO and POLY behaviour.
- Drum Lab rolls.
- Tracker retrigger commands.
- Sample-offset discontinuities.
- Peak increases caused by overlapping voices.
- Consistency between audition, sequencer playback and export.

Existing PB-008 evidence reported overlapping-voice peak increases of approximately 2.9 dB in some circumstances.

Preserve incoming drum attacks and prioritise smoothing outgoing voices.

Provide measured results and a small matched WAV listening comparison pack.

Do not assume shorter fades are always better. Do not introduce a universal fade-in or modify heritage playback.

Do not change the anti-click default or introduce new production settings until the evidence has been independently reviewed and approved.

This investigation must not delay unrelated PW.16 work.

## 5. Reconcile the acceptance backlog

The roadmap previously reported 104 items awaiting studio acceptance.

Audit this figure against the complete historical owner studio results, including PW.15 and today's four additional design approvals.

Requirements:

- Apply owner acceptance to every roadmap item directly supported by the recorded results.
- Cross-reference earlier studio approvals.
- Remove duplicate acceptance requests.
- Distinguish automated verification from genuine owner acceptance.
- Do not mark unrelated or untested functionality as accepted.
- Distinguish withdrawn, deferred and optional features.
- Identify genuine remaining owner acceptance requirements.

Produce an updated roadmap summary showing:

- Total wanted features.
- Implemented features.
- Owner-accepted features.
- Features awaiting genuine studio acceptance.
- Outstanding defects.
- Remaining development work.
- Release readiness.

The owner must not be asked to undertake another unnecessarily extensive testing exercise for previously accepted functionality.

## 6. Continue PW.16 and release preparation

Continue the existing PW.16 work without waiting for further routine approvals.

Maintain:

- The approved POLAR visual design.
- The unified modulation architecture.
- Existing tracker workflows.
- Project compatibility.
- Current audio engine behaviour.
- Established build and delivery reliability.

The independent track grid feature remains permanently withdrawn.

Prioritise completion of the remaining approved roadmap features, unresolved engineering issues and release preparation.

Do not introduce new speculative features or elaborate testing systems.

## 7. Build authorisation

No additional paid Mac build is authorised specifically for these studio results or the anti-click investigation.

Consolidate changes into the next planned delivery.

Use existing inexpensive development and regression checks.

Preserve the successful build pipeline. Do not reintroduce unnecessary repeated preflight and packaging cycles.

## 8. Completion report

Return:

1. Updated acceptance register incorporating all 23 PW.15 passes and four PW.8 design approvals.
2. Reconciled roadmap statistics.
3. Retired skin cleanup summary.
4. Anti-click DSP findings and listening files, when ready.
5. Remaining PW.16 development tasks.
6. Outstanding release decisions.
7. A focused checklist containing only genuinely new or materially changed functionality for the next studio build.

Continue development now. Do not stop for routine decisions already covered by this authorisation.