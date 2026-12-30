# Blocks, sequence and arrangement

## The BLOCK panel

![SEQUENCE, BLOCK and INSTRUMENTS](m_home crop=0,172,355,728 w=0.42)

- **BLOCK - / +** goes to another block. The song's order doesn't change.
- **LINES** sets the length, 1 to 256.
- **x2** doubles the block and repeats what is in it. **½** halves it, and asks if the second half was different.
- **NEW** makes an empty block. **CLONE** makes a copy.
- **SCROLL** chooses how much of the block you see: scrolling, the full block, or a half, quarter or eighth of it.
- **MORE** has the rest: rename, clear, delete, swap its number with the next block's, and purge blocks nothing uses.

## The SEQUENCE panel

Each row is a **position**: its number, the block it plays, the block's name and its section. A small `x3` says the block is used three times.

| Key | What it does |
|---|---|
| **- / +** | Which block this position plays |
| **ADD** | A new position after this one, playing the same block |
| **NEW** | A new, empty block in a new position after this one |
| **DEL** | Takes the position out. The block is kept |
| **▲ ▼** | Moves the position up or down |
| **CLONE IN PLACE** | Gives this position its own copy of its block |
| **LOOP SECT** | Plays this section round and round |
| **EDIT** | Cut, copy, paste, duplicate, combine |

**CLONE IN PLACE** is the one to remember. If a block is used five times and you change it, all five change. Clone it in place first and only this one does.

:::tip Names
`Cmd+R` with the keys in SEQUENCE or BLOCK names the block. The name shows everywhere the block is used.
:::

## Sections

Click at the right end of a row (**+ SECTION** appears) and type a name: INTRO, DROP, BREAKDOWN. Sections colour the arranger, and **LOOP SECT** loops the one you are in.

## The arranger

![The song from left to right](m_home crop=360,182,1080,175 w=1)

Each column is one position. Click one to go there. Click a section's name to jump to it. `Cmd+0` shows or hides the arranger.

While the song plays, a click **waits for the block to end**, then jumps, so the beat never breaks. The waiting position says **NEXT**. Right-click for **JUMP TO THIS POSITION NOW**, or to change what a click does.

## Working with several positions

1. Drag down the names, or click one and `Shift`-click another.
2. `Cmd+C`, `Cmd+X`, `Cmd+V` copy, cut and paste. `Cmd+D` duplicates.
3. Drag the **position numbers** to move them.

**COMBINE INTO ONE BLOCK** (under **EDIT**) joins the highlighted blocks into one long block, up to 256 lines.

## Loop part of a block

- Drag down the **line numbers**. The lines turn red and playback goes round them.
- `Cmd+[` and `Cmd+]` set the start and end at the cursor.
- `Cmd+Alt+Down` moves the loop on by its own length. `Cmd+Alt+Right` doubles it.
- **LOOP** (`Cmd+L`) switches it off and on.

## Editing notes in groups

Drag over notes to highlight them. Then:

| To | Do |
|---|---|
| Copy, cut, paste | `Cmd+C`, `Cmd+X`, `Cmd+V` |
| Transpose | `Cmd+Up` or `Cmd+Down`. Add `Shift` for an octave |
| Move them | Hold `Alt` and drag. Hold `Shift` as well to copy |
| Give them another instrument | `Cmd+I` |
| Mute them, but keep them | `Cmd+Shift+U` |
| Fill a gap with a pattern of values | `Cmd+Shift+F` |
| Make them play only sometimes | `Cmd+J` |

Right-click the highlight for all of it in one list.

![Right-click on highlighted notes](m_notes_menu crop=486,138,468,668 w=0.45)

**TRIPLETS...** (in that list) puts the highlighted notes of one track on triplet points: 3 in 4 lines, 3 in 8, or 3 in 16. The notes stay ordinary notes, with an `Mxx` command for their exact timing.

## Feel: GROOVE

**GROOVE** (under **MORE** on the bottom row, or `Cmd+K`) shifts some lines a little late as the song plays: swing, a lazy break, pushed hats, or a small human drift. Pick one, then how much. The notes in the pattern don't change. The Drum Lab stays straight unless you press its **FOLLOW SONG GROOVE**.
