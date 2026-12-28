PAULA PW.9 — AUTHORISED RECOVERY AND DELIVERY

Following ChatGPT’s independent review of commit b07d669 and failed Mac preflight run 52283409038, the owner authorises the following continuation.

1. Failure classification — NEW-098

The Mac compilation succeeded.

The full native GUI suite passed 2,395 of 2,396 checks. The same failed screenshot comparison was also reported in the isolated test suite.

The failure concerns the pixel-for-pixel restoration of original POLAR while dynamic interface content can change independently:

* Spectrum analyser.
* Radio station loading status.
* Plug-in scanning status.

The evidence strongly suggests a test fixture defect rather than a production application defect.

Retain the existing test-only correction, subject to the following requirements.

2. Correct the visual validation

* Use deterministic radio and plug-in fixtures.
* Ensure the spectrum analyser has reached a stable test state.
* Verify that the fixture remains stable before performing the comparison.
* Retain exact colour restoration checks against controlled content.
* Retain geometry, readability and functional checks.
* Include a negative control proving that a genuinely incorrect colour restoration is detected.
* Do not weaken validation of the actual POLAR colour scheme.

Uncontrolled live screenshots should be diagnostic evidence, not a delivery-blocking pixel comparison.

Do not introduce another testing framework.

3. Permanent testing policy

Update the existing BUILD_RELIABILITY.md and CLAUDE.md with the following principle:

Automated tests must distinguish actual product defects from environmental variation and nondeterministic interface content.

Mandatory delivery gates should include:

* Compilation.
* Application launch.
* Crashes and memory safety.
* Audio engine correctness.
* Project integrity and compatibility.
* Core functional regressions.
* Genuine interface defects.

Changing live meters, spectrum displays, loading messages, scan progress and similar dynamic content must not independently fail a static screenshot comparison.

Maintain meaningful testing without unnecessarily obstructing studio delivery.

4. Preserve the completed PW.9 corrections

Retain:

* E01 — Project compatibility backups.
* E02 — Sample copying and independent effect identities.
* E03 — POLAR colour readability.
* PB-034 — Serum AU parameter notification and preset-loading optimisation.
* All previously approved PW.9 functionality.

The Serum correction remains pending real-world owner verification. Do not claim that Serum has been fully tested.

No further production code changes unless a genuine delivery-blocking defect is discovered.

5. Owner authorisation

The owner authorises:

1. The targeted NEW-098 test correction and inexpensive validation.
2. One replacement Apple Silicon Mac preflight.
3. One final Mac delivery build automatically following successful preflight.
4. DMG verification and artifact publication.

Do not return for routine approval between successful stages.

Do not launch uncontrolled retries if a mandatory gate fails.

Reuse compatible caches and established successful infrastructure. Do not require development software installation on the owner’s Mac.

6. Scope freeze

Do not undertake further development of:

* POLAR layouts.
* Modulation.
* Mixer.
* Instruments or effects.
* Drum Lab.
* Per-track rhythmic grids.
* Other roadmap features.
* Build infrastructure redesign.

The immediate priority is delivering PW.9.

7. Delivery requirements

Return:

* PW.9 version and source commit.
* Native preflight results.
* Verified application launch.
* Verified DMG and direct download link.
* SHA-256 checksum.
* Any unresolved limitations.
* A short owner studio checklist focused on new functionality and outstanding defects, particularly Serum AU preset loading.

Do not merge to main or publish a production release.

We have experienced too many failed delivery attempts caused by test infrastructure and environmental assumptions.

Keep this correction proportionate. Preserve genuine quality safeguards, eliminate unreliable acceptance criteria and deliver a usable PW.9 build.

Proceed now.