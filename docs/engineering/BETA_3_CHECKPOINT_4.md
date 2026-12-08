# Beta 3 — Engineering checkpoint 4

8 December 2026. Written by engineering (Claude). **Nothing here is independently verified or owner-confirmed.**
**Beta 3 is not ready to package**: Purge Unused Instruments is not implemented (section 5), and native macOS / Windows
testing has not been done.

- Branch: `integration/beta-3`, pushed as `b3/checkpoint-4`.
- Frozen and untouched: `release/private-beta-1`, `release/beta-1.1-gui-preview`, `release/private-beta-2`, `main`.
- PF-014 Paste to Block: the corrected implementation and its tests are retained unchanged (15 checks × 3 skins, and the
  engine tests, still pass).

## 1. Done since checkpoint 3

| Requirement (checkpoint 3 response) | State |
|---|---|
| Instrument loading (PG-010) | Done |
| Synth preset management (PF-011) | Done; interoperability with the stand-alone synths not assessed (see below) |
| Purge unused **blocks**, safe remapping, undo (PF-016) | Done |
| Purge unused **instruments** (PF-015) | **Not done** — section 5 |
| Twisted Tracker rebranding, DNA logo kept (PF-010) | Name shown: done. Application / plug-in file names and folders: unchanged, owner decision — section 4 |
| Inline renaming: instruments, song | Done |
| Inline renaming: tracks | **Not done** — needs a song-file version change, owner decision — section 4 |
| FULL view on MUTATOR / POLAR: all 64 rows | Done at 1440 × 940 |
| Quarter and eighth views use the vertical space | Done |
| Submit the drum proposal to DSP-Lab | Written up: `docs/engineering/DSP_LAB_SUBMISSION_DRUM_REHIT.md`. This session cannot write to DSP-Lab; the document has to be passed to it. The product still runs 3 ms. |

### Instrument loading (PG-010)
- **LOAD** opens the sample browser directly. Its tabs (SAMPLES, SYNTHS, VST / AU, MIDI OUT, CV OUT) lead on to the other kinds.
- The **WHAT KIND?** list that LOAD used to open is on the instrument's right-click and in MORE.
- **MORE** is on the instrument panel in every skin (the original skins had none): SAVE INSTRUMENT, LOAD INSTRUMENT, NAME,
  CLEAR, the WHAT KIND? list. Nothing was removed from the right-click menu.

### Synth presets (PF-011)
- Saving and loading your own presets for the built-in synths already existed (PRESETS…). Factory presets are untouched.
- A user preset now holds the synth's **whole settings block**, so HELIX's own tables come back with it. Before, loading
  one of your HELIX presets dropped them.
- **Preset files**: EXPORT / IMPORT A PRESET FILE (`.ttpreset`, readable JSON: each control under its name, the values in
  order, the settings block).
- Not held by a preset: a sample the synth plays (GRANULAR, PAD). SAVE INSTRUMENT keeps that.
- **Interoperability with the stand-alone AU / VST synths was not assessed.** Their repositories are outside what this
  session may read. No compatibility is claimed. The file is self-describing so that it can be assessed.

### Purge Unused Blocks (PF-016)
- Block panel right-click, MORE, or Cmd+K.
- **What refers to a block number** (audited): song positions and instrument phrases. Nothing else in a song.
- **Preview**: the blocks nothing plays, by number and name, each marked EMPTY or HAS NOTES.
- **Confirmation**: delete all of them; delete only the empty ones; or cancel.
- **Atomic**: worked out on a copy, every reference checked against the plan before anything moves, the result run
  through a reference checker, then swapped in as one step. Refused while playing.
- **Undo / redo**: one step, with every reference.
- No file on disk is touched.
- Tested on 300 random songs against a model (what every position and every phrase plays is unchanged), and in the
  application: preview, cancel, empty-only, all, undo, redo, save and reopen.
- **Defect found and corrected on the way:** undo of the existing DELETE BLOCK brought the blocks back but left phrases
  pointing at the wrong block numbers. The undo step now holds the phrases.

