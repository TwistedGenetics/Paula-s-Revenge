# Automation

Modulation repeats. **Automation** happens at a chosen place in the song: a filter that opens over eight bars, a fade, a drop into the reverb.

There are two ways to do it. Use whichever suits you: drawing, or typing.

## Draw it

1. Press **AUTOMATION** on the bottom row.
2. Pick a control on the left. Type to search, or just move the control on its page and it is picked for you.
3. Double-click the graph to add points. Drag them.

![Automation: the break's volume rising through a block](m_automation)
@ 486,664 | The controls of this track, its effects and its instrument. A star marks the ones with automation.
@ LINES | **POINTS** jump, **LINES** go straight, **CURVES** bend.
@ DRAW | **DRAW** paints. **LINE** drags a straight ramp.
@ SNAP: LINES | Where points land.

The envelope belongs to the **block**. If a block plays three times, its automation plays three times. For one long rise over several blocks, clone the blocks first.

`Cmd+Alt+A` shows the automation of the last control you moved.

## Record it

1. Switch **REC AUTO** on (bottom row).
2. Switch **EDIT** on and play.
3. Move a control. What you do is written as you do it.

## Type it: Vxx and Jxx

Each track has two automation knobs, **A** and **B**.

1. Open an effect. Press **LEARN AUTO A (V)**.
2. Move the control you want.
3. In the pattern, `V00` is the control's lowest setting and `VFF` its highest.
4. `Yxx` makes the next change glide over `xx` ticks.

```pattern
ROW   NOTE IN  FX   FX2
00    C-2  06  C40  V20     the filter low
20    ---  --  ---  Y60     the next change will glide
21    ---  --  ---  VE0     open, over 16 lines
```

A knob can also switch an effect on and off: press **LEARN AUTO A (V)**, then click the effect's **BYPASS**. Now `V00` is off and `V01` or more is on.

## Which one wins?

If a drawn envelope and a command move the same control, the latest one wins. When the block stops, the control goes back to the setting you gave it by hand.
