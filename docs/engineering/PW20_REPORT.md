# PW.20: live drum layers
1 and 2 January 2027 · `pw/pw20`, from the delivered PW.19 · Brief: docs/tasks/PW19_DELIVERY_AND_PW20_CONTINUATION_2027-01-01.md, s5 to s14 · Plan: PW20_LIVE_LAYERS_PLAN.md · **Linux only. No Mac build, none asked for. Not reviewed.**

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
| Whole interface | 1910 of 1910 checks, 115 of 115 sections. New: `pw20Layers`, 8 checks at four window sizes, also at the Mac runners' two small displays |
| Engine, GCC | 55 of 55 suites, the heritage reference renders with them. New: `engine.pw20`, 15 checks |
| Engine, Clang with FMA | 31 of 31 |
| 300 old songs, against RC1's engine | The same bits |
| MIX against the same notes really on the track | Within 0.1% of its peak: six set-ups with VOL, pan, EQ, UTILITY, mixer level and ALIGN. Not tried with a hosted plug-in |
| 16 tracks of breaks at once | 4.5% of one core here, 23% with four long layers each. Linux; the Mac hasn't been measured |

After the GCC and Clang runs two things changed: Break Lab's offline render refuses a single slice over 10 minutes, and its message. `engine.pw19`, `engine.pw20` and the whole interface were run again after that.

## 6. Limits
- A note that plays the whole break starts only the first hit's layers. The layers follow notes, not places inside a sample.
- A hit played backwards has its layers forwards.
- The instrument's own envelope and filter act on the break. The layers have their own; the instrument's VOL, EQ, effects and OUT act on both.
- On 8CH GRIT machines the layers have the machine's stepping and bits, but not the grit of sharing a channel.
- BAKE works at the break's own sample rate: layers under a 22 kHz break lose what is above 11 kHz.
- In MIX, a note-triggered modulator hears the preview's notes on their lines, without `Mxx`.
- 96 layer voices. Past that the quietest gives way. 16 tracks of breaks with four long layers each used 84 at most.

## 7. Next
ChatGPT's review. Then a Mac studio build, only with Jamie's word.
