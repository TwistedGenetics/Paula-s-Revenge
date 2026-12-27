# PAULA PW.8 — BUILD RELIABILITY INTERVENTION AND DELIVERY AUTHORISATION

The owner is extremely dissatisfied with the repeated build failures. Approximately ten build attempts have failed during recent development cycles, consuming time, GitHub Actions credits and subscription resources.

This situation is unacceptable and must not become the normal development process.

ChatGPT has independently reviewed the PW.8 implementation, failed Mac preflight `52098351126` and subsequent correction `d219b74`.

## 1. Preserve the completed application

The PW.8 application corrections are provisionally accepted:

- BLOCK navigation correction.
- Master and channel metering correction.
- Independent MONITOR volume.
- Collect All & Save archive verification.
- Transport repositioning.
- Fixed mixer strip geometry.
- Aligned faders and meters.
- Improved DRAW editing, grid, snapping and slope curvature.
- Persistent DRAW preferences.
- Keyboard shortcuts reference.
- Improved FX loading workflow.

Do not redesign or extend these features.

No additional roadmap development is authorised during this recovery.

## 2. Correct the remaining NEW-093 engineering concern

ChatGPT has identified a concern with the proposed native GUI test-harness correction.

The test window is elevated to `NSScreenSaverWindowLevel`, where it remains until closed.

This could potentially conceal subsequent genuine window-ordering or focus defects.

Correct this before the next paid Mac run.

Requirements:

- Establish that an unrelated application's window obstructs the intended test interaction before applying any recovery.
- Never bypass a window belonging to Paula.
- Temporarily elevate the test window only where necessary.
- Restore its previous window level immediately afterwards, including on failure.
- Preserve normal application window behaviour.
- Verify that the intended interaction actually reaches the correct control.
- Retain every existing product-behaviour assertion.
- Record the obstructing window and the outcome.
- Include negative controls proving that genuine Paula window obstructions still cause failures.
- Do not describe the original failure as conclusively resolved until native evidence supports that conclusion.

Do not modify production GUI behaviour merely to satisfy the testing framework.

## 3. Permanent build reliability policy

Update `CLAUDE.md` and the relevant engineering governance documentation with the following mandatory rules.

### A. First-time build reliability

The objective is a successful first authorised build, not repeated corrective builds.

Before requesting paid native validation, review:

- Platform-specific compilation risks.
- Native window behaviour.
- Keyboard and mouse interaction.
- Small-display layouts.
- Test isolation.
- Saved preferences and test state contamination.
- Dependency consistency.
- Signing and packaging requirements.
- Build identity.
- Previous failure history.

### B. Regression prevention

Maintain a concise register of previous build failures, their causes, corrections and preventative checks.

Before every paid build, explicitly confirm that previously encountered failure mechanisms are covered by appropriate regression checks.

No previously resolved failure should recur without investigation and explanation.

### C. Test integrity

- Never weaken a test simply to obtain a green result.
- Never classify an unexplained intermittent failure as resolved.
- Never report incomplete or skipped validation as passed.
- Distinguish application defects, test defects and infrastructure failures using evidence.
- Do not conceal genuine application problems through test-specific window management.
- Ensure tests restore application preferences and window state after execution.

### D. Native validation efficiency

- Retain compile-once and isolated parallel testing.
- Reuse compatible caches and verified build outputs where technically safe.
- Investigate whether unnecessary recompilation can be eliminated without compromising build identity or validation.
- Fail early on mandatory gate failures.
- Preserve diagnostic evidence immediately.
- Retain existing resource monitoring and progress reporting.

Do not introduce another large testing framework. Improve the process already in place.

### E. Owner responsibility

The owner is a musician and product owner, not the project's software QA department.

Owner studio testing must concentrate on:

- Musical workflows.
- Usability.
- Audio behaviour.
- Real plug-in compatibility.
- Newly implemented functionality.

Automated engineering checks remain Claude's responsibility.

Do not repeatedly require the owner to retest unchanged, previously accepted functionality without specific evidence of a regression risk.

### F. Development infrastructure

Continue using GitHub-hosted Apple Silicon runners.

The owner does not authorise installing development software or dependencies on his MacBook Pro.

## 4. Existing intermittent Linux fault — NEW-050

Retain the improvement already implemented.

The reduction from 53 failures in 720 trials to 2 in 720 is meaningful but does not constitute complete resolution.

Keep the issue open, accurately document the residual Linux limitation, and confirm that it does not affect the macOS implementation.

Do not undertake an unrelated JUCE rewrite during this delivery recovery.

## 5. Authorised execution

The owner authorises:

1. The targeted NEW-093 correction.
2. Inexpensive Linux regression and static validation.
3. Verification of the complete build-readiness checklist.
4. One replacement GitHub-hosted Apple Silicon preflight.
5. One consolidated PW.8 delivery build following a successful preflight.
6. Application launch and DMG integrity verification.
7. Publication of the verified downloadable testing artifact.

Proceed continuously through successful stages without requesting further routine approvals.

If a mandatory gate fails, stop, preserve the evidence and report the specific cause. Do not initiate another paid retry without approval.

## 6. Required delivery

Return:

- PW.8 version and verified source commit.
- Successful native preflight results.
- Engine and GUI validation results.
- Verified application launch.
- DMG integrity and SHA-256 checksum.
- Direct download link.
- Any known limitations.
- A short, focused owner acceptance checklist covering changed features only.

Do not merge to main or publish a production release.

Retain PW.7 as the fallback.

**The immediate objective is a reliable, downloadable PW.8 application. The owner expects engineering accountability, preventative validation and significantly better build reliability from this point forward.**

Proceed now.