# Item 27, D7: a track with its own grid. Timing and format review (28 Dec 2026, PW.9)

**WITHDRAWN by the owner on 28 Dec 2026 (docs/tasks/PW10_FINAL_DECISIONS_2026-12-28.md s1). Kept for history only.**

**For ChatGPT's review and the owner's decision. Nothing here is built.** The PW.9 brief asks for this review before any engine or format change. Selected-note
TRIPLETS (PW-WP1, option 1) are in the app and stay as they are.

## 1. What the owner would get
One track of a block gets its own grid: 3 lines in the time of 2 (triplets), 3 in 4, or 4 in 3. Its cells are drawn at their own height beside the other tracks, and
every one of them can be typed into. The song's lines, the other tracks and the block's length don't change.

## 2. How the player keeps time today (read in Source/engine/Player.cpp)
- One clock for all tracks. `doTick` counts `tick` 0 to SPD-1; tick 0 runs `processRow` for every track; the others run `tickEffects`.
- A tick is `sampleRate * 2.5 / BPM` samples, kept as a fraction, so long songs don't drift.
- One note a line may start inside it, to the sample: `microCell` / `microDelay` (Mxx, GROOVE). EDx starts on a tick.
- Song commands on any track act on everything: Fxx, Bxx, Dxx, E6x, EEx.

## 3. Two ways

| | A. A clock for each track | B. The song's clock, more notes inside a line (**recommended**) |
|---|---|---|
| How | Each track counts its own lines and ticks | At each song line the player finds which of the track's own lines start before the next one, and starts each at its exact sample through the path Mxx uses |
| Timing | Exact | Exact: a start is rounded to one sample (0.02 ms at 48 kHz) and never adds up, because each is worked out from the song line it belongs to |
| Effects that move each tick (slides, vibrato, E9x) | Run on the track's own ticks, 2/3 as long | Run on the song's ticks, as on every other track |
| What it touches | `doTick`, `advanceLine`, position, loops, LIVE, the arranger, VDC, bounce, MIDI clock | `processRow`, `scheduleEarlyNotes`, one small queue a track |
| Risk to existing songs | High: the clock itself changes | Low: a track with no grid never enters the new code |
| Work | 3 to 4 days with tests | 14 to 18 hours with tests |

For 3 in 2 at 174 BPM, SPD 6, the starts are 57.5 ms apart. Mxx on the nearest line can miss that by up to 0.34 ms; B misses by at most one sample.

## 4. Rules B needs (proposed)
1. The grid belongs to a track of a block, so a block can be copied, cloned and reordered with it.
2. Ratios offered: 3 in 2, 3 in 4, 4 in 3. A block whose length isn't a whole number of groups ends on its own last line; the last group is cut there and the page says so.
3. Song commands (F, B, D, E6, EE) typed in such a track act only on lines that fall on a song line. Elsewhere the cell is refused and says why.
4. GROOVE doesn't move notes of such a track. Mxx and EDx work inside its own line.
5. Lanes (automation), modulation, the arranger, bounce and FOLLOW use song lines, so nothing in them changes.
6. LAYER, chance and conditions work on the track's own cells.
7. COPY / PASTE between grids pastes cell for cell, and says that the timing differs. TRIPLETS and QUANTISE are not offered there.
8. SAVE MOD can't hold it: notes off the song's lines are left out and counted.

## 5. The song file
- A REQUIRED v43 chunk (proposed name `LGRD`): block, track, ratio, then the track's own cells. The block's ordinary cells for that track are written empty.
- Only a song that uses it has the chunk. PW.9 and earlier refuse such a song rather than play it wrong. Every other song is written byte for byte as now.
- The first save over an older file keeps that file beside it, as fades and groups do.

## 6. Proof before it could ship
- 300 random songs without a grid, bit for bit against the engine before (tools/legacy_compare, written for PW.9), and the 152 heritage renders.
- Start times against the arithmetic at 44.1, 48 and 96 kHz; blocks of 1 to 2048 samples the same; a tempo change inside a block; the loop, a jump, LIVE, STOP; bounce equals playback.
- File: round trip, a damaged chunk refused, MOD export's count.

## 7. Decisions asked for
1. **ChatGPT:** B, not A? And the chunk in section 5?
2. **Jamie:** is a track's own triplet grid still wanted now that TRIPLETS on a highlight exists? If yes: are 3 in 2, 3 in 4 and 4 in 3 the right ones?
