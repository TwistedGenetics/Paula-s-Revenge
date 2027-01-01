# Clicks: starts, repeats and endings - final report (PW.18)
31 December 2026. Brief: docs/tasks/PW18_FINAL_ANTICLICK_AND_RC1_2026-12-31.md. Follows [PB_008_LENGTH_STUDY.md](PB_008_LENGTH_STUDY.md) (notes that replace each other). **Outcome (review sent by Jamie, 31 Dec 2026, 23:02):** NEW-117 went into RC1; ANTI-CLICK stays OFF by default with 1 and 2 ms to choose; no start fades or new controls; general study ends here. The text below is as it was reviewed.
Every figure: [results.txt](evidence/pw18_anticlick_2026-12-31/results.txt). **These are measurements. Nobody has approved anything by ear yet.**

## The answer
| | Recommended | Why |
|---|---|---|
| **A. A sample's start** | **No new control, never automatic** | 0.1 and 0.2 ms hardly help. 0.5 ms does, but takes 7 dB of attack off a tight kick. A short ATK in VOL ENVELOPE does the same job and is already in the app |
| **B. A note cut by the next** | OFF, 1 or 2 ms, raised cosine, as now. **1 ms the working choice** | Cleans drums; 2 ms costs punch. Deep, soft bass: NOTE RELEASE |
| **B2. E9x and R (NEW-117)** | **Take the correction in** | -23 to -48 dBFS; the repeat itself is untouched |
| **C. A sample that runs out** | **Keep 2 ms raised cosine, only where the end isn't clean** (what ANTI-CLICK does now) | 1 ms is as good against the sharp click; 2 ms also halves the thump. Clean endings aren't touched at all |
| **New controls per instrument** | **None for 1.0** | Section 4 |

For Jamie: is ANTI-CLICK on or off in new songs, and at 1 or 2 ms?

## 1. Starts (nothing playing before)
Click above 2 kHz, the worst of 16 cutting places, dBFS, raised cosine. In brackets: what the first 3 ms lose above 2 kHz, dB, the middle one.
| | Its own level there | OFF | 0.1 ms | 0.2 ms | 0.5 ms |
|---|---|---|---|---|---|
| Bass, cut anywhere | -48 | -16 | -19 | -22 | **-35** |
| The same in stereo, one side later | -45 | -13 | -16 | -20 | -32 |
| Bass from further in (9xx) | -48 | -16 | -19 | -23 | -35 |
| Pad, cut anywhere | -39 | -17 | -20 | -23 | -33 |
| Break slice cut inside a ringing drum | -14 | -19 | -22 | -25 | -31 |
| **Kick, trimmed tight** | - | -15 | -17 (-1.1) | -18 (-2.5) | -20 **(-6.8)** |
| Snare, trimmed tight | - | -11 | -11 (-0.1) | -11 (-0.3) | -11 (-0.6) |
| Hi-hat, trimmed tight | - | -9 | -9 (-0.1) | -9 (-0.2) | -9 (-0.4) |
| Break slice, cut on the hit | - | -16 | -16 (-0.1) | -16 (-0.2) | -16 (-0.4) |

