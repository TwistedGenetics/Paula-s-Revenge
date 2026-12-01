# Owner audition requirements — Private Beta 1

What the owner needs to listen to before approving the beta, because the beta **sounds different from the current `main` build** in a
few places. Engineering can show these differences are deliberate and measured; only the owner can say they are wanted.

The beta uses the reference DSP throughout: the three held DSP improvements (`PRV_DSP_BLEP_OSC`, `PRV_DSP_CRAFTY_SRC`,
`PRV_DSP_DRIVE_OS4`) are **off** and are not part of this audition.

## A. CRAFTY arpeggiator and sequencer timing (NEW-018, with PR-AUD-026)

**What changed.** On `main`, a CRAFTY note waited for the next 128-frame chunk (PR-AUD-026: up to 2.9 ms late, varying). The beta renders
CRAFTY up to each event, so notes land on time. That first correction also made the arpeggiator's step times follow the audio buffer
size (NEW-018, found by test C6b); the beta corrects that too: arp and sequencer steps now land within 4 samples of their count at any
buffer size.

**What you should hear.**
- Beta: an arp patch sounds **identical at buffer 64 and buffer 1024** (bit-identical in the test).
- `main`: also the same at both buffer sizes (it always renders in fixed 128-frame chunks, which is why test C6b passes on `main`), but
  notes and arp steps land on that 128-frame grid — up to 2.7 ms (at 48 kHz) away from where they are due.
- Beta vs `main`: the same notes and sounds; the timing of notes and steps differs by up to ~2.7 ms (the beta's is the exact one). With
  timing taken out of it, CRAFTY 0.21 (`main`) and 0.25 (beta) render all 64 factory presets bit-identically inside the same Paula tree
  (A/B in `evidence/integration_2026-12-01/ab_previous_vs_current.txt`).

**Audition package** (`docs/engineering/evidence/audition_2026-12-01/`, made with `prv_instrument_test audition DIR TAG` on each build):
CRAFTY presets 56–63 (the arp / sequencer presets), a C-minor chord held 4 s then released, 48 kHz, 24-bit mono, each rendered with
64-sample and 1024-sample host blocks:

- `CRAFTY_nn_BETA_block64.wav`, `CRAFTY_nn_BETA_block1024.wav` — the beta (`engineering-audit`).
- `CRAFTY_nn_MAIN_block64.wav`, `CRAFTY_nn_MAIN_block1024.wav` — `main` (`e9348ec`).
- `audition_differences.txt` — measured: for each preset, the largest sample difference between the two block sizes on each build, and
  between the builds.

**Measured** (`audition_differences.txt`): both builds are block-size independent (64 vs 1024: identical on each). Beta steps land
0.7–2.9 ms earlier than `main`'s where onsets can be matched (presets 57–59); the rhythm is the same everywhere (envelope correlation
0.88–0.99 at zero lag). **Preset 62** differs most: 2.3 dB quieter in the beta, correlation 0.88 — probably its gates now ending when
due rather than on `main`'s later grid (not proven). Listen to 62 first.

**Listen for:** groove and feel of the arp patterns (does the beta feel tighter, the same, or wrong?); any flam, doubled or missing step;
whether preset 62's shorter / quieter gates are acceptable.

## B. CRAFTY 0.21 → 0.25 and CHOPPAGE 0.17.2 → 0.17.5 (upstream corrections)

Upstream changes (their own changelogs), all corrections:
- CRAFTY 0.22: two instances building wavetable banks at once no longer share one buffer (could mix their banks).
- CRAFTY 0.23: notes on time in the plug-in (the same design Paula already had); envelopes no longer run fast around MIDI events (MPC).
- CRAFTY 0.24: band-limited rate conversion in the plug-in (Paula's own embedding runs CRAFTY's engine at 44.1 kHz through its own
  path; the held `PRV_DSP_CRAFTY_SRC` change is off).
- CRAFTY 0.25: imported user wavetables with hard edges are no longer clipped (factory banks unchanged, checked bit for bit).
- CHOPPAGE 0.17.3: full MIDI blocks keep their releases; exact stutter timing.
- CHOPPAGE 0.17.4: the audio thread no longer reads a break the window is replacing.
- CHOPPAGE 0.17.5: ECHO glides to a new tempo; a slice reads only its own samples (no click from the next slice at its end).

**What to listen to:** CHOPPAGE stutters and ECHO across a tempo change; slice ends played hard (no tick from the neighbouring slice);
any user wavetable you imported into CRAFTY with sharp edges (it may now be slightly quieter overall, instead of flattened at the peaks).

## C. Other corrections that change the output

These were made during the engineering audit and are in the beta; each has a test and before / after evidence in the register:
latency alignment of PhatCrusher, returns and plug-in effects (PR-AUD-012/013/025), bounce tail no longer cut (PR-AUD-024), a NaN no
longer silences effects for good (NEW-003), drum event ordering and decimator latency (PR-AUD-030/032), HELIX transport position
(PR-DSP-027). They should be audible only as "now in time" or "no longer breaks"; if any of them sounds worse, report it.

## Owner verdict

| Item | Same / better / worse | Notes |
|---|---|---|
| A. CRAFTY arp timing (beta vs main) | | |
| A. Beta 64 vs 1024 sound identical | | |
| B. CHOPPAGE stutter / ECHO / slice ends | | |
| B. Imported CRAFTY wavetable | | |
| C. Anything else that changed | | |

Signed off by: ____________  Date: ________
