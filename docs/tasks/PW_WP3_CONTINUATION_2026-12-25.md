_Received from the owner 25 Dec 2026, 17:06; word for word below._

# PAULA — PW-WP3 Roadmap Continuation

## Owner authorisation — 25 December 2026

I am continuing studio acceptance testing of PW.6.

Rather than waiting for my results, proceed with the architecture, design and implementation preparation for the next outstanding roadmap package: **PW-WP3 — Project Storage and Management**.

Continue in a single development stream. Do not trigger another Mac build.

## 1. Protect the current build

The current owner-testing candidate is:

- Version: 1.01.0-beta.3.1-pw.6
- Build commit: a1446fc
- GitHub Actions run: 51800112596

Preserve this candidate and all previous downloadable fallbacks.

NEW-075 remains subject to native confirmation at the next consolidated build. Do not initiate a build solely to confirm this test correction.

Do not assume PW.6 has received final owner acceptance.

## 2. Roadmap requirements

Read and reconcile:

- CLAUDE.md
- STATUS.md
- docs/engineering/ROADMAP.md
- docs/engineering/PRODUCTION_WORKFLOW_REGISTER.md
- docs/tasks/PRODUCTION_WORKFLOW_PROGRAMME_2026-12-17.md
- Original numbered owner feedback and relevant design documents.

Retain all original numbered PDF requirements and approved owner decisions.

The primary scope of this checkpoint is PW-WP3, corresponding to PW11.

### Item 6 — Configurable storage locations (PF-030)

Design an integrated storage settings page allowing the owner to configure appropriate locations for:

- Songs and projects.
- Samples.
- Instruments.
- Synth and effect presets.
- Audio exports and rendered stems.
- Bounced and resampled audio.
- Autosaves and backups.
- Project archives.
- Feedback reports and attachments.

Audit existing storage preferences before proposing additional settings.

Include:

- Browse and change location.
- Open location in Finder.
- Restore defaults.
- External drive support.
- Validation of folder availability and permissions.
- Safe handling of disconnected drives.
- Persistent location preferences.

Changing preferences must not silently move, overwrite or delete existing files.

### Item 7 — COLLECT ALL & SAVE (PF-031)

Design a complete portable project archive facility.

The aim is to allow the owner to back up an entire production and reopen it in the future or on another compatible computer.

Investigate collecting:

- Song and arrangement data.
- Required samples and instrument assets.
- Built-in instrument and effect settings.
- Automation and modulation assignments.
- Hosted AU/VST plug-in state where supported.
- Project notes.
- Relevant external resources.
- A project manifest.
- Paula version and build identification.
- The verified historical Paula installer, when available.

**Owner decision D5 remains binding:** inclusion of the historical installer is optional and enabled by default when an appropriate installer is available.

Do not automatically redistribute third-party plug-in binaries. Instead, record plug-in names, formats, identifiers, versions and missing dependencies.

The archive must be checked for completeness before reporting success.

Provide a portable relative-path strategy, integrity verification, cancellation, progress reporting and safe recovery from interrupted operations.

Never damage the original project or its source files.

### Item 46 — SONG NOTES

The existing NOTES functionality has already been implemented.

Preserve it and incorporate it into the project storage design without unnecessarily redesigning it.

### Item 47 — Cloud project folders and remote notes (PF-052)

Follow owner decision D14:

- Cloud-compatible project folders and remotely editable notes first.
- Mobile companion application later, under deferred PF-053.

Investigate support for locally synchronised folders such as iCloud Drive, Dropbox and OneDrive.

The first implementation should not require Paula to operate its own cloud service, authentication infrastructure or subscription system.

Propose a human-readable Song Notes.md file that can be edited externally, including from an iPhone.

Define behaviour for:

- Offline operation.
- External notes changes.
- Simultaneous edits.
- Synchronisation conflicts.
- Missing or temporarily unavailable files.
- Project relocation.
- Reopening projects.
- Preventing accidental overwrites.

Cloud storage must be entirely optional. Local projects must continue working independently.

## 3. Architecture and compatibility

Audit the existing project file format, embedded samples, persistent instrument origins, version-gated chunks, backup procedures, plug-in state and autosave behaviour.

Reuse existing functionality wherever practical.

Requirements:

- Backward compatibility.
- No destructive file migrations.
- No silent modification of existing songs.
- Verified backups before format upgrades.
- Transactional file writing where appropriate.
- No filesystem or archive operations on the real-time audio thread.
- No interruption to playback caused by background file operations.
- Clear handling of missing assets and plug-ins.
- No regression to existing project loading or saving.

Pay particular attention to projects containing the new PW.6 modulation banks.

## 4. POLAR visual proof of concept

Produce proper visual concepts using Paula's existing POLAR interface, not a generic application mock-up.

Show:

1. Storage location settings.
2. COLLECT ALL & SAVE dialogue.
3. Project archive contents and options.
4. Archive progress and verification.
5. Missing assets and plug-in dependency warnings.
6. Cloud project folder settings.
7. Song Notes and external editing/conflict handling.

Provide an interactive HTML proof of concept where practical, together with screenshots committed to the repository.

Make the workflow understandable without requiring technical knowledge of file management.

Preserve the approved POLAR appearance, navigation and existing control conventions.

Do not work on alternative skins.

## 5. Other outstanding roadmap items

While reviewing the roadmap, prepare concise proposals for:

- Item 21, finding F1 — keyboard shortcut discoverability through Cmd+K.
- Item 48 — random FX value fills and preview before applying changes.

Do not implement either without agreement on the proposed behaviour.

Keep the following outside this checkpoint:

- D7 independent per-track triplet grids.
- Twisted Drum Lab implementation.
- Mobile companion application.
- Animated logo.
- Graphite and Silver skins, Heritage variants and colour customisation.
- Shared DSP architecture migration.

These remain on the roadmap and are not cancelled.

## 6. Validation plan

Prepare focused acceptance tests covering:

- Existing project compatibility.
- Custom storage locations and persistence.
- Disconnected external drives.
- Project archive creation and integrity.
- Reopening an archived project from another location.
- Missing samples and AU/VST plug-ins.
- Installer inclusion and exclusion.
- Cancellation and failed writes.
- Cloud folder availability.
- External notes editing and conflicts.
- Preservation of automation and modulation.
- Original files remaining unchanged.

Avoid unnecessary repetition of previously passed studio tests.

## 7. Development efficiency

I want development to continue efficiently, without unnecessary checkpoints, repeated builds or lengthy theoretical reports.

Use one consolidated architecture and design review.

Do not spend days producing documentation where a straightforward design and working proof of concept would establish the requirement.

This authorisation covers architecture, source audit, visual prototypes and implementation preparation.

It does not yet authorise production storage changes, file-format migrations or modification of the PW.6 candidate.

## 8. Deliverables

Commit the planning and design documents using a non-build-triggering approach.

Produce:

- PW_WP3_ARCHITECTURE.md
- PW_WP3_IMPLEMENTATION_PLAN.md
- POLAR interactive proof of concept and screenshots.
- Focused acceptance checklist.
- Updated roadmap and requirement register.
- Estimated implementation effort.
- A short list of any genuine owner decisions required.

Stop for one consolidated independent ChatGPT review and owner approval of the design before production implementation.

No paid GitHub Actions Mac build, DMG packaging, release or merge is authorised.

Continue now.