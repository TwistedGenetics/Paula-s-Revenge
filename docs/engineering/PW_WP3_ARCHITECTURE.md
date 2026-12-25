# PW-WP3 — Project storage, archives and cloud notes: architecture (25 Dec 2026)

**For one consolidated review by ChatGPT, then the owner's approval of the design. Nothing here is implemented; the PW.6 candidate is untouched.**
Brief: docs/tasks/PW_WP3_CONTINUATION_2026-12-25.md. Requirements: programme s15 (PDF items 6, 7, 46, 47; PF-030, PF-031, PG-041, PF-052; D5, D14). Plan, tests and estimate: PW_WP3_IMPLEMENTATION_PLAN.md.
Prototype: docs/design/production-workflow/PW11_storage_cloud_notes/poc/Paula_POLAR_Storage_POC.html (open it in a browser; screenshots beside it).

## 1. The design in five lines
1. **A project is an ordinary folder**: the song, `Song Notes.md`, `Project.json` and whatever belongs with them. Optional; a plain `.prv` works exactly as now.
2. **An archive is that folder as one ZIP**, with a list of checksums. Opening one makes a new project folder. One layout serves items 6, 7 and 47.
3. **No song-format change.** Everything new lives beside the song or in the app's settings. PW.6 songs with modulation banks are written by the same code as today.
4. **A location is only where new files start.** Not set = today's behaviour. Changing one moves nothing; a missing drive is said and asked about, never replaced quietly.
5. **Notes are decided by content, not by time stamps.** The song's own copy of the notes is the common ancestor, so a real conflict is always recognised.

## 2. What exists today (source audit, code `2a8e352`)

| Area | Today | Use |
|---|---|---|
| Saving a song | `saveSongFile`: written beside the song, read back, put in place in one rename; the old file survives any failure. Packing and writing run on a worker | Reused as it is |
| Older formats | v43 with REQUIRED / optional chunks, each with a CRC. Before a song first moves to a newer format, the old file is copied and compared byte for byte; if that fails, nothing is saved | Reused; satisfies "verified backups before format upgrades" |
| Samples | Inside the song (16-bit, the part kept). `sourcePath` / `sourceRel` are hints for the browser only | Nothing to collect. The untrimmed originals are an option |
| Built-in synths | Settings, ROM and GRAIN sounds are in the song. **HELIX's own wavetables are not**: the song keeps only `path:/...` or `dir:/...` (README, "The song keeps where each table is") | **The one real missing asset.** Must be collected and found again (s5) |
| Plug-ins | Identifier, name and full state in the song; parameters by stable ID. A plug-in that isn't installed keeps its saved state on SAVE (states are refreshed only from loaded plug-ins). **No version is kept** | Version read from the installed-plug-in list when archiving |
| Notes | In the song (v39), up to 20 000 characters; tabs SONG NOTES / BUGS & REQUESTS | Kept; gains a strip that says where the file stands |
| Autosave | App folder, every 2 minutes, newest + previous, verified, labelled by session | **Stays on the Mac's own disk**, so it works when a drive is unplugged. Shown, not configurable |
| Presets | FX, EQ, synth and TABLE presets are text inside the settings file | A verified copy goes to the chosen folder; the originals stay (decision 3) |
| Folders remembered | Last song, sample and saved-sample folder; HELIX and ROM library folders; Instruments fixed in Documents; feedback exports to the Desktop; exports start in the song folder | Become rows on one page, same keys where one exists |
| Cloud | SHARED FOLDER finds iCloud Drive, Dropbox, OneDrive and Google Drive; warns before replacing a song changed elsewhere, **by file time (2 s)** | Detection reused. The warning is changed to compare contents |
| Bounces | A bounce becomes an instrument inside the song, not a file | The row covers samples saved as WAV |

