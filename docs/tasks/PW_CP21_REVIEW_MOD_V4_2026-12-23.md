PAULA’S REVENGE — CP21 INDEPENDENT REVIEW AND MODULATION V4 CONTINUATION

1. Development efficiency

The owner considers the estimate of two to three weeks excessive, given the development time of the entire application to date and the considerable existing modulation, automation and plugin-hosting infrastructure.

Reassess the estimate.

* Maximise reuse of existing, proven code.
* Do not rewrite functioning DSP unnecessarily.
* Distinguish implementation time from regression testing, native compilation, packaging and review cycles.
* Estimate actual development hours for each stage.
* Identify the shortest safe route to a functional owner-testing candidate.
* Avoid unnecessary checkpoints, duplicated documentation, repeated compilation and excessive approval requests.
* Do not compromise project compatibility, audio reliability or regression testing to meet an estimate.

2. CP21 independent review

The independent review provisionally recognises the reported implementation of items 28, 29, 41, 57 and 32.

The following reported results are encouraging:

* GUI: 1877/1877.
* CTest: 41/41.
* Heritage: 152/152 unchanged.

Native and owner validation remain outstanding.

Required correction

Review the instrument-aware AUTO envelope gate implementation.

In Modulation.cpp, when the same keyboard note is reassigned to another instrument, the previous instrument’s held-key counter appears to be decremented without recomputing that instrument’s gate.

Reproduce the condition deterministically:

1. Trigger a key on instrument A.
2. Reassign the same key to instrument B.
3. Release the key.
4. Verify both instruments’ gates close appropriately and their envelopes release.
5. Include repeated notes, overlapping notes, instrument switching, STOP, all-notes-off, MONO takeover and keyboard/MIDI audition cases.
6. Review track permutation and instrument purge interactions with the new held-note bookkeeping.

Prove any defect before correction. Do not change established legacy ANY TRACK or TRACK n behaviour.

Prepare CP21 for independent review and the next authorised PW.4 Mac build. Do not start repeated speculative GitHub Actions builds.

Preserve PW.3 as the working fallback.

3. Proposed modulation decisions

Use the following independent review recommendations when revising the implementation plan. Identify any genuine remaining owner decisions before beginning production implementation.

* M-0: The complete V4 Markdown specification is reproduced below. Save it alongside the existing V4 HTML in the repository.
* M-1: Full-window EDIT and FX pages inside Paula’s main application window, not separate operating-system windows.
* M-2: One shared modulation bank per instrument initially. Do not redesign native synthesiser voice architecture unnecessarily.
* M-3: Instrument notes on any track, MIDI or computer keyboard trigger its envelopes. Release when its last held note ends.
* M-4: Preserve existing projects and existing modulation assignments. Keep them editable. Automatic conversion is deferred.
* M-5: Retire the rejected contextual modulation interface from POLAR only after the replacement is proven.
* M-6: Mixer modulation includes tracks, groups, returns, master, EQ and compatible insert parameters.
* M-7: Initially support 64 routes per bank, subject to CPU, capacity and memory validation.
* M-8: Five LFOs and four envelopes are the primary visible sources. Preserve existing follower, stepper, random, MSEG, macro and other established modulation capabilities through an appropriate advanced/legacy facility.
* M-9: Floating native VST3/AU windows, remembered positions, no Attach/Detach controls.
* M-10: Visual modulation preview while stopped, without unintended audio or changes to saved parameter values.
* M-11: Compatible VOL, OUT and PAN controls should all be eligible modulation destinations. VOL and OUT must retain their distinct gain-stage functions.

The owner must retain final authorisation of the revised implementation plan.

⸻

PAULA / POLAR — MODULATION OVERHAUL V4 SPECIFICATION

Owner-approved design direction with focused EDIT correction, 23 December 2026.

Jamie approved the V3 direction with the explicit exception that instrument and block/sequence side panels must not appear alongside the modulation editor.

This specification and its associated V4 HTML supersede V1–V3. All unrelated roadmap requirements remain in force.

4. Non-negotiable appearance contract

Keep the current POLAR synths, sample EDIT, instrument FX and main/group mixers visually unchanged except for local modulation feedback and the new dock.

Use actual native Paula pages as the visual baseline, not an invented synthesiser or mixer.

The V4 HTML embeds existing POLAR screenshots. Its EDIT proof crops the older split-view screenshot to show only the existing instrument-editor region, not the sequence, block or instrument-list panels.

This is a proof of the focused layout, not a request to crop the production interface.

The demonstration navigation, five/nine instrument-set buttons and simulated plugin controls are prototype features only. Do not implement these demonstration controls as production UI.

