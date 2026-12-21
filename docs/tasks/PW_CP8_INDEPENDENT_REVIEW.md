PAULA’S REVENGE — CHECKPOINT 8 INDEPENDENT REVIEW

Checkpoint 8 is provisionally accepted as development progress.

Continue the complete approved Production Workflow Programme using a single development stream. Do not introduce parallel Claude sessions or subagents.

1. Checkpoint 8 acceptance

Provisionally accept:

* Hardened v43 tagged-chunk reader.
* Project backup protection before format upgrades.
* Persistent FX identifiers.
* Automation and modulation following moved effects.
* Preservation of automation belonging to removed effects.
* Legacy project compatibility.
* Existing POLAR FX slot workflow.

Native validation and final owner acceptance remain outstanding.

2. Additional engineering corrections

Address the following targeted findings before completing the mixer architecture.

A. FX clipboard isolation between songs

The FX clipboard must distinguish between effects cut from the current song and effects originating from another song.

Persistent effect identifiers are unique within a song, not necessarily across different songs.

Requirements:

* CUT and PASTE within the same song preserves the effect identity and associated targets.
* Pasting into a different song creates a new identity.
* Never attach unrelated automation or modulation from the destination song.
* Handle project switching, NEW SONG, reopening, undo, redo and repeated paste.
* Never accidentally reconnect orphaned targets from another project.

Include deterministic regression tests.

B. FX identity record validation

Strengthen FXID deserialisation.

Reject:

* Duplicate automation identity records.
* Missing or inconsistent identity records.
* Duplicate effect identifiers.
* Invalid slot references.
* Invalid or overflowing identifier allocations.
* Required FXID data incorrectly marked optional.
* Damaged identity mappings that could redirect automation.

Verify that deliberately changing an automation or modulation target binds it to the newly selected effect.

Preserve intentionally retained orphaned targets without activating them.

C. Backup integrity

Strengthen the existing older-project backup safeguard.

Verify the backup is identical to the original using byte comparison or a suitable content hash.

Checking file size and format version alone is insufficient.

If verification fails:

* Preserve the original.
* Abort the format-upgrading save.
* Remove incomplete temporary copies safely.
* Explain the issue clearly.
* Offer SAVE AS to another location.

Perform disk I/O and backup verification without blocking the audio thread.

Test partial copies, interrupted writes, full disks, permission failures and disconnected storage.

Retain the existing native storage validation requirement.

3. Continue the approved mixer architecture

Do not restart the completed identity and file-format work.

Continue stages 3–13 from the Checkpoint 7 review:

1. Integrate the routing graph with legacy default routing.
2. Verify bit-identical legacy playback.
3. Implement eight mixer subgroups and the GROUPS page.
4. Implement eight mixer inserts and four instrument inserts.
5. Implement nested group routing.
6. Complete pre/post-fader sends.
7. Implement conventional DAW mute and solo behaviour.
8. Unify track and mixer metering.
9. Complete PDC and VDC across the routing graph.
10. Verify automation and modulation compatibility.
11. Complete save, reopen, undo and performance validation.

Requirements:

* One primary output destination per channel.
* No duplicated primary audio path.
* Circular routing prevention.
* Persistent FX identities.
* Accurate subgroup, return and master latency.
* Responsive POLAR layouts.
* Show all eight mixer inserts where space permits.
* Expandable access at smaller sizes.
* Preserve usable faders and meters.
* Safe graph ownership and publication.
* No audio-thread allocation, blocking locks or object destruction.

Measure message-thread lock durations during identity updates and large project operations. Do not introduce audio dropouts through lengthy work performed under a shared audio lock.

4. Continue all remaining approved features

Maintain the complete PW01–PW12 programme, including:

* STUDIO, PERFORMANCE and DIAGNOSTIC modes.
* Modulator-to-modulator routing with cycle prevention.
* Stable and undoable track reordering.
* Non-destructive bounce and resampling.
* EQ A/B comparison and named presets.
* Instrument MONO/POLY and solo.
* Sequencer editing improvements.
* Triplets and per-track grids.
* Twisted Drum Lab.
* Project storage and COLLECT ALL & SAVE.
* Cloud project folders and editable notes.
* Illustrated bug reporting.
* All remaining numbered PDF requirements.

Retain all 56 non-blank PDF requirements and owner decisions D1–D16.

Do not prematurely close partially implemented items.

5. Appearance programme

POLAR remains the ONLY active GUI development target.

The following remain deferred until after Beta 3.1, Beta 4, Beta 5 and Beta 6:

* DARK III SILVER.
* DARK III GRAPHITE.
* Heritage presentation variants.
* Application colour customisation.
* Redundant skin retirement.

Do not commence this appearance work now.

6. Validation baseline

Checkpoint 8:

* Linux GUI: 1,790/1,790 passed.
* Linux engine: 41/41 passed.
* Heritage reference renders: 152/152 preserved.

Retain and extend this coverage.

Continue using deterministic tests, golden audio renders, sanitizer validation and planted failing controls.

Separate Linux development validation from native macOS and Windows acceptance.

7. Development efficiency

* Single development stream.
* No subagents.
* No unnecessary interruptions.
* No repeated completed investigations.
* No unrelated production changes.
* No unapproved DSP changes.
* Preserve CHOPPAGE.
* No paid GitHub Actions builds.
* No merge to main.
* Preserve the existing Mac R3 downloadable fallback.

Continue approved work while recording significant architectural decisions for independent review.

Update STATUS.md, ROADMAP.md, GOVERNANCE.md and the engineering registers.

Prepare Checkpoint 9 with implementation progress, test evidence, relevant POLAR screenshots, compatibility results, outstanding risks and updated requirement-by-requirement status.