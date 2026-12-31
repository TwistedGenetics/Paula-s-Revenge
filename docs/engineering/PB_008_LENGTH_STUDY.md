# PB-008: how short can the fade under a replaced note be?
Owner's brief of 31 Dec 2026, 11:46 ([PW16_ANTICLICK_INVESTIGATION](../tasks/PW16_ANTICLICK_INVESTIGATION_2026-12-31.md)). **Study only: nothing in the app has changed, and the default isn't decided.** Branch `pw/pb008-lengths`.
For ChatGPT's review, then Jamie's ears. Every figure: [results.txt](evidence/pw16_anticlick_2026-12-31/results.txt).

## The answer
1. **On drums, 1 ms with a raised cosine is the shortest that works.** No click is left standing out in any drum case; at 0.5 ms some are (a kick over a sub, 12 % of cuts). 2 ms cleans nothing more there, and costs punch.
2. **A bass that starts softly over a deep bass isn't solved by 1 ms, nor by 2.** The sharp click goes, but a soft thump between 300 Hz and 2 kHz stays: -20 dBFS at 1 ms, -27 at 2 ms, -55 in the bass itself. This fits "it goes with 2 ms, but
   this isn't good for drums". The tool for it is already in the app and accepted: a short amp release on that bass, with NOTE RELEASE on (-45 dBFS above 2 kHz, as clean as the note alone).
3. **Found: repeats inside a line are never faded, whatever the setting** (E9x, and the R roll). They click at -23 dBFS with ANTI-CLICK on at any length; -47 once the same 1 ms fade covers them. A likely part of "still some clicking on some samples" (NEW-117).

**Recommended for review:** keep 1 ms raised cosine as the working time, let it cover E9x and R as well, and use NOTE RELEASE for deep basses. No adaptive system. On in new songs or not: Jamie, after listening.

## 1 ms against the others (44.1 kHz, buffer 256, CLEAN)
| | OFF | 0.2 ms | 0.5 ms | **1 ms** | 2 ms |
|---|---|---|---|---|---|
| Sharp click of a cut sub, above 2 kHz, worst, dBFS (its own sound: -48) | -16 | -22 | -34 | **-47** | -49 |
| Soft thump of it, 300 Hz to 2 kHz (its own: -55) | -16 | -17 | -19 | **-20** | -27 |
| Bass, pad or kick ending that can stand out by itself, % of cuts | 81-100 | 56-100 | 0-75 | **0** | 0 |
| Kick over a ringing sub: left standing out, % | 100 | - | 12 | **0** | 0 |
| Loudest moment, new kick, worst dB (middle 0.0) | - | 0.0 | 0.0 | **+1.2** | +4.3 |
| Drums whose loudest moment rises by over 1 dB, % of cuts | - | 2 | 8 | **14** | 29 |
| A new snare's first 3 ms, level, smallest / largest dB | - | 0.0 / +0.5 | 0.0 / +1.1 | **-0.2 / +2.3** | -1.9 / +4.5 |
| The old sound still there, ms | 0.7 | 0.5 | 0.7 | **1.0** | 2.0 |

- **Straight or cosine:** at 0.2 and 0.5 ms a straight line is 1-2 dB better. At 1 ms the cosine is 6-8 dB better on subs, and only the cosine gets every one of them clean.
- **The new note is untouched.** What the fade adds is the same whichever of nine new notes is under it, to 0.0000001 of full scale. A louder peak comes from the two sounds adding, not from a change to the attack.
- **A sample that starts away from zero** (trimmed tight) can peak up to 4-6 dB higher at any length, 0.2 ms included: without a fade the cut happened to hide its first step. It also clicks by itself, -17 dBFS with nothing before it.

## By situation
| How the note is interrupted | OFF | 1 ms | |
|---|---|---|---|
| Next note on the track, no amp envelope | -17 | -48 | Solved |
| The same with an amp envelope, NOTE RELEASE off (saved songs) | -15 | -48 | Solved |
| NOTE RELEASE on, POLY or MONO | -45 / -47 | the same | Already clean without ANTI-CLICK |
| A fifth key takes a voice; the same key again | -19 / -21 | -44 / -51 | Solved |
| OFF without an envelope | -24 | -48 | Solved |
| **E9x, R roll inside a line** | -16 | **-23** (-47 with the study's switch) | **The gap: NEW-117** |
| **ECx: a cut inside the line** | -17 | **-17** | Not covered. It is a command that asks for a cut: a question for the review |
| 9xx into the middle of a wave | -28 | -16 | The new start's own step, which the cut partly hid |
| A loop whose ends don't meet | -26 | -26 | The sample's own; to be put right in the sample |
| Drum Lab rolls | -16 | -47 | Solved: its hits are notes |

**Would a fade only when needed be better?** No. A cut within 0.03 of zero still clicks (up to -37 dBFS), and in stereo one side can be at zero while the other isn't (-13). Where the old sound really is silent, the fade adds nothing anyway.

## The same everywhere
- Buffers of 64, 128 and 1024 give the same samples as 256. 48 and 96 kHz: within 1 dB. Keys, sequencer and Drum Lab use the same fade; live and export use the same player (`engine.pw14` compares them).
- **CPU,** 16 tracks cut on every line at speed 1: 5.9 % of one core here without, 6.6 % at 1 ms, 7.1 % at 2 ms. The longest buffer 0.5 ms of the 5.8 there are.
- The study's switch is off in the app. With it off, 300 old songs play the same bits.

## Listening
Nine seconds each, the same notes, sounds and level, in five versions (OFF, 0.2, 0.5, 1, 2 ms, raised cosine): 1 percussion, 2 bass retriggered, 3 drums and bass on one track.
Worth asking: does the kick lose weight between 1 and 2 ms? Is the thump in 2 still a bother at 1 ms?

## Limits
- Sounds made for this, no library samples. Jamie's own that still click weren't here; **one of them, with its song, would settle point 2.**
- "Stands out" is a rule (6 dB over the old sound's own, and over the new note), not hearing. Claude has measured, not listened.
- Linux only. The heritage machines are left out on purpose: their steps are their character, and the setting never touches them.
- The setting's other fades (OFF 5 ms, STOP 5 ms, a sample running out 2 ms) weren't varied.

`prv_anticlick_lengths <folder>` writes everything, `python3 tools/dsplab/anticlick.py <folder>` measures it.
