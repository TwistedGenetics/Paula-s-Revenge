# PR-AUD-001 — the audio thread waiting for the song: prototype and findings

9 December 2026 (Beta 3.1, checkpoint 3). Written by engineering (Claude). **A prototype, separate from the product. No
production code was changed for it** (it uses nothing from `Source/`). PR-AUD-001 remains open; the 18 ms wait recorded in
the Beta 3 soak remains unexplained in the sense that it has not been reproduced in the app itself.

## 1. What is known about the app

- The message thread changes the song under `PaulaProcessor::lock` (a spin lock); the audio thread takes it for every block.
- Longest holds measured (60 rounds of the lock profile, Beta 3.1 checkpoint 2): undo of an instrument step ≤ 2.0 ms,
  mixer ≤ 1.4 ms. None is near 18 ms.
- Recorded waits that are longer than any hold: **18.04 ms** at an UNDO, minute 45 of the Beta 3 soak; and, new at this
  checkpoint, **4.33 ms** during a `replaceSong` whose own work took 1.0 ms — once in 45 runs of the processor test while
  the machine was also compiling (evidence: `processor_test_loop_failure_1_of_45.txt`; it failed the test's PR-AUD-018
  check `wait < 2.0`). That check has not been relaxed.

A wait several times longer than the hold has one ordinary explanation: **the thread holding the lock was taken off the
processor by the operating system while it held it.** A spin lock gives the waiter no way to help the holder finish; the
audio thread waits for as long as the holder is away. The hold time is then irrelevant — which is why shortening holds
(the work done so far under PR-AUD-001) cannot close this.

The Beta 2 reliability study already reached this conclusion for waits under processor saturation (RELIABILITY_BETA2.md,
section 7). It is consistent with both recordings; it is not proven for the 18 ms event.

## 2. The prototype

`Tests/prototypes/EditQueuePrototype.cpp` → `prv_edit_queue_prototype [SECONDS]`. A model of a song (64 rows, a tempo, one
sample), an audio thread running 128-sample blocks at 44.1 kHz (2.9 ms), and a message thread making edits, undo and redo
at random, far faster than a person does (one every 0.5–4.5 ms). Three schemes, the same edits, on a quiet machine and on
one with every processor thread kept busy:

- **A LOCK** — as the app today.
- **B TRY-LOCK** — the audio tries the lock and, when it is taken, plays the block without the sequencer.
- **C EDIT QUEUE** — the message thread keeps its own copy of the song and posts each edit to a fixed-size lock-free
  queue; the audio thread applies what has arrived at the start of a block (at most 64 a block). Objects the audio lets go
  of travel back on a second queue; only the message thread frees anything.

## 3. Results

Output: `evidence/beta3_1_cp3_2026-12-09/edit_queue_prototype.txt`. 20 s per run, 6 890 blocks each. No thread here has
real-time priority (this machine does not grant it), so absolute waits are larger than a Mac's; the comparison is the point.

| | A LOCK | B TRY-LOCK | C EDIT QUEUE |
|---|---|---|---|
| Longest audio wait, quiet machine | 3.75 ms | 0.05 ms | 0.13 ms |
| Longest audio wait, loaded machine | **24.0 ms** | 0.02 ms | **0.02 ms** |
| 99.9 % of blocks within, loaded | 17.0 ms | 0.001 ms | 0.010 ms |
| Blocks waiting over 1 ms, loaded | 1 199 | 0 | 0 |
| Blocks where the sequencer did not run, loaded | 0 | **1 640** (24 %) | 0 |
| Rows skipped or played twice | 0 | 0 (late instead) | 0 |
| Audio's song equals the editor's after edits, undo, redo | yes | yes | yes |
| Replay of the same edits reads the same values | — | — | 0 differences |
| Samples read after being freed | 0 | 0 | 0 |
| Allocations on the audio thread | 0 | 0 | 0 |
| An edit is heard at most | at once | at once | 1 block later |
| Queue full | — | — | 0 times |

What this shows:

- **A reproduces waits of the size recorded in the app** (24 ms here, 18 ms in the soak) with holds of 0.05–2 ms, when
  the machine is busy. The mechanism in section 1 is sufficient to explain the recording.
