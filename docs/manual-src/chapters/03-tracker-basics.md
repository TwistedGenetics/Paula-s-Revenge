# Tracker basics

If you have never used a tracker, read this chapter slowly. It is the one idea everything else stands on.

## Lines, tracks and blocks

![How a song is built](diagram:song)

- A **line** is one step in time. Time runs **down** the screen.
- A **track** is one column. Each track plays one note at a time. A song has 8 tracks to start with, up to 16.
- A **block** is a grid of lines and tracks: a loop, usually 64 lines.
- The **sequence** is the list of blocks, in the order they play. The same block can be in it many times.

## What is in a cell

![One step of the pattern](diagram:cell)

| Part | What it means | Example |
|---|---|---|
| NOTE | Which note, and which octave | `F-1` is F in octave 1. `D#1` is D sharp |
| IN | Which instrument plays it | `02` |
| FX | One effect command: a letter and two digits | `S04` plays slice 5 |
| FX2 | A second command on the same step | `C18` makes it quieter |

`OFF` in the note column stops the sound.

## Why the numbers have letters in them

Line numbers, instrument numbers and command values count in **hex** (sixteens). After 9 come A, B, C, D, E and F, then 10.

| Hex | Is | Worth knowing |
|---|---|---|
| `04` | 4 | One beat, at the usual speed |
| `10` | 16 | One bar |
| `20` | 32 | Half volume, two bars |
| `40` | 64 | Full volume, four bars |
| `80` | 128 | The middle of a 00 to FF value |
| `FF` | 255 | The most |

You don't have to do sums. Every command shows its meaning in words under the pattern and in the EFFECT COMMANDS window.

## Beats, bars and speed

At **SPD 6** (the usual setting):

- 4 lines are one beat.
- 16 lines are one bar. In hex, bars start at `00`, `10`, `20` and `30`.
- Each line lasts 6 **ticks**. Commands such as rolls and delays count in ticks.

**GRID** (in the BLOCK panel) sets which lines are drawn lighter: every 2, 4, 8 or 16.

## Writing notes

1. Put the cursor on a NOTE column.
2. Switch **EDIT** on (`Esc`, or the EDIT key). It turns red.
3. Play a key: the note goes in with the current instrument.
4. The cursor steps down by **STEP** lines.

![The computer keyboard as a piano](diagram:piano)

`[` and `]` change the octave. `-` and `=` change the instrument.

**Recording live:** press `Return`. The block plays with EDIT on, and what you play goes in as you play it. Press `Return` again to stop.

**You played something good with EDIT off?** Press `Cmd+R` (**CAPTURE**). The app remembers what you just played and writes it into the pattern.

## A first pattern to type

A plain two-step beat, with one sample on each track. Track 1 is a kick, track 2 a snare, track 3 a hat.

```pattern
ROW   KICK        SNARE       HAT
00    C-3 01      ---         C-3 03
02    ---         ---         C-3 03 C20
04    ---         C-3 02      C-3 03
06    ---         ---         C-3 03 C20
08    ---         ---         C-3 03
0A    C-3 01      ---         C-3 03 C20
0C    ---         C-3 02      C-3 03
0E    ---         ---         C-3 03 C20
```

`C20` on every other hat makes it half as loud. That small change is most of the groove.
