# PW.6 — Unified modulation, POLAR navigation and the owner's studio corrections (24 Dec 2026)

**For the independent engineering and visual review.** Branch `pw/mod-v4`. Briefs: docs/tasks/PW6_UNIFIED_MODULATION_BRIEF_2026-12-24.md and
docs/tasks/PW6_CONTINUATION_AUTHORISATION_2026-12-24.md. Package A (the engine) has its own report: PW6_A_ENGINE_REPORT.md.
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
- **PR-AUD-009.** Intermittent before PW.6 too. It measures the whole process's heap, so a message from JUCE's timer thread inside that instant fails it. The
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
- **PARAMS' FILTER and envelope knobs can't be modulated.** The sample engine has no modulation input for them; VOL, OUT and PAN can. Adding it is an engine change, for
  the review to decide.
- **PARAMS' layout.** The approved page shows one arrangement for samples; the existing modules were kept and arranged side by side above the dock, with the knobs at the
  size the owner approved before (MF-006).
- **The mixer's bank.** The HTML shows one bank for the whole mixer; the brief (s2, s5) asks for one per channel and takes precedence. Built per channel.
- The navigation bar costs the pattern 32 px of height.
- An instrument's EQ page keeps the side panels and has no dock; its points are mapped from their right-click.
- MOD-01 and AUDIO-01 still need the owner. Test 26 (persistence) is still unverified. Earlier intermittent-audio diagnostics are kept, and nothing is declared resolved.
- Everything open in PW5_MODV4_BUILD_REPORT.md s10 carries over.

## 6. Owner acceptance checklist (for the build, once authorised)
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
