# Paula's Revenge → DSP-Lab: ducking timing, routing validation, bounce transactions and multi-lane export (Production Workflow, Checkpoint 18)

22 December 2026. CP17 independent review section 10 (docs/tasks/PW_CP17_REVIEW_2026-12-22.md). Engineering name Paula's Revenge (app
branding Twisted Tracker; not the Twisted-PolyEnd-Tracker firmware). Source: branch `pw/programme` (the commit is named in the Checkpoint 18
report). It **extends** DSP_LAB_SUBMISSION_PW_MIXER_CP17.md (items 1-14 unchanged; their reproduction steps, signals and tolerances apply).
DSP-Lab is read-only to engineering, so this package goes through the owner.

**Status: prepared. External DSP-Lab verification NOT RUN - nothing here is classified as passed by DSP-Lab.** "In-repo result" is the
product's own deterministic tests on Linux (x86-64, GCC); a bit-exact figure judges only on the compiler and CPU that wrote it (elsewhere:
NOT JUDGED). Native (macOS / Windows) results: NOT RUN. Items marked **NOT IMPLEMENTED** describe what will be measured once rule 1 is
integrated (it waits for the owner's agreement); they have no result and must not be read as one.

## How to reproduce (in addition to CP17's)

```
PRV_ONLY=ducktiming ./build/prv_engine_test       # items 15, 16, 24
PRV_ONLY=duckpaths ./build/prv_engine_test        # item 17 (the study the rule 1 validator will be built from)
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
| 19 | Exactly-once validation in the product (rule 1) | the 14 study routings through `prv::duckrules::check`; a ducked track inside a ducked group: depth measured | accepted / refused exactly as the study; depth applied once | planted: ducked twice - must be caught | **NOT IMPLEMENTED** (design PW_DUCK_RULE1_DESIGN.md; owner agreement pending) | planned |
| 20 | Trigger exclusion | a trigger reaching a ducked group directly, through nested groups, through a send into a return routed into the group, and through a send automation / a modulator can move | every route refused, with the parts named | planted: the check skipped - the trigger ducks itself | **NOT IMPLEMENTED** (as item 19) | planned |
| 21 | Bounce transaction integrity | a bounce rendering while the song changes: an edit (modes A and C), an undo, a redo, another song loaded; the window closed while rendering | nothing made or replaced; the undo list holds only the user's own steps; closing stops within 5 s, nothing left | n/a (each case reported) | all 6 cases pass | ui2 "CP17 review s7" |
| 22 | Cancellation and cleanup | CANCEL during a bounce and during a range export with a hosted test plug-in (probe) in the render | nothing made / written; plug-in created, prepared and destroyed on the message thread, processed only on the render thread; no instance left | n/a (counts printed) | bounce (one finished, one cancelled): 2 instances, each made, prepared and destroyed on the message thread; 322 blocks processed on the render thread, 0 on the message thread; cancelled: nothing made. Range export: cancelled - no folder left (the renderer removes its new folder); finished - 2 instances made and released on the message thread | ui2 "CP17 review s6", "s9"; EXPORT-001 |
| 23 | Multi-lane alignment and null | range (block 0, lines 8-23, tracks 1-3) with a 300-sample plug-in on track 1; a WAV per track, returns, groups, master; 16 / 24 / 32-bit | the files that make the mix sum to the master within 1e-4; all one length; latency trimmed alike | the sum including the files already inside a group: 0.352 (doubling caught) | sum vs master 2.4e-07 (peak 0.46); one length; 16 / 24 / 32 bits as chosen; a second export into a new folder | EXPORT-001, ui2 "CP17 review s9" |
| 24 | Legacy behaviour | songs without the new data: routing hash, duck timing table, bounce / stem nulls, heritage references | bit-identical (this compiler / CPU) | n/a | hash `3c4c1b36663f5659` unchanged; legacy duck table unchanged (LINED UP off and unsaved); heritage 152 / 152 | `routinglegacy`, `ducktiming`, ctest `heritage.baseline` |

### Sample-accurate alignment vs display-frame metering

Items 15, 16 and 23 are sample measurements of the audio. The meters (CP17 item 11) are block peaks within one display frame of the sound;
nothing in this package claims sample-accurate metering.

## What we ask DSP-Lab to verify

1. Items 15, 16 and 23 with DSP-Lab's own signals - in particular the lined-up dip against the trigger as heard with nonlinear inserts.
2. Items 17, 19 and 20: an independent view of rule 1 (refuse routings that can't be ducked exactly once; triggers can't pass a ducked
   group) before it is integrated.
3. Items 21 and 22 natively with real AU and VST3 plug-ins, once a native build exists (the in-repo checks use a probe plug-in).

Nothing here changes heritage DSP; the 152 references are untouched.
