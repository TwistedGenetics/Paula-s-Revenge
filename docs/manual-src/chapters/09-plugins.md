# AU and VST plug-ins

Your own plug-ins work as instruments and as effects. On a Mac: **AU and VST3**. On Windows: **VST3**.

## Loading a plug-in instrument

1. Pick an empty instrument and press **LOAD**.
2. Choose **VST3 / AU SYNTH**.
3. The first time, press **RESCAN** and let it look through your plug-ins.
4. Type part of the name. Double-click to load it.

![Plug-in instruments. The names here are test plug-ins](browser_plugins crop=0,146,1440,324 w=1)

Right-click a plug-in to star it. **FAVOURITES ONLY** shows just those.

## The plug-in's page

![A plug-in instrument's page](host)
@ OPEN PLUG-IN WINDOW | **OPEN PLUG-IN WINDOW** shows the plug-in's own controls.
@ LEARN | **Five dials** for the controls you use most. Press **LEARN**, then move a control in the plug-in's window.
@ ALL PARAMETERS | Every control the plug-in has, with a search.
@ 1282,490 | **VOL**, **OUT**, **WIDTH** and **MONO**, as for any instrument.
@ FILTER AND ENVELOPES... | The app's own filter and envelopes, on the plug-in's sound.
@ 568,690 | The app's modulation works on the dials.

:::tip One control won't learn?
Some plug-ins move several controls at once, so the app can't tell which you meant. Right-click the dial, choose **PICK IT FROM THE LIST...**, and choose it by name.
:::

Closing or minimising the plug-in's window never stops its sound.

## Plug-in effects

1. Open the mixer, or an instrument's effects.
2. Double-click an empty slot.
3. Choose **VST / AU** at the top, and pick one.

![Choosing an effect](m_effect_list crop=0,146,1440,414 w=1)

## Mapping a plug-in's controls

![LEARN, map, automate](diagram:learn)

Once a control is on a dial you can:

- drag an **LFO** or **ENV** onto it from the dock;
- right-click it, **AUTOMATE**, and draw its movement;
- right-click it and put it on a pattern command (`Lxx`, `Qxx`, `Hxx`, `Wxx`, or the track's `Vxx` and `Jxx`).

The song remembers which parameter each dial is.

## If a plug-in is missing

A song that needs a plug-in this computer doesn't have still opens. The slot shows `!NAME` and is silent (an effect lets the sound through untouched). Its settings stay in the song for when the plug-in is back.

:::limits Good to know
- The same plug-in as AU on one computer and VST3 on another loads with its own default sound. Use VST3 on both if you share songs.
- Changing a plug-in's delay (its latency) is handled for you: tracks stay lined up.
- A plug-in that hangs can hold up a bounce. The app says which one. Save, then quit and start again.
:::

## MIDI and CV

**LOAD** can also send notes out: **MIDI OUT** plays a hardware synth, **CV OUT** plays a modular through a DC-coupled interface. Their pages are described in the **Reference** chapters in the app.
