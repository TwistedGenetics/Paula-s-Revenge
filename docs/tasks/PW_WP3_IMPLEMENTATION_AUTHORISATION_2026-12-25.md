_Received from the owner 25 Dec 2026, 17:20; word for word below._

# PAULA — PW-WP3 Implementation Authorisation

## 1. Owner approval

The owner has approved the PW-WP3 architecture, implementation plan and POLAR visual designs submitted at commit `2e83147`.

ChatGPT's independent review grants conditional engineering approval, subject to the safeguards below.

Proceed immediately with implementation in one continuous development stream.

Reference documents:

- `docs/engineering/PW_WP3_ARCHITECTURE.md`
- `docs/engineering/PW_WP3_IMPLEMENTATION_PLAN.md`
- `docs/design/production-workflow/PW11_storage_cloud_notes/poc/Paula_POLAR_Storage_POC.html`
- `docs/tasks/PW_WP3_CONTINUATION_2026-12-25.md`

The approved interactive prototype and accompanying screenshots are the visual implementation reference. Do not invent a replacement layout.

## 2. Confirmed owner decisions

Record these as PW-WP3 package decisions, separate from the original programme decisions D1–D16.

### WP3-D1 — Archive contents: APPROVED

Always include:

- Complete song and arrangement.
- Embedded samples and instrument settings.
- Required external wavetables.
- Automation and modulation.
- Saved AU/VST state.
- Song Notes.
- Plug-in dependency list.
- Archive manifest and integrity information.

Enabled by default:

- Verified Paula installer, when available.
- Stereo mixdown.
- Individual saved instruments.
- Project images and references.

Disabled by default, but selectable:

- Rendered stems.
- Original untrimmed sample files.
- Entire personal preset collection.

Retain original programme decision D5 concerning optional installer inclusion.

### WP3-D2 — Project history: APPROVED

Keep the last five successful song saves inside the project folder.

Provide an option to disable project history.

Never remove the owner's original project or its emergency crash-recovery autosave.

### WP3-D3 — Preset storage: APPROVED

Keep presets within Paula's existing storage system.

Maintain verified copies in the configured preset folder.

Do not migrate or remove the original presets. Clearly define when these copies are refreshed.

### WP3-D4 — HELIX wavetables: APPROVED

Collect required external HELIX wavetables into the project folder and archive.

Use the project manifest to resolve these dependencies.

No song-file format change is authorised for PW-WP3.

Embedding external wavetables directly in the song remains a separate future proposal.

### WP3-D5 — Keyboard shortcuts: APPROVED

Implement item 21, finding F1.

- Show assigned keyboard shortcuts against the relevant actions in Cmd+K.
- Allow searching by shortcut.
- Use the existing command registry as the authoritative source.
- Avoid duplicate entries.
- Do not change existing shortcut assignments.

### WP3-D6 — Random FX fills: APPROVED

Complete the outstanding parts of item 48.

For FX1 and FX2:

- RANDOM BETWEEN TWO VALUES.
- Derive the limits from the first and last selected values.
- Support filling every line or existing note positions.
- Display a non-destructive visual preview.
- APPLY, ROLL AGAIN and CANCEL.
- Enter, R and Escape shortcuts within the preview context.
- APPLY creates one undoable operation.
- Generated values remain fixed after applying.
- Preserve unrelated notes, effect commands and tracks.

Validate compatible effect commands and their legal parameter ranges. Never randomly generate invalid effect commands.

Audible preview is deferred. The song must remain unchanged during visual preview.

## 3. Mandatory independent engineering review refinements

These are implementation requirements, not additional owner approval checkpoints.

### R01 — Cloud notes and interrupted saves

The three-way notes comparison is approved in principle, but must be hardened against interrupted transactions and delayed cloud synchronisation.

Specifically:

- Distinguish a genuinely absent notes file from an unavailable, unreadable or partially synchronised file.
- Never overwrite an unavailable file on the assumption that it is missing.
- Persist sufficient transaction and revision information to recover when the app stops between writing the song, Song Notes.md and Project.json.
- Prevent an older cloud copy from being mistaken for a new external edit.
- Recheck the external revision immediately before committing changes.
- Preserve conflicting versions before replacement.
- Handle intentional deletion, empty notes, Unicode, repeated lines and simultaneous edits.
- Ensure merged notes cannot silently exceed the existing song notes capacity.
- Bound the computational and memory cost of comparison and merging.

Do not claim that ordinary cloud folders provide distributed locking or automatic song merging. Only notes merging is in scope.

Conflicting song saves must be refused or saved as an explicitly separate copy.

### R02 — HELIX dependency integrity

Archived projects must reproduce the intended wavetable, not simply find a file with the same name.

- Record the identity and content hash of each collected wavetable.
- Prefer verified project-local assets when opening a portable project.
- Detect changes to original external files.
- Do not substitute an unrelated file silently.
- Require explicit confirmation for replacement assets.
- Handle duplicate filenames, WAV folders and relocated projects.

Test using deliberately different wavetables with identical filenames.

### R03 — Archive integrity and extraction

Use a reliable streaming archive implementation.

Prefer an established ZIP/ZIP64 implementation compatible with the project's licensing and platforms, where practical.

If ZIP64 is not included, document and enforce all applicable size and entry-count limits before writing.

Requirements:

- Bounded memory usage.
- Cancellation during large files.
- Temporary-file creation.
- Available-space checks.
- SHA-256 verification.
- Read-back verification.
- Final atomic publication where supported.
- Safe recovery from failed or interrupted writes.

