# Heritage DSP protection policy — Paula's Revenge

**Mandatory.** Issued by the owner (Twisted Genetics) on 1 December 2026. This document records the policy, applies it to Paula's code
and findings, and **proposes** the validation profiles and classifications for independent engineering review. Nothing in Paula's
heritage playback was changed to write it.

DSP-Lab is a measurement and validation framework, not an automatic cleaning or optimisation system. Measurable aliasing,
quantisation noise, nonlinear distortion, imaging, limited bandwidth or interpolation artefacts are **not** defects by themselves.
Historical authenticity and musical character take precedence over conventional digital cleanliness for heritage DSP.

## 1. Protected implementations

| Engine | Where | What it does today (the approved behaviour) | Status of its historical accuracy |
|---|---|---|---|
| **8-bit playback (Amiga Paula)** — A500, A1200, A4000, CLEAN | `Source/engine/Player.*` (`PaulaOptions`) | STEPPED: Paula's staircase (drawn as band-limited steps: `usesBlep`); 8-BIT: sample data quantised to 8 bits; volume changes snapped to Paula's 55.4 kHz grid below volume 64; each model's output filter (first-order sections from analogue prototypes, "the measured Amiga output responses" in the code's words); the LED filter; 8CH GRIT (tracks paired the OctaMED 8-channel way) | **Character model**: the code cites measured responses, but no measurement source or hardware recording is filed with it — not yet a verified hardware reproduction |
| **Akai-style playback** — S950, S1000 | `Source/engine/Player.*` | S950: stepped playback, 12-bit (4 bits dropped); S1000: interpolated, 16-bit; each model's output stage | **Character model** (same reason) |
| Associated vintage characteristics | CRUNCH (`Crunch.cpp`), the Amiga sample-rate convention, the recorder's Amiga mode | as implemented | character models |

