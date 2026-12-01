# Real-time safety report — PR-AUD-001 and the private beta

**Question (beta instruction §9):** does the remaining audio-callback lock contention (PR-AUD-001: `processBlock` holds the song's
`SpinLock` for the render; every edit takes it too) represent a practical private-beta release blocker?

**Answer, on this evidence:** no — with one stated operating note (§5). PR-AUD-001 stays **Open** in the register (the design — one lock
shared by the audio thread and every edit — is unchanged); its beta impact is proposed to move from **P1 (provisional)** to **P2**. That
reclassification is for the independent reviewer to accept or reject.

## 1. What was measured, and how

| | |
|---|---|
| Harness | `Tests/SoakTest.cpp` (`prv_soak_test MINUTES DIR`): the real `PaulaProcessor`, the JUNGLE 170 beta fixture (break with 9xx / E9x, REESE, SUB, CRAFTY, CHOPPAGE, four inserts, automation, sends) |
| Audio thread | its own thread, paced in real time like a sound card: 128-sample blocks at 48 kHz (budget 2.667 ms), `sleep_until` the next block |
| Editing | the message thread edits as the GUI does — `history` step, then `withLock` — about 20 edits a second: pattern cells 50 %, mixer insert / volume 20 %, instrument 10 %, transport jumps, undo |
| Autosave | every 30 s on its own thread, as `Autosave.h`: `capturePluginStates` and a song copy on the message thread, packing and writing off it |
| Measured by | the app's own DIAGNOSTICS (lock-wait histogram from `lockAsked` / `lockGot`, every message-thread hold over 0.5 ms with its source line), plus the harness: wall-clock and **thread CPU time** of every `processBlock` |
| Machine | Linux cloud VM, 2 vCPUs, no sound card. **Not** a musician's computer: see §4 |
| Binary | Release, `engineering-audit` at `46b73ab` (60-minute run); MIDI and control runs at `74c4a91` + harness changes |

Thread CPU time separates the engine's own cost from host pre-emption: a block that took 10 ms on the wall clock but 0.5 ms of CPU was
waiting for the (virtual) CPU, not computing — and it was not spinning on the lock either, since spinning is CPU time.

## 2. Results — 60 minutes, representative editing (`evidence/beta_2026-12-01/soak60/`)

| Measure | Result |
|---|---|
| Blocks / edits / autosaves | 1 349 893 / 71 815 / 119 (0 failed) |
| Processing time, per-minute p50 (worst minute) | 275 µs wall (10 % of budget) |
| Processing time, per-minute p99 (worst minute) | 589 µs wall, 513 µs CPU (22 % / 19 %) |
| Deadline misses (wall clock > budget) | 532 (0.039 %) — **all but at most 16 of them within budget in CPU time**: host pre-emption |
| Blocks over budget in CPU time | 16 (0.0012 %), max 9.8 ms; **none coincides with a lock wait** (by minute) |
| Lock waits by the audio thread | 99.987 % under 10 µs; 142 at 10–50 µs; 8 at 50–100 µs; 12 at 0.1–0.25 ms; 5 at 0.25–0.5 ms; 3 at 0.5–1 ms; **4 at 1–5 ms (longest 1.57 ms)**; 0 over 5 ms |
| Message-thread lock holds over 0.5 ms | 1 in the hour: 2.6 ms, a pattern-cell edit (two byte writes) — the message thread pre-empted while holding the lock on a 2-vCPU VM running three busy threads |
| Non-finite output | 0 |
| Memory | flat from minute 30 (see LONG_DURATION_STABILITY_REPORT) |

## 3. Where the over-budget blocks come from (control experiments)

| Run | Over budget in CPU time | Reading |
|---|---|---|
| 60 min, editing (above) | 16 in 1 349 893 blocks (1 per 84 000) | — |
| 10 min, editing + 8 MIDI notes per block (`soak_midi10/`) | 5 in 225 003, all in minute 1 (1 per 45 000), each 0–15 blocks after a pattern-cell edit | no lock wait in that minute |
| 5 min, **no edits** at all, same paced playback and autosave (`soak_noedit5/`) | 1 in 112 497 (4.8 ms) | spikes occur **without** any editing |
| Same edit sequence, one thread, no pacing (`soak_replay.txt`), idle VM / both vCPUs loaded / 200 MB memory traffic alongside | 0 in 57 000, three times | the edits themselves never make a block expensive |

| 60 min, editing, **release candidate** (`soak60_candidate/`) | 20 in 1 350 010 (1 per 67 500), 18 of them 0–4 blocks after a pattern-cell edit | longest lock wait in the hour 1.35 ms; no holder over 0.5 ms |

Conclusion: the rare CPU-time spikes are a property of this paced, multi-threaded run on a virtual machine (CPU time charged to the
thread while the vCPU is stolen, caches are cold after a sleep, or concurrent message-thread work shares the hardware), not of the lock.
In the candidate run they cluster just after cell edits, so concurrent editing work plausibly makes them likelier on this VM; the exact
mechanism is **not identified**. They will be different — likely
rarer — on a dedicated machine; the owner's DIAGNOSTICS report is the measurement that counts (§6).

