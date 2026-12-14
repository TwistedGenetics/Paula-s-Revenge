TWISTED TRACKER — Final Windows Candidate Approval

Date: 14 December 2026
Reviewed commit: 1f62f79
Implementation commit: a62ecdf
Target: 1.01.0-beta.3.1-win.1

1. Formal owner authorisation

The owner explicitly approves:

* Implementation of the proposed Windows-only GitHub Actions workflow.
* One consolidated Windows-only native validation and packaging run.
* Associated build configuration changes within the approved scope.
* Continued independent engineering development within existing governance restrictions.

This approval is subject to existing budget, licensing, engineering and distribution safeguards.

The Windows candidate has received provisional independent engineering acceptance for native validation.

No further routine approval is required to initiate the authorised run once its prerequisites are satisfied.

2. Windows-only build workflow

Apply the proposed workflow patch:

proposals/WINDOWS_CANDIDATE_build_yml.patch

Use the approved [windows only] commit marker.

Requirements:

* Run Windows jobs only for this candidate.
* Do not initiate a macOS build.
* Preserve existing macOS workflows.
* Preserve normal cross-platform build behaviour when the marker is absent.
* Preserve mandatory regression and distribution gates.
* Preserve all existing Test Build 1–6 packages.
* Verify workflow syntax and conditions before pushing.
* Ensure skipped macOS jobs cannot incorrectly satisfy mandatory release gates.

Register the owner’s approval in GOVERNANCE.md.

3. ASIO SDK integration

Retain:

* JUCE 8.0.4.
* ASIO SDK 2.3.4.
* Existing SDK version and integrity checks.
* PRV_REQUIRE_ASIO support.
* The proposed ASIO distribution gate.

Obtain the SDK through an official, authorised source.

Verify its provenance, version, archive integrity and applicable header checksums.

Do not substitute an incompatible SDK or silently disable ASIO.

Provide the owner with the official Steinberg licensing instructions and SDK acquisition details.

The owner has not yet accepted or signed the ASIO licence through this instruction.

Do not accept legal agreements on the owner’s behalf.

Do not commit proprietary SDK files to the repository unless permitted by the applicable licence.

Where practical, resolve SDK acquisition before starting the authorised build to avoid unnecessary repeat runs.

If the SDK cannot be obtained, the authorised run may proceed for engineering validation, but any resulting ASIO-less package must be clearly marked as not for distribution.

4. NEW-043 — Windows plugin editor validation

Retain and validate the committed corrections for:

* Plugin editor dimensions.
* Embedded VST3 editor presentation.
* Immediate editor availability.
* DETACH.
* ATTACH.
* Keyboard focus restoration.
* Windows foreground-window handling.
* Native child-window focus.

Confirm that the three editor sizing test corrections represent correctly sized test fixtures rather than weakened application acceptance criteria.

Retain the enhanced native Windows focus diagnostics.

If a test fails, preserve the complete evidence and classify the underlying cause.

Do not weaken tests to achieve passing results.

5. Native Windows audio validation

Validate applicable functionality for:

* Windows Audio.
* WASAPI shared mode.
* Exclusive mode.
* Low-latency mode.
* DirectSound.
* ASIO.
* Audio device enumeration.
* Device selection.
* Sample-rate configuration.
* Buffer configuration.
* Audio device opening and closing.
* Audio callback operation.

Clearly distinguish actual hardware testing from device enumeration and build-level verification.

Tests requiring unavailable physical audio hardware must be recorded as NOT RUN, not passed.

6. Mandatory regression validation

Execute the applicable consolidated Windows validation programme:

* MSVC compilation.
* Engine regression tests.
* Native GUI regression tests.
* Performance and profiling tests.
* VST3 hosting tests.
* File robustness.
* International filename compatibility.
* Song-format compatibility.
* Modulation capacity.
* Preset loading.
* TABLE and FX integration.
* Heritage DSP protection.
* Package integrity.

