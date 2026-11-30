# Held DSP modifications (branch `engineering/dsp-held`)

Three DSP algorithm changes made in the engineering audit's G4 stage are held on this branch. By owner decision
(2026-11-30) they are **not** merged into `main` or into `engineering-audit`. They will be evaluated with DSP-Lab once
DSP-Lab M2 has been independently accepted and M3 integration begins. Until then no further major DSP algorithm
changes are made to Paula's Revenge.

Status of each one: **implemented and measured with Paula's own lab (`prv_dsp_lab`), held, not accepted.** Nothing
here is an engineering acceptance: the numbers below are the implementer's measurements, for DSP-Lab to check
independently.

## Reference commits

| | Commit | What it is |
|---|---|---|
| **Reference for comparison** | **`854caa0ba2a951500307438c4ecaa8b732f043e8`** on `engineering-audit` ("Audit: hold three DSP changes (engineering/dsp-held); reference implementations restored") | The audit branch with all three changes taken back out: everything else in the audit (reliability, real-time safety, timing and latency fixes; lab tooling) is the same as here |
| Held branch base | `2b594c20b1fac12f3e5ad4e77e47dfb325616926` | The audit branch as it was with all three changes in (CI run 46475646630: macOS and Windows engine tests passed) |
| Audit snapshot | `e9348ec` | The code the 121-item audit was made against |

**Independent evaluation without a second branch:** each change has its own CMake option, so the same build tree can be
measured with one change on and the others off. With all three off, the engine's DSP is the reference
implementation (this was checked by rendering, see "Equivalence" below).

```sh
cmake -B build-ref  -DPRV_DSP_BLEP_OSC=OFF -DPRV_DSP_CRAFTY_SRC=OFF -DPRV_DSP_DRIVE_OS4=OFF   # = the reference DSP
cmake -B build-blep -DPRV_DSP_BLEP_OSC=ON  -DPRV_DSP_CRAFTY_SRC=OFF -DPRV_DSP_DRIVE_OS4=OFF   # NEW-007 alone
cmake -B build-src  -DPRV_DSP_BLEP_OSC=OFF -DPRV_DSP_CRAFTY_SRC=ON  -DPRV_DSP_DRIVE_OS4=OFF   # DSP-026 alone
cmake -B build-drv  -DPRV_DSP_BLEP_OSC=OFF -DPRV_DSP_CRAFTY_SRC=OFF -DPRV_DSP_DRIVE_OS4=ON    # DSP-009 alone
cmake -B build-all                                                                            # all three (the default here)
```

The options become the compile definitions `PRV_DSP_BLEP_OSC`, `PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4` (0 or 1) on
`prv_engine` (see `Source/engine/DspHeld.h`). The tests that check a held change skip themselves, saying so, when it
is built off.

---

## 1. NEW-007: band-limited-step oscillators (MORPH, PAD, ACID, TG101)

**Option:** `PRV_DSP_BLEP_OSC`. **Register:** NEW-007 (found by the G4 static-patch measurements).

