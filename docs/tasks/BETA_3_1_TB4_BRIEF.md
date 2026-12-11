# Paula's Revenge — Test Build 3 Owner Acceptance and Consolidated Test Build 4 Development

## 1. Owner acceptance — 11 December 2026

The owner has completed all 11 incremental macOS POLAR acceptance tests for version 1.01.0-beta.3.1-test.3.

Results: 11 PASS, 0 FAIL, 0 SKIP.

Accepted:

- Integrated EQ layout.
- Live EQ adjustment and undo.
- Integrated FX layout.
- Navigation.
- Instrument selection.
- Window resizing.
- AUDIO dropdown.
- PB-002 Delete-key targeting.
- Existing project playback.
- NEW-030 instrument loading.
- TABLE preview correction.

Update the engineering and owner feedback registers accordingly.

Retain macOS owner acceptance for these behaviours unless directly affected by subsequent changes.

Windows NEW-031 remains open.

## 2. Mandatory consolidated development strategy

The owner requires all approved Test Build 4 development to be completed within one coordinated development cycle, wherever technically feasible.

The objective is:

- One coordinated development cycle.
- Parallel development across independent work packages.
- One consolidated integration stage.
- One comprehensive engineering validation stage.
- One consolidated downloadable Test Build 4.
- One comprehensive owner acceptance checklist.

Do not release intermediate owner test builds or request incremental owner testing for individual features.

Do not repeatedly stop development to request approval for routine engineering decisions already covered by the approved specifications.

Continue autonomously within the approved scope.

Only escalate:

- Genuine engineering blockers.
- Decisions requiring explicit owner approval.
- Project-format compatibility changes.
- Material architectural changes outside the approved scope.
- Significant reliability, security or DSP integrity concerns.

Use parallel development wherever practical, coordinating shared dependencies and preventing conflicting changes.

Perform targeted internal tests during development, followed by consolidated integration and regression testing.

Resolve internal failures before presenting Test Build 4 to the owner.

Minimise GitHub Actions expenditure, redundant compilation, duplicated testing and unnecessary AI token consumption.

Do not confuse one consolidated owner release with a requirement to avoid necessary internal test iterations.

## 3. Test Build 4 development scope

Implement the owner-approved requirements recorded in GitHub issues #3, #4, #5, #6 and #7, including the latest navigation and contextual help additions.

### Feature Update 1 — Automation management

GitHub issue #3.

- Right-click automation editing, clearing, bypassing and enabling.
- Direct navigation to the relevant automation parameter.
- Active cyan stars and bypassed grey stars.
- Stars must appear only in the AUTOMATION parameter list.
- AUTOMATED ONLY includes bypassed automation.
- Project persistence and undo/redo.
- Provide a host-owned fallback where native plugin interfaces intercept right-click events.

### Feature Update 2 — Recorded automation

GitHub issue #4.

- Make recorded AU/VST3 knob movements visible and editable in the AUTOMATION screen.
- Reconcile tracker-command automation and drawn envelopes.
- Preserve existing playback and tracker commands.
- Prevent duplicate application of automation.
- Maintain correct block, instrument, track and plugin-instance targeting.
- Preserve existing modulation behaviour.
- Coordinate implementation with Feature Update 1.

### Bug Update 1 — Keyboard focus

GitHub issue #5.

- Correct AUTOMATION list up/down arrow navigation.
- Prevent unintended SEQUENCE control.
- Audit keyboard focus throughout the application.
- Audit instrument, sample, plugin, automation, modulation, TABLE and other browser lists.
- Audit native plugin editors, floating windows, modal windows, help panels and search fields.
- Preserve PB-002 acceptance.
- Test actual keyboard event routing.
- Preserve intentional global keyboard shortcuts.
- Correct confirmed related defects.

### Feature Update 3 — EQ and FX redesign

GitHub issue #6.

Follow the owner-approved visual references.

Split EQ/FX into separate EQ and FX buttons under INSTRUMENTS.

The new instrument navigation must be:

LOAD | EDIT | PARAMS | EQ | FX | LOOP | MORE

Preserve the existing SEQUENCE, BLOCK and INSTRUMENTS layout.

#### EQ page

- Full-width EQ and spectrum.
- Existing EQ controls and functionality.
- No effects or routing sidebar.
- Responsive layout.
- Preserve live EQ editing and undo.

#### FX page

