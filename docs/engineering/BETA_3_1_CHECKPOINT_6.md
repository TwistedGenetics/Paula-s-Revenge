# Twisted Tracker — Beta 3.1, checkpoint 6: anti-click studies integrated test-only; design packages

10 December 2026. Written by engineering (Claude) in answer to "Twisted Tracker — Checkpoint 5 Engineering Review and
Next Development Instructions" (kept word for word in `docs/tasks/BETA_3_1_CP5_REVIEW.md`). Engineering does not certify its own work. ChatGPT's
independent review and the owner's acceptance remain mandatory. Nothing an owner reported is called resolved because a
test passes.

Branch `b3.1/checkpoint-6`, from `b3.1/checkpoint-5`; the code is commit `c4ec656`.
- **No build was started.** Pushes to `b3.1/**` build nothing, and the owner-testing build
  (`1.01.0-beta.3.1-test.1`, run 48410084649, `151d434`) stays as it is.
- **The app's sound is unchanged.** Every study below is off unless a study tool switches it on, and the app never does.
  The 152 heritage renders are bit-identical. The drum correction is 3 ms, and the held DSP changes stay off.
- **No production default is chosen.** No production activation, no change to A500 or 8CH GRIT, and no POLAR change.

## 1. Experimental anti-click integration (review sections 4, 5)

**DSP-Lab's active-tail candidate is integrated test-only.** `tail_active_candidate.diff` (round 13) applied cleanly to
`Player`, with one cosmetic change (the `<bit>` include moved below the file header). It adds:
- busy-mask tracking: only sounding tails are visited, and with none busy the study costs one test a sample;
- a 1 ms raised-cosine take-over fade in 24 shared slots;
- key-voice take-over.

Two study options were added at this checkpoint, both off unless set (`Player::setTailStudyOptions`):
- **A note replaced before it has rendered a single sample leaves no tail** (`skipUnsounded`). Section 3 shows why.
- **The release ends before an onset that the outgoing sample's own data shows coming** (`stopAtOnset`), for the flam
  in section 2. Never shorter than 0.5 ms, and it looks at most 5 ms ahead in data that is already there, so it adds no
  latency.

The release lengths are kept as named constants for comparison: 0.5, 2 and 3 ms raised cosine. **2 ms is the primary
experimental candidate and 3 ms the alternative**, as instructed.

New study tool: `prv_active_tail_study`. Output: `evidence/beta3_1_cp6_2026-12-10/active_tail_study.txt`.

## 2. PB-008 flam at break slice points (review section 4)

`prv_active_tail_study` part G. A break chopped with 9xx offsets, one track, a note every line. For each cut it measures
the tail's contribution: the render with the study minus the render without it. The new note is untouched, so this is
the outgoing sound times the release and nothing else.

| Material | Release | Cuts with a flam (tail rises > 6 dB inside the release) | Flam re the new hit (median / worst) |
|---|---|---|---|
| Synthetic break, every cut exactly on the old voice's next hit (worst case) | 0.5 ms | 26 of 29 | -3.0 / -0.2 dB |
| | 2 ms | 26 of 29 | -1.5 / +1.7 dB |
| | 3 ms | 26 of 29 | -1.1 / +4.3 dB |
| | 2 or 3 ms, ending before an onset | 26 of 29 (16 shortened) | -3.0 / +0.1 dB |
| `break170.wav` (repository fixture), chopped at the 9xx step at or before each sixteenth | 0.5 ms | 0 of 31 | — |
| | 2 ms | 1 of 31 | -15.8 dB |
| | 3 ms | 1 of 31 | -9.9 dB |
| | 2 or 3 ms, ending before an onset | **0 of 31** | — |

What this shows:
- **The flam is real, and its size depends on where the chop falls.**
  - When the cut lands exactly on the old voice's next hit, every post-cut release carries the start of that hit,
    which is almost as loud as the new one: -3 to +4 dB.
  - With realistic 9xx placement, the next hit usually lies more than 3 ms past the cut, and the flam is rare and
    quieter.
- **Ending the release before an onset** removes every flam in the fixture break. In the worst case it cannot do better
  than its 0.5 ms floor, which equals the 0.5 ms release.