Focused-window rule

When opening EDIT or instrument FX:

* Use the dedicated instrument/effect editor area across the window.
* No sequencer.
* No sequence list.
* No block panel.
* No pattern grid.
* No instrument-browser sidebar.

Keep existing global transport/navigation and instrument identity/selection as appropriate.

Returning to the normal tracker restores its normal panels and state.

Sequencer automation remains a separate established sequencer page, not a co-visible section of the EDIT/FX modulation dock.

Do not change the normal tracker layout when opened independently.

The modulation dock is anchored to the bottom of the current EDIT/FX content window, above existing global controls, with all nine source tabs visible.

Preserve the existing instrument and effect control positions, visual hierarchy and styling.

On constrained window sizes, use adaptive layout or scrolling in the original control area instead of overlapping or shrinking essential controls.

Do not redesign the instruments or effects merely to accommodate the modulation dock.

The dock replaces duplicate existing contextual modulation editors only after equivalent functionality is verified. It must not replace the effects’ own DSP LFOs, envelopes or controls.

POLAR only.

5. Creative interaction

Use Serum-inspired interaction principles, not a copy of Serum’s appearance.

Mapping

On any compatible existing parameter:

RIGHT-CLICK → MAP MODULATION → LFO 1–5 / ENV 1–4

This must work on eligible dials, sliders, numeric fields, faders, EQ parameters and other controls.

Assign immediately and select/highlight the assigned source.

Allow multiple sources to target one parameter, and one source to target multiple parameters.

Optionally allow dragging a dock source onto a compatible parameter.

Provide appropriate keyboard and accessibility alternatives.

Dial interaction

This is fundamental to the owner’s requested workflow:

* Drag the centre of the existing dial to adjust its base value.
* Drag the coloured outer modulation ring to adjust the selected source’s signed modulation depth.
* Do not require the project modulation matrix, a separate amount slider or a route editor to adjust modulation depth.

Show the modulation source and signed amount while dragging.

On sliders and faders, provide a separate coloured modulation-range/amount handle, distinct from the ordinary fader handle. Dragging the modulation handle must not change the base value.

Visual feedback

The coloured modulation arc must visualise the actual contribution’s range relative to the current base, respecting:

* Bipolar/unipolar source behaviour.
* Parameter bounds.
* Positive and negative modulation.
* Zero amount.
* Bypass state.
* Multiple sources.

A moving marker shows the effective value during playback.

The base value remains readable and stationary unless changed manually or by sequencer automation.

The active source’s range is independently editable, without overwriting other routes.

Support removal of individual routes, removal of all mappings and undo/redo.

Right-click automation

The same menu must offer:

* Map to sequencer automation lane.
* View sources and destinations.
* Remove modulation links.

Offer only valid operations.

Discrete parameters may use stepped automation when supported. Distinguish unsupported or read-only parameters rather than claiming all controls support continuous modulation.

6. Instrument bank and dock

Every instrument owns:

* LFO 1
* LFO 2
* LFO 3
* LFO 4
* LFO 5
* ENV 1
* ENV 2
* ENV 3
* ENV 4

The bank follows the instrument’s identity, not its selected track, FX slot, visible page or display name.

The same bank is available in EDIT and all that instrument’s FX slots, including hosted synth controls.

Changing FX slots must not create additional bank instances.

The dock contains:

* Nine selectable, named, colour-coded tabs.
* Target counts.
* One large editable source graph.
* Compact source controls.
* Selected source’s destination list.
* Controls for bypass, removal and navigation.

Do not provide a separate principal amount dial or slider in the dock. The primary depth adjustment takes place on the destination control itself.

LFO capabilities

Preserve or support:

* Shape presets.
* Custom drawn waveforms.
* Tempo-synchronised and free-running rates.
* Phase.
* Offset.
* Delay/fade where already supported.
* Bipolar/unipolar.
* Retrigger/free operation.

Envelope capabilities

Provide editable ADSR or the existing equivalent segment/curve editing functionality, note triggering and retrigger behaviour.

Source parameter controls themselves must remain eligible destinations where mathematically and operationally compatible.

Preserve D8 modulator-to-modulator routing, including compatible modulation depth, rate and envelope parameters.

Implement deterministic causal ordering and reject modulation cycles.

Preserve D6 playback/audition behaviour per instrument. Test note-off and audition behaviour.

Source configuration must persist independently of its destinations.

Existing effect-specific LFOs and envelopes remain intact and can be modulation destinations where supported.

7. Project-wide MODULATION page

The project-wide page must not be a flat list limited to the currently selected instrument.