- **B does not meet the requirements.** It never waits, but it cannot read the song while the lock is taken, so it either
  plays without the sequencer (here: a quarter of the blocks under this edit rate — rows arrive late) or would have to read
  a song that is being changed. The review ruled out both ("no stale-state playback, unsafe shared reads, duplicated or
  skipped events"). Not recommended.
- **C meets each point the review listed**, on the model: deadline (longest wait 0.02–0.13 ms, bounded work per block);
  correct sequencer state (every block played the next row; a single-threaded replay of the same edits at the same blocks
  reads identical values); safe lifetime (nothing read after being freed); predictable undo and redo (the audio's song
  equals the editor's at the end of 4 500 edits, 1 500 undos and 300 redos); no allocation on the audio thread.

One lifetime rule was **found by the prototype failing**: its first version crashed. An edit that was undone and then
overwritten before the audio thread had even taken it from the queue left the audio about to receive a freed sample. The
rule that fixed it: an object is freed only when the audio has handed back every use of it **and** neither the song nor
the undo history can bring it back. The app's real objects (samples, effects, plug-ins) would need the same rule.

## 4. What it does not show

- It is a model. The real song is far larger (blocks, instruments with sample data, the mixer, plug-in state); the real
  edits are many and varied; some change structure (tracks, block lengths) that the player indexes while playing.
- Moving the app to scheme C means the audio thread owning its own copy of the song and every edit becoming a posted
  change — a re-design of the editing layer, touching every page. It is not a Beta 3.1 change.
- Real-time priorities, macOS scheduling and a real audio device are not in the prototype.

## 5. Options for the owner and the reviewer

1. **Accept for the betas** that a rare wait of this kind can occur when the Mac is busy during an edit, and record it
   (the diagnostics already do). No change.
2. **Reduce the exposure without a re-design:** raise the message thread's priority for the duration of a hold (macOS
   quality-of-service override), so the holder is not the thread the system suspends. Small, reversible, needs a native
   measurement to show it helps. Not prototyped here: it cannot be measured on this machine.
3. **Scheme C** as a planned piece of work after the betas, starting with the edits made most often while playing (pattern
   cells, mixer values), measured at each step.

Engineering's suggestion: 2 as an experiment in a native build with the owner's agreement, 3 as a proposal for the
programme after Beta 3.1. Nothing is implemented.

## 6. Checkpoint 4 (9 December 2026): try-lock rejected; the edit queue developed further, separately

**Decision recorded:** the Checkpoint 3 Review rejected the try-lock architecture (scheme B) because it skips sequencer
processing. It stays in the prototype only as the comparison it was. The edit queue (scheme C) is developed separately as
architectural work for independent review. **Nothing is integrated into the product**; the prototype still uses nothing
from `Source/`.

Added to the prototype at this checkpoint:
- **Whole-block edits** (a paste, a block undo). The message thread builds a 64-row block object outside any lock and hands
  it over as one queue entry. The audio copies it in (a bounded copy) and sends the object back to be freed. Each block,
  the audio thread adds up its rows and compares the total with the one the builder wrote: a half-applied block would not
  add up.
- **Undo steps that own what they restore.** A block edit's undo keeps its own copy of the rows. The history never points
  at an object the audio thread holds.
- **Bursts:** every 400th round, 3 000 single-row edits are made as fast as possible. That is more than the queue holds
  (1 024) and far more than a block applies (64).

Output: `evidence/beta3_1_cp4_2026-12-09/edit_queue_prototype.txt`. 20 s per scheme, 6 890 blocks each:

| | A lock (today) | B try-lock (rejected) | C edit queue |
|---|---|---|---|
| Longest audio wait, quiet / loaded | 3.4 / **27.2 ms** | 0.02 / 0.02 ms | 0.13 / **0.02 ms** |
| Blocks without the sequencer, loaded | 0 | **1 650** | 0 |
| Whole-block edits heard half-applied | 0 of 628 | 0 of 650 | **0 of 809** |
| Song equal after all edits, undo, redo | yes | yes | yes (45 421 edits) |
| Replay of the same edits reads the same | — | — | 0 differences |
| Read after free / audio allocations | 0 / 0 | 0 / 0 | 0 / 0 |
| Bursts of 3 000 edits | — | — | 42 000 edits, all arrived, in order; the longest burst took **48 blocks (≈ 140 ms)** to be heard in full; the message thread waited for room 1 847 times, the audio never |

What the burst result means for a real design: many small edits arrive over several blocks, so in between they are heard
partly applied. Anything the user does as one action (a paste, a transpose of a selection, an undo of either) must travel
as **one** object, as the block edit does here, and never as a stream of single-cell edits. The 64-a-block limit is what
keeps the audio's work bounded (its longest wait above includes applying up to 64 edits).

Still to be designed before this could be proposed for the product, for the reviewer:
- the real song (many blocks, instruments with sample data, the mixer and plug-in state) and which parts are copied, which
  are swapped as objects;
- edits that change structure (track count, block length) while playing;
- the order of the editor's reads (the editor shows its own copy; the audio plays its own; they agree once the queue has
  drained);
