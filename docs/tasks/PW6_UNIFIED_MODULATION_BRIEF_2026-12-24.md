# PAULA'S REVENGE — PW.6
## Unified Modulation, POLAR Navigation and Owner Studio Corrections

### 1. Authorisation and development scope

Jamie has approved the unified modulation proof of concept, including the permanent POLAR navigation bar.

Begin or continue implementation immediately on the PW.6 development branch.

The owner is continuing acceptance testing of build `1.01.0-beta.3.1-pw.5` / `1032bd0`.

This document supersedes previous PW.6 modulation instructions wherever they conflict.

Continue development without unnecessary approval checkpoints.

**Do not trigger a paid Mac build, merge to the production branch or release a DMG without separate owner authorisation.**

### 2. Approved visual reference

Use `Paula_POLAR_Unified_Modulation_POC.html` as the binding visual and interaction reference.

Read and interact with the HTML before implementing the interface. Preserve it in the repository's design documentation alongside the owner-approved screenshots.

The prototype is a design reference, not a complete replacement application. Retain all existing production controls, DSP functionality, keyboard shortcuts, transport functionality and POLAR styling.

Do not invent alternative layouts.

The updated mixer-bank and triggering requirements in this document take precedence over the prototype's earlier mixer architecture.

---

## PART A — UNIFIED MODULATION SYSTEM

### 3. One consistent modulation system

Replace the currently confusing coexistence of multiple user-facing modulation interfaces with one coherent system.

Every modulation bank contains:

- 8 standard LFOs.
- 4 drawable LFOs.
- 8 envelopes.

Total: 20 modulation sources per bank.

Every bank uses precisely the same visual component, mapping controls, depth adjustment behaviour, source configuration and destination presentation.

The bank's identity must always be clearly displayed.

Do not create different operating methods for instruments, effects, mixer channels or hosted plug-ins.

### 4. Instrument modulation architecture

Every instrument has an independent modulation bank.

The instrument's bank is shared across:

- Instrument EDIT.
- PARAMS.
- Compatible sample controls.
- Built-in synthesis controls.
- Hosted AU/VST instrument parameters.
- Filter and utility controls.
- Instrument EQ.
- FX slots 1–4.
- Hosted AU/VST instrument effects.

A single LFO may simultaneously control several parameters throughout the instrument's signal chain.

For example:

- LFO 1 → synth cutoff: +40%.
- LFO 1 → resonance: +15%.
- LFO 1 → delay feedback: −25%.
- LFO 1 → modulation effect mix: +10%.

Each destination has its own independent signed depth.

Switching between EDIT, PARAMS and FX must retain the same bank, source settings and assignments.

Different instruments have independent banks.

Do not introduce unrestricted cross-instrument modulation destination routing in this release.

### 5. Independent mixer-channel modulation architecture

**This section supersedes the earlier mixer-wide bank and independent mixer-insert bank proposals.**

Every mixer signal-processing channel or bus must have its own independent modulation bank:

- Each individual tracker mixer track.
- Each of the eight subgroups.
- Send A return.
- Send B return.
- Master channel.

Each bank contains the same 8 standard LFOs, 4 drawn LFOs and 8 envelopes.

The channel's bank is shared across its compatible controls:

- Gain and volume fader.
- Pan or balance.
- Send levels.
- Channel EQ.
- Compatible built-in insert FX parameters.
- Hosted AU/VST insert parameters.
- Other compatible continuous signal-processing controls.

Opening an insert effect belonging to a mixer channel displays that channel's modulation bank, not a separate insert-only bank.

Multiple instruments routed to the same mixer track retain their individual modulation banks. The mixer track's own bank processes the combined channel signal.

The same principle applies to subgroups, returns and master.

The modulation button on the mixer opens the modulation dock at the bottom of the mixer. Selecting a mixer strip selects its corresponding bank.

The channel name and identity must always be visible in the dock.

Closing modulation restores the normal full-height mixer and fader travel.

Do not change previously approved routing rules, subgroup assignments or pre/post-fader send behaviour.

---

## PART B — MODULATION SOURCES