Enumerate every instrument using modulation.

If five instruments use modulation, show five independently expandable instrument groups.

If nine instruments use modulation, show nine independently expandable instrument groups.

Each group contains:

* Instrument identity.
* Active source configurations.
* Every destination.
* Source and route counts.
* Editable source settings.
* Searchable destination parameter identity.
* Signed modulation amount.
* Enabled/bypassed state.
* Add/remove operations.

Keep disabled existing routes visible and editable.

Do not display unused empty instrument banks unless an explicit add/search operation requires them.

Mixer modulation appears as a distinct section, not as another instrument.

Changes must update the local dock and parameter range immediately.

Clicking a source or destination navigates to the actual relevant EDIT/FX parameter.

Preserve stable focus and scroll state where practical.

Reject duplicate or cyclic mappings and explain incompatible destinations.

Deleting the last destination removes the group from the active project overview without unexpectedly erasing its saved source settings.

Saving and loading must preserve every route and bank.

8. Mixer modulation

Provide a separate MIXER MODULATION page, accessible through the existing MODULATION action.

Do not:

* Reduce fader travel.
* Add a permanent modulation dock to the normal mixer.
* Alter the subgroup routing layout.
* Change EQ-only pages.
* Change insert-list layout.
* Change FULL/FADERS modes.

Provide an independent song-wide mixer bank containing five LFOs and four envelopes.

Right-click mapping must support compatible:

* Track parameters.
* Group parameters.
* Return parameters.
* Master parameters.
* Faders.
* Pan.
* Sends.
* EQ.
* Mixer FX.

Use the same source mapping, amount editing and automation principles.

Mixer insert parameters use mixer scope, not the currently selected instrument bank.

Mixer envelopes require an explicit, selectable triggering source, such as a track, instrument or supported note source, with deterministic trigger semantics.

Preserve:

* Eight subgroup buttons in two rows.
* One main destination or master.
* Routing-cycle prevention.
* PRE/POST sends.
* Existing automation.
* Mute/solo semantics.
* All insert functionality.
* PDC.
* Full fader travel.

Modulation of audio-routing switches must not silently change routing topology.

9. Floating VST3/AU editors

Restore native third-party editors to floating windows only.

Remove Attach and Detach controls, not Open/Show/Close, plugin lifecycle functionality, keyboard/MIDI focus protections or saved bounds/state.

Do not crop, stretch or transform-scale third-party editor interfaces.

Native vendor editors control their own context menus. Do not assume Paula can intercept every plugin-native right-click.

In Paula’s EDIT/FX, provide a searchable host-exposed parameter list and LEARN PARAMETER action.

The user touches a control in the floating native editor, and Paula resolves its published parameter ID.

The exposed host control must then support:

* Right-click modulation mapping.
* Drag-amount feedback.
* Sequencer automation.

Additionally, a host-supported native editor mapping gesture may be offered where reliably supported.

Support compatible published VST3 and AU synth parameters and hosted FX parameters wherever possible.

Maintain stable plugin-instance and parameter identities.

Never automatically bind a missing parameter to another parameter merely because its enumeration index or display name matches.

Names and indices may be used as diagnostic information or explicitly confirmed remapping suggestions, not silent fallbacks.

Preserve plugin state and report missing/invalid targets without crashing.

10. Sequencer automation

Create or select the existing sequencer automation lane for the exact parameter through its right-click menu.

Do not change the established sequencer workflow unnecessarily.

Native and external synth, effect and mixer parameters use the same route contract.

Preserve existing:

* Automation lane editing.
* Timing.
* Recording.
* Smoothing.
* V/J automation behaviour.

Sequencer automation determines the base value at the song position.

Modulation adds signed offsets around that base.

Clamp and quantise in supported parameter units and smooth as appropriate.

Do not record effective modulated values back into the automation base unless a deliberate capture function is separately agreed.

Stable parameter identities must survive:

* Instrument reordering.
* Track reordering.
* FX reordering.
* Renaming.
* Save/load.
* Duplication.
* Instrument replacement.

Define control-rate, block-rate and sample-rate behaviour for each target and plugin capability.

No UI-thread work on the audio callback.

Use bounded, preallocated routing without audio-thread allocations or blocking locks.

Preserve safe parameter-event delivery and prevent audio duplication, routing regressions and PDC regressions.

11. Migration and backwards compatibility

Existing project compatibility is mandatory.

Preserve the existing 32-modulator engine and older follower, stepper and contextual modulation assignments.

Inventory current behaviour and persistence.

Preserve legacy audio output and routes through a reversible migration or legacy compatibility path.

