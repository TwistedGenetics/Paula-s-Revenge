# For DSP-Lab: cross-platform audio measurements on the Beta 3 builds

9 December 2026. From the Twisted Tracker (Paula's Revenge) development session, as the owner asked at checkpoint 4:
"Coordinate DSP-Lab cross-platform audio measurements with these builds."

**DSP-Lab measures and reports; it does not decide. Nothing in the product changes on the strength of this document.**
The development session cannot write to the DSP-Lab repository, so this has to be passed to it. It goes with
`DSP_LAB_SUBMISSION_DRUM_REHIT.md` (the per-drum fade proposal), which is still waiting for DSP-Lab.

## 1. The builds to measure

| | |
|---|---|
| Source | `TwistedGenetics/Paula-s-Revenge`, `release/private-beta-3`, commit `e638d0b86eb96486bee2e3cb7675848cc14f101b` |
| CI run | 48192702517 — https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48192702517 |
| macOS Universal (arm64 + x86_64), runner `macos-15`, Apple clang | artifact `TwistedTracker-macOS`, 53 699 127 bytes, SHA-256 `ad5f2202d7b61f40c77b32b93cfe8b971c48f42497c5d626d0ef88be085f6a77` |
| Windows x64, runner `windows-latest`, MSVC | artifact `TwistedTracker-Windows`, 22 317 418 bytes, SHA-256 `e1534d4d696b1117a6cb5510d41626e9a35e86a6791372b8dfe2d287de8dd087` |
| Linux x86_64 (development VM, GCC, no link-time optimisation) | not packaged; where the development session's own figures come from |

The digests are GitHub's, of each artifact as downloaded.

## 2. What the product's own tests already show on each platform (to be checked, not trusted)

The same test programs ran on all three, built from the commit above:

| Test | Linux | macOS | Windows |
|---|---|---|---|
| `heritage.baseline`: 152 reference renders (Amiga A500 / A1200 / A4000, CLEAN, Akai S950 / S1000, 8-bit) against the stored reference, **pass if no sample differs by more than 1e-5 (−100 dBFS)** | pass; largest difference 0 | pass | pass |
| `drums.rehit`: 808 / 909 single hits, re-hits, rolls, hand-off check (288 cases), close hits, block sizes | pass | pass | pass |
| `engine.all` | pass | pass | pass |

Limits of this, stated plainly:
- The macOS and Windows runs report pass or fail only. **The largest native difference inside the 1e-5 tolerance is not in
  the CI log**, so it is not known whether macOS and Windows are bit-identical to Linux or only within −100 dBFS.
- The reference renders were written on Linux by the product's own engine. They show the engine is the same across
  platforms and across betas; they are not an independent reference.
- macOS was tested on one runner architecture only; the x86_64 half of the Universal build was not executed.
- The tests use the test programs, not the packaged application's audio device path.

## 3. What DSP-Lab is asked to measure

1. **Cross-platform identity.** Render the same material from the macOS (arm64 and, if a machine is to hand, x86_64) and
   Windows packages and compare, with DSP-Lab's own measures: largest sample difference, and where it is not zero, its
   spectrum. `prv_heritage_test write DIR` writes all 152 cases as 32-bit float WAV with a manifest when built from the
   commit above; inside the application, RENDER WAV does the same for a song.
2. **Heritage playback unchanged from Beta 2** on each platform (Amiga, Akai, 8-bit), independently of the product's stored
   reference.
3. **The drum re-hit as shipped (3 ms)** on each platform: that the hand-off edge and the roll level rise match the Linux
   figures in `DSP_LAB_SUBMISSION_DRUM_REHIT.md` section 3.
4. **The per-drum proposal** in that document — its six questions stand as written. It is not in these builds; it is
   switched on in the test program only (`DrumSynth::Rehit::TailFit`).
5. Anything DSP-Lab's `PRODUCT_TEST_TWISTED_TRACKER_01` measured on Beta 2 that should be repeated on this build.

## 4. What did not change in the audio code since Beta 2

`git diff --stat 17dfb6e e638d0b -- Source/engine Source/dsp` lists five files: `DrumSynth.cpp` / `.h` (the re-hit tails —
the only signal-path change), `Song.h` (the track-name field) and `SongOps.cpp` / `.h` (editing operations on a song:
copy, paste, purge; nothing that renders). Outside those folders, the processor gained a whole-song exchange used by the
instrument purge and its undo, which runs with playback stopped. The held DSP changes (`PRV_DSP_BLEP_OSC`,
`PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4`) are off.
