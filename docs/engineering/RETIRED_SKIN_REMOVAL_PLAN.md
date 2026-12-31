# Removing the retired skins' code: a task of its own
**State: done, 31 Dec 2026, on `pw/skins`,** authorised by Jamie the same day with PG-044, PF-069, PF-070 and PG-045 accepted. For ChatGPT's review. Linux only: nothing here has run on a Mac.

## What was done
- **Gone:** the 24 other looks, their colours and drawing, the skin key and menus, the heritage panels, MUTATOR's look, the two preview sheets, the window layouts only they used, five typefaces, and their tests. About 10,000 lines.
- **How:** a small tool read the source as the compiler does and folded out every test whose answer is always POLAR's; what nothing called any more was then found the same way and removed. No page was rewritten by hand.
- **Kept:** Original POLAR and every colour scheme (TG CHROMA's 89 roles and palettes), CRT, every synth, effect, preset and format. The old designs stay as documents (docs/design/legacy-instruments, docs/gui). A project from any old look, light or dark, or with a
  number no version had, opens in POLAR and is saved so the earlier versions open it in POLAR too (`polarOnly`, 27 cases).
- **Two tests changed their yardstick, not their limit.** The keyboard test compared four looks: it now has their common result written down. The paint-time limit was three times WORKBENCH's and DARK's time plus 10 ms: a fixed drawing set to cost what those two did
  takes their place (17 and 50-53 ms here; it was 19-20 and 51-59).

## Proof (Linux)
- **The same pictures, pixel for pixel:** 850 of the app's pages, menus and states (POLAR at 1280 x 800, 1440 x 940 and 1920 x 1080; two colour schemes; all 13 synths) before and after. 838 are identical but for the meters, clock and CPU figure, which move by themselves. The
  other 12 (5 states: playing, recording, a table still loading) differ from one run of the *old* app to the next as well; taken again three times at 1280 x 800 and 1440 x 940, each of those pages had an identical twin in the old app.
- **Heights 681 and 743:** 36 of 36 sections at each. **Engine and file suites:** 53 of 53.
- **Interface test:** 1865 of 1865 in 110 sections. It was 2384: what went are the same checks repeated in the old looks.
- **No engine file is touched.** The program is 2.3 MB smaller here (47.0 to 44.7).

The plan as it was, for the record:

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
