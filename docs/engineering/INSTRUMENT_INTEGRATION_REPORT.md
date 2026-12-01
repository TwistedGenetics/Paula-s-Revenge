# Instrument integration report (Phases A, B, C)

Instruction: *Paula's Revenge — Engineering Integration and DSP Validation* (Twisted Genetics Independent Engineering Review,
1 December 2026). Branch `engineering-audit`. Evidence: [evidence/integration_2026-12-01/](evidence/integration_2026-12-01/).
Status: **Gate 1 evidence complete for CRAFTY and CHOPPAGE; not engineering-approved** (Gates 5 and 6 are the reviewer's
and the owner's).

## 1. Finding: the corrections were already integrated on `engineering-audit`

The independent review read `main` (`e9348ec`), where CRAFTY is 0.21 and CHOPPAGE 0.17.2 (GitHub issue #2 lists the same
eight upstream commits). All eight were synced on `engineering-audit` during the earlier audit work. They are **not on
`main`**: `engineering-audit` is unmerged and waits for the owner's approval.

| Instrument | `main` (e9348ec) | `engineering-audit` | Upstream newest | Sync commits on engineering-audit |
|---|---|---|---|---|
| CRAFTY | 0.21 (`0a2898f`) | **0.25** (`ab4ef0b`) | 0.25 (`ab4ef0b`, 30 Nov) | `47f38a7` (0.22), `c6ce34d` (0.23), `a058327` (0.25) |
| CHOPPAGE | 0.17.2 (`2739249`) | **0.17.5** (`16ec3b0`) | 0.17.5 (`16ec3b0`, 30 Nov) | `47f38a7` (0.17.3), `8656e79` (0.17.4), `a058327` (0.17.5) |
| HELIX | 0.5.5 (`00fa808`) | 0.5.5 (`00fa808`) | 0.5.5 (`00fa808`, branch `claude/helix-wavetable-mpc-de6oix`, the repo's default) | none needed |

There are no upstream commits newer than these: Crafty-Synth `main` and Choppage `main` were fetched at the start of this
work, and their heads are the integrated commits. So "subsequent stable corrections" do not apply.

Issue #2 is open, and correctly so: it compares against `main`. It closes when the owner merges.

## 2. Gate 1: the code is what upstream released

[`tools/verify_instruments.py`](../../tools/verify_instruments.py) checks every file. For each instrument it takes the
upstream repo at the manifest's pinned commit, applies the manifest's renames and `#include` rewrites, and compares the
result with Paula's copy. Result: [verify_instruments.txt](evidence/integration_2026-12-01/verify_instruments.txt).

| Instrument | Identical | Different | Missing / extra | Patched on purpose (manifest `patched`) |
|---|---|---|---|---|
| CRAFTY 0.25 | 26 | 0 | 0 | none |
| CHOPPAGE 0.17.5 | 43 | 0 | 0 | `ChoppageProcessor.h` (+24/−2), `ChoppageProcessor.cpp` (+7/−1) |
| HELIX 0.5.5 | 85 | 0 | 0 | 5 files (`Halfband.h`, `TableLibrary.cpp`, `dreadbass.h`, `dn_fx.c`, `dn_fxc.c`), as recorded before |

### CHOPPAGE three-way merge of the patched files

The instruction says Paula's `PluginProcessor.h` and `PluginProcessor.cpp` must not be replaced blindly. The check:
`git merge-file` with:
- **ours:** Paula's 0.17.2 copy on `main`;
- **base:** upstream 0.17.2 (`2739249`);
- **theirs:** upstream 0.17.5 (`16ec3b0`).

The rewrites are applied to all three.

- **Merge result:** 0 conflicts. The merge output is **byte-identical** to the copy on `engineering-audit`.
- **Paula-specific lines:** the lines that differ between Paula's copy and upstream are the same in both versions. Paula's
  differences from 0.17.2 on `main` and from 0.17.5 on `engineering-audit` match line for line.
- **Upstream's changes:** all of them are present in Paula's copy, 13 lines in the `.cpp` and 3 in the `.h`.

Paula's modifications, kept unchanged:
- the processor derives from `juce::AudioPluginInstance` (as `ChoppageBase`) when `PRV_EMBED_CHOPPAGE` is set;
- `fillInPluginDescription` ("Built-in", the uid `0x43687067`);
- the version written into the state from `PRV_CHOPPAGE_VERSION`;
- one block of the standalone-only state excluded.

The tracker commands, MIDI mappings, automation, pattern integration and docked window are on Paula's side, in
`Source/PluginHost.cpp`, `Source/engine/Player*` and `Source/PluginUndo.cpp`. They are not in these files, and the sync did
not touch them. CHOPPAGE's appearance: the `desktop/ChopUI` files are upstream's own, byte for byte.

## 3. Phase A — CRAFTY 0.25: validation

What each upstream commit means for Paula:

| Commit | Correction | Reaches Paula? |
|---|---|---|
| `e3303c7` (0.22) | per-instance wavetable working memory | **Yes.** Paula builds banks in `cr_inst`. This was PR-SW-007. |
| `8e6baa1` (0.23) | AU/VST3 note timing; MPC modulation | Crafty's own plug-ins. Paula has its own equivalent (PR-AUD-026, `CraftySynth::pull`). |
| `af41982` (0.24) | band-limited converter to the host rate | Copied in. **Not used by Paula's reference build.** Paula still uses its cubic converter. Switching is PR-DSP-026, **held** on `engineering/dsp-held` (`PRV_DSP_CRAFTY_SRC`) until DSP-Lab decides. |
| `962f748` (0.24) | faster `cr_src_init` | Applies only with the held converter. |
| `ab4ef0b` (0.25) | no clipping in band-limited user wavetables | **Yes**, in `cr_wt_build_s`. Factory banks are unchanged (bit-identical: see A/B). Paula has no user-wavetable import, so only the factory path is exercised. |

### Paula-side checks

`Tests/InstrumentTest.cpp` (`prv_instrument_test`, ctest `instruments.integration`): Release, 48 kHz unless stated.

| ID | Mandatory item | Method | Threshold (why) | Result |
|---|---|---|---|---|
| C1 | Multiple simultaneous instances | 8 instances, 8 presets, interleaved block by block, each compared with a solo render | bit-exact (same code, same input) | PASS (difference 0) |
| C2 | Concurrent creation / destruction; independent wavetable generation | 8 threads × 12 rounds: create, random preset, play, destroy; each compared with its reference | bit-exact | PASS (0 of 96 differ) |
| C3 | Independent loading | one instance plays while another thread loads every preset (bank rebuilds) | bit-exact | PASS |
| C4 | 44.1 / 48 / 88.2 / 96 kHz | A4, preset 0: frequency (Hann-windowed Goertzel, parabolic refinement) and RMS against 44.1 kHz | ≤ 0.1 cent (50× under the ~5 cent JND; rate must not change pitch); ≤ 0.5 dB | PASS: 440.0002 Hz at all four; 0.000 cent; ≤ 0.01 dB |
| C5 | Host rate change | 48 kHz playing, then `prepare(96 kHz)` on the live instance | finite; pitch within C4 | PASS |
| C6 | Variable buffer sizes | blocks 1, 7, 37, 64, 480, 1024, 4096, and a random size every block | bit-exact with 512 | PASS (all 0) |
| C6b | Variable buffer sizes: arp / sequencer presets 56..63 | blocks 64, 480, 1024 against 512 | bit-exact | **FAILED** at first (up to 0.866). That is a regression of the PR-AUD-026 fix, now NEW-018: see §3a. **PASS** after the correction. |
| C7 | Sample-accurate MIDI timing | onset vs event offset, offsets 0..511, at 4 rates | spread ≤ ⌈4·rate/44100⌉+1 (the core's 4-frame control step: a design limit, PR-AUD-026) | PASS: spreads 3 / 5 / 9 / 9 against 5 / 6 / 9 / 10 |
| C8 | Clipping and numerical overflow | all 64 presets, 4-note chord, velocity 127 | no NaN / Inf | PASS. Loudest is preset 37 ORGAN at −2.71 dBFS; none reach 0 dBFS. |
| C9 | Automation | every control swept through its range under a held note, blocks of 64 | finite; peak < 4.0 (the engine test's wild-settings bound) | PASS (peak 0.847) |
| C10 | Audio-thread allocation / locking | 2000 blocks with notes, bends, CCs and parameter changes; counted by allocation (`operator new`, `malloc`) and `pthread_mutex_lock` hooks | 0 (Paula's rule) | PASS: 0 allocations, 0 locks |
| C10b | Allocation / locking during preset changes | all 64 preset changes (bank rebuilds) on the rendering thread | 0 | PASS: 0 and 0 |
| C11 | CPU and initialisation | timings, reported (§5) | none (reported) | median construct 533 µs; preset change 249 µs (max 662); block of 512 with 4 notes: median 48 µs, p99 66 µs, deadline 10 667 µs |
| C12 | Preset compatibility (format) | every preset written to and read back from an Instrument | exact | PASS |

### 3a. A regression found and corrected: NEW-018

C6b found that CRAFTY's arpeggiator and sequencer presets (56..63) sounded different at different host block sizes on
`engineering-audit`. `main` passes C6b.

**Cause.** `cr_arp_run` steps at the start of the render call in which its frame count reaches the step. The PR-AUD-026
correction (notes on time) cut CRAFTY's chunks at block ends, so where render calls start, and so where arp steps land,
followed the host's blocks.

**Correction.** `CraftySynth::Impl::arpCap()`, in Paula's host code; Crafty's files are unchanged. A chunk also stops on
the 4-frame grid just before the arp's next step or gate end.

**Results:**
- C6b: bit-identical at every block size.
- C6 and C7 still pass.
- Full ctest: 12 / 12 (`ctest_after_fix.log`).

**Consequences:**
- Arp steps now land within 4 frames of their count. On `main` they land up to 128 frames early, and with PR-AUD-026 alone
  they varied with the block size.
- Arp presets differ from `main` in timing only. This is flagged as a sound change for the owner (register NEW-018,
  *DSP*).
- Crafty's own AU / VST3 (0.23+, which carry PR-AUD-026) probably have the same issue. They were **not** changed, because
  that repository needs authorisation.

A/B against CRAFTY 0.21 (`main`'s version, built in otherwise the same tree):
- **Previous version fails exactly the shared-memory checks:** C2 failed (32–37 of 96 renders differ) and so did C3. These
  are the races `e3303c7` fixed.
- **0.25 passes them.**
- **Sound unchanged:** 64 of 64 factory presets render **bit-identically** in 0.21 and 0.25. In Paula, the upgrade does not
  change any preset's sound, aliasing or spectrum.

Files: [ab_previous_vs_current.txt](evidence/integration_2026-12-01/ab_previous_vs_current.txt) and
[instrument_test_PREVIOUS_crafty021_choppage0172.log](evidence/integration_2026-12-01/instrument_test_PREVIOUS_crafty021_choppage0172.log).

### Upstream's own evidence at `ab4ef0b`

Crafty's `tests/host` was rebuilt and run here: [crafty_ab4ef0b_host_tests.log](evidence/integration_2026-12-01/crafty_ab4ef0b_host_tests.log).
- `synth_test`: 0 failures.
- `inst_test`: ok.
- `wav_test`: ok.
- `src_test`: ok, with the converter's passband and stopband per rate.
- Instance, converter and importer tests ran under ASan and UBSan.

`run_host.sh` as a whole could not run here: its `x0x-firmware` font generator module is missing in this checkout. The
parts that apply to Paula were run directly.

Crafty's CI at `ab4ef0b` was green: run 46427858936, jobs `firmware`, `plugin-mac`, `mpc`, `web`, all success.

### Resampler passband and stopband (mandatory item)

Paula's reference build converts CRAFTY with **cubic Hermite**. Crafty's `src_test` measures both converters side by side,
44.1 kHz in, host rate out:

| Out rate, tone | Band-limited (`cr_src`, held) | Hermite (what Paula uses now) |
|---|---|---|
| 48 kHz, 10 kHz | 0.00 dB, worst other −110.6 dBc | −0.38 dB, image −26.7 dBc |
| 48 kHz, 18 kHz | 0.00 dB, −106.7 dBc | −3.10 dB, −8.2 dBc |
| 48 kHz, 20 kHz | −1.74 dB, −94.7 dBc | −4.44 dB, −3.8 dBc |
| 96 kHz, 15 kHz | −0.00 dB, −107.3 dBc | −1.65 dB, −13.9 dBc |
| 44.1 kHz (no conversion) | flat, ≤ −120 dBc | identical |

This is PR-DSP-026. It is a **sound change** and is held on `engineering/dsp-held`; it is not decided here. The Hermite
figures are a measured **fact**, not yet classified as a defect. It may count as part of the instrument's character: the
owner and DSP-Lab decide.

### Aliasing across the pitch range; spectral integrity of imported wavetables

- **Aliasing:** Paula's lab baseline already measures CRAFTY's spectra at 5 rates (`evidence/lab_baseline/`, `g4_*`). The
  A/B renders are bit-identical, so the 0.25 upgrade leaves those numbers as they were. No new aliasing measurement was
  made in this work (see DSP_VALIDATION_REPORT §4).
- **Imported wavetables:** Paula does not import user wavetables into CRAFTY. Upstream checks this (square import: peak
  32600, none at the int16 limit; `synth_test`). In Paula the item is **not applicable**.

### AU / VST3 compatibility

In Paula, CRAFTY is built into the app, not a plug-in. Crafty's own AU and VST3 were built by its CI (`plugin-mac`
success at `ab4ef0b`). **Not validated here:** auval and pluginval need macOS with the plug-ins installed. Unverified.

## 4. Phase B — CHOPPAGE 0.17.5: validation

| ID | Mandatory item | Method | Threshold | Result |
|---|---|---|---|---|
| P1 | Note-on / note-off; stuck notes | CHOPPAGE's own MIDI map (36–43 break slots, 52–67 slices). Under LATCH (the default): a release must not stop it (by design), and the same key again must. Under HOLD: the release stops it. | silence after a 2 s tail: last 0.5 s < 1e−4 (−80 dBFS) | PASS |
| P1b | Slice playback | slice notes 52..67 over the playing break | each sounds | PASS (16 of 16) |
| P2 | Dense MIDI blocks | HOLD; 5 blocks of 1000 on/off pairs, then 1000 note-ons, then 1024 note-offs in one block | silence as P1 | PASS |
| P2b | Prevention of stuck notes when the list is full (`0442d41`) | 2102 events in one block, ending with the break key's release; the list holds 2048 | silence as P1 | PASS. **0.17.2 fails** (still sounding at full level). |
| P3 | Sample replacement during playback; concurrent loading (`27de5ff`) | audio thread playing continuously while another thread loads, clears and reslices 60 times | finite; no crash; and under ASan / TSan: no report | PASS (≈ 53 500 blocks); ASan / UBSan clean; TSan clean. On 0.17.2, TSan reports the race. |
| P4 | Slice boundaries, out-of-bounds access | 3000 blocks; random slice settings (all 8 fields, limits included, single and all slices) and notes | finite; under ASan: no out-of-bounds report | PASS; ASan clean |
| P5 | State persistence | save, restore into a new instance, save again | byte-identical | PASS (3736 bytes) |
| P6 | Rates and buffer sizes | 44.1, 48, 88.2 and 96 kHz × blocks 32, 441, 2048, HOLD | plays; silent after release | PASS (12 of 12) |
| P7 | Audio-thread allocation / locking | 2000 blocks of notes | 0 | PASS: 0 and 0 |

**Discrimination.** The same tests on the previous versions (CRAFTY 0.21, CHOPPAGE 0.17.2):
- **Plain build:** P2b fails, as expected. P3 passes, because the race that `27de5ff` fixed does not show without a
  sanitiser.
- **ThreadSanitizer build:** 28 data-race reports on 0.21 / 0.17.2
  ([instrument_test_PREVIOUS_tsan.log](evidence/integration_2026-12-01/instrument_test_PREVIOUS_tsan.log)):
  - 25 in CRAFTY's `cr_wt_build` (the shared DFT buffer, `cr_wt.c:26/27/42/49`, from `cr_inst.c:107`), fixed by `e3303c7`;
  - 3 in CHOPPAGE (`bc::SlotContent` pointer swap and its `shared_ptr` read in `ChoppageProcessor::processBlock`), fixed by
    `27de5ff`.
- **Current build:** under the same TSan build, CRAFTY 0.25 / CHOPPAGE 0.17.5 give **0** reports
  ([instrument_test_tsan.log](evidence/integration_2026-12-01/instrument_test_tsan.log)).

**A/B sound** (demo break under HOLD, then 16 slice notes, 48 kHz):
- **Size of the change:** 110 of 266 240 samples differ, by at most 3.7e−4 (−68.6 dBFS).
- **Cause:** 16ec3b0 says "a slice reads only its own samples" (PR-DSP-042), so the change is at slice edges.

**State compatibility.** Each version's state loads in the other: slot READY, the slice setting restored. Only the version
string differs between the two saved states.

**Upstream evidence.** Choppage core tests at `16ec3b0`: 176 of 176 checks, in each of three builds (plain, TSan,
ASan+UBSan), with no sanitiser reports. Logs: `choppage_16ec3b0_core_*.log`.

The core tests include:
- "stutter 16 × 1001/16 at rate 0.7: 1431 samples (exact 1430)";
- the ECHO tempo glide;
- MIDI overflow.

CI at `16ec3b0`, all jobs success: macOS AU+VST3+Standalone, Linux VST3 + tests, MPC, core.

**Not performed here:**

| Item | Why not / where it is covered |
|---|---|
| Echo transitions during tempo changes | Needs a host playhead with changing tempo; Paula's embedded host path was not driven. Covered upstream (core test). |
| Roll timing | Upstream core covers stutter timing. Paula's `testChoppageCommands` covers U23 ROLL with the 903 rate, on lines, within 2 samples. |
| Transport start / stop / repositioning | Not driven. |
| Undo / redo | Not driven (CHOPPAGE's own undo; Paula excludes it from plug-in undo, `PluginUndo.cpp:67`). |
| Pattern synchronisation | Not driven. |
| Paula's Uxy / 9xx / Sxx with the real processor | `testChoppageCommands` covers U and S against a stand-in synth (PASS in the full ctest). With the real ChoppageProcessor: not done. |
| AU / VST3 | No macOS. |

## 4a. Against `main` itself (the version users have)

The same tests built on `main` `e9348ec` ([instrument_test_MAIN_e9348ec.log](evidence/integration_2026-12-01/instrument_test_MAIN_e9348ec.log)):
**17 / 25**. Failures:

| Check | What failed on `main` | Corrected by |
|---|---|---|
| C2, C3 | Concurrent instances | CRAFTY 0.22 |
| C7, at every rate | CRAFTY notes up to 121–264 samples late | PR-AUD-026 |
| C10 | 2474 allocations on the audio thread in 2000 blocks | the audit's event queues, PR-AUD-002..010 |
| P2b | A dropped release | CHOPPAGE 0.17.3 |

`engineering-audit` passes all 25.

**Sound against `main`:**
- HELIX: 54 / 54 bit-identical.
- CHOPPAGE: as §4 (slice edges, −68.6 dBFS).
- CRAFTY: 2 presets identical. 54 first differ at the note-off, because the release now lands on time (PR-AUD-026). The 8
  arp / sequencer presets differ from about sample 1 400–2 900 (step timing).

All of these are the intended timing corrections. None is a change to an algorithm.

## 5. CPU and initialisation, previous against current (C11, Release, same machine)

| | CRAFTY 0.21 | CRAFTY 0.25 |
|---|---|---|
| Construct + prepare | median 540 µs, max 596 µs | median 533 µs, max 556 µs |
| Preset change (bank build) | median 256 µs, max 675 µs | median 249 µs, max 662 µs |
| Block of 512 at 48 kHz, 4 notes | median 50.0 µs, p99 73.7 µs, max 167 µs | median 48.2 µs, p99 66.3 µs, max 82.6 µs |

These come from one run each on a shared 2-core cloud VM. **The differences are within run-to-run noise and are not a
claimed improvement.** `cr_src_init`'s speed-up (`962f748`) applies only to the held converter.

## 6. Phase C — HELIX 0.5.5

- **Version and commit:** confirmed against upstream. The repo's default branch head is `00fa808`, CMake `HELIX VERSION 0.5.5`.
- **Files:** 85 identical, 5 patched as recorded.
- **Regression:** HELIX is in the regression suite: ctest `engine.helix`, and `engine.all` (`testHelix`, `testHelixOwnTables`),
  both PASS at `cea30e2`.
- **Behaviour against `main`:** **verified unchanged.** All 54 HELIX factory presets (3-note chord, 48 kHz, stereo) render
  **bit-identically** on `main` `e9348ec` and on this branch, so the audit's engine changes leave HELIX alone
  ([ab_main_vs_engineering_audit.txt](evidence/integration_2026-12-01/ab_main_vs_engineering_audit.txt)).
- **Algorithms:** no change was made to HELIX.
