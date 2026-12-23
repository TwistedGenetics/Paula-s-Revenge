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

### Checkpoints 15 and 16 - the revised mixer, EQ and modulation workflows (owner testing corrections, CP15 review)

What's New since the CP13 Mac validation build (run 50937740186): the mixer's subgroup keys and GROUPS view, every strip's EQ, returns
into groups, the shared EQ's BYPASS / A / B / PRESETS, the EQ-only pages, the MORE tab, the METER point. Previously accepted
functionality is not retested unless listed. Each test with what's new and the result expected:

| # | What's new | Test | Expected result |
|---|---|---|---|
| 24 | 8 inserts visible | the mixer at 1440 x 940, 1280 x 800 (or your smallest) and full screen, in 1-8, 9-16 and ALL 16 | all 8 insert slots on every strip, G1-G8 under PAN, the faders usable; +n only with A+ zoom or a short window |
| 25 | G1-G8 (item 13) | on a track: G3; G3 again; G2 then G5; undo / redo; save, close, reopen | lit key = its group, again = the master, one at a time, the tooltip names the group, undo steps, kept after reopening; heard once (never doubled) |
| 26 | GROUPS view | GROUPS (beside DUCK): rename a group, its EQ, an insert, sends with PRE (right-click), BAL, G keys, fader, M, S | built like the track strips, the returns and master after the groups; a group's own key and looping keys greyed |
| 27 | Group EQ | GROUPS > a group's EQ: add points, play a track routed into it, < > | the group's EQ page (EQ only), heard before the group's inserts, < > goes round the 8 groups; in a bounce / stem of that group too |
| 28 | Returns into groups (proposal B) | SEND A's G2 with a reverb on A and tracks sending to it; play, change it while playing, back to the master; try a group that sends to A | the return heard through group 2 (its fader, mute, solo act on it); no click, no doubling, no feedback when changed; a group sending to A greyed and refused with why |
| 29 | Looping sends refused | with SEND A into group 2, raise group 2's send A | stays at zero; the status line says it would loop |
| 30 | Return and master EQ | each return's and the master's EQ key | their own EQ pages, heard (the master's EQ on everything, before its inserts) |
| 31 | Item 40 | on an instrument's, a track's, a group's and the master's EQ page: BYPASS on / off, B (empty) then back to A, COPY A TO B, PRESETS > SAVE AS PRESET..., then LOAD it on another EQ page; RESET A AND B; save / reopen | BYPASS heard flat (points kept), A / B switch heard, presets available on every EQ page and in other songs, each an undo step, kept after reopening |
| 32 | EQ-only pages (item 12) | open a track's, a group's, a return's and the master's EQ | the EQ across the page with its hover Hz / note / cents / gain; no inserts, sends, fader or AUTO knobs (those on the strips) |
| 33 | MORE tab (item 33) | on a FILTER: right-click CUTOFF > A NEW LFO; set its AMOUNT; make a RANDOM on the MODULATION page moving RESO; back on the effect: MORE 1 | the LFO on its tab, the knob's arc shows its range; MORE 1 lists the RANDOM, shows and edits it in the section; its last line opens the MODULATION page |
| 34 | METER point (item 39) | play; METER: PRE, then INPUT, then POST; with a latent plug-in on a track | lit and labelled PRE / INPUT while chosen; each meter moves with what you hear (not ahead); POST again as before |
| 35 | Compatibility | open songs saved before (with groups, ducking, sends); save a song using group EQ / return routing / A-B and open it in the CP13 build | older songs play as before; the CP13 build refuses the new song with "saved by a newer version" (never plays it wrongly) |
| 36 | Ducking (unchanged) | a song with DUCK and a latent plug-in on a track | as before (the proposed timing correction is not in this build - see PW_DUCK_PROPOSAL_C_REVISED.md) |


### Checkpoint 17 - FULL / FADERS and fader travel, group automation, the BOUNCE dialog (CP16 review)

What's New since Checkpoint 16: the mixer's compact rows and longer faders, FULL / FADERS, PRE / POST written on the sends, a group's
VOLUME / SENDS / BALANCE as automation and modulation targets, and the BOUNCE dialog. Test 24 is replaced by 37 (its layout changed).
Each test with what's new and the result expected:

| # | What's new | Test | Expected result |
|---|---|---|---|
| 37 | Fader travel (replaces 24) | the mixer at 1440 x 940, 1280 x 800 (or your smallest) and full screen, in 1-8, 9-16, ALL 16 and GROUPS | all 8 inserts on every strip in compact rows that don't grow with the window; the faders and meters noticeably longer than before (about twice); every strip's fader level; the words readable |
| 38 | FULL / FADERS | press FADERS, then FULL, in each view and while the song plays; quit and reopen | FADERS hides only the insert rack (names, EQ, sends, PAN, G1-G8, faders, meters, M / S stay) and the faders get longer; no change in the sound, no undo step, playback carries on; the app reopens in the mode last chosen (a new install: FULL) |
| 39 | Sends say PRE / POST | look at the A / B bars; right-click a group's send > MAKE IT PRE-FADER | "A 0% POST" / "A 0% PRE" where wide enough ("AP" in narrow strips); the menu changes it, one undo step |
| 40 | Group automation | GROUPS: right-click a group's fader > AUTOMATE ITS VOLUME, draw a ramp; the same on its send A and its BAL; play | the AUTOMATION panel opens on that control; the group's level, send and balance follow the envelope |
| 41 | Group modulation | MODULATION > ADD TARGET... > A GROUP'S VOLUME, SENDS OR BALANCE... > a group > BALANCE | the group's balance moves with the modulator |
| 42 | Loops refused | SEND A into group 1 (its G1 key), then try to automate or modulate group 1's send A | not offered / refused, the reason given; while group 1's send A is automated, SEND A can't go into group 1 |
| 43 | BOUNCE dialog - A / B | highlight notes of one instrument with effects; Cmd+B; ONE INSTRUMENT; A, BOUNCE; then B, BOUNCE | a new instrument each time, the pattern unchanged (D4); B has the original's EQ and effects; each one undo step |
| 44 | BOUNCE dialog - C | the same with C (an instrument used only there), then one used in another block too | C: the instrument becomes its bounce, its notes one C-3, undo puts it all back; used elsewhere: the places listed, BOUNCE waits until CLONE AND REMAP or REPLACE EVERYWHERE is chosen; CLONE AND REMAP leaves the original and the other parts alone |
| 45 | BOUNCE - group, cancel, plug-ins | A GROUP > BOUNCE; a long range, then CANCEL while it renders; a song with a hosted plug-in | the group's output as a new instrument; CANCEL stops at once and makes nothing; with a plug-in it still renders (on the app's own thread - the progress may pause) |
| 46 | Compatibility | save a song with group automation and open it in the CP16 / CP13 build | the older builds refuse it with a clear message (not played without the automation); older songs open and play as before |


