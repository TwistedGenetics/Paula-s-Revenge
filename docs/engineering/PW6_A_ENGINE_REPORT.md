# PW.6 package A — the unified modulation engine, and MOD-01 / AUDIO-01 (24 Dec 2026)

Brief: docs/tasks/PW6_UNIFIED_MODULATION_BRIEF_2026-12-24.md, saved word for word. TASK.md is still the Windows task: another session's, not
overwritten. Branch `pw/mod-v4`. Linux only: **native NOT RUN**. No Mac build, merge or release was made; none is authorised.

## 1. Implemented
- **20 sources a bank** (s3): LFO 1-8, DRAW 1-4, ENV 1-8, through the same code as before.
- **A bank for every mixer channel** (s5): 16 tracks, G1-G8, SEND A / B, master - engine, file format, song operations (a moved track takes its
  bank). PW.5's single mixer bank stays, plays as it did and is listed as it was: splitting it could change a song's sound (one LFO's phase shared).
- **TRIGGER** (s8): FREE, SONG, TRACK, INSTRUMENT, MANUAL, each with SYNC or HZ. Up to PW.5, SYNC without RETRIG was locked to the song's position;
  saved songs keep that (`ModTrig::AsBefore`).
  - Several notes in one block restart once. A note-off never restarts an LFO. INSTRUMENT with its instrument deleted follows nothing.
  - SONG in HZ takes its phase from the song's position at a start, seek or loop, then runs on.
- **ENV DELAY and HOLD** (s9); **DRAW**: up to 64 points, straight or smooth; a fuller RATE list, 1/32 T to 8 BARS.
- **MOD-01** (s19): a hosted effect's parameter now returns to its base (or automation's value) when its last route goes. Before, it froze where the
  last block left it. Removing a route now also says what still moves the control.
  - Not confirmed as the owner's exact case. Likely explanation: two song modulators on one plug-in parameter - only the last is heard (kept, for
    old songs), so removing the other changes nothing.
- **AUDIO-01** (s26): both displays measured the same point (after the master, before MONITOR). The top bar showed only the last chunk's peak, on
  another scale, falling at another speed. Both now use one measurement, scale and fall (`ui/MeterScale.h`).

## 2. Compatibility
- A song written by PW.5's own code (Tests/data/pw5_banks.prv, from `a5906de`) reads into the new places, is written back byte for byte, and
  renders bit-identical to PW.5's code (2000 blocks of 512, same machine).
- New data is written only when used: IBNK / MBNK layout 3, and the REQUIRED chunk MCBK. PW.5 and earlier refuse such a song.

## 3. Results (Linux)
| Suite | Result |
|---|---|
| engine.all, new group `unimod` included | ALL PASSED |
| heritage.baseline; files.robustness (COMPAT-032 new) | passed |
| ui2_test | 2008 / 2008 (2006 before) |
| The other engine-label suites | passed on `c587086`, before the MOD-01 / AUDIO-01 change; not rerun |
| Banks' cost, 48 kHz / 256: typical, worst | 0.25 % and 4.1 % of a core (PW.5: 0.21 %, 0.97 %); 0 audio-thread allocations |
| Clang / FMA preflight, sanitizers | NOT RUN - due before a native build |

- **Worst case at small buffers:** all 1820 sources on with 8 routes each is 34 % of a core at 48 kHz / 32, and more than one core at 192 kHz / 32.
- **app.processor PR-AUD-009 fails now and then** (`grew <= 0`): PW.5's code 1 run in 9, this 2 in 5. The one allocation seen is JUCE's timer
  thread, not the audio path. The check is unchanged.

## 4. Outstanding
- **Blocked:** `Paula_POLAR_Unified_Modulation_POC.html` and its screenshots were not found in the branches searched. The brief (s2) requires them before interface work: the dock and
  navigation bar, thick rings, matrix, five dials, DRAW editor, TRIGGER controls, and mixer controls mapping to their own channel's bank.
- Until then the interface shows the 20 tabs in PW.5's dock, and mixer controls still map to PW.5's mixer bank.
- Not started: UI-01 (black screen on minimise; needs a Mac), MOD-02 / 03 / 04, UI-02, UI-03, drag-and-drop, sequencer automation from the dials.
- ENV curve shaping (s9) not added.
- Everything outstanding in PW5_MODV4_BUILD_REPORT.md s10 carries over, NEW-070 included. Owner confirmation is needed for MOD-01 and AUDIO-01.
