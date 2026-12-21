PAULA’S REVENGE — CHECKPOINT 7 INDEPENDENT REVIEW

Checkpoint 7 is provisionally accepted as development progress.

Continue the complete approved Production Workflow Programme without unnecessary interruptions.

1. Owner decisions

Retain all previously approved decisions, including:

* Persistent sample source locations.
* Shared track names.
* Instrument activity indicators.
* Reused-block indicators.
* Adaptive FX controls.
* All original owner decisions D1–D16.

The four recent owner approvals have been implemented and are provisionally accepted.

2. Song format v43

Approve the tagged-chunk architecture in principle, subject to the following mandatory safeguards.

The format must:

* Preserve existing song compatibility.
* Write newer formats only when required.
* Safely skip unknown optional chunks.
* Reject unknown required chunks.
* Prevent silent loss of essential project data.

Correct the following independent review findings:

A. Truncated or damaged chunks

The current tagged-chunk reader can exit its reading loop without reporting an explicit failure when a chunk header or payload is incomplete.

Harden the reader before storing production routing information.

Test:

* Truncated headers and payloads.
* Incorrect chunk lengths and counts.
* Duplicate required chunks.
* Invalid identifiers.
* Unknown flags.
* Missing required data.
* Excessive memory allocation requests.
* Corrupted and partially synchronised cloud files.

Essential audio or routing data must never be silently discarded.

Preserve safe legacy-file recovery behaviour where appropriate, but never present incomplete routing as a valid complete project.

B. Project backup protection

If the backup of an older project fails, do not silently overwrite that project with the newer format.

Require a successful backup or a separate explicit SAVE AS operation.

Test failed copies, permission errors, unavailable storage and interrupted saves.

Preserve the older Mac R3-compatible version of the project.

3. Mixer architecture — approved direction

Proceed with the architecture described in:

docs/engineering/PW_ROUTING_INTEGRATION_PROPOSAL.md

Resolve the review questions as follows.

Decision 1 — Stable FX identifiers

Use persistent FX instance identifiers written into the project.

Do not rely solely on mutable slot numbers.

Preserve legacy slot-number mapping when loading older projects.

Automation, modulation, AUTO controls and MIDI assignments must remain attached to their intended effect when it moves.

Define and test identifier behaviour for:

* Moving effects.
* Copying and duplicating effects.
* Replacing effects.
* Removing effects.
* Empty slots with retained automation.
* Undo and redo.
* Project save and reopen.

Do not silently redirect existing automation to unrelated effects.

Decision 2 — Group solo behaviour

Approve conventional DAW-style group solo behaviour.

Soloing a group makes its contributing sources audible.

Soloing an individual track preserves the necessary downstream groups, returns and master routing.

Define an explicit mute and solo interaction table and test every relevant combination.

Decision 3 — Adaptive mixer FX slots

Approve eight FX inserts per mixer channel, including master, and four per instrument.

Use available screen space intelligently under POLAR.

* Show all eight mixer inserts when sufficient vertical space exists.
* Use compact or expandable access when space is limited.
* All slots must remain readily accessible.
* Retain right-click menus, automation indicators and modulation access.
* Preserve useful meter and fader sizes.
* Do not introduce unnecessarily small controls.

Provide before-and-after screenshots at several supported window sizes.

Decision 4 — Nested groups

Approve group-to-group routing.

Requirements:

* Eight mixer subgroups.
* One primary output destination per channel.
* Destination may be master or another valid group.
* Nested groups permitted.
* Circular routing prohibited.
* No duplicated primary audio path.
* Selectable pre/post-fader sends.
* PDC across every relevant signal path.
* Clear routing destination controls.
* Dedicated GROUPS page.

Invalid routing must be rejected with a clear explanation.

Damaged saved routing must not be silently changed and presented as correct playback.

4. Mixer implementation sequence

Implement and validate in controlled stages:

1. Persistent FX identifiers and migration tests.
2. Hardened tagged-chunk file format.
3. Routing graph integration with the legacy default routing.
4. Bit-identical legacy playback verification.
5. Eight mixer groups and GROUPS page.
6. Expanded mixer and instrument FX slots.
7. Nested group routing.
8. Pre/post-fader sends.
9. Mute and solo behaviour.
10. Shared track/mixer metering.
11. PDC and VDC through the complete routing graph.
12. Automation and modulation compatibility.
13. Save, reopen, undo and performance validation.

The appropriate stable architecture and production integration must remain independently reviewable.

Preserve the routing graph lifetime safeguards established during Checkpoints 3 and 4.

No allocation, blocking locks or object destruction on the audio thread.

5. STUDIO, PERFORMANCE and DIAGNOSTIC modes

Provisionally accept the existing read-only DIAGNOSTIC timing page.

Continue the remaining D16 implementation.

STUDIO:

* Full plugin delay compensation.
* Visual position follows audible playback.

PERFORMANCE:

* Minimise live playing latency.
* Preserve sequenced track alignment.
* Offer optional high-latency plugin bypass with user consent.
* Restore previous plugin states on exit.
* Display effective playing latency.
* Provide practical buffer suggestions.

DIAGNOSTIC:

* Scheduling and audible playback positions.
* Plugin, instrument, track, group, return and master latency.
* Device-reported latency and buffer size separately.
* Visual calibration.
* Audio processing load.
* Missed deadlines and device dropouts.
* Clear indication of uncompensated latency.

Native verification remains outstanding, particularly whether CoreAudio or ASIO already includes the device buffer in its reported latency.

No automatic changes to sound or plugin states without the user’s consent.

6. Continue the remaining approved programme

Continue independent work without waiting for every major architecture package to finish.

Maintain priority on:

* Ordered modulator-to-modulator routing, D8.
* Thirty-two modulators with cycle prevention.
* Stable, undoable track reordering.
* Non-destructive bounce and resampling, D4.
* EQ A/B comparison and named presets.
* Instrument MONO/POLY operation.
* Twisted Drum Lab.
* Project storage and COLLECT ALL & SAVE.
* Remaining PW01–PW12 requirements.

Retain every original numbered PDF requirement. There are 56 non-blank requirements, with item 19 blank.

Do not silently drop or prematurely close unfinished items.

7. Appearance programme — deferred

POLAR remains the ONLY active GUI development target.

Do not begin DARK III SILVER, DARK III GRAPHITE, Heritage presentation variants, colour customisation or redundant skin retirement.

The deferred appearance programme remains scheduled after Beta 3.1, Beta 4, Beta 5 and Beta 6, before the release candidate.

Preserve the existing skins and Heritage DSP.

8. Validation baseline

Checkpoint 7 Linux results:

* GUI: 1,788/1,788 passed.
* Engine: 41/41 passed.
* Heritage reference renders: 152/152 preserved.

Retain and extend the regression suite.

Preserve previously passing project fixtures and audio renders.

Use deterministic measurements, sanitizer checks and planted failure controls.

Do not treat Linux results as native Mac or Windows acceptance.

9. Development instructions

* Work continuously within the approved scope.
* No unnecessary interruptions.
* Preserve CHOPPAGE.
* Preserve all existing approved functionality.
* No unapproved production DSP changes.
* No unrelated architectural changes.
* No paid GitHub Actions builds.
* No merge to main.
* Maintain the roadmap and engineering registers.
* Preserve the Mac R3 downloadable fallback.

Record this review in the repository and prepare Checkpoint 8 with the implementation status, screenshots, test evidence, compatibility results and outstanding risks.