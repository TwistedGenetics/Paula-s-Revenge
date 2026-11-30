# Proposal: Paula's Revenge for DSP-Lab M3 integration

Status: **proposal only, for review.** Nothing here is implemented, and no other repository is changed. It waits for DSP-Lab M2 to be
accepted and for M3 to be authorised. DSP-Lab's own interfaces are not assumed. Where the proposal needs something from DSP-Lab,
it is listed as a question (section 6).

What exists today is in [HEADLESS_TESTING.md](HEADLESS_TESTING.md).

## 1. Aim

DSP-Lab measures Paula's Revenge's audio from outside, with its own analysis. Paula's code never grades itself. Four things
are needed for that:

- Paula has to render any subject DSP-Lab names:
  - a built-in synth with a preset or a parameter set;
  - an effect with its parameters;
  - a whole song;
  - the held DSP changes switched on or off.
- The render has to use the rate, block size, events and length DSP-Lab chooses.
- The output has to be in a format DSP-Lab reads without Paula's help.
- Every result has to say exactly which code produced it.

## 2. Principle: a file contract, not a code dependency

The two repositories share **files**, and no source code:

- **Paula's side:** a render program in Paula's own repository, `prv_render`. It reads a job file and writes audio and a
  manifest.
- **DSP-Lab's side:** DSP-Lab writes the job files and reads the outputs.
- **Versioning:** the contract is versioned (`"schema": 1`), and either side can be tested alone against fixture files.
- **Separate builds:** neither build depends on the other's source.
- **Measuring held changes:** DSP-Lab measures the held changes by running Paula's binaries built with the
  `PRV_DSP_*` switches. It never patches Paula's source.

## 3. Proposed `prv_render` (Paula's repository)

This is a new console program next to `prv_dsp_lab`, built from the same engine library. It has three commands.

### `prv_render describe OUT.json`

It writes a machine-readable list of everything that can be rendered:

- the 13 built-in synths, each with:
  - its parameters (name, unit, min, max, default, choices), from `builtinParams`;
  - its presets, by number and name;
- the 26 built-in effects, each with its 12 parameters (names, defaults), from `fxParams` / `initFxSlot`;
- the output models (`PaulaOptions`);
- the build: version, git commit, compiler, architecture, and the `PRV_DSP_*` switches.

### `prv_render run JOB.json OUTDIR`

It renders one job. The subject is one of these:

- a synth: a key, plus a preset number or a full parameter vector;
- an effect: a type and its 12 parameters, with an input signal DSP-Lab supplies as `.f32` or WAV;
- a song: a `.prv` file, with a start position and an output model.

The other settings are:

- the sample rate;
- the block size: fixed, or a seeded random size between bounds;
- the length;
- an event list.

The event list is a list of `{"at": sample, "type": "on|off|bend|cc|param", ...}` items. `param` changes a synth or effect
parameter at a sample position, which gives automation tests.

It writes:

- `out.f32` or `out.wav` (32-bit float), either planar or interleaved, as asked;
- `manifest.json`, holding:
  - the job, copied in;
  - the `describe` build block;
  - `latency()` as reported;
  - the frame count;
  - a SHA-256 of the audio.

### `prv_render selftest`

It renders the contract's fixture jobs and checks their hashes, on the same build. This proves the program is
deterministic. It runs in CI.

Behaviour that holds for every command:

- Output is deterministic: fixed seeds, no wall-clock values in the audio, and the same bits at any block size. The
  `blocks` mode shows this already holds.
- A job that cannot be done is refused with exit status 2 and a message, never half-rendered. Examples: an unknown key,
  or a parameter out of range.

## 4. Steps, each with its own review checkpoint

| Step | Work | Repository | Acceptance evidence |
|---|---|---|---|
| P1 | Schema v1 (job, manifest, describe) written as JSON Schema files plus examples; reviewed before any code | Paula (docs) | Reviewed schema |
| P2 | `prv_render describe` and `run` for synths and effects; fixture jobs; `selftest` in CI (macOS, Windows) | Paula | Fixture hashes stable across block sizes; the outputs equal `prv_dsp_lab`'s for the same subjects (bit-exact) |
| P3 | Song jobs: `.prv` in, whole-mix and per-stem output (the RENDER WAV path) | Paula | The output equals the app's RENDER WAV for a test song |
| P4 | Held-change builds: CI on `engineering/dsp-held` builds `prv_render` for every on/off combination (8) and publishes them as CI artefacts | Paula | Each binary's `describe` names its switches; the all-off build is bit-identical to `854caa0` |
| P5 | DSP-Lab consumes the artefacts | DSP-Lab (by its own developer) | DSP-Lab's own acceptance |

P1 to P4 are entirely inside Paula's Revenge. P5 belongs to DSP-Lab's developer and is listed here only so the hand-over is
clear.

## 5. What this proposal does not change

- **Sound and features:** no DSP, preset or project-format change, and the app is unaffected (`prv_render` is a test-tree
  program like `prv_dsp_lab`).
- **Branches:** the three held changes stay on `engineering/dsp-held`. `engineering-audit` and `main` keep reference
  commit `854caa0`.
- **Existing programs:** `prv_dsp_lab` and `dsplab.py` stay as they are. They are Paula's own regression lab.

## 6. Questions for DSP-Lab and the reviewer

1. Which audio format does DSP-Lab want: 32-bit float WAV, raw `.f32` with a manifest, or both?
2. How will DSP-Lab obtain Paula's binaries? Proposed: CI artefacts per commit, downloaded by DSP-Lab, with no source
   checkout.
3. Which rates and block sizes are in M3's test matrix? Today's lab uses 44.1, 48, 96, 192 and 384 kHz, and blocks of 1 to 512.
4. Should `param` events change parameters per sample (the way automation is smoothed in the app) or only at block
   boundaries?
5. Does M3 need the whole-processor path (`PaulaProcessor`, live MIDI, hosted plug-ins), or is the engine path (`Player`)
   enough? The engine path is simpler and has no JUCE message thread.