**What changes.** The saws and pulses of MORPH and PAD (at the song's rate) and of ACID and TG101 (at their 4x rate)
used a 2-point polyBLEP. With the option on, each jump is the minimum-phase band-limited step that Paula's own Amiga
output already uses (`BlepTable`), added through a small per-oscillator ring (`BlepRing`, phases interpolated), and
each saw's ramp is lowered by the step's mean delay so the saw averages zero. ACID's sub square and TG101's sub pulse
are built the same way. Triangle, sine, organ, noise and sample oscillators are unchanged.

**Intended benefits (measured, Paula lab).**
- Folded harmonics on a high C (note 84) at 48 kHz, static patch: MORPH -47 -> -114 dBc, PAD -65 -> < -120, ACID -49 ->
  < -120, TG101 -62 -> < -120 (note 108: -53 -> < -120). Engine test `testAuditBandLimited`: -105 to -137 dBc against
  -40 dBc for the old polyBLEP saw.
- Top octave no longer dulled by the polyBLEP (observed in the Helix port against a 16x reference; not yet re-measured
  for these four synths).

**Potential disadvantages.**
- Sound: slightly brighter top octave and slightly higher peaks; any preset whose character relied on the polyBLEP's
  softening changes a little. Levels at low notes unchanged within measurement.
- CPU: within run-to-run noise in the lab (PAD possibly about +10 %). The cost grows with pitch (one 64-tap add per
  wrap) and with unison (PAD has up to 7 copies per layer).
- Memory: one 64-float ring per oscillator (PAD: 7 per layer per voice) and one `BlepTable` per synth instance
  (about 64 KB), built in `prepare` on a new rate (a few ms, message thread).
- A minimum-phase step lands about 3 samples after the jump: harmonic phases near the jump differ from the polyBLEP's
  (inaudible in itself; it matters to waveform-shape comparisons, not to spectra).

**Files.** `Source/engine/Blep.h`, `Blep.cpp` (`BlepRing`, `blepSawAt`, `BlepTable::meanArea`), `MorphSynth.cpp/.h`,
`PadSynth.cpp/.h`, `AcidSynth.cpp/.h`, `Tg101Synth.cpp/.h`, `DspHeld.h`; test `Tests/EngineTest.cpp`
`testAuditBandLimited`; lab `Tests/DspLab.cpp` (`PRV_LAB_STATIC`).

**Evidence.** `docs/engineering/evidence/g4_oscillators_before_after.txt` (including the DC follow-up).

**Required DSP-Lab measurements (M3).**
- Alias identification (DSP-Lab M2.5 / REQ-003) on held notes across the keyboard, every oscillator shape, at 44.1, 48
  and 96 kHz, option on vs off.
- Magnitude response of the oscillator spectra against an analytic band-limited reference (harmonic amplitudes, top
  octave), to quantify the brightness change.
- DC and low-frequency content per shape (mean of a held note; the saw-ramp correction).
- Level and crest factor per factory preset, on vs off (presets must not change level).
- CPU per voice and per preset at the highest notes and full unison (PAD).
- Listening comparison by the owner (character).

---

## 2. DSP-026: CRAFTY through Crafty's band-limited rate converter

**Option:** `PRV_DSP_CRAFTY_SRC`. **Register:** PR-DSP-026.

**What changes.** CRAFTY's core runs at the FM-1's 44.1 kHz. It was brought to the song's rate with a 4-point
Hermite. With the option on it goes through Crafty Synth's `cr_src` (from Crafty Synth 0.24, vendored in
`third_party/crafty/host/cr_src.c`): a 64-tap Kaiser-windowed sinc with 256 interpolated phases. At exactly 44.1 kHz
it passes the frames through with the same delay. CRAFTY then reports the converter's delay through `latency()`.

**Intended benefits (measured).**
- Converter alone (Crafty `tests/host/src_test.c`), 48 kHz: every other component -106.7 to -113 dBc for tones 1 to
  18 kHz, where the Hermite left -92 / -47 / -27 / -14 / -8 dBc; flat to 18 kHz (the Hermite was -1.65 dB at 15 kHz,
  -3.1 dB at 18 kHz).
- Paula lab spectra, CRAFTY default patch at 48 kHz: note 60 -42.6 -> -96.3 dBc, note 84 -35.2 -> -105.7 dBc.
- Closer to the FM-1 itself, which plays the core at 44.1 kHz directly.

**Potential disadvantages.**
- Latency: 34 samples at 48 kHz (0.7 ms; 32 at 44.1 kHz), reported, so the mixer delays the other tracks to match. The
  Hermite's own delay (about 1.5 core frames) was never reported.
- CPU: lab rt mean 13.5-15 us -> 29-41 us per 128 samples (deadline 2667 us).
- Sound: brighter top octave than the Hermite gave (by up to 3 dB at 18 kHz).
- Onset timing measured by a first-sound threshold is blurred by the filter's pre-ringing (spread 10 samples at
  48 kHz against 3 at 44.1 kHz in `testAuditCraftyTiming`; the event placement code is the same).
- Table build 1.5 ms per instance, in `prepare` on a new rate.

