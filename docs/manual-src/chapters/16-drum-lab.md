# Twisted Drum Lab

A step drum machine for your own samples. Up to **16 drums** and **8 patterns** live inside one instrument, and the whole kit plays through **one track**.

## Make a beat

1. Pick an empty instrument. **LOAD**, **BUILT-IN SYNTH**, **DRUM LAB**.
2. Double-click a lane's name. The sample browser opens for that lane. Load a kick.
3. Do the same for a snare and a hat. Or drop files from the Finder straight onto the lanes.
4. Click steps to switch them on.
5. Press **PLAY**, or `Space`.

![Twisted Drum Lab](m_drumlab)
@ 190,226 | **PATTERNS.** Eight. Keys 1 to 8 pick one.
@ 2 BARS | **LENGTH.** 1, 2, 4 or 8 bars.
@ BAR 1 | Which bar you see and edit.
@ 170,402 | A lane: one drum. **M** mutes it, **S** solos it.
@ 370,402 | A step. **Click** for on or off. **Drag up or down** for how hard it hits. **Right-click** to select it.
@ SHOW 16 LANES | The other eight lanes.
@ BROWSE SAMPLES | Another sample for this lane. Its settings and steps stay.
@ 1148,730 | The selected step's own settings.

:::tip Velocity is the groove
The height of a step is how hard it hits. Make the off-beat hats lower than the on-beat ones, and add a few very low ghost snares. The pattern above does both.
:::

## Keeping time with the song

- Press **PLAY** while the song plays and the pattern joins in at the song's own place in the bar.
- The white marker shows the step you **hear**.
- Some effects are late: a look-ahead limiter, for one. The app holds everything else back so that the song stays together. With the song **stopped** you don't wait for that. A drum you try, or **PLAY**, sounds at once. In such a song it is then heard at its track's level but without the track's effects and sends. The page says so while it lasts. The same goes for **KEYS: DIRECT AUDITION**. The song, bounces and exports always have the effects.
- A late effect on the **master** is the exception: everything goes through it. Bypass it while you write.

## Shape each drum

![A lane's sound, and a step's settings](m_drum_step)
@ SOUND | **SOUND**: pitch, start and end, filter and envelope.
@ LOOP AND EQ | Loop part of the sample. A three-band EQ.
@ EFFECTS | Four effects on this drum alone: built-in or your plug-ins.
@ MODULATION | LFOs and envelopes for the lane's knobs.
@ 1148,454 | The selected step.

A step can also have one tracker command, such as `S04` or `U01`, which works on that drum only.

## Put it in the song

1. Press **DRAG TO THE TRACKER**, or drag a pattern's number onto a line in the pattern.
2. A note appears. `C-3` is pattern 1, `C#3` pattern 2, and so on up to `G-3`.
3. The pattern repeats until another one starts, or an `OFF`.

![Patterns 1 and 2 played from the tracker, on track 8](m_drum_note crop=360,350,1080,560 w=0.85)

Double-click that note to come back and edit the pattern. **CHANGE AT THE NEXT BAR** decides when a new pattern takes over: at once, at the next bar, or at the pattern's end.

## Kits

**KIT** saves and loads the whole kit: samples, sounds and patterns. **MORE** saves and loads one pattern.

:::limits Good to know
- The Drum Lab runs on the song's own speed. A lane can't run at a speed of its own.
- Commands that change the whole song (`F`, `B`, `D`, `E6`, `EE`) and the throws (`!`, `%`) go beside the pattern's note in the tracker, not in a step.
- A song with a Drum Lab in it won't open in versions of the app from before the Drum Lab.
:::
