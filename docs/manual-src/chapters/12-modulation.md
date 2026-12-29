# Modulation: LFO, DRAW and ENV

**Modulation** means a control moves by itself. An **LFO** goes round and round. **DRAW** is an LFO whose shape you draw. An **ENV** (envelope) moves once for each note.

Every instrument has its own set: **LFO 1-8**, **DRAW 1-4** and **ENV 1-8**. So has every mixer channel. An instrument's sources move that instrument's controls. A channel's move that channel's.

## Make a filter wobble

1. Open a synth's page. The dock is along the bottom.
2. Drag the key **LFO 1** onto **CUTOFF**.
3. A coloured ring appears round the knob. The ring is how far it moves.
4. Drag the **ring** to change the amount. Drag the **knob** to change the middle.
5. In the dock, set **RATE** to `1/8`.

![LFO 1 on an acid line's cutoff](m_lfo)
@ 640,330 | The ring: LFO 1 moves CUTOFF by 45%.
@ 40,646 | **The sources.** A small number shows how many controls each one moves.
@ 586,674 | The shape, as it plays.
@ 340,800 | **SHAPE**, **RATE MODE** and **RATE**. SYNC follows the song's tempo. HZ is free.
@ 440,846 | **TRIGGER** decides when it starts again.
@ 1090,652 | **DESTINATIONS.** Every control this source moves: its amount, on or off, open, remove.

## When does it start again?

| TRIGGER | It starts again |
|---|---|
| **FREE** | Never. It just runs |
| **SONG** | With the song's position, so it is the same every time you play |
| **TRACK** | On each note of a track you choose |
| **INSTRUMENT** | On each note of the instrument |
| **MANUAL** | When you press its key |

**BIPOLAR** moves both ways round the knob's setting. **UNIPOLAR** only moves one way.

## DRAW your own shape

![DRAW, with bent slopes](m_draw)
@ 386,644 | Drag a point. Double-click to add one. Right-click to delete it.
@ 530,650 | A **diamond** bends the slope it sits on. Every slope has its own bend.
@ 624,592 | **CYCLE GRID** splits the cycle into 8, 16 or 32. **SNAP** puts points on it.
@ 1000,772 | The picked slope's bend, by number.
@ 850,800 | **EDIT MODE: FREE DRAW** draws with the mouse in one stroke.

## ENV: a movement for each note

![ENV 1 on the resonance](m_env crop=0,540,1440,385 w=1)

**DELAY** waits, **ATTACK** rises, **HOLD** stays, **DECAY** falls to **SUSTAIN**, **RELEASE** fades when the note ends. **ONE-SHOT** always runs to the end, however short the note.

## On the mixer

Press **MODULATE** on the mixer. The dock opens under the strips and follows the strip you touch. A track's LFO can move its fader, sends, pan and its inserts.

![Modulating a track](m_mixer_mod)

## The matrix: everything in one list

Press **MODULATION** in the navigation row, or `Cmd+Shift+2`.

![The modulation matrix](m_matrix crop=0,146,1440,414 w=1)
@ 24,290 | Change the source, the destination, the amount or the trigger.
@ OPEN | **OPEN** goes to the page the control is on.
@ REMOVE | **REMOVE** takes away only this one.
@ SONG MODULATORS | The older, song-wide modulators, with extra kinds: follower, stepper, random and more.

:::limits What it can't do
Switches and lists of choices can't be modulated. Neither can **MONO**, **PITCH** and **FINE** on PARAMS. Modulation is worked out many times a second in small steps, so very fast LFOs are smooth but not exact to the sample.
:::
