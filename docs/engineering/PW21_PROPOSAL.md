# PW.21: the next package, for ChatGPT's review
2 January 2027 · from ROADMAP.md and the registers · **Proposal. Nothing here has been started, and no build is asked for.**

## 1. Where things stand
Five states, kept apart. One never counts as the next.

| | Implemented | Engineering verified (Linux) | Mac verified | Awaiting studio acceptance | Owner accepted |
|---|---|---|---|---|---|
| RC1 (everything up to PW.18) | Yes | Yes | Yes: 1896 of 1896 | - | His eight checks, 1 Jan. ChatGPT's word on RC1 is open |
| PW.19: Break Lab, VIEW, FX columns, ANTI-CLICK per instrument | Yes | Yes | In part: 10 of 11 sections, studio route | Yes, ten checks | No |
| PW.20: live layers, DRY / MIX, the review's corrections (run 53233163186) | Yes | Yes | In part: 11 of 12 sections, studio route | Yes, ten checks | No |
| Speed, `pw/perf-1` | Yes, own branch | Yes, the same bits | No | - | No |
| JUCE 8.0.18 | Trial, own branch | Yes, trial | No | - | No |
| Synth envelope restart, oscillator phase | No | No | No | - | Asked for, 1 Jan |

## 2. Priorities
| | What | Depends on |
|---|---|---|
| 1 | Jamie's results from PW.19 and PW.20: what fails is corrected first. NEW-124 with it: one dot on the Mac still 0.49 of a pixel off | His checks |
| 2 | **Synth envelopes: how a new note starts them** | - |
| 3 | **Synth oscillators: phase running on, or starting again** | Shares the work of 2 |
| 4 | `pw/perf-1` merged | ChatGPT's word on RC1 |
| 5 | His new suggestions (announced 1 Jan, not sent yet) | Him |
| 6 | 1.01.0 Stable | Word on RC1, and the question in s4 |
| Later | JUCE, Windows, OctaMED, exact modulation timing | After Stable |

## 3. Proposed scope: items 1 to 4
**Envelope start**, per instrument, for the built-in synths:
- **AS NOW** (to start with, and for every saved song): each synth as it is today. SUB and REESE go on from where the envelope is.
- **FROM ZERO:** every new note restarts from silence, with the shortest step down that doesn't click.
- **LEGATO:** overlapping notes don't restart it, where a synth hasn't got that already.

**Oscillator phase**, per instrument:
- **AS NOW** · **RUN ON** · **RESTART**: each note starts at the same point, so every bass hit is alike.

**How:**
- New parameters after the existing ones. No saved value or choice is re-mapped; no new sound unless he turns one on.
- First a table of what each synth does today, measured. A synth gets only the choices that make sense for it.
- HELIX, CRAFTY and the shared MUTATOR core: the table only, until the DSP is reviewed. The MUTATOR work stays protected.
- On the synths' own pages, in POLAR, among the controls they have. No new page.

**Checks:** untouched instruments the same bits as before; 300 old songs; a few waveforms per mode: retrigger, fast rolls, a note cut by another, STOP. `engine` suites on GCC and Clang, the synth pages at the usual sizes.

**Not in it:** start fades, new anti-click controls, 8CH GRIT or Paula playback, CHOPPAGE, independent track grids, other skins.

**Size:** about 8 hours of work, 2 of tests, then one Mac studio build (about 30 minutes) when Jamie says so.

## 4. To be decided
| Who | What |
|---|---|
| ChatGPT | The scope above. Are FROM ZERO and RESTART right as opt-in choices per instrument? |
| ChatGPT | RC1: accepted or not. `pw/perf-1`: into PW.21, or after Stable? |
| Jamie | Is 1.01.0 Stable RC1 as it was tested, or with PW.19 and PW.20 in it? With them it needs one more full release run (about 90 minutes of Mac time) |
