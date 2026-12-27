# PAULA'S REVENGE — CONSOLIDATED PW.9 CONTINUATION AND BETA 4 DEVELOPMENT

## 1. Owner instruction

PW.8 has successfully delivered and the owner is continuing studio testing.

Continue development while the owner tests. Do not stop all development waiting for the completion of owner testing.

Combine the outstanding corrections, colour customization and the next approved roadmap work into one development programme.

Do not create separate paid builds for individual features.

### Baseline

- PW.8 version: 1.01.0-beta.3.1-pw.8
- Delivered commit: f1d1951
- Successful delivery run: 52139830015
- Development branch: pw/pw8-polar

Check the current repository state and reconcile any newer work before proceeding.

Read STATUS.md, CLAUDE.md, ROADMAP.md, PRODUCTION_WORKFLOW_REGISTER.md and the latest applicable engineering reports.

Do not restart work, duplicate completed features or lose previous owner decisions.

## 2. Priority 1 — destructive instrument navigation bug

The owner discovered that BACK TO A SAMPLE can wipe a loaded built-in synthesizer or AU/VST instrument.

Correct this as a priority.

- When an instrument is loaded, label the navigation control BACK TO INSTRUMENT.
- Return to the appropriate instrument interface.
- Never replace, clear or convert an instrument through a navigation action.
- Preserve presets, plugin state, effects, routing, modulation and automation.
- Deliberate instrument replacement must use the established replacement workflow, including confirmation and undo.
- Verify this across built-in synthesizers and hosted instruments.
- Test save and reopen after navigation.

This correction must be included in the next consolidated build.

## 3. Priority 2 — outstanding studio corrections

Reconcile all previous owner feedback and retain the PW.8 corrections already implemented.

Specifically verify the status of:

- BLOCK page Up/Down arrow navigation, including playback with FOLLOW enabled.
- Cmd+I and other previously reported keyboard shortcut faults.
- Master, track and top-bar meter consistency.
- Independent MONITOR volume and export behaviour.
- Collect All & Save, including embedded sample explanations and optional original sample collection.
- Floating AU/VST window minimisation, focus and restoration.
- Cancellation of parameter LEARN.
- Mixer strip alignment and fixed fader travel.
- FULL mixer return and master alignment, including inactive grey spacing where controls do not apply.
- Direct effect loading from empty slots.
- Populated effect click behaviour and access to settings.
- DRAW LFO 8/16/32 grid divisions, optional snapping and independent curvature.
- Keyboard Shortcuts reference.
- Transport controls positioned immediately after REDO.

Do not reimplement features already corrected in PW.8. Only reopen them where owner evidence or regression testing identifies an actual problem.

Incorporate further PW.8 studio feedback into this package as it becomes available.

## 4. Tracker navigation and sample workflow

### Tracker view navigation

Audit the existing keyboard controls for moving between track pages when using VIEW 1/4, VIEW 1/2 and other supported track-bank views.

The owner wants to move between these pages quickly without using the mouse.

- Where suitable shortcuts already exist, document them.
- Where shortcuts are missing, provide a consistent, conflict-free solution using the existing command registry.
- Include them in the Keyboard Shortcuts reference.
- Preserve keyboard focus, selected row and editing position.

### Sample editing

Audit and document how a highlighted section of a sample is copied into a new sampler instrument.

If this workflow is missing, propose or implement a straightforward non-destructive Copy Selection to New Instrument action within the approved workflow scope.

Preserve the original sample and all other instruments. Make the operation undoable.

## 5. Priority 3 — POLAR colour customization

The supplied TG_CHROMA.html v1.3 is the palette design and export reference.

The owner wants to customize the colours of Paula without altering the approved appearance, geometry or functionality.

**POLAR remains the only application skin.**

Custom colour schemes are data used by the existing POLAR renderer, not separate skins.

Preserve exactly:

- Layout and proportions.
- Dial and fader graphics.
- Typography.
- Boxes and panels.
- Navigation.
- Tracker and horizontal arranger.
- Mixer geometry.
- Adaptive modulation dock.
- Instrument and effect layouts.
- All existing functionality.

### Native appearance settings

Add an Appearance / Colour Scheme settings section providing:

- Original POLAR.
- Custom named colour schemes.
- Import palette JSON.
- Export palette JSON.
- Save As.
- Rename and delete custom schemes.
- Live preview.
- Apply and Cancel.
- Restore Original POLAR.

Persist the chosen scheme across sessions.

Do not require a restart or a new application build to change colours.

### TG CHROMA compatibility

Inspect the actual supplied HTML file. Support its exact exported format:

- Format: Paula POLAR palette.
- Version: 1.
- Palette name.
- Complete semantic colour-role registry.
- Hexadecimal RGB values.

Support the exported roles for backgrounds, panels, controls, tracker, meters, modulation sources, tracks, sends, master, arranger sections, selection, recording and focus states.

Use a single shared semantic colour resolver.

Preserve coordinated shading and colour relationships. Avoid producing disjointed combinations.

Retain clear functional contrast, particularly for recording, clipping, selected controls and modulation.

Reject malformed palettes without corrupting the active scheme.

The original POLAR theme must remain unchanged and be the default.

Do not alter third-party AU/VST native editor artwork.