- Three selectable horizontal effect slots.
- Embedded native AU/VST3 editors.
- Automatic editor opening when selecting an occupied slot.
- Aspect-ratio-preserving sizing.
- DETACH and ATTACH controls.
- Floating windows with supported resizing.
- Four macros and their target controls.
- Collapsible compact horizontal signal path.
- Preserve existing bypass, modulation and automation functionality.
- Preserve plugin instance state when changing editor presentation.
- No duplicated plugin processors or unintended state resets.

#### Built-in FX interface redesign

Replace horizontal parameter sliders in built-in POLAR effect editors with rotary controls.

- Dark charcoal knobs.
- Magenta value arcs.
- Readable parameter names.
- Numerical values and units.
- Blue illuminated on/off controls.
- Dropdowns for appropriate discrete parameters.
- Clear modulation feedback.
- Preserve every existing parameter, range, default and function.
- Use a shared reusable rotary control component where practical.
- Maintain automation compatibility and undo/redo.
- Apply the design to relevant built-in effect families and shared POLAR effect editors.
- Third-party native AU/VST3 interfaces remain unchanged.

#### Mandatory visual references

Inspect the original approved design images from POLAR-FX-design-references.zip before implementing the redesign.

Store the supplied design pack under:

docs/design/polar-fx/

Preserve the approved, current and superseded reference categories.

Do not substitute guessed layouts or use rejected mockups.

The approved images are the visual design authority, while the written engineering requirements govern functionality.

If the design images have not yet been supplied, identify this as an outstanding dependency for the visual redesign.

POLAR remains the sole new interface reference.

Do not redesign the other skins or CHOPPAGE.

### Feature Update 4 — Global TABLE BANK

GitHub issue #7.

Develop the approved indexed reusable table-bank architecture.

- 255 indexed slots, 01–FF.
- Named tables and categories.
- Searchable table library.
- Reuse the existing 16-row table editor.
- Add, edit, clone, rename and delete.
- Import/export individual tables and complete banks.
- Copy between instrument tables and bank tables.
- Existing table presets.
- Per-note bank table selection through an available FX command.
- Right-click command selection by table name.
- Stable table indexes.
- Project persistence.
- Undo/redo.
- Existing $xx commands unchanged.
- Existing $00 no-table behaviour unchanged.
- No unintended modification of subsequent notes.
- No permanent changes to instrument TABLE ON/OFF settings when borrowing a table.
- No audio-thread allocation or blocking.

Audit the existing FX command registry before selecting the new command.

Validate table behaviour across multiple simultaneous voices, instrument types, note retriggers, HOP commands and missing table references.

Any required song-format increment requires separate owner approval.

The objective is to include TABLE BANK in the consolidated Test Build 4.

If a genuine compatibility or architectural blocker prevents this, report the blocker and proposed solution. Do not silently omit the feature or delay the entire development programme without justification.

### Feature Update 4A — Permanent TABLE navigation button

Add a dedicated TABLE button to the application's existing main bottom navigation bar.

This is a permanent, directly accessible navigation button, not an additional button within the INSTRUMENTS EQ/FX navigation row.

Requirements:

- Single-click access to the TABLE page.
- Clearly labelled TABLE button.
- Consistent POLAR styling.
- Highlight the button when the TABLE page is active.
- Preserve existing bottom navigation functionality.
- Retain Cmd+9 keyboard access.
- Retain existing right-click instrument TABLE access.
- Preserve selected instrument context.
- Maintain correct keyboard focus.
- Prevent accidental SEQUENCE or pattern editing.
- Validate at minimum supported window size and full screen.
- Do not obscure or remove existing essential navigation controls.

The TABLE page must provide two clearly identified views:

**INSTRUMENT TABLE**

Displays and edits the currently selected instrument's existing table.

Retain:

- TABLE ON/OFF.
- SPEED.
- NOTE.
- VOL.
- FX1 and FX2.
- All 16 table rows.
- PRESETS.
- COPY.
- PASTE.
- CLEAR.
- HOLD TO PLAY.
- Existing keyboard editing functionality.

**TABLE BANK**

Displays the global reusable table library and provides access to the shared table editor.

Include:

- Search.
- Index and table name.
- Categories.
- ADD.
- EDIT.
- CLONE.
- RENAME.
- DELETE.
- IMPORT.
- EXPORT.
- PRESETS.
- Table auditioning.
- Copy between the instrument table and TABLE BANK.

Switching between views must not unintentionally change instrument TABLE settings, playback or project contents.

Use consistent visual styling and reuse existing UI components where practical.

### Feature Update 4B — Integrated TABLE help system

Add a clearly visible question mark (?) help button in the upper-right corner of the TABLE page.

The help button must remain available in both INSTRUMENT TABLE and TABLE BANK views.