### Sequencer views
- **FULL on MUTATOR / POLAR** now shows all 64 rows at the default window size. While FULL is on and the block would not
  otherwise fit, the pattern takes the spectrum's room; the spectrum returns with any other view. The text is about
  7 px type at that size, which is the cost of fitting 64 rows in that height.
  Screen: `evidence/beta3_2026-12-08/screens/view_full_skin21.png`.
- **1/4 and 1/8** now share the whole height among the page's rows. With 8 tracks shown the text is already as large as
  the width allows, so the rows grow and the text does not.

### Names in place
- **Instrument**: double-click its name in the list. NAME…, Cmd+R and the right-click now edit there too. A double-click
  on its number or picture still opens the instrument.
- **Song**: double-click its name in the title area. An unsaved song takes the name. A saved song goes to SAVE AS under
  the new name; no file is renamed or deleted.

## 2. Drum proposal for DSP-Lab

`docs/engineering/DSP_LAB_SUBMISSION_DRUM_REHIT.md`: the mechanism, the per-drum fade table, how to switch it on
(`Rehit::TailFit`, test-only), the measurements to check, and six things DSP-Lab is asked to establish — in particular
whether a 0.25 ms fade on the 909 kick is free of an audible edge. The build is unchanged at 3 ms.

## 3. Validation (Linux VM)

| Check | Result |
|---|---|
| `ctest`, 18 tests | 18 / 18. (First run: 17 / 18 - `files.robustness` checked for the old wording "Not a Paula's Revenge song file"; the message now carries the new name and the test was updated to match. No other test changed.) |
| `prv_engine_test` alone (position runs, Paste to Block, block purge) | all passed |
| `ui2_test` | 483 / 483 |
| CHOPPAGE, 25 skins against Beta 1 | 25 / 25 identical |
| 21 original skins against Beta 1.1 | Mixer, effect editor, modulation: identical in all 21. The seven screens with the sidebar differ only where intended: the sidebar panels (ARRANGER key, SONG VIEW row, Block panel title with VIEW and bars, MORE on the instrument row) and the scrollbar strip beside the pattern rows. The pattern, the header rows and the mixer are unchanged. |
| Heritage audio baseline | 152 / 152 renders unchanged |

**Native macOS / Windows: not done.** No GitHub Actions build has been run for Beta 3. One build is planned when Purge Unused Instruments is in, so that the same run serves the release candidate. The cost of waiting: a compile problem on Clang or MSVC in this session's changes would only show then. An earlier build can be run on request (one extra run).

## 4. Decisions needed from the owner

1. **Track names.** A song has nowhere to keep track names. Adding them means a new song-file version, and songs saved by
   Beta 3 would then not open in Beta 1 or Beta 2 (they refuse newer files). Songs saved by Beta 3 today still open in
   Beta 2. Approve the format change, or leave track renaming out of Beta 3?
2. **How far the rename goes.** The name shown is TWISTED TRACKER everywhere. The application file is still
   "Paula's Revenge" (so macOS shows that in the menu bar and the Dock), as are the plug-in name in hosts and the folders
   in Documents. Renaming the application file changes install paths; renaming the plug-in can make hosts treat it as a
   different plug-in. Which of these, if any, change for Beta 3?
3. **PG-004** capitalisation "manual override": still undefined.

## 5. Not done

**Purge Unused Instruments (PF-015).** An instrument's number is held in far more places than a block's: every cell in
every block, `$xx` TABLE commands, each instrument's own inserts and macros in the mixer, the hosted VST / AU instrument
and insert-effect instances (kept by instrument number, with live state), automation lanes aimed at instrument slots,
modulation routes and MIDI-learn assignments, the pads. All of it has to move together with one undo step that does not
exist yet. Engineering has recorded the audit (register, PF-015) and has not started the change rather than rush it:
this is the operation the handover called high-risk, and a mistake damages projects. It is the next piece of work, on
its own, with the same model-based testing as the block purge.

Also not done: soak at release settings, Tier-4 checks, release notes, packages.

Open as before: PF-007, PF-013 and PG-007 designs; Heritage mockups; NEW-024; PR-AUD-001.
