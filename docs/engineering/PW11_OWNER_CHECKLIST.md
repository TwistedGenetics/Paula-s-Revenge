# PW.11 - studio walkthrough (Twisted Tracker 1.01.0-beta.3.1-pw.11)

Only what is new. Work on **copies** of your songs: a song with a Drum Lab, or with its note timing corrected, won't open in PW.10 or earlier. Keep PW.10 beside it. Write PASS or FAIL and a few words after each.

## Drum Lab
| | Do | Expect |
|---|---|---|
| 1 | LOAD > BUILT-IN SYNTH > DRUM LAB on an empty instrument | The Drum Lab page opens: lanes, steps, 8 patterns |
| 2 | Pick a lane, BROWSE SAMPLES. Drop files from the Finder on three more. Use FROM AN INSTRUMENT on another | Each lane has its sound; HEAR plays it; the instrument you copied is unchanged |
| 3 | Click steps on and off, drag for velocity. Right-click a step: PITCH, ROLL, DELAY, a command | You hear each change on that drum alone |
| 4 | Drag pattern 1's number onto a track. Play the song | The whole kit plays on that one track, in time |
| 5 | While it plays, pick pattern 2. Try the three CHANGE settings | It changes at once, at the next bar, or at the pattern's end |
| 6 | Mute and solo lanes while it plays | Straight away, no clicks |
| 7 | On a lane: SOUND, LOOP AND EQ, EFFECTS. Turn knobs while it plays | Smooth, only that drum changes |
| 8 | EFFECTS: put one of your own VST3 or AU effects on a lane. LEARN a dial, move a control in its window | The dial becomes that control |
| 9 | Right-click that dial, or a lane's CUTOFF, and map an LFO. Draw automation for another knob | The knob's ring moves and you hear it. Turned off, it goes back |
| 10 | Set a lane's VOLUME to 0 and raise it with an LFO or automation | It fades in from silence, no click |
| 11 | EXPORT, TO TRACKER, EACH LANE ITS OWN TRACK | Ordinary notes and instruments that sound like the Drum Lab. Tracks you'd already named or set up are left alone |
| 12 | The same with ALL ON TRACK n | Written only if it would sound the same. If not, it says why, and offers nothing "nearly right" |
| 13 | AS AUDIO: a loop into an instrument, then stems | The loop fits the tempo exactly; the stems line up |
| 14 | Save, close, open again. Then save the KIT and load it in another song | Everything is as you left it, your plug-in's settings too |
| 15 | UNDO and REDO through some of the above | Each step goes back and comes forward |

## Late and delayed notes
| | Do | Expect |
|---|---|---|
| 16 | In a **new** song: a note with ED3 and C10 | Late **and** quiet (it used to be loud). Try it on a synth plug-in too |
| 17 | In a **new** song: M40 on a line, MC0 on the next | Both notes play (the first used to vanish) |
| 18 | Open a copy of an **old** song | It sounds as it always did. If it has such notes, right-click SONG shows NOTES: LEGACY TIMING; correct it, listen, UNDO |

## Smaller things
| | Do | Expect |
|---|---|---|
| 19 | Switch the animated logo on under Display & Appearance | Colours pass through it; between passes it looks like the normal logo |
| 20 | While a song plays: load CHOPPAGE, switch STRETCH off, get a sample from the S950 | No dropouts |

Crashes, clicks or anything that sounds wrong: Help > Save Diagnostics Report, and say which step.
