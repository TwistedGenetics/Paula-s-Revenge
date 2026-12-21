# Production Workflow - native macOS validation build: preparation and owner checklist

Prepared at PW Checkpoint 12 (21 Dec 2026), as the CP11 independent review asked (section 4). **No build has been started**: the
consolidated macOS validation build needs the owner's approval of its scope and its cost first (one packaging run on
`integration/**`, Mac only by the platform marker; Windows not built). The Mac R3 owner-testing build stays available as the fallback
and is not replaced.

Everything below is Linux-validated only. Each line is NOT RUN natively until this build. Owner confirmation is still required for
every owner-reported item; automated passes never close one.

## What the build would run (automated, in the workflow's native steps)

| Area | Native step | Expected |
|---|---|---|
| Engine + heritage | `ctest -L engine` (41 suites; `engine.all` includes PRV_ONLY sections `transitions`, `meterhistory`, `modlinks`) | all pass; heritage 152 / 152 bit-exact on the reference machine, elsewhere NOT JUDGED with the same-machine check |
| GUI | `ui2_test` with its `N / N PASSED` summary, real VST3 test plug-ins and Apple AU checks | the summary printed and all passed (a missing summary is a finding) |
| File compatibility | `prv_file_test` (COMPAT-016 INS8, COMPAT-017 MODM, CP7/CP8 chunk hardening) | all pass |
| Profile evidence | the native profile output saved under docs/engineering/evidence/ | kept (CI logs expire) |

## Owner checklist (only what is new, changed or directly affected; each with the result expected)

What's New since Mac R3: Production Workflow Checkpoints 1-12 on `pw/programme` - see PRODUCTION_WORKFLOW_REGISTER.md. Previously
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

Fallback: if anything here fails, keep using the Mac R3 build (unchanged); report the step and what was heard or seen.
