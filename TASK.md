# Paula's Revenge — Checkpoint 7 Independent Engineering Review and Development Instructions

## 1. Engineering authorisation

Continue development from `b3.1/checkpoint-7`.

The owner is currently testing Beta 3.1 Test Build 2. Do not wait for owner feedback before progressing independent, previously authorised development tasks.

Retain all previous engineering instructions, owner decisions, outstanding feedback and acceptance criteria.

## 2. Checkpoint 7 assessment

The independent engineering reviewer provisionally accepts:

- PG-020 AUDIO dropdown implementation, subject to native GUI testing.
- DSP-Lab Round 15 experimental integration.
- Continued evaluation of the 32-slot takeover implementation.
- The recommendation not to implement pre-roll at this stage.
- Further development of the PR-AUD-001 staged architecture specification.
- The principle of pinning the ASIO SDK for reproducible builds.

This does not constitute production release approval or authorisation to activate experimental DSP.

## 3. DSP-Lab integration

Continue coordinating with the latest DSP-Lab findings.

- Review subsequent laboratory handovers.
- Reconcile changes with the existing product implementation.
- Avoid duplicated research and blind application of laboratory patches.
- Maintain DSP-Lab as read-only from the Paula development session.
- Investigate the outstanding STOP behaviour involving voices already undergoing longer creative fades.
- Review `publishTailStats` for real-time safety, overhead and thread safety.
- Ensure all experimental functionality remains disabled in normal production operation.

## 4. Sample anti-click protection

Continue experimental validation of:

- 0.5 ms, 2 ms and 3 ms release candidates.
- 32-slot takeover processing.
- skipUnsounded.
- stopAtOnset.
- Natural sample termination protection.
- STOP protection.
- Dense sequencer and MIDI activity.
- Live and offline rendering consistency.

Retain 2 ms as the primary experimental candidate.

The incoming sample's attack, timing, pitch and amplitude must remain unchanged.

Do not introduce automatic limiting or gain reduction to conceal overlap peaks.

Do not increase release-slot capacity without engineering justification.

Prepare the native measurement matrix for 44.1, 48, 96 and 192 kHz, including worst-case callback latency and audio deadline misses.

## 5. Breakbeat slicing

Proceed with the experimental `refineSliceOnsets` comparison.

Prioritise musical suitability for Jungle, Drum & Bass and Garage.

Test:

- Amen-style breaks.
- Ghost notes.
- Closely spaced transients.
- Quiet percussion.
- Layered drum hits.
- High-energy transients.

Prepare level-matched listening examples and visual waveform comparisons.

Do not change saved slice positions, manual slicing or CHOPPAGE.

Do not implement pre-roll unless subsequent evidence demonstrates that the existing experimental approaches are insufficient.

## 6. Sample browser audition

Proceed with experimental development of DSP-Lab's improved takeover and deferred buffer reclamation design.

Mandatory requirements:

- No audio-thread allocation or destruction.
- No blocking locks.
- No read-after-free.
- Bounded processing.
- Immediate incoming sample playback.
- Safe handling of rapid sample switching.

Use AddressSanitizer and appropriate lifetime regression tests.

Retain 3 ms as the primary audition release candidate.

## 7. PR-AUD-001 audio reliability

Proceed with isolated architecture prototyping and source auditing.

Review stages 0–5 against the following:

- Immutable published song states.
- Atomic publication.
- Safe object ownership.
- Bounded memory usage.
- Deterministic editing transactions.
- Undo and redo.
- Safe project replacement.
- Deferred reclamation.
- No audio-thread destruction.
- No unbounded retries.

Do not begin production migration without independent engineering and owner approval.

Keep NEW-026 open.

## 8. Creative fade commands — PF-007

Continue reconciling the product and DSP-Lab specifications.

Pay particular attention to unknown command handling and the possibility of unintended arpeggios when older loaders retain non-zero parameters.

Preserve existing project playback, MOD compatibility and legacy command data.

Prepare compatibility test fixtures.

