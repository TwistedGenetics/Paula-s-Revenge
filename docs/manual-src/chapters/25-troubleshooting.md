# Troubleshooting and diagnostics

## No sound

1. Is the song playing? The time at the top should move.
2. Is **MONITOR** (top right) above 0%?
3. Is something on **SOLO**? A lit **S** on a track, or **SOLO** in the INSTRUMENTS panel, silences the rest.
4. Is the track muted? Look for a lit **M**.
5. Menu, **Audio / MIDI Settings...**: is the right output picked?
6. Does the instrument say **OFF** in the list? Its **ON** key is on its PARAMS page.

## Clicks, crackles and drop-outs

- Raise the buffer size to 512 or 1024 in **Audio / MIDI Settings...**.
- Close other heavy programs. Watch **CPU** at the top.
- **BOUNCE** a heavy plug-in part to a sample.
- A click where one note follows another on a track? If the sound has a VOL ENVELOPE, right-click **SONG** and turn **NOTE RELEASE** on.
- A sound with no envelope, cut by the next one, with **CLEAN**? Right-click **SONG**, choose **ANTI-CLICK**, then **ON, 1 MS**. It is saved with the song. One instrument can have its own: **ANTI-CLICK** beside **POLY**, in PARAMS. Leave drums **OFF** there.
- On the other machines, or for one note only, try `EF5` on the second note.

## The keys don't write notes

- **EDIT** must be on. It is red when it is.
- The line under the navigation keys should say **KEYS: PATTERN**. If not, click the pattern.
- The cursor must be in a NOTE column.

## The keys type a command instead of a note

The cursor is in an FX column. Press the left arrow until it is on the note.

## A note doesn't play

- It may have a condition (`?xy`) or a chance (`Kxx`).
- It may be muted: it is drawn struck through. `Cmd+Shift+U` switches it back.
- `S20` on a sample with 16 slices has no slice to play.

## A plug-in isn't in the list

- Press **RESCAN**.
- On Windows only VST3 plug-ins work, on a Mac AU and VST3. Older VST2 plug-ins don't.
- A plug-in that crashed while being checked is left out. Update it, then rescan.

## A song won't open

- **"Saved by a newer version":** update the app.
- Straight from a cloud folder: wait for the sync, then try again.
- Damaged: look in the project's `Versions` folder, or for the copy kept beside the song.

## The mix sounds dull

Look at **AUDIO** at the bottom left. **A500** cuts the top on purpose. Try **A1200** or **CLEAN**.

## My modulation is moving the wrong amount

Drag the **ring** for the amount and the **knob** for the middle. In the matrix, look for a second source on the same control.

## Report a problem

![BUGS & REQUESTS](x_notes_bugs crop=354,165,1086,640 w=0.8)

1. Menu, **Feedback Notes**. Press **+ BUG**.
2. Say what you did, what you expected, and what happened.
3. **CAPTURE** adds a picture of the window.
4. **EXPORT FEEDBACK ZIP** puts it all in one file on the Desktop.

For sound problems, also choose **Diagnostics...** in the menu. It saves a report with every drop-out the app noticed.

Nothing is ever sent anywhere by itself. You decide who gets the file.

## Known limits

- One track plays one note at a time (chords on plug-ins and one-key chords are the exceptions).
- 16 tracks, 63 instruments, 256 lines in a block.
- **Export MP3** makes the whole song. For stems, use WAV.
- MIDI and CV instruments can't be in an exported WAV.
- The Drum Lab runs at the song's speed.
