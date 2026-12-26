# PW.6 studio walkthrough and acceptance checklist

Dec 25, 2026 · @Jamie

PW.6 is ready for your studio testing. It is a test build, not a finished release: 2137 of 2138 Mac interface checks passed, and the one that failed was traced to the test itself.

## Before you start

1. Download the DMG from [run 51800112596](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51800112596/artifacts/17855928442) (sign in to GitHub first) and unzip it.
2. Drag Twisted Tracker onto Applications. macOS will block it the first time: open System Settings > Privacy & Security and click **Open Anyway**.
3. Keep the PW.5 DMG. It is your way back.
4. **Copy your songs first, and use SAVE AS.** PW.5 can’t open a song that uses the new modulation.
5. Set the audio to 48 kHz and a 256-sample buffer.

Have these open or to hand:

- A busy song that uses samples, a built-in synth and a plug-in synth
- Your one finished song that has older modulation
- Pro-L 2, and two or three other plug-ins you use often

Pick a result for each test, and add a note where something is wrong or feels wrong. You can stop after any group and come back.

## A. What you reported in PW.5

Start here: these are the faults you found, and they need your confirmation before they can be closed.

| Test | Do this | You should get | Result | Notes |
| --- | --- | --- | --- | --- |
| A1 | Play the song with FOLLOW on. Click the pattern, then press Down and Up | The cursor moves, FOLLOW goes off and the song plays on | Pass |  |
| A2 | Still playing, click different parts of the BLOCK section. Press Up and Down after each. Repeat with the song stopped | The block steps every time | Fail |  |
| A3 | Highlight some notes and press Cmd+I. Then click a single note, with nothing highlighted, and press Cmd+I | The instrument list opens both times | Pass |  |
| A4 | Press Cmd+Shift+I | SOLO, as before | Pass |  |
| A5 | In the mixer, click an empty insert, then a built-in effect, then a plug-in. Try a track, a group, a send and the master | The effect list, the effect’s controls, then the plug-in’s own window with the mixer still showing | Pass |  |
| A6 | Shift-click the plug-in’s insert | Its page in the app: five dials and the modulation dock | Pass |  |
| A7 | Press the **yellow button** on a plug-in’s window while the song plays, then click its slot | The window goes, with no black screen, and the sound carries on. It comes back where it was | Pass |  |
| A8 | Repeat A7 with the app in full screen | The same | Fail | When i minimise the pluging winodw the app goes to the task bar and i cant open it again |
| A9 | Play and compare the mixer’s master meter with the one in the top bar. Then turn MONITOR | They agree. MONITOR changes what you hear, but neither meter | Pass | But a mixers channel doesnt match the master, if im in the red on a mixer channel, it not the same on the master out? |
| A10 | Open PARAMS on a built-in synth, then BACK TO THE PLUG-IN, then EDIT | Filter and envelopes, then its settings, then its panel | Pass |  |

## B. Modulation on an instrument

This replaces the PW.5 modulation tests you deferred (1-14, 16-18, 24 and 25).

| Test | Do this | You should get | Result | Notes |
| --- | --- | --- | --- | --- |
| B1 | Open a built-in synth with BUILT-IN EDIT. Drag **LFO 1**’s tab onto a knob, then play | A thick ring with a moving marker, and “LFO 1” with its amount | Pass |  |
| B2 | Drag the ring, then the knob | The ring changes only the amount; the knob changes only its own value | Pass |  |
| B3 | Right-click another control, choose MAP MODULATION... and pick LFO 2. Then use INVERT, then REMOVE | It maps, moves the opposite way, then stops at the control’s own value | Pass |  |
| B4 | On LFO 1 set RATE MODE to SYNC, RATE to 1/4 and TRIGGER to FREE, then play busy notes | It keeps time and never restarts on a note | Pass |  |
| B5 | Set TRIGGER to INSTRUMENT, FROM another instrument | It restarts only on that instrument’s notes | Pass |  |
| B6 | Set TRIGGER to SONG and restart the song a few times. Then set it to MANUAL and press TRIGGER NOW | SONG gives the same movement each time; MANUAL restarts only when you press | Pass |  |
| B7 | On **DRAW 1**, draw a shape freehand and map it | The control follows your shape | Pass |  |
| B8 | On **ENV 1**, change the A, D and R CURVE | The picture and the sound both bend | Pass |  |
| B9 | Set LFO 1 differently on two instruments | Each keeps its own settings; changing one leaves the other alone | Pass |  |

## C. Filter and envelopes

These controls could not be modulated before PW.6.