Image-based colour extraction and palette generation remain in the external TG CHROMA tool. Do not unnecessarily recreate that tool inside Paula.

## 6. Retired skins and heritage instrument designs

The permanent POLAR-only decision remains in force.

Do not restore MUTATOR, DARK III or any other retired application skin.

Prepare the dormant skin-code cleanup, but perform its removal only after PW.8 studio acceptance, in accordance with the existing owner decision.

Preserve:

- Archived original built-in instrument panel references.
- Every existing synth and effect.
- Heritage DSP.
- Paula, A1200 and Akai audio behaviour.
- CHOPPAGE.
- Shared DSP functionality.
- Compatibility with existing projects.

Do not implement a separate HERITAGE instrument-panel option yet.

No audio functionality may be lost through visual cleanup.

## 7. Unified modulation architecture

Maintain the approved unified modulation design.

- One shared instrument bank across EDIT, PARAMS and instrument FX.
- Independent banks for mixer channels, groups, returns and master.
- Eight conventional LFOs, four DRAW LFOs and eight envelopes.
- Right-click and drag-and-drop assignment.
- Destination-specific amounts.
- Draggable modulation depth rings and appropriate fader indicators.
- Project-wide modulation matrix.
- Five assignable hosted-plugin controls.
- AU/VST parameter automation and modulation.
- Floating plugin editors.

Do not reinstate parallel legacy modulation interfaces.

Respect the owner's earlier decision not to require comprehensive legacy modulation conversion or rebuilding old modulation assignments.

Investigate the outstanding partition-independent modulation timing follow-up without redesigning the system or introducing unapproved DSP changes.

## 8. Continue the Beta 4 roadmap

The production workflow register records 49 of 52 original requirements implemented.

Reconcile this position against the current code and latest evidence.

Proceed with the next functional development package in the existing roadmap order.

### A. Independent per-track grids — item 27, D7

Selected-note triplets are already implemented.

Work on the remaining independent per-track grid requirement.

Preserve timing accuracy, synchronization, automation, block editing and existing song playback.

Complete the timing and format compatibility review before implementing material engine or project-format changes.

### B. Creative fade commands — PF-007

Proceed with the existing registered specification.

Preserve the distinction between creative gain changes and existing tracker commands.

Use existing command and DSP infrastructure wherever possible.

### C. Creative delay and reverb throws — PF-013

Continue from the existing approved design and research.

Do not restart the specification or conflict with existing FX command assignments.

### D. OctaMED playback models — PF-023

Continue the registered research and validation work.

Preserve all existing heritage models and reference renders.

Do not activate new experimental DSP in production until its existing review and approval requirements have been met.

### E. Anti-click and audio reliability work

Continue previously authorised work within its existing restrictions.

Do not compromise sample attacks, timing, vintage audio character or live performance.

### F. MP3 export — PF-020

Continue technical preparation only where appropriate.

Do not introduce unapproved licensing commitments or dependencies.

## 9. Prepare subsequent roadmap features

Continue inexpensive preparatory work where it does not interfere with the main package.

### Twisted Drum Lab — item 34

Produce the next interactive POLAR proof of concept and proposed workflow from the registered owner concept.

Do not implement an unapproved production design.

### Animated genome logo — item 25

Prepare the existing requested feature with an optional setting and reduced-motion support, preserving current branding.

Keep it outside the production-critical path.

### Outstanding Beta 5 and Beta 6 work

Retain all outstanding items concerning documentation, audio reliability, shared DSP, performance and compatibility.

Do not silently close or remove deferred requirements.

## 10. Development efficiency

Follow the accelerated development policy.

- Work in consolidated functional packages.
- Do not stop after every small correction.
- Do not repeat previously completed research.
- Reuse existing components and testing infrastructure.
- Avoid unnecessary architectural rewrites.
- No large new testing framework.
- Routine corrections within approved scope may proceed autonomously.
- Material architecture changes, compatibility risks and unapproved DSP changes still require the appropriate review.

Do not let preparatory design or research prevent progress on routine approved corrections.

## 11. Testing and build reliability

PW.8 is now the current working studio candidate. Keep it available as a fallback.

No additional paid Mac runner is authorised by this instruction.

Use inexpensive Linux testing during development.

Before the next native build:

- Complete the existing build-readiness checklist.
- Validate the exact source and dependencies.
- Perform the relevant engine, DSP, file compatibility and GUI regression checks.
- Retain mandatory preflight and delivery gates.
- Preserve evidence immediately when failures occur.
- Do not weaken or bypass checks.
- Do not automatically retry failed paid builds.
- Do not install development dependencies on the owner's MacBook.

Use GitHub-hosted Apple Silicon runners for the next authorised native build.

## 12. Evidence and independent review

Provide one consolidated report covering:

1. Current development baseline and commits.
2. Corrections implemented.
3. New functionality implemented.
4. TG CHROMA compatibility and actual application screenshots.
5. Roadmap progress.
6. Remaining architectural decisions.
7. Test results and unresolved limitations.
8. Estimated next build duration and cost.
9. Readiness for independent engineering review.
10. A short, incremental owner checklist.

Update the permanent engineering registers and CLAUDE.md where appropriate.

The owner should not be asked to repeat previously passed studio checks unnecessarily.

Do not merge to main or publish a production release.

Proceed with the combined package now, while the owner continues PW.8 studio testing.