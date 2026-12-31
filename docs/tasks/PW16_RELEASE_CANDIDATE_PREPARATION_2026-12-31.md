# PAULA PW.16 — RELEASE-CANDIDATE PREPARATION

The owner is currently studio-testing PW.15, version 1.01.0-beta.3.1-pw.15, delivery commit e017146.

Continue development and release preparation in parallel with owner testing.

## 1. Current position

Use the latest PW.15 source as the baseline.

Retain all approved functionality, POLAR designs, audio corrections and project compatibility.

The roadmap currently records 178 of 180 requested features as implemented. The priority is now completing a stable, polished application suitable for its first full release.

Do not confuse outstanding owner acceptance with unfinished development.

## 2. Continue outstanding engineering work

Complete the remaining release-preparation work that does not depend on owner testing.

This includes:

- Reconcile the roadmap, issue register and acceptance register.
- Complete the documentation and integrated help.
- Update obsolete instructions, controls, screenshots and navigation references.
- Verify keyboard shortcut documentation against the actual application.
- Complete outstanding older-project compatibility work under NEW-014, using genuine available historical files.
- Prepare the final release-candidate checklist.
- Review outstanding engineering findings and resolve genuine defects.

Do not reopen features already passed by the owner unless a new correction directly affects them.

## 3. Complete the outstanding PW.15 engineering review

ChatGPT's review supports the PW.15 correction approach, with the following remaining considerations:

- NOTE RELEASE enabled for new projects and disabled for existing projects is approved in principle, preserving existing project playback.
- Sequencer POLY/MONO behaviour must be confirmed through the owner's current studio tests.
- Project-switch latency corrections are promising, but the exact audible delay reported by the owner has not yet been independently reproduced.
- The LOAD screen must match the supplied approved design.
- Confirm that the revised SAVE workflow preserves genuinely externally changed files before replacement, including changes occurring during the save operation.

Resolve any demonstrated defects with focused corrections and regression evidence.

Do not introduce speculative changes or another playback architecture.

## 4. POLAR and retired skins

POLAR remains the only supported application interface.

Preserve custom colour schemes and the approved POLAR visual standards.

The owner previously requested retirement of the other application skins. Preserve the archived built-in instrument appearance references for possible future use.

Prepare the remaining retired-skin code removal as an isolated task.

Do not remove instrument functionality, DSP, presets, effects or project compatibility.

The existing four outstanding acceptance conditions remain applicable. Incorporate the owner's decisions when received, but do not let this prevent other release-preparation work.

## 5. Anti-click

PB-008 remains subject to owner listening approval.

Keep:

- OFF / 1 MS / 2 MS.
- CLEAN-only operation.
- OFF by default until the owner decides otherwise.

Do not confuse anti-click processing with the new NOTE RELEASE behaviour.

If the owner prefers anti-click disabled, that is a valid decision for the first release.

## 6. Outstanding DSP research

Maintain the existing separate research work for:

- PF-023 OctaMED playback.
- PF-009 shared MUTATOR core.
- Exact modulation timing.
- Outstanding DSP-Lab investigations.

Continue only previously authorised research where useful.

Do not merge experimental DSP into the release candidate or delay the initial release unnecessarily for research-dependent features.

Do not reinstate independent per-track grids or retired application skins.

## 7. Release readiness

Prepare the application for the final release-candidate stage.

Review:

- Sample and instrument handling.
- Project save, load and recovery.
- Plug-in hosting.
- Audio latency and compensation.
- Sequencer timing.
- Modulation and automation.
- Export and bounce reliability.
- Existing project compatibility.
- Final POLAR layout consistency.
- Installation and upgrade behaviour.

Focus on genuine remaining risks and reuse existing evidence.

Do not create an additional exhaustive testing framework or require repeated owner testing of previously accepted functionality.

## 8. Build restrictions

Do not trigger another paid macOS build yet.

The owner is testing PW.15 and will provide consolidated results.

Complete routine development and focused inexpensive verification autonomously, without stopping for routine approvals.

Prepare the next consolidated candidate, incorporating the PW.15 owner feedback when it arrives.

The full native validation and universal release build will require separate owner authorisation when the release candidate is ready.

Do not merge to main, publish a production release or install development dependencies on the owner's Mac.

## 9. Return for independent review

Provide:

- PW.16 report.
- Source branch and commit.
- Updated roadmap.
- Remaining genuine release blockers.
- Completed corrections.
- Outstanding owner decisions.
- Release-candidate readiness assessment.
- Estimated work remaining before version 1.0.

The objective is to finish Paula, not to begin another cycle of unnecessary development, infrastructure changes or repetitive checks.

Proceed with all work that can be completed while the owner continues studio testing.