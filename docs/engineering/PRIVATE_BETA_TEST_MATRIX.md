# Paula's Revenge — Private Beta 1: test matrix

Every requirement of the beta instruction (§§6–16) against its evidence. **Where** says what ran it: **CI** = GitHub-hosted macOS 15 and
Windows runners (no audio device); **VM** = the Linux cloud VM used for engineering (2 vCPUs, no audio device); **Owner** = the owner's
own computers and interfaces (not yet run). Nothing marked VM or CI is hardware evidence.

Status: **Pass** (automated, evidence linked) · **Owner** (needs the owner's hardware or ears) · **Partial** · **Not tested**.

## 1. Core user journeys (instruction §6)

Automated by `Tests/JourneyTest.cpp` (`beta.journeys`) on four genre projects, each a complete journey at the processor level. The
projects are built in code — the GUI itself is not driven by any test.

| # | Journey | Evidence | Where | Status |
|---|---|---|---|---|
| 1 | Install and launch | OWNER_TESTING_GUIDE §1 (CI builds and packages the app; launch is not tested headless) | Owner | Owner |
| 2 | Configure an audio interface | OWNER_TESTING_GUIDE §2 | Owner | Owner |
| 3 | Rate and buffer size | software: 4 rates × 5 buffer sizes, random 1–2048, live rate changes (§5 below); hardware: §2 of the guide | VM + Owner | Pass (software) / Owner |
| 4 | New project | each fixture built from an empty song | VM / CI | Pass |
| 5 | Import samples | `importSample` of the synthetic break and vocal WAVs | VM / CI | Pass |
| 6 | Create and edit patterns | 64- and 128-line blocks, 8 tracks, effect commands (9xx, E9x, swing, pitch slide) | VM / CI | Pass |
| 7 | Sequence multiple tracks | 8 tracks, song lists of 2–6 blocks | VM / CI | Pass |
| 8 | Built-in synths | REESE, SUB, CRAFTY, HELIX, 808, 909, PAD, ACID | VM / CI | Pass |
| 9 | CHOPPAGE | demo state, U / S commands (JUNGLE 170) | VM / CI | Pass |
| 10 | Mixer effects | Drive, Compressor, Filter, Delay, Reverb, Chorus; sends; ducking | VM / CI | Pass |
| 11 | Automation | filter automation lanes (JUNGLE, GARAGE) | VM / CI | Pass |
| 12 | Save | `saveSongFile` (the Save / Save As path) | VM / CI | Pass |
| 13 | Close | processor destroyed | VM / CI | Pass |
| 14 | Reopen | `loadSongFile` | VM / CI | Pass |
| 15 | Resume playback correctly | 8 s after reopening **bit-identical** to before closing, all four projects | VM / CI | Pass |
| 16 | Render | twice, byte-identical (OFFLINE_RENDER_VALIDATION) | VM / CI | Pass |
| 17 | Recover from autosave | two autosaves, two recovery copies offered, newest loads as the song | VM / CI | Pass |
| — | All 17 through the GUI | OWNER_TESTING_GUIDE §3–4 | Owner | Owner |

## 2. Genre projects (§7) — `Tests/data/beta_fixtures/` (synthetic material only; SHA256SUMS)

| Project | Exercises | Status |
|---|---|---|
| JUNGLE 170 | 170 BPM; synthetic stereo break with sample offsets (9xx) and retriggers (E9x); slice sequencing via CHOPPAGE; REESE; SUB; CRAFTY; Drive, Compressor, Filter, Delay inserts; filter automation; sends (parallel processing) | Pass |
| SPEED GARAGE 134 | 909; chopped vocal with pitch slide; HELIX (wavetable); SUB bassline; swing 62; delay and filter automation | Pass |
| DEEP HOUSE 122 | 808 four-on-the-floor; 128-line blocks; PAD chords on three tracks; SUB; CRAFTY lead; six-block arrangement; reverb send; side-chain duck; chorus; 99.9 s render | Pass |
| TECH HOUSE 126 | 909 kick / hat / clap; ACID rolling 16th bass with Filter + Drive; SUB; CRAFTY stabs; delay send; duck | Pass |
| MISSING PLUGINS | DEEP HOUSE with a missing VST3 instrument and a missing AU insert | Pass |
| Not covered | Drum & Bass beyond 170 BPM; real Amen-type breaks (copyrighted: not used); owner's own material | Owner |

## 3. Instruments (§8)

| Check | Evidence | Status |
|---|---|---|
| Pinned versions CRAFTY 0.25 `ab4ef0b`, CHOPPAGE 0.17.5 `16ec3b0`, HELIX 0.5.5 `00fa808` | `third_party/instruments.json`; `tools/verify_instruments.py` (copies identical to upstream) | Pass |
| Loading, independent instances, presets, MIDI timing, rates, state, reload, note release, memory safety | `instruments.integration` 25 / 25 (Release), 22 / 22 under ASan + UBSan and TSan | Pass |
| NEW-018 (arp timing at any block size) | C6b bit-identical at blocks 64 / 480 / 1024; audition package | Pass / Owner (audition) |
| Upstream's own tests on Paula's copies | Choppage `test_core` 176 / 176; Crafty `synth_test` 0 failures | Pass |

## 4. Project integrity (§10)

| Check | Evidence | Status |
|---|---|---|
| Save, Save As, repeated saves | journeys; FileTest | Pass |
| Failed save never loses the existing file (**NEW-019**, P0) | FileTest NEW-019: fault injected at pack / write / verify / replace | Pass |
| Autosave and recovery; interrupted autosave | FileTest autosave fault steps; ProcessorTest NEW-011 / -013; journeys | Pass |
| Interrupted write / cut-short file (**NEW-020**, P0) | FileTest NEW-020: 412 cut files, 0 open silently | Pass |
| Long samples (**NEW-021**, P0) | FileTest NEW-021; two 10-minute samples save (186 MB) and reopen sample-exact | Pass |
| Save verifies what reads back | sameShape in saveSongFile / writeAutosave | Pass |
| Missing samples | .prv files carry their samples, ROM tones, CHOPPAGE breaks and synth settings inside; an instrument with its sample removed: the rest plays | Pass |
| Missing plug-ins | §1 of PLUGIN_HOST_VALIDATION | Pass |
| Invalid files | empty, 3 bytes, noise, a WAV renamed, cut at 10 / 50 / 90 / 99.9 %, newer format: each refused with a reason or opened flagged incomplete, all < 10 ms; FileTest CRASH-001 fuzzing | Pass |
| Older projects | golden v37 frozen (COMPAT-001); one real owner project, **format v32**: opens, plays 10 s, saves, reopens byte-stable, plays identically. v1–v31, v33–v36: no files | Partial (NEW-014, P2) |
| Cross-platform | the same song writes byte-identical files on macOS, Windows, Linux (COMPAT-001 in CI) | Pass (format) / Owner (real exchange) |
| Backup handling | autosave keeps newest + previous; a failed Save keeps `.<name>.saving` | Pass |

## 5. Stress (§14)

| Check | Evidence | Where | Status |
|---|---|---|---|
| Rates 44.1 / 48 / 88.2 / 96 kHz × buffers 64 / 128 / 256 / 512 / 1024 | same level (−8.8 dBFS) at every combination, finite | VM / CI | Pass (software) |
| Variable block sizes | random 1–2048 every block | VM / CI | Pass |
| Sample-rate changes while playing | 44.1 → 96 → 48 → 88.2 → 44.1 → 96 on one processor | VM / CI | Pass |
| Repeated transport | 200 stop / play / jump; silent within 3 s (no stuck notes) | VM / CI | Pass |
| Repeated project loading | 20 loads while playing | VM / CI | Pass |
| Large samples | 2 × 10-minute stereo samples play, save, reopen | VM / CI | Pass |
| Multiple simultaneous instruments | up to 8 tracks with 4–5 synths + CHOPPAGE | VM / CI | Pass |
| Rapid parameter changes | ~20 edits/s for 60 minutes (soak) | VM | Pass |
| Physical devices | — | Owner | Owner |

## 6. Real time and stability (§9, §14)

| Check | Evidence | Status |
|---|---|---|
| PR-AUD-001 measured with representative editing | REALTIME_SAFETY_REPORT | Pass (VM); P2 proposed |
| ≥ 1-hour soak | LONG_DURATION_STABILITY_REPORT: 60 min at `46b73ab`; 60 min on the release candidate | Pass (VM) |
| 4-hour soak | not run (the VM session's limits; see the stability report) | Not tested |
| MIDI load and queue overflow | 1.8 M MIDI input events in 10 min (8 a block): no fault, no extra lock waits; plug-in instrument queues dropped 0 (they carried only the pattern's notes — the input went to the sample instrument). Overflow behaviour: PR-AUD-009 / -033 tests | Pass (partial coverage) |
| Audio-thread allocations | RT-SWEEP: 0 after warm-up | Pass |

## 7. Regression (§14)

| Suite | Result | Where |
|---|---|---|
| `ctest` (13 tests: lab.smoke, lab.calibrate, lab.gate, files.robustness, app.processor, instruments.integration, beta.journeys, engine.all, engine.helix, engine.tg101, engine.ring, engine.studio, engine.audit) | 13 / 13 at `f80e4b4` (`evidence/beta_2026-12-01/ctest_full.log`) | VM |
| Engine tests on macOS and Windows (files.robustness, app.processor, instruments.integration, beta.journeys, engine.all) | 5 / 5 on each at `a9ab385` (run 46693060009); earlier pushes `46b73ab`, `74c4a91`, `44643d4`, `d07652b` failed to build the soak harness — fixed in `a9ab385` | CI |
| DSP-Lab validate-lab | 65 / 65 | VM |
| Failed logs | kept: `new020_before.txt`, `new021_before.txt`, and earlier evidence | — |

## 8. Platforms and packages (§15, §16)

| Item | Status |
|---|---|
| macOS Universal (arm64 + x86_64) `.app`, zip | CI artifact on the release branch |
| Windows x64, zip (static C++ runtime) | CI artifact on the release branch |
| ASIO | included in the candidate build (SDK downloaded in run 46693060009) |
| Signing | macOS ad-hoc, not notarised; Windows unsigned |
| Apple Silicon / Intel / Windows on real machines | Owner |
