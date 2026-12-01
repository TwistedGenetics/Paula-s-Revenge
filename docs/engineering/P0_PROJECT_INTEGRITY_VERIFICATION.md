# Project-integrity corrections NEW-019, NEW-020, NEW-021 — verification dossier

For the independent reviewer (instruction *Controlled Beta Programme* §12). The owner now makes real music in Private Beta 1, which
contains all three corrections. **None of them is accepted until the reviewer says so.** Line numbers are at `engineering-audit`
after this dossier's commit; Beta 1 (`a9ab385`) has the same code except where §4 says otherwise.

## NEW-019 — a failed Save / Save As could delete the song it was replacing

| | |
|---|---|
| Root cause | The save thread wrote `.<name>.saving`, then called `juce::File::moveFileTo`, which **deletes the target first** and then renames. If the rename then failed (target locked, permissions, a sync client holding the file), the old song was already gone and the new one was left as a hidden temporary. |
| Source | `Source/AutosaveFile.h`: `saveSongFile` (l. 238), `SaveStep` / `saveFaultHook` (l. 235–236), `autosave_detail::writeWhole` (l. 61), `replaceAtomically` (l. 54), `readsAsSong` / `sameShape` (l. 75–95). Caller: `PaulaEditor::startSaving` (`Source/PluginEditor.cpp`). |
| Correction | Pack → write the temporary and flush it (`FileOutputStream::flush`: `fsync` on macOS / Linux, `FlushFileBuffers` on Windows) and check its size → read it back as a song **with the shape that was written** (from NEW-021) → replace the song in one `std::filesystem::rename` (POSIX `rename`; on Windows `MoveFileExW` with `MOVEFILE_REPLACE_EXISTING`). The target is the old file or the new one, never missing. On any failure the old file is untouched; after a failed replace the new song is kept as `.<name>.saving`; the status line names the step. |
| Fault injection | FileTest NEW-019: each of the four steps made to fail in turn → song still the last good version, the right step reported, `.saving` kept only after a failed replace. A real (not injected) failure: the folder made read-only (POSIX, non-root — runs on the macOS CI runner; skipped on the VM, which runs as root). The old behaviour reproduced for the record (delete, then refused move → no song). |
| Before / after | `evidence/integration_2026-12-01/` NEW-019 lines in the FileTest logs; commit `4a7ced2`. |

## NEW-020 — a cut-short project file opened silently and could then overwrite the original

| | |
|---|---|
| Root cause | A `.prv` is zlib data. JUCE's `GZIPDecompressorInputStream` returns what it could inflate and cannot tell a finished stream from one whose input ran out; the reader deliberately accepts missing trailing sections (older versions are shorter). So a file cut by an interrupted copy or an unfinished sync opened with no error, and the editor bound the song to that file: **SAVE then wrote the fragment over it**. |
| Source | `Source/SongFile.cpp`: `packedDataComplete` (l. 710), its use in `readSongLimited` (l. 751, 1397), the note in `loadSongFile` (l. 1421); `Source/engine/Song.h` `incompleteFile` (l. 458, never saved); `Source/AutosaveFile.h` `fileToBindAfterOpen` / `fileToBindAfterRecovery`; `Source/PluginEditor.cpp` `loadSongFrom`, `recoverAutosave`. |
| Correction | The zlib trailer (Adler-32 of everything it unpacks to) is compared with the Adler-32 the reader computes over the unpacked data. Mismatch → the song still opens with what could be read (as before), flagged, with the note "THIS FILE ENDS EARLY … USE SAVE AS", **bound to no file**, so SAVE asks for a name. **Extended in this dossier's commit:** recovering a cut-short *autosave* used to bind the song to the file it came from; it now stays unbound too. |
| Fault injection | FileTest NEW-020: the beta fixtures and the golden file, whole → never flagged; each cut at every 1 % of its length and 1–4 bytes short (412 files) → 55 refused with a reason, 357 opened flagged, **0 silently**. FileTest NEW-020 (recovery): an autosave cut at 60 % is opened flagged and bound to nothing; a whole one is bound to its song. JourneyTest integrity: cuts at 10 / 50 / 90 / 99.9 %. |
| Before / after | `evidence/beta_2026-12-01/new020_before.txt` (the 10 / 50 / 90 % cuts opened silently with 2 blocks), `new020_after.txt`; commits `71f1f50` and this dossier's. |

