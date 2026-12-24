# Paula's Revenge (Twisted Tracker) — Modulation V4: owner walkthrough and checklist

For the MOD-V4 Mac candidate. **Superseded for the PW.5 build by PW5_MODV4_BUILD_REPORT.md s9** (24 Dec 2026: M-5 made the dock
POLAR's default - no SHOW THE MODULATION DOCK; the EQ page keeps the panels; SONG MODULATORS' ALL SETTINGS). Kept as written for traceability. The list covers only what is new or changed since PW.4. Previously accepted functionality is not tested again. The walkthrough follows the specification's s12 order where the implementation allows. Use the POLAR skin.

## What's new

- **Banks.** Every instrument has LFO 1-5 and ENV 1-4; the mixer has its own bank. Right-click **MAP MODULATION...** on every eligible control.
- **The ring and the dock.** The ring sets depth on a knob. The dock (opt-in: **SHOW THE MODULATION DOCK**) shows the bank, with **PREVIEW**.
- **The mixer.** **MIXER MODULATION** sits under the mixer, with the fader's **M** handle and the SEND / PAN bars' feet. **OVERVIEW: THE BANKS** is on the MODULATION page.
- **Plug-ins.** Plug-in editors only float in their own window (no ATTACH / DETACH / EXPAND). The page lists the plug-in's parameters, with search, LEARN, MAP MODULATION and AUTOMATE.
- **Parameter identity.** Mappings and envelopes on plug-in parameters remember the parameter itself. A missing one is kept and listed.
- **PW.5 corrections C02-C11** (their own checklist: PW5_CORRECTION_PACKAGE_REPORT.md).

## Checklist

| # | Do this | Expected |
|---|---|---|
| 1 | Instrument 01's FX page: put a **MORPH FILTER** on an insert. Right-click its **FREQ** knob, choose **MAP MODULATION...**, then **LFO 1** | The knob shows the range LFO 1 moves it in. The status line says it is mapped. **UNDO** takes it away in one step |
| 2 | Right-click **MORPH**, then **MAP MODULATION... → LFO 2**. Right-click **FREQ** again | MORPH shows its own range. FREQ's menu lists **LFO 1** with **ON IT: +50%**, **INVERT** and **REMOVE** |
| 3 | Right-click any knob, choose **SHOW THE MODULATION DOCK**, and pick the **LFO 2** tab. Drag MORPH's outer ring, then its centre | The ring drag changes LFO 2's depth (readout while dragging; the value stays). The centre drag changes the value only. Each drag is one undo step |
| 4 | Song stopped: press **PREVIEW** in the dock | The markers on FREQ and MORPH move as the LFOs would. No sound. Press it again to turn it off |
| 5 | Pick the **ENV 1** tab and drag its graph's handles (ADSR). Pick an LFO and change **SHAPE** and **RATE** | The graph and knobs follow. Play notes on instrument 01: the envelope moves what it is mapped to |
| 6 | Instrument 01 a built-in synth (e.g. SUB): go to **EDIT** and map one of its controls from its right-click | Only the instrument's editor is above the dock (the page is focused; no sequence, block or instrument list). A mode or switch never offers MAP MODULATION |
| 7 | Back to **FX** | The dock lists the FX mappings and the synth's in the same bank (instrument 01's) |
| 8 | Map sources on five instruments, then on nine. Open the **MODULATION** page and press **OVERVIEW: THE BANKS** | Every bank that moves something is listed with its sources, targets and amounts. **OPEN** goes to that bank's page with its dock |
| 9 | Mixer (FULL): right-click a track's fader, its **PAN** and its **SEND A**, and map each | The main mixer keeps its layout. Each control shows its reach: the fader beside it, the bars along their foot |
| 10 | With the dock showing **MIXER MODULATION** (under the mixer): pick LFO 4. Drag a fader's **M** handle, then a SEND bar's foot | The source's depth changes and the fader and bar values stay. For a mixer ENV, **TRIGGER** offers ANY NOTE / TRACK n / INSTRUMENT nn |
| 11 | Load an AU or VST3 effect on an insert | Its own window opens at its own size. There is no ATTACH / DETACH / EXPAND. The key reads **PLUG-IN WINDOW: IN FRONT** |
| 12 | Move the window, close it, leave the page and come back. Press **OPEN PLUG-IN WINDOW** | Closed by hand, it stays closed. It reopens where you left it, with its settings as they were (the plug-in was not restarted) |
| 13 | On that page: type in the parameter **SEARCH**. Press **LEARN** and move a knob in the plug-in's window | The list narrows. The parameter you moved is picked |
| 14 | Right-click the picked parameter → **MAP MODULATION**, then **AUTOMATE**. Draw points in the envelope and play | The mapping moves it (marked **M** in the list). The envelope opens in AUTOMATION and moves the parameter while playing |
| 15 | A plug-in instrument: repeat 11-14 on its instrument page | The same |
| 16 | Save, close and reopen the song | Every mapping, depth, envelope and plug-in parameter is as it was |

## Not in this candidate (owner decisions)

- **M-5:** whether the focused page with the dock becomes the default and the TB6 device tabs leave POLAR. The dock is opt-in until you decide (MOD_V4_B_PACKAGE_REPORT.md s3).
- **Modulation timing** independent of the audio buffer, on a fixed 32-sample grid: a review question (DSP_LAB_SUBMISSION_MOD_V4.md item 4).
