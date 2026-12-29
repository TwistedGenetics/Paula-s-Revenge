# Saving, projects and backups

## Save

`Cmd+S` saves. The first time, it asks for a name, and the song takes the file's name. `Cmd+Shift+S` saves under a new name.

- A song is one `.prv` file. **Every sample is inside it.**
- Saving happens in the background. The music keeps playing.
- The old file is only replaced once the new one is complete.

## If the app or the computer crashes

The app keeps a safety copy every two minutes. After a crash it asks when you start again: **RECOVER** brings the song back as it was. Then press `Cmd+S` to put it back in its own file.

The safety copy stays on this computer. It isn't a backup.

## Project Folder: everything in one place

Choose **Project Folder...** in the menu. One folder then holds the song and what belongs with it.

![PROJECT FOLDER](x_storage_project crop=0,150,1440,560 w=1)

- **KEEP THE LAST 5 SAVES** keeps your last five versions in the `Versions` folder.
- **Song Notes.md** is plain text. You can read and write it on your phone.
- Your original song file stays where it was.

## Collect All & Save: a complete archive

When a track is finished, or before a new computer, choose **Collect All & Save...**. It makes one ZIP.

![ARCHIVE](x_storage_archive crop=0,150,1440,740 w=1)
@ 200,232 | **ALWAYS**: the song, its notes, its wavetables, and a list of its plug-ins.
@ 210,522 | **MIXDOWN**: the whole song as a WAV. Keep this on.
@ 180,574 | **STEMS**: a WAV for each track. Worth it for anything important.
@ CHECK FIRST | Tells you if anything is missing, before it starts.
@ COLLECT ALL & SAVE... | Makes the archive, and checks every file in it.
@ 1140,528 | What is **not** included.

Plug-ins can't go in the archive. That is why the mixdown matters: in ten years the plug-in may be gone, but the WAV will play.

**Open Project Archive...** unpacks one into a new folder and never writes over anything.

## Exporting audio

**Render WAV...** in the menu asks what you want:

| Choice | You get |
|---|---|
| **SONG** | One stereo 24-bit WAV |
| **STEMS** | A WAV for each track, group and send, and the master, all lined up |
| **THE HIGHLIGHTED RANGE** | A WAV for each track, of just the highlighted lines |

Reverb and echo tails are allowed to ring out. MIDI and CV instruments play outside the computer, so they can't be in a WAV.

**Save MOD...** writes a ProTracker file. It can only hold what a MOD can: samples, notes and ProTracker's commands. The app says what it left out.

:::limits
**Export MP3** isn't available yet. Export a WAV and convert it with another program.
:::

## Newer and older versions

A song that uses a new feature may not open in an older version of the app. It says so instead of opening it wrongly. The first time you save such a song over an older file, the older file is kept beside it.