- **No release that starts at the cut can remove the worst case.** Only a fade that ends at the cut can: the pre-roll
  (section 8 of the review). There the old voice never reaches its next hit. This is by construction, not yet measured
  in the product; it is the main argument for the pre-roll investigation, which is outstanding.
- The incoming note's attack and timing are untouched in every case (the subtraction above is exact).

## 3. Active tails: saturation, voices, bursts, cost (review section 5)

| Item | Result |
|---|---|
| Deterministic order | The same events at the same samples give bit-identical output at block sizes 1, 7, 64, 256, 512 and 2048, and on a second run (8 tracks, 40 keys, 828 take-overs) |
| Sequencer take-over (4 tracks, a note every 9.8 ms; fades of 30, 100 and 400 ms) | 400 take-overs, **none cut**. Largest corner 0.008–0.012 (sub) and 0.017–0.018 (kick), against 0.24 and 0.61 for a hard cut. DSP-Lab's step figures were on other material and are not directly comparable |
| Key-voice take-over | Corner at the take-over 0.0835 without the study, 0.0019 with 2 or 3 ms tails |
| Sequencer and keys at one sample (16 tracks + 4 keys, every tail busy) | 1 236 take-overs, **none cut**: 20 at once at most, 24 slots |
| Rapid MIDI (2 000 keys, 0.25–2 ms apart) | No cut at any spacing |
| **Saturation** | The slots fill only when more than 24 take-overs fall inside 1 ms. In these tests that happened at 64 keys 0.02 ms apart (about 50 keys a millisecond), not at 0.05 ms or more. **There the fallback cuts a sounding tail and is worse than no study:** corner 0.012 / 0.034 against 0.0065 / 0.0076 without it. It is bounded and counted, but the problem is not universally solved |
| **Bursts at one sample (new finding)** | DSP-Lab's candidate as given turns every key that is replaced before it sounds into a tail. A burst of N keys at one sample (a chord preview, or a host sending a chord) then stacks up to 36 attacks (4 voices, 8 tails, 24 take-over fades): **+21.9 to +23.6 dB re one key, against +12.0 dB without the study** (kick, N ≥ 32; a sub with 400 ms tails, +21.6 dB from N = 16). With `skipUnsounded` the burst is as without the study (+12.2 to +12.4 dB): no take-overs and no cuts. **Engineering recommends adding this rule to the candidate**, for DSP-Lab's review |
| Maximum simultaneous voices | 20 voices + 40 tails + 24 take-over fades = 84 voice renders a sample, bounded by construction |
| Cost (median block, 48 kHz, CLEAN, shared 2-CPU machine; blocks of 512, 128 and 32) | 16 tracks + 4 keys, study off: 2.1–2.6 % of real time. Study on, nothing sounding: **the same (2.1–2.6 %)**, so the idle overhead is gone. Every tail busy: 7.4–8.3 %. Every tail and take-over slot busy (16-key bursts every 1 ms): 13.0–15.3 %. The worst single blocks include the machine's scheduling and are not native figures |
| Allocation on the audio path | None in any part (every allocation is counted while rendering) |
| Locks | None added. The study runs inside the existing block, under the lock the block already holds |

Engineering's view: the candidate is sound for the sequencer and for ordinary playing, and `skipUnsounded` removes the
burst stacking. The saturation fallback (a cut) remains, at rates beyond MIDI 1.0 but within reach of software. **No
production activation.** Native measurement belongs with the next scheduled build.

## 4. Natural sample termination (review section 6)

The end-of-sample guard is now **in the engine, study-only** (`Player::setEndGuardStudy`). It follows DSP-Lab's
proposal:
- a raised-cosine gain over the last G ms of **output time**;
- armed at the note's first sample by the `edge` rule (end value above -60 dBFS, or end step above -40 dBFS);
- at most a quarter of the note's played length;
- never on a loop;
- a voice gain after quantisation, so the sample data is never touched;
- heritage models only if asked.

The gain never rises again inside the guard, so a pitch that falls there does not undo it. New tool:
`prv_end_guard_study`. Output: `evidence/beta3_1_cp6_2026-12-10/end_guard_study.txt`.

The click at the end is measured against the note's own corners (dB above them):

