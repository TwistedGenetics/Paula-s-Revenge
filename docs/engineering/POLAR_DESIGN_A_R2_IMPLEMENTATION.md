# POLAR Design A, revision 2: implementation for review

9 December 2026 (Beta 3.1, checkpoint 4). Written by engineering (Claude). Implemented from `POLAR_DESIGN_SPEC.md` and
`CLAUDE_HANDOVER.txt` (the owner's revision 2 package), on the checkpoint 3 application. **POLAR only**, as the
specification asks. MUTATOR and the 21 original skins are unchanged (checked by tests and pixel comparison). Nothing here
is accepted: the owner's review and ChatGPT's independent review are required, and every deviation below is listed for that
review rather than decided.

## 1. What changed, row by row

Source: `Source/EditorPolarR2.cpp` (new: the layout, the MASTER dial, the AUDIO list, the grouped menu, recent projects),
with small changes in `EditorModern.cpp`, `PluginEditor.*`, `ui/Widgets.*`, `ui/Spectrum.*`, `ui/PatternEditor.*` and
`ui/Panels.cpp`. Every control is the window's own control with the callback it already had; only position and drawing
differ.

| Row | Checkpoint 3 | Revision 2 |
|---|---|---|
| Title | Logo, song, AUTOSAVE OFF, CPU, ? | Logo, song, CPU, ?. **The status read-out moved here** (two lines, right of the song: deviation 1). AUTOSAVE OFF left of the song (deviation 2) |
| Commands | ☰ (command list), NEW … REDO, SAVE MOD, RENDER WAV, EXPORT SAMPLES, FULL VEL, NOTE-OFFS, CAPTURE, A−, A+ | ☰ (**grouped menu**), NEW, LOAD, SAVE, SAVE AS, UNDO, REDO, FULL VEL, NOTE-OFFS, CAPTURE; at the right **MASTER**: dial, value, L / R meters stacked. SAVE MOD, RENDER WAV, EXPORT SAMPLES and A− / A+ are in the menu |
| Transport | SONG … LOOP, BPM / SPD / OCT / STEP with − / +, MIXER, TRK with − / + | The same keys; **no − / +** on BPM, SPD, OCT, STEP, TRK (drag, wheel, double-click to type: as before). **Track banks between MIXER and TRK** |
| Track banks | A row of their own above the pattern when the song has more tracks than a page | Keys in the transport row: 1–8 / 9–16 normally, 1–4 / 5–8 / 9–12 / 13–16 in BIG VIEW; only the ranges the song has; the one shown lit. **No bank row at any width** |
| Output | A500 … S1000, STEPPED, 8-BIT, 8CH GRIT, LED, L / R meters | Removed as a row. The model is AUDIO's list; the options moved to the bottom row; the meters beside MASTER |
| SEP / VOL | Two sliders | Removed as a row. VOL is the MASTER dial; SEP is AUDIO & MIDI > Stereo Separation in the menu (same seven values, same setting, saved as before) |
| Bottom | Angled tabs: FOLLOW … LIVE, MORE, status | One row of **straight-sided keys**: AUDIO (A500 ▾), STEPPED, 8-BIT, 8CH GRIT, LED, FOLLOW, BIG VIEW, PANELS, POLAR, SPECTRUM, FX2, AUTOMATION, REC AUTO, MORE (GROOVE, RADIO, LIVE). Lit keys use the key's existing blue face |

The checkpoint 3 corrections are kept: the Block panel title ("BLOCK - 4 BARS", whole), the preset-name room, the notes
panels' two-line hints, the transport dividers (PG-014), and the focus outline.

## 2. Controls in detail

- **MASTER dial.** The same setting as the VOL slider and box: 0–200 %, the player's master gain (0.0–2.0), saved as
  before. Drag up / down (1 % per 2 pixels; with Shift 1 % per 8 pixels: fine), the wheel (2 % a step; 1 % with Shift),
  double-click to type a value, Alt-click for 100 %. The value is written beside it.
- **Meters.** The existing output meter, drawn L over R: same levels, same scale (−48 to 0 dB), same peak hold, same
  colour menu on right-click. The audio thread is untouched (the meter reads the same two atomics).
- **AUDIO.** A dropdown showing the model in use; its list (A500, A1200, A4000, CLEAN, S950, S1000, the one in use
  ticked) presses that model's own key, so everything a model change did before still happens. STEPPED, 8-BIT, 8CH GRIT
  and LED keep their model-dependent behaviour (the Akai models still show their fixed settings on them).
- **Value fields.** BPM, SPD, OCT, STEP and TRK keep their ranges, drag, wheel and double-click entry; the keyboard
  shortcuts that change them are unchanged. Each field now has a thin outline so it reads as a field.
- **Track banks.** A click shows that bank with the cursor on the same place in it, which is the bar's behaviour before.
  The cursor moving to a track in another bank still changes the bank, and TRK still reaches any track. Tracks not on
  the page still play (nothing about playback changed).
- **Grouped menu (☰).** Six groups in the approved order, built from the existing handlers:
  - PROJECT: New Project, Open Project…, **Recent Projects** (new: the last ten songs opened or saved, kept in the
    app's settings; a file that no longer exists is not offered; "(no songs opened or saved yet)" when empty), Save,
    Save As…, Song Notes, Autosave (ticked).
  - IMPORT & EXPORT: Save MOD…, Render WAV…, Export Stems…, Export Samples…, **Export MP3… (planned - not available,
    shown disabled)**, Open Shared Project…, Save Shared Project.
  - EDITING & RECORDING: Undo / Redo (a submenu), Full Velocity, Note-offs, Capture, Sample Recording…, Purge Unused
    Blocks…, Purge Unused Instruments….
  - DISPLAY & APPEARANCE: Skin (submenu, the current one ticked), Interface Size (submenu: Smaller A−, Larger A+; the size
    in its label), Full Screen, Spectrum / Scopes (submenu: Spectrum, Track Scopes), Grid Settings…, CRT Effect.
  - AUDIO & MIDI: Audio / MIDI Settings…, Stereo Separation (submenu, the value in its label), Follow External Clock,
    Follow System Output (Headphones), Shared Folder….
  - HELP & SUPPORT: Help (F1), All Commands… (Cmd+K), Feedback Notes, FX Command Reference…, Diagnostics…, Open Log
    Folder, About Twisted Tracker.
  - Full Screen, Audio / MIDI Settings and Follow System Output belong to the standalone application. In the plug-in
    they are shown disabled with the reason ("set by the host"), not as if they worked.
  - Cmd+K (the searchable list) and the macOS menu bar are unchanged; every command not in this inventory is still on
    both.

## 3. Deviations from the reference, for the owner's review

1. **The status read-out is in the title row**, right of the song, up to two lines. The reference has no status region.
   The specification says to keep status and command help "through existing status region or accessible context", so it
   was not dropped. The title row is the one place with room that does not take height from the pattern.
2. **AUTOSAVE OFF** is shown left of the song (it was right of it, where the status now is).
3. **Interface Size** is a submenu (Smaller / Larger) with the size in its label. The reference draws "− 100 % +" inside
   the menu line; a standard menu line cannot hold two keys.
4. **Entries added to the menu** that the inventory does not list: Help, All Commands…, Follow System Output, Track
   Scopes (under Spectrum / Scopes), and the Undo / Redo submenu's two entries. All are existing commands.
5. **Banks only when needed.** With 8 tracks in the normal view there are no bank keys (every track is on the page), as
   with the bar before. The reference's normal-bank detail shows 1–8 / 9–16 for a 16-track song.
6. **The VIEW dropdown in the Block panel is 14 units wider under POLAR** (138 instead of 124): POLAR's capitals cut
   "VIEW FULL" to "VIEW FUL". Found in this review; POLAR only.
7. **The active bank** is drawn in POLAR's hot colour (pink-red), as in the reference image; other bank keys are ordinary
   keys.
8. **Narrow windows.** All fourteen bottom keys are shown from 1 180 × 760 up. At 1 100 × 940, 13 of the 14 are shown and
   the one with the lowest existing priority (REC AUTO) is in MORE, rather than a second row appearing. The transport row
   instead narrows every part in proportion (down to 70 %); nothing leaves it, and a bank key is never narrower than 65
   layout units (1 100 × 940, BIG VIEW, four banks).

## 4. Height recovered for the pattern (measured)

Measured from the layout itself (`gui_audit 22` with `GA_POLAR=before` / `after`), the same song, the same window, in
window pixels. "Rows shown" is the height the rows have divided by the row height.

| Window | 8 tracks (no bank row before or after) | 9–16 tracks (bank row before) | Rows shown, 16 tracks, SCROLL, spectrum on |
|---|---|---|---|
| 1280 × 800 | 395 → 487 (**+92 px**) | 367 → 487 (**+120 px**) | 15.3 → 21.3 |
| 1440 × 940 | 490 → 592 (**+102 px**) | 457 → 592 (**+135 px**) | 17.5 → 23.6 |
| 1920 × 1200 | 625 → 755 (**+130 px**) | 581 → 755 (**+174 px**) | 17.5 → 23.6 |

In every state measured the gain is the same within a window size: SCROLL with and without the spectrum, BIG VIEW, 12
and 16 tracks, ARRANGER open, VIEW 1/2, 1/4, 1/8. The full table is in
`evidence/beta3_1_cp4_2026-12-09/polar/space_recovered.md`. Two results beyond extra rows:

- **VIEW FULL now fits the whole 64-line block** at every size measured. Before, it did not fit at a readable row size
  and fell back to a scrolling page of about 19–21 rows. The rows are at the smallest size PF-004's rule allows, so
  whether that is readable needs the owner's eye.
- The paged views (1/2, 1/4, 1/8) show the same number of lines with taller rows (at 1440 × 940: 11.2 → 15.4, 22.3 →
  30.8, 44.6 → 61.5 px).

About the specification's target ("~80–100 reference-layout pixels from bottom consolidation plus recovered bank-row
height"): in the reference's 760 × 494 units, the gain at 1440 × 940 is **54 units from the bottom consolidation and 71
with the bank row**. The three old bottom rows occupied 86 units in all, so 80–100 units from the consolidation alone is
not possible. If the target was meant in the 1 520 × 1 028 reference image's pixels, the result is 107 and 142 px. The
bands as built match the reference's: title 0–27 (reference 0–29), commands 32–53 (34–53), transport 57–77 (59–79),
bottom row 468–489 (465–489).

## 5. Screenshots

`evidence/beta3_1_cp4_2026-12-09/polar/`. Linux headless renders of the real window (not a native Mac screen), the same
song in each, kept in the repository as JPEG at the window's size; the full 2× PNG set was sent to the owner separately
(`POLAR-R2-screenshots-full.zip`):
- `before_*/` and `after_*/` at 1280 × 800, 1440 × 940 and 1920 × 1200: normal 8 tracks, normal 16 tracks with banks,
  BIG VIEW 16 and 12 tracks, BIG VIEW without the spectrum, ARRANGER, VIEW FULL, 1/2, 1/4, 1/8 (`p01`–`p07`);
- `after_*/p08_menu.png`: the grouped menu and its submenus, drawn by the application's own menu drawing as a list. A
  pop-up window cannot open without a screen, so this is the content and look of the entries, not the window on screen;
- `after_*/p09_audio_dropdown.png`: the AUDIO key and its list, drawn the same way. The colours are the macOS ones: on the
  Mac the window sets no menu look, so its pop-ups (this one, and the existing MORE and preset menus) use JUCE's dark
  default, as the reference's dark menu does. On Windows the window uses the app's white, large-type menu look, so the same
  menus are white there;
- `after_*/p10_master_140.png`: MASTER at 140 %; `p11_autosave_off.png`: AUTOSAVE OFF;
- `sheets/`: before / after side by side.

## 6. Tests

`ui2_test`, new section "POLAR Design A revision 2", 57 checks (all passing on Linux; 760 of 760 in all). It covers:
- banks in the transport row, between MIXER and TRK, at five window sizes, never a second row, and clicks on them;
- 2 / 3 / 4 banks for 16 / 12 / 8 tracks in BIG VIEW, none for 8 tracks in normal view;
- no − / + keys, and BPM still changing by drag, wheel and range;
- the MASTER dial: gain, range, coarse and fine drag;
- each model through AUDIO, and stereo separation through the menu;
- the fourteen bottom keys in one row, with GROOVE, RADIO and LIVE in MORE;
- the status read-out;
- every approved menu entry: MP3 disabled, Song Notes and CRT Effect working through the menu, Recent Projects saving
  and opening a song, and dropping files that no longer exist;
- the pattern above the bottom row in every view;
- ARRANGER, and spectrum on and off;
- the height recovered;
- MUTATOR and WORKBENCH unchanged, and whole again after a visit to POLAR.

Two existing checks were changed, because what they checked moved by the owner's decision:
- "SEP and VOL shown": under POLAR it now checks that VOL is the MASTER dial and that the sliders are not shown;
- "all window keys reachable": the six model keys, SAVE MOD, RENDER WAV, EXPORT SAMPLES and A− / A+ count as
  reachable through AUDIO and the menu, checked against the real menu.

Both checks are unchanged for MUTATOR.

## 7. Not done, and limits

- **Not seen on a real screen.** Linux renders only; macOS and Windows builds of this work do not exist (see the checkpoint
  report: the checkpoint 3 build never started).
- The pop-up menu and AUDIO list were not captured as windows (no screen here).
- Keyboard: no new shortcuts. The bank keys take no keyboard focus, as the bar before; banks follow the cursor. The menu
  is reached by mouse; its commands keep their existing shortcuts.
- Not applied to MUTATOR or the original skins (by instruction, until the owner has reviewed POLAR).
- High-DPI: the existing drawing test of MUTATOR and POLAR at 1×, 1.5×, 2× and 3× passes; no other DPI evidence beyond the 2× renders.
