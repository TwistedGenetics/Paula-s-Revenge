# Independent Engineering Review — Checkpoints 11 and 12 — Test Build 4

The independent engineering reviewer has reviewed the Checkpoint 11 and Checkpoint 12 reports at commit 729a87a.

Provisional engineering acceptance is granted for progression towards the consolidated native Test Build 4.

## Decisions

### Feature Update 5 — PG-024

Implementation acknowledged.

Retain the illuminated POLAR buttons, selected outlines, modular section borders and all approved visual requirements.

Final visual acceptance remains subject to native screenshots and owner testing.

GitHub issue #6 has now been updated by ChatGPT with the Feature Update 5 design reference and Checkpoint 12 links. This is no longer outstanding.

### PF-013 — REVERB THROW

This is not a Test Build 4 packaging blocker.

Retain &xx exclusively for TABLE BANK.

Defer allocation of the REVERB THROW symbol until PF-013 implementation review.

Do not ask the owner another question about this during Test Build 4 development.

### NEW-034 — TABLE playback after NOTE OFF

Approve correction in principle so an explicitly terminated note cannot be unintentionally restarted by a later table command.

Implement only where the intended note termination is established and the correction does not alter protected heritage playback or silently break existing songs.

Validate instrument-specific and global bank tables, multiple voices, retriggers, HOP commands, note release, preview and live/offline playback.

If a compatibility-preserving correction cannot be safely included, retain existing behaviour, document the limitation and keep NEW-034 open. Do not delay Test Build 4 for an architectural redesign.

### NEW-032 — TABLE playing-row publication

Approve the minimal thread-safe display-publication correction, subject to TSan validation and a planted control.

Do not introduce a wider audio architecture migration.

## Final internal validation

Complete the outstanding routine engineering work.

Run ASan and UBSan against the final candidate, including Feature Update 5 and any final corrections.

Reconfirm:

- All deterministic regression tests.
- All GUI regression tests.
- All 152 heritage reference renders.
- Existing song compatibility.
- Approved v40 compatibility.
- Experimental DSP disabled.
- Other skins and CHOPPAGE unchanged.
- Correct mandatory workflow failure reporting.
- Native validation requirements retained.

Record the final source commit and test results.

## Conditional packaging authorisation

The owner authorises ONE consolidated Beta 3.1 Test Build 4 packaging run, conditional upon successful completion of the final internal validation above.

No further routine packaging approval is required once these conditions are satisfied.

Create the approved integration branch and produce version 1.01.0-beta.3.1-test.4.

Before starting the workflow, verify that another build is not already running.

Retain Test Builds 1, 2 and 3.

Do not merge to main.

Do not activate experimental DSP.

Respect GitHub Actions budgets and Music Production Protection.

## Native engineering validation

Complete the approved macOS and Windows native validation within the consolidated build process.

Verify:

- POLAR glow and modular section borders.
- Retina and HiDPI rendering.
- Native GUI performance.
- AU/VST3 editor embedding.
- DETACH and ATTACH.
- Plugin editor resizing and lifetime.
- Native plugin automation recording.
- Host-owned automation context-menu fallback.
- TABLE BANK and contextual help.
- NEW-031 Windows GUI validation.

A failed or incomplete mandatory test must never be reported as successful.

Windows distribution remains prohibited if NEW-031 or another mandatory Windows validation gate fails.

## Mandatory continuous execution

Do not stop after recording this review.

Do not stop after completing the remaining corrections.

Do not stop after running the final Linux tests.

Do not ask the owner whether to start the already conditionally authorised packaging run.

Continue through implementation, internal validation, packaging and native engineering validation.

The next substantive delivery to the owner should contain:

1. Test Build 4 download links for platforms that satisfy the distribution gates.
2. Final source commit.
3. Consolidated engineering results.
4. Actual POLAR screenshots.
5. One comprehensive owner acceptance checklist.
6. Any genuine outstanding limitations.

Only interrupt the owner for a genuine blocking decision, failed mandatory release gate or unavoidable platform limitation.

Proceed now.