| Case | No guard | 1 ms | 2 ms |
|---|---|---|---|
| Sub ending at a crest, forward, C-2 to C-4 | +70 to +82 | +16 to +29 | +4 to +17 |
| The same, reverse | +34 | -3 to -11 | -9 to -22 |
| Sub ending at a crest, C-5 | +60 | +8 | +1 |
| Break with END inside a hit, forward, C-2 to C-5 | about -5 | -5 to -11 | -11 to -20 |
| START / END inside the break (3 cases) | -3.6 to +1.7 | — | -10.9 to -16.1 |
| Portamento up / down, vibrato into the end | +62 to +76 | — | -3.9 to +10.3 |
| CLEAN stepped (band-limited steps) | +28.6 | — | -12.9 |
| A500 8-bit / S950: guard on, heritage off | +32.4 / +33.0 | — | **unchanged (bit-identical)** |
| A500 8-bit / S950 with heritage allowed | | — | -1.0 / -15.2 |

- **Untouched where it must be.** Each of these is bit-identical with the guard armed (invariants in the tool):
  - endings that are already clean (a decayed kick, a sub ending gently at zero);
  - every loop;
  - every heritage model without the heritage switch;
  - the first 5 ms of every note, or the part before its last quarter if that is shorter.
- **In reverse, a decayed sound ends at its attack.** The guard then arms, correctly. The study's own first version
  expected it not to and was corrected.
- **Very short samples (the quarter-length cap, as the review asked):**
  - in-engine, the cap changes a 1 ms sample's energy by -1.4 to -1.5 dB, a 3 ms one by -0.5 to -1.4 dB, and a 10 ms one
    by -0.1 to -0.7 dB;
  - DSP-Lab reported -8.4 dB for a 1 ms sample, from faded copies of different material. Engineering's figures are
    smaller, but the cap also limits the benefit: a 1 ms sample at C-5 lasts 0.25 ms, so its guard is a few samples
    long and leaves +29 dB;
  - **the cap is accepted as safe on energy.** Whether short percussive samples need it at all is for listening.
- **Noticed, not changed:** in CLEAN linear, reverse playback is not interpolated (the reverse branch of `renderVoice`
  reads the nearest frame). This is existing behaviour; it is reported here because it raises the corners of reverse
  material.

## 5. Browser and keyboard audition (review section 7)

The audition player (`PaulaProcessor::startPreview` and its siblings) is independent of the sequencer and stops dead.
A **test-only** release is added (`setAuditionReleaseStudy`; 0 ms is the default and today's code path):
- the outgoing sound fades (raised cosine) in one of two release slots while the new one starts at once;
- it covers stop, pause, switching sample, restarting, moving the position, and the MIDI-to-browser note, which runs on
  the audio thread;
- **buffer lifetime:** a fading sound keeps its own buffer in its slot until the fade has ended. The message thread
  collects it and frees it after releasing the lock. Nothing is freed on the audio thread, and no buffer is freed while it
  is read. If two fades read the same buffer, the survivor inherits it.

New tool: `prv_audition_study`. Every buffer handed back is filled with NaN before it is freed, so a late read would show
as NaN in the output; none did. Output: `evidence/beta3_1_cp6_2026-12-10/audition_study.txt`.

| Event (110 Hz / 41 Hz tone, the worst of 12 cut points) | Today | 3 ms | 5 ms |
|---|---|---|---|
| Stop, pause, switch, restart, move position, MIDI note | 0 dB (a hard step) | -67 / -71 dB | -70 / -79 dB |

Rapid navigation:
- a new sample every 5 ms or slower: no fade is cut, at either length;
- every 2 ms: 3 ms cuts none, while 5 ms cuts 498 of 500;
- every 1 ms: both cut almost every fade, which falls back to today's hard stop.

Keyboard auto-repeat (about 30 ms) is far from this.

The audition release is separate from the sequencer and from heritage behaviour: different code, a different switch.
Keyboard release and key-voice take-over are the active-tail study above (section 3, key-voice take-over), to be
coordinated with DSP-Lab.

## 6. Pre-roll (review section 8) — **outstanding**

Not investigated at this checkpoint, beyond what section 2 shows: only a release that ends at the cut can remove the
worst-case flam. The review's list (overlap peaks, shortening, sustained bass, break chops, pattern boundaries and
loops, tempo changes, live edits, scheduling, delayed notes, retriggers, live against offline) is the next work package.
The fixed outgoing release stays the primary approach, and pre-roll is never a substitute for live MIDI and keys.

