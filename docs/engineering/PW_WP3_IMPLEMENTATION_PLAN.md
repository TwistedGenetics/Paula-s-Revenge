# PW-WP3 — Implementation plan (25 Dec 2026)

Design: PW_WP3_ARCHITECTURE.md. **Not started: waits for the consolidated review and the owner's approval.**

## 1. Packages (one stream, `pw/wp3-storage` from `pw/mod-v4`)

| Part | Work | New / changed | Implementation | Testing |
|---|---|---|---|---|
| A Locations | Settings keys, states on a worker, the STORAGE page, file windows start in the right place, drive missing at save | `StorageLocations.h/.cpp`, `ui/StoragePage`; Prefs.h, the ~20 file-window calls | ~45 min | ~25 min |
| B Projects and notes | Folder, `Project.json`, convert, versions, notes rules, watcher, compare page, opening off the window's thread, content check before replacing | `ProjectFolder`, `NotesSync`, NotesPanel | ~75 min | ~35 min |
| C Archives | Dependency list, ZIP writer, verify, restore, installer check, wavetable map, the three pages | `ProjectArchive`, `ZipStream`, `ui/CollectPanel`; HELIX table lookup | ~90 min | ~40 min |
| D Close | Help, README, screenshots, full Linux suites, Clang / FMA, sanitizers | docs, tests | ~30 min | ~90 min (ctest alone took 26 min in PW.6) |

**About 4 h of implementation and 3 h of testing, in Claude's working time.** Native: the next consolidated Mac build only, about 56 min (run 51800112596), when the owner authorises one. Order: A, B, C, D; A can be delivered alone. No blocker except the approvals.

**Reused:** `saveSongFile`, the byte-for-byte copy check, `sharedFolderCandidates`, the background render job, `writeInstrument`, the feedback ZIP's verify step, `juce::SHA256`, `juce::ZipFile` for reading.
**Not changed:** song format, engine and heritage DSP, autosave, plug-in hosting, BUGS & REQUESTS.

## 2. Automated tests (each with a planted failure)
Locations unset = today's start folders, recorded before the change · settings survive a restart and an older build · notes rules case for case against the prototype's table · fault injected at each step of convert, save, collect and restore: original hashes unchanged, no part file left ·
a flipped byte, a truncated ZIP, `../`, absolute, link and duplicate names refused · archive, move, reopen: song bytes and a render identical, with PW.6 banks, lanes, plug-in dials and HELIX tables · a song from every earlier version still loads and saves as before · heritage 152 / 152 · no audio-thread allocation, late blocks counted during a collect.

## 3. Owner acceptance checklist (for the build that carries it; short, new things only)

| # | Do this | You should get |
|---|---|---|
| 1 | Open and save two existing songs without touching STORAGE | Exactly as before |
| 2 | ☰ > STORAGE LOCATIONS: put EXPORTS on an external drive, restart the app | The place is kept; RENDER starts there; old files haven't moved |
| 3 | Unplug the drive, open the page, then save a song that lives on it | NOT CONNECTED; you are asked; nothing is saved elsewhere on its own |
| 4 | Choose a read-only folder, then RESET | Refused with the reason; back to the default |
| 5 | A song with a HELIX table of your own, a plug-in and PW.6 modulation: COLLECT ALL & SAVE while it plays | No break in the sound; COMPLETE AND CHECKED |
| 6 | Move the ZIP to another folder or Mac, rename your wavetable folder, OPEN PROJECT ARCHIVE | A new folder; it sounds the same; automation, modulation and dials are there |
| 7 | Rename a wavetable the song uses, then collect | It is named before anything is written; FIND IT works; without it the archive says NOT COMPLETE |
| 8 | Collect with the installer on, then off | In the App folder, then not |
| 9 | STOP halfway; then collect to a drive and unplug it | No archive left behind, or a clear message; the song is unchanged |
| 10 | Make a project in iCloud Drive or Dropbox. Edit Song Notes.md on your phone, reopen the song | The new notes are there and the status line says so |
| 11 | Song open: change a note on the phone and another in the app, then SAVE | COMPARE appears; JOIN keeps both |
| 12 | Aeroplane mode: change notes in the app, SAVE, reconnect | The file catches up, or you are asked |
| 13 | Open an archived song on a Mac without one of its plug-ins, save, then open it where it is installed | It is named; its settings come back |

## 4. Decisions for the owner

| # | Question | Recommended |
|---|---|---|
| 1 | What is on in an archive at first, besides the installer (D5)? | **Mixdown and instrument files on; stems and original sample files off** (stems can add 1 GB) |
| 2 | Keep the last 5 saves inside a project folder? | **Yes**, with a switch. It uses cloud space: five more copies of the song |
| 3 | Your presets: keep them in the app with a copy in your folder, or move them out into files? | **A copy.** Moving them is a migration with little gain |
| 4 | Put HELIX's own wavetables inside the song from now on? | **Not in this package.** Projects and archives carry them. Inside the song is safer still, but is a format change for its own review |

## 5. Proposals for the two other items (not implemented)

**Item 21, F1 - keys in Cmd+K.** Today a button's line shows no key even when it has one (9 of 112 actions with a key on PATTERN, at the 23 Dec audit). Proposal: one table from button to command, read by the list, the tips and the KEYS sheet, so `SAVE   CMD+S` shows on the button's own line and its double under the menu entry goes.
Typing a key (`cmd+s`) finds the action too. No key changes. ~20 min, plus a test that every key shown really runs that action.

**Item 48 - random values and preview.** FILL... gains **RANDOM BETWEEN TWO VALUES** for FX1 / FX2, on the notes or every line. As FADE does, it takes its two limits from the first and last values in the highlight, so there is nothing new to type.
Choosing any FX fill then shows the result in the pattern in a different colour, not written, with a bar: **APPLY · ROLL AGAIN · CANCEL** (Enter, R, Esc). The song plays unchanged until APPLY, which is one undo step. Fixed after APPLY: a random fill never changes by itself on playback. ~60 min.
*To agree:* the two limits from the highlight (recommended) or a box to type them; whether you want to **hear** the preview before APPLY (more work: the pattern would really change and be put back).
