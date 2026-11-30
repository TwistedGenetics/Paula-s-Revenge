# Headless testing: what Paula's Revenge offers today

An inventory of the interfaces that run Paula's Revenge's audio code without a window, for planning DSP-Lab M3
integration. It describes what exists on `engineering-audit` (2026-11-30). Nothing here is a new interface: the
proposal is in [DSPLAB_M3_PROPOSAL.md](DSPLAB_M3_PROPOSAL.md).

## 1. The programs

Built by CMake when `PRV_BUILD_TESTS=ON` (the default). CI builds and runs them on macOS 15 and Windows (label `engine`).
They are not part of the app bundle.

| Program | Source | What it drives | How it is run |
|---|---|---|---|
| `prv_dsp_lab` | `Tests/DspLab.cpp` | Built-in synths and effects as single objects (`createBuiltinSynth`, `makeEffect`), the 4x / 2x oversamplers | `prv_dsp_lab <mode> <out-folder>` |
| `tools/dsplab/dsplab.py` | Python 3, NumPy, SciPy | Analysis of `prv_dsp_lab`'s output; never runs Paula code | `calibrate`, `analyze DIR OUT`, `compare A B`, `gate LAB_BIN DIR` |
| `prv_engine_test` | `Tests/EngineTest.cpp` | The engine (`prv::Player`, mixer, synth rack) with no JUCE audio device | All tests, or one group with `PRV_ONLY=<group>` |
| `prv_processor_test` | `Tests/ProcessorTest.cpp` | The real `PaulaProcessor` (the app's audio processor, no window), through `processBlock` | No arguments; see environment below |
| `prv_file_test` | `Tests/FileTest.cpp` | Song file reading and writing, the autosave writer | No arguments; see environment below |

### `prv_dsp_lab` modes

| Mode | Subjects | Rates | Block size | Output |
|---|---|---|---|---|
| `spectra` | 10 tonal synths (not the drums or GRANULAR), default patch; notes 36 / 60 / 84 (+108 with `PRV_LAB_STATIC=1`), velocity 100, 0.25 s skipped then 0.5 s | 44.1, 48, 96, 192, 384 kHz | 256 | `spec_<SYNTH>_<note>_<rate>.f32`, one row each in `spectra.jsonl` |
| `fxspectra` (not in `all`) | every built-in effect at its defaults, 0.5 amplitude sine at 1046.5 and 2637 Hz | the same five | 256 | `spec_FX_<id>_<note>_<rate>.f32`, rows `FX:<id>` in `spectra.jsonl` |
| `oversample` | 4x synth FIR, 4x round trip, 2x effect FIR | n/a | n/a | `os4_taps.f32`, `os4_roundtrip_impulse.f32`, `os2_roundtrip_impulse.f32`, JSON |
| `latency` | every built-in effect, defaults and MIX 0 | 48 kHz | 256 | JSON: impulse position vs `latency()` |
| `rt` | every synth and effect | 48 kHz | 128 (50 warm-up + 1500) | JSON: allocations, block-time percentiles against the 2667 us deadline |
| `numeric` | every effect, NaN / +Inf / 1e30 / denormal input | 48 kHz | 256 | JSON: non-finite output, recovery |
| `blocks` | every synth | 48 kHz | 1, 7, 64, 480 compared with 512 | JSON: max abs difference (bit-exact expected) |
| `events` | every synth, 64 and 1500 note-ons in one block | 48 kHz | 512 | JSON: allocations, level after 4 s (stuck notes) |
| `all` | all but `fxspectra` | | | |

Every run writes `build.json` (compiler, architecture, release or debug, and `PRV_COMMIT` if set).

### `prv_engine_test` groups used for rendering

| `PRV_ONLY=` | What it writes (to `PRV_DIR`) |
|---|---|
| `renderwav` | SUB, ACID and REESE through a whole `Player`, as RENDER WAV does it (default options: A500, 8-bit; `PRV_CLEAN=1` for the CLEAN model, `PRV_MIX=1` to force the mixer path), 4096-sample blocks, 4 s at 48 kHz: `<NAME>_render.f32` |
| `chain` | the same three synths held at notes 36 and 48: straight from the synth, and through a `Player` (`<NAME>_<note>_synth.f32` / `_player.f32`); `PRV_SR` sets the rate |
| `alias` | every SUB, REESE and ACID preset, held notes, for spectra |
| `helix`, `tg101`, `ring`, `studio`, `audit` | test groups only (pass or fail), no audio written |

### Environment switches

| Variable | Program | Effect |
|---|---|---|
| `PRV_LAB_STATIC=1` | `prv_dsp_lab spectra` | static patches: detune, drift, noise, LFOs, effects and envelope sweeps off by parameter name, unison 1, PAD's first layer only |
| `PRV_COMMIT` | `prv_dsp_lab` | recorded in `build.json` |
| `PRV_ONLY`, `PRV_DIR`, `PRV_SR`, `PRV_CLEAN`, `PRV_MIX` | `prv_engine_test` | above |
| `PRV_RT_SECONDS` (default 30) | `prv_processor_test` | length of the whole-processor real-time sweep |
| `PRV_TRACE_ALLOC=1` | `prv_processor_test` (Linux) | keeps the call stacks of the first 8 audio-thread allocations (for `addr2line`) |
| `PRV_STRESS_MS`, `PRV_STRESS_RACE=1` | `prv_processor_test` | the song-copy race test's length; a planted race to prove ThreadSanitizer detects one |
| `PRV_FUZZ_ROUNDS` (default 400) | `prv_file_test` | damaged-file rounds |
| `PRV_WRITE_GOLDEN=1` | `prv_file_test` | rewrites `Tests/data/golden_v37.prv` (only when the format version changes, with review) |

### Held DSP build switches (branch `engineering/dsp-held` only)

`-DPRV_DSP_BLEP_OSC=ON|OFF`, `-DPRV_DSP_CRAFTY_SRC=ON|OFF`, `-DPRV_DSP_DRIVE_OS4=ON|OFF` (CMake options, default ON there).
With all three OFF the build is bit-identical to reference commit `854caa0`. Details: `docs/engineering/DSP_HELD.md` on
that branch. They do not exist on `engineering-audit` or `main`.

## 2. The code interfaces the programs use

**A synth on its own** (`Source/engine/PluginSynth.h`, `BuiltinSynths.h`):

- `makeBuiltin (Instrument&, key)` makes an instrument of one of 13 built-ins: `SYN:SUB`, `SYN:REESE`, `SYN:RAVE`,
  `SYN:ROM`, `SYN:MORPH`, `SYN:ACID`, `SYN:TG101`, `SYN:HELIX`, `SYN:CRAFTY`, `SYN:PAD`, `SYN:808`, `SYN:909`,
  `SYN:GRAIN`. CHOPPAGE (`BUILTIN:CHOPPAGE`) is hosted like a plug-in, through `PluginHost`, not through this path.
- `createBuiltinSynth (instrument, sampleRate)`, then `prepare (sampleRate, maxBlock)` (may allocate), `update (instrument)`.
  HELIX builds its tables on a worker: `waitTables()` before rendering for repeatable output.
- Events, each with a sample offset inside the next `render` call: `noteOn (midiNote, velocity, offset)`,
  `noteOff (midiNote, offset)`, `pitchBend (0..16383, offset)`, `controller (cc, value, offset)`.
- `render (left, right, numSamples)` replaces the buffers; `latency()` reports the output delay in samples.

**Parameters**: `builtinParams (key)` lists each control (name, section, unit, kind, min, max, choices);
`builtinDefaults (key)`, `readBuiltinState (instrument)` and `writeBuiltinState (instrument, values)` read and set them
all as one vector of floats in that order. Values are in each control's own units (min..max), not normalised.

**Presets**: per synth, `<synth>Preset (i)` returns the vector and `<synth>PresetName (i)` its name: SUB, REESE, ACID,
MORPH, PAD, GRANULAR 10 each; TG101 14; DRUM 4; CRAFTY and HELIX their own lists; RAVE by type (`ravePreset (type)`).

**An effect**: `makeEffect` / `initFxSlot (slot, type)`; 26 built-in types (`FxType`, numbers stored in songs); 12
parameters `FxSlot::p[0..11]`, all 0..1; `fxParams (type)` names them and `fxParamText` shows their values.

**A whole song** (`Source/engine/Player.h`, `Source/SongFile.h`):

- `readSong` / `loadSongFile` read a `.prv` (format v37; versions 1-37 read), and MMD0 / MOD imports.
- `Player`: `setSampleRate`, `synths().factory` (`createBuiltinSynth` for built-ins), `synths().syncNow`,
  `synths().prepare (rate, MixerEngine::kMaxBlock)` (512), `setSong`, `mixer().syncEffectsNow`, `playSong (pos, line)` /
  `playBlock (block, line)`, `render (L, R, n)`. Notes come from the song's cells (tracker note 1 = MIDI 24), or live
  with `jamNoteOn / jamNoteOff`.
- `PaulaOptions`: the output model (A500, A1200, A4000, CLEAN, S950, S1000), `zeroOrderHold` (STEPPED), `eightBit`.
- `renderSongToWav (song, options, rate, file, ...)`: the app's RENDER WAV / STEMS - 24-bit stereo WAV, any rate,
  optionally one WAV per track, send and master.

**The whole app's audio path** (`Source/PluginProcessor.h`): `PaulaProcessor` (`prepareToPlay (rate, block)`,
`processBlock (AudioBuffer, MidiBuffer)` with MIDI at sample offsets, `replaceSong`, `withLock`, `jamInstrument`,
`monitorInput`). This is what `prv_processor_test` drives; it needs JUCE's message manager but no window or device.

