PAULA’S REVENGE — PW.1 OWNER TESTING CORRECTIONS

1. Context

The owner has begun manually testing Beta 3.1 PW.1 and identified several discrepancies between the implemented application and the original approved Production Workflow Programme.

These are existing requirements that have not been fully delivered. They must not be treated as new feature requests.

Read and reconcile the following before proceeding:

* CLAUDE.md
* GOVERNANCE.md
* ROADMAP.md
* PRODUCTION_WORKFLOW_REGISTER.md
* PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md
* Latest checkpoint reports and independent engineering reviews.
* Original owner PDF and associated visual references.

Continue from the latest development branch. Preserve all work already completed.

2. Priority 1 — Main mixer subgroup routing buttons

Original PDF item 13 — incomplete.

The owner explicitly requested eight subgroup routing buttons arranged in two rows underneath PAN on every track in the main mixer.

Implement the following arrangement:

PAN AUTO
G1  G2  G3  G4
G5  G6  G7  G8
FADER / METER

Requirements:

* Available on all 16 tracks.
* Visible in the 1–8, 9–16 and ALL 16 mixer views.
* Adaptive sizing consistent with POLAR.
* Subgroup selection must not require opening the GROUPS page.
* Only one primary subgroup destination may be active per track.
* Selected group button uses the existing POLAR active-control appearance.
* Selecting another subgroup replaces the previous destination.
* Clicking the active subgroup again returns the track to master.
* When no subgroup is selected, the destination is master.
* Tooltip identifies the subgroup’s custom name.
* Group assignment must never duplicate the primary audio signal.
* Route changes must preserve existing PDC, safe transitions and undo/redo.
* Assignments must persist after saving and reopening a project.

3. Priority 2 — Redesign the GROUPS mixer

The current GROUPS interface does not match the main mixer.

The owner requires the subgroup mixer to look and operate like the existing main POLAR mixer.

Do not create a separate visual language or independently styled channel strips.

Reuse the existing main mixer strip components wherever technically appropriate.

The GROUPS page must contain eleven channel strips:

* Group 1–8.
* Send A.
* Send B.
* Master.

Each subgroup channel must provide:

* Editable channel name.
* EQ.
* Eight FX inserts.
* Send A and Send B.
* Selectable pre/post-fader sends.
* Pan or stereo balance.
* Primary output destination.
* Volume fader.
* Metering.
* Mute.
* Solo.

Match the main mixer in:

* Channel strip proportions.
* Fader length and appearance.
* Metering appearance and behaviour.
* FX slot placement.
* Button sizes.
* Typography and colour.
* Mute and solo placement.
* Send and pan controls.
* Adaptive sizing.

Place the GROUPS navigation control near DUCK.

Remove the need for the separate track destination panel currently occupying the bottom of the GROUPS page once direct track routing is available in the main mixer.

Do not remove any existing routing functionality.

4. Priority 3 — Complete the missing subgroup functionality

The independent review has identified additional omissions from the original item 13 specification.

Complete:

Group EQ

* Each of the eight groups must have its own functional EQ.
* Reuse the existing EQ implementation where appropriate.
* Controls, spectrum and workflow must match the existing mixer EQ.
* Group EQ settings must persist.
* Preserve existing audio behaviour for projects that do not use group EQ.
* Include group EQ in bounce and rendering paths.

FX return routing

* Send A and Send B returns must be able to route to master or a valid subgroup.
* Prevent direct and indirect feedback cycles, including cycles involving sends and returns.
* Never permit duplicate primary routing.
* Extend routing and latency compensation architecture safely rather than introducing an independent processing system.

DUCK integration

* Make all eight subgroups available as eligible destinations in the DUCK interface.
* Preserve existing track ducking functionality.
* Ensure correct sidechain timing and latency compensation.
* Verify nested subgroup behaviour and prevent unintended double ducking.

Review the engine and song-format implications before implementation. Submit significant architectural decisions for independent engineering review.

5. Priority 4 — Mixer EQ-only page

Original PDF item 12 — outstanding.

