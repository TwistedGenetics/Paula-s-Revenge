# Mandatory build reliability correction (owner, with ChatGPT's independent review; 26 Dec 2026, 12:32)

PAULA — MANDATORY BUILD RELIABILITY CORRECTION

The owner is extremely dissatisfied with repeated failed Mac builds, wasted GitHub Actions minutes and the ongoing inability to obtain a reliable downloadable DMG.

ChatGPT has independently reviewed failed run 51931947410 and subsequent correction 974c6bd.

The current approach is unacceptable. Do not initiate another speculative full Mac build.

1. Resolve the current failures

NEW-089 — Installer signature test

The original test incorrectly expected an unsigned executable fixture to pass macOS signature verification.

Validate the corrected test on actual macOS, including:

* Unsigned application rejection.
* Valid signed application acceptance.
* Modified signed application rejection.
* Preservation of the previous verified installer following failure.

Do not weaken the application’s verification requirements.

NEW-088 — Native plug-in window crash

The root cause remains unproven.

Review Source/mac/PluginWindowFront.mm carefully. The replacement of per-window runtime class modification with shared-class method injection is not automatically proven safe.

Investigate inherited method handling, JUCE window ownership, Objective-C callbacks, window lifetimes and full-screen transitions.

Use actual macOS testing to establish the cause and verify the correction.

Prioritise these existing targeted tests:

* editorPresentation
* nativeEditors
* nativeFloating
* modv4Floating
* pw7Faults, including pw7NativeMinimise

Cover large plug-in editors, closing, reopening, switching slots, replacement, removal, minimising and full-screen operation.

A Linux test or syntax check against substitute macOS headers is not sufficient evidence.

2. Correct the test infrastructure

The independent review identified a further weakness in tools/gui_audit/ui2_test.cpp.

An unrecognised UI2_ONLY value can result in zero tests being executed and a successful exit status.

Correct this. Unknown test names, zero-test executions, incomplete sections, missing summaries, crashes and unexpected exceptions must fail explicitly.

Capture complete macOS exception details, stack traces, crash reports and the precise operation being executed.

Where practical, isolate native test sections in separate processes so one crash does not invalidate all subsequent diagnostic coverage.

Do not treat continued execution after an exception as proof that the application remained in a valid state.

3. Introduce a permanent native Mac preflight

Before undertaking another full universal Mac build:

* Establish a targeted native macOS preflight.
* Prefer Jamie’s M2 Max and an incremental local ARM64 build if available and authorised.
* Otherwise propose a dedicated, narrowly scoped Mac diagnostic workflow for owner approval.
* Compile only the necessary targets during diagnosis.
* Run the tests relevant to changed macOS functionality.
* Retain build outputs, logs and compiler caches where appropriate.

Do not repeatedly rebuild the entire universal application simply to investigate one failing test.

Explain the proposed workflow, expected cost and any setup required before requesting runner authorisation.

4. Correct the delivery pipeline

Review the existing GitHub Actions workflow.

Native GUI validation must be a mandatory gate before producing a deliverable DMG.

The intended sequence is:

1. Compile.
2. Run engineering tests.
3. Run native GUI validation.
4. Sign and perform application launch checks.
5. Package and verify the DMG.
6. Upload the validated artifact.

Reuse the same verified compiled binaries where possible. Avoid redundant compilation.

Always retain diagnostic evidence on failure, but never represent a failed or incomplete build as validated.

5. Permanent CLAUDE.md rules

Record the following:

* Native platform-specific changes require native platform-specific verification.
* Linux success must never be represented as macOS success.
* Paid packaging builds are delivery operations, not speculative debugging exercises.
* Intermittent failures require investigation and evidence.
* No zero-test, skipped, crashed or incomplete run may silently pass.
* Preserve the last known usable build.
* Do not automatically repeat failed paid builds.
* Do not bypass, weaken or remove acceptance gates.
* Owner approval is required before paid Mac workflow execution.
* ChatGPT independently reviews readiness before delivery.

Update the roadmap and engineering governance accordingly.

6. Scope and priorities

This is a build reliability intervention, not another feature stage.

Freeze the approved PW.7 POLAR interface. Do not redesign it, introduce unrelated features or reopen completed development stages.

Leave NEW-079 and NEW-087 deferred.

Return:

1. Current failure root-cause analysis.
2. Corrected test and native window implementation.
3. Proposed native preflight workflow.
4. Evidence obtained so far.
5. Exact outstanding verification.
6. The shortest credible route to a working PW.7 DMG.

Do not start another full paid Mac build without explicit owner authorisation.

The immediate priority is a reliable, downloadable PW.7 build and preventing this recurring pattern of failure.

---
## The owner's addition (26 Dec 2026, 12:34; it replaces section 3's local M2 Max build)
"I do not want to install development software, compilers or self-hosted runners on my MacBook. Continue using GitHub-hosted runners." Targeted macOS preflight testing to be
implemented; compiler and dependency caching improved; no unnecessary universal builds during debugging; native functionality validated before the DMG is packaged; compiled binaries
reused wherever possible; full diagnostic evidence kept when a test fails. "Do not require any additional software installation or technical setup from me. My involvement should be
limited to approving builds, installing the DMG and carrying out studio acceptance tests."
