# Paula's Revenge → DSP-Lab: Test Build 6 request (for the owner to pass on)

13 December 2026. From the Paula's Revenge development session (engineering project Paula's Revenge; the application's
branding is Twisted Tracker; not the Twisted-PolyEnd-Tracker firmware). Engineering cannot write to DSP-Lab (read-only),
so this request goes through the owner. Source: `b3.1/checkpoint-7`; the report is
`docs/engineering/BETA_3_1_TB6_CHECKPOINT_3.md`. Asked for by the TB6 Checkpoint 2 review s9 (`TASK.md` / its copy in
docs/tasks). Nothing here repeats earlier rounds: R14-R16 and the CP9 note concern the drum retrigger, the end guard, STOP,
slicing and the audition, and their open points stay where those documents left them.

What is new, and what we ask DSP-Lab to validate. Deterministic checks are in the engine tests (pass / fail); timings are
in the "profile" run (measurements only) - kept apart, as before.

## 1. The ModEngine extension (song MODULATION; review s2)

The engine runs **once per audio block** (as it always has); its output is a value per block, applied to effect parameters
by the mixer. New sources and settings, each default "as before" (a song that does not use them is bit-identical: 24,600
values of a scripted run against the engine before the change, difference 0 on Linux; `EngineTest` "legacy modulators"):

| What | How it moves | Please measure |
|---|---|---|
| ENV (ADSR) | ATTACK, DECAY, RELEASE 0 or 1 ms - 10 s (0.001 x 10000^v). Attack a straight rise from the current level (a retrigger never jumps); decay and release exponential, 7 time constants in the stage time, then set exactly (a last step of at most e^-7 = 0.09 % of the stage's span). GATE: sustains while the note is held (OFF or a cut closes it); ONE-SHOT: attack, decay, release | stage-time accuracy at 44.1-192 kHz and buffers 32-1024 (block-rate quantisation: up to one block); the end-of-stage step |
| MSEG | up to 16 points, each segment bent by (e^{kx} - 1) / (e^k - 1), k = 6 x curve; LENGTH synced (1/32 - 4 bars) or 10 ms - 30 s; once, LOOP (synced and not retriggered: locked to the song position), a SUSTAIN point | timing against the song position; the curve family |
| LFO additions | OFFSET, DELAY / FADE (synced: a note length; free: 1 ms - 10 s), UNIPOLAR, ONE-SHOT, DRAWN (the points as one cycle) | delay / fade timing; rate accuracy free and synced (period error, drift against the song position) |
| STEPPER additions | 1-32 steps, SWING (each pair split up to 75 : 25), ONE-SHOT | step timing with swing |

**Not yet in this build (D3, NEW-045):** the effects still take a moved parameter **per block**, so fast modulation of a
FILTER's CUTOFF or a DELAY's TIME steps (zipper). D3's parameter-specific smoothing comes with the effect upgrades; please
measure the stepping now (a baseline) and again then.

## 2. The TREMOLO's rhythmic GATE (D7; review s6)

8 / 16 / 32 on-off steps of RATE (a note length when SYNCed), DEPTH, SWING (to 75 : 25), SMOOTH (each edge a one-pole of
0.5 - 50 ms: 0.5 * 100^v ms), LOOP (synced and playing: steps counted from the song's start, so on the beat), RETRIG (from
each note of the track / instrument the TREMOLO is on), ONE-SHOT (once from a note, then open). With the GATE OFF the TREMOLO
is bit-identical to before. Engine figure: at SMOOTH's least the largest change from one sample to the next is 0.041 (a hard
gate: 1.0).

Please measure: click energy at the edges against SMOOTH (is 0.5 ms the right least value at 44.1 and 192 kHz?);
transient preservation through an opening step on drums (amen, think break); level (no gain above unity: the gain is at most
1); timing against the song position at the rates and buffers above.

## 3. Capacity (review s3)

The modulator-capacity study (`Tests/ModCapacityStudy.cpp`; ctest `profile.modcap16 / 32 / 64`, in the existing "profile"
run, so natively at the next scheduled build) gives memory, routing and `run()` cost at 16, 32 and 64 modulators, 44.1-192 kHz,
blocks of 32-1024, a typical and a worst load, and checks that nothing allocates on the audio thread. Linux figures are in
the report s3; the native ones come with the next scheduled build. Please compare against your CPU budget for the device.

## 4. Questions

1. Is block-rate modulation acceptable for ENV / MSEG driving effect parameters once D3's per-sample smoothing is in the
   effects, or should the engine output a per-sample ramp (cost: a buffer per routed parameter)?
2. D3: your recommended smoothing per parameter class (filter cutoff and resonance, delay time - tape-style pitch movement
   is character and stays -, drive, reverb mix and decay, chorus / flanger depth, compressor threshold).
3. The GATE's least SMOOTH (0.5 ms): enough, or too soft for a hard jungle chop?
4. ENV attack: straight (as now) or exponential?
5. How you want "audio continuity" measured at a modulator's retrigger (a fixed test signal and a threshold?).

## 5. Still to come (later requests)

The effect upgrades (WP7: filters, delays, drive, reverbs, flanger / phaser, chorus, freq shifter / ring, compressor) with
D3's smoothing - filter stability, delay and reverb feedback stability, aliasing, output levels - and the preset libraries.