Clicking the question mark opens an integrated, scrollable, offline contextual help panel.

The help system must explain the actual implemented functionality of Paula's Revenge.

#### Help section 1 — What is a table?

Explain:

- How a table acts as a miniature sequence attached to an instrument or selected for a note.
- How tables run when a note is triggered.
- Differences between tables and ordinary pattern sequencing.
- Differences between instrument-specific tables and the global TABLE BANK.

#### Help section 2 — Creating and editing tables

Explain:

- The 16 table rows.
- NOTE pitch offsets.
- VOL hexadecimal values.
- FX1 and FX2.
- Empty cells.
- Editing and clearing cells.
- Copying and pasting tables.
- Loading presets.
- Undo and redo.
- Saving tables.

#### Help section 3 — Timing and playback

Explain:

- SPEED settings.
- Tick-based and line-based timing.
- HOP commands.
- Continuous and finite loops.
- Retrigger behaviour.
- TABLE ON and OFF.
- HOLD TO PLAY.
- Previewing tables without permanently enabling them.
- Actual note-off and table completion behaviour.

#### Help section 4 — Instrument table FX commands

Explain the existing commands with practical examples:

- $00: suppress the table for an individual note.
- $xx: select another instrument's table for an individual note.
- Borrowing tables without changing the instrument being played.
- Applying tables without permanently changing TABLE ON/OFF.
- Returning to normal instrument playback on subsequent notes.

#### Help section 5 — Global TABLE BANK

Explain:

- Creating a global table.
- Naming and categorising tables.
- Selecting table indexes.
- Editing and auditioning bank tables.
- Importing and exporting tables and banks.
- Copying tables between instruments and the global bank.
- Selecting bank tables through the FX command picker.
- Applying a bank table to an individual note.
- The actual implemented TABLE BANK FX command.

Do not invent or document an unimplemented FX opcode.

#### Help section 6 — Practical musical examples

Include clear tracker-style examples showing actual NOTE, VOL, FX1 and FX2 values for:

- Minor arpeggio.
- Major arpeggio.
- Jungle flam.
- Double snare.
- Fast breakbeat retrigger.
- Triplet roll.
- Stutter.
- Buzz roll.
- Pitch drop.
- Octave bounce.
- Rhythmic filter sweep.
- Per-note table selection in the pattern editor.

Explain the expected audible result of each example.

Use valid commands and values from the application's actual implementation.

Prioritise examples useful for jungle, drum and bass, breakbeat, garage and electronic music.

#### Help section 7 — Keyboard shortcuts and command reference

Include:

- Cmd+9.
- Existing TABLE editing shortcuts.
- Navigation shortcuts.
- Cell editing and clearing.
- Audition shortcuts.
- Supported TABLE FX commands.
- FX command descriptions.
- Hexadecimal value explanations.

Where practical, derive help content from the existing command registry or shared documentation to prevent discrepancies between implementation and help.

#### Help interface requirements

- Consistent POLAR appearance.
- Readable typography and clear headings.
- Scrollable content.
- Clearly visible CLOSE control.
- Esc closes help.
- Return keyboard focus to the originating TABLE control.
- Accessible question mark button with tooltip and accessible name.
- No external internet requirement.
- No unintended project edits.
- No unnecessary audio interruption.
- Responsive at supported window sizes.

The help panel must be available within Test Build 4, not deferred to an unspecified documentation release.

Update the main user documentation alongside the integrated help.

## 4. Existing engineering work

Continue all previously authorised investigations and development.

In particular:

- NEW-031 Windows GUI validation.
- Correct misleading GUI workflow success reporting.
- NEW-029 experimental limiter reset.
- DSP-Lab R16 outstanding validation.
- PR-AUD-001 architecture.
- NEW-027 CLEAN reverse interpolation.
- PF-013 delay and reverb throws.
- Existing anti-click studies.
- PF-007 creative fade commands.
- PF-023 OctaMED.
- PF-024 documentation.
- Shared DSP architecture.

Keep experimental DSP disabled.

Preserve all 152 heritage reference renders.

Do not change intentional vintage Amiga or Akai behaviour.

Do not introduce DSP corrections merely because an intentional vintage behaviour differs from modern reference standards.

## 5. Parallel development work packages

Organise development into coordinated work packages:

WP1 — Automation management and recorded automation.

WP2 — Keyboard focus and application-wide navigation.

WP3 — Separate POLAR EQ and FX pages.

WP4 — Native plugin editor embedding, detaching and lifecycle management.

WP5 — Built-in rotary FX interface component and effect layouts.

WP6 — Global TABLE BANK and per-note FX selection.

