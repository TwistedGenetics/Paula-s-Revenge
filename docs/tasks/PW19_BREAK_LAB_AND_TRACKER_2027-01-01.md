_Brief from ChatGPT, sent by Jamie, 1 January 2027, 15:02. The approved prototype: docs/design/approved-polar-break-lab-2027-01-01/. Word for word:_

# PAULA — POST-RC1 DEVELOPMENT
## Break Lab modernisation and tracker workflow corrections

The owner has approved ChatGPT's interactive proof of concept:

**Paula_POLAR_Break_Lab_POC.html**

The approved design must be followed closely. Do not reinterpret it or produce an alternative visual design.

RC1 has successfully been delivered and remains our stable rollback build. Undertake this development on a separate branch.

## 1. Correct the BLOCK VIEW dropdown

The owner reports that the VIEW dropdown in the BLOCK panel does not work correctly.

Correct all four display modes:

- FULL
- VIEW 1/2
- VIEW 1/4
- VIEW 1/8

Add previous and next page controls, with a clear page number and visible line range, as shown in the approved prototype.

Changing the view must not change the block's actual length, timing, notes or effects.

Preserve the existing navigation shortcuts:

- Option + Shift + Left/Right: previous/next page.
- Page Up/Page Down, including the MacBook Fn + Up/Down equivalents.

Add the following owner-approved shortcuts, subject to checking the complete existing shortcut registry for conflicts:

- Cmd + Option + 1: FULL.
- Cmd + Option + 2: VIEW 1/2.
- Cmd + Option + 3: VIEW 1/4.
- Cmd + Option + 4: VIEW 1/8.

If a conflict exists, report it rather than silently replacing an existing command.

Update the searchable Keyboard Shortcuts window and integrated manual.

Ensure keyboard commands respect the active focus area.

## 2. Correct tracker FX character alignment

The owner has supplied a screenshot showing the FX placeholder dots not lining up with the FX cursor and entered characters.

Correct the underlying character geometry.

The following must share identical horizontal positioning and vertical baselines:

- Empty placeholder dots.
- Entered hexadecimal digits.
- FX command letters.
- The individual character selection cursor.
- FX1 and FX2 column positions.

Do not implement separate positioning offsets for individual characters.

Use consistent character-cell metrics for painting, cursor positioning and mouse hit-testing.

The correction must work with different window sizes, track display modes, FX2 enabled or disabled, BIG VIEW and custom colour schemes.

## 3. Modernise BREAK into BREAK LAB

Replace the presentation of the existing BREAK page with the approved BREAK LAB design.

Use the supplied HTML prototype as the authoritative visual reference for:

- Panel positions and proportions.
- Button appearance.
- Dial appearance.
- Typography.
- Waveform presentation.
- Slice marker colours.
- Pattern preview.
- Inspector arrangement.
- Spacing and alignment.
- Focus and selection states.

Retain the established application-wide POLAR styling and TG CHROMA colour system.

Do not introduce a new skin or hard-coded colours that bypass the theme system.

The four editing sections are:

**SLICE | GROOVE | LAYER | PATTERN**

The main waveform and pattern preview remain visible when switching between these sections.

Retain Cmd+6 as the page shortcut.

## 4. Reference the owner's Twisted Polyend Tracker Break Lab

The owner particularly likes the features developed for the Twisted Polyend Tracker and wants their equivalents in Paula.

Repository:

https://github.com/TwistedGenetics/Twisted-PolyEnd-Tracker

Review the latest relevant implementation, including the v1.24.0 development and subsequent applicable Break Lab improvements.

Reference documentation includes:

- docs/guide/Milestone_1_Break_Lab_and_Sample_Tools.md
- docs/guide/Break_Lab_Groove.md
- docs/guide/Milestone_8_Jungle_Tools.md
- docs/guide/Milestone_9_Sounds_and_Slices.md
- docs/guide/Milestone_10.md
- docs/release/RELEASE_NOTES.md

Reuse suitable owner-developed algorithms where practical, subject to compatibility and licence requirements.

Do not import Polyend's hardware-specific memory limitations, unrelated features or interface restrictions into Paula.

## 5. Waveform and slice editing

Implement or retain:

- Automatic transient detection.
- Sensitivity adjustment.
- Equal divisions: 4, 8, 16, 32 and 64.
- Editable source bar length.
- Source tempo.
- Add, move and delete slice markers.
- Zero-crossing assistance.
- Zoom.
- Slice locking.
- Individual slice selection and audition.
- Automatic classification of kicks, snares, hats and other hits.
- Manual correction of classifications.
- Theme-aware slice colours.

A locked slice must remain where the user positioned it when detection is performed again.

Ensure slice numbering remains consistent with the tracker notes that trigger those slices.

## 6. SLICE inspector

Provide the approved individual slice controls:

- Gain.
- Pitch.
- Reverse.
- Lock.
- Akaizer stretch.
- Filter.
- Bit depth.
- Attack.
- Decay.
- Grain cycle.
- Crossfade.
- Target note length.
- Keep Time.
- Play Slice.
- Apply settings to all slices.
- Reset Slice.
- Reset All.

