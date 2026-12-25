# PW-WP3 — Projects, archives, cloud notes, storage places, Cmd+K keys and random fills (25 Dec 2026)

**For the independent engineering review.** Branch `pw/wp3-storage` (from `pw/mod-v4` `2e83147`). Brief: docs/tasks/PW_WP3_IMPLEMENTATION_AUTHORISATION_2026-12-25.md.
Design: PW_WP3_ARCHITECTURE.md (corrected in its section 8). **Linux only: native NOT RUN.** No Mac build, merge, package or release. The PW.6 candidate (`a1446fc`, run 51800112596) is untouched, and PW.6 is still in the owner's studio testing.

## 1. What is implemented

| Item | Result |
|---|---|
| 6 Storage places | STORAGE > LOCATIONS: 11 places with CHANGE / OPEN / RESET and their state. Nothing is ever moved. A missing drive or folder is said, and SAVE asks instead of saving elsewhere |
| 47 Project folders | One folder: song, Song Notes.md, Project.json, Assets, Versions, Images, References, Exports. Made beside the original, which stays unchanged. In a cloud folder found on the computer, or anywhere |
| 47 Notes | Decided by contents: in step, changed outside, both changed (COMPARE), earlier version, emptied, gone, unreadable, a cloud service's second copy. Replaced copies go to Versions |
| 7 COLLECT ALL & SAVE | One ZIP with a list of SHA-256s, made from one copy of the song on its own thread, read back before it is put in place. STOP leaves nothing |
| 7 Opening an archive | A new folder, every file checked, then the song. Says what isn't installed |
| 7 Installer | Chosen once by the user, compared file by file with the running app, kept with its SHA-256 and commit. NOT VERIFIED is written wherever it is named |
| 21 F1 | Cmd+K shows the shortcut against 56 actions, finds an action by its shortcut, and lists each once. A line presses its key, so the two can't differ. App-command keys come from the command registry. No shortcut changed |
| 48 | FX1 / FX2 RANDOM BETWEEN TWO VALUES. Every effect-column fill picked from FILL... is previewed first: APPLY / ROLL AGAIN / CANCEL |

**No song-file format change.** Songs that use none of this are written byte for byte as before.

## 2. Commits
| Commit | What |
|---|---|
| `64cfc7e` | The core: safe files, streaming ZIP64, notes rules, projects, assets, archives, installer, places; `files.project` |
| `b8394de` | The app: pages, dialogues, save / open, notes, start folders, Cmd+K, fills, HELIX render wait; ui2_test sections |
| `2520179` | Background looks on their own thread (found by TSan), README, more tests |

## 3. The owner's decisions and R01-R06

| | How it is met | Tested by |
|---|---|---|
| WP3-D1 | ALWAYS rows can't be switched off; mixdown, instruments, images on; installer on once one is kept; stems, originals, presets off | files.project; wp3Pages |
| WP3-D2 | Five newest in Versions, with a switch; only files with that exact kind of name are ever removed | wp3Journeys |
| WP3-D3 | The app's lists stay the ones that count; checked copies are written at start and within 5 s of a change | files.project |
| WP3-D4 | Wavetables in the project, found through Project.json; the song still names its original paths | files.project; wp3Journeys |
| WP3-D5 | Section 1, item 21 | wp3Keys: 29 actions compared, key against line |
| WP3-D6 | The two limits stay as they are; between them, only values the command can take | wp3Fill: 52,280 pairs of limits over every command |
| R01 | Absent, not downloaded, folder gone and unreadable are told apart. A journal on the local disk covers a stop between song, notes and Project.json. The notes file is looked at again just before and just after it is written. Song conflicts: by SHA-256, again just before the file is put in place; both songs are kept | files.project; wp3Journeys |
| R02 | SHA-256 for every wavetable and break; the project's own copy first; another file only after USE IT; same names kept apart | files.project; wp3Journeys |
| R03 | Streamed with fixed buffers, ZIP64, room checked first, atomic put. Unsafe, linked, duplicate, oversized and damaged entries refused. Integrity, own assets, plug-ins and sound are reported as four separate lines | files.project (4.8 GB archive read by `unzip` and Python too) |
| R04 | Section 1, installer. Nothing downloaded or run; no plug-in binary copied | files.project; the Mac path **not proven** (section 6) |
| R05 | Section 5 | wp3Audio |
| R06 | The autosave has no place setting and stays local; the page names it apart from backups, versions and archives | wp3Pages |

## 4. Results (Linux)

| Check | Result |
|---|---|
| ui2_test, whole | **2,222 / 2,222** on the final code (`2520179`) |
| The new sections in it | pages 66 (1440 x 940, 1280 x 800, 1024 x 700), journeys 27, keys 4, fills 6 |
| ctest, GCC | 45 / 45 on `b8394de` (`files.project` 126 checks); the 25 quick suites again on the final code |
| Clang / FMA, engine suites | 21 / 21 |
| Heritage renders | 152 / 152 |
| Address + undefined sanitizers | Clean: `files.project`, pages, journeys (24), keys, fills |
| Thread sanitizer | Clean: pages, journeys (24). Its first run found a real fault in new code, below |
| Mac, Windows | **NOT RUN** |

