# PAULA'S REVENGE — PRODUCTION WORKFLOW CHECKPOINT 2 REVIEW

Continue the complete approved programme.

Checkpoint 2 is provisionally accepted as development progress.
Native validation and final owner acceptance remain outstanding.

## 1. Adaptive FX controls — approve Option B

Allow the modulation section to expand to occupy the FX workspace
when additional space is required.

Requirements:
- Provide an obvious way to return to the main effect controls.
- Retain the currently selected modulation tab and effect.
- Keep all graphs, envelopes, controls and values accessible.
- Correct the missing LFO graph in the smaller-window proposal.
- Preserve responsive POLAR styling.
- Use available space intelligently.
- Where sufficient space exists, allow effect controls and
  modulation controls to appear together.
- Do not reset or change parameter values when switching views.

Repeat the complete layout validation after implementation.

## 2. Visual delay compensation — approved direction

Proceed with the visual compensation architecture for
development and validation.

Correct both:
- Plugin compensation causing the display to run ahead.
- The additional one-tick display lead.

Keep scheduling position and audible position separate.

Requirements:
- Sample-clock-based timestamps.
- Correct pattern playhead, arrangement position, playback clock
  and relevant instrument activity indicators.
- No changes to audio rendering solely for visual compensation.
- No double compensation of device latency, meters or exports.
- Correct behaviour across playback, stop, seek, loop,
  tempo changes and changes in plugin latency.
- Size the timestamp history for maximum supported latency.
- Handle timestamp overflow and transport discontinuities.
- Validate the actual audio device latency natively.
- Provide manual visual calibration.

## 3. Live instrument audition

Make sample instruments and plugin instruments consistent.

When playing an instrument from the computer keyboard or MIDI:
- Route it through the currently selected track's effects and
  assigned mixer group by default.
- Provide a selectable DIRECT AUDITION option.
- Preserve direct sample-browser preview functionality.
- Make the selected audition routing obvious.
- Prevent duplicate audio paths.
- Preserve compatibility with existing songs.

## 4. PERFORMANCE mode

Proceed with a low-latency monitoring design.

STUDIO:
- Full plugin delay compensation.
- Compensated visual playback position.

PERFORMANCE:
- Minimise live monitoring latency where technically possible.
- Preserve alignment of existing sequenced tracks.
- Provide an optional bypass of high-latency plugins.
- Do not automatically alter the sound without consent.
- Restore previous plugin states when leaving the mode.
- Make effective latency visible.
- Offer suitable audio buffer settings, rather than forcing
  the smallest buffer and risking dropouts.

DIAGNOSTIC:
- Show scheduling and audible positions.
- Report plugin, track, group and master latency.
- Report device latency and visual calibration.

## 5. Mixer routing and FX slot identities

Approve the proposed stable identifier architecture.

Requirements:
- Preserve every existing automation and modulation target.
- Eight mixer insert slots.
- Four instrument insert slots.
- Eight mixer subgroups.
- One primary output destination per channel.
- Selectable pre/post-fader sends.
- Prevent circular routing.
- Retain PDC across groups, returns and master.
- Ensure safe audio-thread ownership and lifetime of routing graphs.

Develop and validate an isolated routing prototype before
production integration.

## 6. Modulator-to-modulator routing

Use ordered evaluation with dependency checking and cycle
prevention, rather than an unconditional one-audio-block delay.

- Reject circular modulation connections.
- Support compatible rate, depth, envelope and other parameters.
- Preserve existing modulation behaviour.
- Verify consistency across audio buffer sizes.
- Retain the approved 32-modulator capacity.

This requirement belongs to owner decision D8, not D11.

## 7. Track reordering

Approve Option A — display order with stable track identities.

The displayed order must remain consistent across:
- Sequencer.
- Mixer.
- Arranger.
- Track selection.
- Automation and modulation interfaces.
- Track naming and routing.

Playback must remain unchanged.
Reordering must be undoable and saved reliably.

## 8. Bounce and resampling

Preserve owner decision D4.

Creating a bounced instrument must not automatically mute,
replace or alter the original sequencer notes.

Any destructive or in-place replacement must be a separate,
explicitly selected operation with undo.

## 9. Instrument activity indicators

Keep the following states distinct:
- Selected instrument.
- Used anywhere in the song.
- Used in the current block.
- Triggered.
- Currently sounding.

A note-on counter alone is insufficient to represent an
instrument that is currently sounding.

## 10. Continue remaining work

Continue all PW01-PW12 work packages.

Retain every original PDF item and all D1-D16 decisions.
Preserve previously approved functionality and heritage DSP.

Do not stop for routine engineering decisions.

Submit genuinely significant audio architecture and song-format
changes for independent review before production integration.

Do not trigger paid GitHub Actions builds or merge to main.

Prepare the next consolidated candidate and update the roadmap,
engineering registers and checkpoint report.