WP7 — Existing engineering corrections and DSP-Lab validation.

WP8 — Integration, regression testing and consolidated packaging.

WP9 — Permanent TABLE navigation, TABLE page view selection and integrated contextual help.

Parallelise independent work packages where practical.

Coordinate WP1, WP3, WP4 and WP5 where automation, plugin lifecycle and GUI components overlap.

Coordinate WP2, WP6 and WP9 to ensure correct TABLE navigation, focus, command documentation and consistent table-bank functionality.

WP9 can develop the existing TABLE help sections while WP6 implements the new bank functionality. Finalise bank command documentation against the completed implementation.

Assign clear ownership of shared source files and interfaces.

Avoid duplicated implementation or competing architectural solutions.

Integrate completed work incrementally without producing intermediate owner-facing release packages.

## 6. Build infrastructure and expenditure

Retain all permanent CLAUDE.md engineering rules.

Respect Music Production Protection and GitHub Actions budgets.

- Use authorised local, cloud or hybrid build infrastructure.
- Avoid redundant compilation and workflow execution.
- Reuse valid build caches.
- Do not initiate separate full native packaging runs for each feature.
- Use targeted tests during implementation.
- Reserve full packaging for the consolidated release candidate.
- Preserve existing GitHub workflows and release infrastructure.
- Do not modify the owner's music production environment.
- Do not overwrite installed production plugins.
- Respect persistent Music Production Mode restrictions.

## 7. Engineering validation

Before proposing Test Build 4 packaging:

- Complete targeted development and regression testing.
- Complete consolidated integration testing.
- Verify existing Test Build 3 accepted behaviour.
- Verify all 152 heritage reference renders.
- Run applicable DSP-Lab validation.
- Resolve or explicitly document failures.
- Complete native macOS GUI validation.
- Investigate and resolve outstanding Windows GUI validation failures before approving Windows distribution.
- Validate native plugin editor embedding, detaching, resizing, focus, lifetime and parameter state preservation.
- Validate automation recording, editing, bypass and persistence.
- Validate TABLE BANK indexing, per-note playback, storage and compatibility.
- Validate the permanent TABLE bottom navigation button.
- Validate INSTRUMENT TABLE and TABLE BANK view switching.
- Validate the question mark help button and offline help content.
- Verify every documented FX command and musical example against the implemented engine.
- Verify help panel focus handling, closing behaviour and responsive layout.
- Verify application stability and audio-thread safety.

Provide actual native screenshots of:

- Full POLAR EQ page.
- Full POLAR FX page.
- Embedded AU/VST3 plugin.
- Detached plugin window.
- Representative built-in rotary effects.
- Global TABLE BANK.
- INSTRUMENT TABLE page.
- Permanent TABLE bottom navigation button.
- TABLE contextual help panel.
- Updated automation list.

Compare screenshots directly against the owner-approved concept images where available.

Do not weaken tests to obtain passing results.

Separate deterministic regression tests from timing and performance measurements.

Do not claim success from a workflow that suppressed test failures.

## 8. Consolidated Test Build 4 release gate

Retain Test Builds 1, 2 and 3.

Do not merge to main or introduce unapproved production DSP, file-format or infrastructure changes.

Prepare one consolidated engineering checkpoint report containing:

- Completed features.
- Resolved bugs.
- Outstanding blockers.
- Source commit and branch.
- Regression results.
- DSP-Lab results.
- Heritage render results.
- Native GUI results.
- Performance and reliability results.
- Approved design comparison screenshots.
- TABLE help and documentation validation.
- Proposed Test Build 4 packaging scope.
- Any outstanding decisions requiring owner approval.

Submit the consolidated release candidate for independent ChatGPT engineering review.

Following engineering acceptance and the required packaging approval, produce one consolidated downloadable Beta 3.1 Test Build 4.

Prepare one comprehensive owner acceptance checklist covering all new functionality, including the TABLE navigation and help system.

Do not request separate owner testing for individual work packages.

## 9. Final development instruction

Test Build 3 owner acceptance is complete.

Proceed with all approved Test Build 4 development.

Continue autonomously within the approved engineering scope.

The owner's objective is to receive one complete, integrated, internally tested Test Build 4 rather than a series of incremental builds.

Do not unnecessarily interrupt development.

Only escalate genuine blockers or decisions requiring explicit approval.

Maintain engineering quality, compatibility, DSP integrity and the approved POLAR visual design throughout.

The permanent TABLE navigation button, global TABLE BANK and integrated question mark help system are included in the approved consolidated development scope.

All approved features should be delivered together wherever technically feasible.