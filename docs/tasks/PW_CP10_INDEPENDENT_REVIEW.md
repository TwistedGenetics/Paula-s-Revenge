PAULA’S REVENGE — CHECKPOINT 10 INDEPENDENT REVIEW

1. Review outcome

Checkpoints 9 and 10 are provisionally accepted as development progress.

The independent review acknowledges:

* Eight nested mixer subgroups.
* Single primary output destinations.
* Routing cycle prevention.
* Dedicated POLAR GROUPS page.
* Pre/post-fader sends.
* Bit-identical legacy playback on the tested Linux configuration.
* FX clipboard isolation between projects.
* Hardened FXID validation.
* Correct automation and modulation binding.
* Byte-for-byte project backup verification.
* Audio lock measurements below 0.5 ms for the tested operations.

Current validation baseline:

* GUI: 1,794/1,794.
* Production workflow: 103/103.
* Engine suites: 41/41.
* Heritage reference renders: 152/152.

Native macOS and Windows validation remains outstanding.

Record this independent review in the repository.

2. Continue mixer implementation

Continue from Checkpoint 10 on pw/programme, following the approved 13-stage mixer implementation sequence.

Complete stages 6–13:

* Stage 6: Expanded FX inserts.
* Stage 7: Complete nested group routing integration.
* Stage 8: Complete pre/post-fader send integration.
* Stage 9: Mute and solo behaviour.
* Stage 10: Shared metering.
* Stage 11: Full PDC and VDC.
* Stage 12: Automation and modulation compatibility.
* Stage 13: Persistence, undo and performance validation.

Stages 7 and 8 already have foundational implementations. Extend and validate those implementations rather than duplicating work.

FX expansion

Implement:

* Eight inserts per mixer track.
* Eight inserts per group.
* Eight master inserts.
* Four inserts per instrument.
* Adaptive POLAR layouts.
* Compact or expandable access at smaller window sizes.
* Existing FX clipboard functionality.
* Persistent FX instance identities.
* Automation and modulation indicators.

Test every supported built-in effect and plugin slot.

Provide screenshots at multiple supported resolutions, including 1440 × 940 and 2560 × 1440.

Group mute and solo

Implement conventional DAW-style behaviour.

* Soloing a group makes its contributing tracks audible.
* Soloing an individual track preserves its required downstream routing.
* Nested groups behave correctly.
* Relevant returns remain available.
* Explicit mute and solo interactions are documented.
* No duplicated primary audio paths.

Produce and test a complete mute/solo interaction matrix.

Shared metering

Use a consistent metering architecture throughout the application.

* Track and corresponding mixer meters must agree when representing the same measurement point.
* Group, return and master meters must represent their correct signal stages.
* Account for mute, solo, fader positions and routing.
* Align visual metering with audible playback where applicable.

3. Complete PDC and VDC

This remains a major engineering priority.

Implement deterministic plugin delay compensation across the complete production routing graph, including:

* Instruments.
* Track inserts.
* Nested group inserts.
* Parallel signal paths.
* Pre/post-fader sends and returns.
* Master inserts.
* Built-in and external plugins.

Requirements:

* Sample-accurate alignment at every relevant summing point.
* Correct compensation following plugin insertion, removal, bypass and latency changes.
* Correct handling of transport start, stop, seek and loops.
* Safe handling of routing changes during playback.
* No duplicated or missing audio.
* Predictable management of compensation delay buffers.
* No allocation, blocking locks or object destruction on the audio thread.
* Preserve the established routing graph lifetime safeguards.

VDC must ensure that the visible playhead, tracker rows, activity indicators and relevant meters correspond to the audio actually being heard.

Distinguish scheduled playback from audible playback.

Use deterministic impulse tests, nested routing tests, parallel signal tests and planted failure controls.

4. Complete D16 operating modes

STUDIO

