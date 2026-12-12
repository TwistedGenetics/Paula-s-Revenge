# Test Build 4 — Owner Feedback: Native Plugin Editor Corrections and Instrument Plugin Integration

The owner has identified two defects during macOS testing of Test Build 4 (1.01.0-beta.3.1-test.4, source commit c9ce4dd) and requested an additional feature.

## 1. FX plugin editor does not appear immediately

**Observed behaviour:**

When loading or selecting an AU/VST3 plugin within the FX page, the native plugin interface does not appear immediately.

The owner must navigate away from the FX page and return before the plugin becomes visible.

**Expected behaviour:**

- Automatically display the native editor when the plugin finishes loading.
- Selecting an occupied FX slot immediately displays its associated editor.
- No additional clicks, page navigation or manual refresh required.
- Switching between occupied slots displays the correct editor.
- Replacing a plugin displays the replacement editor.
- Loading an existing song restores the appropriate editor when its FX page opens.

Investigate editor creation, visibility, parent attachment, asynchronous loading callbacks, initial layout, resized callbacks and repaint handling.

Do not use arbitrary delays, repeated polling or continuous repainting to conceal the underlying issue.

## 2. DETACH causes the plugin editor to disappear

**Observed behaviour:**

After pressing DETACH, the plugin interface disappears and does not reappear.

**Expected behaviour:**

- DETACH opens the native plugin editor in a visible, separate floating window.
- The window appears in front of the host application.
- The embedded page correctly indicates the detached state.
- ATTACH returns the editor to its embedded location.
- Closing the floating window allows the editor to be reopened or attached again.
- Repeated DETACH/ATTACH operations remain reliable.
- Plugin parameters, automation mappings and processing state remain intact.
- Audio processing continues without interruption.

Investigate the complete editor ownership and lifetime sequence, including PluginHost::embedEditor, native window creation, component reparenting, visibility callbacks, onEmbedGone, editor destruction and floating window ownership.

Ensure that a destruction callback cannot accidentally invalidate a newly created or attached editor.

If a plugin requires editor recreation rather than reparenting, this is acceptable, provided the underlying processor instance and its state are preserved.

## 3. New owner requirement — Instrument plugin editor integration

The owner wants the same native plugin editor functionality available for AU/VST3 instrument plugins as for AU/VST3 effects plugins.

Extend the existing POLAR instrument plugin page to support native embedded editors.

### Required functionality

- Automatically display the instrument plugin's native editor when the instrument is loaded or selected.
- Display the correct editor when switching between plugin instruments.
- Embed the editor within the existing instrument plugin workspace.
- Provide DETACH and ATTACH buttons matching the FX page.
- Allow the instrument editor to open in a separate floating window.
- Allow resizing where supported by the plugin.
- Preserve the plugin editor's native aspect ratio.
- Correctly handle Retina and HiDPI displays.
- Allow repeated attachment and detachment without losing settings.
- Restore editor availability when reopening a song.
- Preserve MIDI input, note triggering, automation and modulation.
- Continue audio processing while changing editor presentation.

### Interface requirements

Match the existing approved POLAR FX page styling:

- Illuminated cyan selected button outlines.
- Cyan outlined DETACH and ATTACH buttons.
- Modular section borders.
- Consistent recessed panel backgrounds.
- Consistent typography and spacing.

Retain existing instrument-specific controls and functionality.

Do not introduce unnecessary navigation buttons or redesign unrelated instrument pages.

If a native plugin editor is too large for the available workspace, use appropriate supported resizing, aspect-ratio-preserving scaling, scrolling or floating-window presentation.

Never stretch, crop important controls or redesign a third-party plugin's native interface.

## 4. Shared native plugin editor architecture

Both FX plugins and instrument plugins should use a common native editor hosting and lifetime-management mechanism wherever practical.

Do not independently duplicate the existing problematic FX hosting implementation.

The shared mechanism should manage:

- Editor creation.
- Initial visibility.
- Embedded editor attachment.
- Floating-window ownership.
- DETACH and ATTACH.
- Editor recreation where necessary.
- Resizing and DPI handling.
- Editor focus.
- Plugin replacement and removal.
- Instrument and FX slot switching.
- Asynchronous loading completion.
- Safe editor destruction.
- Application shutdown.

Preserve the distinction between instrument processors and effects processors, including their existing routing and processing behaviour.

The editor presentation must remain independent of the underlying audio processor's lifetime.

Changing between embedded and detached presentation must not reset or recreate the processor unnecessarily.

Avoid a broad audio architecture migration. Keep changes focused on editor hosting and presentation.

## 5. Automation and modulation consistency

Both instrument and effects plugin editors must support the existing approved automation functionality.

Verify:

- Plugin parameter selection.
- Recorded knob movements.
- Graphical automation visibility and editing.
- Automation bypass and enable.
- Clearing automation.
- Undo and redo.
- Existing MIDI and modulation mappings.
- Cmd+Alt+A host-owned context-menu fallback.
- Consistent behaviour in embedded and detached windows.

