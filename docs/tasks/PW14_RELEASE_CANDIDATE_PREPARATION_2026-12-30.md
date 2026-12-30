PAULA PW.14 — RELEASE CANDIDATE PREPARATION

Following ChatGPT’s independent review of PW.13, continue development into PW.14 while Jamie undertakes PW.13 studio testing.

Do not wait for completion of his studio checklist before starting independent engineering work.

1. PW.13 disposition

PW.13 is accepted for owner studio testing, not yet final release acceptance.

Reference:

* Development branch: pw/pw13
* Latest engineering commit: f7163db
* Delivered application: fdd1eb0
* Mac workflow: 52682556235

The DMG has been published successfully.

ChatGPT independently reviewed the failed Drum Lab engine check and the subsequent bounds-check correction. The diagnosis is credible, but native confirmation remains outstanding.

Retain the correction and confirm both forward and backward sample-index bounds. Add a focused boundary regression using the existing test infrastructure.

Do not commission another paid Mac run solely for this test.

Retain the PW.12 owner’s 17 PASS results and all previous valid owner acceptance.

2. Establish PW.14

Create pw/pw14 from the latest PW.13 development source, not the exceptional studio delivery branch.

PW.14 is the final functional stabilisation and release-candidate preparation phase.

The reconciled roadmap reports 170 of 172 requested entries implemented. Concentrate on genuine outstanding requirements rather than reopening completed work.

Do not introduce speculative features or unnecessary architectural changes.

3. Outstanding audio defects

Prioritise:

* NEW-079: CHOPPAGE missing breaks in ordinary songs.
* NEW-065: faint 8CH GRIT leakage through a muted group.
* Any remaining reproducible audio interruption, timing, routing or playback defects.
* PB-046: Drum Lab latency in real existing projects, if Jamie’s forthcoming studio results identify further problems.

Where a problem cannot be reproduced, preserve its open status and identify precisely what diagnostic evidence is needed.

Do not make speculative DSP changes.

Review the PW.13 low-latency Drum Lab audition behaviour, particularly the documented bypass of track effects when using its direct audition path. Ensure this behaviour is clearly communicated and never changes normal sequenced playback or rendered audio.

4. Anti-click protection — PB-008

Complete the outstanding independent review submission.

Present the existing measured anti-click implementation, its proposed production behaviour and:

* Before/after original test audio.
* Note retriggering.
* Voice replacement.
* Sample endings.
* Note-off behaviour.
* Rapid sample audition.
* Bass loops and sustained material.
* STOP and song replacement.
* Preservation of transients.
* CPU, memory and real-time safety.
* Comparison against the unchanged heritage playback engines.

Use the existing DSP-Lab evidence and test infrastructure.

Do not enable the production correction until ChatGPT has reviewed its evidence and Jamie has approved its audible behaviour.

5. Audio reliability and performance

Continue evidence-led work on PR-AUD-001.

Review:

* Real-time audio-thread safety.
* Audio dropouts and underruns.
* Plug-in delay compensation.
* Dynamic latency changes.
* AU/VST hosting.
* Project loading and instrument replacement.
* Large projects with nested groups, multiple effects and modulation.
* Live playback against bounce and export.

PW.13’s measurements do not currently justify a broad engine rewrite.

Only change architecture where a measured defect or demonstrated unacceptable risk requires it.

6. Retired skin cleanup

POLAR remains the sole application interface.

Verify the existing legacy instrument appearance archive and the previously specified PW.8 acceptance condition.

If that condition is satisfied, proceed with the separately scoped removal of retired application skin code.

Preserve:

* Every instrument and effect.
* All DSP and presets.
* Existing projects.
* Custom POLAR colour schemes.
* Archived built-in instrument appearance references.
* The approved POLAR interface and navigation.

Do not implement a HERITAGE interface option at this stage.

Demonstrate that removing retired appearance code does not alter sound or the approved POLAR layout.

If the existing acceptance condition has not been met, leave the cleanup pending and continue the other work.

7. Remaining research

Keep the following separate from release-critical development:

* Exact modulation timing on pw/pw10-modtiming-study.
* PF-023 OctaMED Standard/HQ playback research.
* PF-009 shared MUTATOR DSP architecture.

Prepare the relevant evidence and recommendations for independent review, but do not integrate incomplete experimental implementations into the production application.

Do not allow these research projects to unnecessarily delay Paula’s first release.

Independent per-track grids remain permanently withdrawn.

8. Roadmap and acceptance reconciliation

Maintain a clear distinction between:

* Implemented.
* Automatically verified.
* Natively verified.
* Owner accepted.
* Outstanding.
* Externally blocked.
* Withdrawn.

Identify actual release blockers rather than treating every unrecorded owner acceptance as a new development task.

Prepare a consolidated, page-based acceptance register that can record evidence through ordinary studio use.

Do not ask Jamie to repeat dozens of previously accepted tests.

The next studio checklist must remain focused on changes and corrections introduced after PW.13.

9. Documentation and final POLAR review

Retain and update the PW.13 integrated help and PDF manuals.

Check for:

* Incorrect command descriptions.
* Missing shortcuts.
* Inconsistent terminology.
* Incorrect tooltips.
* Controls hidden or clipped at supported display sizes.
* Genuine deviations from approved POLAR designs.

Refresh final screenshots when the interface is frozen.

No redesign without owner approval.

10. Development and build policy

Continue engineering without stopping for routine approvals.

Retain the successful streamlined PW.11–PW.13 studio delivery approach.

* No separate paid preflight.
* No unnecessary build attempts.
* No automatic retries.
* No installations on Jamie’s MacBook.
* No additional extensive testing framework.
* Preserve meaningful automated regression coverage.
* Distinguish artifact delivery from successful validation.
* Genuine application failures must not be presented as passing tests.
* No new paid Mac run is authorised by this prompt.

Prepare one consolidated PW.14 candidate for independent review and subsequent build authorisation.

11. Completion report

Provide:

1. Corrections completed.
2. Remaining release blockers.
3. PB-008 independent review evidence.
4. Audio reliability measurements.
5. Compatibility results.
6. POLAR cleanup status.
7. Outstanding research.
8. Updated release roadmap.
9. PW.14 build readiness and estimated build duration.
10. A short, incremental owner studio checklist.

Do not merge to main or publish a production release.

Begin PW.14 now while Jamie tests PW.13.