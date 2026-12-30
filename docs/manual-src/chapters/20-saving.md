# Saving, projects and backups

## Save

`Cmd+S` saves. The first time, it asks for a name, and the song takes the file's name. `Cmd+Shift+S` saves under a new name.

- A song is one `.prv` file. **Every sample is inside it.**
- Saving happens in the background. The music keeps playing.
- The old file is only replaced once the new one is complete.
- If a name is taken, you choose: overwrite it, use another name, or cancel.
- If something else changed the file, that version is kept first, and the status line says so.

## Load

**LOAD** (`Cmd+O`) lists the ten projects you last opened or saved. The latest is first.

![LOAD](x_load w=1)

- **Double-click** one to open it. **NOT FOUND** means its file has moved.
- **BROWSE FILES...** opens any song or module.
- **NEW PROJECT** starts an empty one.

If you have changes you haven't saved, it asks before it opens anything.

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
| **THE SONG AS AN MP3** | The same as **Export MP3...**, below |

Reverb and echo tails are allowed to ring out. MIDI and CV instruments play outside the computer, so they can't be in a WAV.

**Save MOD...** writes a ProTracker file. It can only hold what a MOD can: samples, notes and ProTracker's commands. The app says what it left out.

## Exporting an MP3

**Export MP3...** in the menu makes one MP3 of the whole song, for sending to someone or playing on a phone.

1. Choose a quality. The first one, **320 KBPS**, is right for nearly everything.
2. Choose the name. It starts in your **EXPORTS** folder.
3. Carry on working, or press **STOP**. The status line says when it's done.

![The five qualities](m_mp3 crop=440,300,560,330 w=0.75)

| Quality | Good for |
|---|---|
| **320 KBPS** | The best. About 2.4 MB a minute |
| **256** or **192 KBPS** | A smaller file that still sounds good |
| **128 KBPS** | The smallest: a quick idea to share |
| **VBR, HIGH QUALITY** | Close to 320, using fewer bits where the music is simple |

- The **MONITOR** dial doesn't change it. It is what comes out of the master bus, as in a WAV.
- An export is made with your sound card's buffer size, so automation and modulation sound as you heard them.
- If a plug-in or a break is missing, you see a list first. **SHOW ME** takes you to the instrument. **EXPORT ANYWAY - INCOMPLETE** goes on without it.
- An MP3 holds 48 kHz at most. If your sound card runs at 96 kHz, the song is played into it at 48.
- At 192 and 128 the encoder turns the song down very slightly (0.3 to 0.4 dB), so loud peaks don't clip.
- If the status line says that macOS stopped the encoder, `INSTALL.txt` on the disk image has the one line that allows it.
- If you stop it, or something goes wrong, a file that was there before stays as it was.

Keep a WAV as your master. An MP3 always loses a little.

:::note
MP3s are made by **LAME** 4.1 (https://lame.sourceforge.io), a separate free program inside the app. Its licence and its whole source code are in the app too, in `Contents/Resources/LAME`.
:::

## Newer and older versions

A song that uses a new feature may not open in an older version of the app. It says so instead of opening it wrongly. The first time you save such a song over an older file, the older file is kept beside it.
