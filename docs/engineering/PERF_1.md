# Performance, branch `pw/perf-1` (31 Dec 2026)
Not in the release. Every change gives the same samples, to the bit; nothing about any sound is different. For ChatGPT's review before it goes into anything.

| Change | Gain here (Linux, engine alone) |
|---|---|
| REESE: a power and an exponential per voice and sample are worked out again only when what goes in changes (`Memo.h`); the sub isn't computed at level 0 | 3 to 22 % by preset |
| SPRING reverb: a gain that is the same for the whole buffer is worked out once | about 8 % |
| HELIX, CRAFTY: one control moved no longer looks through all of them (modulation, automation, a turned knob) | that call 2 to 3 times as fast |
| Delay compensation at 0: no copying through the delay line, only its history is kept | small, on every track without late plug-ins |

**Proof.** Outputs hashed before and after: the same for every synth, effect and preset of the bench; 300 old songs the same bits; engine tests with Clang and FMA 29 of 29, the 152 heritage renders among them.
**Tried and left out:** a change to TREMOLO that gained nothing measurable.
**Not done:** a run on a Mac; the figures there will differ.