## 7. OctaMED authenticity (review section 9)

Reviewed in `OCTAMED_AUTHENTIC_PLAYBACK_REVIEW.md`.
- DSP-Lab's description of what 8CH GRIT does is accurate for the product's code:
  - it grits four-track songs and unpaired tracks, which OctaMED does not;
  - volume is applied before the 8-bit rounding, which explains the low-volume loss;
  - it has no mixing rate;
  - it quantises after partial stereo placement.
- An authentic option would be a separate mode, never a change to GRIT. What it would need is listed there.
- Nothing is prepared in `Source/` until the owner's decisions and the historical evidence are in. That evidence is the
  Soundstudio page read in full, PAL or NTSC, and hardware or emulator references. The heritage policy rules out
  secondary text alone.

## 8. PF-007 compatibility (review section 10)

`PF_007_FADE_COMMAND_SPEC.md` section 9, for review:
- **The EFx table from 1 ms** (1, 2, 3, 4, 5, 8, 12, 20, 30, 50, 75, 100, 150, 250, 400 ms), as the review and DSP-Lab
  propose.
- **EF0** is a no-operation. **E30** fades over the rest of the step, including EEx repeats.
- **A format gate instead of removal at load** (recommended):
  - legacy E3 / EF stay as they are and play as nothing, as today;
  - old songs keep their formats;
  - only when a first fade is typed into a song holding them are they re-coded to an inert legacy command (code 42);
  - SAVE MOD can write them back.
- **Warn before** the first v40 save, and keep a one-time backup of the v39-or-earlier file. Imported files are never
  written.
- Long fades and tails: section 3 (the sequencer never cuts a take-over; saturation needs about 50 keys a millisecond).

## 9. NEW-026 (review section 11)

The diagnostic is kept. **Realistic callback pacing has been added** to `aud018-study`, the study that the next native
build's profile runs. In each round, `replaceSong` and an empty `withLock` are measured a second time, with the audio
thread rendering one 128-sample block and then sleeping until the next 2.67 ms period. The achieved period is recorded,
because the Windows timer can sleep longer than asked.

**Local finding (Linux, 2 shared CPUs).** With the processors contended, the Windows signature appeared with the
unpaced audio thread and disappeared with pacing. On a quiet machine both were fast:

| aud018-study, 20 rounds | Quiet | Loaded by other work | The study's 2 busy threads |
|---|---|---|---|
| Unpaced: empty `withLock` with the audio running | mean 0.013 ms, worst 0.045 | mean 131 ms, worst 847; over 100 ms in 10 rounds | mean 276 ms, worst 660; over 100 ms in 11 rounds |
| Unpaced: `replaceSong` | mean 0.72 ms | mean 19.4 ms | mean 243 ms; audio waits ≥ 2 ms in 11 rounds (worst 4.0) |
| **Paced: empty `withLock`** | 0.001 ms | 0.001 ms (worst 0.002) | 0.001 ms (worst 0.002) |
| **Paced: `replaceSong`** | 0.64 ms | 0.54 ms | 0.70 ms; no audio waits |
| Freeing the same undo history (no audio) | 0.026 ms | 0.028 ms | 0.025 ms |

Achieved paced period: 2.67–2.68 ms on average, against 2.67 ms asked, and at most 4.3–6.6 ms. Evidence:
`evidence/beta3_1_cp6_2026-12-10/new026_paced_linux_quiet.txt`, `..._loaded_run2.txt` and `..._2hogs.txt`. An earlier
loaded run, not kept, gave the same picture (mean 232 ms, worst 886 ms).

What this means, and what it does not:
- **The time is the message thread failing to catch the spin lock**, which the audio thread takes block after block
  with no pause, while other work competes for the processors. It is not the freeing of the history.
- It does **not** show what happens on Windows. The paced measurement in the next native build is the evidence that can.
- Nor does it make NEW-026 a CI artefact. A real audio thread whose callback uses nearly its whole period, as a heavy
  project on a slow machine would, approaches the unpaced case. NEW-026 stays open, and it belongs with PR-AUD-001.
