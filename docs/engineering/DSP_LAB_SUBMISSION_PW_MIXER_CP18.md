# Paula's Revenge → DSP-Lab: ducking timing, routing validation, bounce transactions and multi-lane export (Production Workflow, Checkpoints 18 - 19)

**Checkpoint 19 update (CP18 review s10):** subgroup ducking (rule 1) is now implemented, so items 19 and 20 carry measured results, and items
25 - 34 are added: group ducking timing (15 cases), the longest delay the gain history must hold, plan and latency changes while playing,
legacy timing (DKGR, LINE UP), suspended configurations, the older bounce paths, hosted-plug-in safeguards, bounce races and the range
export's mix-against-MASTER check. Everything below is still **NOT RUN by DSP-Lab**.

**Checkpoint 20 update (CP19 review s2, s7):** item 35 is added - the render workers' lifecycle under fault injection (a stalled or slow
probe plug-in, cancellation, closing, quitting) with the ASan + UBSan / TSan harness. Native results for items 21, 22, 30 - 35 come from the
Mac validation build (CHECKPOINT_20 s5) - those are the product's own native tests, still not DSP-Lab's. Everything here remains **NOT RUN
by DSP-Lab**.

22 December 2026. CP17 independent review section 10 (docs/tasks/PW_CP17_REVIEW_2026-12-22.md). Engineering name Paula's Revenge (app
branding Twisted Tracker; not the Twisted-PolyEnd-Tracker firmware). Source: branch `pw/programme` (the commit is named in the Checkpoint 18
report). It **extends** DSP_LAB_SUBMISSION_PW_MIXER_CP17.md (items 1-14 unchanged; their reproduction steps, signals and tolerances apply).
DSP-Lab is read-only to engineering, so this package goes through the owner.

**Status: prepared. External DSP-Lab verification NOT RUN - nothing here is classified as passed by DSP-Lab.** "In-repo result" is the
product's own deterministic tests on Linux (x86-64, GCC); a bit-exact figure judges only on the compiler and CPU that wrote it (elsewhere:
NOT JUDGED). Native (macOS / Windows) results: NOT RUN. In-app checks use a **Linux probe plug-in**, not real AU / VST3 plug-ins - the native
AU / VST3 behaviour is for the next authorised native build and the owner's checklist.

## How to reproduce (in addition to CP17's)

```
PRV_ONLY=ducktiming ./build/prv_engine_test       # items 15, 16, 24
PRV_ONLY=duckpaths ./build/prv_engine_test        # item 17 (the study rule 1 is checked against)
PRV_ONLY=duckgroups ./build/prv_engine_test       # items 19, 20, 25 - 28 (CP19: subgroup ducking)
PRV_ONLY=graph ./build/prv_engine_test            # item 18
./build/prv_file_test_artefacts/Release/prv_file_test   # EXPORT-001: items 22, 23
UI2_ONLY=productionWorkflow ./guibuild/ui2_test   # items 18, 20, 21, 22 (the app's own checks; Linux needs Xvfb + a window manager)
```

## Items

