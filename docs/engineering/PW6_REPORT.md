# PW.6 — Unified modulation, POLAR navigation and the owner's studio corrections (24 Dec 2026)

**For the independent engineering and visual review.** Branch `pw/mod-v4`. Briefs: docs/tasks/PW6_UNIFIED_MODULATION_BRIEF_2026-12-24.md and
docs/tasks/PW6_CONTINUATION_AUTHORISATION_2026-12-24.md; the final corrections (section 7): docs/tasks/PW6_FINAL_CORRECTIONS_2026-12-25.md. Package A (the engine) has its own report: PW6_A_ENGINE_REPORT.md.
**Linux only: native NOT RUN.** No Mac build, merge to main or release was made. The PW.5 DMG is untouched.

## 1. What is implemented

| Item | Result |
|---|---|
| Fixed dock | One component on PARAMS, BUILT-IN EDIT, AU/VST EDIT, INSTR FX and every mixer insert's page. On the mixer MODULATION opens it, it follows the strip touched, and CLOSE gives the faders their whole travel back |
| Sources | LFO 1-8, DRAW 1-4 (points or freehand, straight or smooth), ENV 1-8 with DELAY, HOLD and a curve for A, D and R |
| Banks | One per instrument and one per mixer channel (16 tracks, 8 groups, SEND A / B, master) |
| Mapping | Drag a tab onto a control, or right-click it. A control of another bank, a choice or a circle is refused and says why |
| Rings | Thick, in the source's colour, with a live marker and "LFO 1 +42%" under the knob. The ring dragged is the depth it shows. The same on faders and bars |
| Matrix | MODULATION beside MIXER: every route in the song, edited there; OPEN goes to the control. Older modulators and PW.5's mixer bank are listed and removable |
| Hosted plug-ins | Five dials with LEARN, saved by parameter ID; the full list only with ALL PARAMETERS |
| Automation marks | AUTO on knobs, dials, faders, bars and the parameter list |
| Navigation bar | Permanent under the transport row; the instrument picker at the right; a greyed key's tip says why |
| PW6-C01 | The arrows now move the cursor while anything plays (cause below) |
| PW6-C02 | Cmd+I also takes the note under the cursor |
| PW6-C03 | Inserts: empty = chooser, built-in = its controls, plug-in = its window, Shift = Paula's page |
| PW6-C04 | PARAMS on a built-in synth opens its filter and envelopes |
| UI-01 | Minimising a plug-in's window puts it away; its slot brings it back in place |

### Causes found
- **C01 (failed twice).** FOLLOW is on by default, and while anything plays with FOLLOW on, the pattern took Up / Down and did nothing. PW.5 corrected only
  the BLOCK section's half of this. Reproduced by clicking every part of the BLOCK section and the pattern through a real window, then pressing real keys:
  52 cases, stopped, SONG and BLOCK play, FOLLOW on and off. The arrows now let go of FOLLOW and say so.
- **C02.** With notes highlighted, Cmd+I always opened. What did nothing was the cursor on one note with nothing highlighted, which looks highlighted.
  The owner's exact steps are not known, so this is the likely case, not a proven one.
- **UI-01.** The plug-in's window is a child of the app's window, and macOS doesn't minimise a child window by itself. This comes from reading the code:
  the black screen can't be reproduced on Linux.

## 2. The two investigations
- **Worst-case modulation cost.** An unused source still ran, so every bank paid for all twenty. Now a source that moves nothing doesn't run, except the one the
  dock shows and PW.5's own five LFOs (they share S&H's random numbers, so leaving them out would change old songs). At 48 kHz / 32 samples, all 91 banks present:

  | Case | Before | After |
  |---|---|---|
  | Nothing mapped | 105 us a block | 29 us |
  | 4 sources a bank, 4 routes each | 117 us | 40 us |
  | Everything on, 8 routes each (14,560 routes) | 234 us (36 % of a core) | the same |

  The last row is a fixed cost per block: about 4.5 % at the owner's 256 samples, and more than a core at 192 kHz / 32. Nothing was done about it: running the
  sources less often would change how songs sound.
