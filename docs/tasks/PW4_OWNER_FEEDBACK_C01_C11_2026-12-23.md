# PAULA — PW.4 OWNER STUDIO FEEDBACK AND CORRECTION REQUIREMENTS

## Owner testing results

Build: `1.01.0-beta.3.1-pw.4`

- 36 PASS
- 2 FAIL
- 0 SKIP
- 0 UNTESTED
- Modulation excluded.

The two failed tests were:

- **Test 14 — Replace a sample:** The normal loading workflow must offer the choice of retaining or clearing existing instrument settings.
- **Test 36 — Keyboard focus:** Up/down arrows do not work on the BLOCK page. Delete does not work on the INSTRUMENT page.

All other tests were marked PASS, although the owner identified further audio defects and workflow improvements.

## C01 — Audio dropouts and double hits

**Priority P1**

The owner experienced intermittent audio dropouts and double hits in older, larger projects.

Investigate real-time processing deadlines, audio-thread contention, PDC, routing transitions, plugin processing, note scheduling, duplicate triggers and driver underruns.

Review existing issue NEW-064 as a possible related performance finding, without assuming it is the cause.

Reproduce and measure both symptoms. Add targeted regression tests and lightweight diagnostics.

Do not claim resolution solely because unrelated automated tests pass.

## C02 — Keyboard audition latency

**Priority P1**

The owner reports a noticeable delay between pressing a computer keyboard key and hearing the instrument, with the audio buffer set to 256 samples.

The problem becomes more noticeable in larger, older projects.

Measure device latency, plugin latency, PDC alignment, event scheduling and audio-thread contention.

Compare samples, built-in synths and VST/AU instruments in empty and complex projects.

Investigate STUDIO, PERFORMANCE and DIRECT AUDITION modes.

Correct avoidable latency without breaking song alignment, visual delay compensation or existing effects processing.

Do not simply reduce the buffer and declare the issue resolved.

## C03 — Volume zipper noise

**Priority P1**

The owner reports audible zipper noise when adjusting volume controls.

Audit:

- Instrument VOL and OUT.
- Instrument list volume.
- Track and subgroup faders.
- Send and return levels.
- Master fader.
- Monitor volume.

Implement appropriate sample-continuous gain smoothing.

Preserve intentional tracker-command behaviour and vintage audio characteristics.

Verify smooth manual changes, exact settled gain, silence at minus infinity and independence from audio buffer size.

Do not introduce allocations or blocking on the audio thread.

## C04 — Independent MONITOR volume

**Priority P1**

The owner wants the top-right MASTER volume renamed **MONITOR**.

The mixer MASTER channel must remain the actual master mix control.

Required signal flow:

Instrument VOL → Instrument EQ/FX → Instrument OUT → Mixer → Master processing and master fader → Master output → MONITOR gain → Audio device.

Requirements:

- MONITOR controls listening volume through speakers or headphones only.
- The owner must be able to mix with the master fader at 0 dB while independently adjusting listening volume.
- MONITOR must not change the actual master mix.
- Both master meters must display the post-master signal before MONITOR.
- MONITOR must not affect exports, flattening, renders, stems or bouncing.
- Full-mix exports must reflect the master fader and master processing.
- Preserve the existing processing boundaries for raw, processed and instrument/group bounces.
- Never apply master gain twice.
- MONITOR should range from silence to unity, with no additional positive gain.
- Smooth monitor adjustments.
- Do not introduce an undocumented limiter or automatic gain normalisation.
- Master overloads must still be visible even when MONITOR is turned down.

Audit existing gain storage and project compatibility before changing the architecture.

Prefer saving MONITOR as an application or audio-device preference.

Confirm exported audio is identical at different monitor settings, including silence.

## C05 — Instrument list output volume

**Priority P2**

The quick volume adjustment in the instrument list must control post-FX **OUT**, rather than pre-FX **VOL**.

The owner uses VOL for creative gain staging and bringing samples up to level before effects.

OUT is used for quickly balancing instruments during track production.

Requirements:

- Instrument list volume and EDIT/PARAMS OUT remain synchronised.
- Adjusting the instrument list volume does not change VOL.
- Clear tooltip and indication of output volume.
- Smooth adjustments.
- Undo/redo, persistence and existing automation remain correct.

## C06 — Instrument replacement confirmation

**Priority P2 — Failed test 14**

Whenever a new sample, built-in synth, VST3 or AU is loaded into an occupied instrument slot, present:

**KEEP SETTINGS & LOAD**