## 3. Rates, blocks and formats

- **Sample rates**: the engine takes any rate (`setSampleRate`). Measured routinely at 44.1, 48, 96, 192 and 384 kHz in the
  lab; the processor and file tests run at 48 kHz.
- **Block sizes**: any size from 1. The engine renders in pieces of at most 512 (`MixerEngine::kMaxBlock`); the processor
  splits a host block larger than it was prepared for (PR-AUD-002). Output is bit-identical across block sizes 1, 7, 64,
  480 and 512 (`blocks` mode).
- **Output formats**: raw little-endian float32, planar (all of L, then all of R), with a JSON-lines manifest
  (`spectra.jsonl`) and JSON results; `renderSongToWav` writes 24-bit WAV. `dsplab.py analyze` writes `results.json` and
  `REPORT.md`.

## 4. What is missing for an outside lab

1. **No command that renders an arbitrary song or preset**: the render groups have their subjects compiled in (three
   synths, default patches). A lab cannot hand Paula a `.prv`, a preset number or a parameter set and get audio back.
2. **No machine-readable description** of the subjects: the parameter lists, preset names and effect parameters exist as
   C++ calls, not as a file a lab can read.
3. **No event-list input**: notes, controllers and automation are written into each test in C++.
4. **`build.json` doesn't record the DSP switches** (the held branch's `PRV_DSP_*`) or the git commit unless `PRV_COMMIT`
   is passed.
5. **Formats**: raw `.f32` needs the manifest to be read; there is no WAV (32-bit float) option for lab use.
6. **Linux is not in CI**: the audio-thread lock and C-allocator counts in `prv_processor_test` (glibc only) run locally,
   not on every push.
