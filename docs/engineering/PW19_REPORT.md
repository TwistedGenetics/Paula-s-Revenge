# PW.19: Break Lab, VIEW, the FX columns, anti-click per instrument
1 January 2027 · `pw/pw19` from `pw/pw18` (`d375ef8`) · Brief: docs/tasks/PW19_BREAK_LAB_AND_TRACKER_2027-01-01.md. Linux only. **No Mac build, none asked for.** RC1 (run 53132941175, `57fa279`) is untouched and is the way back.
For ChatGPT's review. The brief asks for this before a Mac build is proposed.

## 1. What is there
| Brief | Now | Where |
|---|---|---|
| s1 VIEW | VIEW and GRID open as lists. Under them: back, "2 / 4 · 10-1F", on. Cmd+Alt+1 to 4: FULL, 1/2, 1/4, 1/8. No documented key was replaced. Cmd+Alt+1 used to act as Cmd+1, which nothing said | PatternEditor, Panels |
| s2 FX columns | The dots were drawn 3.8 apart and the characters 7.4. One place now gives dots, characters, cursor and mouse | `PatternEditor::charX` |
| s3-s8 Break Lab | The approved prototype, working. Cmd+6, a key beside MODULATION and one in the bottom row | engine/BreakLab, ui/BreakPage |
| His message, 14:38 | ANTI-CLICK on each instrument: SONG, OFF, 1 MS, 2 MS, beside POLY. The song's own stays OFF by default | Player, ParamsPage |

Pictures: evidence/pw19_2027-01-01/.

## 2. Against the prototype
| Prototype | App |
|---|---|
| Source over preview on the left, four tabs on the right, always visible | The same, at every window size |
| RESET DEMO | **START AGAIN**: forgets the page's work for this instrument. UNDO brings it back |
| Hex note names, lower-case "ms" | As the rest of the app |
| Arrow keys turn a dial | No: no dial in the app has that. The arrows pick and nudge slices |
| One AMOUNT, BLOCK SIZE and REPEATS for every tool | Each tool shows its own amounts and choices, as the brief asks. WILD belongs to WRITE BEAT, MUTATE and RE-ROLL BAR, and says so |
| VOLUME "(proposed option)" | There, off to start with |
| STYLE | Also AS RECORDED, the way back to the break's own pattern |
| GROOVE | Also a list: this break's, four saved ones, nine ready ones |

## 3. Against his Polyend Break Lab (v1.24.0)
| Polyend | Paula |
|---|---|
| 48 slices; lock, move, cut by 4 to 64, sensitivity, zoom, crossfade | 64 slices; all of it |
| Gain, reverse, pitch, filter, bits, attack, decay, stretch, length, cycle, keep time, to all, reset | All. CYCLE is each slice's own. **LENGTH has no triplets or dotted values: the brief lists eight** |
| To Pattern (exact or 1/16), Keep Slices, Save New | All, and MAKE BLOCK, TO PHRASE, 4 VARIATIONS |
| Groove: timing, 0 to 100%, track or all; can't be saved | Also volume, saving, a graph. Paula can play notes early as well as late |
| Kick, snare, hat by ear; write beat; layer by kind | The same. Seven more styles. The layer is kept with the song |
| Pattern tools | All twelve of the brief's |
| Its 44 s and memory limits | Not brought over |

## 4. What protects his work
- Nothing on the page reaches the song until KEEP SLICES, SAVE NEW, CHOP HERE, MAKE BLOCK, TO PHRASE, 4 VARIATIONS, or a groove on ALL TRACKS. It asks first when a track is in use, when the song already plays the instrument, when notes have timing of their own, and when notes can't play what was set.
- CHOP HERE and MAKE BLOCK can be two undo steps: the notes, then the instrument's slices.
- **Files:** Break Lab's work is an optional part: RC1 opens the song and leaves it out. **A song with an instrument's own ANTI-CLICK needs this version**; saving says so. Others stay as they were.
- 300 old songs play the same as in RC1's engine.

## 5. Tests (Linux)
| | Result |
|---|---|
| Whole interface test, 114 sections | **1898 of 1898**. Checks Linux can't run say NOT RUN and aren't counted |
| Engine suites, GCC | **30 of 30**, engine.pw19 (Break Lab) among them |
| Engine suites, Clang with fused multiply-add, as on the Mac | **30 of 30** |
| 300 random old songs against RC1's engine | The same, 300 of 300 |
| Damaged Break Lab data in a song file | 400 of 400 songs still open |
| Another colour scheme | pw9Scheme passes with the new page |

New: engine.pw19; ui2_test pw19Lab (its tabs at four window sizes, every style and tool, mouse, keys, undo, every way into the song), pw19Views, pw19Cells, pw19Clicks. Changed: pw15Pages, where BREAK LAB now stands between TABLE and PHRASES as in the approved picture, and the page's name in two others. **Not run: anything on a Mac.**

## 6. Limits
- PREVIEW has the instrument's own sound, without its effects, the track's or the sends.
- A bar has 16 lines. Hits closer together than that can't all have one. The page counts them; none is dropped silently.
- VIEW FULL with 64 lines fits a 1440 x 940 window; smaller windows scroll.
- On a UK or European Windows keyboard Ctrl+Alt+4 can type a symbol. Windows is deferred; the Mac isn't affected.
- Nobody has listened yet. Drum names were 16 of 16 right on a made-up break; his own breaks are the real test.

## 7. Also
- **His largest song (RC1, B3, PR-AUD-001), his pictures of 1 Jan, 16:31 and 17:38:** 1,253,762 blocks of 512 at 44.1 kHz, about 4 hours of audio. Load 24% on average, 118% at most; **2 blocks missed their deadline**, 2 more came close; no changes waited, no gaps from delay changes. **The driver counted 63 dropouts, not explained.** An input is open (input latency 2772 samples, output 1192). One possibility, not shown: input and output are two devices, which JUCE joins and restarts when they drift apart, counting each. The log in his diagnostics report has the devices and the times; asked for. **B3 stays open until this is explained**
- DIAGNOSTIC now says when there is more below, and rounds LOAD
- Waiting: his new suggestions for the roadmap.

## 8. Next
ChatGPT's review. Then one Mac studio build, with Jamie's word.