| # | Area | Signal and measurement | Tolerance | Negative control (must fail) | In-repo result (Linux) | Test |
|---|---|---|---|---|---|---|
| 15 | Corrected ducking timing - tracks (implemented, **inactive in the app** until the owner's legacy decision) | the CP17 timing table A-J (trigger and ducked track with latent inserts in each place) with the dip read at the tracks' alignment (`DuckSettings::aligned`) | dip within the attack (≤ 6 samples) of the trigger as heard | the legacy read (not lined up): B / C / D early by 394 / 394 / 691 samples | all 10 cases on time (within 6 samples); the legacy table unchanged | `ducktiming` (LINED UP table) |
| 16 | Corrected timing when latency changes during playback | ducked tone; a track insert's latency 0 → 400 samples at block 30, lined-up read | largest gain step ≤ the envelope's own slope | the read position switched without the crossfade (`plantDuckNoCrossfade`): step 0.02660 | step 0.00007; 0 allocations while processing | `ducktiming` |
| 17 | Exactly-once placement (study) | every path of the 14 routings of PW_DUCK_BRANCHING_ANALYSIS.md; the outermost-destination rule vs exhaustive placement | exact (path counts) | the innermost destination: a path ducked twice - caught | outermost never misses, only doubles (C, D1, D2, H); no placement exists for C, D2, H - the configurations rule 1 refuses | `duckpaths` |
| 18 | Invalid routing rejection (loops), incl. potential edges | a send that automation or **any** modulator route can move counts as an edge even at zero, whether the modulator is on or off; routing / lane / modulator edits that would close a circle | refused before anything changes; no undo step | a modulator that is off not counted: the circle accepted - caught (CP17 review s3) | refused in every case; the engine never meets a loop; routing hash unchanged | `graph`, ui2 "CP17 review s3" |
| 19 | Exactly-once validation in the product (rule 1, CP19) | 13 routings (the study's and the review's) through `prv::duckrules::check` against the study's exhaustive answers on the same routes; a steady trigger (dip at full depth 0.75): the ducked material's level at the master and at return A for a ducked track inside a ducked group, nested ducked groups, a ducked group's pre-fader send | accepted / refused exactly as the study; placement identical way out by way out; level exactly once (0.250 of undipped, ±0.01) | planted: every way out of every ducked node dips (innermost) - 0.125 / 0.062 (twice) | 13 / 13 agree, placement the same; 0.250 / 0.250 in each case; planted caught where there are two destinations (one destination: inner = outer, N/A) | `duckgroups` 1 - 2 |
| 20 | Trigger exclusion (CP19) | a trigger reaching a ducked group directly, through a nested group, through its send into a return routed into the group, through a send at zero that automation can move, through DUB THROW into return B | every route refused, the parts named in the explanation | an FX return into a ducked group with the trigger's send at zero and unmoved: accepted (not over-refused) | all refused and named (TRACK 1 / GROUP 3 / RETURN A / DUB THROW); K0 accepted; in the app: the kick into G3, a new trigger inside it, its send raised, a paste, a lane, a modulator's route - all refused with no undo step | `duckgroups` 1; ui2 "CP18 review s2 / s3" |
| 21 | Bounce transaction integrity | a bounce rendering while the song changes: an edit (modes A and C), an undo, a redo, another song loaded; the window closed while rendering | nothing made or replaced; the undo list holds only the user's own steps; closing stops within 5 s, nothing left | n/a (each case reported) | all 6 cases pass | ui2 "CP17 review s7" |
| 22 | Cancellation and cleanup | CANCEL during a bounce and during a range export with a hosted test plug-in (probe) in the render | nothing made / written; plug-in created, prepared and destroyed on the message thread, processed only on the render thread; no instance left | n/a (counts printed) | bounce (one finished, one cancelled): 2 instances, each made, prepared and destroyed on the message thread; 322 blocks processed on the render thread, 0 on the message thread; cancelled: nothing made. Range export: cancelled - no folder left (the renderer removes its new folder); finished - 2 instances made and released on the message thread | ui2 "CP17 review s6", "s9"; EXPORT-001 |
| 23 | Multi-lane alignment and null | range (block 0, lines 8-23, tracks 1-3) with a 300-sample plug-in on track 1; a WAV per track, returns, groups, master; 16 / 24 / 32-bit | the files that make the mix sum to the master within 1e-4; all one length; latency trimmed alike | the sum including the files already inside a group: 0.352 (doubling caught) | sum vs master 2.4e-07 (peak 0.46); one length; 16 / 24 / 32 bits as chosen; a second export into a new folder | EXPORT-001, ui2 "CP17 review s9" |
| 25 | Group ducking timing (CP19) | the dip at a ducked group against the trigger as heard: no latency; latency on the trigger (400), the ducked track (400), an unrelated track (700), the group's inserts (300); nested 300 / 500 ducking the inner and the outer group; the trigger into a latent group (500); a pre-fader send into a return (250) routed into the ducked group (300); the group's post- and pre-fader sends (return measured); the group's send at zero automated to full; a legacy song (LINE UP off); PERFORMANCE with the trigger's latent insert out; STUDIO | within the on-time window (-48 .. +96 samples) | planted: the group's dip read at the tracks' time - 291 samples early, caught | 15 / 15 on time (6 samples - the attack); 0 allocations while processing | `duckgroups` 3 |
| 26 | The longest delay the gain history must hold (CP19) | 4 x 16383 samples on an unrelated track (the tracks' alignment 65532) and 2 x 16383 on the ducked group (its way 32766): the dip read 98298 samples back | on time; ring (131072) >= kMaxTrackDelay + kMaxRouteDelay + a block (static_assert) | planted: the history cut to 50000 - 48289 samples early, caught | total latency 98298, on time (8 samples) | `duckgroups` 4 |
| 27 | Plan and latency changes while ducking (CP19) | a steady level on the ducked group; G1 added to the duck while it dips (the plan changes); G1's latency 0 -> 300 under a rising trigger | largest step per sample within the glide (< 0.01) | planted: the plan steps (0.40000); the read jumps (0.00854) | 0.00156 and 0.00128; 0 allocations | `duckgroups` 5 |
| 28 | Track reorder; suspended configurations (CP19) | the kick and a bass track reordered: the placement renamed with them; a configuration rule 1 refuses as a file could hold it | the same placement; the group duck suspended, kept in `toGroups`, named | n/a | same placement; suspended, kept, named | `duckgroups` 6; COMPAT-024 |
| 29 | Legacy timing and DKGR (CP19, D2 = A) | a song saved before with a track duck; a song without a duck; a new song's duck; a ducked group: written, read back, played | legacy: no DKGR, LINE UP off, saved again byte for byte; new: DKGR, LINE UP on; group: played the same (0.0) | planted: the groups dropped as an earlier build would play - 0.370 difference; DKGR damaged / optional / unknown: refused; a conflicting file opens suspended, unchanged | all as required | COMPAT-024 |
| 30 | The older bounce paths (CP19) | the highlighted notes' BOUNCE (ALL FX) and RESAMPLE with a probe plug-in in the range | rendered off the message thread; the interface answering; CANCEL makes nothing; one undo step when done | n/a (counts printed) | as required; the probe made / released on the message thread, processed only on the render thread | ui2 "CP18 review s6" |
| 31 | Hosted-plug-in safeguards (CP19) | a needed plug-in that can't load (an insert; a hosted synth for Mode C); one the range doesn't need; a plug-in producing NaN; one producing silence | not started until BOUNCE / EXPORT ANYWAY - INCOMPLETE (marked); Mode C refused; the unneeded one ignored; NaN and silence never taken in | n/a | as required; the probe's NaN reached the bounce flattened to silence and was refused as SILENT (BROKEN AUDIO when NaN reaches the result) | ui2 "CP18 review s7", "s7 / s9"; EXPORT-001 |
| 32 | Bounce races (CP19) | CANCEL after the render ended but before the result is taken in; the dialog reopened while one renders; the panel's mode changed under a running job | nothing made; the job kept; the result in the job's own (frozen) mode | n/a | as required | ui2 "CP18 review s8" |
| 33 | Range export: the mix against MASTER (CP19) | the files under THE MIX summed against MASTER while rendering, and again from the files: nothing on the master; a DRIVE on the master | EXACT within 1e-4 when nothing acts on the sum; otherwise MASTER IS THE MIX with what acts named | the files said EXACT only when they add up (checked from the WAVs) | EXACT (2.4e-07); with the DRIVE: MASTER IS THE MIX, the DRIVE named, the files' sum off by 0.853 | EXPORT-001 |
| 34 | Allocation-free processing (CP19) | group ducking with plan / latency / routing changes, the timing cases | 0 allocations in process() | (the counter's own control: the mixer stage tests) | 0 in every counted case | `duckgroups` 3, 5; `ducktiming` |
| 35 | Render worker lifecycle (CP20) | a probe plug-in that stalls inside its block until released, or runs 4 ms a block: CANCEL while stuck; the window closing while stuck; quitting; a second render started meanwhile; RENDER THE RANGE reopened; a late CANCEL of an export | never a killed thread; nothing freed while the thread may use it; "cancelled" only once stopped; the stuck plug-in named within 2 s; every other render refused; song, undo list and existing files unchanged | ui2 "CP19 review s2 / s3" all 10 parts pass (Linux): stopped 6 ms after CANCEL with the slow probe; window closed in 253 ms (bounded wait), job kept and destroyed on the message thread after release; worst message-loop turn 1.9 ms while stuck. ASan + UBSan and TSan clean; planted use-after-free reported by both (evidence/pw_2026-12-22/cp20/) |
| 24 | Legacy behaviour | songs without the new data: routing hash, duck timing table, bounce / stem nulls, heritage references | bit-identical (this compiler / CPU) | n/a | hash `3c4c1b36663f5659` unchanged; legacy duck table unchanged (LINED UP off and unsaved); heritage 152 / 152 | `routinglegacy`, `ducktiming`, ctest `heritage.baseline` |

### Sample-accurate alignment vs display-frame metering

Items 15, 16 and 23 are sample measurements of the audio. The meters (CP17 item 11) are block peaks within one display frame of the sound;
nothing in this package claims sample-accurate metering.

## What we ask DSP-Lab to verify

1. Items 15, 16, 23, 25 - 27 and 33 with DSP-Lab's own signals - in particular the lined-up dip at tracks and groups against the trigger as
   heard with nonlinear inserts, and the longest read.
2. Items 17, 19, 20 and 28: an independent view of rule 1 as implemented (refuse routings that can't be ducked exactly once; triggers can't
   pass a ducked group), including whether counting DUB THROW as every track's way into return B is the right reading.
3. Items 21, 22, 30 - 32 and 35 natively with real AU and VST3 plug-ins, once a native build exists (the in-repo checks use a probe plug-in),
   including a real plug-in that blocks inside its processing - the in-process host can name it and keep the app usable, but can't recover
   it (that needs plug-ins in a separate process, not introduced).

Nothing here changes heritage DSP; the 152 references are untouched.