### 6. Standard LFOs

Provide eight standard LFOs per bank.

Include established and compatible waveform options:

- Sine.
- Triangle.
- Saw up.
- Saw down.
- Square.
- Other existing supported shapes.

Provide:

- Frequency/rate.
- Tempo sync.
- Phase.
- Bipolar/unipolar operation.
- Trigger mode.
- Bypass.
- Preview.
- Clear live activity indication.

### 7. Four dedicated drawable LFOs

Implement four dedicated drawn LFOs, inspired by the usability of graphical LFO editors in modern DAWs, while retaining Paula's POLAR visual identity.

Required features:

- Graphical curve editor.
- Add and remove points.
- Drag points horizontally and vertically.
- Freehand drawing.
- Linear interpolation.
- Smooth interpolation.
- Reset curve.
- Rate control.
- Tempo sync.
- Trigger mode.
- Phase.
- Polarity.
- Live animated position indicator.
- Save/reopen persistence.
- Undo/redo.

Drawn LFOs must behave identically to standard LFOs when assigning destinations and adjusting depth.

Do not implement them as a separate incompatible modulation engine.

### 8. Independent LFO rate and trigger settings

All eight standard LFOs and four drawn LFOs must support independent RATE MODE and TRIGGER MODE controls.

#### Rate modes

**HZ**

- Frequency expressed in Hertz.
- Independent of song BPM.

**SYNC**

- Frequency follows the current song tempo.
- Standard musical divisions.
- Dotted divisions.
- Triplet divisions.
- Multi-bar divisions.

#### Trigger modes

**FREE**

- Runs continuously.
- Does not restart on note events.
- Supports both Hertz and tempo-synchronised operation.

**SONG**

- Phase follows the song position.
- Seeking, jumping and looping must behave predictably.
- Define and test the supported Hertz and tempo-synchronised behaviour.

**TRACK**

- Retriggered by notes on the associated or explicitly selected tracker channel.

**INSTRUMENT**

- Retriggered by notes from an explicitly selected instrument.

**MANUAL**

- Retriggered by a dedicated manual trigger control.

Provide clear trigger source selection wherever applicable.

A key requirement is:

**SYNC + FREE + 1/4 = a continuously running quarter-note-rate LFO that does not retrigger when notes are played.**

Do not incorrectly bind tempo synchronisation to note retriggering.

For mixer subgroups, returns and master channels, allow the owner to explicitly select the triggering tracker channel or instrument.

Example: notes from the kick instrument can retrigger a drawn LFO controlling a bass subgroup's gain.

This is an intentional trigger relationship, not uncontrolled cross-instrument parameter routing.

Define retrigger behaviour for simultaneous notes, repeated notes, note-offs, transport changes and polyphonic playback. Avoid unpredictable restarts.

### 9. Envelopes

Provide eight envelopes per bank.

Include editable graphical envelope stages:

- Delay.
- Attack.
- Hold.
- Decay.
- Sustain.
- Release.

Support appropriate curve shaping where compatible with the existing engine.

Provide selectable note and manual triggering, including:

- Notes on the associated or selected tracker channel.
- Notes from a specified instrument.
- Manual trigger.

Define gate and release behaviour for overlapping notes and polyphonic instruments.

Display envelope activity and actual progression clearly.

Maintain independent source settings and destination depths.

---

## PART C — ASSIGNMENT AND VISUAL FEEDBACK

### 10. Universal drag-and-drop and right-click mapping

Support two equally valid assignment methods throughout Paula:

1. Drag a modulator source tab onto a compatible parameter.
2. Right-click the parameter and select the modulation source.

Support built-in instruments, effects, EQ, mixer faders, pan controls, send levels, utility controls and exposed hosted plug-in parameters.

All compatible continuous parameters should be available.

For incompatible, stepped or read-only parameters, explain the restriction clearly rather than silently failing.

Prevent duplicate source/destination pairs.

Keep compatible modulation-to-modulator assignments, including modulation of rate, depth and envelope parameters. Reject cyclic routing.

### 11. Destination depth adjustment

