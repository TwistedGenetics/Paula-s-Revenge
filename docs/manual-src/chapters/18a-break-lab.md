# Break Lab

Take a break apart, treat each hit, and write new patterns from it. Press `Cmd+6`, or the **BREAK LAB** key.

Your sample and your song stay as they are until you press one of the keys that says otherwise: **KEEP SLICES**, **SAVE NEW**, **CHOP HERE**, **MAKE BLOCK**, **TO PHRASE** or **4 VARIATIONS**.

## The slices

![BREAK LAB, the SLICE tab](m_break)
@ DETECT | **CUT** and **DETECT** find the hits, or cut equal parts.
@ 516,251 | How long the break is. That gives its tempo.
@ 500,420 | Click a slice to hear it. Drag its left edge to move it. Double-click for a new one.
@ LOCK | A locked slice never moves, whatever you cut again.
@ 1210,530 | This slice's own sound.
@ KEEP SLICES | The markers onto the instrument: `C-3` plays slice 1.
@ SAVE NEW | A new instrument of the break as you hear it.

A slice's dial only changes what you hear here. To use it in the song, press **SAVE NEW**. The instrument you started from stays as it is.

- **PITCH** alone works as on an old sampler: higher is shorter. With **STRETCH** the length stays.
- **KEEP TIME** keeps every slice starting where it did, however long you make one.
- **LENGTH** makes a slice last a note value, such as 1/8, at the break's tempo. `T` is a triplet, `D` is dotted. A length that can't be reached is marked in the list.

## The pattern

- **PREVIEW**, or `Space`, plays the pattern round and round.
- Double-click a step to put the picked slice there. Right-click clears it.
- Pick a **STYLE** and press **WRITE BEAT**. Press it again for another. **MUTATE** changes a few things. **RE-ROLL BAR** writes only the picked bar.
- **AS RECORDED**, at the top of the STYLE list, puts the break's own pattern back.
- **TIMING: EXACT** keeps the drummer's feel, with `Mxx` commands. **1/16 GRID** puts every hit on a line.

![The PATTERN tab: twelve tools for the preview](m_lab_pattern)
@ CUT UP | The tools. Each has its own amounts and choices.
@ APPLY / EDIT ME | Does it. Press it again for another go.
@ REVERT | Back to before the last tool.
@ CHOP HERE | The pattern onto this block's track.

## Groove

![The GROOVE tab](m_lab_groove)
@ GET GROOVE | How late each 1/16 of the bar is played.
@ APPLY TO PREVIEW | The same feel on the preview.
@ SAVE GROOVE | Keep it, for any song. There are four places.

**TARGET: ALL TRACKS** puts the groove on every track of the block instead. It tells you how many notes first.

## Live drum layers

Put your own kicks and snares under the break's. They are live: nothing is rendered, and you can change them at any time, also while the song plays.

![The LAYER tab: four one-shots](m_lab_layers)
@ 975,328 | The four slots. Kicks go under kicks, snares under snares.
@ BROWSE | Loads a sample into a slot.
@ 1120,545 | The picked slot's sample. The line is its envelope.
@ 874,665 | Its dials. You hear every change in the song at once.
@ SOURCE | What you hear in here: the break alone, both, or the picked slot.
@ MIX | The preview through the instrument's effects, the track and the mixer.

1. Press **BROWSE** on **KICK 1** and load a kick.
2. Press **PREVIEW** and turn **VOLUME** and **COARSE** until it sits.
3. Two kicks thinner together than alone? Try **POLARITY**, or a little **ALIGN**.
4. Press **CHOP HERE**. The notes are ordinary notes. Move one, and its layers move with it.

- **M** switches a slot off. **S** lets you hear it alone, only in here.
- **ONE SHOT** rings through. **GATED** stops when its hit does.
- **FOLLOW HIT** makes a quiet hit's layers quiet too. **FIXED** keeps them as they are.
- One note can play the whole break: each kick and snare still has its layers.
- A slice called by the wrong name? Right-click it in the wave and say what it is.

## A matched break

**MATCHED BREAK**, beside 4 ONE-SHOTS, puts one sample or a second break under this one: its kicks under these kicks, its snares under these snares. Pick it, set **LEVEL**, then press **SAVE NEW**. The two become one instrument.

## Into the song

- **CHOP HERE** writes on the **TRACK** you choose, in this block. If something is there, it asks: replace it, or fill only the empty lines.
- **MAKE BLOCK** makes a new block after this one. **4 VARIATIONS** makes four.
- **TO PHRASE** makes a phrase: one note plays the whole pattern.

They become ordinary notes. Edit them like any others.

:::limits Good to know
- While the song plays, **MIX** puts the preview on the track you are on, in place of its notes. They come back when you stop it. **DRY** leaves the song alone.
- **SAVE NEW** can bake the layers into the sample. That is close to the live sound, not the same: tails and early layers lie in the neighbouring slices, and pitch, volume and REVERSE then move everything together. Effects are never baked in. Live is the exact one.
- Does another track play the same instrument, with effects on it? Then **MIX** is heard through that track, and the page says so. Press **DRY** or preview a copy to hear it by itself.
- A song with live layers doesn't open in PW.19, RC1 or earlier.
- A pattern has 16 steps to a bar. Hits closer together than that can't all have a line. The page tells you how many.
:::