Extraction must reject unsafe paths, directory traversal, links escaping the destination, duplicate names, unreasonable expansion sizes and malformed archives.

Do not overwrite existing projects.

Distinguish between:

- Archive integrity verified.
- Required Paula assets collected.
- External third-party plug-in dependencies still required.
- Audio render completeness.

Never describe an incomplete project as completely backed up.

### R04 — Historical installer verification

Do not rely solely on a matching executable hash to declare an installer verified.

Record:

- Installer SHA-256.
- Paula version and build commit.
- Platform and architecture.
- Available signing information.
- Appropriate verification of the complete application bundle or its declared package contents.

An unverified installer must remain clearly labelled.

Never download or execute installers automatically.

Never bundle third-party AU/VST binaries, licences or proprietary external plug-in libraries.

### R05 — Real-time audio protection

All storage, hashing, verification, archive and cloud operations must remain outside the real-time audio thread.

Validate using a representative busy project containing:

- Multiple instruments.
- Hosted plug-ins.
- Mixer groups and sends.
- Automation.
- PW.6 modulation banks.
- External HELIX wavetables.

Measure audio processing deadlines during archive creation, hashing and background file activity.

Test cancellation, slow storage and failed storage.

No additional audio-thread allocation, blocking or unexplained dropouts.

Capture a coherent project snapshot, so the archive, instrument exports and optional rendered audio represent the same project revision even if the owner continues editing.

### R06 — Local crash recovery

Keep emergency crash-recovery autosaves on reliable local storage.

User-configurable project and backup locations must not compromise local crash recovery when an external drive is disconnected or a cloud provider becomes unavailable.

Clearly distinguish:

- Crash-recovery autosaves.
- User-configurable backups.
- Project version history.
- Portable project archives.

Changing a storage location must never silently move or delete existing files.

## 4. Implementation scope and sequence

Create the proposed `pw/wp3-storage` development branch from the reviewed `pw/mod-v4` baseline.

Proceed continuously through:

1. Configurable storage locations.
2. Project folders and project history.
3. Cloud-compatible folders and Song Notes synchronisation.
4. COLLECT ALL & SAVE.
5. Portable archive opening and dependency resolution.
6. Historical installer management.
7. Keyboard shortcut discoverability.
8. Random FX fills and non-destructive preview.
9. Integrated testing and documentation.

Reuse existing functionality where possible.

Do not stop after every individual component unless a genuine unresolved architectural or owner decision prevents safe continuation.

## 5. Interface requirements

Implement the approved POLAR proof of concept faithfully.

Preserve:

- Existing transport and navigation.
- Mixer and instrument layouts.
- Unified PW.6 modulation system.
- Floating AU/VST windows.
- Existing NOTES and BUGS & REQUESTS functionality.
- Existing POLAR control conventions.

Do not redesign unrelated pages.

Supply actual implemented application screenshots at the supported display sizes, including 1280 × 800 and 1440 × 940.

The HTML prototype is a design reference, not a substitute for native application evidence.

## 6. Validation

Complete the approved implementation plan's automated testing and focused acceptance checklist.

Additionally demonstrate:

- Existing songs remain compatible.
- Original project files remain unchanged during archive creation.
- Portable projects reopen from another location.
- Archived modulation, automation and plug-in settings remain intact.
- A different wavetable with the same filename is not silently substituted.
- Interrupted notes saves recover safely.
- Cloud conflicts cannot silently overwrite newer notes.
- Archive corruption and unsafe extraction are detected.
- Storage failure and cancellation preserve the original project.
- Random fills preview without modifying the song.
- Random fill APPLY, undo and redo behave correctly.
- No regression to playback, mixer routing, PDC or heritage DSP.

Run the relevant Linux regression suites, Clang/FMA preflight and applicable sanitizer checks.

Report actual pass, fail and untested counts. Prototype tests and simulated results must not be presented as native Mac validation.

## 7. Protect PW.6

The current owner-testing build remains:

**1.01.0-beta.3.1-pw.6 — a1446fc**

GitHub Actions run 51800112596.

The owner is continuing studio testing independently.

Preserve this build and earlier downloadable fallbacks.

NEW-075's native confirmation remains outstanding and must be included in the next consolidated validation run.

Do not change the existing downloadable candidate or assume PW.6 has received final owner acceptance.

## 8. Deferred work

Keep the following on the roadmap, outside this implementation package:

- D7 independent per-track triplet grids.
- Twisted Drum Lab.
- Mobile companion application.
- Animated logo.
- Graphite and Silver skins, Modern and Heritage variants.
- Colour customisation.
- Shared DSP architecture migration.

Continue working exclusively on POLAR.

## 9. Delivery and efficiency

The proposed implementation and testing estimate is accepted as a planning estimate, not a fixed deadline.

Prioritise working functionality and reliable integration over excessive documentation and repeated checkpoints.

At the end, provide one consolidated review package containing:

- Implementation summary.
- Exact commits.
- Requirements coverage.
- Actual implemented screenshots.
- Automated test evidence.
- Remaining defects and limitations.
- Focused owner acceptance checklist.
- Updated STATUS.md, roadmap and original numbered requirement register.

Prepare for one future consolidated PW.7 candidate incorporating the approved PW-WP3 features and any outstanding PW.6 studio corrections.

**Do not trigger paid Mac CI, package a DMG, publish a release or merge to main without explicit owner authorisation.**

Stop only when the consolidated implementation is ready for independent ChatGPT review, or when a genuine blocker requires an owner decision.

Proceed now.