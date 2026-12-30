# Tables, phrases and chords

Three ways to get a lot from one note.

| | What it is | Use it for |
|---|---|---|
| **TABLE** | 16 rows of changes that run inside a note, in ticks | Arpeggios, flams, ratchets, plucks |
| **PHRASE** | A little pattern a note plays instead of its sample | A chopped break or riff on one key |
| **CHORD** | Up to 8 notes from one note | Chords on plug-ins and MIDI synths |

## Tables

Press **TABLE** on the bottom row, or `Cmd+9`.

![A table: a minor arpeggio that repeats](m_table crop=0,146,1440,764 w=1)
@ ON | **ON**: every note of this instrument plays with its table.
@ 116,212 | **SPEED**: ticks for each row. 1 is fast. 0 is one row a line.
@ 210,300 | **NOTE**: semitones above (or below) the note you play.
@ 540,300 | **VOL**: `40` is as played.
@ 880,396 | **FX1 / FX2**: commands. `>00` goes back to row 0, for ever.
@ PRESETS... | **PRESETS**: 512 ready-made tables, with a search.

**Try it:** on a RAVE stab, type `0`, `3`, `7`, `12` down the NOTE column, and `>00` beside the last. Each stab is now a rolling minor arpeggio.

**A ratchet:** on a snare, put `E90` in FX1 on rows 2 and 4. One snare becomes three.

### The table bank

**TABLE BANK** holds up to 255 tables that any instrument can use. In the pattern, `&01` plays one note with table 01 of the bank, and only that note. `$05` plays a note with instrument 05's own table.

![The table bank](table_bank crop=0,146,1440,764 w=1)

## Phrases

Pick an instrument, press **PHRASES** in the bottom row, then **ADD**. Press **PHRASES** again to go back.

![A phrase, written like any pattern](m_phrases)

- Write in it as you write in the pattern. (Its line numbers are ordinary numbers, not hex.)
- **LOW KEY** and **HIGH KEY** choose which notes play it. You can have 16 phrases on different keys.
- **LPB** is its speed. **4** is the song's own, **8** twice as fast.
- **TRANSPOSE** on: the phrase follows the note you play.

**CHOP TO PHRASE...** (right-click an instrument) cuts a break and writes it as a phrase. Then one key plays the whole chopped break, and higher keys play it pitched up.

## Chords

Chords work on **plug-in** and **MIDI out** instruments. (For the built-in RAVE and ROM synths, use their own **CHORD** knob.)

1. Press `Cmd+3` for the CHORDS page.
2. Click a slot on the left. Double-click a chord on the right to put it there.
3. In the pattern, `#01` beside a note plays slot 01 on that note.

![CHORDS](m_chords crop=0,150,1440,760 w=1)
@ RECORD CHORD | Play your own chords in, one after another.
@ AUDITION | Hear each one as you click it.
@ MINOR | Show one family, or type to search.

If you play a chord on a MIDI keyboard with EDIT on, and it matches a slot, it goes in as one note and a `#`.