Implement the approved thick modulation rings around rotary controls.

Behaviour:

- Drag dial centre: adjust base value.
- Drag coloured outer modulation ring: adjust modulation depth.
- Right-click dial: inspect and manage assignments.
- Hover: display source and signed depth.
- Fine adjustment using the established modifier where applicable.

Use a generous mouse hit area.

The ring must visibly represent the actual modulation range.

Distinguish positive and negative modulation.

Animate a clearly visible current-value marker without overwriting the stored base parameter value.

Provide equivalent modulation-range handles for faders and horizontal sliders.

When multiple modulators affect a parameter, the user must be able to select which source's depth is being adjusted.

Every mapped parameter must clearly display its source and signed amount.

The dock's destination list may provide secondary depth controls, but these must be clearly labelled per destination.

Do not present one ambiguous global amount slider.

### 12. Route removal

Removing a route must immediately stop that route's contribution to the parameter.

Do not:

- Require removing or reloading the plug-in.
- Clear unrelated assignments.
- Reset the base parameter arbitrarily.
- Leave stale runtime modulation writes.
- Delete sources required by other destinations.

Removing one of several assignments must preserve the remaining assignments and legitimate automation.

Provide individual enable/bypass, inversion and removal where applicable.

---

## PART D — AU/VST HOSTING AND AUTOMATION

### 13. Floating plug-in editors

Third-party AU/VST native editors remain floating.

Remove attach/detach controls from the normal workflow.

Retain native editor functionality, position persistence, focus handling and plug-in lifetime safety.

Do not alter or imitate vendor-native plug-in interfaces.

Correct the reported black-screen issue occurring when minimising a floating plug-in.

### 14. Five assignable hosted parameter dials

Provide five assignable Paula dials for each hosted plug-in instance.

These must appear as shown in the approved concept.

Learning process:

1. Right-click an assignable dial or select LEARN.
2. Move a parameter in the native floating plug-in.
3. Paula identifies the exposed parameter.
4. Paula names the assigned dial using the actual parameter identity.
5. Display the correct units and current value.
6. Assign modulation using drag-and-drop or right-click.
7. Adjust depth using the modulation ring.

Assigned controls must be editable and reassignable.

Use stable plug-in parameter identifiers, not unreliable names or changing indices alone.

The full searchable list of exposed plug-in parameters remains available on demand.

Hide the enormous parameter list by default.

Do not limit modulation to five total parameters per plug-in; the five dials are convenient assignable controls.

### 15. Sequencer automation

All compatible hosted and built-in parameters must be mappable to the existing sequencer automation system.

Right-click a parameter or assignable dial and choose AUTOMATE.

Open or create the corresponding automation lane.

Provide clear visual feedback showing that a parameter has an automation assignment.

Distinguish:

- Base parameter value.
- Sequencer automation.
- LFO/envelope modulation.
- Live effective parameter value.

Do not assume that Paula can add graphical indicators or intercept context menus within every vendor's native editor.

Paula's own assignable dials and exposed parameter controls must provide that information.

---

## PART E — PROJECT MODULATION MATRIX

### 16. Global MODULATION page

Add a permanent MODULATION button beside MIXER and HOME.

The button opens the project-wide editable modulation matrix.

Automatically enumerate all active modulation banks.

If five instruments contain assignments, show five instrument groups. If nine contain assignments, show nine.

Mixer tracks, groups, sends and master have separately identifiable groups.

Include:

- Bank identity.
- Source name.
- Complete destination identity.
- Instrument/channel name.
- Plug-in name and FX slot where applicable.
- Signed amount.
- Polarity.
- Enable/bypass.
- Live activity.
- Navigation directly to the actual destination.
- Add and remove operations.
- Search and filtering.
- Expandable/collapsible groups.

Source settings and trigger configuration must be accessible and editable.

Retain disabled existing assignments in the matrix.

Do not populate the overview with unused empty banks unnecessarily.

This is an editable matrix, not a read-only text summary.

Legacy assignments must also be visible and manageable.

---

## PART F — POLAR INTERFACE AND NAVIGATION

### 17. Fixed modulation dock