| Test | Do this | You should get | Result | Notes |
| --- | --- | --- | --- | --- |
| C1 | Take a sample with a bassline or break, filter on LOW. Drop LFO 1 on CUT and ENV 1 on RES, then play | You hear the filter move, and the marker follows it | Pass |  |
| C2 | On the same sample, drop LFO 2 on VOL ENVELOPE’s DEC and on the filter’s ATK | Notes get shorter and longer; the attack softens and sharpens | Pass |  |
| C3 | Repeat C2 on a built-in synth (PARAMS) and a plug-in synth (FILTER AND ENVELOPES...) | The same | Pass |  |
| C4 | With the PAULA SVF filter, right-click DRV. Then choose another MODEL and map it | Refused, with the reason; then it works | Pass |  |

## D. Plug-ins: LEARN and automation

Try D1 with Pro-L 2 and two or three plug-ins you use often. Automated checks could not cover real plug-ins.

| Test | Do this | You should get | Result | Notes |
| --- | --- | --- | --- | --- |
| D1 | Press LEARN under dial 1, then move a control in the plug-in’s window. Drop LFO 1 on the dial | The dial takes that control’s name and value, and its ring moves | Pass |  |
| D2 | While LFO 1 is moving one plug-in control, press LEARN under another dial and move a **different** control | It learns the one you moved, never the modulated one | Pass |  |
| D3 | Press LEARN, then Esc | Cancelled; nothing changes | Not Sure | Only works when you click back into paula |
| D4 | Right-click a dial, choose PICK IT FROM THE LIST... and click a parameter | The dial takes that parameter | Pass |  |
| D5 | Right-click a dial, choose AUTOMATE, draw a curve and play | The dial says AUTO and moves with the curve | Pass |  |

## E. Mixer banks and navigation

| Test | Do this | You should get | Result | Notes |
| --- | --- | --- | --- | --- |
| E1 | In the mixer, open MODULATION. Map LFO 1 on track 1 and on track 5 with different rates | Each track has its own LFO 1 | Pass |  |
| E2 | Do the same on a group, a send and the master | Each has its own bank | Pass |  |
| E3 | Press CLOSE | The faders return to full length | Pass |  |
| E4 | Use the navigation bar to visit PARAMS, BUILT-IN EDIT, AU/VST EDIT, INSTR FX, GROUPS, TRACK FX, GROUP FX, the send FX and MASTER FX. Change instrument with its picker | Each opens the right page for what is selected. A greyed-out key’s tip says why | Pass |  |

## F. The project’s modulation list

Open it with MODULATION, beside MIXER.

| Test | Do this | You should get | Result | Notes |
| --- | --- | --- | --- | --- |
| F1 | Look down the list, then search for an instrument by name | Every route still in place from B to E is there; the search narrows it | Pass |  |
| F2 | Change an amount, switch a route off, REMOVE one and OPEN another | Each does only that; OPEN shows the control’s page | Pass |  |
| F3 | Press + ADD ROUTE and make one | It appears in the list and works | Pass |  |

## G. Older songs, saving and stability

Work on copies here.

| Test | Do this | You should get | Result | Notes |
| --- | --- | --- | --- | --- |
| G1 | Play your finished song that has older modulation | It sounds as it did before | Pass |  |
| G2 | Open MODULATION and REMOVE one older route while it plays | That movement stops; everything else carries on | Pass |  |
| G3 | In an older song with a modulated Pro-L 2 parameter, remove that route while playing | The control stops at its own value | Pass |  |
| G4 | Save a song that uses the new modulation under a new name. Quit, reopen it and play | All mappings, amounts, drawn shapes, dials, automation and **plug-in settings** are as you left them | Pass |  |
| G5 | Play a full project with plenty of modulation for at least 10 minutes at 48 kHz / 256 | No crackles or dropouts. Write the CPU figure (top right) in Notes | Pass |  |

## Not faults

- MONO, PITCH and FINE can’t be modulated. DRV and MIX need a filter model other than PAULA SVF, and CHAR needs a character model.
- If a plug-in moves several parameters at once, LEARN picks none of them and says so. Use PICK IT FROM THE LIST...
- Older modulation still plays, and you can remove it from the list, but it has no thick rings.

## No need to repeat

Your PW.5 passes carry forward: 15, 19-23, 27-41, 43 and 45-52. That includes keyboard timing, dropouts, double hits, smooth volume changes and MONITOR silence. The faults you noted alongside tests 20, 23 and 28 are retested here as A7, D5 and A9. Test 26, which you skipped, is G4.

## If something fails

In Notes, write the instrument or plug-in, what you clicked last, and whether the song was playing. For a crackle, add the CPU figure. If a song is damaged or the app crashes, stop, keep that copy of the song, and go back to PW.5.

## Your decision

Pick one when you have finished: Not decided
