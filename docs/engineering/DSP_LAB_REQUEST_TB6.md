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

## 6. Addendum, Checkpoint 8 (13 Dec 2026): the effect upgrades, D3, the libraries - and the headroom assessment

Asked for by the CP6 / CP7 review (`docs/tasks/BETA_3_1_TB6_CP6_CP7_REVIEW.md`): "Include extreme delay output levels in the
DSP-Lab headroom assessment", and "Retain NEW-046 as a documented finding". Report: `BETA_3_1_TB6_CHECKPOINT_8.md`; numbers from
the engine tests (Linux, deterministic; `PRV_ONLY=modext ./prv_engine_test`). Nothing here asks DSP-Lab to change its own code.

**6.1 D3 (SMOOTH FX MOVES) in every built-in effect WP7 touched.** The song switch (on for new songs; an earlier song that moves
one of these effects opens with it off) and per-effect rules: the classic FILTER, DELAY, DRIVE, REVERB, CHORUS and COMPRESSOR
interpolate moved controls across the block; the studio effects ramp their own smoothers' targets across the block with a 1 ms
coefficient (instead of their 50 ms); reverb decays, dampings and cut filters ramp their per-block values. Untouched by design:
delay TIME and reverb SIZE / PRE-DELAY (their slow glides are the pitch / space movement), TAPE ECHO WOW / FLUTTER / WEAR, DUB
DELAY HOLD, SPACE FREEZE, THRU-ZERO, SPRINGS, STAGES, modes, DRIVE BITS / RATE (the crush). Proven: 67 / 67 legacy renders
bit-identical with the switch off (hashes written before each change); controls standing still identical with it on (22 / 22).
Measured (blocks of 256 at 48 kHz): block steps' high-frequency energy 0.000-0.001 x for the classic effects; a smooth sweep in
blocks against every sample (the same path a block later) 0.995-1.003 for all; the hardest moves (every moving control end to end
every 32 samples, 44.1 / 192 kHz) finite, peak 15.8. **Please validate** the click / zipper behaviour with your own signals, and
whether the studio effects' faster following of *stepped* moves (high-frequency energy 1.15-1.71 x their 50 ms smoothing for a
block-rate square of MIX) is acceptable or wants a slower coefficient for steps.

**6.2 New controls** (their 0 = the effect as before; a song that turns one on is v41): COMPRESSOR DETECT (PEAK / RMS - RMS of the
louder side scaled so a sine reads as its peak), KNEE (0-24 dB, quadratic), SC FILTER (two one-pole high-passes, 30-500 Hz, on the
detector only) and a GAIN RED meter; CHORUS / FLANGER / PHASER SYNC (the RATE as a note length, free-running as the AUTO-FILTER's);
the RING's CARRIER (SINE, TRIANGLE, SQUARE with polyBLEP edges). **RING aliasing measured** (1 kHz tone x 1.37 kHz carrier, the
share of output energy away from the products, dB): SINE -85.1 at 44.1 / 48 / 96 kHz; TRIANGLE -44.0 / -44.7 / -54.2; SQUARE
-31.8 / -31.2 / -35.3; a plain square for comparison -16.0 / -16.2 / -19.4. **Please assess** whether the TRIANGLE (naive, its
corners not smoothed) and the polyBLEP SQUARE are acceptable, or want oversampling / polyBLAMP.

**6.3 Headroom: the delays at their extremes** (a 0.5 s noise burst peaking at 0.5 = 0 dB, then 10 s of silence; peak / the last
second's peak, dB):

| Setting | 44.1 kHz | 48 kHz | 96 kHz | 192 kHz |
|---|---|---|---|---|
| DELAY FEEDBACK max, MIX max, 1/16 | +9.9 / -35.1 | +8.5 / -36.7 | +6.5 / -40.5 | +5.0 / -41.5 |
| DELAY FEEDBACK max, MIX max, PING, 1/2 | -0.6 / -8.7 | -0.8 / -9.4 | -2.0 / -12.5 | -2.8 / -14.7 |
| DUB DELAY FEEDBACK 110 %, DRIVE + RESO max, 1/16 | -9.5 / -9.5 | -9.5 / -9.5 | -9.5 / -9.5 | -9.5 / -9.5 |
| BBD FEEDBACK 105 %, DRIVE max, short | +2.5 / -14.2 | +2.4 / -14.2 | +0.5 / -14.2 | -1.6 / -14.2 |
| TAPE ECHO FEEDBACK 115 %, SATURATE max | -2.4 / -5.1 | -2.6 / -5.3 | -3.5 / -5.1 | -4.0 / -5.1 |
| MULTI-TAP FEEDBACK max, 8 taps, DECAY 0 | +2.6 / (silent) | +2.3 / (silent) | +1.2 / (silent) | +0.5 / (silent) |
| VAST FEEDBACK max, MIX max | -1.2 / -11.1 | -1.4 / -11.5 | -3.4 / -13.8 | -6.2 / -15.5 |
| GRAIN FEEDBACK max, MIX max | +8.7 / -7.0 | +6.6 / -14.4 | +7.6 / -14.2 | +7.7 / -13.2 |

The self-oscillating cases settle (DUB DELAY at -9.5 dB, TAPE ECHO at about -5 dB: their soft limiting); none grows without bound
(all finite; loudest peak 1.57 = +9.9 dB). The plain DELAY's +9.9 dB at 1/16 is the repeats piling up within the burst. The FX
library's presets measured the same way (a 1 s tone + noise, peak 0.43): the loudest are PHAT CRUSHER presets from before Test
Build 6 (DARK SQUASH +13.1 dB, CRUSHED KICK +11.8 dB) - their VOLUME / makeup, unchanged. **Please give** the headroom you want
before the master stage (the app's experimental limiter is not active and is not activated), and whether any of these settings
should be tamed - nothing is changed until the owner decides.

**6.4 NEW-046 (retained as a documented finding, not corrected).** DRIVE's RATE holds every Nth sample (N = 1 + round (31 x RATE)),
so the held rate is the host rate / N: RATE 1.0 holds at 1,379 / 1,500 / 3,000 / 6,000 Hz at 44.1 / 48 / 96 / 192 kHz (0.10: 11,025
/ 12,000 / 24,000 / 48,000). The original bitcrusher's character is kept exactly (its legacy renders are bit-identical). **Please
reconcile** with your measurements; any change (a rate-independent hold) would be an owner decision and an opt-in per song.

**6.5 The libraries.** 512 factory TABLE presets (every row checked against the command registry; played on a held note and a
16-slice break: finite, peak 0.90 after the master stage) and 512 factory FX presets (values, routes and modulator capacity
checked; each played through the engine for 2 s and 2 s stopped: finite; the longest tail INFINITE PAD, 77 % of its playing peak
1.5-2 s after stopping). **Nothing has been auditioned by ear** - please listen for unusable or unpleasant presets.

**6.6 Findings during this work, for your information:** NEW-048 (NEW TABLE COMMANDS: a lane command's value left behind played
as an arpeggio on the next rows - corrected, switch-on songs only) and NEW-047 (the MIXER not laid out when opened from another
full-width page - corrected).