- **PR-AUD-009** (as it stood at `6dc5c53`; corrected since: section 7, R04). Intermittent before PW.6 too. It measures the whole process's heap, so a message from JUCE's timer thread inside that instant fails it. The
  audio path itself allocated nothing in any run. Eight more runs: 8 passed, no allocation on any thread. **The check is unchanged.** Proposal for the review:
  repeat the window when another thread allocated in it, and keep failing at once on any allocation by the audio path.

## 3. Compatibility and migration
- Songs that use nothing new are written exactly as before. PW.5's bank file is read into the new places and written back byte for byte (COMPAT-032).
- New data uses IBNK / MBNK layout 3 and the REQUIRED chunk MCBK; PW.5 and earlier refuse such a song. The five dials are an optional chunk (HDIA).
- **PW.5's single mixer bank is kept, not split.** Splitting it could change a song's sound (one LFO's phase shared by several channels). It plays as it did and
  is listed in the matrix as MIXER (PW.5); nothing new is mapped into it.
- Shift-click on an insert no longer bypasses. BYPASS is on the right-click and on the effect's page.

## 4. Results (Linux)

| Check | Result |
|---|---|
| Full GUI suite (`ui2_test`), final code | **2109 / 2109** |
| `ctest -L engine`, GCC (heritage renders, robustness, processor included) | **20 / 20** |
| The other ctest entries (lab, profile, engine.*) | **23 / 23** |
| Clang / FMA preflight (`-mfma -ffp-contract=on`) | **20 / 20** |
| ASan + UBSan: the PW.6 GUI sections, the modulation engine, the file tests | no findings |
| TSan: 120 rounds of edits against a playing audio thread (59,818 blocks) | 0 warnings |
| macOS and Windows | **NOT RUN** |

- `ctest -L engine`, the Clang preflight and the sanitizers ran before the last GUI layout corrections; the engine code has not changed since. The full GUI suite was not
  run under the sanitizers, and the real VST3 test plug-ins can't be.
- The last look at the screenshots found four layout faults the suite does not check, all corrected: tiny knobs on an instrument's FX page, OPEN / REMOVE cut off at
  1024, a note over PITCH on PARAMS, and MODULATION not turning into CLOSE MODULATION.
- During the work 29 checks failed. Some were layout faults, corrected; the others expected the earlier layout and were changed to the approved one. Those changed
  expectations are worth a reviewer's look: `git diff 9bcd625 -- tools/gui_audit/ui2_test.cpp`.
- **Screenshots of the app:** evidence/pw6_2026-12-24/shots. The approved page at the same sizes: docs/design/unified-modulation-pw6/reference. Before:
  evidence/pw5_build_2026-12-24/shots.
- **Files changed:** `Source/ui` (dock, matrix, navigation, parameter list, pages), `Source/engine` (Modulation, ModTypes, MixerTypes, Song), `Source/SongFile.cpp`,
  `Source/PluginHost.*`, `Source/PluginWindowFront.*`, `Source/mac/PluginWindowFront.mm`, tests, README.md.

## 5. Remaining limitations
- **Native NOT RUN.** To check on the Mac: UI-01 (`Source/mac/PluginWindowFront.mm` changed and has not been compiled), real plug-ins' LEARN, C01 / C02 with a Mac
  keyboard, and NEW-070 (carried over).
- PARAMS' FILTER and envelope knobs: modulated since the final corrections (section 7, R01).
- **PARAMS' layout.** The approved page shows one arrangement for samples; the existing modules were kept and arranged side by side above the dock, with the knobs at the
  size the owner approved before (MF-006).
- **The mixer's bank.** The HTML shows one bank for the whole mixer; the brief (s2, s5) asks for one per channel and takes precedence. Built per channel.
- The navigation bar costs the pattern 32 px of height.
- An instrument's EQ page keeps the side panels and has no dock; its points are mapped from their right-click.
- MOD-01 and AUDIO-01 still need the owner. Test 26 (persistence) is still unverified. Earlier intermittent-audio diagnostics are kept, and nothing is declared resolved.
- Everything open in PW5_MODV4_BUILD_REPORT.md s10 carries over.

## 6. Owner acceptance checklist (for the build, once authorised)
**For studio testing use the walkthrough in section 10**: it covers these 28 steps and the review's additions, and it is where results are recorded. This table is kept as the engineering reference.

**What's new:** one modulation dock everywhere, a bank for every mixer channel, the matrix, the navigation bar, five dials for each plug-in, and corrections to tests 20, 23, 28, 42 and 44.

| # | Do this | Expected |
|---|---|---|
| 1 | Play the song with FOLLOW on. Click the pattern, press Down and Up | The cursor moves; FOLLOW goes off and the status line says so; the song plays on |
| 2 | Still playing, click different parts of the BLOCK section; Up / Down after each | The block steps each time |
| 3 | Drag over some notes, Cmd+I. Then click one note (nothing highlighted), Cmd+I | The instrument list opens both times |
| 4 | Cmd+Shift+I | SOLO, as before |
| 5 | Mixer: click an empty insert, a built-in effect, then a plug-in | The chooser; its controls; the plug-in's own window with the mixer still there |
| 6 | Shift-click the plug-in's insert | Paula's page: five dials and the dock |
| 7 | Minimise the plug-in's window (yellow button), then click its slot. Try it in full screen too | It disappears, no black screen, the sound goes on; it comes back where it was |
| 8 | PARAMS on a built-in synth, then BACK TO THE PLUG-IN, then EDIT | Filter and envelopes; its settings; its panel |
| 9 | BUILT-IN EDIT: drag LFO 1's tab onto a knob, then play | A thick ring with a moving marker and "LFO 1 +..%" |
| 10 | Drag the ring, then the knob | The ring changes the amount only; the knob its value only |
| 11 | LFO 1: RATE MODE SYNC, RATE 1/4, TRIGGER FREE; play busy notes | It keeps time and never restarts on a note |
| 12 | TRIGGER: INSTRUMENT, FROM another instrument | It restarts on that instrument's notes only |
| 13 | DRAW 1: draw freehand, map it, save, reopen | The same shape, still moving the control |
| 14 | ENV 1: change the A, D and R CURVE | The picture and the sound bend |
| 15 | Mixer: MODULATION; touch tracks 1 and 5; map LFO 1 on each; CLOSE | Each has its own LFO 1; after CLOSE the faders are full length |
| 16 | A plug-in synth: LEARN under dial 1, move a control in its window; drop LFO 1 on the dial | The dial takes its name and value; its ring moves |
| 17 | Right-click the dial, AUTOMATE; draw a curve; play | The dial says AUTO and moves |
| 18 | MODULATION (beside MIXER): change an amount, switch a route off, REMOVE one, OPEN another | Each does just that; OPEN shows the control's page |
| 19 | An older song with a modulated Pro-L 2 parameter: remove that route in the matrix while playing | The control stops at its own value |
| 20 | Play and watch the mixer's master meter and the top bar's; move MONITOR | They agree; MONITOR changes neither |
| 21 | Save and reopen a song using all of this (test 26) | Everything as it was |
| 22 | A sample with a bassline or break, filter on LOW: drop LFO 1 on CUT, ENV 1 on RES, then play | You hear the filter move; the marker on the ring follows it |
| 23 | Drop LFO 2 on VOL ENVELOPE's DEC and on the filter's ATK; then the same on a built-in synth and on a plug-in synth (FILTER AND ENVELOPES...) | The notes get shorter and longer; the attack softens and sharpens |
| 24 | PAULA SVF: right-click DRV. Then pick another MODEL and map it | Refused, with the reason; then it works |
| 25 | While a song plays with LFO 1 on one of a plug-in's parameters: LEARN under another dial, move a different control in the plug-in's window | The control you moved is learned, never the modulated one. Try it with Pro-L 2 and two or three of your usual plug-ins |
| 26 | LEARN, then Esc. (If a plug-in moves several parameters at once, nothing is learned and the status line says so.) LEARN, then PICK IT FROM THE LIST... on a dial's right-click | Cancelled; then the parameter you click is taken |
| 27 | Your one finished song with older modulation: play it, open MODULATION, REMOVE one older route while it plays | It sounds as before; that movement stops, everything else goes on |
| 28 | A full project at 48 kHz / 256 with plenty of modulation | No crackles; note the CPU figure at the top right |

## 7. Final corrections (25 Dec 2026)
Brief: docs/tasks/PW6_FINAL_CORRECTIONS_2026-12-25.md (PW.6 provisionally accepted; R01-R05). The interface was not redesigned.

### R01 - an instrument's filter and envelopes modulated
- **What can be moved:** CUT, RES, AMT, KEY, DRV, MIX, the character knob, both envelopes' ATK / DEC / SUS / REL, and WIDTH. On samples, built-in synths and hosted plug-in instruments.
- **How:** new parameters of the instrument's strip target (2400 + instrument, params 3-18), so the bank, dock, rings, matrix, undo, duplicate and reorder treat them as any other control.
  An amount is a part of the knob's travel (CUT and the times move by ratio). Offsets are ramped across the block; settings are taken every 16 samples, as the filter already did, and the volume SUSTAIN every sample.
- **Nothing else changed:** an instrument with none of these routes runs the code it ran before (the heritage renders check it). PATTERN filter commands still win, and are moved from where they set the filter.
- **File:** a song with such a route is written at bank layout 3, which PW.5 refuses. Every other song is written as before.
- **Heard one block after the source,** as VOL, OUT and PAN already are. REL is read when the note is let go.
- **Not modulated, and why:** **MONO** (its lowest step is a switch, and moving it redesigns the crossover's filters while they run); **PITCH** (whole semitones, read at the note), **FINE**, SEMI and LINES (number boxes with no ring in the approved design);
  **DRV / MIX** on PAULA SVF and **CHAR** on the non-character models (that filter has no such stage: refused, with the reason).

### R02 - older modulation, as the reduced scope
No change was needed. Older routes are listed in the matrix and removed one at a time; a removed one stops at once, the rest, the bank's routes and the automation stay. New assignments go into the banks. Nothing is converted.

### R03 - LEARN
- It takes the control the plug-in says was **grabbed** in its window, once it moves. The value alone can't tell: an Audio Unit reports Paula's own modulation as a change too.
- A plug-in that sends no such notice: the one parameter that moved, never one the song moves (route, automation, knob command, MACRO), one already moving by itself, or a meter. If several moved, none is taken, however far each went, and LEARN stays armed and says so (tightened 25 Dec after the review: it could still pick one that moved four times as far as the next; the same now for several grabbed at once, an X / Y pad).
- Armed: the key is lit (MOVE IT...) and the title says what to do. It ends after learning, and on Esc, the key again, another plug-in or leaving the page.
- By hand: PICK IT FROM THE LIST..., or PUT IT ON DIAL 1-5 in ALL PARAMETERS. The parameter is kept by its ID, as before.
- The older LEARN keys (KNOBS AND AUTO, LEARN AUTO A / B) are unchanged.

### R04 - PR-AUD-009
The check now judges the audio path by that thread's own calls: no allocation and no free at all, even balanced ones, which the old check could miss. The process's heap is still watched: it may only grow by what other threads are seen asking for. Four planted controls prove both sides:
a block kept on the audio path and one made and given back there are caught, another thread's isn't blamed on it, and growth nobody asked for is caught. 12 of 12 runs passed. **Linux only for the malloc counts;** macOS and Windows count `operator new` as before.

### R05 - performance
The unused-source optimisation is kept, and the engine wasn't redesigned. New `profile.studio`: a whole song - 16 tracks, 16 instruments, four subgroups, 39 built-in and 4 stand-in hosted effects, 18 automation lanes - with and without 28 banks and 174 routes.

| Rate / block | Without modulation | With it | The modulation |
|---|---|---|---|
| **48 kHz / 256** | 1.52 ms (28.6 %) | 1.80 ms (33.7 %) | 5.1 % of a core |
| 48 kHz / 128 | 0.79 ms (29.5 %) | 0.95 ms (35.6 %) | 6.1 % |
| 48 kHz / 512 | 2.95 ms (27.7 %) | 3.44 ms (32.3 %) | 4.6 % |
| 96 kHz / 256 | 1.49 ms (55.7 %) | 1.76 ms (66.1 %) | 10.4 % |

Mean time a block and the share of one core; no late block in this run, no allocation in any. Four later runs, when the shared machine was busier, spread widely (48 kHz / 256: 27-34 % with modulation, 2 late blocks in one run; at 96 kHz some late blocks
both with and without modulation). All are in evidence/pw6_final_2026-12-25/studio_load_linux.txt. They say the load is ordinary; they don't settle the Mac.

Measured on this Linux machine, **not** on the M2 Max; it runs in the native profile step at the next build. Hosted plug-ins are stand-ins. The known extreme (every source of all 91 banks on, 14,560 routes) is unchanged: section 2.

### Results of the final corrections (Linux)

| Check | Result |
|---|---|
| Full GUI suite (`ui2_test`) | **2119 / 2119** |
| Every ctest entry, GCC (engine, heritage, files, processor, lab, profiles) | **44 / 44** |
| Clang / FMA preflight, engine label | **20 / 20** (engine.all run again whole after the environment restarted during it) |
| `shapemod`: each knob routed against the knob set there, on samples and plug-in instruments | 34 / 34 identical; back exactly when the route goes; no jump; 0 allocations |
| ASan + UBSan: the engine's modulation, the file tests, the PW.6 GUI sections | no findings |
| TSan: edits, the new destinations included, against a playing audio thread | 0 warnings |
| macOS and Windows | **NOT RUN** |

- Three existing LEARN checks now send the gesture a plug-in's window sends; before, they only changed the value. The PR-AUD-009 check was replaced as described in R04.
- A screenshot showed the new rings cut off at the top of small knobs: corrected (`Widgets.cpp`).
- Evidence and screenshots: evidence/pw6_final_2026-12-25.

**Needs the Mac:** LEARN with real AU and VST3 plug-ins (their gestures), the load on the M2 Max, UI-01's window code (never compiled), C01 / C02 on a Mac keyboard, and NEW-070.

## 8. The Mac build `1.01.0-beta.3.1-pw.6` (25 Dec 2026): two gates failed, no DMG
Authorised: docs/tasks/PW6_MAC_BUILD_AUTHORISATION_2026-12-25.md. **One run was made. It was not repeated, and no test was changed.**

| | |
|---|---|
| Run | [51788505661](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51788505661), 12:56-14:04 UTC, macOS only |
| Commit | `6a492fc295bf5b5e8069a37743e9ded97c3c7e1b` on `integration/pw6-mac`: the version label alone on `pw/mod-v4` `5fa8025` (code `2a8e352`) |
| Before it (Linux) | ui2_test 2119 / 2119 on `2a8e352`; ctest 44 / 44 and Clang / FMA 20 / 20 on `594aefa`, their app entries again after the LEARN change (19 / 19 each; no engine file changed) |

| Gate | Result |
|---|---|
| Build, arm64 + x86_64 (the plug-in window's Mac code compiled for the first time) | Passed |
| Native engine tests, heritage and file compatibility included | **20 / 20** |
| Native profiles | 15 / 15 |
| Signing | Ad-hoc: the repository has no Developer ID secrets, so **not notarised** (as every build so far) |
| The app zip | Made and uploaded |
| **Disk image** | **FAILED:** `hdiutil: create failed - Resource busy`. No DMG, so no DMG checksum |
| **Native GUI checks** | **FAILED: 2121 / 2138, 17 failed** |

### The disk image
macOS's own `hdiutil` was busy on the runner, and its helper process was still there at the end of the job. The app had been signed, checked and zipped before that. Nothing in the app or in the packaging script changed since PW.5, where the same step worked.

### The 17 GUI failures: the runner's display, not a fault found in the app
The runner's display is 1024 x 681 usable. The new PW.6 checks click through real windows of up to 1440 x 940.
- JUCE on the Mac accepts a click only where the window really is on the screen. Clicks past the display's edge were dropped, and the checks that depend on them failed.
- POLAR's smallest window is 1280 x 800. The Mac enforces that on a real window, so the "1024 x 700" case was not that size. The Linux test display doesn't enforce it.
- **Proof:** with those two limits imposed on Linux, the same 16 checks fail with the same words and numbers, line for line (evidence/pw6_build_2026-12-25/small_display_experiment_result.txt).
- **NEW-070 is the 17th, and is now explained:** the test puts the plug-in's window partly off this small display (577 + 480 px on 1024), and reopening it moves it back inside, 8 px from the edge, as designed. The printed positions (536, 478) are exactly that, and Linux with a display that size does the same.

**These checks are therefore not validated on the Mac:** at one size or more, the navigation bar's far keys, drag and drop, the matrix, CLOSE in the mixer's dock, and inserts on SEND A and the master.

### What the Mac did confirm (diagnostic only, because an earlier gate failed)
Read from the log, which prints only failures and the total (2138: 19 more than Linux, the Mac's own checks). A check that said NOT RUN would show only in `ui2_test.txt`, inside the native-gui-macos artifact, which can't be downloaded here.
- BLOCK navigation and Cmd+I by real keys (C01 / C02); LEARN and every R01-R03 check; the plug-in window checks with the VST3 test plug-ins and Apple's AUs, NEW-070 apart; the master meters' agreement.
- Putting a plug-in window away and bringing it back in place, on tracks, groups and SEND A (at 1280 x 800). This was done by the test's call: **the yellow button itself was not pressed.**
- The studio song at 48 kHz / 256 on the runner: 0.85 ms a block without modulation, 1.00 ms with it (18.8 % of a core), no late block, no allocation. At 96 kHz / 256: 35.5 %, 3 late blocks. The M2 Max itself is not measured.

### Proposed corrections (not made; for the review)
1. **ui2_test:** the real-window checks bring the point they click onto the display first; the smallest case uses POLAR's real minimum; the NEW-070 check places its window inside the display. No check removed or loosened. The Mac's two limits become a switch for the Linux run, so this is caught before a paid build. Whether macOS lets the test move the window far enough is the one thing Linux can't show.
2. **build.yml, Disk image step:**
```diff
-          hdiutil create -volname "Twisted Tracker" -srcfolder dmg -ov -format UDZO TwistedTracker-macOS.dmg
+          for try in 1 2 3 4; do   # (run 51788505661: "Resource busy" - the runner's own disk image service)
+            hdiutil create -volname "Twisted Tracker" -srcfolder dmg -ov -format UDZO TwistedTracker-macOS.dmg && break
+            [ "$try" = 4 ] && exit 1; sleep 15
+          done
```
A second run would take about 70 minutes and needs the owner's authorisation.

## 9. The second Mac build (25 Dec 2026): a DMG, and one GUI check failed
Authorised by the owner at 14:20, before ChatGPT reviewed section 8's corrections. **An owner-testing build, not a reviewed one.**

| | |
|---|---|
| Run | [51800112596](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51800112596), macOS only |
| Commit | `a1446fc2bdeb1915d3eb3c3b05457c2c7ed344a0` on `integration/pw6-mac-r2` (code `4d69fcb`; **the app's own code is the first build's**, `2a8e352`) |
| DMG | [TwistedTracker-macOS-DMG](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51800112596/artifacts/17855928442); `hdiutil verify`: VALID |
| DMG SHA-256 | `72a5a45dd4b64b5d078a2c0086532b4994db6dcf441eb1959edd4cfdee05e292` (printed by the run; not downloaded or opened here) |
| Signing | Ad-hoc, not notarised (no Developer ID secrets, as before) |

| Gate | Result |
|---|---|
| Native engine tests | **20 / 20** |
| Native profiles | 15 / 15 |
| Disk image | Made (NEW-074 did not come back) |
| **Native GUI checks** | **FAILED: 2137 / 2138.** All 17 of the first run's failures pass, NEW-070 included |

**The one failure is in the test (NEW-075), not found in the app.** The keyboard sweep reported that Insert, on the LIVE page, moved the pattern's cursor to line 0. The key before it, `1`, launches a block there, as it should. The song then plays, and FOLLOW moves the cursor at the
screen's next tick. On the Mac that tick fell just as Insert was pressed. On Linux one tick moves the cursor with no key pressed at all, and 60 ms of waiting gives the Mac's line word for word. The check passed in the first Mac run with the same app.
Corrected after the build: the sweep stops the block it launched before pressing the next key. Proven with the same 60 ms wait. **The gate still counts as failed; no further build was started.**

**What changed since section 8's proposal.** The large test windows are shown at half size, whole on the display, instead of being moved: macOS may refuse to move a title bar off the top. `UI2_MAC_DISPLAY=1` imposes the Mac's display rules on a Linux run.

**The studio song, on the runner:** 48 kHz / 256: 0.69 ms a block without modulation, 0.79 ms with it (**14.8 % of a core**); 48 kHz / 128: 15.4 %; 96 kHz / 256: 28.8 %. No late block, no allocation. The M2 Max is still to be measured by ear and by the CPU figure (checklist 28).

**Still only the owner can check:** the yellow button itself, LEARN with real plug-ins, and everything in section 6.

## 10. Independent review: accepted for owner studio testing (25 Dec 2026, 16:45)
docs/tasks/PW6_INDEPENDENT_REVIEW_2026-12-25.md. Run 51800112596's DMG (`a1446fc`) is accepted as **an owner-testing candidate, not a fully validated production release**.

- **The run's result does not change:** native GUI FAILED, 2137 / 2138. NEW-075's diagnosis and test-only correction are accepted; its **native confirmation is outstanding** until the next authorised Mac build, which must include the test.
- **NEW-070, 073 and 074:** the review confirms the first run's 17 native GUI failures corrected; the register shows NEW-070 CORRECTED (the test's own window position).
- **No further paid build, merge, release or redesign is authorised.** A later build consolidates corrections from owner testing. The PW.5 DMG stays the fallback.
- **Walkthrough:** [PW.6 studio walkthrough and acceptance checklist](https://claude.ai/artifact/FdQucLP9MVcPTxDTbfTKb4) (the owner's private document; 40 tests, every result NOT TESTED at issue).

| Group | Section 6 steps | Added by the review's list |
|---|---|---|
| A1-A10 What the owner reported in PW.5 | 1-8, 20 | BLOCK arrows stopped; groups, sends and master inserts |
| B1-B9 Instrument modulation | 9-14 | Right-click MAP / INVERT / REMOVE; SONG and MANUAL triggers; two instruments' banks |
| C1-C4 Filter and envelopes | 22-24 | |
| D1-D5 LEARN and automation | 16, 17, 25, 26 | |
| E1-E4 Mixer banks and navigation | 15 | Group, send and master banks; the navigation bar |
| F1-F3 Modulation list | 18 | Search; + ADD ROUTE |
| G1-G5 Older songs, saving, stability | 19, 21, 27, 28 | 10 minutes' playback on the M2 Max |

PW.5's owner passes (15, 19-23, 27-41, 43, 45-52) carry forward. **Every owner-reported item stays open until the owner's results are in.**