## NEW-021 — samples over 2^24 frames reopened wrong

| | |
|---|---|
| Root cause | SAMPLE records up to 300 s and BOUNCE up to 5 minutes, at the device's rate: 26.5 M frames at 88.2 kHz, 28.8 M at 96 kHz. The writer wrote every frame; the reader capped a sample's length at 2^24 (16.8 M), read that many, then read the rest of the sample as the following fields. NEW-019's read-back only checked "reads as a song", so the save passed. |
| Source | `Source/SongFile.cpp` `kMaxSampleFrames` (l. 19), its use (l. 802); `Source/AutosaveFile.h` `sameShape` (l. 75). |
| Correction | Lengths up to 2^27 frames (134 M; the app makes at most ~61 M: 300 s + pre-roll at 192 kHz); the bytes-remaining bound (PR-SW-002) still limits what is allocated. Every save and autosave compares the shape of what reads back (block count and lengths, song list, every sample's length on both sides, not incomplete) and fails — keeping the old file — on any difference. |
| Fault injection | FileTest NEW-021: 2^24 + 48 000 frames stereo at 96 kHz round-trips sample-exact, the next instrument's name and the tempo intact; `sameShape` catches a cut sample; save + load exact. JourneyTest: two 28.8 M-frame samples save (186 MB) and reopen sample-exact. |
| Before / after | `evidence/beta_2026-12-01/new021_before.txt` (16 777 216 of 16 825 216 frames; next name garbage), `new021_after.txt`; commit `f80e4b4`. |

## Filesystem and platform behaviour

| Case | Behaviour | Tested? |
|---|---|---|
| macOS (APFS), Linux (ext4) | `rename` replaces atomically; data flushed before | APFS: CI runner (macOS); ext4: VM |
| Windows (NTFS) | `MoveFileExW(MOVEFILE_REPLACE_EXISTING)`: replace in one call | CI runner (Windows) — fault injection only, no real lock |
| A file locked by another program (antivirus, a sync client, Explorer preview) on Windows | the replace fails → old file kept, `.saving` kept, status names the step | **not tested with a real lock** |
| FAT32 / exFAT (USB sticks, SD cards) | rename-replace is not guaranteed atomic on these filesystems; a power cut during it could leave either file or, rarely, neither directory entry | not tested |
| Network shares (SMB / AFP) | atomicity depends on the server; a dropped connection mid-write fails the write or the verify (old file kept) | not tested |
| Cloud-synced folders (Dropbox, iCloud, OneDrive) | Paula's save is safe; the sync client may still produce "conflicted copy" files or deliver a file to another computer before it is complete — NEW-020 then flags it there | partly (cut files) |
| Power loss right after a save | the file's data is flushed, but the folder entry is not separately flushed: on some filesystems the rename may be lost (the previous version reappears), never a mix | not tested |
| Disk full | the write or the verify fails → old file kept, temporary removed | injected only |

## Project compatibility

No file-format change: still v37. NEW-020 reads files from every version (all are zlib); files written by Beta 1 open in later builds
and vice versa. A file with bytes appended after the zlib data, or damaged inside, is also flagged as ending early (the checksum
differs): it opens unsaved rather than silently — wording says "ends early" even where the damage is inside.

## Remaining failure scenarios (not covered)

1. A file damaged inside whose checksum still matches (practically impossible by accident; Adler-32 is not a cryptographic check).
2. Two copies of Paula saving the same file at the same time (one copy at a time is enforced per computer, not across computers on a
   shared folder): the last rename wins; nothing is half-written.
3. Real Windows file locks, FAT / exFAT media, network shares and power loss — the table above. Owner testing on real media would
   cover the common ones.
4. Older formats other than v32 and v37 have no frozen test files (NEW-014). The repository's `v032` … `v051` branches may let older
   writers be rebuilt to produce them; not attempted yet.
5. The editor's binding (no file after a cut-short open or recovery) is tested through the two helper functions the editor calls, not
   by driving the GUI.