- a measurement on the owner's Mac with real-time priority.

## 7. Checkpoint 5 (9 December 2026): the review's list, item by item

Still a separate package. Nothing integrated; the try-lock stays rejected. Output:
`evidence/beta3_1_cp5_2026-12-09/edit_queue_prototype.txt`. Edit queue (C), 20 s each, quiet / loaded machine:

| Review item | What the prototype shows |
|---|---|
| Atomic application of complete user edits | A whole-block edit travels as one object: 813 / 816 of them, **none heard half-applied**. Single-cell edits sent as a stream are heard over several blocks (below), so one user action must be one object |
| Undo and redo | 1 119 / 1 120 undos and 258 redos, mixed with edits. The audio's song equals the editor's at the end every time. Undo steps own their own copies and never point at what the audio holds |
| Whole-block changes | As above. The audio copies 64 rows, a bounded piece of work |
| Burst editing | 42 000 edits in bursts of 3 000: all arrive, in order; the longest burst took 48 / 49 blocks (≈ 140 ms) to be heard in full |
| Queue saturation | The queue (1 024) filled 1 788 / 1 846 times during bursts. The **message thread** waited for room, at most 5.5 / 10.1 ms; the audio never did |
| Object lifetime | Samples and block objects freed only when the audio has handed them back and no undo step can restore them: 0 read after free |
| Audio-thread allocation | 0 |
| Non-blocking audio | Longest wait at the start of a block 0.16 / 0.07 ms (today's lock in the same run: 3.6 / 25.3 ms) |
| Edit application latency | An ordinary edit is heard in the next block: median 1, 99 % within 1, longest 1 block (2.9 ms) |
| Song-state consistency | A single-threaded replay of the same edits at the same blocks reads the same values: 0 differences |

Not yet designed (unchanged from section 6): the real song's structure and which parts are copied or swapped; structural
edits while playing; a measurement on the owner's Mac with real-time priority. This needs an architecture document for
independent review before any of it touches the product.

### Related native finding (checkpoint 5): NEW-026

The Windows lock profile of both Beta 3.1 builds showed opening a song taking 0.74-1.0 s on average (Beta 3: 3 ms) and the
audio waiting up to 110 ms in a few rounds; macOS and Linux unaffected; cause not established (ISSUE_REGISTER.md NEW-026).
If the test-only diagnostic shows the time is the message thread failing to catch the lock free while the audio thread
renders block after block, it is the lock's fairness - the problem this prototype's queue removes, since the audio never
takes a lock there and the message thread only waits for queue room. That would add a requirement to the architecture
document: loading a whole song while playing, which the prototype does not yet cover. Not acted on until the cause is
known.

## 8. Checkpoint 6 (10 December 2026): the architecture for the real song

The review's section 12 list is answered by a design for review, `PR_AUD_001_ARCHITECTURE.md`: published song versions
(copy on write) instead of per-edit application on the audio thread, a hand-back queue, and a five-step migration.
Nothing is integrated. NEW-026 was reproduced on Linux under CPU contention as lock starvation of the message thread by
an unpaced audio thread (checkpoint 6 report, section 9), which that design removes.