### Checkpoint 18 - responsive bounces with plug-ins, song changes during a render, THE HIGHLIGHTED RANGE (CP17 review)

What's New since Checkpoint 17: a bounce with hosted plug-ins renders on its own thread (the app stays usable, CANCEL answers at once);
nothing is made if the song changes while it renders; NORMALISE starts OFF; RENDER WAV's THE HIGHLIGHTED RANGE. Test 45 is replaced by 47
(its plug-in behaviour changed). Each test with what's new and the result expected:

| # | What's new | Test | Expected result |
|---|---|---|---|
| 47 | Bounce with plug-ins (replaces 45) | a song with an AU and a VST3 effect on the instrument (and an AU / VST3 instrument): highlight a long range, Cmd+B, A, BOUNCE; while it renders move the window, open a menu, press CANCEL; then BOUNCE to the end | while it renders the app keeps responding (no beach ball); CANCEL stops at once and makes nothing (undo list unchanged); bounced to the end: the new instrument sounds like the original with its plug-ins; the plug-ins' own windows and sound unaffected afterwards |
| 48 | Song changes during a bounce | start a long bounce, then while it renders: type a note in the highlighted range (or press UNDO, or load another song) | the bounce ends with "NOTHING MADE: THE SONG CHANGED WHILE IT RENDERED - BOUNCE AGAIN TO SEE WHAT WOULD HAPPEN NOW"; your edit / undo / loaded song is kept; no new instrument |
| 49 | Quit while bouncing | start a long bounce with a plug-in, quit the app | the app quits normally (no hang, no crash report); reopened, nothing half-made |
| 50 | NORMALISE starts OFF | open BOUNCE | NORMALISE shows OFF until you change it |
| 51 | THE HIGHLIGHTED RANGE | highlight a few lines of tracks 1-3 (one going into a group, one with a plug-in); RENDER WAV > THE HIGHLIGHTED RANGE; pick 48000 HZ and 24-BIT, CHOOSE WHERE..., EXPORT; drop the files into Ableton | the page lists every file and what it holds (the track inside a group marked in amber); a new folder "<name> LANES" with the files and 00 LANES GUIDE.txt; all start together and have the same length (the plug-in's delay taken off alike, the tails in); the files the guide lists add up to MASTER; 48 kHz / 24-bit in Ableton's file info |
| 52 | Range export: cancel, no overwrite | EXPORT a long range and CANCEL while it renders; then EXPORT twice | CANCEL: no folder written; the second export goes into "<name> LANES 2", the first untouched; the song and undo list unchanged throughout |

### Checkpoint 19 - subgroup ducking, LINE UP, every bounce in the dialog, plug-in safeguards, the range export's mix check (CP18 review; owner decisions D1 - D3 = A)

What's New since Checkpoint 18: G1 - G8 in the DUCK panel (a whole group dips, after its effects, lined up, exactly once); LINE UP; choices that
would make something dip twice or a kick duck itself are refused with the reason in the panel; a song holding one opens with that duck
suspended (!G); the highlighted notes' right-click BOUNCE and RESAMPLE render in the dialog with progress and CANCEL; BOUNCE / EXPORT ANYWAY -
INCOMPLETE when a plug-in can't load; the range export says EXACT or MASTER IS THE MIX. Test 51 gains a step (the report).

| # | What's new | Test | Expected result |
|---|---|---|---|
| 53 | Group duck (the normal workflow) | put the bass tracks into G3 (their G3 keys under PAN), open DUCK, click the kick's number on top and **G3** in the DUCKED row; play | one undo step; the whole bass group dips under each kick, in time with the kick as heard (also with a latent plug-in on the group), its reverb send dipping with it; DEPTH and RELEASE work as before |
| 54 | Refused with the reason | with G3 ducked: put the kick into G3 (its G3 key); then make track 5 a trigger; then route RETURN A into G3 and raise the kick's SEND A from zero | each refused: nothing changes, UNDO has no new step, and under the DUCK panel the full reason names the tracks / groups / return and what to change |
| 55 | Exactly once | duck both track 5 and G3 (track 5 inside it), play | track 5 dips once (not deeper than the group's other tracks); its reverb send dips once |
| 56 | LINE UP | an older song with a duck (opens with LINE UP off) and a latent plug-in on a ducked track: turn LINE UP on, play, UNDO | on: the dip lines up with the kick; off / undone: as the song always played (a little early); a new song: LINE UP lit from the start; saved and reopened: as left |
| 57 | Suspended (a file) | (provided by engineering if needed) a song whose group duck holds its own trigger: open it | it opens (not "damaged"); the note says GROUP n'S DUCK IS SUSPENDED and why; the key shows **!Gn**; clicking it turns that duck off (one undo step); saved, the song keeps it |
| 58 | Old bounce entries in the dialog | highlight notes with an AU and a VST3 plug-in on their tracks, right-click > BOUNCE: ALL FX; CANCEL while it renders; then again to the end; then Shift+Cmd+B (RESAMPLE) | the dialog shows the progress, the app keeps answering, CANCEL makes nothing; done: the new instrument (and the "what next?" choice) as before; RESAMPLE: the sliced instrument as before |
| 59 | A plug-in that can't load | (temporarily remove / rename one AU used on a highlighted track's instrument) bounce the highlighted notes ALL FX; then the same instrument in Mode C | nothing starts: the dialog names it; BOUNCE ANYWAY - INCOMPLETE makes an instrument named INCOMPLETE... and says so; Mode C: refused, nothing replaced; a plug-in on a track outside the highlight doesn't stop anything |
| 60 | Bounce races | start a long bounce and CANCEL at the very end (as the bar fills); open BOUNCE again (Cmd+B) while one renders | nothing made after the late CANCEL; Cmd+B shows the running bounce, not a new one |
| 61 | The range export's report | RENDER WAV > THE HIGHLIGHTED RANGE with nothing on the master, then with an effect on the master | first: the report and guide say EXACT (the MIX files add up to MASTER); then: MASTER IS THE MIX, naming the master's effect; a track with notes that came out silent is named |
| 62 | Range export, a plug-in that can't load | as 59, with RENDER WAV > THE HIGHLIGHTED RANGE | nothing written until EXPORT ANYWAY - INCOMPLETE; then the guide opens with WARNING - INCOMPLETE and the report says INCOMPLETE |

**Known restriction kept provisionally (CP19 review s4, not a defect to report):** while any trigger exists, RETURN B can't be routed into a
ducked group - DUB THROW can send every track to return B at any moment, so the app counts every track as able to reach it (the reason is
shown under the DUCK panel). RETURN A follows the sends you actually set. Redesign only after the Mac validation, if the review asks for it.

### Checkpoint 20 - render workers never killed: CANCEL, a plug-in that stops responding, closing, quitting (CP19 review s2)

What's New since Checkpoint 19: after CANCEL the dialogs say STOPPING until the render has really stopped (CANCELLED only then); a plug-in
stuck inside one block for 2 s is named in amber (NOT STOPPED: ... ISN'T RESPONDING); CLOSE puts a stopping dialog away; one render at a time
across BOUNCE, RESAMPLE, the highlighted notes, THE HIGHLIGHTED RANGE and RENDER WAV; RENDER THE RANGE opened again while exporting shows the
running export; quitting during a render stops it and waits; a stuck plug-in is named and a second quit then quits at once (song saved).
Test 45's "CANCEL stops at once" is replaced by 63 (it stops at its next block); test 49 is replaced by 66. Screenshots:
docs/design/production-workflow/PW05_mixer/render_cp20/ (before / after).

| # | What's new | Test | Expected result |
|---|---|---|---|
| 63 | CANCEL says what is true (replaces 45's wording) | Cmd+B on a long range with an AU or VST3 effect, BOUNCE, then CANCEL | the footer says STOPPING THE BOUNCE for a moment (usually too short to see), then the status line says BOUNCE CANCELLED - NOTHING MADE; nothing in the song or UNDO changed |
| 64 | One render at a time | start a long bounce; while it renders try RESAMPLE (Shift+Cmd+B), RENDER WAV > THE HIGHLIGHTED RANGE > EXPORT, and RENDER WAV > SONG (pick a file name) | each refused with "NOT STARTED: A BOUNCE IS RENDERING - WAIT FOR IT OR CANCEL IT FIRST" (RENDER WAV: "NOT RENDERED: ..." after the file name is picked - known, see CHECKPOINT_20 s8); nothing written |
| 65 | Range export reopened | EXPORT a long range; while it renders choose RENDER WAV > THE HIGHLIGHTED RANGE again; then let it finish | the running export is shown as it was (same folder, progress continuing), never restarted or doubled; it finishes and reports normally |
| 66 | Quit while rendering (replaces 49) | start a long bounce (or range export) with a plug-in; press Cmd+Q | the status line says QUITTING: STOPPING THE RENDER FIRST; the app quits within a moment, no crash report; reopened: nothing half-made, no LANES folder from the cancelled export |
| 67 | A plug-in that stops responding (only if you have one that hangs or takes seconds per block - otherwise NOT RUN, engineering covers it with a stalled probe) | bounce with it, CANCEL | after 2 s the dialog says NOT STOPPED: <its name> ISN'T RESPONDING in amber, with what to do; CLOSE puts it away and you can save; if it comes back: CANCELLED - NOTHING MADE; Cmd+Q: the status line names it, a second Cmd+Q quits at once (song saved; the next start may offer the autosave) |

**Build for these tests: 1.01.0-beta.3.1-pw.3** (run 51194705217, every native gate passed; DMG https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51194705217/artifacts/17608605900) - the pw.2 app with corrected tests only; the walkthrough
PW_OWNER_WALKTHROUGH_PW2.md applies unchanged. pw.2 (run 51175282633) failed one native check and stays downloadable for reference.

Fallback: if anything here fails, keep using the CP13 build (run 50937740186) or Mac R3 (run 49445325025), both unchanged; report the step and
what was heard or seen.
