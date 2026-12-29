# Samples, recording and slicing

## Loading a sample

Click an instrument, press **LOAD**, choose **SAMPLE**. The browser takes the pattern's place.

![The sample browser](browser)
@ SAMPLES | The other tabs load synths, plug-ins, MIDI and CV instead.
@ + THIS FOLDER | **+ THIS FOLDER** keeps this folder in FAVOURITES. Keep as many as you like.
@ 700,550 | Up and down move through the files. Each one plays.
@ 620,760 | Click the wave to play from that point.
@ AUTO PLAY | **AUTO PLAY** off: files stay silent until you press `Space`.
@ LOAD INTO 02 | Loads it. `Return` or a double-click does the same.

- The note keys play the file at different pitches before you load it.
- Loading over a sound asks first: **KEEP SETTINGS & LOAD** keeps the volume, envelopes and effects; **CLEAR SETTINGS & LOAD** starts fresh.
- **Samples are kept inside the song.** You can move or delete the WAV afterwards and the song still plays.

## Recording a sample

Press `Cmd+4`.

![Recording, with the S950's sampler chosen](sampling_vintage)
@ INPUT | **SOURCE.** Your audio input, the app's own output (**RESAMPLE**), or the **RADIO**.
@ S950 | **SAMPLER.** CLEAN, or how an old machine would have taken it in.
@ 22K | Lower rates sound duller and grittier, and save the S950's famous warmth.
@ THRESHOLD | **TRIGGER.** By hand, when the sound gets loud enough, or when the song starts.
@ 720,560 | Keep the level high, but keep CLIP dark.
@ RECORD | **RECORD** (or `R`) starts and stops.
@ KEEP | **KEEP** puts the take in the instrument. **AGAIN** throws it away.

:::warn Feedback
**MONITOR** lets you hear the input. With a microphone, wear headphones first, or it will howl.
:::

## The sample editor

Press **EDIT** with a sample instrument picked.

![The sample editor](m_sample)
@ 700,272 | The wave. Drag to highlight a part. The wheel zooms.
@ 36,272 | **START.** Drag it in to skip the beginning. Nothing is deleted.
@ 36,222 | **LOOP** and **LOOP END.** Drag either in and the loop switches on.
@ CUT | Edits work on the highlight, or on everything when nothing is highlighted.
@ RESAMPLE | **RESAMPLE** changes the sample's rate. With **RAW** it folds and crunches like an old sampler.
@ STRETCH | **STRETCH** is the time stretch.
@ SLICE | **SLICE** opens the slicer.
@ TOOLS... | **TOOLS** has gain, trim, crossfade loop, pitch, and **SPLIT INTO STEMS**.

- `Space` plays or stops. `Cmd+D` copies the highlight to a new instrument.
- **SPLIT INTO STEMS** separates drums, bass, vocals and the rest. It runs on your computer. The first time, it downloads its model (about 175 MB for FAST, 700 MB for BEST).

## Slicing a break

1. Press **SLICE**.
2. Press **AUTO** to cut at the hits, or **EVEN** for equal slices.
3. Drag a numbered tab to move a cut. Double-click the wave to add one. `Alt`-click a tab to remove it.
4. Press **DONE**.

![The slicer](m_slicer crop=0,140,1100,400 w=1)
@ AUTO | **AUTO** cuts at the hits. **SENS** higher finds quieter ones.
@ EVEN | **EVEN** cuts COUNT equal slices.
@ SLICE TO KEYS | **SLICE TO KEYS**: `C-3` is slice 1, `C#3` slice 2, and so on up the keyboard.
@ PLAY THRU | **PLAY THRU**: a slice starts at its point and runs on to the end of the sample.

There are two ways to play slices:

- **`Sxx` in the pattern.** `S00` is slice 1, `S04` slice 5. The note stays free for pitch.
- **SLICE TO KEYS.** Each key is a slice. Good for playing by hand.

With no slices at all, `Sxx` still works: it splits the sample into 16 equal parts. On a one-bar break each part is a sixteenth. **SXX PARTS** makes it 32, 48 or 64 for longer breaks.

## Making a break fit the tempo

On the instrument's **PARAMS** page:

- **BEAT SYNC** speeds the sample up or slows it down to last **LINES** lines. The pitch moves with it, as on a turntable.
- **KEEP PITCH** stretches instead, with the metallic sound of an old Akai.

## Time stretch

![Time stretch](m_stretch crop=0,366,1108,184 w=1)

**CLASSIC** is the 90s Akai sound. **CYCLE** sets how metallic it is: shorter is buzzier, longer is more robotic. **PREVIEW** to hear it, **APPLY** to keep it. **AKAIZER** works in smoother grains.

## Bouncing: turn notes into a sample

Highlight notes and press `Cmd+B`.

![BOUNCE](m_bounce w=0.85)

- **THE HIGHLIGHTED NOTES** become a new sample instrument. Choose how much of the effects is recorded into it.
- **ONE INSTRUMENT** and **A GROUP** bounce just that sound.
- **WHAT HAPPENS** tells you exactly what will be made before you press **BOUNCE**.

`Cmd+Shift+B` (**RESAMPLE**) bounces and slices in one go, ready to chop again. It is the classic jungle loop: make something, resample it, chop it.
