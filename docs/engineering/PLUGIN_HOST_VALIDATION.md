# Plug-in hosting validation — Private Beta 1

Paula hosts **VST3** instruments and effects (macOS and Windows) and **Audio Units** (macOS). This document separates what the automated
tests prove about Paula's side of hosting from what only real third-party plug-ins on the owner's computers can show.
**No claim of general AU or VST3 compatibility is made.** No third-party plug-in is installed on the CI runners or the test VM, so no
automated test loaded one.

## 1. Paula's side — automated (CI: macOS, Windows; Linux VM)

| Area | Test | What it proves | Result |
|---|---|---|---|
| Buses | `app.processor` PR-AUD-020 | plug-ins with side-chain / extra buses get only their main buses; no out-of-range channel access | pass |
| Oversized host blocks | `app.processor` PR-AUD-021, PR-AUD-002 | an instrument asked for more than it was prepared for is fed in prepared-size pieces; continuous output, notes where they belong | pass |
| MIDI to hosted instruments | `app.processor` PR-AUD-009 | fixed-capacity queue, release priority, no allocation, no stuck notes | pass |
| Transport / play head | `app.processor` PR-AUD-019 / -022 | the play head reports the song's own position and the block offset | pass |
| Latency compensation | `engine.all` latency, PR-AUD-012 / -013 / -025 | tracks, returns, synths and MIDI-out lined up; bounces lined up | pass |
| Latency beyond compensation | `engine.audit` PR-AUD-008 | an effect or synth reporting more delay than compensation can follow is counted and named in DIAGNOSTICS | pass |
| Async load lifetime | PR-AUD-023 (correction implemented; no test names it) | a plug-in load finishing after its slot changed is discarded | code reading |
| State save / reload | `beta.journeys` (CHOPPAGE as a hosted plug-in instance), FileTest round trips | state bytes captured, saved and restored | pass |
| **Missing plug-ins** | `beta.journeys` integrity | a project whose VST3 instrument and AU insert aren't installed opens and plays the rest; the slot reports NOT INSTALLED ON THIS COMPUTER; saving keeps both plug-ins' keys and settings byte-for-byte | pass |
| Real-time behaviour | `app.processor` RT-SWEEP | no allocation or mutex on the audio thread through the hosting path (built-in instruments via the same rack) | pass |

## 2. Not covered by automation

- Scanning real plug-in folders; plug-ins that crash or hang while scanning.
- Any third-party plug-in's own threading, state format, latency reporting, or editor window.
- Plug-in editor windows (open / close / resize, while playing).
- **Plug-in undo** (`PluginUndo.cpp`: gestures in a plug-in's window become Paula undo steps): no automated test — it needs a plug-in that
  sends gesture begin / end.
- Parameter automation of a third-party plug-in from Paula's automation lanes.
- Preset changes inside a plug-in.
- Safe removal while playing.

## 3. Supported private-beta test matrix (owner, OWNER_TESTING_GUIDE §5)

The private beta supports the plug-ins on this list **once the owner has ticked them**. Any other plug-in is "may work, untested".

| Plug-in (exact version) | Format | Platform | Scan | Instrument / effect loads | Editor | Automation | Presets | Save + reopen | Undo | Remove | Latency in time |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Apple AUSampler / AUDelay (system) | AU | macOS | | | | | | | | | |
| A free VST3 synth (e.g. Surge XT) | VST3 | macOS | | | | | | | | | |
| the same | VST3 | Windows | | | | | | | | | |
| An effect with latency (lookahead limiter) | VST3 / AU | either | | | | | | | | | |
| Owner's everyday plug-in | | | | | | | | | | | |

## 4. Known limitations

- Delay compensation is limited to 16 383 samples per effect and 65 535 per track (beyond that, DIAGNOSTICS names it: PR-AUD-008).
- CHOPPAGE is built in and hosted like a plug-in, but keeps its own undo (not Paula's plug-in undo).
- AU is macOS only; Windows hosts VST3 only.