- **On a kick the "click" is part of its attack.** Snares, hats and breaks lose little, and gain nothing.
- **Shapes** differ by 1 to 5 dB. At 0.5 ms a straight line is best on bass (-38); fast rise keeps up to 0.8 dB more of the first millisecond. No shape changes the answer.
- **A zero crossing isn't enough by itself:** in stereo the other side is elsewhere. Where the crossing is real, -45, close to the bass's own.
- **What the app has:** VOL ENVELOPE on, ATK 1 ms: -35. ATK 2 ms: -42, better than any start fade here. FADE IN in the sample editor does it for good.
- **A side effect to know:** when the next sample carries on exactly where the last stopped, any fade is heard more than the cut: bass -45 OFF, -16 with 1 ms under it, -23 with a 0.2 ms start as well. Such joints are rare in a sequence (Sxx slices end by themselves, and aren't affected). One more reason against fades nobody asked for.

## 2. Endings
| | Own | OFF | 0.2 | 0.5 | 1 | **2 ms** |
|---|---|---|---|---|---|---|
| Bass cut short: sharp click, dBFS | -48 | -16 | -22 | -35 | -48 | **-48** |
| ... its thump, 300 Hz to 2 kHz | -24 | -16 | -17 | -19 | -20 | **-27** |
| Kick cut short: sharp click | -46 | -22 | -28 | -41 | -49 | **-51** |
| Pad cut short | -40 | -20 | -27 | -38 | -40 | **-41** |
| Taken off the last 10 ms, dB | | | 0.0 | -0.1 | -0.3 | **-0.5** |

- **Samples that end at silence: the same bits.** The rule looks at the last value and leaves them alone.
- Straight lines are 2 to 3 dB better up to 0.5 ms, and 2 to 6 dB worse on the sharp click at 1 and 2 ms.
- **Loops,** forward and ping-pong: the same bits at every length.
- **Slices (Sxx) with nothing after them** aren't faded at their end today, even with ANTI-CLICK on. In a break it can't be told apart (-31 either way); a bass slice clicks at -16. Left as it is: fading every slice's end could dent slices played in order. For the review.
- Sounds interrupted while playing are B, not C.

## 3. NEW-117: E9x and R
Branch `pw/new-117`, `3fa5a54`: one function, called in two places (`Player::repeatTail`). **For independent review; not in the release candidate.**
| Click round the repeats, dBFS, middle | OFF | PW.15, 1 ms | Corrected, 1 ms | 2 ms |
|---|---|---|---|---|
| Bass, E93 | -23 | -23 | **-48** | -48 |
| Bass, R roll | -19 | -19 | **-48** | -48 |
| Driven bass, E93 | -17 | -17 | **-49** | -49 |
| Driven bass through a low-pass | -37 | -37 | **-40** | -46 |
| Kick, E93 | -27 | -27 | **-35** | -34 |
| Snare, E92 | -11 | -11 | -11 | -11 |

| Asked | Shown (`engine.pw14`, a new check) |
|---|---|
| Only the outgoing sound fades; the new attack is kept | With minus without: nothing at all outside the fade's own moment |
| Timing, roll levels | The same; R getting quieter included |
| E3x / EFx fades | End where they did; nothing comes back |
| The chosen length | 1 and 2 ms each measured |
| No second tail | E9x and R on one tick leave one |
| OFF, and the five heritage machines | The same bits; 300 old songs the same bits |
| Bounded | 16 tracks repeating on every tick: no fade cut dead, nothing allocated |

**What changes in songs that exist:** only CLEAN songs with ANTI-CLICK already switched on *and* E9x or R in them. Their rolls lose the click; a kick roll at 2 ms can peak about 1.4 dB higher (0.3 at 1 ms). Through a filter the repeat starts with the filter empty, as a new note does.
ECx stays a hard cut. **Also seen, not changed:** RET in a TABLE starts a sample again the same way and isn't faded either.

## 4. Are three controls per instrument worth it?
| Proposed | Verdict |
|---|---|
| START SMOOTHING | **No.** ATK does it, better, and only where it's wanted |
| END SMOOTHING | **No.** AUTO is what ANTI-CLICK does; no other length is better |
| RETRIGGER SMOOTHING | **Possible, after 1.0.** The one real gain: 1 ms on drums with 2 ms on a bass (thump -27 instead of -20). NOTE RELEASE already does better on that bass |

If Jamie wants it: one row, ANTI-CLICK: SONG / OFF / 1 / 2 MS, in the empty half of PARAMS' PITCH AND TIME card ([mock-up](evidence/pw18_anticlick_2026-12-31/mock-up.png), with all three beside it). Songs using it would need a new file level; others would be saved as now. About 3 to 4 hours with tests.

## 5. Cost and limits
- 16 tracks, a new note on each at every line: 6.9 % of a core here without, 8.2 % at 1 ms, 8.8 % at 2 ms. A start fade adds almost nothing.
- Sounds made for this study, CLEAN, 44.1 kHz, Linux. **None of Jamie's own samples.** One that still clicks, with its song, would tell more than any of these.
- An adaptive system isn't needed.

`prv_anticlick_edges <folder>` and `tools/dsplab/anticlick_edges.py <folder>` make every figure again (branch `pw/pw18-anticlick`; its start fade is a study switch, off).
