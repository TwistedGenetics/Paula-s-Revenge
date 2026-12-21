# Paula's Revenge - Production Workflow item 55: timing measurements and VDC architecture proposal

PDF item 55 (PW01; NEW-056 investigation, PF-055 proposal; owner decision D16). Written 20 Dec 2026 for ChatGPT's independent
engineering review (PW Checkpoint 1 review, s3 "Item 55"). **No engine change has been made.** Everything below the measurement is
a proposal for review; nothing in it is implemented. **Update, Checkpoint 3 (20 Dec 2026):** the PW CP2 review approved the direction;
s3.1 (VDC) and the live-audition decision (F3: keys through the selected track, DIRECT AUDITION) are implemented on Linux -
PRODUCTION_WORKFLOW_CHECKPOINT_3.md s3-s4. PERFORMANCE / DIAGNOSTIC are next.

## 1. What was measured (Linux, offline, deterministic)

`ui2_test` section `productionWorkflow` ("PW item 55 measurement"), 20 Dec 2026, branch `pw/programme`. Evidence:
`evidence/pw_2026-12-20/ui2_productionWorkflow_cp2.txt`.

- The real `PaulaProcessor` (`processBlock`, 48 kHz, 32-sample blocks: 0.67 ms resolution). A 200-sample click on instrument 01,
  line 16 of block 0, track 1; 125 BPM, speed 6 (one tick = 20 ms = 960 samples).