Use the existing Paula timestretch and sample-processing implementations where suitable.

Keep processing non-destructive during editing and audition.

**KEEP SLICES** retains marker information.

**SAVE NEW** creates a separate processed sample instrument without modifying the original source.

Where processed slice settings cannot be represented by conventional tracker commands, provide an explicit rendered-sample workflow rather than silently dropping the processing.

## 7. GROOVE inspector

Bring the Polyend Break Lab groove extraction workflow into Paula.

Include:

- Get Groove.
- Visual timing graph.
- Amount.
- Selected track or all tracks.
- Timing on/off.
- Volume on/off.
- Apply to preview.
- Save Groove.
- Reset.

Use Paula's existing timing and volume command capabilities where appropriate.

Preserve the natural timing of a break when requested, rather than automatically quantising every hit.

Do not reintroduce independent track grids or independent time signatures.

Protect existing timing edits and expose any limitations or replacement behaviour clearly before applying changes.

## 8. LAYER inspector

Allow the user to select another instrument or break and layer matching drum hits.

Provide:

- Layer instrument selection.
- Layer level.
- Independent enable/disable for kicks, snares, hats and other hits.
- Audition of the selected slice with its layer.
- SAVE NEW.

Support both:

- A single drum hit layered under the selected hit type.
- A sliced break providing matching hits.

The source samples must remain unchanged.

Remember non-destructive Break Lab settings with the project wherever practical, with appropriate project compatibility.

## 9. PATTERN inspector

Preserve the existing Paula Break Lab tools and incorporate the relevant Polyend equivalents.

Include:

- Cut Up.
- Ghost Notes.
- Random Slices.
- Ratchets.
- Shuffle.
- Ghost Roll.
- Half-Time.
- Double-Time.
- Rotate.
- Humanise.
- Morph.
- Shift Time.

Retain the existing jungle and drum-and-bass styles, including:

- '94 Rollers.
- '96 Techstep.
- Amen Chops.
- Drill'n'Bass.
- '93 Hardcore.
- Ragga.
- Liquid.
- Classic '94.
- Roller.
- Two-Step.
- Half-Step.
- Garage.

Each tool must have meaningful parameters appropriate to its operation. Refer to the Polyend implementation for its established behaviour.

The HTML demonstrates the approved visual arrangement; its simulated pattern operations are not reference DSP or sequencing implementations.

## 10. Pattern preview and tracker integration

The approved pattern preview is central to the new workflow.

Include:

- 1, 2 and 4-bar views.
- Individual slice placement.
- Selected bar highlighting.
- Write Beat.
- Mutate.
- Re-roll Bar.
- Copy Bar and Paste Bar.
- Preview playback and Stop.
- Undo and Redo.
- Destination track selection.
- Exact timing or 1/16-grid timing.

Preserve the existing Paula export actions:

- CHOP HERE.
- MAKE BLOCK.
- TO PHRASE.
- 4 VARIATIONS.

Users must be able to generate and edit a pattern in Break Lab and then transfer it into the normal tracker sequencer.

The transferred pattern must remain editable as conventional tracker notes and effect commands.

Protect other instruments and occupied destination cells. Ask before performing destructive replacement.

Preview operations must not unexpectedly rewrite the actual song.

Handle timing collisions explicitly. Do not silently drop hits.

Ensure all operations participate in the existing undo system.

## 11. Protect previously accepted functionality

Do not redesign or regress:

- CHOPPAGE.
- Twisted Drum Lab.
- Unified modulation.
- Instrument processing.
- Mixer.
- Existing sample editor features.
- Existing project compatibility.
- Custom colour schemes.
- Anti-click behaviour accepted in RC1.
- Heritage audio engines.

The new BREAK LAB is an evolution of Paula's existing BREAK page, not a replacement for CHOPPAGE or Drum Lab.

## 12. Development and testing strategy

Use RC1 as the working baseline.

Reuse existing functionality, timing mechanisms, sample-processing code and build infrastructure wherever possible.

Prioritise:

1. VIEW dropdown and navigation correction.
2. FX character alignment correction.
3. Implementation of the approved Break Lab layout.
4. Existing Break Lab features integrated into the new layout.
5. Polyend-derived slice, groove, layer and pattern enhancements.
6. Project persistence and sequencer integration.

Keep changes reviewable and separated into sensible commits.

Use focused regression checks for the changed functionality.

Do not establish another testing framework or restart previously completed general anti-click research.

Do not require the owner to repeat previously passed studio acceptance tests.

If the implementation requires a significant departure from the approved design, or introduces a material project compatibility limitation, bring that specific decision back for review.

## 13. Independent review and delivery

Before requesting another native Mac build, provide ChatGPT with:

- Source branch and commit.
- Implementation report.
- Screenshots of all four Break Lab tabs.
- Screenshots of the corrected VIEW dropdown and FX alignment.
- Feature comparison against the approved prototype and Polyend Break Lab.
- Focused test results.
- Any remaining limitations.

Do not mark functionality complete solely because it looks correct.

No paid native build, merge to main or public production release is authorised by this prompt.

**The design is approved. Proceed with the next development phase while preserving RC1 as the stable rollback version.**