**CLEAR SETTINGS & LOAD**

**CANCEL**

Empty instrument slots should load normally.

KEEP SETTINGS retains compatible instrument-level settings, including VOL, OUT, envelopes, EQ, effects and compatible routing or parameter assignments.

Support all applicable sample, synth and hosted instrument replacement combinations.

Do not transfer incompatible source-specific state or silently remap plugin parameters.

Identify settings and assignments that cannot be retained.

Do not leave two sound sources active simultaneously.

Cancellation or failed loading must leave the original instrument untouched.

The replacement must be transactional and undoable in one step.

Retain the existing REPLACE – KEEP SETTINGS context-menu functionality.

## C07 — Non-contiguous block cloning

**Priority P2**

The existing contiguous multi-block cloning passed.

The owner wants to select and clone blocks from different positions rather than only adjacent positions.

Implement:

- Click selects one position.
- Shift-click selects a contiguous range.
- Cmd-click adds or removes individual positions.
- CLONE IN PLACE operates on all selected positions.

Each selected position must receive its own independent block copy.

Preserve song order and unselected blocks.

The operation must be atomic and undoable in one step, including safe handling of insufficient block capacity.

## C08 — FX command cursor advancement

**Priority P2**

Automatically advance the cursor when entering an FX command.

Example: entering C40.

1. Type C.
2. Cursor advances to the first value digit.
3. Type 4.
4. Cursor advances to the second value digit.
5. Type 0.

After completing the command, follow the normal tracker edit-step behaviour.

Apply to FX1 and FX2.

Preserve existing recording, navigation, hexadecimal input and shortcuts.

## C09 — FX column Shift selection

**Priority P2**

Shift+Up and Shift+Down must select entries in FX1 and FX2.

Selection must extend beyond the visible rows.

Match the existing instrument-number lane selection behaviour where appropriate.

Copy, paste, clear and fill operations must not modify unrelated notes, instrument numbers or the other FX column.

## C10 — Select all matching FX commands

**Priority P2**

The owner wants to select all occurrences of a particular FX command within a lane, including entries outside the visible area.

Example: the cursor is on C40 and the owner wants to highlight every Cxx volume command in that lane, regardless of the value.

Recommended context-menu action:

**SELECT ALL MATCHING FX COMMANDS**

Default scope: current block, track and FX column.

Highlight non-contiguous matching entries clearly.

Subsequent editing must not modify unrelated commands.

Preserve existing contiguous selections and undo functionality.

## C11 — Keyboard focus correction

**Priority P2 — Failed test 36**

Owner observations:

- Up/down arrows do not work on the BLOCK page.
- Delete does not work on the INSTRUMENT page.
- Other tested navigation works.

Restore intended active-page keyboard functionality.

Do not allow keyboard commands to leak through to the hidden sequencer.

Preserve appropriate safeguards for destructive instrument actions.

Extend the native keyboard tests to verify correct visible-page behaviour as well as hidden-page isolation.

## Existing engineering issues

- NEW-066: The negative-zero dB display correction already exists in `a352de9`. Retain and verify it in the next consolidated build. Do not duplicate the correction.
- NEW-065: Ordinary group mute testing passed, but the separate 8CH GRIT leakage issue remains subject to its heritage compatibility decision.
- NEW-064: Include missed audio processing deadlines in the investigation of performance problems.

## Modulation V4 and development policy

The owner has already authorised the complete Modulation V4 programme, packages A–D, without intermediate modulation builds.

Preserve its approved specification and POLAR visual references.

Do not restart completed modulation work.

Integrate C01–C11 at a safe development checkpoint and prioritise confirmed audio-engine defects.

Continue under the approved accelerated development policy.

Do not stop for routine implementation decisions or request repeated continuation prompts.

Preserve all previous roadmap requirements.

POLAR only. Alternative skins remain deferred.

Retain PW.3 and PW.4 as fallback builds.

Do not initiate another packaging build without owner authorisation.

## Required handover and documentation

Before wrapping this session:

1. Save this complete C01–C11 specification in the repository under `docs/tasks/`.
2. Record the 36/38 owner test results and both failed tests.
3. Reconcile ROADMAP.md, STATUS.md and the production workflow and issue registers.
4. Record the exact current Modulation V4 checkpoint.
5. Preserve and push completed work.
6. Identify outstanding tests, engineering decisions and uncommitted work.
7. Document the exact next development action.

After completing the handover, confirm that the full owner feedback and modulation specification are available from the repository so a fresh session can resume without missing requirements.