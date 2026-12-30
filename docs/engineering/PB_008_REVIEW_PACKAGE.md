# PB-008 anti-click: the package for independent review
30 December 2026, `pw/pw14`. For ChatGPT's review, then Jamie's ears. **Offered per song, off everywhere until Jamie approves it by ear.** Section 6 is a second, small question: NEW-065.

**Reviewed by ChatGPT the same day: approved in principle, 1 ms provisionally.** Everything below was built after that, song change included, as a song's own setting (right-click SONG). What it was built into and how it was checked: PW14_REPORT.md s0 and s3. The figures here are the proposal's, at 2 ms unless they say 1. Jamie, the same day: 1 ms provisionally, 2 ms kept as a choice; NEW-065 approved for new songs. **Open: his listening approval, at studio acceptance.**

Tool: `prv_audio_review_study DIR` (Tests/AudioReviewStudy.cpp), through the real Player. Figures: evidence/pw14_2026-12-30/audio_review.txt. Listening files: `Anti-click listening.zip` (not in the repo; the tool makes them again). All sounds are made by the tool.
Earlier work: PB_008_VOICE_REPLACEMENT_EVIDENCE.md, and DSP-Lab's rounds 13-16.

## 1. The proposal
| When | The old sound | Status in the code |
|---|---|---|
| A new note takes its track | fades under it, 2 ms (or 1 ms: s3) | built, off |
| A note-off with the envelope off | 5 ms | built, off |
| STOP | 5 ms | built, off |
| A sample that runs out away from zero | its last 2 ms | built, off |
| The sample browser's own player: stop, change, pause | 5 ms | built, off (evidence/pw14_2026-12-30/browser_audition.txt) |
| Another song loaded | the STOP fade, then the change | **not built**: the app stops and changes in one step, which cuts the fade |

- **CLEAN only.** The Amiga and Akai machines never get it.
- **In a song:** one switch, ANTI-CLICK, off for every saved song, saved with it. Whether new songs start with it on is Jamie's choice.
- A note replaced before it was heard leaves no fade, and a fade ends early at a sharp hit inside the old sound (DSP-Lab's rules).

## 2. Before and after
*Corner* is the sharpest bend in the sound, in dB. A click is a corner far above the sound's own.

| Listening file | Old note's ending: its own corner / before / after | Loudest moment, before / after |
|---|---|---|
| 01 sub bass retriggered | -41 / **-18** / -44 | -8.9 / -8.9 |
| 02 kick and snare over a sub, one track | -24 / **-16** / -27 | -6.9 / **-4.0** |
| 03 chops that end away from zero | whole file **-14** / -17. What is left is the chop's own hard start, not touched | -9.3 / -9.3 |
| 04 notes ended with OFF | -42 / **-16** / -42 | -8.9 / -8.9 |
| 05 keys tried quickly | whole file **-19** / -32 | -12.0 / **-9.1** |
| 06 looped sub bassline | -42 / **-16** / -42 | -8.9 / -8.9 |
| 07 STOP while a sub sounds | whole file **-18** / -37 | -3.0 / -3.0 |
| 08 STOP, then another song 10 ms later | whole file **-24** / -41 | -8.9 / -8.9 |
| 09 break chopped and rolled | -17 / -16 / -16: no gain, a break hides its own cuts | -7.9 / -7.9 |
| 10 drums alone | the same bits | the same |

## 3. The price, and which length
The old sound still sounds for a moment under the new one, so the loudest moment can rise. Ending's corner / rise, dB:

| | cut (today) | 0.5 ms | 1 ms | 2 ms | 3 ms |
|---|---|---|---|---|---|
| 01 sub retriggered | -18 | -44 / 0 | -45 / 0 | -44 / 0 | -44 / 0 |
| 02 drums over a sub | -16 | -27 / +1.2 | -27 / +1.9 | -27 / +2.8 | -26 / +3.1 |

**Claude's view:** on this material 1 ms does what 2 ms does, with less added level. DSP-Lab's first choice is 2 ms, and its finer sweep (24 cut points, 41 Hz) found 1 ms leaves more of the edge of the lowest subs. Both are in the listening files for 01 and 02. Ears decide.

## 4. What must hold, checked in every run
| Point | Result |
|---|---|
| The new note's attack, timing, pitch and level | Untouched. After minus before is the old sound times its fade, within 0.008, only in the first 2 ms: kick, snare, hat, pad |
| Drums that nothing cuts | The same bits |
| Heritage: A500, A1200, A4000, S950, S1000 with the switch on | The same bits |
| Buffers of 32 to 1024 | The same sound |
| CPU, 16 tracks all replacing notes at every line | 6.9 to 7.5 % of a core here; every tick 7.0 to 8.8 %. Longest buffer of 64: 300 to 415 us of 1333 |
| Memory, real time | Nothing added, allocated or locked: 72 voices that are already in every Player |

## 5. Not proven
- No real recordings, no Ableton comparison, no listening yet.
- 192 kHz with every fade busy isn't accepted (checkpoint 7). Proposed: refuse the switch above 96 kHz.
- Mac: the study tools ran there in Test Builds 2 and 3; this version hasn't.

**Asked of ChatGPT:** the lengths; CLEAN only; the switch per song; 96 kHz as the limit. **Then of Jamie:** which sounds right, 1 or 2 ms, and whether new songs start with it on.
**Left to build after that:** the switch, its place in the song file, the fade before a song change, tests. About 4 hours.

## 6. NEW-065: 8CH GRIT through a closed track
With 8CH GRIT, tracks 1 + 5 (2 + 6 ...) share one Paula channel and its roughness. When track 1's group is muted, track 5 still carries track 1's share of the roughness: **-48 dB, heard on its own as a faint gritty copy.**

- **A correction is built, off** (`Player::setGritClosedStudy`): a track that can't be heard anywhere isn't on the shared channel. Then it is silent.
- A song in which every track is heard somewhere plays **the same bits**. With track 5 playing too, before and after differ by at most -44 dB.
- A track's own MUTE is exact already; this only makes groups and faders the same.
- Files: `NEW-065 the leak alone 30 times louder`, and before / after with track 5 playing.

**Claude's view:** worth having, on for new songs and by choice in old ones, since 8CH GRIT is heritage sound. **Asked of ChatGPT, then Jamie:** keep it as it is, or this.
