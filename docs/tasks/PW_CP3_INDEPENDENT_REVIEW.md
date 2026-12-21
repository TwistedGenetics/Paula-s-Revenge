# PAULA'S REVENGE — CHECKPOINT 3 INDEPENDENT REVIEW

Checkpoint 3 is provisionally accepted as development progress.

Continue the complete approved Production Workflow Programme.
Do not restart development, repeat completed investigations or wait
for approval of routine engineering decisions.

## 1. Adaptive FX controls

Accept the implemented Option B expandable modulation workspace
for continued development.

Retain:
- Adaptive control sizes.
- All graphs and envelopes.
- EXPAND and return to effect controls.
- Selected modulation tabs and parameter values.
- Responsive POLAR layouts.

Native validation and final owner acceptance remain outstanding.

## 2. Visual delay compensation (VDC)

Provisionally accept the sample-clock-based architecture.

Before final integration, verify:

- Actual CoreAudio and ASIO output latency.
- Whether the reported device latency already includes buffering.
- No double compensation of device buffers.
- Behaviour when plugin latency dynamically changes.
- Playback, stop, seek, looping and tempo changes.
- Audio device and sample-rate changes.
- Manual calibration accuracy and persistence.
- Synchronisation of all relevant playback indicators.

Preserve the separation between scheduling position and audible
position.

Do not alter audio rendering simply to correct visual timing.

## 3. Live instrument audition

Ensure consistent behaviour across:
- Sample instruments.
- Built-in synthesizers.
- Hosted plugin instruments.
- Computer keyboard input.
- External MIDI input.

The default audition path should follow the selected track's
effects, mixer routing and assigned subgroup.

Check that DIRECT AUDITION behaves consistently across instrument
types. The current implementation appears to apply the direct
routing selection primarily to sample voices.

Where hosted plugin architecture prevents genuinely independent
audition routing, document the limitation and propose a safe
solution rather than duplicating plugin processors.

Also verify:

- Changing the selected track while holding a note.
- Selecting a muted or soloed track.
- Sustained notes and release tails.
- No duplicated audio paths.
- No unexpected changes to ongoing sequencer playback.
- Sample browser preview remains independent.

## 4. Mixer routing architecture

Provisionally accept the isolated routing prototype as development
progress, not final production acceptance.

Before production integration, validate:

- Eight mixer subgroups.
- Eight mixer insert slots, including master.
- Four instrument insert slots.
- Stable automation and modulation target identifiers.
- One primary output destination per channel.
- Selectable pre/post-fader sends.
- Circular routing prevention.
- PDC at every summing point.
- Nested groups and return routing.
- Mute, solo, meters and automation.
- Backward compatibility with existing projects.

Additional routing graph lifecycle checks:

- Repeated graph publication while playback is stopped.
- Repeated publication when the audio device is disconnected.
- Bounded memory retention without audio-thread acknowledgements.
- Monotonically increasing graph versions.
- Safe shutdown and audio-device restart.
- No audio-thread allocation, deallocation or blocking locks.
- Sanitizer validation with planted failing controls.

Submit the completed architecture and evidence for independent
review before production integration.

## 5. STUDIO, PERFORMANCE and DIAGNOSTIC modes

Continue implementation under owner decision D16.

STUDIO:
- Full plugin delay compensation.
- Accurate audible-position visual synchronisation.

PERFORMANCE:
- Minimise live playing and monitoring latency.
- Keep sequenced tracks aligned.
- Optional high-latency plugin bypass with user consent.
- Restore previous plugin states when leaving the mode.
- Clearly display effective live playing latency.
- Recommend appropriate audio buffer settings.

DIAGNOSTIC:
- Scheduling position versus audible position.
- Individual plugin latency.
- Instrument, track, subgroup, return and master latency.
- Audio-device latency.
- Visual calibration.
- Buffer size, processing time and audio deadline misses.

Do not silently change the sound or bypass effects.

## 6. Continue all approved development

Continue with:

- Ordered modulator-to-modulator routing (D8).
- Detection and prevention of modulation cycles.
- Stable track identities and undoable track reordering.
- Non-destructive bounce and resampling (D4).
- Five distinct instrument activity states.
- Remaining PW01–PW12 work packages.
- All outstanding original PDF requirements and D1–D16 decisions.

Maintain all 56 non-blank numbered PDF requirements in the
production workflow register.

## 7. Appearance programme — strictly deferred

POLAR remains the ONLY active GUI development target until
Beta 3.1, Beta 4, Beta 5 and Beta 6 are complete.

Do not implement the deferred appearance programme now.

The following future designs remain approved:

- POLAR Modern.
- POLAR Heritage.
- DARK III SILVER Modern.
- DARK III SILVER Heritage.
- DARK III GRAPHITE Modern.
- DARK III GRAPHITE Heritage.

Colour customisation, DARK III modernisation and redundant skin
retirement must wait until the deferred appearance phase.

The approved interactive concepts and specifications are in:

docs/design/deferred-appearance/

Do not remove existing skins or alter Heritage DSP.

## 8. Validation and development efficiency

- Preserve all 152 Heritage reference renders.
- Preserve previously accepted functionality.
- Retain and expand regression coverage.
- Separate Linux validation from native validation.
- Do not mark owner-reported issues resolved before owner testing.
- Correct STATUS.md's stale GUI test count: Checkpoint 3 achieved
  1757/1757, not 1753/1753.
- Keep the roadmap, engineering registers and checkpoint reports
  updated.
- Record genuinely significant architecture decisions for
  independent review.
- No unnecessary interruptions.
- No paid GitHub Actions builds.
- No merge to main.
- No unrelated production changes.

Continue development continuously.

Prepare Checkpoint 4 with the implementation status, test evidence,
remaining risks and updated requirement-by-requirement progress.