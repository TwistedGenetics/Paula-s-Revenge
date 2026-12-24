# Modulation V4 — package D (consolidated validation): the consolidated report

Date: 24 Dec 2026 · Branch `pw/mod-v4` (code `30ebd67`) · Plan: `MODULATION_V4_PLAN.md` rev 2 · Package reports: `MOD_V4_A_PACKAGE_REPORT.md`, `MOD_V4_B_PACKAGE_REPORT.md`, `MOD_V4_C_PACKAGE_REPORT.md`. Results are from Linux only; nothing has been built natively.

## 1. What D added

| Part | What |
|---|---|
| B's outstanding items | **The mixer bars' modulation:** a SEND / PAN-BALANCE bar's reach along its foot, with the live marker. While the MIXER bank's dock shows, the foot is a depth handle: one merged undo step per drag, and the bar's value is untouched. A group's send that would make a loop is refused, as its menu refuses it. **M-10 PREVIEW** in the dock: while stopped, one bank's sources run on a private copy of the engine (message thread) so the rings' markers and the dock's graph move. It makes no sound and changes nothing saved; envelopes are struck every two beats. While playing, the song's engine shows |
| CPU / memory at 63 x 9 | `profile.modbank` (Tests/ModBankCapacity.cpp, in the native profile step): the BankEngine with all 576 sources |
| DSP-Lab package | `DSP_LAB_SUBMISSION_MOD_V4.md` and `PRV_ONLY=modv4dsp` (in engine.all): sources by block size and sample rate; clicks on the new destinations; partitions against each other |
| Documentation | README: "Modulation banks" (implemented features only). `MOD_V4_OWNER_WALKTHROUGH.md`: an incremental checklist in the specification's s12 order. INTERFACE_ALIGNMENT_REGISTER IA-082..IA-084 |

## 2. Regression (Linux, idle) — the whole of MOD-V4 A-D with PW.5

- **ctest 43 / 43** in 1161 s (evidence `ctest_full_linux.txt`). This includes:
  - heritage.baseline 152 / 152 unchanged;
  - engine.all (now with modbank 1-14 and modv4dsp);
  - files.robustness;
  - beta.journeys;
  - the profile suites, with the new profile.modbank.
- **The compatibility corpus:** file tests ALL PASSED. That covers:
  - COMPAT-001..029: every gated format, including IBNK / MBNK layouts 1 and 2 and LPID;
  - the golden v37 songs;
  - the beta fixtures (beta.journeys);
  - the pool's legacy modulation trace (modgolden);
  - the legacy FX renders (fx_legacy_hashes).

  A song made before MOD-V4 saves byte for byte as before and plays as before.
- **ui2_test 1968 / 1968** (evidence `ui2_full_linux.log`). The real VST3 test plug-ins and the AU checks (TB7) are kept, and none are disabled. The new `modv4D` section has 2 checks:
  - the bars' reach and their handle (the looping group send's refusal reuses the menu's check, which has its own tests from CP16; it has no separate ui2 check);
  - PREVIEW: markers move, the song's engine stays silent, the bank is unchanged, and the song's engine shows again while playing.
- **Native:** NOT RUN. A Linux result is never native validation.

## 3. Measurements (DSP_LAB_SUBMISSION_MOD_V4.md; Linux, this machine)

- **Sources by block size** (48 kHz; blocks 64-1024 against 32): LFO identical; ENV 6e-08.
- **Sources by sample rate** (44.1 / 48 / 96 kHz): LFO 2.5179 Hz at every rate (set 2.5179). ENV attack 9.6 / 10.0 / 10.0 ms; the difference is one block at 44.1 kHz, the method's resolution.
- **Clicks** (a SQUARE LFO at -0.5 on an instrument's VOL and on the master's VOLUME, on a sine): every change is ramped. The largest second difference is 0.0040 at blocks of 32 and 0.0005 at 1024, against 0.18 for an unramped step and 0.0004 steady.
- **Partitions (the open question):** a bank's value is computed per block and ramped across it. Renders with a SQUARE LFO therefore differ between block sizes around its edges, by up to one level step.
  - The pool has behaved this way since TB6, and banks are bit-identical to the pool.
  - Only modulator links step on a fixed 32-sample grid (NEW-061).
  - **For the review / DSP-Lab:** step the banks' (and the pool's) destinations on that grid too. That would be opt-in per song, since it changes how modulated songs sound. Not changed here.
- **CPU and memory** (63 instruments' banks + the mixer's, 9 sources each):
  - Memory: ModBank 10,440 bytes; at most 64 banks (668 KB, only banks in use exist); BankEngine 299,904 bytes.
  - CPU per block: typical about 9 µs (0.16 % of a core at 48 kHz / 256); worst about 39 µs (all 576 on, heaviest, 8 routes each; 0.73 % at 48 kHz / 256).
  - The cost is per block, so at tiny blocks: worst 6.0 % at 48 kHz / 32 and 25.5 % at 192 kHz / 32. Typical stays under 6 % at 192 kHz / 32.
  - 0 allocations inside runView(); outputs finite and in range.

## 4. Decisions and questions — for the owner and the review

1. **M-5 (owner):** whether the focused page with the dock becomes the default and the TB6 device tabs leave POLAR. The dock is opt-in until then (B report s3).
   - Making it the default replaces the approved PG-021 layout, and 36 layout checks would be rewritten to the new layout.
   - M-5 asks for the dock to be proven equivalent before the device tabs go. That proof is not made yet: the device tabs also show the pool's FOLLOWER and STEP modulators, which the banks don't have. A comparison control by control would come with the switch.
2. **Partition-independent modulation timing (review / DSP-Lab):** s3, the partitions item.
3. **The historical editor sections (review):** kept running their historical presentation. The alternative is to remove the dormant embed path and rewrite them (C report s3).
4. **Worst-case CPU at tiny blocks (review):** s3. No action proposed: real songs are far below the worst case.

## 5. Outstanding defects

None known in MOD-V4. These earlier items are still open, as before:
- the PW5 report's owner questions (C01's project or DIAGNOSTIC page; C02's default; the C11 "BLOCK page");
- NEW-065 (8CH GRIT), for a decision;
- the remaining roadmap backlog: K1-K10, item 24 option A, item 27, item 45, item 48, PW-WP3 / WP4.

## 6. Build readiness and the proposal

**Ready for one consolidated Mac owner-testing candidate: PW.5 + MOD-V4 A-D, from `pw/mod-v4`** (since joined by item 45, PW_ITEM45_PACKAGE_REPORT.md - ui2_test 1972 / 1972).
- It covers both the PW.5 build that is waiting and the MOD-V4 candidate, so one run replaces two.
- **Estimate:** a Mac-only run (`[mac only]` on a new `integration/**` branch with its own commit), about 55-60 minutes. That is as long as pw.3 / PW.4 took; 0 billable minutes were reported for them.
- **Native gates:** engine, profile (with profile.modbank), DMG, and the native GUI step with the real VST3 / AU checks.
- **Fallback:** PW.4 (and PW.3) are kept.
- **Windows:** not proposed now. Windows is distributed only when every gate passes, ASIO included.
- **The owner's checklist:** `MOD_V4_OWNER_WALKTHROUGH.md` plus PW5_CORRECTION_PACKAGE_REPORT.md's.
- **Waiting on:** the owner's build authorisation. Nothing has been started.
