# Skin programme: inventory, shared components and the MUTATOR modernisation specification (checkpoint 8, for review)

Written at Beta 3.1 checkpoint 8 in answer to the checkpoint 7 review s10 (and its s5). **Nothing in the app changes for this
document.** It is a specification with visual references for the owner's and the reviewer's decision. No unrestricted
redesign: each item below is a choice to approve or decline, and the retro skins, the heritage variants and CHOPPAGE are not
touched by any of them.

## 1. Inventory (25 skins; `Source/ui/Widgets.h` SkinId)

| Group | Skins | Where they are | Outstanding |
|---|---|---|---|
| Modern hosts | **POLAR** (gunmetal, Barlow caps), **MUTATOR** (matte black, navy screens, colour A green to colour B cyan, Montserrat) | POLAR revision 2 (`EditorPolarR2.cpp`): provisionally accepted at the checkpoint 4 review, PG-016–020 in. MUTATOR (`EditorModern.cpp`, `layoutModernChrome`): the v1.01 layout plus PG-018 / PG-019 (PAN off the headers, track names in the freed space) and PG-020 (AUDIO dropdown) | POLAR: final acceptance after native owner testing; its deviations list (POLAR_DESIGN_A_R2_IMPLEMENTATION.md s3). MUTATOR: this specification (s3) |
| Heritage variants | MUTATOR HERITAGE, POLAR HERITAGE | Their host's window with each built-in synth's own hardware panel (Presentation::Heritage) | Follow their host; no change of their own proposed |
| Retro skins | WORKBENCH, DARK, KICKSTART 1.3, HIGH CONTRAST, GLASS, MODERN, STUDIO, NEON, HARDWARE, PRISM, BLUEWAVE, PAPER, VIOLET, EMBER, FOREST, PRISM II, AURORA, BOOMBOX, DARK II, GLASS II, DARK III (21) | Unchanged; each keeps its own look (Presentation::Vintage). Their track headers keep PAN (PG-018 applied to MUTATOR and POLAR only) | The owner's decision on PAN in the retro headers (CHECKPOINT_7 s18 item 2) |
| CHOPPAGE | Its own panel under every skin | Unchanged; compared across skins and builds by `tools/gui_audit/compare_chop.py` | None. Kept unchanged (review s10) |

### 1.1 What each skin draws itself, and the pages still in the UI-2 style (by the source, checkpoint 8)

- **The 21 retro skins draw nothing of their own.** None is named anywhere outside `Source/ui/Widgets.cpp` (a search for each
  SkinId). Each is a set of tokens there: colours, one per track, the Style (Bevel, Glass or Flat), the type, and flags
  such as PRISM's note bars. The shared drawing code renders all of them. Their identities therefore live in data, which a
  modernisation of the modern hosts cannot touch by accident.
- **Only the window chrome, the side panels, the pattern, the spectrum and the synth pages branch on the modern hosts.**
  That is `PluginEditor` / `EditorModern` / `EditorPolarR2`, `Panels.cpp`, `PatternEditor.cpp`, `Spectrum.cpp` and
  `EnginePage.cpp` (Presentation: Vintage, Modern or Heritage).
