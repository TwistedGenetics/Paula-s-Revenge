PAULA’S REVENGE — CHECKPOINT 11 INDEPENDENT REVIEW AND CONTINUATION

1. Independent review outcome

Checkpoint 11 is provisionally accepted.

The independent review acknowledges the implementation of all 13 mixer development stages, including:

* Eight FX inserts per track, group, return and master.
* Four instrument FX inserts.
* Adaptive POLAR mixer layouts.
* Nested group routing.
* DAW-style mute and solo.
* Shared metering.
* Plugin delay compensation through the routing graph.
* Visual delay compensation.
* STUDIO, PERFORMANCE and DIAGNOSTIC modes.
* Persistent effect identities.
* Backwards-compatible project format handling.

Current Linux validation baseline:

* GUI: 1,797/1,797.
* Production workflow: 106/106.
* Engine suites: 41/41.
* Heritage reference renders: 152/152.

Native macOS and Windows validation remains outstanding.

Record this review in the repository.

2. Mandatory targeted engineering corrections

Before progressing further, investigate and correct the following two findings.

A. Routing and latency transitions during playback

The new compensation buffer architecture handles routing being enabled or disabled and mixer resets.

However, the source review identifies additional risks when a routing destination changes while the routing graph remains active.

Review:

* Mixer.cpp.
* Mixer.h.
* DelayLine.h.
* CompLine.
* Routing graph state transitions.

Test the following during continuous playback:

* Track moving between groups.
* Track moving between a group and master.
* Group moving between parent groups.
* Nested group restructuring.
* Plugin latency increasing.
* Plugin latency decreasing.
* Plugin insertion, removal and replacement.
* Performance mode entering and leaving.
* Undo and redo of routing changes.
* Changes while compensation buffers contain audio.
* Groups becoming unfed while their effect tails remain active.

The current latency-change test examines alignment before and after the transition but does not fully assess the intervening audio.

Capture and analyse the complete transition without discarding intervening samples.

Requirements:

* No unintended duplication of audio.
* No stale buffered audio leaking into an unrelated destination.
* No unexpected missing audio.
* No avoidable clicks or discontinuities.
* Preserve legitimate reverb and delay tails.
* Define and document unavoidable transition behaviour.
* No audio-thread allocations, blocking locks or object destruction.

Use uniquely identifiable impulses, continuous test tones and planted failure controls.

Do not introduce unnecessary latency or change established legacy playback.

B. Meter synchronisation during latency changes

Review Player::meterSpan and the stamped meter-history implementation.

The backward history scan can terminate based on the compensation offset of a newer history entry. Older entries may have greater offsets following a latency reduction.

Investigate whether valid older meter entries can consequently be missed.

Ensure the shared metering system remains correct during:

* Increasing and decreasing plugin latency.
* Routing changes.
* Group insert changes.
* Performance mode transitions.
* Transport seeks, stops and loops.
* Changes to device buffer size.

Use deterministic test signals and compare the meter’s timing against the actual rendered audio.

Both the tracker and mixer meters must remain consistent and correctly aligned with audible playback.

Add regression tests for both independent review findings.

3. Continue the approved programme

Once the two targeted findings have been addressed, continue development in a single stream.

Do not stop unnecessarily for further approval.

Priority 1 — D8 modulation architecture

Implement:

* Modulator-to-modulator routing.
* Support for all 32 modulators.
* Compatible parameter modulation, including depth, rate and envelope parameters.
* Deterministic evaluation order.
* Circular modulation prevention.
* Right-click modulation assignment.
* Automation of compatible modulation parameters.
* Stable modulation identities.
* Save, reopen, undo and redo.
* Visual modulation indicators.

Preserve existing modulation behaviour and project compatibility.

Priority 2 — Track reordering

Implement intuitive drag-and-drop track reordering.

All associated references must move correctly, including:

* Notes and pattern data.
* Track names.
* Mixer settings.
* Routing destinations.
* FX and automation.
* Modulation.
* Mute and solo states.
* MIDI assignments.
* Track-specific editing settings.

The operation must be undoable and must not change playback simply because a track has moved visually.

Priority 3 — Bounce and resampling

Implement all approved bounce modes and export options.

Include:

* Non-destructive rendering.
* Creation of new instruments without automatically changing the sequencer, as approved.
* Multi-lane export.
* Rendered audio export.
* Correct handling of routed tracks and groups.
* FX tails.
* PDC-aware rendering.
* Accurate sample boundaries.
* Preservation of the original project.

Document clearly which mixer processing is included in each bounce mode.

Priority 4 — Remaining approved workflow features

Continue with:

* EQ A/B comparison and named presets.
* Instrument MONO/POLY with configurable playback and auditioning behaviour.
* Note-triggered FX envelopes.
* Instrument volume after instrument EQ and FX.
* Instrument-based solo.
* Triplet editing and per-track grids.
* Non-destructive note muting.
* Fill operations.
* Section jumping and quantised switching.
* Multi-position clone in place.
* Instrument-column editing.
* Keyboard shortcut and focus audit.
* REPLACE INSTRUMENT — KEEP SETTINGS.
* Twisted Drum Lab.
* BUGS & REQUESTS reporting with images and ZIP export.
* Configurable storage locations.
* COLLECT ALL & SAVE.
* Cloud project folders and independently editable song notes.

Follow the approved roadmap and existing dependency order where appropriate.

Retain every original numbered PDF requirement and all owner decisions D1–D16.

4. Native build preparation

Prepare for a future consolidated macOS validation build, but do not initiate it without owner approval.

The upcoming native validation must cover:

* CoreAudio device latency accuracy.
* Visual and audible playback synchronisation.
* External MIDI and laptop keyboard auditioning.
* STUDIO and PERFORMANCE modes.
* Third-party plugin latency changes.
* Mixer routing transitions.
* Native GUI layout.
* CPU performance across multiple buffer sizes and sample rates.
* Project compatibility.
* Real filesystem permission and backup failure scenarios.

Prepare a practical owner test checklist.

Preserve the existing downloadable Mac R3 fallback.

5. Appearance programme — deferred

POLAR remains the sole active GUI development target.

Do not begin:

* Dark III Graphite.
* Dark III Silver.
* Heritage and non-Heritage variants.
* Application colour customisation.
* Retirement of redundant skins.

These remain scheduled after the main Beta 3.1, Beta 4, Beta 5 and Beta 6 development stages, before release candidate preparation.

Preserve the existing skins and Heritage DSP.

6. Engineering governance

* Continue in one development stream.
* Do not use parallel development agents.
* Preserve CHOPPAGE.
* Preserve existing approved functionality.
* Preserve legacy playback and project compatibility.
* Maintain byte-verified project backups.
* Do not merge to main.
* Do not initiate paid GitHub Actions builds.
* Do not make unrelated DSP changes.
* Retain deterministic regression testing and planted failure controls.
* Keep all 57 PDF positions, with item 19 blank.
* Never classify Linux validation as native or owner acceptance.

7. Checkpoint 12 reporting

Update the roadmap, STATUS.md, production workflow register and engineering registers.

Provide:

* Results of both targeted engineering corrections.
* Source code changes and commit identifiers.
* Complete audio transition measurements.
* Regression evidence.
* Screenshots of new functionality.
* Project compatibility results.
* Updated requirement-by-requirement progress.
* Outstanding risks.
* Remaining development stages.
* Any genuinely necessary owner decisions.

Continue working through the approved programme without unnecessary interruptions.