**Extended by the policy** to vintage hardware emulations and character processors: the 808 / 909 drum synths, TG101, ACID, RAVE,
CRAFTY (the FM-1's engine and its fixed-rate operation), CHOPPAGE (its slice playback, distortion, Akaizer), the BBD, DUB, tape and
other character effects. These are validated under profile 4 (and HS where they model a sampler) — their character is protected too.

## 2. Validation profiles (proposed)

| | 1. Reference / High fidelity | 2. Heritage / 8-bit | 3. Heritage / Vintage sampler | 4. Creative / Character DSP |
|---|---|---|---|---|
| Applies to | mixer, EQ, dynamics, metering, limiter, oversampling infrastructure, modern synths (HELIX), offline render, file I/O | the Amiga Paula models and their options | S950 / S1000; ROM-4; CHOPPAGE slice playback and Akaizer | character synths and effects (ACID, TG101, RAVE, MORPH, REESE, SUB, PAD, GRAIN, CRAFTY, 808 / 909, drive, filters, BBD, DUB, tape, shimmer, grain FX, flanger, phaser, rotary…) |
| Measurement objective | conventional fidelity: THD+N, aliasing, noise, response flatness, transparency | **characterisation**: the staircase, quantisation, imaging and the filter models, as they are | characterisation: bit depth, stepping / interpolation, imaging, response | characterisation of the intended character, plus stability |
| Reference behaviour | the accepted modern-DSP targets (DSP-Lab, within its validated scope) | **the current approved renders** (`Tests/data/heritage_reference/`), later also hardware recordings / published measurements where obtained | same | the current approved behaviour (renders to be added per engine, §4) |
| Acceptance criteria | profile-1 thresholds (DSP-Lab, to be set per measurement and reviewed) | **unchanged from the reference** (ctest `heritage.baseline`, bit-exact within −100 dBFS); plus the genuine-defect criteria (§5) | same as profile 2 | unchanged from its reference unless an owner-approved change; plus the genuine-defect criteria |
| Permitted characteristics | none of the listed artefacts beyond the targets | aliasing, imaging, 8-bit quantisation noise, the stepped response, the model filters' roll-off and colour, the LED filter, 8CH GRIT's summing | 12-bit quantisation (S950), its stepping, imaging, the output stage's colour; S1000's interpolation artefacts | any intended nonlinearity, aliasing, foldback, saturation, feedback above unity, approximate maths, reduced resolution |
| Not permitted (genuine defects, §5) | crashes, corruption, non-finite output, uncontrolled levels, dropouts, accidental discontinuities, wrong state restoration, deviation from the documented model | same | same | same |

Modern high-fidelity thresholds are **not** applied to profiles 2–4. A heritage engine may show substantial intentional aliasing and still
meet its acceptance criteria. Paula's own DSP gate (`tools/dsplab/dsplab.py gate`, ctest `lab.gate`) was checked: it enforces only
reliability (no allocation in the audio thread, no stuck notes, block-size consistency, latency reporting) — **no fidelity threshold is
applied to any engine**; its aliasing figures are reported as characterisation only.

## 3. Classification of findings

Every DSP-related finding now carries a proposed class and profile in the register (column *DSP policy (proposed)* in
[ENGINEERING_ISSUE_REGISTER.md](ENGINEERING_ISSUE_REGISTER.md)): 61 items — confirmed engineering defect 6, potential engineering defect 22,
intentional DSP characteristic 9, unverified emulation characteristic 10, optional improvement 11, measurement limitation 3; historically
documented hardware characteristic 0 (none can be claimed until sources are filed). Items classed intentional, unverified-emulation or
optional are **not** in the correction backlog. The classes are a proposal for the reviewer; no item's status was changed.

**No finding concerns the protected Amiga / Akai playback engines themselves.**

## 4. Reference evidence

- **Immutable reference renders:** `Tests/data/heritage_reference/` — 152 cases: A500 (default, LED, 16-bit, interpolated), A1200, A4000,
  CLEAN (default and interpolated 16-bit), S950, S1000; signals: a 32-sample chip cycle, a full-scale sine, a −40 dBFS sine, a log sweep,
  pulses; notes C-2 / C-3 / C-4; plus 8CH GRIT pairs. Written by `prv_heritage_test write`; **rendered identically by `main` (e9348ec) and
  `engineering-audit`** — the approved behaviour is the one already in the owner's hands. ctest `heritage.baseline` fails on any change,
  including one that would measure "cleaner" (shown: a 0.1 % change to one render is caught, −66.7 dBFS).
- **Characterisation:** [HERITAGE_REFERENCE_MEASUREMENTS.md](HERITAGE_REFERENCE_MEASUREMENTS.md) (`tools/heritage_measure.py`): level,
  THD, non-harmonic energy and energy above 20 kHz for every sine case; pulse-train line levels for every model. Description only.
- **Not yet:** comparison with original hardware recordings, published measurements or service documentation. Until such evidence is
  filed, the engines are described as **character models**, not verified hardware reproductions. Reference renders for the extended
  engines (profile 4) are still to be made, engine by engine.

## 5. Genuine defects stay in scope

Not protected: crashes, memory corruption, project corruption, non-finite output, uncontrolled levels, unintended dropouts, accidental
discontinuities, incorrect state restoration, unintended deviations from the documented model. Reliability corrections must preserve the
character — for the protected engines, `heritage.baseline` now proves it on every build.

## 6. Retrospective check of the work already done

- **No commit on `engineering-audit` or `release/private-beta-1` changed the protected playback.** The changes to `Player.*` since
  `main` are latency counting (PR-AUD-008), the song position for plug-ins and instruments (PR-AUD-019 / -022 / -028, PR-DSP-027) and stem
  alignment (PR-AUD-024); `Recorder.cpp` changed only for its lock (PR-AUD-017). The reference renders confirm it (identical on `main`).
- **The three held DSP changes are optional improvements that the policy forbids applying automatically:** `PRV_DSP_BLEP_OSC` (band-limited
  oscillators, NEW-007), `PRV_DSP_CRAFTY_SRC` (replaces CRAFTY's resampling, PR-DSP-026), `PRV_DSP_DRIVE_OS4` (oversampling, PR-DSP-009).
  They remain **off and held**; each needs engineering justification and the owner's approval, per engine.
- **Corrections that changed the sound of character instruments** (PR-DSP-034, -039, -042, -043 upstream in CHOPPAGE / CRAFTY; NEW-018 /
  PR-AUD-026 timing) were genuine defects (timing, clipping, a neighbouring slice leaking into a slice) and are in the owner's audition
  (OWNER_AUDITION_REQUIREMENTS §A–B). Under this policy that audition is the owner's confirmation that no intended character was lost.

## 7. Governance

- Do not modify the heritage playback algorithms under this policy alone; no intentional characteristic is removed without the owner's
  approval. Any change that moves `heritage.baseline` needs: the engineering justification, the measurement before / after under the right
  profile, the reviewer's agreement and the owner's approval; then the reference is re-written in the same commit, with the approval cited.
- **DSP-Lab** (separate repository, separate authorisation; not modified from Paula sessions): M2.3 and later milestones are to support
  characterisation independently of pass / fail, with profile-specific acceptance. This requirement is recorded here for the DSP-Lab
  workstream; DSP-Lab's own documents are changed only under its own authorisation.
- Next steps, for review: (1) accept or amend the four profiles and the 61 classifications; (2) reference renders for the profile-4
  engines; (3) obtain hardware references (Amiga 500 / 1200 recordings, S950 / S1000 recordings or published measurements) if the owner
  wants the engines described as reproductions rather than character models.
