# PW.20: live drum layers
1 and 2 January 2027 · `pw/pw20`, from the delivered PW.19 · Brief: docs/tasks/PW19_DELIVERY_AND_PW20_CONTINUATION_2027-01-01.md, s5 to s14 · Plan: PW20_LIVE_LAYERS_PLAN.md · **Delivered as an owner studio build, 2 Jan 2027 (s8); not a validated release.** Reviewed in direction by ChatGPT, 2 Jan 2027 (docs/tasks/PW20_REVIEW_AND_CONTINUATION_2027-01-02.md); its findings: s7.

## 1. What is there
Four slots under a break: KICK 1, KICK 2, SNARE 1, SNARE 2. They belong to the instrument. The hit itself starts them.

| | |
|---|---|
| **Live** | Notes, copies, moves, `Sxx`, `E9x`, `Rxy`, `EDx`, `Mxx`, groove, tempo and keys: each layer starts on the sample its hit starts on. CHOP HERE, MAKE BLOCK, TO PHRASE and 4 VARIATIONS write notes of this instrument. Nothing is rendered |
| **One channel** | Break + layers, then the instrument's VOL, effects and OUT, then its one track. No extra notes or tracks |
| **Which hits** | The letter on the slice, changed by hand too. It follows moved, added and cut slices, other samples and FIT TO TEMPO |
| **Each slot** | Load, replace, clear, M, S, waveform, START, END, VOLUME, PAN, COARSE, FINE, ADSR, LP / HP / BP with CUTOFF and RES, ONE SHOT / GATED, FOLLOW HIT / FIXED, POLARITY, ALIGN -10 to +50 ms |
| **Audition** | SOURCE, LAYERED, SELECTED, SOLO HIT. DRY, or MIX (the default) |
| **Levels** | BREAK, MIX TRIM and PEAK. Nothing is turned down, compressed or limited by itself |
| **MATCHED BREAK** | As it was, beside it |

## 2. His five decisions
| | How |
|---|---|
| **D1 pitch and volume** | Pitch commands move the break only. Volume commands, tremolo and the TABLE's volume move the layers on FOLLOW HIT |
| **D2 processed slices** | CHOP HERE and the others offer a new instrument of the processed break, as before. Its layers stay live. SAVE NEW asks: live, or baked in |
| **D3 ONE SHOT, GATED** | ONE SHOT rings through hits and note-offs. Its own slot's next hit, another instrument on the track, a written fade or STOP lets it go over its RELEASE (STOP: 5 ms). GATED goes with its hit. RELEASE is never shorter than the instrument's ANTI-CLICK. No fade-in |
| **D4 MIX** | While the song plays, the preview takes the track's place, in step. Tempo and position commands on that track still count. STOP, the preview's own STOP, another page or another project brings the notes back. No note, mute or route is touched |
| **D5 ALIGN** | Earlier: the instrument waits that long, and the latency compensation there is lines up the rest. Only an instrument that uses it waits. **Its live keys come that much later: no way round that** |

## 3. Files
A new REQUIRED part, `BLYR`, written only by a song that has layers. PW.19 and RC1 refuse such a song instead of playing it without them. Saving says so and keeps the older file beside it. Each sample is stored once, in the song, so none can go missing; instrument files and archives carry them. Songs without layers are written as before, to the byte.

## 4. Against the prototype
The layout, colours and order are the prototype's. Different, and why:
- "New sliced instrument on export" says live layers instead (brief s10).
- DRY, MIX and PEAK are new: in the PATTERN PREVIEW header.
- COARSE, FINE and the rest use the app's own dials. The smallest writing is larger than the prototype's.
- MIX TRIM starts at 0 dB, not -3: no level changes unasked.

Pictures: evidence/pw20_2027-01-01/.

## 5. Tests (Linux)
| | |
|---|---|
| Whole interface | 115 of 115 sections. `pw20Layers` has 9 checks now; it and the `pw19` sections also at the Mac runners' small displays |
| Engine, GCC | 55 of 55 suites, the heritage reference renders with them. `engine.pw20`: 18 checks |
| Engine, Clang with FMA | 31 of 31 |
| 300 old songs, against RC1's engine | The same bits |
| MIX against the same notes really on the track | Within 0.1% of its peak: six set-ups with VOL, pan, EQ, UTILITY, mixer level and ALIGN. Through hosted effects: s7 |
| 16 tracks of breaks at once | 4.8% of one core here, 24% with four long layers each. Linux; the Mac hasn't been measured |

All of it was run on the corrected source, 2 January.