Do not record the same parameter movement twice.

Preserve existing command-backed automation and do not silently convert existing song data.

Automation stars remain exclusively within the AUTOMATION parameter list.

## 6. Mandatory regression coverage

Reproduce the two original owner-reported FX defects before implementing corrections.

Add equivalent regression coverage for both instrument and effects plugins.

Test:

1. Initial AU plugin insertion.
2. Initial VST3 plugin insertion.
3. Immediate native editor visibility.
4. Switching between occupied FX slots.
5. Switching between plugin instruments.
6. Repeated DETACH/ATTACH cycles.
7. Closing and reopening floating windows.
8. Leaving and returning to instrument and FX pages.
9. Removing or replacing an embedded plugin.
10. Removing or replacing a detached plugin.
11. Loading another song while an editor is detached.
12. Application shutdown with attached and detached editors.
13. Preservation of plugin settings.
14. Preservation of automation and modulation.
15. Retina rendering and window resizing.
16. MIDI and note triggering for instrument plugins.
17. Uninterrupted audio processing during editor presentation changes.
18. Opening an instrument editor and an FX editor within the same session.
19. Repeated switching between instrument and FX editors.
20. Correct handling of stale asynchronous callbacks.

Where practical, implement native integration tests using actual hosted AU and VST3 plugins.

Apple's built-in Audio Units may be used for macOS validation, together with suitable legally available instrument and effect test plugins.

Use native memory-safety and lifetime testing where supported.

The previous Linux layout tests did not reproduce the owner-reported native editor defects. Linux validation alone is not sufficient evidence that these issues are corrected.

## 7. Engineering restrictions

- Preserve approved POLAR appearance, glowing buttons and modular section borders.
- Preserve existing EQ and FX layouts.
- Preserve existing instrument functionality.
- Do not redesign third-party plugin interfaces.
- Do not unnecessarily recreate underlying audio processors.
- Do not introduce audio-thread allocation, blocking operations or unnecessary locking.
- Preserve automation and modulation behaviour.
- Preserve existing song compatibility.
- Preserve all 152 heritage reference renders.
- Preserve CHOPPAGE.
- Leave other skins unchanged.
- Do not introduce project-format changes.
- Do not activate experimental DSP.
- Do not weaken or remove existing regression tests.
- Do not introduce unused experimental controls.

## 8. Repository and documentation

Register the two FX editor defects separately in the engineering issue register.

Register instrument plugin editor integration as a new owner-approved feature linked to PG-022.

Link the relevant requirements and corrections to GitHub issue #6.

Update the interface alignment register and owner-feedback checklist.

Capture actual application screenshots showing:

- An embedded AU instrument editor.
- An embedded VST3 instrument editor.
- A detached instrument editor.
- An embedded AU/VST3 effects editor.
- A detached effects editor.
- Both instrument and effects ATTACH/DETACH states.

Screenshots must come from the running application rather than generated mockups.

## 9. Continuous development and delivery

The owner authorises implementation of all requirements in this brief.

Continue autonomously through:

- Reproduction.
- Root-cause investigation.
- Shared editor hosting implementation.
- FX editor corrections.
- Instrument plugin editor integration.
- Regression testing.
- Documentation.
- Consolidated engineering review preparation.

Do not stop after individual stages.

Do not request further routine implementation approval.

Do not create separate builds for individual corrections.

Include all changes in the next consolidated owner-feedback build, alongside any further approved Test Build 4 feedback.

Respect GitHub Actions budget restrictions, Music Production Protection and existing packaging authorisation requirements.

Both FX defects and the new instrument editor functionality remain subject to native validation and final owner acceptance.

Proceed immediately.
---

## Update — Checkpoint 13 independent review (12 Dec 2026, 14:44): docs/tasks/BETA_3_1_CP13_INDEPENDENT_REVIEW.md

Provisional acceptance of NEW-037, NEW-038, PG-025 and the shared editor host (native validation and owner confirmation
pending); decisions 1-5 retained (KNOBS AND AUTO, EDIT opens the instrument page, shared host, real VST3 / AU tests kept,
plug-in windows in front - validate multi-monitor, full screen, app switching, focus). Still to do under this task: a larger
usable editor workspace in the existing POLAR pages (collapsible nonessential controls, a reversible expanded editor view; every
control still reachable; normal layout and approved design kept; no stretching or cropping; no wider redesign); NEW-039 (AUv3
instruments: reuse the FX background-load path; cancellation, replacement, stale callbacks, failures, shutdown; defer if it
needs a significant architecture migration); tests extended, none weakened, no native claim from Linux; prepare one
consolidated Test Build 5 candidate (Test Build 4 kept as fallback; packaging approval, budgets and Music Production Protection
as before; no separate builds). Run continuously.
