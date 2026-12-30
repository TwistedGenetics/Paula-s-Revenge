# FX commands in practice

An effect command is a letter and two digits in an FX column. It changes one step: louder, later, backwards, repeated. This chapter shows the useful ones at work. **FX command reference**, at the end, lists every one.

## Putting one in

- **Type it.** Cursor in FX, EDIT on: `S`, `0`, `4`.
- **Or pick it.** Right-click an FX cell for **EFFECT COMMANDS**.

![EFFECT COMMANDS](m_command crop=30,110,1390,720 w=1)
@ 240,732 | The commands. Type a letter to jump to one.
@ 716,292 | Click a digit and change it.
@ 1250,292 | What it will do, in words.
@ 1000,426 | Examples. Click one to put it in.

**FX2** (the key above the pattern) shows a second column, so a step can have two commands.

:::tip Two halves
In a command written `Rxy`, **x** is the first digit and **y** the second, and they mean different things. In one written `Lxx`, both digits are one number.
:::

## Volume: the groove

```pattern
ROW   NOTE IN  FX
00    C-3  04  C40     loud
02    C-3  04  C18     quiet
04    C-3  04  C30
06    C-3  04  C10     a ghost
```

`Cxx` sets a note's volume, `00` to `40`. `A04` fades it down, `A40` fades it up.

## Chopping: Sxx, 9xx and Pxx

| Command | Starts the sample at |
|---|---|
| `Sxx` | A slice. `S00` is the first |
| `9xx` | A distance in: `910`, `920`. The classic tracker way |
| `Pxx` | A share of the whole sample: `P80` is half way |

```pattern
ROW   NOTE IN  FX   FX2
00    C-3  01  S00  ---     kick
04    C-3  01  S04  ---     snare
06    C-3  01  S06  ---
07    C-3  01  S04  C10     a ghost snare
0A    C-3  01  S00  ---     kick again
0C    C-3  01  S04  ---     snare
0F    C-3  01  S04  U01     the snare backwards
```

## Rolls and stutters

- `R31` plays again every 3 ticks, a little quieter each time.
- `R1A` is a fast roll that gets louder. Good on the last step before a drop.
- `E93` plays again every 3 ticks at the same volume.
- `EC2` cuts the note after 2 ticks. On every line it makes a stutter.

Highlight some notes, right-click, and **RATCHET** writes a roll that speeds up.

## Timing

- `ED3` starts a note 3 ticks late.
- `M20` is finer: a quarter of a line late. `MA0` is a quarter early.
- `F06` sets the speed, `FAC` the tempo (in hex: `AC` is 172).

## Slides for bass

```pattern
ROW   NOTE IN  FX
00    F-1  02  ---
0C    D#1  02  G08     glide down over 8 ticks
10    F-1  02  ---
1C    OFF
1E    G#1  02  G04     a quick slide up
20    F-1  02  ---
```

`Gxx` glides to the note without a new attack. It is the cleanest way to write a sliding sub.

## Filters

`Lxx` is a low-pass, `Hxx` a high-pass, `Wxx` a band-pass. `Qxx` adds resonance.

- **A build:** `H20` in bar 1, `H50` in bar 2, `H90` in bar 3, then `H00` on the drop.
- **A wobble by hand:** `L20`, `L60`, `LA0`, `L60` on four lines, with `QA0` beside them.

## Into the echo: dub throws

`!C0` throws one hit into the echo on SEND B, and the echo rings on over the dry drums. `%F1` throws one line into the reverb on SEND A.

```pattern
ROW   NOTE IN  FX   FX2
1C    C-3  01  S04  !C2     the snare into the echo, for 2 lines
```

The first `!` you type sets up a dub echo on SEND B for you, if it is empty.

## Joins without clicks

`EF5` fades what is **already playing** over 5 ms, under the new note. The new note still starts at full level. Put it on a retriggered break to smooth the join. `E36` fades over 6 ticks, in time with the song.

## Make a loop change by itself

| Put this on a step | It plays |
|---|---|
| `?14` | The first time of every four |
| `?44` | The fourth time of every four |
| `?01` | Only while you hold **FILL** (`F2`) |
| `?02` | Only when you don't |
| `K80` | Half the time, by chance |
| `X14` | At a slightly different volume each time |

Four bars with a `?44` crash and a few `K80` ghosts already sound like a longer part.

## Songs from other trackers

`0` to `F` are ProTracker's own commands, so MOD files load and play. ProTracker's own `E3x` and `EFx` mean something else, so they are kept as `~3x` and `~Fx`, play nothing, and go back into a MOD you save.
