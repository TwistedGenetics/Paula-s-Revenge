PAULA — ACCELERATED DEVELOPMENT POLICY

Owner instruction

Paula’s development has become unnecessarily slow compared with other Twisted Genetics projects.

The owner wants to accelerate development substantially while retaining appropriate engineering, DSP, reliability and compatibility standards.

The objective is to deliver working software, not produce excessive documentation or unnecessary administrative checkpoints.

Update CLAUDE.md, GOVERNANCE.md and the roadmap to reflect the following development policy.

1. Development autonomy

Continue using a single-stream development approach.

Claude is authorised to make routine engineering and implementation decisions without repeatedly requesting owner approval, provided they remain within the approved scope, architecture and visual designs.

Do not stop development for:

* Routine code organisation.
* Minor interface corrections.
* Standard implementation choices.
* Test additions.
* Documentation updates.
* Ordinary defects that can be reproduced and corrected.
* Completion of individual subtasks within an approved work package.

Stop and request approval only for:

* Significant changes to approved functionality or interface design.
* Material architectural changes outside the approved implementation plan.
* Changes that threaten backwards compatibility.
* Significant unresolved DSP, reliability or performance risks.
* Unresolved failures of mandatory tests.
* Native packaging or expenditure requiring authorisation.
* Genuine owner preferences that cannot reasonably be inferred.

2. Consolidate checkpoints

Replace numerous small checkpoints with larger functional work packages.

A work package may contain multiple features, fixes and related tests.

Do not artificially stop after completing each individual feature.

Continue through the approved work package unless a genuine blocker arises.

At completion, provide one consolidated review report containing:

* What was implemented.
* Relevant commit references.
* Test results.
* Outstanding defects.
* Decisions requiring approval.
* Build readiness.

Avoid duplicating the same information across multiple documents.

Maintain the existing numbered owner requirements and engineering register, but keep updates concise and evidence-based.

3. Independent engineering review

ChatGPT remains the independent engineering reviewer.

Independent review should focus on:

* Significant architecture changes.
* DSP correctness.
* Audio-thread safety.
* Reliability and performance.
* Project compatibility.
* Significant defects.
* Adherence to approved visual designs.
* Completed functional work packages.
* Release and build readiness.

Routine implementation decisions and minor GUI corrections do not require individual independent review gates.

Do not use independent review as a reason to pause otherwise approved, non-conflicting development.

Owner approval remains mandatory for release acceptance.

4. Testing efficiency

Maintain deterministic testing and meaningful regression coverage.

Use focused regression tests during implementation.

Run broader regression suites at the completion of substantial work packages.

Do not repeatedly run identical expensive test suites when the intervening changes cannot affect them.

Do not weaken thresholds, disable tests or conceal failures to accelerate progress.

Reuse DSP-Lab methodologies and existing validated test infrastructure rather than recreating equivalent testing systems.

5. Build efficiency

Avoid repeated speculative native builds.

Use the existing Linux development and testing environment for routine implementation.

Consolidate related changes into meaningful Mac owner-testing candidates.

Preserve mandatory native acceptance tests.

Maintain the last working downloadable build as a fallback.

Provide an estimate of build time and expected expenditure before any build that requires owner approval.

Do not automatically repeat failed packaging runs without investigating the failure.

6. Modulation V4 acceleration

The previously proposed 12–15 checkpoints and two-to-three-week development-session estimate are not accepted as the target schedule.

Consolidate the modulation overhaul into four substantial work packages.

MOD-V4 A — Engine and persistence

* Reuse the established modulation engine wherever possible.
* Introduce per-instrument banks containing five LFOs and four envelopes.
* Extend compatible modulation targets.
* Preserve existing modulation capabilities and legacy projects.
* Implement source/destination identity and persistence.
* Preserve automation as the base value, with modulation around that base.
* Implement deterministic regression tests.

MOD-V4 B — POLAR interface

Implement the owner’s approved V4 visual specification:

* Dedicated EDIT and FX windows.
* Fixed bottom modulation dock.
* No instrument browser, block panel or sequencer alongside the dock.
* Right-click parameter mapping.
* Modulation-depth adjustment by dragging the dial’s coloured outer ring.
* Separate mixer modulation page.
* Dynamic project-wide modulation overview.
* Existing instruments, effects and mixer appearance preserved.

Do not redesign approved layouts.

MOD-V4 C — Hosted plugin integration

* Restore floating VST3/AU editors.
* Remove Attach/Detach controls.
* Implement host-exposed parameter learning.
* Support compatible hosted instrument and effect modulation.
* Support sequencer automation mapping.
* Preserve plugin state, focus and parameter identities.

MOD-V4 D — Consolidated validation

* Run targeted and full regression suites as appropriate.
* Check backwards compatibility.
* Verify DSP behaviour and performance.
* Produce native visual and interaction evidence.
* Submit one comprehensive independent engineering review.
* Prepare one consolidated downloadable owner-testing candidate, subject to build authorisation.

Continue through approved implementation work without unnecessary administrative interruptions.

The V4 HTML and full written specification remain the authoritative design references.

7. Remaining roadmap acceleration

Apply the same development policy to all remaining Paula roadmap stages.

Group related items into sensible functional work packages.

Prioritise:

1. Production-blocking defects.
2. Previously approved workflow functionality.
3. The modulation V4 overhaul.
4. Outstanding main-stage roadmap features.
5. Reliability, compatibility and performance validation.
6. Deferred appearance work only after the main stages are complete.

Do not abandon, silently remove or falsely mark any existing roadmap requirement complete.

POLAR remains the sole active GUI development target.

Graphite, Silver, Heritage and colour customisation remain deferred.

8. Time estimates

For every major work package, provide:

* Estimated active implementation time in hours.
* Estimated testing time.
* Estimated native build time.
* Genuine dependencies and blockers.

Avoid converting checkpoint counts into arbitrary multi-week schedules.

Reassess whether existing functionality can be reused before proposing a rewrite.

If an estimate is unexpectedly large, explain precisely which technical tasks account for it.

9. Immediate continuation

Complete the current CP21 independent-review corrections.

Investigate and resolve the potential AUTO envelope gate defect identified by ChatGPT.

Prepare PW.4 for authorisation while preserving PW.3.

Reconcile the full modulation V4 specification with the existing engineering plan and report any genuine unresolved owner decisions.

Present a streamlined development schedule consistent with this instruction.

Do not spend an entire development session merely rewriting plans and governance documents.

The owner wants substantial, measurable development progress.

Maintain the engineering standards. Remove unnecessary administration. Deliver working software.