- "Shown" = the first block after which `Player::uiLine` (what the pattern editor's play line reads) is 16. "Heard" = the first
  output sample above 0.02. "Key" = `jamNoteOn` to the first sample above 0.02.
- A test effect (in-process `PRVTEST` format, `test_plugins.h`) that reports 3,765 samples of latency (78.4 ms - the owner's
  FASTERMASTER, PDF p18) and delays its audio by exactly that. Put in turn on the master's insert 1, instrument 01's insert 1,
  track 1's insert 1 (the playing track), track 2's insert 1 (a silent track) and return 1's insert 1.
- The audio device's own output latency (buffer, driver, converter) is **not** in these numbers: it exists only natively. Native:
  NOT RUN.

| Plug-in (reports 3,765) | Compensated latency (`totalLatency`) | Display leads the sound by | Key to sound |
|---|---|---|---|
| none | 23 | 1,016 samples, 21.2 ms | 2 samples, 0.0 ms |
| master insert | 3,788 | 4,781 samples, 99.6 ms (1.13 sixteenths at 170 BPM) | 3,767 (78.5 ms) |
| instrument 01 insert (playing) | 3,765 | 4,758 samples, 99.1 ms | 3,767 (78.5 ms) |
| track 1 insert (playing) | 3,788 | 4,781 samples, 99.6 ms | **2 (0.0 ms)** |
| track 2 insert (silent track) | 3,788 | 4,781 samples, 99.6 ms | **2 (0.0 ms)** |
| return 1 insert | 3,788 | 4,781 samples, 99.6 ms | 3,767 (78.5 ms) |

Automated checks (pass): the measurement is made at every place; and wherever the latency is, the display's lead grows by exactly
the compensated latency (within one block). The key column is recorded as a finding, not a pass / fail.

## 2. Findings

**F1 - the display runs ahead of the sound by the whole compensated latency** (NEW-056's hypothesis, now measured). The play line is
the *scheduling* position; plug-in delay compensation delays the sound and nothing delays the display. With the owner's 78 ms master
plug-in the line is about 100 ms (1.13 sixteenths at 170 BPM) ahead before the device's own latency is added.

**F2 - the display also leads by one tick with no latency at all** (new). 1,016 - 23 = 993 samples, one tick (960) plus block
rounding. Source: `Player::tick()` calls `advanceLine()` - which publishes `uiLine` for the next row - at the end of the processing of
the row's last tick, *before* that tick's 960 samples are rendered (Player.cpp, `if (++tick >= speed) { tick = 0; advanceLine(); }`).
At speed 6 / 125 BPM this is 20 ms; at speed 3 / 170 BPM, 7.4 ms. It is in every song and every build.

**F3 - the keys and the song are compensated differently** (new). A sample instrument's keys (`jamL` / `jamR`, the 4 key voices) join
the mix after the track strips (Mixer.cpp, "(PR-AUD-013) the dry mix (and what comes in from outside the mixer) waits for the
slowest return"): they pass no track insert and are not delayed to the slowest track. So:
- a latent plug-in on a **track** delays the song (alignment) but not the keys: the key is heard 78 ms *earlier* relative to the song
  than its note in the song would be, and it is never heard through that track's effects;
- a latent plug-in on the **master**, a **return** or the **instrument's** own insert delays keys and song alike (78.5 ms);
- a plug-in synth's keys play out of the cursor track (`jamTrack`, `synthOutputTrack`) - through its strip - so a sample instrument
  and a synth behave differently.
Whether keys *should* hear track inserts is a product question (owner); whether they should be aligned is the PERFORMANCE mode
question below.

**F4 - export and bounce already compensate once.** `Bounce.cpp` (`lead = p.latencySamples()`) and `SongFile.cpp` (`skip =
p.latencySamples()`) remove the compensated latency from what they write. Any display compensation must not touch these (no double
compensation).

## 3. Proposed architecture (for review - not implemented)

### 3.1 Visual delay compensation (VDC)
- **Audio thread** (no allocation, no lock): with each processed block, push one record into a fixed lock-free ring (single
  producer, single consumer; 256 entries): `{ sampleClock (int64, samples since start), seqPos, block, line, tick }` for every row
  start that falls in the block, at its exact sample offset. `sampleClock` advances by the block size.
- **Message thread** (the 60 Hz editor timer): the audible clock now = `lastBlockClock + (now - lastBlockTime) * rate`
  - `compensatedLatency` (the mixer's `totalLatency()`, already published) - `deviceOutputLatency` (AudioIODevice's reported output
  latency + its buffer, native only) - `manualOffset` (calibration, below). The play line shown is the latest record whose
  `sampleClock` is at or before that clock. `uiLine` stays as it is for everything that wants the scheduling position (recording,
  live-mode launches, follow).
- This also removes F2 (the record is stamped at the row's first sample, not at the end of the previous tick).
- Nothing in audio, export or bounce changes: VDC moves only what the GUI draws (F4).

### 3.2 Modes (D16)
- **STUDIO** (default): full PDC as today; VDC on; keys as today.
- **PERFORMANCE**: what a live player hears soonest. Proposed: keys and MIDI input skip the alignment delays (track alignment,
  dry-to-return alignment) - they still pass the latency of the plug-ins actually on their path (instrument and master inserts) -
  and the device buffer request drops to the smallest the device offers. It genuinely reduces latency only where alignment is the
  cause; a 78 ms master plug-in still costs 78 ms (the mode can offer to bypass latent master plug-ins while it is on - owner
  decision, as it changes the sound).
- **DIAGNOSTIC**: the numbers on screen (scheduling vs audible, PDC per strip, device latency, calibration) and a click test (the
  click is played at a known row; the user taps along or a loopback input is measured).
- **Manual calibration**: a display offset in ms (-50 to +150) in the audio settings, display only.

### 3.3 Compatibility
- No song-format change (modes and calibration are app settings, not song data).
- Heritage playback untouched; render and export bit-identical (proved by the existing render and export tests plus a golden
  render before / after - CLAUDE.md's rule for extending engine code).

## 4. Tests proposed with the implementation
- Deterministic: the ring's records against rendered onsets (this measurement, made a regression test with tolerance 0 samples at
  the row's first sample); the displayed row at a fixed audible clock for each latency placement; no change to bounce / export output
  (bit-exact against before); PERFORMANCE mode's key latency with each placement.
- Native (at the consolidated build): device latency reported vs a loopback capture; owner check with FASTERMASTER at 170 BPM.

## 5. Decisions needed (owner / review)
1. Approve VDC as above (display only; F2's one-tick lead removed with it).
2. Keys and track inserts (F3): should a sample instrument's keys play through the cursor track's strip (as synths do)? This changes
   what keys sound like when a track has effects.
3. PERFORMANCE mode's scope: skip alignment for live input (proposed); bypass latent master plug-ins (optional, changes the sound).
