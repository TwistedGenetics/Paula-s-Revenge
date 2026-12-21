# Production Workflow - native macOS validation build: preparation and owner checklist

Prepared at PW Checkpoint 12 (21 Dec 2026), as the CP11 independent review asked (section 4); extended at Checkpoint 13 as the CP12
independent review asked (section 5, owner decision D2). **No build has been started**: the consolidated macOS validation build needs
the owner's explicit approval of its estimated cost and permission to proceed (one packaging run on `integration/**`, Mac only by the
`[mac only]` platform marker; Windows not built). The Mac R3 owner-testing build stays available as the downloadable fallback and is
not replaced.

## The proposal (Checkpoint 13)

| | |
|---|---|
| Source | `pw/programme` at the Checkpoint 13 code commit (named in PRODUCTION_WORKFLOW_CHECKPOINT_13.md), pushed to a new branch `integration/pw-cp13-mac` with one label commit (`1.01.0-beta.3.1-pw.1`, CMakeLists only) whose message carries `[mac only]` |
| Estimated cost | **one macOS job, about 35 - 45 minutes** (the last full macOS job, run 49193381669, took 24 minutes; since then ui2_test has grown from about 1,350 to 1,800+ checks and the engine suite by the transition, stress, modulation, track-order and bounce sections - about 8 minutes more on Linux). macOS runner minutes are billed at GitHub's macOS rate (10x the Linux multiplier against included minutes); no Windows minutes. No other run |
| Downloadable artifacts | `TwistedTracker-macOS-DMG` (the app to test), `TwistedTracker-macOS` (the app bundle), `engine-tests-macos` (JUnit results of `ctest -L engine`), `native-gui-macos` (ui2_test output, screenshots, the build log) |
| Fallback | Mac R3 stays as it is; this build does not replace it |

## What the native step actually runs - the full suite and the engine-labelled subset (CP12 review s5)

The Linux runs before each checkpoint are the **full CTest suite: 41 suites**. The native build runs a smaller set:

| Native step | Suites | Gating |
|---|---|---|
| `ctest -L engine` | **19**: files.robustness, app.processor, app.pb002, app.pb004, app.new022, app.new030, app.new030lifetime, app.tablepreview, app.stack512, app.tablepublish, app.tb6browse, app.mf007taps, app.mftelemetry, study.pb008sr, instruments.integration, beta.journeys, drums.rehit, heritage.baseline, **engine.all** | yes - a failure turns the run red |
| `ctest -L profile` | 13 profile / study suites | no (`|| true`): evidence, saved under docs/engineering/evidence/ |
| not run natively | **9**: lab.smoke, lab.calibrate, lab.gate, engine.helix, engine.tg101, engine.ring, engine.studio, engine.audit, engine.modext | - |
| `ui2_test` | every GUI check with its `N / N PASSED` summary, real VST3 test plug-ins and Apple AU checks | yes (FAILED / INCOMPLETE turn the run red) |

Everything new in Checkpoints 12 and 13 that is engine-level is inside **engine.all** (PRV_ONLY sections `transitions`,
`transitionstress`, `meterhistory`, `modlinks`, `modbuffers`, `trackorder`, `bouncelive`) and **files.robustness** (prv_file_test:
COMPAT-016 INS8, COMPAT-017 MODM, COMPAT-018 TCHN, PW08 stems with groups): all of it runs natively. The nine suites not run natively
are synth, ring and studio studies and the legacy-modulation trace (engine.modext: a bit-exact comparison, which would say NOT JUDGED
on another machine anyway). Labelling them `engine` would add an estimated 5 - 8 macOS minutes; not proposed for this build (the
owner may ask for it).

Everything below is Linux-validated only. Each line is NOT RUN natively until this build. Owner confirmation is still required for
every owner-reported item; automated passes never close one.

## What the build would run (automated, in the workflow's native steps)

| Area | Native step | Expected |
|---|---|---|
| Engine + heritage | `ctest -L engine` (**19 suites** - not the 41 of the Linux full run; `engine.all` includes PRV_ONLY sections `transitions`, `transitionstress`, `meterhistory`, `modlinks`, `modbuffers`, `trackorder`, `bouncelive`) | all pass; heritage 152 / 152 bit-exact on the reference machine, elsewhere NOT JUDGED with the same-machine check; bit-identical checks across block partitions (modbuffers) are same-machine comparisons and judge natively |
| GUI | `ui2_test` with its `N / N PASSED` summary, real VST3 test plug-ins and Apple AU checks | the summary printed and all passed (a missing summary is a finding) |
| File compatibility | `prv_file_test` in files.robustness (COMPAT-016 INS8, COMPAT-017 MODM, COMPAT-018 TCHN, PW08 stems with groups, CP7/CP8 chunk hardening) | all pass |
| Profile evidence | the native profile output saved under docs/engineering/evidence/ | kept (CI logs expire) |

## Owner checklist (only what is new, changed or directly affected; each with the result expected)

What's New since Mac R3: Production Workflow Checkpoints 1-13 on `pw/programme` - see PRODUCTION_WORKFLOW_REGISTER.md. Previously
accepted functionality is not retested unless listed.

