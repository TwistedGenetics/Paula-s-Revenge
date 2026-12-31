# Removing the retired skins' code: a task of its own
**State: prepared, not started.** Owner's rule (27 and 31 Dec 2026): it waits for four of his own checks - mixer strips line up (PG-044), DRAW's grid, SNAP and bends (PF-069), Help > Keyboard Shortcuts (PF-070),
double-click an empty insert (PG-045). It isn't needed for 1.0: `Theme::retiredSkins` is off, nothing in the app turns it on, and a saved old skin opens in POLAR.

## What goes
| Part | Where | Size |
|---|---|---|
| 24 of the 25 skins' colours and choices; bevel, glass, wash, note bars, LED titles, lit encoder | `Source/ui/Widgets.*` (`Theme::Skin`, `setSkinId`, `skinName`, `presentationOf`, `hostOf`) | about 144 `SkinId::` uses, in 3 files |
| The branches drawn only for a skin that isn't POLAR | `EnginePage`, `Panels`, `PatternEditor`, `LanePads`, `MixerPage`, `PluginEditor`, `NotesPanel`, `Tooltips`, `CommandPalette` | `polar()` is asked 335 times in 43 files: most go to one side, the POLAR one |
| The heritage panels | `Source/ui/heritage/` (735 lines), `PanelLook` / `PanelSkin` (52 uses, 4 files) | archived with pictures at `0e20fec`, docs/design/legacy-instruments |
| MUTATOR's look and the two gallery sheets | `ui/modern/ModernTheme.cpp` (half), `ModernControls`, `ModernGallery` | `ModernMainPreview.h` **stays**: the main page's measurements come from it |
| The SKIN menu's lines, already shut out | `PluginEditor.cpp`, `EditorPolarR2.cpp` | 3 places |
| Typefaces only a retired skin used | `Resources/fonts`: Nunito, Space Grotesk; Montserrat, Inter, Atkinson and JetBrains only if a search shows no use | each with its licence file |
| Tests of the retired looks | `polar_only_tests.inl` (the archive's checks), `wear()` | the check that a saved old skin opens in POLAR stays |

## What stays, whatever happens
Every synth, effect, preset, sample, DSP file and format. Colour schemes (`pc()`, `scheme`, the 89 roles). The pixel font (654 uses: module names, the pattern, CRT). The saved skin's number: read, clamped to POLAR,
never refused. The archive and its pictures. Names that sound alike but aren't skins: the MUTATOR synth and its DSP, the heritage **sound** references and `heritage.baseline`.

## Order (each step its own commit, on its own branch from the released source)
1. Pictures of every POLAR page, all 13 synths, 3 window sizes and 3 colour schemes, from the source before: the reference.
2. The skin choice and its menus; `skinId` read and dropped. 3. Heritage and `PanelLook`. 4. MUTATOR's look. 5. The Workbench family's branches, file by file. 6. Typefaces, tests, documents.
After each step: the whole app compiles, and the pictures are the same **pixel for pixel**. A step that changes one is undone, not explained away.

## Proof at the end
Pictures identical; ui2 whole; ctest whole with the 152 heritage renders; 300 legacy songs the same hashes; the app smaller, by how much.
**Time:** about 7 hours of work and 2 of machine time. **Risk:** low for sound (no engine file is touched), medium for looks, which is what the pictures are for. **Best moment:** straight after 1.0, or before the
candidate if the four checks come back with PW.15's results.
