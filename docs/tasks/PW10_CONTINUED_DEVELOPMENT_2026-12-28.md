# PAULA PW.10 — CONTINUED ROADMAP DEVELOPMENT

The owner wishes to continue development while independently studio-testing PW.9.

The priority is completing the remaining roadmap functionality efficiently, without repeating the expensive and unsuccessful delivery cycles experienced previously.

## 1. Starting point

Continue from `pw/pw9-beta4`, currently documented at commit `40f49d7`.

The latest PW.9 studio candidate is:

- Version: 1.01.0-beta.3.1-pw.9
- Delivery commit: `8492a9e`
- Successful packaging run: `52306464417`
- Application source baseline: `0996a0d`

Preserve this downloadable candidate.

The PW.9 packaging exception was specific to that candidate. Do not merge the exceptional integration branch or describe PW.9 as fully validated.

Read the current roadmap, PW.9 corrections report, preparation notes and per-track grid review. Do not restart completed development.

## 2. Development priorities

### A. Independent per-track grids — Item 27 / D7

The original owner decision D7 includes both selected-note triplets and independent per-track grids. Retain both.

ChatGPT's engineering recommendation is **Option B — retain the global song clock and schedule independent track events within it**, as proposed in:

`docs/engineering/PW9_PER_TRACK_GRID_REVIEW.md`

Do not introduce independent playback clocks for every track.

Develop the following ratios:

- 3 in 2 — triplets
- 3 in 4
- 4 in 3
- Normal grid

Requirements:

- Each track within a block can have its own grid.
- Other tracks and the overall block duration remain unchanged.
- Notes remain individually editable.
- Timing is calculated from absolute musical position, without cumulative drift.
- Block cloning, copying, playback, loops, jumps, note-offs and rendering must behave correctly.
- Existing songs without independent grids remain unaffected.
- Clearly distinguish independent grid editing from the existing selected-note TRIPLETS command.
- Preserve the established POLAR appearance and tracker keyboard workflow.

The proposed LGRD project-format extension is supported in principle, subject to proving compatibility, unknown-required-chunk rejection and preservation of the original project before its first incompatible save.

Do not silently discard independent-grid events during MOD export. Warn the owner and provide an explicit choice before any lossy export.

Produce a proper visual proof of concept of the tracker with normal and triplet tracks beside one another. Do not guess at the final interface.

Development and prototyping may proceed, but production integration of the timing and format changes remains subject to independent review and owner approval.

### B. Animated Twisted Genetics logo — Item 25

Implement the previously specified restrained animation:

- Retain the existing genome logo and branding.
- Slow colour movement along the strands.
- Use the active POLAR colour scheme.
- Add Animated Logo under Display & Appearance.
- Default OFF.
- Respect Reduce Motion.
- Suspend animation when minimised, obscured or recording.
- No audio-thread involvement.
- No continuous repainting when disabled.

Do not redesign the logo or the surrounding header.

### C. Twisted Drum Lab — Item 34

Retain the existing interactive proof of concept at:

`docs/design/production-workflow/PW10_drum_lab/poc/Twisted_Drum_Lab_POLAR_POC.html`

Present it to the owner for approval.

The intended design includes:

- 16 drum lanes.
- Eight patterns.
- Velocity, pitch, rolls, delay and tracker commands.
- Pattern triggering using tracker notes.
- Immediate and quantised pattern switching.
- Individual lane sample parameters.
- Existing Paula effects, modulation and sample processing.
- Export into tracker tracks.
- Render as audio through the existing bounce system.

Do not create a second sound engine or commence irreversible production integration before the design has been approved.

Continue other authorised work while awaiting this decision.

### D. Modulation timing

Continue the existing investigation into buffer-independent modulation timing described in PW9_PREPARATION.md.

Evaluate EXACT MODULATION as an opt-in compatibility-preserving mode.

Measure the CPU overhead before deciding on the implementation. Do not change existing songs' modulation behaviour or introduce another modulation system.

Keep the current unified modulation interface.

Return the measurements and recommendation for independent review. This investigation must not delay unrelated PW.10 development.

## 3. Preserve the approved interface

The latest POLAR design is frozen except for specifically approved additions and corrections.

Preserve:

- Aligned mixer faders and meters.
- Compact, Full and Faders display modes.
- Unified modulation docks.
- 8 LFOs, 4 drawn LFOs and 8 envelopes.
- Floating AU/VST editors.
- Five assignable hosted plug-in controls.
- Navigation bar and existing tracker arranger.
- Draw grid, snap and curve bending.
- Existing keyboard focus behaviour.
- POLAR colour scheme import and export.

TG CHROMA is now at version 1.5. It produces alternative coordinated palettes using imported images.

Preserve the existing 89-colour POLAR JSON format. Do not introduce alternative app skins or another colour system.

Do not remove the archived heritage instrument designs. Retired-skin source cleanup remains separate and must not remove DSP or instrument functionality.

## 4. Outstanding owner studio feedback

Continue to collect and reconcile PW.9 feedback as the owner tests.

In particular, retain open status for:

- Serum AU patch-loading performance.
- Master and mixer metering confirmation.
- BLOCK Up/Down navigation.
- Instrument replacement and navigation.
- POLAR colour scheme readability in normal studio use.

Do not repeat fixes already implemented unless the owner reports a genuine remaining defect.

Do not ask the owner to repeat the entire previous acceptance checklist.

## 5. Deferred features

Keep the following on the roadmap:

- MP3 export — pending the owner's licensing decision.
- OctaMED playback models — pending DSP validation.
- Automatic anti-click processing.
- Audio architecture reliability work.
- Shared DSP integration.
- Illustrated manual and searchable help.

Do not integrate unapproved experimental DSP or accept licensing obligations on the owner's behalf.

## 6. Build and testing instructions

The owner has experienced unacceptable delays from repeated Mac build failures and excessive testing cycles.

Therefore:

- Prioritise functional development.
- Use focused, relevant Linux checks during implementation.
- Reuse existing test infrastructure and compiler caches.
- Do not create another testing framework.
- Do not repeatedly run full suites unaffected by the changes.
- Do not revive obsolete skin or DETACH tests.
- Never hide genuine application failures.
- Do not redesign CI or packaging as part of this package.
- No intermediate paid Mac builds.
- No Windows or Intel builds.
- Do not require installation of development tools on the owner's MacBook.

At the end of the package, prepare one consolidated Apple Silicon studio candidate and request one build authorisation.

Do not stop after every routine implementation decision. Continue independently within this scope.

## 7. Completion report

Provide one concise consolidated PW.10 report containing:

- Implemented features and commits.
- Outstanding owner decisions.
- Relevant test results.
- Actual remaining roadmap requirements.
- Screenshots or interactive prototypes for new interfaces.
- Known defects and limitations.
- Readiness for the next consolidated studio build.
- A short acceptance checklist covering only new or directly affected functionality.

Do not merge to main or publish a production release.

**Continue development now. The objective is to finish the application, not to spend another development cycle rebuilding the development process.**