| # | Test | Expected result |
|---|---|---|
| 1 | **CoreAudio latency**: open DIAGNOSTIC with your interface at 64, 128, 256 and 512 samples, 44.1 and 48 kHz | the device's input / output latency and the playing latency shown; changing the buffer updates them |
| 2 | **Visual / audible sync**: play a song with FASTERMASTER (or any latent plug-in) on the master; watch the playing line, the arranger and the meters | the line, the arranger and the meters move with what you hear, not ahead of it (item 55) |
| 3 | **Meters while latency changes** (correction B): play a track through a group with a latent plug-in; while a note ends, move the track to the master | the track's meter stays lit for the sound still arriving, then goes dark with it; tracker and mixer meters agree |
| 4 | **Routing changes while playing** (correction A): with a held pad, move its track between two groups with different latent plug-ins, to the master and back; undo / redo the move; switch all routing off and on | no click, no doubled or repeated audio, no old audio from earlier; a short smooth pause / overlap only where the total delay changes (MIXER_TRANSITIONS.md) |
| 5 | **Effects changed while playing**: insert a latent plug-in on a playing track, replace it, remove it; BYPASS a latent plug-in on and off | crossfaded (no click); a short pause on insert, a short skip on remove; BYPASS continues the sound without old audio |
| 6 | **Group tails**: a group with a reverb or echo, its only track moved out mid-note | the tail rings on and dies away naturally |
| 7 | **Third-party plug-in latency changes**: a plug-in whose latency you can switch (a linear-phase EQ mode, a lookahead limiter) switched while playing | everything else stays lined up; the change itself is smooth on our side (the plug-in's own output is its own) |
| 8 | **STUDIO / PERFORMANCE** (D16): enter PERFORMANCE with a high-latency effect in the song; play the keys; leave PERFORMANCE | asked before taking the effect out (named, with its latency); keys immediate; back to STUDIO the effect returns without old audio; crossfaded both ways |
| 9 | **MIDI keyboard and laptop keyboard auditioning** in STUDIO and PERFORMANCE | notes sound at once in PERFORMANCE; in STUDIO through the track as before |
| 10 | **Modulator links** (D8): right-click an LFO's RATE on an effect's modulation section; pick another modulator; play | it moves the RATE; the knob shows M; a modulator the LFO already moves is not offered; undo / redo; save, reopen: the same |
| 11 | **Native GUI layout** at your screen sizes (1440 x 940 and full screen): GROUPS page, a channel with 8 inserts, a group's inserts, the modulation section | nothing overlapping, text readable, +n / LESS on the strips |
| 12 | **CPU** at 64 / 128 / 256 / 512 samples, 44.1 / 48 / 96 kHz with your heaviest song | no dropouts where Mac R3 had none |
| 13 | **Project compatibility**: open songs from Mac R3 and earlier; save one that uses groups, 8 inserts or modulator links over an older file | older songs open and play as before; the first save that needs the new format keeps the old file beside it ("(before groups)", "(before more inserts)", "(before modulator links)") and says so |
| 14 | **Filesystem**: save into a folder without write permission, onto a full or removed disk | nothing is saved over the old file; the message says why; SAVE AS offered |
| 15 | **Rapid routing changes** (CP12 review A): with a held pad through a latent group, change its group every half second for 20 s, press undo / redo repeatedly, and toggle PERFORMANCE quickly | never a click, doubled or old audio; DIAGNOSTIC - TRANSITIONS shows how many changes waited and the longest wait (a few to some tens of ms) |
| 16 | **Third-party plug-in latency changes, repeatedly**: switch a plug-in's latency mode back and forth quickly while playing | everything else stays lined up; no clicks on our side |
| 17 | **Linked modulation at other buffer sizes and rates** (CP12 review B): a song with an LFO moving another LFO's RATE; play it at 64, 256 and 512 samples, at 44.1, 48 and 96 kHz | the modulation moves the same way at every buffer size and sample rate |
| 18 | **Moving tracks** (item 9): drag a track's name to another place, while stopped; play; undo; redo; try while playing | the song sounds the same; the track's notes, name, mixer, effects (a plug-in keeps its settings), automation go with it; AUTO L / R on moved tracks' pans; one undo step; while playing it says STOP PLAYBACK FIRST |
| 19 | **Bounces through groups and group stems** (PW08): highlight notes on a track routed into a group with an effect; Cmd+B, MIXER FX ONLY; RENDER WAV - STEMS of a routed song | the bounce sounds as you hear the track through its group (lined up, tail included); the stems folder has GROUP files after 19 MASTER; the master is unchanged |
| 20 | **CPU and memory**: Activity Monitor while playing your heaviest song, for 10 minutes, at your usual buffer size | no growth in memory; no dropouts (DIAGNOSTIC: MISSED DEADLINES 0, or as Mac R3) |
| 21 | **Dropout detection**: DIAGNOSTIC's MISSED DEADLINES and DEVICE XRUNS after test 20 | 0, or no more than Mac R3 gives on the same song |
| 22 | **Real-world projects**: two or three of your own finished songs from Mac R3 | open, play and render exactly as in Mac R3 |
| 23 | **Playing latency from the keys**: MIDI keyboard and laptop keyboard, STUDIO and PERFORMANCE | PERFORMANCE immediate; STUDIO through the track's delay as before; the figure on DIAGNOSTIC matches what you feel |

Fallback: if anything here fails, keep using the Mac R3 build (unchanged); report the step and what was heard or seen.