- No separate build was started for it.

## 10. PR-AUD-001 architecture (review section 12)

`PR_AUD_001_ARCHITECTURE.md`, a design for review covering every item on the review's list. Its main points:
- **Published song versions.** The message thread builds a complete version of the song (copy on write, sharing every
  unchanged part) and publishes it with one atomic exchange.
- **The audio thread** adopts the newest version at the start of a block and hands the old one back on a fixed queue.
- **Only the message thread allocates or frees** song data.
- Each user action is one version: atomic transactions, coalesced bursts, undo by republishing, and loading a song
  without a lock.
- A migration in five reviewable steps (294 `withLock` sites in 28 files), with the measurements for each.

Nothing in `Source/` changes for it. It stays separate from Beta 3.1. The try-lock stays rejected.

## 11. Regression (Linux, this checkpoint)

| Check | Result |
|---|---|
| Heritage baseline | **152 / 152 unchanged** (largest difference 0) |
| Engine tests (`prv_engine_test`) | ALL PASSED |
| ctest, everything but the two profiles | **18 / 18** |
| The PB-008 study tool against checkpoint 5's build (`prv_voice_replace_study`: main, `half`, `ends`) | `half` and `ends` identical. Main: two lines differ, both the 30 ms roll, where tails are taken over (18 times): largest step 0.156 / 0.165 becomes 0.0105 / 0.0102 (the 1 ms take-over fade). Nothing else changed |
| New study tools' invariants (active tail, end guard, audition) | all hold |
| NEW-026 study with pacing (`aud018-study 20`, quiet / loaded / 2 busy threads) | runs; section 9 |

Not re-run, because no GUI code changed: the GUI test (760/760 at checkpoint 5) and the skin pixel checks.

## 12. Remaining limitations

1. **Nothing has been heard.** Every figure above is a measurement on synthetic material and the repository's
   synthetic break fixture. There are no owner samples and no Ableton comparison.
2. **One shared 2-CPU Linux machine.** There is no native macOS or Windows measurement of any new study (it needs the
   next scheduled build).
3. **Active-tail saturation still cuts** at about 50 keys a millisecond.
4. **The flam's worst case** (a chop exactly on the next hit) cannot be removed by any release after the cut. Pre-roll is
   not yet investigated.
5. **The audition fade falls back to a hard stop** at navigation faster than every 2 ms (3 ms fade) or 5 ms (5 ms fade).
6. **DSP-Lab's round 14 product handover** was not available at this checkpoint. Their round 14 instructions were
   committed while this one started.
7. PB-008, PB-009, PR-AUD-001 and NEW-026 stay open. PF-007 and PF-020 await decisions.

## 13. Decisions for the owner

1. **Testing build 1** continues; PB-002 native keyboard testing is mandatory. Nothing here needs a new build.
2. **The next native build:** when owner feedback calls for one, it should carry this checkpoint's test-only code. That
   includes NEW-026's paced measurement and DSP-Lab's native measurement of the active tails. Or should one be run
   sooner for NEW-026 alone? The review says not without a compelling reason, and engineering sees none: the local
   finding already points at the lock.
3. **PB-008, after listening:** 2 or 3 ms (or 0.5 ms); adding "no tail for an unheard note" to the candidate; ending the
   release before an onset at slice points.
4. **PF-007:** v40 (the reviewer provisionally supports it); the format gate (9.3); whether SAVE MOD writes legacy
   E3 / EF back.
5. **OctaMED-authentic option:** pursue it as a separate experiment at all; shared or per-track pair volume.
6. Unchanged from checkpoint 5: POLAR revision 2's final approval after native testing, and a Developer ID.

## 14. For DSP-Lab (via the owner; engineering cannot write to DSP-Lab)

- The candidate is integrated as given. Proposed addition: `skipUnsounded` (the burst stacking in section 3).
- Proposed for slice points: `stopAtOnset` (section 2), and their view on pre-roll for the worst-case flam.
- The quarter-cap energy figures in-engine (section 4) differ from round 13's faded-copy figures.
- A native measurement of the active tails and the end guard at the next scheduled build.
