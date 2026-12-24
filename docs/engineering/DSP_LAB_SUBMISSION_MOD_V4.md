# Paula's Revenge → DSP-Lab: Modulation V4 (the banks) - rates, envelope times, buffer sizes, clicks, capacity

24 December 2026. MOD-V4 D (`MODULATION_V4_PLAN.md` rev 2). Engineering name Paula's Revenge (app branding Twisted Tracker; not the Twisted-PolyEnd-Tracker firmware). Source: branch `pw/mod-v4` (the commit is named in `MOD_V4_D_PACKAGE_REPORT.md`). DSP-Lab is read-only to engineering, so this package goes through the owner.

**Status: prepared. External DSP-Lab verification NOT RUN.** Nothing here is classified as passed by DSP-Lab.
- "In-repo result" means the product's own measurements on Linux (x86-64, GCC).
- Native (macOS / Windows) results: NOT RUN.

## What is new for DSP-Lab

The banks are every instrument's LFO 1-5 / ENV 1-4 plus the mixer's: 64 x 9 = 576 sources. They run through the same per-modulator code as the 32-modulator pool. `modbank` case 1 shows them bit-identical to the pool, block by block. So the pool's rate and envelope behaviour, which TB6 measured, carries over unchanged.

What is new is where they reach:
- an instrument's VOL / OUT / PAN (M-11);
- the EQ points (FREQ / GAIN / Q, 32-sample glide);
- the returns' VOLUME / BALANCE;
- the master's VOLUME;
- built-in synth controls (offset on the automation base);
- hosted plug-in parameters (by ID).

## How to reproduce

```
PRV_ONLY=modv4dsp ./build/prv_engine_test       # items 1 - 4
PRV_ONLY=modbank  ./build/prv_engine_test       # items 5 - 6 (cases 1, 7, 8)
./build/prv_modbankcap 3                         # item 7 (ctest profile.modbank)
```

## Items

| # | What | Method | In-repo result (Linux) |
|---|---|---|---|
| 1 | **Buffer sizes - the sources.** Instrument 02's LFO 1 (SINE, free, 2.518 Hz) and ENV 1 (struck at sample 5120, released at 48128), run in blocks of 32 / 64 / 128 / 256 / 512 / 1024 at 48 kHz | Each source's output sampled at every 1024th sample, where every partition has a block edge; each partition compared with blocks of 32 | LFO: identical (0.0) at every size. ENV: 6.0e-08 at every size |
| 2 | **Rates and envelope times across sample rates** (blocks of 32) | LFO rate from its rising zero crossings (interpolated between block ends) over 3 s; ENV attack as the seconds from the note to 99 % of its peak | LFO 2.5179 Hz at 44.1 / 48 / 96 kHz (set 2.5179; spread 0.000 %). Attack 0.0096 / 0.0100 / 0.0100 s. The 4.3 % spread is one 32-sample block at 44.1 kHz (0.73 ms), which is the method's resolution |
| 3 | **Clicks on the new destinations.** A SQUARE LFO (2.52 Hz) at depth -0.5 on instrument 01's VOL (its own bank) and on the master's VOLUME (the mixer's bank). Instrument 01 is SUB at SHAPE 0 %, a sine with no steps of its own. Rendered in blocks of 32 / 256 / 1024 | The largest second difference after the attack, against (a) the unmodulated sound's and (b) the jump the same change would make unramped (half the level, in one sample) | VOL: 0.00401 / 0.00084 / 0.00054. Master: 0.00381 / 0.00066 / 0.00060. Steady: 0.00040; unramped step about 0.18. Every case is ramped, at least 45x below an unramped step. The ramp spans the block, so blocks of 32 give the sharpest edge |
| 4 | **Buffer sizes - the sound** (item 3's renders, against blocks of 32) | The largest sample difference between partitions | Up to 0.37 at a level of 0.36. A bank's value is computed once per block and ramped across it, so a SQUARE LFO's edges land on block edges (up to one block apart) and the renders differ around each edge. **The pool has worked this way since TB6** (banks = pool, item 5). Only modulator links have a fixed 32-sample grid (NEW-061). **For DSP-Lab / the review:** whether the banks' destinations should also be stepped on a fixed 32-sample grid, independent of the host's block. Not changed in this package |
| 5 | **Banks = the pool** | `modbank` case 1: a bank's LFO and ENV against the same modulator in the pool, block by block | 0.0 (bit-identical) |
| 6 | **EQ points moved by a bank** | `modbank` case 8: point 0 to +18 dB within a block, set at once against gliding (32-sample steps) | Largest second difference 0.0068 at once, 0.0010 gliding (steady 0.00017). Unmoved gliding is identical to before |
| 7 | **CPU and memory at 63 x 9 + 9 sources** | `profile.modbank`: the BankEngine alone at 44.1 / 48 / 96 / 192 kHz, blocks of 32 .. 1024. Typical load: each bank 2 sources on, 2 routes. Worst: all 576 on, heaviest settings, 8 routes each. Allocations counted inside `runView()` | Memory: ModBank 10,440 bytes; at most 64 banks (668 KB; only banks in use exist); BankEngine 299,904 bytes. **CPU (one core):** typical about 9 µs per block (0.16 % at 48 kHz / 256); worst about 39 µs per block (0.73 % at 48 kHz / 256). The cost is per block, not per sample, so it grows as blocks shrink: worst 6.0 % at 48 kHz / 32, 25.5 % at 192 kHz / 32. **0 allocations; outputs finite and in range** |

## Notes for DSP-Lab

- Item 4 is the one open question. Per-block modulation timing is a property of the whole modulation engine (the pool since TB6, now the banks too), not something new in V4. Stepping on a fixed grid, as links already do, would make renders independent of the host's block size, at some CPU cost (item 7's per-block cost, about 32 times as many blocks at 1024). It would change how existing songs with modulation sound, so it would be opt-in per song (CLAUDE.md).
- Item 7's worst case (every source of all 64 banks on, 8 routes each, at 192 kHz / 32) is far beyond any real song. The typical figures are the ones to judge.
- The Linux figures are this machine's. The native profile step runs `profile.modbank` at the next authorised native build.