Never silently discard or reinterpret existing modulators.

Keep established modulation capabilities accessible through an appropriate advanced/legacy facility.

No automatic project conversion is authorised.

Retain all unrelated numbered feedback requirements and roadmap work.

Do not remove the existing usable downloadable build.

Create a backup/checkpoint and include regression evidence.

12. V4 owner walkthrough

The V4 interactive HTML is the visual reference.

Start on the original Morph Filter screenshot with LFO 1 mapped to FREQ.

1. Right-click MORPH and select LFO 2.
2. Drag the centre versus the outer coloured ring.
3. Compare base value and signed modulation depth.
4. PREVIEW demonstrates a moving visual indicator.
5. Select envelope tabs and edit ADSR.
6. Choose another LFO and change its shape/rate.
7. Switch EDIT.
8. Confirm only the existing instrument editor occupies the area above the modulation dock.
9. Confirm no sequence, block or instrument-list panels are present.
10. Map TUNE.
11. Return to FX and verify both mappings remain in the same bank.
12. Open the project MODULATION page.
13. Demonstrate five active instrument groups and then nine groups.
14. Expand groups, edit amounts, enable/remove and add destinations.
15. Verify the main mixer retains its full existing layout.
16. Right-click a mixer fader/pan/send and map it.
17. Inspect the separate MIXER MODULATION page.
18. Demonstrate floating VST/AU editors and host-exposed parameters.
19. Right-click an exposed parameter to add a sequencer automation lane.

The HTML is visual only. Its representative hotspots, static screenshot text, simulated plugin window and illustrative preview timing must not be mistaken for native implementation.

Production must cover all compatible controls, not merely the demonstrated hotspots.

13. Native acceptance criteria

Visual

Provide before/after captures of:

* Actual EDIT.
* Instrument FX.
* Mixer FULL.
* Mixer FADERS.
* Separate mixer modulation.
* Project modulation with five active instruments.
* Project modulation with nine active instruments.
* Floating VST3/AU editors.

Test supported screen sizes.

No clipped controls, shortened faders or duplicate panels.

In EDIT/FX, prove that instrument browser, sequence and block/pattern regions are absent alongside the editor/modulation dock.

Back/Close restores the normal tracker layout.

Interaction

Native tests for:

* Right-click on dials, faders, parameter fields, EQ and instrument/mixer FX.
* Arc drag versus base-value drag.
* Signed modulation depth.
* Multiple sources and destinations.
* Zero/bypass.
* Undo.
* Keyboard accessibility.
* Min/max bounds.
* Live effective-value marker.
* Stable identities.
* No ghost mouse/focus state.

Identity and persistence

Test:

* Instrument-scope isolation.
* Shared banks between EDIT and FX.
* Five and nine active project banks.
* Removal of the last route.
* Disabled routes.
* Save/reload.
* Reorder.
* Duplicate.
* Replacement.

DSP and reliability

Use deterministic tests and DSP-Lab where applicable:

* LFO periods, phase and sync.
* Envelope timing, retrigger and release.
* Mapping polarity, range and clamping.
* Automation/modulation coexistence.
* Modulator-to-modulator ordering.
* No clicks or zipper noise.
* Offline versus real-time behaviour.
* Buffer-size consistency.
* CPU and memory limits.
* No audio-thread blocking.

Preserve legacy project output or explain measured differences and seek approval.

Hosted plugins

Test real VST3/AU reference plugins on supported platforms:

* Parameter learn.
* Modulation.
* Automation.
* Stable parameter identity.
* State persistence.
* Floating editor open/close/reopen.
* Missing-plugin and missing-parameter recovery.

Distinguish genuinely tested functionality from untested platform or plugin claims.

Regression

Run existing native regression suites.

No unrelated changes or regressions to routing, PDC, export, mixer/subgroups, EQ, sequencing or UI.

Provide an independently reviewed, owner-authorised downloadable artifact and incremental walkthrough.

⸻

14. Required next response

Return:

1. Results of the CP21 AUTO gate investigation and any necessary correction.
2. Revised V4 engineering plan incorporating the full specification above.
3. Actual development-hour estimates.
4. Existing code that can be reused unchanged.
5. Code requiring extension or replacement.
6. The shortest safe route to an owner-testing candidate.
7. Any genuine outstanding owner decisions.
8. Updated roadmap references.
9. PW.4 build readiness.

Do not consider the previous three-week estimate an approved schedule.

Do not redesign the approved concept, touch deferred skins or start the production modulation overhaul before the revised plan has been independently reviewed and the owner has authorised commencement.

Maintain the single-stream development and review process.