Use the approved modulation panel layout:

- Eight standard LFO tabs.
- Four drawn LFO tabs.
- Eight envelope tabs.
- Shared graphical source editor.
- Source settings area.
- Destination list.
- Preview.
- Matrix access.

The dock must be consistent across all supported pages.

Display it at the bottom of:

- PARAMS.
- Built-in synth EDIT.
- AU/VST synth EDIT.
- Instrument FX.
- Track insert FX.
- Subgroup insert FX.
- Send A/B FX.
- Master FX.

Keep the established instrument and effect interface above it.

Do not show the block, sequence and instrument browser panels alongside the focused editor contrary to the approved design.

On the mixer, the bottom panel is explicitly opened and closed using the modulation button.

Opening the mixer modulation panel selects the current mixer channel's independent bank.

### 18. Permanent navigation bar

The owner has explicitly approved adding the prototype's navigation bar to the actual application.

Provide permanent direct navigation to:

- PARAMS
- BUILT-IN EDIT
- AU/VST EDIT
- INSTR FX
- GROUPS
- TRACK FX
- GROUP FX
- SEND A FX
- SEND B FX
- MASTER FX

Place a quick instrument selector on the right.

Requirements:

- Visible throughout POLAR.
- Current page highlighted.
- Retain selected instrument, mixer track, subgroup and effect slot.
- Switch pages without changing instrument settings.
- Do not silently select a different instrument merely to open a view.
- Grey out unavailable navigation actions.
- Do not interrupt playback.
- Retain existing shortcuts and transport.
- Keep the bottom toolbar.
- Use a compact height that preserves working space.
- Support smaller MacBook displays without clipping.

Do not include prototype-only labels or demonstration actions.

---

## PART G — PW.5 OWNER STUDIO DEFECTS

### 19. MOD-01 — Modulation continues after removal

The owner removed a legacy modulation assignment affecting FabFilter Pro-L 2 CHANNEL LINK RELEASE.

The dial continued moving.

Clearing through the insert workflow stopped it.

Investigate the actual cause, including potential stale runtime assignments, duplicate routes, other modulation sources or automation writes.

Do not misidentify the parameter as the main limiter RELEASE control.

Verify individual route removal against real hosted plug-ins.

### 20. MOD-02 — Hidden legacy assignments

The new hosted parameter interface does not consistently show legacy modulation sources or permit their removal.

Ensure every active assignment is discoverable, identifiable and manageable through the unified interface.

The existence of a legacy compatibility engine is not permission to retain a separate confusing normal workflow.

### 21. MOD-03 — Thin modulation rings and missing animation

Correct the owner's reported problems with:

- Very thin modulation bands.
- Difficult mouse-depth adjustment.
- Insufficient live movement.
- Missing source and amount identification.

Implement the approved thicker rings and visible animated markers.

### 22. MOD-04 — Hosted synth mapping workflow

The owner can map hosted synth parameters but cannot easily modulate them or send them to sequencer automation.

Implement the approved assignable control and automation workflow throughout AU/VST instruments and effects.

### 23. UI-01 — Floating plug-in black screen

PW.5 test 20: remembering window position passed, but minimising a plug-in causes a black screen.

Reproduce and correct this.

Test minimising, restoring, closing, reopening and application focus.

Retain previously working plug-in window position persistence.

### 24. UI-02 — Unwanted hosted parameter display

The owner does not want the huge exposed parameter list behind the native plug-in window in the normal workflow.

Use the approved hosted page with five assignable controls, unified dock and searchable parameter list available on demand.

### 25. UI-03 — Missing automation reference

PW.5 test 23: sequencer automation works, but the owner reports no clear visual reference indicating the automated parameter.

Provide accurate indicators on Paula's parameter controls, assigned dials and automation interface.

### 26. AUDIO-01 — Master meter discrepancy

PW.5 test 28 passed independent MONITOR volume operation, but the owner reports that the mixer and top-bar VU meters do not match.

Investigate the actual signal taps, meter scaling, integration and ballistics.

Both master-output displays should represent the correct post-master, pre-monitor output.

