# PW.12 - studio walkthrough (Twisted Tracker 1.01.0-beta.3.1-pw.12)

Only what is new or was wrong. Everything you passed in PW.11 stays passed. Work on **copies**: a song with a one-bar Drum Lab pattern, a long roll or a lane's role won't open in PW.11. Keep PW.11 beside it. Write PASS or FAIL and a few words.

| | Do | Expect |
|---|---|---|
| 1 | **(failed before)** A song with several positions that play block 000. Click the SEQUENCE list, press Up and Down; then again while it plays | Each press picks the next position; the pattern follows; nothing is reordered. While the song plays FOLLOW goes off, so your pick stays |
| 2 | **(failed before)** Menu > Animated Logo. Watch the logo for ten seconds | A clear band of colour runs along both strands. If it stands still, the menu line says why |
| 3 | Click the INSTRUMENTS list. Play the keyboard's note keys on a sample, a built-in synth and an AU or VST | You hear it, it stops when you let go, and nothing is written, even with EDIT on |
| 4 | There: Cmd+C, pick an empty instrument, Cmd+V. Then Cmd+X, and UNDO | The whole instrument with its effects and modulation; it asks before replacing a synth |
| 5 | Hold the mouse over controls near the blue line round a panel | The tooltip is whole; the line doesn't cross it |
| 6 | Song stopped: hold a key on a synth that has an LFO on a knob | The knob's ring moves with the sound |
| 7 | Menu > File Locations. Choose a DEFAULT FOLDER, then another place for DRUM LAB KITS. Save a kit, export a WAV | Each starts in the right folder. Files already there stay as they are, presets too |
| 8 | LOAD > SAMPLES: your four favourites are in the list. Add more, rename, drag, remove one | The list keeps them; removing one leaves the folder alone |
| 9 | Drum Lab: double-click a lane's name, load a sample. Again on a lane in use | It goes into that lane; steps and settings stay; UNDO works |
| 10 | LENGTH 1 BAR on a two-bar pattern | It asks if steps would be lost; UNDO brings them back; it loops in time |
| 11 | A one-bar beat: press 4 BARS. Then BAR 3, CLEAR BAR. UNDO | Four times your bar; bar 3 alone is emptied, and comes back |
| 12 | Change something in BAR 2, COPY BAR, go to BAR 4, PASTE BAR. Then the same into another pattern | Only that bar changes, on all lanes. It asks first when the bar has steps. COPY PATTERN still holds the whole pattern |
| 13 | MORE > EXTEND WITH EMPTY BARS | The new bars are empty |
| 14 | Play while you do some of this; then export or bounce | You hear and get what the page shows |
| 15 | A step with ROLL 4. Press ROLL INSIDE ITS STEP and pick OVER 2, then OVER 4 STEPS | Inside: a fast buzz. Over 2 or 4: four clear hits, the last one ringing out |
| 16 | EXPORT: press EACH LANE ITS OWN TRACK and pick KICK + SNARE. Say which lane is which with the role key | Kick and snare on the cursor's track, percussion on the next ones; it sounds as the Drum Lab. Two at once: it says so and writes nothing |
| 17 | EFFECTS on a lane, PLUG-IN (VST3 / AU)... Scroll to the end; type part of a name | You can reach every plug-in. Scrolling over a knob moves the page, not the knob |

Anything wrong: Help > Save Diagnostics Report, and say which step.
