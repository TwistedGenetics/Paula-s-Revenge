# Built-in instruments

Press **LOAD**, choose **BUILT-IN SYNTH**, pick one, then **LOAD INTO**. **EDIT** opens its page again later.

![Choosing a built-in synth](browser_synths)

| Synth | What it is for |
|---|---|
| **SUB** | Clean sub bass. Never clicks. Also 808-style drops |
| **REESE** | Reese and hoover bass: detuned, moving, dark |
| **ACID** | A 303-style bass line, with accents, slides and extra dirt |
| **RAVE** | Stabs, pianos, organs, hoovers and mentasms, with one-key chords |
| **PAD** | Four layers for atmospheres |
| **MORPH** | A synth built round a filter that changes shape |
| **HELIX** | A wavetable synth with 54 presets. It can use your own wavetables |
| **CRAFTY** | A wavetable mono synth with an arpeggiator |
| **TG 101** | An early-80s one-voice synth |
| **GRANULAR** | Turns any sound into a cloud of tiny grains |
| **ROM** | Plays your own multisample libraries, four layers deep |
| **808** and **909** | Drum machines, made the way the originals make their sounds |
| **DRUM LAB** | A step drum machine for your own samples. It has its own chapter |
| **CHOPPAGE** | A break chopper with its own pads, effects and patterns |

:::note
**CHOPPAGE says a break isn't found?** Its file was moved or renamed. The break is silent, but its slices and patterns stay in the song. Press **FIND IT...** and pick the file, then save. A song saved as a **project** plays its own copies of the breaks, so it can't happen.
:::

## What every synth page has

![REESE](m_reese)
@ OSC | **Tabs** at the top: more controls behind each.
@ DARK ROLLER | **Presets.** The arrows step through them. Click the name for the list, and to save your own.
@ HOLD TO PLAY | **HOLD TO PLAY**, or use the note keys.
@ OUTPUT & KNOBS... | The page every plug-in has too: bend range, filter, envelopes.
@ 720,730 | **The modulation dock.** LFOs and envelopes for this instrument.

- Drag a knob up or right to turn it up. Hold `Shift` for fine moves. Double-click for its usual setting.
- **Right-click a knob** to modulate it, automate it, or put it on a pattern command.

![Right-click on a knob](synth_popup crop=544,200,356,540 w=0.35)

## SUB

![SUB](m_sub crop=0,146,1440,419 w=1)

**MODE** decides how notes join: **LEGATO** slides when notes overlap, **ALWAYS** always glides, **OFF** starts each note afresh, **POLY** plays chords. **HARM 2** and **HARM 3** add the harmonics that make a sub audible on a phone. **BEAT** adds a second sine for a slow, swelling throb.

## ACID

![ACID](m_acid crop=0,146,1440,419 w=1)

- **Accents:** a note with `C40` on its own line is accented. It hits harder and brighter.
- **Slides:** a note that runs straight into the next, with no `OFF` between, slides into it. Set **SLIDE** to **TIED NOTES** on the DEVIL FISH tab.

## RAVE

Pick a **TYPE**: STAB, PAD, ORGAN, BLEEP, BELL, HOOVER, MENTASM, PIANO or BELGIAN. **CHORD** plays a whole chord from one key, the way old samplers did. **LAYER** puts a second sound under the first.

## PAD

![PAD](m_pad crop=0,146,1440,419 w=1)

Four layers, **A** to **D**. Each has its own wave (or a sample of yours), filter and envelope. **MIX** balances them and can split them across the keyboard.

## 808 and 909

Each key is a drum, the same in every octave: `C` kick, `D` snare, `D#` clap, `F` closed hat, `G` open hat. One instrument is a whole kit on one track.

## How a new note starts

Most synths have two small switches, **ENV START** and **OSC PHASE**. At **AS NOW** nothing is different from before.

| You want | Set |
|---|---|
| Every bass hit alike | **OSC PHASE: RESTART** and **ENV START: FROM ZERO** |
| Each note of a roll to hit again | **ENV START: FROM ZERO** |
| Notes that flow into each other, with no new attack | **ENV START: LEGATO** |
| The small differences of an old synth | **OSC PHASE: RUN ON** |
| Fast rolls on PAD without clicks | **STEAL: FADE** (PAD only) |

A synth shows only the choices that change something for it. You can automate them: they step from choice to choice, as a note starts. A song that uses them doesn't open in PW.20 or earlier.

## Two synths from one part: LAYER

Right-click an instrument and choose **LAYER: PLAY ANOTHER TRACK'S NOTES...**. It then plays every note of another track, on a track of its own. The classic use: write the bass once, and layer SUB under it an octave down.

## Your own presets and instruments

- **PRESETS** on a synth's page saves its settings under a name.
- Right-click an instrument, **SAVE INSTRUMENT...**, keeps the whole thing: sound, EQ, effects, modulation and table. **LOAD**, **SAVED INSTRUMENT** brings it into any song.

:::note More detail
Every control of every synth is listed in this manual's **Reference: Built-in synths** chapter, inside the app.
:::