The mixer EQ page must follow the same design principle as the instrument EQ page.

Remove from the EQ page:

* FX insert list.
* Send A and Send B controls.
* Channel fader.
* Unrelated automation knobs.
* Other unrelated channel-routing controls.

Expand the EQ graph to use the available workspace.

Retain:

* EQ-specific controls.
* Spectrum analyser.
* Frequency, musical note, cents and gain hover information.
* EQ navigation.
* Existing EQ editing functionality.

FX inserts must remain accessible through the main mixer and the appropriate effect interface.

Apply this rule consistently to track and subgroup EQ pages.

6. Priority 5 — Modulation workflow clarification

Original PDF item 33 and owner decision D8.

The owner did not request an additional standalone mixer modulation interface as part of this programme.

The central 32-modulator editor already existed before the Production Workflow Programme.

Do not remove the existing modulation engine or break existing project assignments.

The primary creative workflow should be:

1. Open an effect.
2. Right-click a compatible parameter.
3. Assign or create a modulation source.
4. Edit the assigned modulator directly within the relevant effect workflow.
5. Show the modulation assignment and activity clearly.

Retain the existing central modulation editor as an advanced overview and management interface.

Ensure the owner can easily understand which modulator controls which effect and parameter.

Preserve:

* All 32 modulators.
* Modulator-to-modulator routing.
* LFO rate, depth and offset modulation.
* Compatible envelope parameter modulation.
* Modulation amount controls.
* Automation lanes.
* Existing project compatibility.
* Circular dependency prevention.

Do not undertake an unnecessary redesign of the modulation engine.

Present any proposed navigation changes for review before removing or relocating existing controls.

7. POLAR proofs of concept

Before final GUI integration, provide application-generated visual concepts for:

1. Main mixer with eight subgroup buttons underneath PAN.
2. Main mixer in ALL 16 view.
3. GROUPS mixer matching the existing main mixer, including both returns and master.
4. Full-width EQ-only page.
5. Contextual effect modulation workflow.

Provide before-and-after comparisons at the owner’s typical display resolution and at smaller supported window sizes.

Wait for review of significant layout changes before finalising them.

8. Engineering and regression requirements

Preserve the existing production audio engine wherever possible.

Validate:

* Single-destination routing.
* Nested subgroups.
* Group EQ.
* FX return routing.
* Feedback prevention.
* Group ducking.
* PDC across all supported paths.
* Safe routing changes during playback.
* Mute and solo behaviour.
* Meter synchronisation.
* Project save and reopen.
* Legacy project compatibility.
* Undo and redo.
* Bounce and stem exports.
* Automation and modulation parameter identity.
* Heritage audio regression baselines.
* CPU usage and memory allocation behaviour.

Provide deterministic tests with actual assertions and evidence.

Do not claim that passing Linux tests establishes native macOS or owner acceptance.

9. Roadmap reconciliation

Correct the requirements register:

* Item 12: outstanding.
* Item 13: partially implemented; owner has identified missing interface and functional requirements.
* Item 33: implementation exists, but the contextual workflow requires review.

Recalculate programme progress accordingly.

Audit other requirements previously marked implemented against the original detailed specification, rather than only their abbreviated register descriptions.

Identify any additional omissions without silently expanding the project scope.

Retain all original numbered PDF requirements.

10. Programme continuation

Continue using a single development stream.

Prioritise these owner-testing corrections before progressing through the remaining production workflow stages.

Preserve the Checkpoint 14 bounce and automation work and its separate review gates.

Work exclusively on POLAR for now.

Graphite and Silver, including their Heritage and non-Heritage variants, remain deferred until the main programme is complete.

Do not commission another GitHub macOS build without explicit owner authorisation.

At the next checkpoint provide:

* Corrected roadmap and requirements register.
* Detailed implementation report.
* Before-and-after screenshots.
* Regression evidence.
* Remaining limitations.
* Any decisions requiring owner approval.

The objective is to deliver the original approved requirements in full, not merely an approximation of their underlying functionality.