One existing check was changed: FILL's list has two more lines a column, and picking an effect fill now shows a preview, so the check presses APPLY (WP3-D6).
A first draft of the journeys test held a comparison that couldn't fail; it was replaced, and the real one found NEW-077.
The thread sanitizer found that JUCE's `Thread::launch` can delete its thread object while it is still being started; the new code now uses its own helper. The radio has the same pattern (NEW-080, not touched).
The last three journey checks (background LOAD, preview and backups, a crash's leftovers) were added after the sanitizer runs and ran in the release build only.

## 5. Playing while storage works (R05)
A busy project (PW.5's banks song, two HELIX with four large wavetables between them, a hosted plug-in, 96 MB of samples) played by a clock, 480 samples every 10 ms, on this two-core machine:

| While | Blocks | Mean | 99.9 % | Longest | Over 10 ms |
|---|---|---|---|---|---|
| Playing alone | 600 | 1.90 ms | 2.74 | 4.91 | 0 |
| COLLECT ALL & SAVE, mixdown and stems | 3,121 | 1.91 | 3.00 | 3.22 | 0 |
| Stopping one half way | 810 | 2.01 | 3.60 | 3.66 | 0 |
| Three saves of the project | 1,698 | 2.02 | 4.14 | 4.19 | 0 |
| Hashing 500 MB | 196 | 1.95 | 2.96 | 3.05 | 0 |
| Slow storage (each write 400 ms late) | 803 | 1.97 | 3.94 | 4.11 | 0 |
| A failed save | 320 | 1.91 | 2.51 | 2.61 | 0 |
| Playing alone again | 600 | 1.91 | 2.54 | 2.69 | 0 |

No audio block waited for a file: storage never takes the audio lock except to copy the song's settings, as SAVE always has. The first of the two runs had five late blocks (13.4 ms at most) while only the song was playing, after the work had ended; the second, shown here, had none. These are this machine's figures; the Mac's need a Mac.

## 6. Defects found, limits, and what isn't proven
- **NEW-077 (corrected, high).** Renders, bounces and stems could start before HELIX's wavetables were loaded, so the first notes differed from render to render. Renders now wait. It was there before this package. **HELIX songs may render slightly differently from an earlier export, now correctly.**
- **NEW-076 (corrected).** Long notes with accents could lose their end on SAVE.
- **NEW-079 (for a decision).** CHOPPAGE plays another file of the same name when a break is missing. Projects and archives guard against it from outside. Ordinary songs keep CHOPPAGE as it is, because it is protected. The approved design had missed this dependency.
- **NEW-078 (for the owner).** At 1280 x 800 with the panels open, each track's level strip covers the last digit of FX1. Not new.
- **A cloud folder can't be locked.** Two computers saving in the same moment, before either has synced, make the cloud service's own second copy. Second copies of the notes are found; a second copy of the song is left for you to see.
- A file picked with FIND IT in an ordinary song is used while that song is open; only a project or an archive keeps it.
- Instruments saved on their own still name their wavetables by path.
- **Needs a Mac:** the drive's identity when it is mounted under another name, the installer check (disk image, signature), iCloud files not yet downloaded, folder permission questions, the native file windows.

## 7. Owner checklist (new things only; for the build that carries them)

| # | Do this | You should get |
|---|---|---|
| 1 | Open and save two old songs without touching STORAGE | Exactly as before |
| 2 | ☰ > Storage Locations: put EXPORTS on an external drive, restart | Kept; RENDER starts there; old files haven't moved |
| 3 | Unplug the drive; save a song that lives on it | You are asked. TRY AGAIN works once it is back |
| 4 | A song with your own HELIX wavetable, a plug-in and PW.6 modulation: COLLECT ALL & SAVE while it plays | No break in the sound; THE ARCHIVE IS MADE AND CHECKED |
| 5 | Rename your wavetable folder, then Open Project Archive | A new folder; it sounds the same |
| 6 | Rename a wavetable of an ordinary song, then CHECK FIRST | It is named; FIND IT finds it |
| 7 | ARCHIVE > CHOOSE IT...: pick this build's DMG | Verified |
| 8 | STOP half way | No archive left |
| 9 | Make a project in iCloud Drive or Dropbox; edit Song Notes.md on your phone | NOTES says it changed; SHOW THE NEW NOTES takes it |
| 10 | Change one note on the phone and another in the app, then COMPARE > JOIN THEM | Both are there |
| 11 | Cmd+K, type `cmd shift f` | FILL... is first, with its shortcut |
| 12 | C10 on the first hi-hat, C40 on the last, highlight, FILL > RANDOM ON THE NOTES; press R a few times, then Enter | Amber values that change; the sound changes only after Enter; one UNDO takes it back |

## 8. Ready for the next consolidated Mac build (PW.7), not started
PW-WP3 (after review), the owner's PW.6 studio corrections, and NEW-075's native confirmation. The last Mac run took about 56 minutes. **It needs the owner's authorisation.**

Screenshots of the app at 1440 x 940 and 1280 x 800, and the test logs: docs/engineering/evidence/pw_wp3_2026-12-25/.
