# Offline render validation — Private Beta 1

`File > Render WAV...` (`renderSongToWav`): the whole song once through to 24-bit stereo WAV, then its tail; or stems (one file per used
track, the two sends and the master, all the same length).

## Evidence

| Check | Test | Result |
|---|---|---|
| Determinism: the same project rendered twice gives byte-identical files | `beta.journeys`, each genre fixture | JUNGLE 170 (26.1 s, 7 520 222 bytes), SPEED GARAGE 134 (17.1 s, 4 915 166), DEEP HOUSE 122 (99.9 s, 28 778 462), TECH HOUSE 126 (33.2 s, 9 560 030): identical both times |
| Render after save / close / reopen | `beta.journeys` | rendered from the reopened project (the journey renders after reopening) |
| Plug-in instruments and effects in renders | `beta.journeys` | the processor's own plug-in factories are passed to the render (CHOPPAGE is rendered as a hosted instance) |
| Effects lined up and the tail kept | `engine.audit` PR-AUD-024 / -025 | dry and return in one click (were 15 samples apart); the whole delay taken off the start; echoes kept to a quiet second (were cut before the first) |
| Peak level | `beta.journeys` | every fixture peaks at −0.9 dBFS: the master limiter's ceiling (0.9) — the fixtures are mixed hot on purpose to exercise it (PR-DSP-023, limiter transparency, is a DSP-Lab item) |
| Long songs | `beta.journeys` DEEP HOUSE 122 | 99.9 s rendered (arrangement of six 128-line blocks) |
| MIDI-out / CV instruments | by design | not rendered (external gear); listed after the render |

## Not verified

- Renders longer than about 100 s of audio; very long (> 10 minute) renders are untested.
- Stems: not exercised by the beta journeys (covered by the engine tests of stem layout, not re-run as a journey).
- Render vs live playback sample-for-sample: not asserted (live playback goes through the device's block sizes; the render uses
  4096-sample blocks). Block-size independence of every instrument is tested separately (`instruments.integration` C6 / C6b; the stress
  matrix plays at 64–1024 with the same level to 0.1 dB).