Preserve:

* All 152 heritage reference renders.
* All 67 legacy FX reference renders.
* Existing Linux bit-exact acceptance criteria.
* Approved 32-modulator capacity.
* All 1,024 factory presets.
* Existing v41 compatibility gates.
* All approved Test Build 6 functionality.
* Intentional Amiga, Akai and 8-bit playback characteristics.
* CHOPPAGE and manually saved slice points.

No experimental DSP is to be activated.

7. Cross-platform DSP verification

Retain the new cross-platform comparison methodology alongside the existing Linux bit-exact tests.

Report the actual native Windows measurements for every reference case and identify the tolerance tier applied.

Do not treat perceptual or energy-based comparisons as proof of numerical identity.

Submit DSP_LAB_SUBMISSION_FX_TOLERANCE.md for independent DSP-Lab assessment.

Do not weaken thresholds, replace reference recordings or regenerate golden data merely to make tests pass.

DSP-Lab’s final acceptance remains outstanding.

8. Sanitizer review

The latest Linux ASan and UBSan evidence is provisionally accepted within its tested scope:

* GUI regression: 1351/1351.
* Engine regression: passed.
* File robustness: passed.
* Zero sanitizer reports.
* Planted fault controls detected.

Retain all recorded JUCE debug assertions and outstanding engineering findings.

Do not describe these Linux results as native Windows sanitizer validation.

9. Authorised packaging run

Prepare the integration branch:

integration/windows-candidate-1

Version:

1.01.0-beta.3.1-win.1

Execute one consolidated Windows-only validation and packaging run.

Before initiating the run:

* Confirm there are no duplicate or unnecessary builds.
* Confirm the approved workflow conditions.
* Confirm the available GitHub Actions budget.
* Confirm the exact source commit.
* Confirm the applicable ASIO configuration.
* Confirm that all required evidence will be retained.

Respect the existing monthly GitHub Actions budget and stop-usage controls.

Do not increase the budget.

Respect Music Production Protection and existing local computing restrictions.

If the authorised run fails, preserve all evidence and continue independent corrective development. Do not initiate additional paid packaging runs without further authorisation.

10. Distribution requirements

The Windows package may be provided for owner testing only when:

* All applicable mandatory native Windows gates pass.
* NEW-043 has been validated.
* ASIO support is compiled and verified.
* Applicable ASIO licensing requirements are satisfied.
* Package integrity is verified.
* No unresolved critical defect prevents testing.

Do not distribute an ASIO-less Windows build.

Do not publish a public release.

Do not merge to main.

11. Final delivery

Provide the owner and independent engineering reviewer with:

* Windows download link, if distribution gates permit.
* Exact source commit.
* GitHub Actions run ID.
* Package version.
* Package SHA-256 checksum.
* Engine test results.
* Native GUI test results.
* Performance results.
* Cross-platform DSP results.
* ASIO compilation and licensing status.
* Remaining limitations.
* Outstanding engineering issues.
* A short incremental Windows owner-testing checklist.

The owner checklist should concentrate on:

1. ASIO audio interface operation.
2. Windows Audio operation.
3. VST3 effect hosting.
4. VST3 instrument hosting.
5. ATTACH and DETACH keyboard focus.
6. Audio device switching.
7. Song and sample compatibility.

Avoid unnecessary repetition of previously accepted macOS tests.

12. Continuous development instruction

The Windows-only workflow and one consolidated Windows build are formally authorised.

Proceed immediately with all approved work.

Do not stop to request approvals already granted in this instruction.

While the native build is progressing, continue independent approved documentation, evidence preparation and engineering investigations where the environment permits.

Do not introduce unrelated features.

Do not modify the existing Mac Test Build 6 package.

Escalate only genuine licensing, security, compatibility, budget or critical reliability blockers.

Record all approvals, changes and results in the engineering registers.

Proceed continuously towards the Windows owner-testing candidate.