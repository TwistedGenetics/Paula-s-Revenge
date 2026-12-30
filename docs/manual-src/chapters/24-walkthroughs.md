# Jungle and drum & bass walkthroughs

Eight short lessons, from a loop to a finished track. Each one works on its own.

:::note Before you start
Set **BPM** to 172 and **SPD** to 6. The number at the left of each example is the row as the app shows it, in hex. You need a one-bar drum break of your own.
:::

## 1. A jungle loop in five minutes

1. Load your break into instrument 01.
2. `Cmd+6`. Set **1 BAR**. Press **AUTO**, then **MAKE BLOCK**. Press `Space`.
3. Under REBUILD press **CLASSIC '94**.
4. On the LAB row, press the style key until it says **'94 ROLLERS**. Set **WILD** to 40. Press **EDIT ME**.
5. Don't like it? Press again. Liked the last one better? `Cmd+Z`.
6. Click one bar in the grid at the bottom and press **RE-ROLL BAR** to change only that bar.

**Next:** **4 VARIATIONS** makes four new blocks, the last ending in a roll. That is 16 bars of drums in one press.

## 2. Chop a break by hand

1. Load the break again into instrument 02, so it has no slices yet.
2. On its PARAMS page, switch **BEAT SYNC** on and set **LINES** to 16.
3. Make a new block with 16 lines.
4. Type this on track 1. `Sxx` picks which sixteenth of the break plays.

```pattern
ROW   NOTE IN  FX   FX2
00    C-3  02  S00  ---     kick
02    C-3  02  S02  ---
04    C-3  02  S04  ---     snare
06    C-3  02  S06  ---
07    C-3  02  S04  C10     a quiet ghost snare
08    C-3  02  S00  ---     the kick, early
0A    C-3  02  S0A  ---
0B    C-3  02  S00  ---     a double kick
0C    C-3  02  S0C  ---     snare
0E    C-3  02  S04  R31     a roll into the next bar
```

5. Play it. Now change one number and listen. The rhythm comes from the **row**; the drum comes from the **S number**.

Does your break have its snare somewhere else? Press **EDIT** and look where the `S` tags fall on the wave.

**Next:** highlight the block, right-click, **RE-SEQUENCE THE SLICES**. The rhythm stays and the drums change.

## 3. Sub and reese

1. Instrument 03: **SUB**, preset **CLEAN SUB**. Set **MODE** to **LEGATO**.
2. On track 2, write a slow line. Jungle bass leaves space.

```pattern
ROW   NOTE IN  FX
00    F-1  03  ---
0C    D#1  03  G08     glide down
10    F-1  03  ---
1C    OFF              a gap
1E    G#1  03  G04
20    F-1  03  ---
38    C-2  03  G10     a slow slide up
```

3. Instrument 04: **REESE**, preset **DARK ROLLER**.
4. Right-click it, **LAYER: PLAY ANOTHER TRACK'S NOTES...**, follow track 2, play on track 3. Set its **TRNS** to 12. The reese now plays the same line an octave higher.
5. In the mixer press **DUCK**. Trigger: 1. Ducked: 2 and 3. Depth small, **RELEASE** about 150 ms.
6. On the reese, set **MONO** to `<120HZ`. The sub stays solid and the reese stays wide.

## 4. Hardcore stabs

1. Instrument 05: **RAVE**, **TYPE** STAB. Its **CHORD** is MINOR, so one key is a whole chord.
2. Put stabs off the beat on track 4.

```pattern
ROW   NOTE IN  FX
02    A-3  05
06    A-3  05
0A    C-4  05
0E    A-3  05  N06     cut short
18    F-3  05
1E    G-3  05  !C2     into the echo
```

3. Put `?44` on one stab so it plays every fourth time only.

**Next:** open its **TABLE** and load the preset **MINOR ARP**.

## 5. An acid line

1. Instrument 06: **ACID**, preset **CLASSIC**.
2. On the DEVIL FISH tab set **SLIDE** to **TIED NOTES**.
3. On track 5:

```pattern
ROW   NOTE IN  FX
00    C-2  06  C40     an accent
01    OFF
02    C-2  06
03    C-3  06          tied: it slides up
04    OFF
06    D#2  06  C40
07    OFF
08    C-2  06
0A    G-2  06  C40
0B    A#2  06          tied
0C    OFF
0E    C-3  06  C40
0F    OFF
```

4. Drag **LFO 1** onto **CUTOFF**. Set **RATE** to **4 BARS** and a small amount. The line opens and closes slowly.

## 6. A rolling beat in the Drum Lab

1. Instrument 07: **DRUM LAB**. Load a kick, a snare, a hat and a ghost snare (the same snare again is fine).
2. **2 BARS**. In bar 1: kick on steps 1 and 11, snare on 5 and 13, hats on every odd step.
3. Drag every second hat down to about half.
4. Ghost snare on 8, 10 and 16, dragged very low.
5. **BAR 1**, **COPY BAR**, **BAR 2**, **PASTE BAR**.
6. In bar 2, select the last hat and set **ROLL** to 3, **OVER 2 STEPS**.
7. Set **DELAY** to 1 on the ghosts. Now it leans back.
8. Press **DRAG TO THE TRACKER** and drop it on a track, or drag the pattern's number onto line 00.

## 7. From a loop to a track

A shape that works, in 16-bar parts:

![A simple arrangement](diagram:arrange)

1. Name your blocks, and add sections: INTRO, DROP, BREAKDOWN, DROP 2, OUTRO.
2. **Take things away** for the intro. **CLONE IN PLACE**, then mute or delete parts of the copy.
3. **Build:** in the last block before the drop, raise `Hxx` on the break each bar, and end on a roll.
4. **Leave a gap.** `EC1` on the last beat of the break. Silence makes the drop hit.
5. On the drop's first row put `H00` to open the filter, and a crash.
6. Change something every 8 bars. One change is enough.

**Stuck?** Use **LIVE** and **REC ARRANGE**, and play the arrangement with your hands.

## 8. Mixdown

1. Play the loudest part. Open **LOW-END CHECK** and fix what it says.
2. Set the drums, then the bass, then everything else.
3. Cut below 100 Hz on everything that isn't kick or bass, with each track's EQ.
4. Check **AUDIO**: A500 is dull on purpose, A1200 is brighter, CLEAN has no filter.
5. **Render WAV...**, **SONG**.
6. Listen in a car, on headphones and on a phone. Write what you hear in **Song Notes**.
7. When it's done: **Collect All & Save...**.