Do not introduce production commands or increment the production song format without approval.

## 9. OctaMED playback — PF-023

Continue historical research and DSP-Lab coordination.

Retain both authentic shared-pair volume and independent-volume experimental candidates.

PAL remains the preferred experimental clock.

Preserve all existing Amiga, Akai and CLEAN playback models.

No production integration until independently validated and approved.

## 10. GUI and skin modernisation

While the owner tests Test Build 2:

- Complete the skin component inventory.
- Prepare MUTATOR modernisation specifications.
- Produce visual references for approval.
- Preserve POLAR's approved proportions.
- Preserve the individual identities of retro and heritage skins.
- Keep CHOPPAGE unchanged.
- Retain RADIO as a permanent toolbar control.
- Keep STEPPED, 8-BIT, 8CH GRIT and LED inside AUDIO.
- Do not introduce unnecessary controls into recovered toolbar space.

Do not undertake unrestricted GUI redesign.

## 11. Windows ASIO reproducibility

Prepare a proposed workflow patch for review.

Requirements:

- Pin ASIO SDK 2.3.4 where compatible and permitted by the licence.
- Establish trusted download provenance.
- Verify archive integrity using SHA-256.
- Report the SDK version and checksum.
- Fail owner-testing and release builds explicitly if required ASIO support cannot be compiled.
- Do not silently distribute an ASIO-less Windows release.
- Do not upgrade JUCE solely for this purpose.

Do not introduce new workflows or infrastructure.

## 12. Outstanding development

Continue approved independent work on:

- PF-009 — MUTATOR shared DSP architecture.
- PF-013 — Creative delay and reverb throws.
- PF-020 — MP3 export specification, subject to licensing.
- NEW-024 — Exact-end loop behaviour.
- NEW-027 — CLEAN reverse interpolation investigation.
- NEW-028 — STOP protection.
- PB-009 — Amiga playback investigation.
- Plugin hosting and instrument workflow validation.

Follow the TG-Development shared architecture programme. Avoid unnecessary duplication of DSP engines across Twisted Genetics products.

## 13. Heritage DSP protection

Mandatory.

Preserve all 152 heritage reference renders.

Intentional vintage hardware characteristics, including quantisation, aliasing, truncation, sample-and-hold behaviour and authentic playback inconsistencies, must not be treated as defects merely because they differ from modern DSP standards.

No unapproved modification of existing Amiga or Akai playback engines.

## 14. Build and resource management

The owner is currently testing Test Build 2.

- Do not trigger a new native build solely for PG-020.
- Batch meaningful changes.
- Perform targeted local and available development-environment validation.
- Avoid redundant GitHub Actions runs.
- Respect the established GitHub Actions budget.
- Respect Music Production Protection.
- Do not enable unauthorised local computing.
- Retain Test Builds 1 and 2 as fallback packages.

Prepare a consolidated Test Build 3 scope, but obtain approval before triggering packaging.

## 15. Next checkpoint deliverables

Provide a Checkpoint 8 engineering report containing:

1. Changes implemented.
2. Regression results.
3. DSP-Lab reconciliation.
4. Experimental DSP findings.
5. Breakbeat slicing evaluation.
6. Audition takeover development.
7. Audio reliability architecture progress.
8. Creative fade compatibility progress.
9. OctaMED research progress.
10. MUTATOR design specification and visual references.
11. ASIO reproducibility proposal.
12. Updated engineering and feedback registers.
13. Outstanding owner decisions.
14. Proposed Test Build 3 scope.
15. Remaining limitations and risks.

Correct misleading project headings that refer to this product as Twisted Tracker where they should identify Paula's Revenge, without changing intentional historical references or identifiers.

Maintain development continuity through STATUS.md and the established /start and /wrap procedures.

Continue all authorised independent work in parallel where practical. Do not stop the entire development programme while waiting for owner testing or decisions on unrelated work packages.

No production DSP activation, heritage modification, unauthorised architecture migration or merge to main is approved.

Proceed.