**Risks found:** opening a song reads the file on the window's thread, so a cloud file that isn't downloaded yet would freeze the window (not the sound) - it moves to a worker. JUCE's ZIP writer builds each entry in memory, writes sizes as 32 bits
without an error above 4 GB, can't stop inside a file and doesn't read back what it wrote. JUCE gives no drive identity on the Mac (`getVolumeSerialNumber` returns 0).

## 3. Item 6: storage locations
☰ > STORAGE LOCATIONS. Rows: songs and projects, samples, instruments, presets (a copy), exports and stems, saved samples and bounces, backups, project archives, feedback reports; HELIX and ROM libraries. Each has CHANGE, OPEN, RESET and a state; RESTORE ALL DEFAULTS.

- **Which folder a file window starts in:** the song's project folder, else the chosen location, else exactly what happens today.
- **States:** READY, DEFAULT, NOT CONNECTED, FOLDER MISSING, CAN'T SAVE THERE. Checked on a worker with a time limit (a sleeping network drive must not hold the window), when the page opens, on LOOK AGAIN and before a write.
- **Permission** is proved by writing, reading and deleting one small hidden file when a location is chosen. The file-access question macOS may ask is expected and allowed for.
- **Drives:** the path plus the volume's UUID and name (a few lines in Source/mac). The app never creates a folder where a drive should be mounted.
- **A location that isn't there at save time:** TRY AGAIN / SAVE SOMEWHERE ELSE / NOT NOW. There is no automatic fallback.
- **BACKUPS:** when set, a verified copy of the song after a successful SAVE, the last 10 per song. Off by default, as today.
- Stored in the existing settings file under new keys. An older build ignores them.

## 4. Project folder (items 46 and 47)
```
Dark Bristol Roller/
  Dark Bristol Roller.prv     the song; opens on its own too
  Song Notes.md               UTF-8 text
  Project.json                project ID, the song's file name, asset list, hashes of earlier saved notes
  Assets/Wavetables/          what the song needs and doesn't hold
  Images/ References/ Exports/ Presets/     made when first used
  Versions/                   the last 5 saves; replaced notes
  Latest Preview.wav          only when asked for
```
- **MAKE THIS SONG A PROJECT** copies the saved song, compares it byte for byte, writes the rest, then renames a temporary folder into place. The original stays and is not changed.
- All paths inside are relative, so the folder can be moved, renamed or synced as a whole. If `Project.json` is missing or damaged the song still opens as a plain song; the file is never guessed at.
- **Cloud** is just a location. Provider folders are detected; the provider does the syncing. No sign-in, no server, no provider code.

### Notes: the rules
The notes inside the `.prv` are what was last saved with the song (**B**). The app holds **A**; the file holds **E**. Line ends and a byte-order mark don't count as changes. The same rule runs on opening, on a change noticed while open (about every 3 s, on a worker) and **again just before writing**.

| State | What happens |
|---|---|
| E = A | In step |
| E = B, or no file | The app's notes are written on SAVE |
| Only E changed | On opening: loaded, and the status line says so. While open: offered. The earlier text goes to Versions |
| Both changed | COMPARE: join, use this one, use the outside one. The copy not used goes to Versions |
| E is an earlier saved version | Probably still syncing: said, never taken or overwritten without asking |
| E unreadable, empty, not downloaded, or over 20 000 characters | The file is left alone; the song's own notes are shown |

Provider conflict files beside it (`Song Notes (conflicted copy...).md`) are found and offered the same way, never deleted. SAVE writes the song first, then the notes, then `Project.json`; stopping between any two is one of the states above.
The rules are written and tested in the prototype (30 065 checks, two planted wrong rules caught); the C++ version must match them case for case.

**Limits to say plainly:** the phone needs an app that can edit a text file in the cloud folder. Two computers with the same song open are warned, not merged: only notes merge.

## 5. Item 7: COLLECT ALL & SAVE
**The archive** is the project folder in one ZIP, plus `Manifest.json` (every file: size, SHA-256; app version, build commit, platform; what is missing), `Plug-ins.txt` (readable) and `READ ME.txt`.

