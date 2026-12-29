# PAULA — PW.12 FINAL CORRECTIONS AND STUDIO DELIVERY

## 1. Independent engineering review

ChatGPT has reviewed branch `pw/pw12`, commit `f7f7644`.

The owner is pleased with progress and accepts the implementation direction.

Reported Linux verification:

- GUI: 2,378 / 2,378.
- Engine: 33 / 33.
- Clang/FMA: 24 / 24.
- Existing song playback comparisons: 300 / 300.

Retain all PW.12 corrections already implemented.

The owner's 18 previously passed PW.10/PW.11 studio tests remain accepted. Do not require the owner to repeat these.

## 2. Preset storage safety

ChatGPT identified a potential issue in `StorageLocations.cpp`.

Selecting a default storage folder, such as Dropbox, could cause an existing, differently modified preset file to be overwritten.

Ensure that:

- Existing preset files are not silently overwritten.
- Identical files are safely recognised.
- Conflicting files are preserved.
- Existing application-managed preset saving continues to work.
- Selecting a new default storage location does not move, delete or overwrite existing owner data.

Keep the solution proportionate. Do not introduce a new storage architecture.

## 3. Drum Lab — automatic pattern duplication

The owner has requested an additional workflow improvement.

Currently, extending a Drum Lab pattern creates empty bars. The default behaviour should instead repeat the existing pattern to fill the new length.

Examples:

| Original pattern | New length | Result |
|---|---|---|
| A | 2 bars | A A |
| A | 4 bars | A A A A |
| A B | 4 bars | A B A B |
| A B | 8 bars | A B A B A B A B |
| A B C D | 8 bars | A B C D A B C D |

Requirements:

- Apply to all supported pattern lengths: 1, 2, 4 and 8 bars.
- Copy the complete bar contents across all 16 lanes, including hidden lanes.
- Preserve velocity, pitch, rolls, roll length, micro-timing, FX commands and every other step attribute.
- Duplicated bars must be independently editable.
- The operation must support Undo and Redo.
- Preserve the kit, samples, lane settings, effects and modulation.
- Existing patterns must not be changed when loading older projects.

Provide an **EXTEND WITH EMPTY BARS** alternative, preferably through the existing MORE menu.

Normal length-button operation should duplicate and fill automatically, without repeatedly asking the owner to choose.

Retain the existing confirmation when shortening a pattern would discard programmed steps.

## 4. Drum Lab — individual bar editing

Add three controls alongside the existing BAR selection controls in the STEPS section:

- COPY BAR
- PASTE BAR
- CLEAR BAR

These must follow the existing approved POLAR appearance.

### COPY BAR

Copy the currently selected bar across all 16 drum lanes.

The clipboard must retain all step attributes, including empty steps.

### PASTE BAR

Paste the copied contents into the currently selected destination bar.

- Support copying and pasting between bars within the same pattern.
- Support copying and pasting between different patterns in the same Drum Lab kit.
- Preserve the destination pattern length.
- Allow repeated pasting without copying again.
- Do not change other bars.
- Use appropriate overwrite safeguards.
- Support Undo and Redo.

### CLEAR BAR

Clear only the currently selected bar.

Do not clear other pattern bars, samples, lane effects, modulation or kit settings.

Support Undo and Redo.

### Existing pattern controls

Retain the existing whole-pattern COPY, PASTE and CLEAR functionality.

Clearly distinguish whole-pattern operations from individual-bar operations.

Do not replace the existing pattern clipboard with the bar clipboard.

Ensure that changing pattern lengths, copying bars and pasting bars correctly updates live playback, tracker export, bounce and stem export.

## 5. Interface requirements

Retain the approved Drum Lab interface.

Use existing POLAR:

- Buttons.
- Typography.
- Colours.
- Spacing.
- Selection highlights.
- Responsive layout rules.

Do not introduce another panel or unnecessary menu system.

The new bar controls belong in the STEPS section near BAR 1–8 and should remain accessible on smaller MacBook displays.

## 6. Preserve the successful delivery infrastructure

PW.12 development and the PW.11 delivery branch have diverged.

The successful PW.11 delivery used `integration/pw9-mac`, commit `7584661`.

When integrating PW.12 for delivery:

- Retain the working PW.11 packaging workflow.
- Retain its launch-check corrections.
- Retain the existing studio-beta delivery route.
- Verify the correct PW.12 application code is included.
- Avoid restoring previously problematic delivery infrastructure.
- Do not merge the exceptional studio-delivery branch into main.

The owner does not want another cycle of failed builds caused by unnecessary build pipeline changes.

## 7. Verification and delivery authorisation

The owner authorises:

1. The targeted preset storage safety correction.
2. Drum Lab automatic pattern duplication.
3. Individual bar copy, paste and clear.
4. Focused inexpensive Linux verification of these additions.
5. One combined GitHub-hosted Apple Silicon PW.12 studio delivery build.
6. DMG verification and publication of the downloadable studio artifact.

No additional standalone Mac preflight is requested.

Use the same streamlined delivery approach that successfully produced PW.11. Retain essential compilation, packaging, application-launch and integrity checks without expanding the testing infrastructure unnecessarily.

Do not launch uncontrolled retries if delivery fails.

No development software is to be installed on the owner's MacBook.

## 8. Roadmap continuation

Continue authorised outstanding roadmap work while preparing the studio delivery, where it does not interfere with the frozen delivery candidate.

The following decisions remain unchanged:

- POLAR is the only application skin.
- Approved interface designs remain the standard.
- Independent per-track grids are permanently cancelled.
- Exact modulation timing remains separate research until authorised for integration.
- Previously accepted functionality must remain intact.

Do not reopen completed features or introduce unrelated architectural changes.

## 9. Delivery report

Return:

- PW.12 version and source commit.
- Downloadable Apple Silicon DMG.
- SHA-256 checksum.
- Actual build and launch results.
- Summary of all corrections.
- Updated development roadmap.
- Any genuine unresolved limitations.
- A focused owner studio checklist incorporating the Drum Lab bar operations.

Only ask the owner to test new functionality, corrected defects and directly affected workflows.

Do not repeat previously passed PW.10/PW.11 studio tests.

Proceed without further routine approval checkpoints.