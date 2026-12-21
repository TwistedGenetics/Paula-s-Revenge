PAULA’S REVENGE — CHECKPOINT 13 INDEPENDENT REVIEW

1. Checkpoint acceptance

Checkpoint 13 is provisionally accepted.

The independent review acknowledges:

* Rapid routing transition protection.
* Deterministic transition capacity management.
* Improved linked modulation timing.
* Track reordering and undo/redo.
* Preservation of Paula channel assignments.
* Group stem export.
* PDC-aware bounce through nested mixer groups.
* Preservation of existing project compatibility.

Current Linux regression baseline:

* GUI: 1,807/1,807.
* CTest: 41/41 following the successful clean rerun.
* Production workflow: 116/116.
* Heritage reference renders: 152/152.

Record this review in the repository.

2. Owner decision — NEW-062 automation timing

Approve Option B.

Correct automation timing for newly created songs.

Existing projects must retain their original automation timing unless the owner explicitly enables the correction.

Requirements:

* Store the timing behaviour in the project.
* Clearly identify legacy and corrected timing modes.
* Never silently change existing projects.
* Provide an undoable opt-in where appropriate.
* Document compatibility implications.
* Test automation across tracker ticks, rows, pattern boundaries, tempo changes, transport jumps and offline rendering.
* Verify that legacy projects retain their existing playback.

Implement this in the next development checkpoint rather than introducing an unvalidated change into the Checkpoint 13 native build.

3. Consolidated macOS test build

Approve the proposed Checkpoint 13 Mac-only validation build, subject to confirming that it remains within the owner’s available GitHub Actions budget.

Proposed version:

1.01.0-beta.3.1-pw.1

Proposed integration branch:

integration/pw-cp13-mac

Use the reviewed Checkpoint 13 source baseline, with only the necessary test configuration and packaging changes.

Estimated build duration: 35–45 minutes.

Before triggering:

* Confirm remaining available build allowance.
* Confirm the estimated cost.
* Preserve the existing Mac R3 fallback.
* Do not proceed if the available budget is insufficient or cannot be confirmed.

No Windows build or additional packaging retry is authorised.

4. Optimised native test coverage

The independent source review has established that most of the six additional engine test suites repeat tests already executed by engine.all.

Avoid unnecessary duplicate testing.

Run:

* All 19 mandatory engine-labelled suites.
* All 13 existing profiling suites.
* The complete native GUI suite.
* Native Apple AU and VST3 validation.
* Project compatibility and file robustness tests.
* All new Checkpoint 1–13 engine regressions contained within engine.all.
* The additional testLatencyOverLimit test.

Ensure testLatencyOverLimit is explicitly executed, either by adding it to engine.all or by providing a dedicated lightweight test entry.

Do not rerun entire engine suites solely to duplicate tests already covered.

Defer the standalone DSP-Lab suites:

* lab.smoke
* lab.calibrate
* lab.gate

Retain these for final release validation.

Report actual coverage and distinguish mandatory passing tests from diagnostic profiling results.

5. Mac build delivery

On successful native validation, provide:

* Direct downloadable DMG artifact link.
* Build version.
* Source commit identifier.
* SHA-256 checksum.
* Complete native regression results.
* Actual build duration and cost where available.
* Owner testing checklist.
* Known limitations.
* Mac R3 fallback link.

Do not present a failed or incomplete native build as an accepted release.

6. Continue the remaining production workflow

Continue in the approved single development stream.

Priority 1 — Complete bounce and resampling

Finish all three approved bounce modes A, B and C.

Include:

* Appropriate instrument EQ, FX and plugin state handling.
* Non-destructive bounce.
* Replace-in-place scope checking where explicitly selected.
* Track and group selection.
* Normalisation options.
* Output format options.
* PDC-aware rendering.
* Preservation of effects tails.
* Multi-lane and rendered audio export.

Ensure exported track, group, return and master stems are clearly identified so users do not accidentally duplicate audio when importing them into another DAW.

Provide the POLAR proof of concept before final GUI integration.

Priority 2 — Automation timing

Implement and validate the approved NEW-062 Option B correction.

Priority 3 — Remaining workflow requirements

Continue:

* EQ A/B comparison and named presets.
* Instrument MONO/POLY.
* Note-triggered FX envelopes.
* Instrument volume after EQ and FX.
* Instrument-based solo.
* Non-destructive note muting.
* Triplet editing and per-track grids.
* Fill operations.
* Section jumping and pattern switching.
* Multi-position clone in place.
* Instrument-column editing.
* Keyboard shortcuts and focus corrections.
* REPLACE INSTRUMENT — KEEP SETTINGS.
* Twisted Drum Lab.
* BUGS & REQUESTS reporting.
* Configurable storage locations.
* COLLECT ALL & SAVE.
* Cloud project folders and independently editable song notes.
* All remaining approved PDF requirements.

Maintain the existing dependency order where required.

7. Appearance programme — deferred

POLAR remains the sole active GUI development target.

Do not begin Dark III Graphite, Dark III Silver, Heritage and non-Heritage presentation variants, colour customisation or redundant skin retirement.

These remain deferred until after the main Beta 3.1, Beta 4, Beta 5 and Beta 6 stages.

Preserve Heritage DSP.

8. Engineering governance

* Maintain a single development stream.
* No parallel development agents.
* Preserve CHOPPAGE.
* Preserve legacy playback and project compatibility.
* Preserve verified project backups.
* Preserve all previously approved owner decisions.
* Retain all 57 PDF positions, including blank item 19.
* No merge to main.
* No additional unapproved paid builds.
* No unrelated DSP changes.
* Never classify Linux validation as native acceptance.

9. Reporting

Update the roadmap, STATUS.md, Production Workflow Register and engineering registers.

Checkpoint 14 must include:

* Native Mac build results, where authorised and completed.
* Automation timing correction results.
* Bounce and resampling progress.
* Screenshots and relevant proof of concepts.
* Full regression evidence.
* Updated requirement-by-requirement progress.
* Outstanding risks.
* Remaining development tasks.
* Any genuinely necessary owner decisions.

Continue development without unnecessary interruptions.