| Always | On at first | Off at first |
|---|---|---|
| Song, notes, the wavetables it uses, plug-in list | Installer when verified (D5), mixdown, instrument files, images and references | Stems, original sample files, all my presets |

**Steps** (a worker; the song is copied first, as SAVE does, so playing and editing go on):
1. Copy the song; list what it needs; show what is missing **before** writing. FIND IT accepts a replacement only as a stated choice.
2. Check room on the disk and the 4 GB limit of a plain ZIP. Too big: say so and suggest leaving stems out.
3. Render the mixdown / stems, if chosen, with the existing background render job.
4. Write `.<name>.part`, streaming, hashing as it goes; STOP works within a moment, also inside a file.
5. Close, open again, read every entry and compare checksums. Read the song and pack it again: the bytes must equal the original, which covers automation, modulation banks and plug-in states.
6. Rename into place. Only now is it called complete. With something missing it says **SAVED, BUT NOT COMPLETE** and names it.

A crash leaves only the `.part` file and a note in the app's folder; the next start says so and offers to remove it. The song and its sources are only ever read. A new archive never replaces an old one.

**The installer** counts as verified only when the app inside it is the app that is running: the DMG is opened read-only and its executable compared with the running one by SHA-256. The owner picks it once; the app keeps a copy per version (about 63 MB each). On Windows the same with
the portable ZIP. An installer that can't be compared can be added by hand and is labelled NOT VERIFIED. The app never downloads one.

**Plug-ins:** name, maker, format, identifier, version installed when archived, where used, mapped and automated parameters. Never the plug-in, licences or its own sample library.

**Opening an archive** checks the list first (absolute or `..` paths, links, duplicate names, impossible sizes: refused), unpacks into a temporary folder, verifies, then renames to a new folder, never over an existing one. An archive unzipped in Finder is also a working project.

**Wavetables:** `Project.json` maps the path in the song to the file in `Assets`. A table missing at its own path is looked up there. The song itself isn't rewritten, so older builds still open it.

## 6. Threads and safety
- Nothing here touches the audio thread or takes its lock beyond what SAVE does today (plug-in states are captured the same way).
- One file job at a time, shared with renders. Workers use low priority. Playback during a collect is measured, not assumed (plan, test 9).
- Every written file: temporary name, flush, read back, rename. Every move of old content goes to `Versions`, never to deletion.

## 7. For the reviewer
1. Song notes as the common ancestor, with a list of earlier hashes to recognise late syncing (s4): any case missed?
2. The wavetable map outside the song, rather than a new chunk (decision 4).
3. A small streaming ZIP writer of our own (stored / deflate, no ZIP64) instead of JUCE's; JUCE still reads.
4. Unproven until a Mac run: volume UUID, comparing the installer, files not yet downloaded from iCloud, permission questions with an ad-hoc signed app.

## 8. As built: corrections to this design (25 Dec 2026)
| Was | Is |
|---|---|
| s2: HELIX is the only outside dependency | **Wrong.** CHOPPAGE's breaks are also kept by path, and CHOPPAGE plays another file of the same name when one is missing (NEW-079). Projects and archives carry them and guard against that |
| s2, s4: 20,000 characters of notes | 20,000 **bytes** in the song file (NEW-076) |
| s4: the rule run again just before writing | Also: a journal on the local disk for a save that stops half way, and an atomic exchange whose replaced file is looked at afterwards |
| s6: low-priority workers, one file job at a time | One archive or render at a time; saves and looks at folders have threads of their own at normal priority |
| s7.3: a ZIP writer of our own without ZIP64 | miniz 3.0.2 (MIT, `third_party/miniz`), streamed, with ZIP64 |
| s5: the installer compared by version | Every file, link and executable bit of the app inside it compared with the running app |
