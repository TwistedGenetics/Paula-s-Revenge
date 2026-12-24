# PW.5 build failure review and rebuild authorisation (owner, 24 Dec 2026)

Received in chat on 24 Dec 2026, after run 51568794160 failed its macOS engine gate (NEW-069). Recorded word for word.
The consolidated build authorisation of 09:14 that same day is summarised in docs/engineering/PW5_MODV4_BUILD_REPORT.md's
opening; its full text arrived in a chat session that ran out of context, so only that summary is kept here.

---

PAULA — PW.5 BUILD FAILURE REVIEW AND REBUILD AUTHORISATION
ChatGPT has independently reviewed failed Mac build `51568794160`, issue NEW-069, the reproduction evidence and the proposed test correction.
1. Engineering decision — approve option A
Approve the proposed test-only correction in `NEW069_PROPOSED_TEST_CORRECTION.diff`.
The measured −156 dBFS residue is attributable to floating-point rounding within the band-limited sample voice path.
Requirements:

* Apply the −140 dBFS tolerance only to the affected band-limited sample voice path.
* Retain exact-zero requirements for track faders, master faders and instrument bus output.
* Verify that the corrected test still rejects a genuine residual signal above the permitted threshold.
* Do not modify the production audio engine.
* Do not change heritage DSP behaviour.
* Do not disable any regression tests.

2. Preflight before rebuilding
Verify the correction using both:

* Linux GCC.
* Clang with FMA contraction enabled, reproducing the Apple compiler behaviour.

Check for other inappropriate exact-zero floating-point assertions introduced by the new gain smoothing and modulation work. Do not relax unrelated acceptance thresholds.
Report any genuine defects separately.
3. Prevent repeated native build failures
Where the application has compiled successfully, arrange for independent native diagnostic and GUI checks to run even if another test gate fails, where technically practical.
This is for diagnostic completeness only.
Do not weaken release gates or present a failed candidate as validated.
Record Clang/FMA preflight testing as a permanent engineering requirement for future Paula audio-engine changes.
4. Replacement build authorisation
The owner authorises ONE replacement Mac-only PW.5 build following successful preflight.
Retain the complete existing candidate:

* PW.5 studio corrections.
* Modulation V4 packages A–D.
* Approved M-5 default POLAR interface.
* Floating VST/AU editors.
* Additional keyboard shortcuts.
* Note muting.
* Selected-note triplets.
* Bugs & Requests reporting.
* NEW-066, NEW-067 and NEW-068 corrections.

Do not introduce additional features or unrelated refactoring.
Preserve PW.3 and PW.4 as fallbacks.
Run all native engine, profile, GUI, real VST/AU and packaging gates.
Produce the DMG and provide the GitHub Actions artifact link, exact source commit and complete test results.
If a gate fails, collect all available independent diagnostic evidence before reporting the failure.
No further routine approval is required before this authorised replacement build.
Proceed immediately.