**Files.** `Source/engine/CraftySynth.cpp/.h`, `CMakeLists.txt` (`third_party/crafty/host/cr_src.c` in
`crafty_core`), `DspHeld.h`; test `Tests/EngineTest.cpp` `testAuditCraftyTiming` (rates 44.1 and 48 kHz).
Upstream (released, not held here): Crafty Synth 0.24 / 0.25 `src/host/cr_src.c`, `tests/host/src_test.c`.

**Evidence.** `docs/engineering/evidence/crafty_src_before_after.txt`.

**Required DSP-Lab measurements (M3).**
- Image and alias rejection of the converter at 44.1 -> 48, 88.2, 96, 192 kHz and downward rates, on vs off.
- Passband ripple and magnitude response to 20 kHz.
- Impulse response, group delay and latency (DSP-Lab M2.1 / M2.2) against the reported `latency()`.
- CRAFTY presets: level, spectrum and onset timing on vs off.
- CPU per instance.

---

## 3. DSP-009: DRIVE's tanh at 4x

**Option:** `PRV_DSP_DRIVE_OS4`. **Register:** PR-DSP-009.

**What changes.** The DRIVE effect's tanh drive stage runs through the synths' 4x `Oversampler` (96-tap filters). Its
CRUSH stage (bit reduction and sample-and-hold rate reduction) stays at the song's rate on purpose: that folding is
the effect's sound. The dry path is delayed to match, and `latency()` reports 23 samples.

**Intended benefits (measured).** Engine test `testAuditDriveFolding`, a 2.6 kHz sine at 48 kHz, loudest folded
harmonic: DRIVE 0.3 / 0.5 / 1.0 -> -127.6 / -100.1 / -89.6 dBc, against -60.1 / -32.4 / -21.9 dBc for the tanh at the
song's rate. Lab `fxspectra`: DRIVE 2.6 kHz at 48 kHz -60 -> -88 dBc at its defaults.

**Potential disadvantages.**
- Latency: 23 samples (0.5 ms at 48 kHz), reported; the mixer delays the other tracks to match. Switching the effect
  off keeps the delay (alignment), so the dry is 23 samples later than without DRIVE in the chain.
- CPU: lab rt 4.2 -> about 60 us per 128 samples.
- Sound: a cleaner top end when driven hard; anyone relying on the folded harshness of the old drive hears less of it
  (CRUSH keeps its own aliasing).
- The `testOnOff` check now compares the dry signal delayed by the track's latency and allows one block for the
  filters to empty after switching off (correct behaviour with a reported latency).

**Files.** `Source/engine/Effects.cpp` (`DriveFx`), `DspHeld.h`; tests `Tests/EngineTest.cpp`
`testAuditDriveFolding`, `testOnOff`; lab `Tests/DspLab.cpp` (`fxspectra`).

**Evidence.** `docs/engineering/evidence/g4_effects_drive.txt`.

**Required DSP-Lab measurements (M3).**
- Alias identification (M2.5) and full-band THD (M2.3 / REQ-005) across DRIVE settings and input frequencies, on vs
  off; separate CRUSH on / off.
- Latency and group delay against the reported 23 samples; dry/wet alignment at every MIX setting.
- Level matching (the `comp` gain) on vs off.
- CPU per instance.

---

## Equivalence of "all off" with the reference

The held branch built with all three options off and the reference commit `854caa0` rendered the same static-patch
spectra and effect spectra (`prv_dsp_lab spectra` with `PRV_LAB_STATIC=1`, and `fxspectra`): **200 synth and 250
effect renders, byte-for-byte identical**. With one option on at a time, only that change's own subjects differ:
`PRV_DSP_BLEP_OSC` ACID, MORPH, PAD, TG101; `PRV_DSP_CRAFTY_SRC` CRAFTY; `PRV_DSP_DRIVE_OS4` the DRIVE effect.
Engine tests: all on, all off, and each alone pass. Details:
[evidence/dsp_held_equivalence.txt](evidence/dsp_held_equivalence.txt).

## Rules while held

- No merge of this branch into `main` or `engineering-audit`.
- No further major DSP algorithm changes to Paula's Revenge until DSP-Lab M2 is independently accepted and M3 begins.
- Commit history on this branch is kept as it is (no rebase, no force-push).