## 6. Limits
- Played backwards, a whole break starts only the layers of the hit it starts on.
- A hit played backwards has its layers forwards.
- The instrument's own envelope and filter act on the break. The layers have their own; the instrument's VOL, EQ, effects and OUT act on both.
- On 8CH GRIT machines the layers have the machine's stepping and bits, but not the grit of sharing a channel.
- BAKE works at the break's own sample rate: layers under a 22 kHz break lose what is above 11 kHz.
- 96 layer voices. Past that the quietest gives way. 16 tracks of breaks with four long layers each used 84 at most.
- While MIX previews, what still sounds of that instrument on another track goes through the previewed track, as it does when its notes move there.

## 7. The review's findings (2 January)
| | Was | Now |
|---|---|---|
| **A whole break** | Only the first hit's layers | The playing voice itself looks where it is, each sample. Every kick and snare starts its layers as it is reached: pitch, slides, FIT TO TEMPO, `9xx`, `Pxx`, loops, START / END, PLAY THRU. A slice has only its own, never twice. No hidden notes, no extra track |
| **B anti-click** | A layer replaced, cleared, switched off or taken over stopped at the level it was at | It goes in 2 ms (M: 5 ms). An end away from zero follows ANTI-CLICK; a clean end and the new hit are never faded. `ECx` cuts ONE SHOT and FIXED too, in 1 ms. Changing project already faded |
| **C MIX** | The pattern was rendered once and looped: tails were cut at the loop, and a modulator heard notes on their lines | A small player of its own plays it live, moved by the song's ticks: tails ring on, and groove, `Mxx`, rolls and tempo changes are the song's. Notes start modulators on their own sample. A change while it plays goes on with what sounds. Nothing else is routed elsewhere |

**MIX through hosted effects:** one on the instrument, one on the track, one on the master, 2,100 samples late together: the same as its notes really on that track, to 0.00001. These are the tests' own plug-ins, run inside the host. Real AU and VST3 effects: on Jamie's checklist.

**Baked and live** (the manual and HELP say so; the question no longer says "as it is heard"):

| | Live | Baked |
|---|---|---|
| Tails | Ring over whatever comes next | Lie in the slices after it. Slices moved elsewhere take them along. Cut at the break's end |
| ALIGN before the hit | The rest waits for it | Its beginning is in the slice before |
| Pitch, REVERSE, volume, note-off | The break's only, as D1 and D3 say | Everything together |
| Bandwidth | The app's own rate | The break's rate, 16 bits |
| Level | As set; PEAK shows over 0 dB | Turned down if it would clip, and says so |
| VOL, effects, OUT, track, master | Applied | Never baked; still applied |

In order, with no ALIGN before the hit, at the break's own pitch, the two are within 0.0002.

**FX dots (NEW-124):** a digit's ink isn't in the middle of its own width, and that differs between systems. The dots now go by the ink: 0.02 to 0.04 of a pixel off on Linux, 0.22 at worst (limit 0.45, unchanged). On the Mac 17 of 18 places now pass; one doesn't (s8).

## 8. Delivered: one Mac studio build
Authorised by Jamie, 2 Jan 2027, 00:12. One run, no retry, 29 minutes. **An owner studio build, not a validated release.**

| | |
|---|---|
| Run | [53233163186](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/53233163186), `integration/pw9-mac` `b0d00d9`, source `pw/pw20` `86f8236` |
| Version | 1.01.0-pw.20, Apple Silicon |
| Disk image | TwistedTracker-macOS.dmg, 43,354,183 bytes, SHA-256 `ec3d84ff540032730e2e9387b3d759e9b504c0396d96037c4c6dc39de1641116`. GitHub keeps it until 2 April 2027 |
| Passed on the Mac | Project files and installer checks; the eight engine suites asked for, `engine.pw20` with them; 11 of 12 interface sections, `pw20Layers` with them; signature; start-up, also out of the disk image |
| **Not passed** | `pw19Cells`, 1 of 18: at 1180 x 743 with FX2 and VIEW 1/2 a dot is 0.49 of a pixel beside its character, limit 0.45. PW.19 had two such places, this one not among them. Cause not known; NEW-124 stays open. Named in the disk image |
| Not run on a Mac | The whole interface test, the other engine suites (all passed on Linux); MIX through a real AU or VST3 effect: Jamie's check 8 |

**Workflow:** PW.19's studio recipe, with `pw20Layers`, `engine.pw20` and one more reason to stop (live layers in a song file); the change is in `b0d00d9`. Claude hasn't opened the disk image: the run did. Evidence: evidence/pw20_2027-01-01/mac_run_53233163186/.

PW.19 and RC1 stay as ways back. Jamie's checks are a page to tick: ten new ones and the ten still open from PW.19 (its SAVE NEW check is part of check 10 now). Next: PW21_PROPOSAL.md.
