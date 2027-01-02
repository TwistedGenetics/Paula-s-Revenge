# PW.19: Break Lab, VIEW, the FX columns, anti-click per instrument
1 January 2027 · `pw/pw19` from `pw/pw18` (`d375ef8`) · Brief: docs/tasks/PW19_BREAK_LAB_AND_TRACKER_2027-01-01.md. Linux only. **No Mac build, none asked for.** RC1 (run 53132941175, `57fa279`) is untouched and is the way back.
Reviewed by ChatGPT, 1 Jan 2027 (docs/tasks/PW19_REVIEW_AND_PW20_ROADMAP_2027-01-01.md): kept, with two findings and LENGTH to complete. **Done: s8.**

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
| Gain, reverse, pitch, filter, bits, attack, decay, stretch, length, cycle, keep time, to all, reset | All. CYCLE is each slice's own. LENGTH has triplets and dotted values (s8) |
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
| Whole interface test, 114 sections | **1901 of 1901**. Checks Linux can't run say NOT RUN and aren't counted |
| Engine suites, GCC | **30 of 30**, engine.pw19 (Break Lab) among them |
| Engine suites, Clang with fused multiply-add, as on the Mac | **30 of 30** |
| 300 random old songs against RC1's engine | The same, 300 of 300 |
| The stretch, old against new | The same samples, 260 of 260 random cases |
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
- **His largest song (RC1, B3, PR-AUD-001): done, over 4 hours, not asked for again.** s9
- DIAGNOSTIC now says when there is more below, and rounds LOAD
- Waiting: his new suggestions for the roadmap.

## 8. ChatGPT's review: corrected
| | Was | Now |
|---|---|---|
| **A. KEEP SLICES** | Didn't ask when the instrument wasn't in slice-key mode, though its notes would then play slices | Asks whenever notes of the song would change, also those that take the instrument from a note above, or that LAYER plays. It can make a new instrument instead. CANCEL and UNDO leave everything as it was, to the byte |
| **B. Big renders** | 30 s at 2000% stopped the window for 3.1 s, 2 minutes for 12.9 s. 10 minutes would have asked for over 3 hours of sound in memory | With KEEP TIME, 0.1 s and 0.4 s: only what is kept is made. A result can be 10 minutes, or as long as the sample; more is refused, and said. What takes over about 50 ms runs on its own thread from copies, with STOP and ESC. The song plays on. Nothing changes until it is finished; if the break was changed meanwhile, it isn't saved |
| **LENGTH** | Eight | Eighteen: 1/32 to 1/2, each straight, T and D; SOURCE, 1 BAR, 2 BARS. The old eight keep their numbers. One that the stretch (25% to 2000%) can't reach is marked in the list and can't be chosen. If the tempo puts one out of reach later, the page says so and what is heard instead |

The stretch itself is the same: old and new give the same samples in 260 of 260 random cases, backwards, stereo and pitched included.
Also found: UNDO of SAVE NEW left him on the empty slot. It goes back to the break.

## 9. The long session: what is known and what isn't
His report was read by ChatGPT; **Claude has not seen the file**, only his two pictures. Figures: PR-AUD-001.

**Established, from the source:**
- The app's own code opens the device again in two cases only: the Mac's own output changed (FOLLOW SYSTEM OUTPUT), or AUDIO SETTINGS. It doesn't on a timer. At the start it may set the channels once. JUCE also does when the device in use goes away.
- When macOS reports that a device has changed, JUCE stops the audio, waits 0.1 s and starts it again. That is a real gap, and it isn't the engine being late.
- When input and output are two devices, JUCE joins them, and counts one dropout for each side whose clock jumps. One restart can therefore count twice. 38 events and 60 dropouts fit that, but don't prove it.
- RC1 wrote "AUDIO DEVICE CHANGED" for every notice, also when a MIDI device came or went and nothing stopped.

