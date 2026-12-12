Checkpoint 14 — Independent Engineering Review and Test Build 5 Authorisation

Checkpoint 14 at commit 1931edb has been reviewed.

Provisional engineering acceptance is granted for:

* NEW-037 immediate FX editor visibility.
* NEW-038 DETACH and ATTACH corrections.
* PG-025 embedded instrument plugin editors.
* PG-026 expanded plugin editor workspace.
* NEW-039 asynchronous AUv3 instrument loading.
* Shared editor hosting and window focus corrections.

The owner authorises one consolidated Beta 3.1 Test Build 5 packaging run.

Proceed immediately using the reviewed candidate.

Do not introduce further features or unrelated development changes before packaging.

Retain all mandatory native validation, including real Apple AU and VST3 integration tests, TB5-TB9, engine regression, GUI regression and heritage protection.

Verify that no duplicate build is running.

Prioritise macOS delivery independently of Windows. Windows failures must not prevent delivery of a successful macOS DMG.

Do not distribute Windows unless all mandatory Windows gates pass.

Preserve Test Builds 1-4, existing song compatibility, POLAR styling, all 152 heritage renders, CHOPPAGE and other skins.

Do not merge to main or activate experimental DSP.

Respect the GitHub Actions budget and Music Production Protection requirements.

Continue autonomously through compilation, native testing and packaging.

Do not stop for further routine approval.

Deliver the macOS DMG, final commit, engineering results, actual application screenshots and one incremental owner testing checklist.

Proceed now.


---

# TASK UPDATE (12 Dec 2026, 19:30): corrective build (Option B)

# Test Build 5 — Independent Engineering Review and Corrective Build Authorisation

The independent engineering reviewer has reviewed native build 48991934233 and the Test Build 5 engineering report.

Option B is selected: correct the identified defects and produce one consolidated replacement build.

Do not distribute the existing failed Test Build 5 as an accepted build.

## NEW-040 — Oversized instrument plugin editors

Correct the initial editor presentation behaviour.

Instrument and FX plugins must follow the same shared presentation rules.

When a plugin loads:

1. Embed its native editor immediately if it fits.
2. If necessary, attempt the existing expanded editor view.
3. If it still cannot fit, automatically display its editor in a visible floating window.

Never require the owner to leave and return to a page or manually recover a missing editor.

## NEW-041 — ATTACH behaviour

The owner requires deterministic and consistent behaviour across FX and instrument plugins.

When ATTACH is pressed:

- Embed the editor if it fits.
- Attempt the expanded workspace where appropriate.
- If it cannot fit, retain the visible floating editor.
- Clearly indicate why embedding is unavailable.
- Never leave the plugin editor inaccessible.
- Handle late native size notifications consistently.
- Preserve aspect ratio and native rendering.
- Do not recreate or reset the underlying audio processor.

Apply these rules consistently to AU, AUv3 and VST3 plugins.

Update the regression tests to enforce this approved behaviour. Do not simply weaken the tests to obtain a passing result.

## NEW-042 — TABLE BANK regression

Investigate the failed copy/paste test at 2560 x 1440.

Retrieve the full native failure evidence.

Determine whether the failure is an application defect, asynchronous test timing issue or another cause.

If asynchronous test execution is responsible, use deterministic completion conditions rather than arbitrary sleep delays.

Preserve all existing assertions, TABLE BANK functionality, instrument ON state and song compatibility.

## NEW-031 — Windows stack overflow

The native run has now identified the stack overflow in the AUDIO dropdown test section.

Investigate actual stack usage, including large Song objects and temporary allocations.

Correct excessive stack usage rather than merely masking a production defect by increasing the stack size.

A larger test-program stack is acceptable only where justified and where production application safety has been established separately.

Windows remains withheld until all mandatory gates pass, including ASIO.

Do not delay macOS delivery because of unrelated Windows failures.

## Validation

Retain all existing regression tests.

Reproduce and correct the failed native cases.

Preserve:

- All 152 heritage reference renders.
- Existing song compatibility.
- POLAR visual styling.
- CHOPPAGE.
- Other skins.
- Shared plugin editor architecture.
- Audio processor state.
- Automation and modulation functionality.
- Experimental DSP restrictions.

Run the deterministic regression suite, GUI regression suite and appropriate sanitizer checks before packaging.

## Conditional replacement-build authorisation

The owner authorises one consolidated replacement Test Build 5 packaging run, conditional on successful internal validation.

No further routine packaging approval is required.

Use a new integration branch containing the corrected source.

Preserve the previous build artifacts and Test Builds 1-4.

Retain all mandatory native AU/VST3 integration tests and GUI validation gates.

Prioritise delivery of the macOS DMG once its mandatory tests pass.

Do not initiate additional builds beyond this authorisation.

Respect GitHub Actions budget limits and Music Production Protection.

Do not merge to main.

## Continuous execution

Continue autonomously through investigation, corrections, validation, packaging and native testing.

Do not stop after individual corrections or routine checkpoints.

Do not introduce further unrelated features.

Deliver the corrected macOS DMG, native test results, final source commit and incremental owner checklist.

Only escalate genuine unresolved blockers or failed mandatory gates.

Proceed immediately.