MONITOR remains a separate downstream listening gain.

Changing MONITOR must not alter:

- Master channel signal.
- Master-output metering.
- Exported or flattened audio.
- Offline renders.

Do not regress the owner-passed volume smoothing and monitor-silence behaviour.

---

## PART H — ENGINEERING REQUIREMENTS

### 27. Compatibility and reliability

Reuse the existing working DSP and modulation processing architecture wherever practical.

Do not unnecessarily rewrite the engine.

Preserve older project sound and state.

Legacy modulation routes must remain discoverable and active where valid.

Where legacy routes cannot be safely converted to the new bank model, retain their original behaviour and expose them through the unified management interface.

Never silently discard or duplicate existing routes.

Use stable identifiers for banks, sources, destinations and plug-in parameters.

Preserve save/reopen, undo/redo, instrument and effect copying, replacement and deletion semantics.

Prevent stale references when an instrument or plug-in is removed or replaced.

Avoid excessive processing for unused modulators.

Maintain real-time thread safety. Do not allocate memory, acquire unsafe locks or perform UI work on the audio thread.

Verify performance in large projects and at supported sample rates and buffer sizes.

### 28. Required regression coverage

Test and demonstrate:

1. Independent instrument banks.
2. Shared instrument bank across EDIT, PARAMS and FX.
3. Independent mixer-channel banks.
4. Shared mixer-channel bank across its controls and insert FX.
5. All 20 modulation sources.
6. Standard LFO Hertz operation.
7. Tempo-synchronised free-running LFO operation.
8. Song-position synchronisation.
9. Track-note retriggering.
10. Specified-instrument retriggering.
11. Manual triggering.
12. Envelope note and release behaviour.
13. Drawn LFO editing and persistence.
14. Independent signed destination depths.
15. Multiple modulation sources on one parameter.
16. Drag-and-drop assignment.
17. Right-click assignment.
18. Modulation ring interaction.
19. Accurate live feedback.
20. Individual route removal during playback.
21. Legacy assignment compatibility.
22. Hosted plug-in parameter learning.
23. Five assignable hosted dials.
24. Hosted sequencer automation.
25. Editable project matrix.
26. Source and destination navigation.
27. Mixer modulation expand/collapse and full fader travel.
28. Permanent navigation bar and preserved context.
29. Floating plug-in minimising and restoring.
30. Monitor-independent master metering and rendering.
31. Undo/redo.
32. Existing and newly saved project compatibility.

Test the interactions at normal and smaller display sizes.

Provide real screenshots of the implemented pages for comparison against the approved visual reference.

Automated/simulated tests do not substitute for real native plug-in behaviour or audio verification.

### 29. Final PW.5 owner results

(Replaces the provisional results, as directed by docs/tasks/PW6_CONTINUATION_AUTHORISATION_2026-12-24.md s2.)

Build `1.01.0-beta.3.1-pw.5` / `1032bd0`; MacBook Pro M2 Max, POLAR, 256-sample buffer:

- 30 PASS: 15, 19-23, 27-41, 43, 45-52.
- 2 FAIL: 42 and 44.
- 1 SKIP: 26.
- 19 DEFERRED TO PW.6: 01-14, 16-18, 24-25.
- No remaining untested items within the PW.5 continuation scope.

Earlier reported defects are preserved even where the corresponding functional test passed.

### 30. Delivery and development discipline

Continue on a single development stream.

No speculative redesigns.

No unnecessary approval interruptions for matters already decided.

Commit coherent implementation changes and update the roadmap and relevant engineering documentation.

On completion, supply:

- Implementation summary.
- Files changed.
- Regression results.
- Remaining limitations.
- Screenshots matching the approved proof of concept.
- Any unresolved compatibility or migration issues.

Stop at the independent ChatGPT engineering and visual review gate.

Incorporate the owner's remaining PW.5 studio feedback before preparing the next complete build.

**No paid Mac build, release or production merge is authorised by this prompt.**

The acceptance criterion is a genuinely intuitive and consistent modulation workflow that matches the approved concept, not merely passing automated tests.