* Full plugin delay compensation.
* Accurate audible playback visual synchronisation.
* Prioritise correct mixing and playback alignment.

PERFORMANCE

* Minimise live keyboard and MIDI playing latency.
* Preserve sequenced track alignment.
* Offer optional bypass of high-latency plugins with user consent.
* Restore previous plugin states when leaving Performance mode.
* Display effective playing latency.
* Provide sensible audio buffer recommendations.

Do not silently change the sound or disable plugins.

DIAGNOSTIC

Extend the existing timing diagnostic page to show:

* Scheduled playback position.
* Audible playback position.
* Instrument latency.
* Track latency.
* Group latency.
* Return latency.
* Master latency.
* Plugin-reported latency.
* Compensation applied.
* Device input/output latency.
* Audio buffer size.
* Audio processing load.
* Missed deadlines and dropouts.
* Uncompensated latency.
* Manual visual timing calibration.

Avoid double-counting device latency and buffer latency. Retain native CoreAudio and ASIO verification requirements.

5. Continue the remaining production workflow programme

After the mixer and timing architecture, continue the approved sequence without unnecessary pauses.

Priorities include:

1. Modulator-to-modulator routing under D8.
2. Thirty-two modulators with cycle prevention.
3. Automation of compatible modulator parameters.
4. Undoable track reordering with all associated references preserved.
5. Non-destructive bounce and resampling modes.
6. EQ A/B comparison and named presets.
7. Instrument MONO/POLY operation.
8. Improved fill operations.
9. Triplet editing and per-track grid options.
10. Multi-lane and rendered audio export.
11. Twisted Drum Lab.
12. User-configurable storage locations.
13. COLLECT ALL & SAVE.
14. Cloud-compatible project folders and editable song notes.
15. Remaining keyboard, editing, sequencing and workflow requirements.

Retain all approved owner decisions D1–D16 and subsequent owner approvals.

Preserve all 57 original PDF positions, including blank item 19, representing 56 actual requirements.

Do not silently remove, merge away or prematurely close outstanding requirements.

6. Appearance programme — remains deferred

POLAR is the only active interface development target.

Do not begin:

* Dark III Graphite.
* Dark III Silver.
* Heritage and non-Heritage presentation variants.
* Application colour customisation.
* Retirement of redundant skins.

These remain scheduled after the main Beta 3.1, Beta 4, Beta 5 and Beta 6 development stages, before release candidate preparation.

Preserve the existing skins and Heritage DSP until the approved appearance programme begins.

7. Engineering safeguards

* Maintain a single development stream.
* No parallel agents or unnecessary duplication of work.
* Preserve CHOPPAGE.
* Preserve all previously approved functionality.
* Preserve existing project compatibility.
* Write newer project formats only when required.
* Retain verified backups before project format upgrades.
* Preserve the downloadable Mac R3 fallback.
* Do not merge to main.
* Do not initiate paid GitHub Actions builds without owner approval.
* Do not introduce unrelated DSP changes.
* Retain all independent review findings and regression tests.
* Use deterministic tests, sanitizer checks and measurable engineering evidence.

8. Roadmap and reporting

Update:

* ROADMAP.md.
* STATUS.md.
* Production Workflow Register.
* Engineering defect and feature registers.
* Relevant documentation.
* Regression test evidence.

Correct the stale UI2_TOTAL placeholder remaining in STATUS.md.

Keep implemented, partially implemented, audited, native-validated and owner-accepted statuses clearly separated.

For Checkpoint 11, provide:

* Completed work.
* Commit identifiers.
* Before-and-after screenshots where applicable.
* Full regression results.
* Audio timing measurements.
* Project compatibility results.
* Performance measurements.
* Outstanding risks.
* Exact remaining roadmap requirements.
* Any genuinely necessary owner decisions.

Continue working through the approved programme. Stop for owner input only when an unresolved decision, significant compatibility risk or required expenditure genuinely prevents safe progress.