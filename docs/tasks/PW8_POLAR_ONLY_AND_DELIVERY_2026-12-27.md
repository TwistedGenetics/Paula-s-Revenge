PAULA PW.8 — POLAR-ONLY OWNER DECISION AND DELIVERY RECOVERY

1. Permanent owner decision

The owner has decided that Twisted Tracker will have one definitive application interface: POLAR.

All previous approvals concerning the continued development, alignment and maintenance of alternative application skins are superseded.

From this point forward:

* POLAR is the sole supported application theme.
* Remove the ability to select alternative application skins.
* Remove alternative skins from the active application in a controlled cleanup.
* Do not develop or visually align any other application skin.
* Existing saved skin preferences must safely fall back to POLAR.
* Existing songs, instruments, settings and audio behaviour must remain compatible.

The approved POLAR designs are unchanged. No additional visual redesign is authorised.

2. Preserve legacy instrument designs

Before removing legacy skin code, identify and archive the original visual designs of the built-in synthesizers and instruments.

Preserve:

* Relevant source code.
* Original artwork and graphical assets.
* Screenshots.
* Layout references.
* A documented Git commit containing the original implementations.

The owner may later introduce an instrument-level appearance option:

* POLAR: Modern unified instrument interface.
* HERITAGE: Original hardware-inspired instrument appearance.

This is a future feature, not part of PW.8.

The surrounding application, mixer, modulation dock, sequencer and navigation will always remain POLAR.

Do not confuse visual skins with audio engines.

All existing synthesizers, effects, Paula audio models, A1200 and Akai behaviour, DSP algorithms and project compatibility must be retained.

3. PW.8 delivery takes priority

Do not undertake a large-scale skin architecture refactor before delivering PW.8.

For the immediate build:

* Make POLAR the only selectable application theme.
* Retain the existing underlying alternative-skin implementation temporarily where removing it would introduce unnecessary risk.
* Remove or hide obsolete skin-selection controls appropriately.
* Verify the fallback from old saved skin preferences.
* Freeze the POLAR appearance.

Permanent removal of unused skin implementation code will follow as a separate, controlled cleanup after PW.8 studio acceptance.

4. Latest Mac preflight failure

ChatGPT independently reviewed run 52112416239, which reported 2355/2363 passes.

Seven failures were associated with the test window exceeding the virtual runner’s available display area.

The eighth failure was a MUTATOR 4K rendering benchmark:

* Measured: 46.2 ms.
* Threshold: 43.9 ms.
* POLAR: 29.0 ms.

The MUTATOR performance failure is no longer relevant to the POLAR-only studio-testing candidate.

NEW-093

Retain and validate the correction in 5492540, which calculates test window scaling from the actual constrained window dimensions.

Confirm that:

* All intended controls are within the visible display.
* Mouse coordinates are accurate.
* The seven previously failed functional tests pass.
* Negative controls detect incorrect scaling.
* No legitimate application interaction is bypassed.
* No test window is artificially elevated to conceal a product defect.

NEW-094

Record the MUTATOR performance result honestly.

Classify it as outside the acceptance scope of the POLAR-only beta. Do not change the benchmark threshold or claim that the original test passed.

Retain the evidence for the legacy archive.

Do not spend further development time optimising MUTATOR or other retired application skins.

5. Revised permanent validation policy

Update CLAUDE.md, GOVERNANCE.md, BUILD_RELIABILITY.md and relevant roadmap documentation.

Use three validation levels.

Level 1 — Studio beta

Mandatory delivery requirements:

* Successful compilation.
* Application launch.
* Audio engine and DSP regression tests.
* Project safety and compatibility.
* Save, restore and export integrity.
* AU/VST hosting.
* POLAR functional and layout validation.
* Newly implemented feature validation.
* Build identity and dependency verification.
* Signing and DMG integrity.
* No unresolved critical application crashes or data-loss defects.

Extended benchmarks and non-critical observations must be reported and independently classified. They must not automatically prevent a studio-testing delivery when evidence supports a documented exception approved by the owner.

Level 2 — Release candidate

Additional requirements:

* Extended stress testing.
* Performance validation.
* Platform-specific compatibility.
* Supported display configurations.
* Wider regression testing.
* Closure or explicit acceptance of outstanding release-relevant defects.

Level 3 — Production release

Complete mandatory release validation.

No unresolved critical defects, unexplained test failures or undocumented exceptions.

The revised policy is not permission to ignore genuine application faults or weaken functional tests.

Do not require expensive validation of retired application themes.

6. Build efficiency

The repeated build failures must not continue.

Retain the existing PW.7 reliability safeguards.

Before another paid Mac run:

* Complete inexpensive static and Linux validation.
* Verify native test geometry against actual constrained dimensions.
* Confirm previous failure mechanisms are covered.
* Separate mandatory POLAR beta checks from extended diagnostics.
* Reuse compatible compiler caches and build outputs wherever safe.
* Confirm that the build workflow cannot accept an incomplete mandatory test run.

Do not introduce another elaborate testing framework.

The owner does not authorise installing development tools on his MacBook Pro.

7. Owner authorisation

The owner authorises:

1. The immediate POLAR-only interface restriction.
2. Preservation and archiving of legacy visual references.
3. The revised build validation policy.
4. The targeted NEW-093 correction and validation.
5. Exclusion of the retired MUTATOR benchmark from POLAR beta acceptance, with its original failure documented.
6. Inexpensive pre-build validation.
7. One replacement GitHub-hosted Apple Silicon preflight.
8. One verified PW.8 delivery build following successful mandatory validation.

Proceed continuously through successful stages without returning for routine approvals.

If a mandatory gate fails, stop, preserve evidence and report the specific problem. Do not start uncontrolled retries.

8. Delivery requirements

Return:

* PW.8 version and source commit.
* Verified Mac DMG download.
* SHA-256 checksum.
* Application launch confirmation.
* Mandatory native validation results.
* Any documented beta limitations.
* A concise owner studio checklist covering new and corrected functionality only.

Retain PW.7 as the fallback.

Do not merge to main or publish a production release.

9. Scope freeze

No additional roadmap features, modulation redesign, mixer redesign, synth redesign or unrelated refactoring before delivery.

The priority is to put a reliable, usable POLAR-only PW.8 application into the owner’s hands.

Proceed now.