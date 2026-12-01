# Long-duration stability report — Private Beta 1

A successful soak is supporting evidence, not proof of unlimited stability. All runs below are on the engineering VM (Linux, 2 vCPUs,
no sound card), driving the real audio processor in real time from software. Hardware soak: the owner's (OWNER_TESTING_GUIDE §7).

Harness: `Tests/SoakTest.cpp` — see REALTIME_SAFETY_REPORT §1 for what it does. Per-minute CSVs, logs and lock-holder lists are in
`evidence/beta_2026-12-01/`.

## Runs

| Run | Build | Length | Blocks | Edits | Autosaves (failed) | Non-finite | Crashes | Memory growth after minute 1 |
|---|---|---|---|---|---|---|---|---|
| A. Representative editing | `46b73ab` | 60 min | 1 349 893 | 71 815 | 119 (0) | 0 | 0 | 5.7 MB, flat from minute 30 |
| B. + 8 MIDI notes per block | `74c4a91` + harness | 10 min | 225 003 | 11 972 | 19 (0) | 0 | 0 | 4.6 MB |
| C. Control: no edits | `44643d4` harness | 5 min | 112 497 | — | 9 (0) | 0 | 0 | 0.0 MB |
| D. Release candidate | `release/private-beta-1` `d07652b` (application identical to the packaged `a9ab385`) | 60 min | 1 350 010 | 71 828 | 119 (0) | 0 | 0 | 6.5 MB, flat from minute 30 (97.4 MB at 30 and 60) |
| 4-hour run | — | not run | | | | | | |

Memory is resident set size with the harness's own timing record (16 bytes a block, 20.6 MB in run A) taken off. In run A it rose
91.0 → 95.9 MB in the first 10 minutes (the undo history filling to its 200-step bound, caches) and then stayed at 97.1 MB from minute 30
to minute 60: no leak at this edit rate.

## What was recorded (instruction §14)

| Item | Result (run A unless stated) |
|---|---|
| Crashes | none |
| Errors | none logged; 0 failed autosaves |
| Memory growth | flat after the first half hour (above) |
| CPU behaviour | processing time p50 ≤ 275 µs, p99 ≤ 589 µs of a 2 667 µs budget in every minute; no upward trend over the hour (p99 538 µs in minute 3, 403 µs in minute 60) |
| Audio deadline violations | 532 wall-clock misses (0.039 %), almost all host pre-emption (within budget in CPU time); 16 blocks over budget in CPU time, also seen with no edits (run C) — the VM |
| MIDI queue overflows | run B: plug-in instrument queues dropped 0 |
| Project integrity | 119 autosaves all written, verified by read-back (and, from `f80e4b4`, by shape) |
| Unexpected audio | no non-finite samples; level steady (the fixture loops) |

## §D. Release candidate run (`evidence/beta_2026-12-01/soak60_candidate/`)

Same harness and edit sequence as run A, on a fresh Release build of the release branch. 0 crashes, 0 failed autosaves, 0 non-finite
samples, memory flat from minute 30. Processing time per-minute p50 ≤ 206 µs, p99 ≤ 593 µs (CPU p99 ≤ 592 µs). Wall-clock misses 208
(0.015 %). Audio-thread lock waits: 99.99 % under 10 µs; 109 at 10–50 µs; 4 at 50–100 µs; 2 at 0.1–0.25 ms; 1 at 0.5–1 ms; **2 at 1–5 ms,
longest 1.35 ms**. Message-thread holds over 0.5 ms: **none**.

Blocks over budget in CPU time: **20** (0.0015 %, longest 8.2 ms). 18 of the 20 came 0–4 blocks after a pattern-cell edit (half of all
edits are cell edits). With run C (spikes with no edits) and the replay (the same edits never cost the audio thread when run one after
another on one thread), the reading is: concurrent message-thread work on the VM's other vCPU sometimes slows the audio thread's own
computation (a shared-hardware effect of this VM is the likely cause; **not identified**). It is not lock waiting (no coinciding wait).
Whether it happens on a real computer is what the owner's DIAGNOSTICS report will show.

## Why not four hours

The 4-hour run was judged not practical in this engineering session: a process left running when a reply ends is stopped within
minutes, so a 4-hour soak cannot be supervised from here. The harness takes the length as its argument
(`prv_soak_test 240 DIR`); the owner can run it on a Mac or PC, or leave the app playing for an afternoon and save a DIAGNOSTICS report.
