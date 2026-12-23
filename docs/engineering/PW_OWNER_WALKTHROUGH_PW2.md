# Paula's Revenge - owner walkthrough for the Mac validation builds 1.01.0-beta.3.1-pw.2 / pw.3

Incremental: only what changed since the last build you downloaded - the CP13 Mac validation build 1.01.0-beta.3.1-pw.1
(run 50937740186). Anything not listed here was accepted before and needs no retest. Each step has the result to expect; the
numbers (#) are the rows of PW_NATIVE_VALIDATION_CHECKLIST.md, where the full wording lives. Screenshots are under
`docs/design/production-workflow/` (shortened below to `pw/`). They are Linux renders of POLAR at 1440 x 940 - the Mac shows
the same layout with macOS fonts.

**Build to test: pw.3** (run 51194705217, every native gate passed) - DMG: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51194705217/artifacts/17608605900. The same app as pw.2: no production code
changed, only the tests were corrected (PRODUCTION_WORKFLOW_CHECKPOINT_20A.md). **Earlier:** run 51175282633 made the pw.2 DMG (https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51175282633/artifacts/17599906119),
but the run **failed one native check** (the ducking safety net's planted step - section 6 below; see PRODUCTION_WORKFLOW_CHECKPOINT_20.md
s5 / s6). It is **not a validated candidate**: use it only if the independent review and you decide to test before a corrected build.
**Fallbacks, unchanged:** the CP13 build (run 50937740186) and Mac R3 (run 49445325025).

**What you need:** one of your own songs with a kick and bass tracks; one AU and one VST3 effect, and an AU or VST3 instrument; a
few minutes per section. Record PASS / FAIL with the # and what you saw or heard.

**Status of everything here:** implemented; automated tests pass on Linux and natively on macOS (pw.3: 1876 / 1876 GUI checks, engine 19 / 19);
DSP-Lab has not verified it; nothing is owner-accepted until you say so.

---

## 1. The main mixer's subgroup buttons (item 13) - #25, #37

Open the MIXER. Under each track's PAN there are eight keys, **G1 - G8**.

1. On a track press **G3**: the key lights and the track now plays through group 3. Press **G3** again: back to the master.
2. Press **G2**, then **G5**: only one is lit at a time. UNDO / REDO step through each change.
3. Save, close, reopen: the same keys are lit, and the track is heard once (never doubled).

Screenshot: `pw/PW05_mixer_subgroups/poc/owner_testing_cp15/after_mixer_1-8_1440x940.png` (before: `before_mixer_1-8_1440x940.png`).

## 2. The subgroup mixer looks and works like the track mixer - #26, #27, #28, #29

Press **GROUPS** (beside DUCK).

1. Each group strip is built like a track strip: name, EQ, the 8 inserts, sends A / B with PRE / POST, BAL, G keys, fader, M, S. The
   returns and the master come after the groups. A group's own key, and keys that would make a loop, are greyed.
2. Open a group's **EQ**: its own EQ page; play a track routed into it and hear it. `< >` goes round the 8 groups.
3. Route RETURN A into G2 (its G2 key) with a reverb on A: the reverb is heard through group 2 - its fader, M and S act on it. Then
   raise group 2's send A: it stays at zero and the status line says it would loop.

Screenshots: `pw/PW05_mixer_subgroups/poc/owner_testing_cp15/after_groups_1440x940.png`, `pw/PW05_mixer_subgroups/poc/cp16_subgroup_completion/`.

## 3. Longer fader travel, FULL / FADERS - #37, #38

1. The mixer at 1440 x 940 and full screen, in 1-8, 9-16, ALL 16 and GROUPS: all 8 inserts on every strip in compact rows; the faders
   and meters are noticeably longer than in pw.1.
2. Press **FADERS**: only the insert rack goes and the faders get longer still - nothing in the sound changes, no undo step. **FULL**
   brings the rack back. Quit and reopen: the choice is kept.

Screenshots: `pw/PW05_mixer_subgroups/poc/cp17_full_faders/cp17_full_1-8_1440x940.png` and `cp17_faders_1-8_1440x940.png`.

## 4. EQ-only pages - #32, #30, #31

1. Open a track's, a group's, a return's and the master's **EQ**: the EQ fills the page (hover shows Hz, note, cents, gain); no
   inserts, sends or fader there - those stay on the strips.
2. On any EQ page: **BYPASS** (heard flat), **B** then back to **A**, **COPY A TO B**, **PRESETS > SAVE AS PRESET...**, then load it on
   another EQ page. Save and reopen: kept.

Screenshots: `pw/PW04_fx_eq_workflow/poc/item12_eq_only/after_channel_eq_1440x940.png` (before: `before_channel_eq_1440x940.png`),
`pw/PW04_fx_eq_workflow/poc/item40_eq_ab_presets/cp16_item40_master_eq_ab_presets_polar.png`.

## 5. Modulation workflow - #33, #10, #40, #41, #42

1. On a FILTER: right-click **CUTOFF > A NEW LFO**; set its AMOUNT - the knob's arc shows the range. Make a RANDOM on the MODULATION
   page moving RESO; back on the effect, **MORE 1** lists it and edits it there.
2. Right-click an LFO's RATE, pick another modulator: it moves the RATE (the knob shows M); undo / redo; save and reopen.
3. GROUPS: right-click a group's fader > **AUTOMATE ITS VOLUME**, draw a ramp, play - the group follows it. MODULATION > ADD TARGET... > A
   GROUP'S VOLUME, SENDS OR BALANCE... - the group's balance moves. A send that would loop is not offered.

Screenshots: `pw/PW09_modulation_automation/poc/item33_contextual/cp16_item33_2_lfo_assigned_on_its_tab_polar.png`,
`cp16_item33_4_more_tab_random_in_section_polar.png`; `pw/PW09_modulation_automation/poc/d8_links/after_linked_1440x940.png`.

## 6. Subgroup sidechain ducking - #53, #54, #55, #57

1. Put the bass tracks into **G3** (their G3 keys). Open **DUCK**, click the kick's number at the top and **G3** in the DUCKED row. Play:
   the whole bass group dips under each kick, in time with the kick as you hear it - also with a latent plug-in on the group - and its
   reverb send dips with it. One undo step.
2. With G3 ducked, try: putting the kick into G3; making a bass track a trigger; routing RETURN A into G3 and raising the kick's SEND A
   from zero. Each is **refused**: nothing changes, UNDO has no new step, and the full reason appears under the DUCK panel.
3. Duck both track 5 and G3 (track 5 inside G3): track 5 dips once, no deeper than the rest of the group.
4. **Known restriction, kept for now:** while any trigger exists, RETURN B can't go into a ducked group, because DUB THROW can send every
   track to return B at any moment. The DUCK panel says so. Not a defect to report.

Screenshots: `pw/PW05_mixer/duck_cp19/duck_1_group_ducked_1440x940.png`, `duck_2_refused_1440x940.png` (before: `duckbefore_*`).

## 7. LINE UP and older songs' timing - #56

1. Open an older song with a duck and a latent plug-in on a ducked track: **LINE UP** is off and it plays exactly as before (the dip a
   little early). Turn LINE UP on: the dip lines up with the kick. UNDO: back as it was.
2. A new song: LINE UP is lit from the start. Save and reopen: as you left it. (A song using the new ducking data won't open in older
   builds, which say so.)

Screenshot: `pw/PW05_mixer/duck_cp19/duck_3_line_up_1440x940.png`.

## 8. Bounce modes A, B and C - #43, #44, #47, #48, #50, #60

1. Highlight notes of one instrument with effects; **Cmd+B**; ONE INSTRUMENT. NORMALISE shows **OFF**.
2. **A**, BOUNCE: a new instrument with the effects printed in; your notes unchanged. **B**: a new instrument, its raw sound with the EQ
   and effects copied. Each one undo step.
3. **C** on an instrument used only there: it becomes its bounce, its notes one C-3; UNDO puts it all back. C on one used in another block
   too: the places are listed and BOUNCE waits until you choose **CLONE AND REMAP** or **REPLACE EVERYWHERE** - nothing is chosen for you.
4. With an AU and a VST3 effect: while it renders, move the window and open a menu - the app keeps answering. Type a note in the range
   while it renders: "NOTHING MADE: THE SONG CHANGED WHILE IT RENDERED".
5. Cmd+B while one renders: the running bounce is shown, not a new one.

Screenshots: `pw/PW08_bouncing/app_cp17/cp17b_1_mode_a_1440x940.png` to `cp17b_5_mode_c_clone_chosen_1440x940.png`.

## 9. Resampling - #58

1. Highlight notes with an AU and a VST3 plug-in on their tracks; right-click > **BOUNCE: ALL FX**: it renders in the dialog with
   progress and CANCEL; done, the new instrument and the "what next?" choice as before.
2. **Shift+Cmd+B** (RESAMPLE): the same dialog renders it; the sliced instrument as before (a slice a beat, in time at any tempo).

Screenshot: `pw/PW08_bouncing/app_cp17/cp17b_6_highlighted_notes_1440x940.png`.

## 10. Multi-lane export (RENDER WAV > THE HIGHLIGHTED RANGE) - #51, #52, #61, #65

1. Highlight a few lines of tracks 1-3 (one into a group, one with a plug-in); **RENDER WAV > THE HIGHLIGHTED RANGE**; pick 48000 HZ and
   24-BIT, CHOOSE WHERE..., EXPORT. A new "<name> LANES" folder: a WAV per track, return, group and the master, all the same length and
   lined up - drop them into Ableton and they line up.
2. With nothing on the master, the report and `00 LANES GUIDE.txt` say **EXACT** (the MIX files add up to MASTER); with an effect on
   the master: **MASTER IS THE MIX**, naming it.
3. EXPORT twice: the second goes into "<name> LANES 2", the first untouched. While one exports, choose THE HIGHLIGHTED RANGE again: the
   running export is shown, never restarted or doubled.

Screenshots: `pw/PW08_bouncing/app_cp18/range_2_range_panel_1440x940.png`, `range_4_range_rendering_1440x940.png`.

## 11. Cancellation and plug-ins that can't load or stop responding - #59, #62, #63, #64, #66, #67

1. **Can't load:** temporarily rename one AU used on a highlighted track's instrument; bounce the highlighted notes ALL FX: nothing starts,
   the dialog names it; **BOUNCE ANYWAY - INCOMPLETE** makes an instrument named INCOMPLETE... and says so. Mode C is refused. A plug-in on
   a track outside the highlight stops nothing. The same in THE HIGHLIGHTED RANGE: nothing written until **EXPORT ANYWAY - INCOMPLETE**,
   and the guide opens with WARNING - INCOMPLETE.
2. **CANCEL:** during a long bounce the footer says STOPPING for a moment, then the status line says CANCELLED - NOTHING MADE. Nothing
   in the song or UNDO changes. A cancelled range export leaves no folder.
3. **One at a time:** while a bounce renders, RESAMPLE, THE HIGHLIGHTED RANGE > EXPORT and RENDER WAV > SONG are refused, saying why.
4. **Quit while rendering:** Cmd+Q during a long bounce: QUITTING: STOPPING THE RENDER FIRST, then the app quits within a moment.
5. **A plug-in that stops responding** (only if you own one that hangs or takes seconds per block - otherwise mark NOT RUN; engineering
   tests it with a stalled probe): after CANCEL, within 2 s the dialog says in amber **NOT STOPPED: <name> ISN'T RESPONDING**, with what
   to do. **CLOSE** puts it away so you can save. If it comes back: CANCELLED - NOTHING MADE. Cmd+Q names it; a second Cmd+Q quits at once
   with the song saved (the next start may offer the autosave too).

Screenshots: `pw/PW05_mixer/render_cp20/stallafter_1_cancel_pressed_2s_later_1440x940.png` (before:
`stallbefore_1_cancel_pressed_2s_later_1440x940.png` - it said CANCEL STOPS AT ONCE while the plug-in was still stuck),
`stallafter_3_range_cancel_pressed_2s_later_1440x940.png`.

---

**General checks for this build (#11, #12, #20 - #22 as for pw.1, only if something above feels different):** your own finished songs open,
play and render as in pw.1; no dropouts at your usual buffer size; memory steady over 10 minutes.