## 4. What remains of PR-AUD-001

- The lock is still shared. A message-thread hold that is pre-empted by the OS while holding it makes the audio thread wait for as long
  as the pre-emption lasts. Here: 4 waits of 1–1.57 ms in an hour on a 2-vCPU VM with three busy threads.
- At **128 samples / 48 kHz** (2.67 ms) the longest wait used 59 % of the budget and caused no deadline miss that CPU time attributes
  to the engine.
- At **64 samples / 48 kHz** (1.33 ms) a 1.57 ms wait **would** miss its deadline: about 4 possible clicks an hour under continuous
  editing at 20 edits a second, on this VM. A computer with more cores pre-empts the lock holder less often; not measured.
- The long holders found by the earlier scan (sample export copies, chord conversion, AUTO SLICE, STRETCH copies, frees of old
  samples, song serialisation PR-AUD-016, song replacement PR-AUD-018, recorder lifetime PR-AUD-017) are already outside the lock; the
  soak found no new holder over 0.5 ms that wasn't pre-emption.
- Audio-thread allocations and blocking calls are covered by `app.processor` RT-SWEEP (allocation and mutex hooks over every synth and
  effect: 0 after warm-up) — the soak itself does not hook allocations.
- MIDI: 8 note events a block for 10 minutes (1.8 M events) went through the jam input with no loss and no extra lock waits. They went
  to the selected instrument (the break sample), so the plug-in instruments' event queues saw only the pattern's notes (0 dropped);
  queue overflow behaviour itself is tested by PR-AUD-009 / PR-AUD-033 (capacity, release priority, drop counter).

## 5. Safe operating note for the beta (proposed)

"Use an audio buffer of **128 samples or more** for long editing sessions. At 64 samples an occasional click while editing is possible on
a busy computer. Playback, rendering and saving are not affected." This goes in PRIVATE_BETA_KNOWN_ISSUES under PR-AUD-001.

A complete removal (a lock-free song snapshot handed to the audio thread) is a design change, recorded in the register as the
long-term correction; it is not needed to start the private beta on this evidence, and it is not attempted here.

## 6. What the owner's hardware run adds

OWNER_TESTING_GUIDE §2 and §7: play and edit for an hour at 64 and 128 samples, then `Help > Save Diagnostics Report...`. The report
holds the same lock-wait histogram and the list of long holders with their source lines. Any wait over 1 ms there, or any holder other
than pre-emption, reopens the P1 question.


## 7. The CPU-time overruns, profiled (Controlled Beta Programme, 1 December 2026)

The reviewer asked that the release-candidate overruns not be attributed to the virtual machine without evidence. Two measurements were
added to the soak harness (`PRV_SOAK_PROFILE=1`, Linux; `tools/soak_symbolise.py`; the application itself is unchanged):

- a **sampling profiler** aimed at the audio thread: a 100 µs wall-clock timer records the thread's call stack; a block's stacks are
  kept when the block went over budget (and for 1 in 2000 ordinary blocks, as the baseline), with its page faults and context switches;
- a **fixed calibration loop** (the same 4 000 multiply-adds every time) timed just before and just after every block: if the
  processor itself was slower at that moment, the loop is slower too.

20-minute run, same edit pattern (`evidence/controlled_beta_2026-12-01/soak_profile20/`; the profiler's own cost raises the overrun
count — 114 blocks over budget, 0.025 %):

| Evidence for each slow block | Blocks | Reading |
|---|---|---|
| The fixed calibration loop next to it ran above its p99 (46 µs; median 11.3 µs) — up to 197 µs, 17× slower | **69** | the processor ran the same fixed instructions many times slower at that moment: the machine, not Paula's work |
| Otherwise: the 100 µs sampler got fewer than 60 % of the samples the block's length implies | **21** | the thread was not running for part of the block while CPU time was charged to it (time taken by the host) |
| Neither | **24** | **unexplained**: the thread ran throughout at normal calibration speed, through ordinary engine code |
| Page faults / context switches inside slow blocks | 1 fault, 1 switch in 114 blocks | not paging, not the scheduler inside the guest |

Where the time went inside slow blocks is the same code as in ordinary blocks (sample voices `Player::renderChunk` / `renderVoice`, REESE,
SUB, the mixer) — no function appears only in slow blocks; the sample-voice path takes a larger share (19 % vs 9 % self), which fits
memory-bound code slowing most when the processor is contended, but does not prove it.

**Conclusion, stated with its limits.** 90 of 114 overruns have direct evidence that the processor or the host, not the engine, took the
time. 24 have no such evidence and remain **unexplained**; they are not attributed to the VM. Next steps: count active voices per block
in the profile (to test "more work at that moment"), run the same profile on real hardware (macOS / Windows — the harness's profiler is
Linux-only; on the owner's machines the DIAGNOSTICS report is the measure), and compare the owner's DIAGNOSTICS deadline misses with
these figures.
