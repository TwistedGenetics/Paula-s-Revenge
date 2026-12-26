# PW.7: authorised build recovery and delivery (owner, after ChatGPT's independent review; 26 Dec 2026, 13:01)

PAULA PW.7 — AUTHORISED BUILD RECOVERY AND DELIVERY

The owner authorises this continuation following ChatGPT’s independent engineering review.

The priority is now to deliver a working, downloadable macOS DMG. Repeated build failures, unnecessary approval cycles and wasted development time are unacceptable.

1. Engineering review corrections

ChatGPT has reviewed the latest PW.7 corrections and identified two remaining weaknesses.

A. Prevent stale executable testing

In the Mac preflight workflow, an unsuccessful compilation of the previous window implementation must not result in testing an existing or stale executable.

* Ensure the executable under test corresponds to the intended source revision.
* If the historical implementation fails to compile, report that historical reproduction as unavailable.
* Do not classify an ordinary test failure, timeout or compilation failure as reproduction of the original crash.
* Historical reproduction is diagnostic evidence, not a requirement that the corrected implementation must fail.
* The corrected implementation must pass the required native checks.

B. Strengthen revision integrity

The current source comparison does not cover every relevant build dependency.

Extend the preflight-to-delivery integrity gate to cover all build-relevant files, including:

* Source and tests.
* Build scripts and packaging scripts.
* GitHub Actions workflows.
* CMake configuration.
* Third-party dependencies and dependency declarations.
* Application resources.

Only explicitly identified, non-build-affecting documentation changes may be excluded.

The delivered application must correspond to the revision that passed preflight.

2. Mac build infrastructure

The owner does not authorise installing or reinstalling development software on his MacBook Pro M2 Max.

Use GitHub-hosted Apple Silicon macOS runners.

* Reuse compatible dependency and compiler caches.
* Avoid unnecessary dependency rebuilds.
* Run targeted native tests before expensive packaging stages.
* Retain complete failure logs and crash reports.
* Stop early when a mandatory prerequisite fails.

The owner’s MacBook is for studio acceptance testing, not development infrastructure.

3. Authorised execution

The owner authorises the following as one continuous operation:

1. Implement the two engineering corrections above.
2. Complete inexpensive static and Linux verification.
3. Run one GitHub-hosted Apple Silicon Mac preflight.
4. Review the preflight results against the mandatory acceptance criteria.
5. If all mandatory checks pass, proceed directly to one macOS release-candidate build and DMG packaging run.
6. Verify the resulting DMG and publish the downloadable test artifact.

Do not pause between successful stages to request further routine approval.

If a mandatory gate fails, stop before delivery, preserve evidence and report the actual cause. Do not automatically start repeated full builds.

This authorisation does not permit merging to main, publishing a production release or bypassing a failed mandatory gate.

4. Mandatory Mac verification

Verify:

* Floating AU/VST window stability.
* Repeated window opening, closing, minimising and restoration.
* Corrected window lifecycle behaviour.
* Native GUI test execution.
* Detection of failed, missing and zero-check test sections.
* Signed application verification.
* DMG integrity and mountability.
* Correct Apple Silicon executable architecture.
* Application launch from the packaged application.
* Project compatibility checks.

Where a historical crash cannot be reproduced, report this accurately. Do not claim its root cause has been conclusively established.

5. Scope freeze

Do not undertake any additional:

* POLAR redesign.
* Modulation changes.
* Mixer changes.
* Synthesiser or effect changes.
* Roadmap development.
* Feature additions.
* Unrelated refactoring.

Preserve all previously approved PW.7 designs and functionality.

6. Permanent build reliability rules

Record the following in CLAUDE.md and enforce them through the build pipeline wherever practical:

* Never report an unverified build as successful.
* Never interpret missing tests as passing tests.
* Never test stale executables.
* Never package a different build-relevant revision from the verified candidate.
* Run inexpensive checks before expensive native builds.
* Preserve complete diagnostic evidence.
* Do not repeatedly retry unexplained failures.
* Do not require the owner to install development tools as a workaround for CI failures.

7. Final delivery report

Return:

* Build version.
* Exact source commit.
* Mac preflight results.
* Native test results.
* DMG verification results.
* Direct downloadable DMG or GitHub artifact link.
* Build duration and billable minutes where available.
* Any remaining known limitations.
* A focused owner studio acceptance checklist.

The objective is a verified, downloadable PW.7 build, not another development report without a usable application.

Proceed now.