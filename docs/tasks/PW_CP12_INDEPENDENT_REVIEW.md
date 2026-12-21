PAULA’S REVENGE — CHECKPOINT 12 INDEPENDENT REVIEW AND CONTINUATION

1. CHECKPOINT 12 ACCEPTANCE

Checkpoint 12 is provisionally accepted.

The independent review acknowledges:

- Improved routing and latency transitions.
- Preservation of group effect tails.
- Corrected meter history and visual synchronisation.
- Modulator-to-modulator routing.
- Modulator parameter automation.
- Circular modulation prevention.
- Right-click modulation assignments.
- Native macOS validation preparation.

Current Linux validation baseline:

- GUI: 1,806/1,806.
- Engine suites: 41/41.
- Production workflow: 115/115.
- Heritage reference renders: 152/152.
- Routing transition scenarios: 11/11.
- Impulse tests: 392.
- Meter history comparisons: 2,240/2,240.

Record this independent review in the repository.

2. OWNER DECISIONS

Decision 1 — Audio transitions

Approve the defined transition behaviour in MIXER_TRANSITIONS.md, subject to the additional stress testing below.

Preserve smooth crossfades, legitimate effect tails and predictable latency transitions.

Decision 2 — Native macOS build

Prepare one consolidated macOS validation build.

Do not trigger the build until the owner explicitly approves the estimated cost and confirms permission to proceed.

Preserve the Mac R3 downloadable fallback.

Decision 3 — Modulator links

Approve modulation of continuous parameters, including:

- Rate.
- Depth.
- Phase.
- Envelope parameters.
- Compatible continuous controls.
- Individual modulation route amounts.

Exclude discrete switches, mode selections and dropdown choices from modulator-to-modulator routing.

3. ADDITIONAL ENGINEERING VALIDATION

A. Rapid routing and latency transitions

The independent source review identified that XLine supports four overlapping taps before dropping the oldest.

Test:

- Rapid repeated routing changes.
- Consecutive undo and redo operations.
- Repeated plugin latency changes.
- Multiple simultaneous group routing changes.
- Performance mode transitions.
- Changes occurring before earlier crossfades finish.
- High-latency plugins with audio still in flight.

Verify that transition capacity exhaustion cannot silently introduce stale audio, duplicated audio or unexpected discontinuities.

Provide deterministic overflow behaviour and diagnostic reporting.

Pre-initialise any transition lookup tables outside the audio thread.

Maintain bounded memory use and avoid audio-thread allocations, blocking locks and object destruction.

B. Modulation buffer consistency

The current D8 tests use processing block sizes divisible by 32.

Extend validation to include:

- Irregular processing block lengths.
- Tracker row and tick boundaries.
- Variable host buffer sizes.
- 44.1, 48 and 96 kHz.
- Automation events within processing blocks.
- Linked LFOs, envelopes and modulation amounts.

Compare actual rendered audio as well as internal modulation values.

Verify that linked modulation timing does not depend unnecessarily on how the host partitions its audio blocks.

Document any acceptable numerical or control-rate tolerances.

Preserve the existing bit-identical behaviour of songs that do not use modulator links.

4. CONTINUE THE APPROVED ROADMAP

Once the additional checks have been addressed, continue development without unnecessary interruptions.

PRIORITY 1 — TRACK REORDERING

Implement intuitive drag-and-drop track reordering.

Preserve all associated references:

- Pattern notes and commands.
- Track names.
- Mixer settings.
- Group destinations.
- FX instance identities.
- Automation.
- Modulation.
- Sidechain assignments.
- MIDI assignments.
- Mute and solo states.
- Track-specific editing settings.

Track reordering must be non-destructive, undoable and redoable.

Moving a track visually must not alter the musical content or unintentionally change its sound or routing.

PRIORITY 2 — BOUNCE AND RESAMPLING

Implement all previously approved bounce and export options.

Include:

- Non-destructive bounce.
- New instrument creation without automatically changing the sequencer.
- Multi-lane export.
- Rendered audio export.
- Track and group rendering.
- PDC-aware rendering.
- Correct effect tails.
- Accurate start and end boundaries.
- Clear options for included mixer processing.
- Preservation of original samples and project data.

Test bounce output against the equivalent live playback.

PRIORITY 3 — REMAINING PRODUCTION WORKFLOW

Continue the remaining approved requirements:

- EQ A/B comparison and named presets.
- Instrument MONO/POLY.
- Note-triggered FX envelopes.
- Instrument volume after EQ and FX.
- Instrument-based solo.
- Non-destructive note muting.
- Triplets and per-track grids.
- Fill operations.
- Section jumping.
- Quantised and immediate pattern switching.
- Multiple-position clone in place.
- Instrument-column editing.
- Keyboard shortcut inventory.
- Keyboard focus corrections.
- REPLACE INSTRUMENT — KEEP SETTINGS.
- Twisted Drum Lab.
- BUGS & REQUESTS reporting, screenshots and ZIP export.
- Configurable storage locations.
- COLLECT ALL & SAVE.
- Cloud-compatible project folders.
- Independently editable song notes.
- Remaining original PDF requirements.

Retain all owner decisions D1–D16 and subsequent approvals.

5. NATIVE MAC VALIDATION PREPARATION

Maintain the existing native validation checklist and extend it to include:

- Rapid routing transition stress tests.
- Irregular processing block modulation tests.
- Actual third-party plugin latency changes.
- Native CPU and memory measurements.
- Audio dropout detection.
- Real-world production projects.
- MIDI and laptop keyboard playing latency.

Ensure the native build runs the intended regression coverage. Distinguish the 41-suite full CTest run from the smaller engine-labelled subset.

When ready, present:

- Proposed source commit.
- Estimated build cost.
- Expected downloadable artifacts.
- Automated test coverage.
- Owner test checklist.

Await explicit owner approval before triggering the build.

6. APPEARANCE PROGRAMME — DEFERRED

POLAR remains the only active GUI development target.

Do not begin:

- Dark III Graphite.
- Dark III Silver.
- Heritage presentation variants.
- Non-Heritage presentation variants.
- Application colour customisation.
- Retirement of redundant skins.

Keep the appearance programme scheduled after Beta 3.1, Beta 4, Beta 5 and Beta 6, before release candidate preparation.

Preserve existing Heritage DSP.

7. ENGINEERING GOVERNANCE

- Single development stream.
- No parallel development agents.
- Preserve CHOPPAGE.
- Preserve legacy playback.
- Preserve existing project compatibility.
- Preserve verified project backups.
- Preserve Mac R3 as the downloadable fallback.
- No merge to main.
- No unapproved paid builds.
- No unrelated DSP changes.
- Retain deterministic regression tests and planted failure controls.
- Retain all 57 original PDF positions, including blank item 19.
- Never classify Linux results as native validation or owner acceptance.

8. CHECKPOINT 13 REPORTING

Update:

- ROADMAP.md.
- STATUS.md.
- Production Workflow Register.
- Engineering defect and feature registers.
- Relevant documentation.

Provide:

- Results of the two additional engineering checks.
- Completed roadmap features.
- Commit identifiers.
- Screenshots where applicable.
- Full regression results.
- Audio and performance measurements.
- Project compatibility results.
- Updated requirement-by-requirement progress.
- Outstanding risks.
- Remaining development stages.
- Native build readiness and estimated cost.
- Any genuinely necessary owner decisions.

Continue through the approved programme without unnecessary interruptions.