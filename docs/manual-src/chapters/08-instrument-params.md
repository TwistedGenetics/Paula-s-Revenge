# Instrument parameters

**PARAMS** opens the picked instrument's sound settings. Everything starts neutral, so nothing changes until you turn something.

![PARAMS, for a sample](m_params)
@ LOW | **FILTER.** Low, high, band, and more. **PAULA SVF** picks the filter's character from 36 models.
@ 516,300 | **FILTER ENVELOPE.** Moves the filter on every note.
@ 716,300 | **VOL** goes into the EQ and effects. **OUT** is the level after them.
@ 1070,300 | **AMPLITUDE ENVELOPE.** How the note starts, holds and dies away.
@ POLY | **POLY / MONO.** POLY: notes ring through their release. MONO: a new note takes over.
@ TUNE TO C | **TUNE TO C** finds the sample's pitch and tunes it.
@ >BEAT SYNC | **BEAT SYNC** makes the sample last a number of lines.
@ 720,740 | **MODULATION.** Drag an LFO onto a knob above.

## VOL or OUT?

They look alike and do different jobs.

- **VOL** is how hard the sound hits its own EQ and effects. Turn it up and a drive distorts more.
- **OUT** is the level afterwards. Turn it to balance the mix without changing the tone.

## Envelopes

| Knob | What it does |
|---|---|
| **ATK** (attack) | How long the sound takes to reach full level |
| **DEC** (decay) | How long it takes to fall to the sustain level |
| **SUS** (sustain) | The level it holds while the note is held |
| **REL** (release) | How long it takes to fade after the note ends |

**Older projects:** there, a new note cuts the last one on its track with no release. Right-click **POLY** and choose **ON** to let notes release. New projects have it on.

With **VOL ENVELOPE** on, `OFF` starts the release. With it off, `OFF` cuts the sound.

## Width and mono bass

**WIDTH** makes the sound narrower or wider. **MONO** makes everything below a frequency mono. For bass, set **MONO** to `<120HZ`: the low end stays solid in a club and the top stays wide.

## The instrument's own EQ and effects

**EQ** and **FX** in the INSTRUMENTS panel, or **INSTR FX** in the navigation row, give each instrument its own EQ and four effects, before the mixer.

![An instrument's effect page](m_draw crop=0,146,1440,419 w=1)

The row under the effect shows the order the sound goes through. The four **MACRO** knobs each move several controls at once: press **TARGETS...** beside one.

## Instrument list tricks

- **SOLO** plays only this instrument, wherever it is. `Cmd`-click adds another.
- **MORE** has rename, replace, save, load, chop and layer.
- **REPLACE - KEEP SETTINGS...** swaps the sound but keeps the envelopes, effects and modulation.
- `Cmd+C` and `Cmd+V` in the list copy an instrument, with its effects and modulation, to another slot.