- **The pages still drawn the same under every skin (the UI-2 style, in the skin's colours):** mixer, sample page, sample
  editor, BREAK, automation, CV, MIDI out, chords, live, arranger, params, table, mod, radio, visuals and help (none of their
  files refers to the modern presentation). Bringing any of them to the modern hosts is separate work for later approval
  (roadmap Beta 5), not part of this specification.

## 2. Shared components (reuse without making the skins look alike)

Already shared by the two modern hosts: the modern control kit (`Source/ui/modern/ModernControls.h`: Knob, Key, Tab, HSlider,
Fader, Meter, Led, NumberBox, Dropdown, Spectrum, Waveform, Plate, Text), the theme tokens (`ModernTheme.h`), the AUDIO menu
(`buildAudioModelMenu` / `showAudioModelMenu`, PG-020) and the app menu (`buildAppMenu`). What differs is **placement and
tokens**, not components. So MUTATOR's modernisation is a re-placement of existing components with MUTATOR's own tokens:

| Component | Today in POLAR r2 | Reused for MUTATOR as | Stays MUTATOR's own |
|---|---|---|---|
| AUDIO key (PG-020 dropdown) | First key of the bottom toolbar | The same position (option B) | MUTATOR's dropdown face and type |
| Master level | `MasterDial` + L / R meter in the title rows | The same placement, drawn with MUTATOR's tokens (option B) | Green-to-cyan meter, Montserrat value |
| Stereo separation | AUDIO & MIDI > Stereo Separation (same seven values, same saved setting) | The same menu item (option B) | — |
| RADIO key (PG-016) | Permanent bottom-row key | The same permanent key | MUTATOR's key face |
| Value wells | Single NumberBox wells | **Not proposed** (s3, M3) | − / + keys either side |

## 3. MUTATOR modernisation: the items (references: `evidence/beta3_1_cp8_2026-12-10/skins/`)

The annotated comparison `mutator_vs_polar_r2_annotated.png` numbers the differences M1–M7 on both renders (the checkpoint 7
Linux headless renders at 1440 × 940). `mutator_option_b_mockup.png` is a **pixel mock-up composited from the MUTATOR render**,
not a render of code. Where it adds pattern rows, instrument rows and the RADIO key, it reuses MUTATOR's own pixels, relabelled.

| Item | Today (MUTATOR) | Proposed | Recommendation | Approval |
|---|---|---|---|---|
| **M1** output row | AUDIO, L / R meters, SEP and VOL take two rows (about 99 px at 1440 × 940) | **A:** keep (today). **B:** as POLAR r2: AUDIO first in the toolbar, master level and meter in the title row, SEP in the menu. The 99 px go to the pattern (+4 rows: 19 → 23 at 1440 × 940) and the instrument list (+3 rows: 2 → 5) | B, because it recovers the most height and adds no control. It is the owner's open decision from checkpoint 7 (s18 item 1) | Owner |
| **M2** toolbar | FOLLOW … REC AUTO, MORE; no RADIO | RADIO as a permanent key before MORE, as PG-016 on POLAR; with B, AUDIO first | Yes (consistency with an approved owner request) | Owner (PG-016 was for POLAR) |
| **M3** transport values | − / + keys either side of BPM, SPD, OCT, STEP, TRK | No change | Keep: they are large, high-contrast targets, and part of MUTATOR's identity | — |
| **M4** top row | SAVE MOD, RENDER WAV and MORE as keys | No change proposed. POLAR r2 keeps them in the menu. A question only, because moving them is a workflow change | Keep | Owner, if wanted |
| **M5** section headers | Status dot, left-aligned title | No change (identity) | Keep | — |
| **M6** pattern height | 19 rows at 1440 × 940 | Follows from M1 (B: 23) | — | — |
| **M7** track names | Mixed case, Montserrat | No change (identity) | Keep | — |

**Constraints that hold for every item** (review s10): POLAR's approved proportions untouched; retro and heritage identities
untouched; CHOPPAGE unchanged; RADIO stays a permanent toolbar control; STEPPED, 8-BIT, 8CH GRIT and LED stay inside AUDIO; no
control added to the recovered space (B gives the height only to the pattern and the instrument list).

**If approved (B and M2):** one change to `layoutModernChrome` / `paintModernFront` (`EditorModern.cpp`) that reuses POLAR r2's
placement code paths with MUTATOR's tokens. It comes with before-and-after screenshots from `tools/gui_audit` and the native GUI
step, and ui2_test cases like POLAR's ("SEP and VOL shown" becomes the MASTER level and the menu item; the RADIO key; the AUDIO
key's position). It goes into the next consolidated build only, never a build of its own.

## 4. Approvals outstanding (skins)

1. M1: A or B (the owner's checkpoint 7 decision 1).
2. M2: RADIO on MUTATOR's toolbar.
3. PAN in the retro skins' headers (checkpoint 7 decision 2).
4. POLAR revision 2: final acceptance after native testing, and its deviations list.

## 5. Limits

- The references are Linux headless renders (checkpoint 7) and one composited mock-up. Native renders come with the build
  that carries an approved change.
- The row counts in M1 are measured from the 1440 × 940 render's geometry (a pattern row is 22.4 px, an instrument row 33 px).
  At other window sizes the gain is the same 99 px, so the number of rows differs.
