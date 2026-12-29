# PAULA: continuous development and PW.11 (Jamie, 29 December 2026, 05:02, as given)

Following ChatGPT’s review of the overnight development, I want to accelerate progress and adopt a continuous development approach, similar to Sonic Vault.

I do not want development to stop while I conduct studio testing.

1. PW.10 delivery

Complete the already authorised Apple Silicon PW.10 studio build.

Do not return to the previous exhaustive preflight and universal packaging process for routine studio builds.

While the build is running, continue independent development.

2. PW.11 — Drum Lab

Make Drum Lab the next major studio delivery priority.

Retain the approved POLAR design and all functionality already implemented on pw/drum-lab.

Complete the remaining functionality:

* Modulation and automation of lane parameters, EQ and effects.
* AU/VST3 effects on individual lanes.
* Sample loading from Finder, the sample browser and existing instruments.
* Independent lane editing and sample replacement.
* Kit and pattern management.
* Single-track pattern triggering.
* Drag-and-drop into the existing tracker.
* Conventional tracker export.
* Multitrack expansion.
* Audio bounce and stem export.
* Undo, redo and project persistence.

Use Paula’s existing engine, effects, instruments and modulation infrastructure wherever possible.

Do not introduce unnecessary duplicate systems.

Maintain the approved design exactly. Do not invent a new interface.

Complete the remaining engine and integration review before incorporating Drum Lab into PW.11.

3. Continue the remaining roadmap

Do not stop development after completing Drum Lab.

Review the outstanding approved roadmap items and continue implementing them in sensible functional packages.

Work on independent tasks in parallel where practical.

Continue exact modulation research independently, without introducing unapproved experimental DSP into production.

The independent track grid feature remains permanently cancelled. Do not spend any further time on it.

4. Timing corrections

Investigate and correct NEW-102 and NEW-103 with appropriate compatibility protection.

New projects should benefit from corrected timing behaviour. Existing projects must retain their established playback behaviour unless the owner explicitly enables the correction.

Keep any significant compatibility changes separate until independently reviewed.

5. Continuous development policy

The following working practices are now required:

* Do not stop while waiting for my studio test results.
* Do not stop after each routine engineering correction.
* Do not repeatedly request approvals already granted.
* Do not create unnecessary intermediate checkpoints.
* Do not prioritise lengthy documentation exercises over implementation.
* Keep documentation concise and current.
* Continue independent work when another task is blocked.
* Incorporate incoming studio feedback into the next consolidated build.

Only stop for genuine product design decisions, significant compatibility risks, unresolved critical defects or additional expenditure requiring authorisation.

6. Testing and delivery

Keep testing proportionate to the work undertaken.

* Use focused regression tests during development.
* Preserve existing safety and compatibility coverage.
* Avoid repeated exhaustive testing of unchanged functionality.
* Keep routine studio packaging separate from production release validation.
* Target Apple Silicon for my studio builds.
* Consolidate multiple completed features into meaningful updates.
* No development dependencies on my personal MacBook.

Do not initiate another paid build without my authorisation.

7. Next studio candidate

PW.11 should consolidate:

* Completed Drum Lab functionality.
* PW.10 studio feedback received during development.
* Approved roadmap improvements completed in the meantime.
* Compatibility-safe corrections.

Do not create unnecessary separate builds for individual features.

8. Progress reporting

Provide concise progress reports showing:

* Features implemented.
* Actual outstanding implementation work.
* Genuine blockers.
* Latest commits.
* Roadmap progress.
* Next studio build contents.

Distinguish implementation progress from time spent testing, documenting and preparing delivery.

Update CLAUDE.md and the governance documentation to reflect this continuous development approach.

I want Paula to progress at a similar pace to Sonic Vault. Continue development now without waiting for my studio testing or further routine approval.