**Not known:** which of the 38 were real restarts, what macOS was reporting, and whether his input and output are two devices.

**Changed (NEW-123):** the log now says whether the audio started again or it was a notice only, and names the input when it is another device. Dropouts within 2 s of a change are shown apart **and stay in the total**. Those right after a restart, which RC1 missed, are counted. JUCE and the engine are as they were. Ordinary use of the next build will answer the rest.

## 10. Second review: what finishes later goes where it was asked for
ChatGPT was right (brief: docs/tasks/PW19_DELIVERY_AND_PW20_CONTINUATION_2027-01-01.md, s2). A render on its own thread looked up the instrument, block, track and position only when it finished.

**Now** each operation keeps what it was asked for: the project, the instrument and its break, the block, track, place in the sequence and the preview's pattern. When it finishes, all of that is checked before the first change.

| Meanwhile | What happens |
|---|---|
| Another instrument, block or track picked | CHOP HERE, MAKE BLOCK, TO PHRASE, 4 VARIATIONS and SAVE NEW finish where they were asked for. The cursor and the page stay where he is |
| The same while a preview is being made | It isn't heard |
| Another project opened | Dropped. Nothing is written |
| The break, its sample, the track, the sequence or the number of blocks changed | Nothing is written, not even the new instrument. The page says why |
| A question or menu still open | Checked the same way when it is answered |

MAKE BLOCK, TO PHRASE and 4 VARIATIONS also held a reference to a variable that was gone by then. It is now shared and lives as long as it is needed.

**Check:** one more in `pw19Lab` (13): 2 previews, 4 exports with the cursor moved, 5 changes underneath, compared with the whole song file. The code before the correction fails it in all but two of those places; the corrected code passes. Only the page's own two files changed: the engine, the sound and the file format are as they were in s5, so those suites weren't run again. Whole interface test: **1902 of 1902, 114 of 114 sections**; the four PW.19 sections also at the Mac runners' three display sizes; Clang clean.

## 11. Delivered: one Mac studio build
Authorised by Jamie, 1 Jan 2027, 19:55. One run, no retry, 27 minutes. **An owner studio build, not a validated release.**

| | |
|---|---|
| Run | [53194174420](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/53194174420), `integration/pw9-mac` `1d0c89b`, source `pw/pw19` `f2be825` |
| Version | 1.01.0-pw.19, Apple Silicon |
| Disk image | TwistedTracker-macOS.dmg, 42,935,275 bytes, SHA-256 `72d8dcce3c65b1df26299de180134118f75a148baa0a8bfad47137e39e5f1045`. GitHub keeps it until 1 April 2027 |
| Passed on the Mac | Project files and installer checks; the seven engine suites asked for, Break Lab's with them; 10 of 11 interface sections; signature; start-up, also out of the disk image; the MP3 encoder out of it |
| **Not passed** | `pw19Cells`, 2 of 18: a dot 0.45 and 0.46 of a pixel beside its character, limit 0.45 (NEW-124). Named in the disk image |
| Not run on a Mac | The whole interface test, and the other engine suites (all passed on Linux) |

**Two small faults in it, found afterwards (NEW-125):** a preview that can't be made says nothing (my mistake in s10's correction), and one slice played by itself isn't held to 10 minutes: stretched past that, it goes on being made until STOP or ESC. Nothing is written to the song. Both are put right on `pw/pw20`. *(An earlier version of this line described the second one wrongly.)*

**Workflow:** PW.15's studio recipe with PW.19's sections, its engine suite and its name; the change is in `1d0c89b`. Claude hasn't opened the disk image: the run did. Evidence: evidence/pw19_2027-01-01/mac_run_53194174420/.

RC1 (53132941175) stays the fallback. Jamie's checks: PW19_OWNER_CHECKLIST.md, as a page to tick. PW.20 goes on by itself on `pw/pw20`: PW20_LIVE_LAYERS_PLAN.md.
