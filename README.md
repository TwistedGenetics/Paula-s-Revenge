# PAULA'S REVENGE

An 8-track, Amiga-style sample tracker for jungle, drum & bass and anything that wants that crunchy 8-bit Paula sound. A **standalone app** for macOS and Windows, with a built-in mixer (EQ, insert effects — built-in or your own VST3 / AU plug-ins — and two send buses), VST3 / AU instruments, MIDI out to your hardware, effect automation from the pattern (or recorded by hand) and stem renders. Big pixel text, keyboard-driven.

It's an original program inspired by the classic Amiga trackers of the early 90s. It loads and saves ProTracker-style `.MOD` files and imports MED/OctaMED `MMD0`/`MMD1` modules.

![Paula's Revenge](docs/screenshot.png)

**Manual:** [`docs/manual/index.html`](docs/manual/index.html), or as PDFs in the same folder: the illustrated manual, a keyboard guide and an FX command reference. All of it is in the app too (HELP, `F1`).

## Install (no building needed)

Each release comes as two downloads, always the same version number:

* **Mac:** **PaulasRevenge-macOS.zip**, then follow the `INSTALL.txt` inside: copy the app into Applications and clear macOS quarantine. Universal (Apple Silicon + Intel).
* **Windows 10 / 11 (64-bit):** **PaulasRevenge-Windows.zip**. Unzip it anywhere and run `Paula's Revenge.exe` (nothing else to install). The app isn't code-signed yet, so the first time Windows says *"Windows protected your PC"*: click **More info**, then **Run anyway**.

**On a PC:** every `Cmd` shortcut in this help is `Ctrl` (`Ctrl+S` saves, `Ctrl+Z` undoes, `Ctrl+R` captures...), and the app shows CTRL where the Mac shows CMD. Full screen is `F11`. The menus (**File**: Audio/MIDI Settings, Follow System Output, Quit; **View**: Capture, Full Screen) are in the window. Plug-ins are VST3 (Audio Units are Mac-only), and audio is **ASIO** (an audio interface's own driver, as Ableton uses), **Windows Audio** (WASAPI; **Windows Audio (Exclusive Mode)** goes straight to the device too) or DirectSound. Pick it at the top of Audio/MIDI Settings. ASIO and exclusive mode play past Windows' own sound processing — "enhancements" such as Dolby or a bass boost can add a ringing tone to deep bass; plain Windows Audio goes through them. (ASIO is a trademark and software of Steinberg Media Technologies GmbH.) Settings and the global chord set are kept in `%APPDATA%\Paula's Revenge`.

Since v0.8 it's a standalone app only (no VST3/AU plug-in versions of Paula's Revenge itself).

---

## Help inside the app

**HELP** (the menu, `F1`, or `Cmd+/`) is the illustrated manual, built into the app: chapters at the left, dark text on a light page, with pictures of the app as it is. Type to search it (`Enter` the next match, `Esc` clears). **A-** / **A+** change its text size, **LIGHT PAGE** switches to your colour scheme's colours, and a click on a picture shows it as large as the page. **PDF...** opens the printable versions: the manual, the keyboard guide and the FX command reference. Right-click the text to copy a chapter.

This README is the longer reference behind it: HELP has these chapters too, as **Reference**. `tools/make_docs.sh` makes all of it from `docs/manual-src` and this file.

## The screen

| Area | What it does |
|---|---|
| Title bar | HELP, NEW, LOAD, SAVE, SAVE AS (native `.prv`), UNDO, REDO, **FULL VEL**, **NOTE-OFFS**, **CAPTURE**, text size `A-` / `A+`. SAVE MOD, RENDER WAV and EXPORT SAMPLES are in the **File** menu |
| Transport | Play song, play block (either one also takes you back to this main page from whatever page is open), stop, edit mode, LOOP (the marked lines), BPM, speed (ticks per line), octave, step, **FOLLOW** (the cursor moves with playback), **MIXER** (`Cmd+2`) |
| Sequence | The song order, with a scrollbar; it follows the position playing. Click a position to jump to it, **double-click** it to open that block's pattern (from any page); **right-click > BLOCK NAME...** or `Cmd+R` names the block; drag over the names to highlight positions for CUT / COPY / PASTE / DUPLICATE / DEL / COMBINE (see Sequence tools); set which block plays there. Drag the position numbers (or ▲ ▼, or `Alt+↑/↓` in the pattern) to move the highlighted positions. CLONE IN PLACE gives this position (or each highlighted position) its own copy of the block (see below). Click the section label at the right of a row (or `+ SECTION`) to start a labelled **section**; LOOP SECTION loops it, LOOP SELECTION loops the highlight (see Song sections) |
| Block | **GRID** at the right of its title: the pattern's highlighted lines, every 2, 4, 8 or 16 (click for the next, right-click to pick; also View → Pattern Grid...; the automation graph's beats follow it). Pick, add, clone or delete blocks; set the number of lines (1–256). **X2** doubles the block's length and repeats everything in it (notes and both effect columns) in the new half; **1/2** halves it (asks first if the second half was different). NUM − / NUM + swap the block's number with its neighbour (the song still sounds the same). Click in the section and the arrows step through the blocks; while the song plays with FOLLOW on, that turns FOLLOW off so the block you picked stays shown (the song plays on; FOLLOW or `Cmd+F` to follow again) **VIEW**, beside GRID, says how much of the block the pattern shows: **FULL**, **1/2**, **1/4** or **1/8** of it to a page, or **SCROLL**, its usual size; only the view changes, never the block. Under it **◀ 2 / 4 · 10–1F ▶**: the page shown and its lines, and the page before and after. |
| Instruments | 63 slots with a scrollbar. **LOAD** first asks what kind of instrument: **SAMPLE** (the sample browser, with tabs along the top for the other kinds too), **BUILT-IN SYNTH** (SUB, REESE, RAVE, ROM, MORPH, ACID, TG 101, HELIX, CRAFTY, PAD, GRANULAR, 808, 909, CHOPPAGE), **VST3 / AU SYNTH**, **SAVED INSTRUMENT** (one of yours), **MIDI OUT** (hardware), **CV OUT** (a modular) or **RECORD AUDIO**; EDIT the sample editor, **EQ/FX** the instrument's own EQ and effects, PARAMS the envelope/filter/pan page. Loading a sample, a built-in synth or a VST3 / AU into an instrument that already has a sound asks first: **KEEP SETTINGS & LOAD** (its VOL, OUT, envelopes, EQ, effects and what still fits stay; the status line says what couldn't), **CLEAR SETTINGS & LOAD** (a new instrument) or **CANCEL** (nothing changes); an empty instrument loads straight away; either way it's one undo step. **Delete** (or Backspace) in the list asks before clearing the instrument picked (CLEAR or CANCEL — click it first; undo brings it back) and never reaches the pattern; up / down pick the next one; CLEAR and RENAME are on its right-click too. **OUT** (the instrument's level after its EQ and effects, in dB - the same OUT as on its PARAMS page; VOL, the level going into its effects, is on PARAMS), finetune, transpose, loop on/off. Drag the loop markers in the little waveform (exact loop points are in the sample editor; double-click the waveform to open it). **Double-click** an instrument to open it - its EDIT page (the sample editor, or the synth's page; an empty one asks what to LOAD). **Rename**: right-click > RENAME..., or `Cmd+R`. Alt-click to preview |
| Pattern editor | 8 tracks to start with, up to 16: **+** at the top right adds one (right-click it to take one away). The box left of track 1 shows the block you're editing (**BLK**); click it to type a block number. Click a track name to mute it, Alt/right-click to solo. Drag in the pan bar under the name to pan that track; double-click it to go back to AUTO. Under that, each track's **scope** shows its sound as it plays (click it to mute, Alt/right-click to solo; View > Track Scopes hides them), and the header lights up in the track's colour on every new note. The level meters are one colour: right-click one to choose it |
| Output strip | The machine you hear (Amiga A500 / A1200 / A4000 / CLEAN or Akai S950 / S1000, see below), its options, the master **VOL** (0–200%, 100 = as it is) and an L/R output meter. Stereo separation (SEP) is a right-click on any of the machine buttons, or View → Stereo Separation... |
| Bottom row | BIG VIEW (4 tracks at a time with large text), hide/show panels, the spectrum, FX2, REC AUTO, GROOVE, **RADIO** (internet radio to sample from; lit while it plays), AUTOMATION, **LIVE** (LIVE MODE) and the status line. The song's name (top) is its file's name, set when you save or load |

The app has one look, **POLAR**: cool blue-grey panels, light text, coloured tracks, level bars in each track and a spectrum strip. **SPECTRUM** hides the strip. Every spectrum — the strip, PARAMS' filter, the EQ pages — is drawn as an analyser: a smooth line at 1/12 of an octave with the fill fading away under it, a faint peak-hold line above and a light grid at 100 Hz, 1 kHz and 10 kHz.

**CRT** (the main menu, View, or Cmd+K) puts scanlines and darker corners over the window (only a look: clicks go through). A song or a setting saved with one of the looks of earlier versions opens in POLAR; nothing else about it changes.

Colour means the same thing everywhere: a button that's on has a stripe along its foot - red for recording (EDIT, REC AUTO, RECORD), orange for learning and modulating, blue for the rest - and orange marks a modulated control. Text and bevels are drawn on whole screen pixels, so they stay sharp at any size and on Retina screens.

**Command palette (Cmd+K):** type a few letters of anything - a button on screen, a page, a menu command - and Enter does it (Up/Down picks, Esc closes). Each line shows its shortcut, and a shortcut finds its line: type `cmd s`, `cmd shift f` or `f4`, in any order. Letters in order are enough: "SVAS" finds SAVE AS. Each menu command shows its shortcut beside it, so it teaches the keys as you go.

**SHOW ALL (the sequence):** the SHOW ALL button at the right of the SEQUENCE title gives the sequence the whole side (BLOCK and INSTRUMENTS fold to their titles). When the song is longer than that, the sequence spreads over the main area too, in columns, so you see the whole song at once (about 48 positions at 1440 x 900; A- fits more). Clicks, drags and highlights work in every column. Click SHOW ALL again for the pattern and the other panels.

**Folding the sidebar:** click a sidebar panel's title (SEQUENCE, BLOCK, INSTRUMENTS) to fold it to just its title, and its room goes to the others - fold SEQUENCE and BLOCK and the instrument list fills the side. Click the folded title to open it again. Right-click a folded title for **TABS** (one panel open at a time: click a title to switch) or OPEN ALL PANELS. Kept for next time.

**The Arranger** (was "the lane"; the ARRANGER key in the SEQUENCE panel's title bar)**:** the whole song as a strip over the pattern - one column per song position, a clip for each track in its section's colour (a track's own colour before the first section) with its notes drawn small inside: across is when, up is how high. Section names run along the top over the position numbers. The position you're editing is ringed, and while the song plays a playhead runs through the playing one and the lane scrolls along with it. Click a column to go to that position; the wheel scrolls it. Turn it on from the sidebar menu (right-click a folded title), View > The Lane, or Cmd+K "LANE". Kept for next time.

**Pads:** sixteen pads, one instrument each - press one to choose its instrument and play it at C of the octave (OCT); with EDIT on it's written at the cursor as a key would be, and the cursor steps on. Pad 1 is bottom left, as on a drum machine. Pads light whenever their instrument plays, on any track. **-** / **+** change the bank: A is instruments 1-16, B 17-32, C 33-48, D 49-63. With the sidebar showing they're two rows of eight under the pattern (in the spectrum's place); with the sidebar off (PANELS) they're four by four beside the pattern - either way the pattern keeps its size. Turn them on from the sidebar menu, View > Pads, or Cmd+K "PADS". Kept for next time.

**Pictures:** each sample's waveform at the right of its row in the instrument list; a track's EQ curve drawn behind its EQ button on the mixer; small icons beside HELP, LOAD and others when there's room for both (never instead of the label, never shrinking it); and on the ARRANGE page a **minimap** of the whole song under the list - each position's notes in the tracks' colours, the sections in red, a frame round what the list shows. Click or drag in it to go there.

**Live feedback:** the meters, scopes and play line move 60 times a second. While you drag a slider, a mixer fader or one of the strips' small bars, its value shows big beside it. Buttons light up under the mouse and sink when pressed.

## Colour schemes

☰ → **DISPLAY & APPEARANCE** → **Colour Scheme...** changes POLAR's colours and nothing else: every panel, knob and fader stays where it is. **ORIGINAL POLAR** is always there and is what the app comes with.

* **IMPORT...** takes a palette made in **TG CHROMA** (its *Paula POLAR JSON* export). It joins your list and shows at once.
* Click a name, or use the up and down arrows, to see it on the whole app. **APPLY** keeps it, also for the next time you start. **CANCEL** (or ESC) puts back what was there.
* **SAVE AS**, **RENAME**, **DELETE** and **EXPORT** work on the one showing. An exported file opens in TG CHROMA again.
* A palette that isn't complete is refused, and says what is wrong; your colours stay as they were.
* If a palette would make words, recording or clipping hard to see, the app makes those colours clearer on the screen and tells you which. The palette itself isn't changed.
* Plug-ins' own windows keep their own colours.

## Animated logo

☰ → **DISPLAY & APPEARANCE** → **Animated Logo** lets colour drift slowly along the genome mark and through TWISTED TRACKER beside it, in your scheme's colours. It is off to begin with. It rests while you record, while EDIT is on and the song plays, and when the window can't be seen, and it stays still if your Mac is set to Reduce Motion.

## Right-click menus

Right-click almost anything for what you can do with it (a big-text list; `Esc` or CANCEL closes it, and each action is one undo step):

| Where | What's there |
|---|---|
| Instrument list | COPY, PASTE, DUPLICATE TO NEXT FREE, CLEAR (or the Delete key), RENAME, SAVE INSTRUMENT..., LOAD INSTRUMENT..., CHOP TO PHRASE..., LOAD SAMPLE, LOAD A BUILT-IN SYNTH (SUB, REESE, RAVE, ROM, MORPH, ACID, TG 101, HELIX, CRAFTY, PAD...), LOAD A VST / AU SYNTH, MIDI OUT TO HARDWARE, CV OUT TO A MODULAR, SAMPLE (RECORD AUDIO), PLAY C-3 (Alt+click still plays it) |
| Sequence list | COPY, CUT, PASTE, DUPLICATE, DELETE, INSERT THE SAME BLOCK, INSERT A NEW BLOCK, CLONE IN PLACE, SECTION NAME, BLOCK NAME |
| Block panel (its background) | COPY / CUT / PASTE BLOCK, CLEAR BLOCK, DUPLICATE, NEW, DELETE, DOUBLE / HALVE LENGTH |
| Pattern, note column | COPY / CUT / PASTE TRACK, CLEAR THIS LINE, INSERT A LINE, DELETE THE LINE, EFFECT COMMANDS, VU METER COLOUR, SPECTRUM COLOUR |
| Pattern, effect columns | the command list (a `#xy` chord cell: the chord list); inside a highlight: BOUNCE |
| Any level meter (the bar at the right of each track, the L / R meter, the mixer's meters) | VU METER COLOUR: green, amber, cyan, red, blue, pink, cream / black, or each track's colour - one colour for all of them, kept for next time |
| The spectrum strip | SPECTRUM COLOUR: the same colours, or RAINBOW (the track colours, as it started) |
| EDIT button | STEP ENTRY NOTE-OFFS, DETECT CHORDS, CAPTURE, NOTE-OFFS, FULL VEL |
| Sample editor waveform | CUT, COPY, PASTE, DELETE, CROP, SILENCE, MAX VOL, REVERSE, FADE IN / OUT, SET LOOP, SELECT ALL |
| Mixer: a strip's name | COPY STRIP, PASTE STRIP, RESET STRIP, OPEN CHANNEL (the returns and master: RESET) |
| Mixer: an insert slot | COPY EFFECT, PASTE EFFECT, CLEAR SLOT, BYPASS ON / OFF, OPEN |
| CHORDS page slots | COPY, PASTE, CLEAR (all the picked slots), COLOUR, PLAY, RECORD CHORDS, NOTE |
| HELP text | COPY THIS CHAPTER, COPY ALL OF IT |

Copied instruments, strips, effects and chords stay in the app (paste them into another slot or another song); HELP text goes to the system clipboard.

## Panning and left/right balance

Every track comes out of both speakers by default. How a track is panned, in order:

1. **`8xx`** in the pattern (`800` hard left, `880` centre, `8FF` hard right). This is an absolute position now, and isn't scaled by SEP.
2. **The track's pan** (the bar under each track name). **AUTO** means "no track pan".
3. **The instrument's pan** (PARAMS page), when its AMIGA L/R button is off.
4. Otherwise **Amiga style**: tracks 1 and 4 lean left, 2 and 3 lean right, by the **SEP** amount (20% by default, 0% = all centred). Stereo samples play centred with their own stereo image.

The **L / R meter** on the right of the Paula strip shows the balance. The app only runs in stereo, and turns on both of your interface's first two outputs if an old setup had only one.

## Mixer

**MIXER** on the transport row (or `Cmd+2`) opens the mixer across the whole window; `Esc`, CLOSE or `Cmd+1` goes back to the pattern. While it's open the computer keyboard still plays the current instrument (same note keys as the pattern; `[` `]` change octave, `-` `=` change instrument; the title shows which one), so you can play while you set levels. A MIDI keyboard plays it too. These notes go through the master bus. One strip per track (8 at a time: **TRACKS 9-16 ▶** shows the rest when the song has them), then the two send returns and the master, each with a level meter:

| Strip part | What it does |
|---|---|
| Name | Click a track's name (or **EQ**) for its channel page |
| EQ | Lit when its EQ is heard (a point on, not bypassed). Every strip has one - a group's, a return's and the master's open their own EQ page |
| Insert slots | 8 on every strip in **FULL** - compact rows that stay the same size in a bigger window (the extra height makes the faders longer); in a very small window as many as fit and **+n** (opens all 8 on every strip; LESS folds them). **FADERS** hides them. Click a slot to open its effect page. `Shift`-click bypasses / un-bypasses it (a bypassed slot is dimmed) |
| A, B | How much goes to send A / send B, and **PRE** or **POST** fader where the strip is wide enough (`AP` / `BP` = pre-fader in a narrow strip). Drag sideways; double-click = off |
| PAN | The track's pan (the same one as the bar under the track name). Double-click = AUTO |
| Fader | −INF to +6 dB, with the meter beside it (red above 0 dB). Drag the cap; `Shift` = fine; double-click = 0 dB; the wheel moves it ½ dB a notch |
| M / S | Mute / solo (the same as clicking the track names) |
| G1 … G8 | Two rows of four under PAN: the group the track goes into. A track goes to one place - the lit key's group, or the master when none is lit (it's moved there, not copied). Click a key to send the track into that group (another lit key goes out); click the lit key to send it back to the master. Hover a key for the group's name. Every change is an undo step and is saved in the song |

**GROUPS** (beside MIXER in the navigation bar; lit when open) shows the **group strips** in place of the tracks: **GROUP 1** … **GROUP 8**, then SEND A, SEND B and the master - the same strips as the tracks', with their inserts, sends (right-click A or B: **MAKE IT PRE-FADER** / **POST-FADER**, and **AUTOMATE**), **BAL** (left / right balance; right-click: **AUTOMATE ITS BALANCE**), fader (right-click: **AUTOMATE ITS VOLUME**, or the meters' colour), meter, M and S. A group's **G1 … G8** keys send it on into another group (its own key, and any that would loop back into it, are greyed out; click the lit one for the master). Right-click a group's name to **RENAME** it (or double-click it) or **RESET STRIP** (keeps its name and where it goes). Its **EQ** opens the group's own EQ (before its inserts, as a track's). A group's send can't be raised into a return that comes back into the group (the status line says why). A group's VOLUME, SEND A, SEND B and BALANCE can be automated (they're in the AUTOMATION list for the groups that something goes into) and moved by a modulator (MODULATION: ADD TARGET... > A GROUP'S VOLUME, SENDS OR BALANCE...). A send that automation or a modulator can move counts as a route even while it's at zero: one that would make a loop can't be automated or modulated (it says why), and while one is automated its return can't go into that group. Press MIXER for the tracks. With another skin, GROUPS opens the groups page.

**FULL** / **FADERS** (top of the strips page, left of 1-8): **FULL** (the first time) shows every strip whole - name, EQ, the 8 inserts, sends, PAN, G1-G8, fader, meter, M / S. **FADERS** hides the insert rack and gives its room to the faders and meters, for detailed level work; everything else stays, and the effects carry on playing. It's the same in 1-8, 9-16, ALL 16, GROUPS, the returns and the master. Switching only changes the view - nothing in the song, no undo step, no change to the sound, and playback carries on. The choice is kept on this computer for next time (not in the song).

The mixer's top row has **4 WIDE**, **8 CHANNELS** and **ALL 16** (how many tracks at once), **<** and **>** (the tracks before and after), and **COMPACT**, **FULL** and **FADERS**. **COMPACT** shows inserts 1-3 on every strip and one key for 4-8: **+ 5 EMPTY**, or how many hold an effect (**SLOTS 4–8 · 2 FX**, with **A** / **M** when one of them is automated or modulated); click it for the channel's eight slots. **FULL** shows all eight. In every view the rows, faders, scales and meters stand level across tracks, groups, returns and the master, and loading or removing an effect never moves them; the plain grey areas on SEND A, SEND B and the master are only the room of the sends they don't have. In a window too short for the rows (or with MODULATION open) the strips scroll together, their names staying in sight. The first time, it opens on COMPACT, with 4 tracks in a window under 1800 pixels wide and 8 in a larger one; what you pick is kept on this computer. The line over the strips names the channel picked, with its **EQ**, **FX** and **MODULATE**. Each send has its own **PRE** / **POST** key where the strip is wide enough (right-click the send elsewhere). FADERS also leaves the sends, PAN and G1-G8 to the other two views.

**METER** (top of the strips page): where the strips' meters measure - **POST** (the usual: after the fader, what is heard), **PRE** (before the fader) or **INPUT** (as it comes in, before its EQ and inserts). Click to step, right-click to pick; while PRE or INPUT is chosen the key is lit and every meter is labelled. Each meter still shows its sound when it is heard (after every delay). The master always shows the output; the IN overload mark stays. Not saved: the mixer opens on POST.

**DUCK** (top of the strips page; lit when open) opens the **SIDECHAIN DUCK** panel under the strips — you choose which tracks make the duck and which tracks get ducked:

* **TRIGGERS** (top row) — click the numbers of the tracks whose hits make the others dip: the kick, or the kick and the break. Any number of them; their level as they come in (before their EQ and effects) is what's heard.
* **DUCKED** (bottom row) — click the tracks that dip under those hits: the bass, the pads, the reese. **ALL THE OTHERS** lights every track that isn't a trigger. A track can't be both: making it one takes it off the other row.
* **G1 – G8** (the end of the bottom row) — a whole group dips: put the bass tracks in a group (their **G** keys under PAN), pick the kick on top and click that group's **G** here. The group dips after its own effects, lined up with the kick as you hear it, and everything in it — including what its sends carry — dips exactly once.
* **LINE UP** — the ducked tracks dip together with the trigger as you hear it, even when effects or plug-ins add delay. New songs line up; a song saved with an earlier version opens with LINE UP off (exactly as it played then) until you turn it on. Groups always line up. One undo step; saved with the song.
* **DEPTH** — how far they dip at full hit (about −14 dB at 80%; **SILENT** at the top). The dip is full with the triggers at −12 dB or louder.
* **RELEASE** — how quickly they come back up after each hit (20 ms to 1 s): short for a tight duck, long for the pump.
* **NOW** — the meter: how far down the ducked tracks are right now.
* **CLEAR** takes the duck off (undo brings it back). Every change is an undo step, and the duck is saved in the song.

**What a group duck can't do** (so nothing ever dips twice and no kick ducks itself): a trigger's sound can't go through a ducked group — straight in, through another group, through a send into a return that goes into it, or through DUB THROW (any track can throw into return B); and nothing may reach a ducked group by a second way from something already ducked. A send counts when it's up, or when an automation lane or a modulator can move it. Anything that would break this — choosing the group, a trigger, a destination, a return's destination, raising a send from zero, a paste, an automation lane or a modulator on a send — isn't done: no undo step, and the panel says in full which tracks, groups and returns are involved and what to change. A song (from a file, or an undone step meeting a later one) that holds such a group duck opens with it **suspended**: kept in the song and saved as it is, not played, its key shown as **!G** with the reason; click it to turn that duck off.

The duck works on the ducked tracks (and groups) after their inserts and before their fader and sends, so their reverb and echo sends dip with them. It's separate from MODULATION: a duck made with an older version (a FOLLOWER modulator) is still there under MODULATION and still works. LOW-END CHECK and DUCK share the space under the strips: opening one closes the other.

**LOW-END CHECK** (top of the strips page; lit when on) opens a panel under the strips that listens to the master while the song plays — the last couple of seconds — and says in plain words, each with a lamp (green fine, amber worth a look, red fix it):
* **BASS IS MONO** / **BASS NOT MONO** / **BASS OUT OF PHASE** — below 120 Hz, are the two sides the same? Clubs and phones add them together: out of phase, the bass cancels. The fix: the bass instrument's UTILITY **MONO** `<120HZ` (or STEEP).
* **SUB LEVEL OK** / **NOT MUCH SUB** / **SUB SWAMPS THE MIX** — the sub (below 80 Hz) against everything, in dB. Swamped: turn it down, or DUCK it under the kick.
* **CLEAR LOW MIDS** / **MUDDY** — how much of the mix is 200–500 Hz. Muddy: cut there on the pads and breaks (their channel EQ).
* **NO CLIPPING** (with the peak) / **CLIPPING** — samples at full scale in the last few seconds: turn the master down.

Stopped, it says **PLAY THE SONG**. It's a guide, not a rule: a sub-heavy roller may be meant to be.

**Channel page** — the EQ: a response curve with up to **8 points** on it, and the channel's live **spectrum** behind the curve (what the track sounds like after its EQ, while it plays, smoothed to 1/6 octave with a +4.5 dB/octave tilt so a mix reads flat, and a faint peak-hold line; it stays put when you stop; **SPECTRUM** switches it off). **Right-click SPECTRUM** (or an empty part of the graph) to pick its colour: ICE, CYAN, GREEN, LIME, AMBER, ORANGE, MAGENTA or VIOLET (remembered).
* **Double-click** an empty part of the graph to add a point exactly there: below 80 Hz it's a LOW SHELF, above 10 kHz a HIGH SHELF, anywhere else a BELL. It's selected, ready to drag.
* **Drag** a point: left / right is its frequency, up / down its gain (a high- or low-pass only moves left and right; hold Shift to move up and down only). A big readout shows the frequency, gain and Q while you drag. The whole drag is one undo step.
* **Mouse wheel** over a bell sets its Q. **Right-click** a point: BELL, LOW SHELF, HIGH SHELF, HIGH-PASS, LOW-PASS, SWITCH OFF / ON, RESET GAIN, REMOVE POINT. **Delete** removes the selected point. Clicking a point that's off switches it on (an off point is drawn hollow).
* Under the graph, the selected point's controls: its type, ON, REMOVE POINT, and FREQ, GAIN and Q bars (they follow the point, and the point follows them). **EQ FLAT** removes every point. **BYPASS**: the EQ heard flat, its points kept. **A** | **B**: each EQ keeps two sets of points - the lit one is heard; **A / B** copies one to the other (COPY A TO B, COPY B TO A) or RESETs both. **PRESETS**: save the points heard under a name (for any EQ page - an instrument's, a track's, a group's, a return's, the master's - in any song), LOAD one into this EQ, DELETE one. The graph says which set is heard (SET A / SET B) and BYPASSED. Every change is an undo step, and the song keeps them With 8 points a double-click does nothing and the status line says `EQ FULL: 8 POINTS`.
* A new channel starts with no points (flat). Songs from before v0.25 keep the bands they had switched on, where they were, and sound the same. The page is the EQ alone, across the window: the inserts, sends and fader are on the track's strip. `<` `>` (or ← →) step through the tracks.

**Clicking an insert slot** (tracks, groups, sends, master): an empty one opens the effect chooser, a built-in effect its controls, a VST3 / AU its own window. **Shift-click** opens the effect's page in the app - for a plug-in, its dials and modulation. BYPASS, COPY, PASTE and CLEAR are on the right-click.

**Effect page** — the channel's slots (an instrument's four, a mixer channel's eight) are along the top: a click on a full one shows it, a click on an empty one picks it, and a **double-click on an empty one** (or `Return` with it picked) opens the effects to load - **BUILT-IN** or **VST / AU** in one place; CANCEL leaves everything as it was. A right-click on a full one has OPEN, REPLACE..., BYPASS, copy / cut / paste, DUPLICATE, PRESETS and REMOVE. The effects, by kind: **REVERB** (VAST, SPACE, ROOMS, SPRING, REVERB), **DELAY** (TAPE ECHO, DUB DELAY, BBD DELAY, MULTI-TAP, GRAIN DELAY, DELAY), **MODULATION** (ENSEMBLE, DIMENSION, FLANGER, PHASER, ROTARY, TREMOLO, FREQ SHIFTER, CHORUS), **DRIVE & CRUSH** (PHAT CRUSHER, DRIVE), **FILTER & DYNAMICS** (FILTER, AUTO-FILTER, COMP), **PLUG-IN (VST3 / AU)** and **EMPTY**. Pick a group, then the effect. **PRESETS...** opens the preset browser over the page: 512 factory presets for the built-in effects (every preset they had before among them), in styles - DARK DNB, REESE, JUNGLE BREAKS, DUB, SAMPLER, BASS MOD, SPEED GARAGE, UK GARAGE, TECH HOUSE, DEEP HOUSE, ATMOSPHERIC, STEREO, SATURATION, RHYTHMIC, ECHOES, SPACES, FILTERS, DYNAMICS, SPECIAL FX - and yours under **MINE**. It lists the slot's effect's first; **ALL EFFECTS** shows every effect's (loading one of another effect changes the slot's effect). Type to search (every word in the name, the style or what it does); under the list is what the highlighted preset does and the modulators it brings ("+1 MODULATOR (LFO)"). **AUDITION** (or Space) sets it in place so you hear it - with no undo step and without its modulators; **CLOSE** (Esc) puts the slot back as it was. **LOAD** (Enter, or a double-click) keeps it: one undo step, and its modulators go into free ones on the MODULATION page (never one in use) - if too few are free it loads the settings without the movement, says so, and leaves your modulators as they were. A preset that ducks or gates (a FOLLOWER or a STEPPER) listens to track 1 until you set its TRACK. **SAVE AS MINE...** keeps the current settings under a name on this computer, for any slot in any song, and **DELETE MINE** removes one of yours. A right-click on **PRESETS...** still opens the quick menu of the effect's own factory presets and yours. Every page has BYPASS and DEFAULTS; an effect with more than 6 controls shows them in two columns. `<` `>` step through all the slots.

The effects:
* **VAST** — echoes that turn into a huge reverb. 8 delay lines feed each other: **DENSITY** spreads their lengths (at 0 you get clean repeats on the beat; turned up, a cloud), **WARP** smears every repeat a little more, **FEEDBACK** up to 100% sustains forever. **DELAY** is in ms or, with **SYNC**, a note length. **MOD RATE** / **MOD DEPTH** move the lines gently, **LOW CUT** / **HIGH CUT** shape the tail, **WIDTH** is the stereo spread. **MODE**: NEBULA (balanced), ABYSS (longer, darker, longer tail), BLOOM (swells in), DRIFT (lines that wander).
* **SPACE** — a room, plate or hall. **SIZE**, **DECAY** (0.3 to 40 seconds), **PRE-DELAY** with **PRE ECHO** (the pre-delay repeating into the reverb), **DAMP** (darker as it fades), **LOW CUT**, **MOD**, **CHARACTER** (GROUNDED, AIRY, COSMIC), **SHIMMER** (an octave up, building in the tail), **FREEZE** (holds the tail for ever and ignores new sound) and **WIDTH**.
* **TAPE ECHO** — a tape loop with three playback heads: **HEADS** picks 1, 2, 3 or a mix (head 2 is twice the TIME, head 3 three times). **FEEDBACK** goes past 100% for runaway dub echoes (the tape saturates instead of exploding). **WOW** and **FLUTTER** wobble the tape speed, **SATURATE** drives the tape, **TONE** darkens the repeats, **WEAR** adds hiss, dropouts and duller highs, **SPREAD** places the heads across the stereo field.
* **ENSEMBLE** — the bucket-brigade chorus of the classic polysynths: **MODE** I, II, I+II (fast and shallow) or STRINGS (three voices, the string-machine sound). **RATE** scales the mode's speed, **DEPTH** its swing, plus **WIDTH**, **TONE** and **NOISE** (the chip's hiss).
* **ROOMS** — a room, chamber, hall or plate (**TYPE**) with early reflections: **SIZE**, **DECAY**, **PRE-DELAY**, **EARLY** (the first reflections against the tail), **DAMP**, **LOW CUT**, **HIGH CUT**, **MOD**, **WIDTH**.
* **SPRING** — a guitar amp's spring tank: 1 to 3 **SPRINGS**, **DECAY**, **TONE**, **DRIP** (the twangy splash on hits), **DRIVE**, **LOW CUT**, **WIDTH**.
* **DUB DELAY** — the repeats go round a band-pass **FILTER** (with **RESO**) and **DRIVE**; **FEEDBACK** goes past 100%. **HOLD** loops what's in the delay untouched and lets nothing new in — switch it on, play with FILTER and TIME, switch it off. **PING** bounces between the sides, **WOBBLE** wavers the speed.
* **BBD DELAY** — an analog bucket-brigade echo (up to 1 second): the longer the **TIME**, the darker it gets, like the real chips. **MOD RATE** / **MOD DEPTH** warble it, **AGE** adds hiss and dulls it, **DRIVE**, **WIDTH**.
* **GRAIN DELAY** — **MODE** REVERSE plays each stretch of **SIZE** backwards (sync it for reversed echoes on the beat); GRAINS sprays short grains from the past. **PITCH** shifts either by −12 to +12 semitones, **SPRAY** scatters the grains in time, **DENSITY** is how many overlap, **FEEDBACK** feeds them back in.
* **MULTI-TAP** — up to 8 **TAPS** after a **TIME** step, in a **PATTERN**: STRAIGHT, DOTTED, TRIPLET, SWING, SPEED UP, SLOW DOWN or SCATTER. **DECAY** makes each quieter than the one before, **SPREAD** bounces them left and right, **FEEDBACK** repeats the whole pattern, **TONE** darkens it.
* **FLANGER** — **RATE**, **DEPTH**, **MANUAL** (the centre delay), **FEEDBACK** (negative or positive), **STEREO** (the sides sweep apart). **THRU-ZERO** holds the dry sound back so the sweep passes through it: the tape-flanging cancel. **SYNC** makes **RATE** a note length (1/32 to 1/2, dotted and triplet, as the AUTO-FILTER's) that follows the song's tempo; for sweeps over bars, put a synced LFO from the modulation section on **MANUAL**.
* **PHASER** — 4, 8 or 12 **STAGES**, **RATE**, **DEPTH**, **CENTRE**, **FEEDBACK** (negative or positive), **STEREO**. **SYNC** makes **RATE** a note length that follows the song's tempo.
* **ROTARY** — a spinning organ speaker: a horn and a drum, each with its own speed. **FAST** switches between slow (chorale) and fast (tremolo) and both speed up or slow down as a real one does (**ACCEL** is how long it takes). **HORN** balances horn and drum, **DRIVE** the amp in front, **WIDTH** the two microphones.
* **TREMOLO** — **MODE** TREMOLO (volume), AUTO-PAN or HARMONIC (lows and highs pulse in turn). **RATE** in Hz or, with **SYNC**, a note length; **DEPTH**; **SHAPE** from sine to square (chopped); **STEREO** puts the sides out of step. **GATE** turns it into a rhythmic gate: a pattern of **STEPS** (8, 16 or 32, each one RATE long) opens and shuts the sound by **DEPTH**, **SWING** pushes every second step late, **SMOOTH** softens the edges (0.5–50 ms, so it never clicks). GATE **LOOP** runs the steps on the beat while the song plays; **RETRIG** starts them again on each note of the track or instrument the effect is on; **ONE-SHOT** goes through them once from each note, then stays open. The steps are on the **GATE STEPS** tab of the effect's modulation section (it opens there while the GATE is on): click a step to open or shut it, drag across to paint, right-click for **COPY**, **PASTE**, **RESET**, **ALL OPEN**, **ALL SHUT**, **INVERT** and **SHIFT**; the step playing is lit. Each change is an undo step. A song only plays its GATEs once one has been switched on in it (an older song's TREMOLOs stay as they were); such a song is saved in the newer format, which earlier versions refuse.
* **FREQ SHIFTER** — **MODE** SHIFT moves every frequency by the same number of Hz (−1000 to +1000, **FINE** ±10): not in tune, which is the point; with **FEEDBACK** it spirals. **STEREO** shifts the sides opposite ways. RING MOD multiplies by a tone for metallic, robotic sounds; its **CARRIER** is that tone's wave - **SINE** (as before), **TRIANGLE** (a little brighter) or **SQUARE** (hard and buzzy, its edges smoothed so it aliases less). SHIFT always uses a sine.
* **AUTO-FILTER** — a low-, band- or high-pass whose **CUTOFF** moves with an LFO (**LFO RATE**, synced or free, **LFO DEPTH** in octaves) and with the sound's own level (**ENV AMOUNT** up or down, **ENV SPEED**): envelope funk, wah, rhythmic sweeps. **RESO**, **DRIVE**.
* **MORPH FILTER** — filters in the spirit of E-mu's Z-plane (the Morpheus): a **MODEL** is two filter shapes, and **MORPH** moves from one to the other, every peak and notch gliding - a vowel "AH" into "EE", a phaser's notches sliding up, a comb's teeth spreading. The 12 models: **AH > EE**, **OH > AH**, **OO > EE**, **TALK**, **PHASER**, **COMB**, **WAH**, **ACID** (24 dB), **LOW > HIGH**, **BELLS**, **SCREAM**, **DARK > BRIGHT**. **FREQ** moves the whole shape up or down (octaves), **EMPHASIS** sharpens it; MORPH is moved by an LFO (**LFO RATE**, synced or free, **LFO DEPTH**) and by the sound's level (**ENV AMOUNT** ±, **ENV SPEED**) - a break that talks as it hits. **DRIVE**, **MIX**. Presets: TALKING BREAK, VOWEL ENVELOPE, PHASE SLIDE, COMB SWEEP, ACID MORPH, SCREAMER.
* **PHAT CRUSHER** — in the spirit of Camel Audio's CamelCrusher / CamelPhat, the one-page "make it fat" box: **TUBE** (a warm drive with uneven harmonics) and **MECH** (a harder, buzzy, raspy clip) in series - use either or blend both; then a resonant low-pass (**CUTOFF**, **RES**: OPEN at the top, where RES only adds colour); then a one-knob compressor, **COMPRESS** (the threshold falls and the squash rises as it turns up, made up for after); **PHAT** makes the compressor slower and heavier and lifts the low end. **VOLUME** (−24 to +8 dB, 0 dB at 75%) and **MIX** (below 100% for parallel crunch). The drive is oversampled so it doesn't alias. Presets: WARM BUS, PHAT BREAK, CRUSHED KICK, REESE GRIT, MECH FUZZ, DARK SQUASH, PARALLEL SMASH.
* **DIMENSION** — the studio "space" box: 4 **MODE**s of a wide, clean stereo spread with no obvious wobble, which sums back to mono cleanly.
* **FILTER** (resonant low/band/high-pass), **DRIVE** (drive, bit crush, sample-rate reduction, tone), **COMP** (compressor, with MIX for parallel compression; **DETECT** PEAK or RMS - RMS follows loudness rather than every peak, **KNEE** HARD or a soft knee up to 24 dB, **SC FILTER** OFF or a high-pass from 30 to 500 Hz on what the compressor listens to, so a heavy bass doesn't pump everything; a **GAIN RED** meter beside the knobs shows how far it is turning the sound down), **DELAY** (time in ms, or SYNC to the song's tempo from 1/32 to 1/2, dotted and triplet; feedback, tone, PING-pong), **REVERB** (size, damping, width, pre-delay) and **CHORUS** (**SYNC** makes its RATE a note length).
* **Ducking and gating** a reverb, an echo or any effect use the song's modulators, from the effect's modulation section or the MODULATION page: a **FOLLOWER** listening to a track, on the effect's **MIX** with a negative amount, pulls the wet sound down while that track plays and lets it bloom in the gaps; a **STEP** modulator on **MIX** (steps open and shut) gates it in time with the song.

Every control glides to its new value (no zipper noise, so they can be automated with V and J), the saturation runs at twice the sample rate, and they're all true stereo. Songs with VAST, SPACE, TAPE ECHO or ENSEMBLE need v0.34 or later; with the others above, v0.35 or later.

**Returns** — SEND A starts with a reverb and SEND B with a delay, both fully wet; they're silent until a track sends to them. Each has its EQ, eight inserts, a fader, a balance and a mute, and **G1 … G8** under its PAN: the group it goes into (its only output - the lit one again: back to the master; a group that sends to that return is greyed out - a loop). **Master** has its EQ, eight inserts and a fader, and then comes the machine's output stage (A500/A1200/A4000/CLEAN/S950/S1000 and their options).

**Dub throws** — a dub engineer's trick in the pattern: a single snare, vocal or stab thrown into the echo and left to ring while the rest plays on dry. Put **`!xy`** on a note's line (type `!` with Shift+1, or right-click the effect cell → **DUB THROW**):

**Reverb throws** — the same trick into the reverb: **`%xy`** (type `%`, Shift+5) sends the track into SEND A, `x` how much (1–F), `y` for how many lines (0: to its next note). `%F1` on a snare: one line of it into the hall, and the hall rings on while the track plays dry. Both throws can be on one note, one in each effect column. `%0y` does nothing. A song with a `%` in it won't open in earlier versions; the first time you save one, the older file is kept beside it.
* `x` is how much of the track goes into the echo (`1`–`F`, `F` = all of it), `y` how many lines it stays open (`0` = until the track's next note, so just that hit). `!F0` on a snare throws just that snare; `!84` throws four lines' worth at half level.
* `!0y` rides the echo's **feedback** up while the song plays (`!08` longer, `!0F` nearly endless - the classic runaway build), `!00` puts it back. It goes back by itself when playback stops.
* The throw goes into **SEND B** before the fader, on top of the track's own send, and fades in and out over a few milliseconds, so it never clicks. The echoes ring on after the throw closes.
* The first `!` you put in a song makes SEND B a **dub echo**: DUB DELAY (tempo-synced, filtered, driven, with a little wobble) into a SPRING reverb. That's one undo step of its own, and it only happens while SEND B is still as a new song has it - if you've put your own effects there, it uses those (any echo with a FEEDBACK control works with `!0y`).

**Delay compensation** — some plug-ins (lookahead limiters, linear-phase EQs, some instruments) give their sound back late. Each track is delayed just enough that every track lines up with the slowest one, sends included, so breaks stay tight. A bypassed plug-in (or one switched off from the pattern) keeps its delay, so nothing jumps mid-song. The strips page shows the total delay in its title, and a plug-in's effect page says how late it is. Plug-ins on an instrument's own slots (EQ/FX) and plug-in instruments are compensated too: everything the instruments play waits for the latest of them. Plug-ins on SEND A / B and the master just add their delay at the end. Notes you play live through a sample instrument aren't delayed; live notes on a plug-in instrument go through its track, so they are.

Signal flow per track: EQ → inserts → pre-fader sends → fader → post-fader sends → master. A mixer with nothing changed (all faders at 0 dB, no EQ, no effects, no sends) is skipped, so the song sounds exactly as it did before v0.8. Everything in the mixer is saved in the song, undoable, and included in RENDER WAV. (The insert slots are built so plug-in effects can be added later.)

## Scrolling and the mouse

* The cursor's line is a lighter band edged top and bottom, its track has a wash of the track's colour down the whole column (edged both sides), and the GRID's lines are a shade lighter than the rest.
* The pattern fills its area from line 0 at the top. The cursor moves freely and the view only scrolls when it gets within a few lines of the top or bottom edge; at the end of a block the last line sits on the bottom row. A click moves the cursor without moving the view.
* With FOLLOW on, the cursor moves with playback but **the view doesn't scroll by itself**: the play line runs down the screen and can go off the bottom. Scroll yourself with the wheel or the arrows at the right of the pattern: **▲** / **▼** move a page (hold to keep going), **●** jumps to the play line. A new block starts at its top. When playback is stopped, the arrows move the cursor a page, and the view works as before.
* The wheel moves one line (or list row, or zoom step) per notch however fast it's spun; trackpad swipes are scaled down. The wheel doesn't wrap from the last line back to the first.
* Holding a drag past an edge (selecting notes, marking a loop, moving positions in the sequence or the arrange page) scrolls at a steady pace — about 12 lines a second, faster the further past the edge you go.
* Sliders and number boxes move relative to where you grab them, at a calm rate; hold `Shift` for fine adjustment. The mouse wheel also nudges them.

## Instrument parameters (PARAMS)

PARAMS in the instrument panel opens a page for the current instrument. Everything is off or neutral by default, so MODs and older songs sound exactly as before.

* **Volume envelope**: VOL ENVELOPE on/off, ATK, DEC, SUS, REL (1 ms – 10 s), with a picture of the shape. With the envelope on, `OFF` in the pattern (or letting go of a key) starts the release instead of cutting the note.
* **Filter**: OFF / LOW / HIGH / BAND pass, and **MORE** for **NOTCH**, **PEAK** (RES sets the boost) and **ALL PASS**. **MODEL** picks the filter itself — all of Mega Synth's, the same code: **PAULA SVF** (the original, exactly as before), **CLEAN** (Standard LP, Sallen-Key, State Variable, Switched Capacitor), **ANALOGUE** (Ladder, Steiner-Parker, Discrete OTA, Polivoks, MS-20, Oberheim, SEM, Minimoog Fat Cat, Arp Odyssey, CS-15, SH-2), **ACID** (Acid Approx, TB-303) and the character models — **DRIVE & CHARACTER** (Power LP / BP, Wave Shaper, Analogue LP, Decimator LP), **FORMANT & VOWEL** (Formant, Formant 2, Vowel Morph), **COMB, PHASER & PEAKS** (All Pass, Resonator, Comb +/-, Phaser, Ring, Dual Peak, Shifter) and **DIGITAL / LO-FI** (Resampler, LP + Resample, DJ Filter). A classic model starts at its own **SLOPE** (6 / 12 / 18 / 24 dB, the button beside MODEL) and Low Pass: the original circuit; another type or slope gives a multimode filter that model's character. A character model is its own type, and the **CHAR** slider (labelled with what it does: VOWEL, DECAY, STAGES…) shapes it. **DRV** (clean to +24 dB, level kept in check) and **MIX** (dry to filtered) work on every model but PAULA SVF. The curve under the page is the real filter's response. Then CUT (20 Hz – 20 kHz), RES, AMT (how far the filter envelope moves the cutoff, ±8 octaves), KEY (how much the cutoff follows the note). The **spectrum strip** under the page shows the instrument's own sound (40 Hz to 16 kHz, low on the left) with the **filter's curve** drawn over it, a line at the cutoff and what it is (`LOW 1.2K`) — play the instrument and watch what the filter takes away. In a tall enough window the FILTER box has its own picture too.
* **Filter envelope**: ATK, DEC, SUS, REL.
* **POLY / MONO** (at the right of the AMPLITUDE ENVELOPE heading): **POLY**, every instrument's setting to start with, lets its notes overlap and ring on, as always. **MONO** plays one note at a time: a new note of the instrument — on any track, or from the keys — takes over from the one before, so tails don't overlap. A sample's old note fades out over 5 ms (no click); a VST3 / AU or built-in synth gets a note-off for its old note, and its own release follows. One undo step. A song with a MONO instrument needs this version to open.
* **NOTE RELEASE** (each song's own; right-click **SONG**, or **POLY**): on one track, a new note lets the one before it go into its own release, as the keys do; with MONO it gives way over 5 ms. New projects have it **on**. A project saved before it plays as it did, each note cutting the last one dead, until you turn it on. It needs a VOL ENVELOPE (or MONO); without one a new note cuts, as trackers do. `OFF`, `ECx`, rolls and slides are as they were, and a Drum Lab's lanes cut as before. A song that uses it needs this version to open.
* **OUT** (VOLUME, beside VOL): the level leaving the instrument, after its EQ and effects — from -INF to +12 dB, 0.0 dB (unchanged) to start with. **VOL** is still the level going into the instrument's EQ and effects, so it keeps driving distortion, saturation and compression as before; OUT turns the result up or down without changing that character. Changes glide over one audio block (no click). One undo step. Older songs play exactly as before (every instrument's OUT is 0.0 dB); a song with an instrument's OUT moved needs this version to open. With 8CH GRIT on, a track that shares a Paula channel with another still carries a trace of the other's rounding at OUT -INF (about -44 dB): VOL 0 or the instrument's ON key silences it completely.
* **SOLO** (INSTRUMENTS, beside LOOP; also in MORE and the instrument's right-click): only this instrument is heard, wherever it plays — on every track, from the keys, through its tracks' effects, groups, sends and returns — and every other instrument goes silent after its own EQ and effects (a gentle fade over a few milliseconds, no click; its notes go on unheard, so taking SOLO off brings them straight back). A click is exclusive (again: no SOLO); CMD / CTRL-click adds or removes an instrument, as the mixer's SOLO keys do. The soloed instrument's row says SOLO and the others are dimmed. A track still plays one note at a time, so another instrument's note still ends the soloed one's on a shared track, as the song is written. While an instrument is soloed, the mixer's track and group SOLOs wait (kept, back when the instrument SOLO goes); a track's own MUTE and a group's MUTE still win. A MIDI OUT or CV OUT instrument soloed out sends no notes. SOLO is a working aid: not an edit (no undo step) and not saved with the song; loading another song starts without it.
* **REPLACE - KEEP SETTINGS...** (an instrument's right-click, and MORE): puts another sound in the instrument's place — a sample file (the chooser opens where its sample came from), a built-in synth or a VST / AU synth — and keeps every setting that isn't the old sound's own: VOL, OUT, MONO, tuning, pan and AMIGA L/R, the AMP and FILTER envelopes and filter, EQ and UTILITY, its effects with their automation and modulation, MACROs, TABLE, phrases, LAYER, BEAT SYNC / STRETCH and slice settings, ON / OFF. The pattern's notes keep playing it (it stays in its slot). What belonged to the old sound goes with it: a sample's data, loop, START / END and slices, or a synth's own settings. When the new sound's controls aren't the old one's (a sample for a synth, one plug-in for another), the knobs learned on the old sound's controls (L / Q / H / W, a track's V / J) are cleared and automation lanes drawn for them are bypassed — kept with their points, not played; ON / OFF stays. The status line says what didn't carry over. One undo step; redo repeats it. A MIDI OUT or CV OUT isn't offered (it has no sound for these settings to shape), and an empty instrument has nothing to keep (load into it as usual). A sample put in a sample's place is exactly LOAD SAMPLE, which already keeps the settings.
* **AUTO** (an LFO, ENV, MSEG, STEPPER, KEY or VELOCITY on an instrument's effect — WHOSE NOTES TRIGGER IT?): the instrument's own notes trigger it — on every track it plays on (two tracks using it both trigger it, a track's notes of another instrument don't), and the keys (MIDI or the computer keyboard) while you play that instrument, so you hear the envelope while auditioning or recording. A new modulator on an instrument's effect starts on AUTO; its key says AUTO: 01. Each note starts it again; an ENV holds while any of the instrument's notes is held and is let go after the last one ends (a note off, a cut, or another instrument's note taking over the track). ANY TRACK and TRACK 1–16 work exactly as before (the keys reach ANY TRACK, not a TRACK n). One undo step. Songs saved before keep their settings; a song with a modulator on AUTO needs this version to open.
* **Pan**: AMIGA L/R follows the track layout above; switch it off and use PAN to give the instrument its own position.
* **UTILITY** (the row under PAN; also on a plug-in instrument's page): **WIDTH** 0% (mono) to 200% (wider), as mid / side; **MONO** makes everything below a frequency mono (OFF, or `<20HZ` to `<500HZ`, with a smooth 24 dB/octave crossover so nothing thins out at the split; **STEEP** makes it 48 dB/octave, so the bass is fully mono right up to the split) — the classic "mono the bass" move; **VOL** is the instrument's VOL itself, so moving either one moves the other (and undo takes them back together). It works before the instrument's own effects, on samples and VST3 / AU instruments (not MIDI out or CV out). At 100% and OFF it does nothing. Saved in the song, in renders and bounces. (With **8CH GRIT** on, a sliver of the grit lands on the paired track, as on the real thing, so a mono instrument there isn't 100% mono.)
* **Spectrum at instrument level**: while PARAMS or a plug-in instrument's page is up, the spectrum strip under it shows just that instrument's sound (after its UTILITY and its own effects), marked `INSTRUMENT 01 ONLY`. Editing one of the instrument's own effects in the mixer shows it there too, along the bottom.
* **HOLD TO PLAY**, or play the computer keyboard, to hear it. RESET ALL puts everything back. Double-click any slider for its default.
* **ON** (bottom left) switches the instrument off and on. While it's off its notes don't play (anything sounding fades out over 5 ms, so there's no click), and the instrument list shows it dimmed with `OFF`. To switch it from the pattern, pick a track in the **TRACK** box, press **LEARN A (V)** or **LEARN B (J)**, then click ON: that track's `Vxx` / `Jxx` becomes the instrument's `ON/OFF` (`00` = off, `01`–`FF` = on).
* **PLUG-IN / MIDI OUT...** plays this instrument with a VST3 / AU instrument, with your hardware over MIDI, or with a modular over CV (see below).
* **PITCH** (±48 semitones, the same as TRNS in the instrument panel) and **FINE** (±100 cents) tune the sample. **TUNE TO C** finds the sample's pitch and sets them so `C-3` plays a C (the nearest one, so it moves 6 semitones at most); the status line says what it heard. Drums with no clear pitch are left alone.
* **BEAT SYNC** (like Renoise's): the sample (START to END) lasts **LINES** lines at `C-3`, at whatever the tempo and speed are — it's sped up or slowed down (repitched) to fit, live, so it follows BPM / SPD changes and `Fxx`. Other notes play it higher or lower as usual. Switching it on suggests a sensible number of lines for the sample's length. **STRETCH...** opens the sample editor's time stretch set to the same number of lines, to make it fit at its own pitch instead (PREVIEW, then APPLY; BEAT SYNC can stay on).
* **KEEP PITCH** (under LINES): BEAT SYNC stretches the sample instead of repitching it, with the old-sampler stretch (see Time stretch) — the break stays at its own pitch and keeps that grainy, metallic 90s sound. It's made again whenever the BPM, SPD or LINES change, and **the original sample is kept**: switch KEEP PITCH off and it's back exactly as it was, and songs save the original (the stretch is made again when they load). **Right-click KEEP PITCH** for **CLASSIC** (the Akai S-series sound, the default) or **AKAIZER** (smoother grains). **SEMI** (−24 to +24) moves the pitch without changing the length — pitch a break up and keep it in time, without the chipmunk. Changes in the song's tempo while it plays (`Fxx`) are followed by repitching a little until the next stretch. Editing the stretched sample in the sample editor keeps the stretch as the sample (KEEP PITCH goes off). On BREAK LAB, **KEEP PITCH** next to FIT TO TEMPO does the same when it chops.
* **EQ** and **FX** (the row across the page, above PAN): the instrument's own EQ and its own effects (see Instrument EQ and effects). **EQ** is lit when the instrument has EQ points switched on.

Envelopes and filters run per note on top of the Paula sound. On a VST3 / AU instrument they work on what the plug-in plays (see Plug-in instruments). They're saved in `.prv` songs and Live sets. A MOD can't hold them (SAVE MOD says so).

## Instrument EQ and effects

Every instrument — a sample or a VST3 / AU instrument — has **its own EQ** and **three insert slots of its own**, the same as a mixer strip's: any built-in effect (VAST, SPACE, TAPE ECHO, ENSEMBLE, filter, drive, compressor, delay, reverb, chorus) or a VST3 / AU plug-in. **EQ/FX** on the instruments panel (next to LOAD and EDIT) opens them for the instrument picked (a plug-in instrument's page has them on its own rows too).

* **EQ/FX** opens the instrument's **EQ AND EFFECTS** page: the same EQ graph as a mixer track's — up to 8 points, double-click to add one, drag to move, the wheel for Q, right-click for its type (BELL, LOW / HIGH SHELF, HIGH / LOW-PASS), REMOVE or SWITCH OFF, **EQ FLAT** for none — with the instrument's own spectrum behind it. Its 3 effects are on the right (**BUILT-IN EFFECTS**; click one to set it), and **IN THIS ORDER** shows how the sound goes: the sample or plug-in, its filter and envelopes, UTILITY, this EQ, these effects, then its mixer track. **BACK** returns to the instrument.
* The instrument's EQ is saved in the song (and its changes are undo steps of that instrument), in renders and bounces. It isn't used on MIDI out or CV out instruments.
* Click a slot to open it on the mixer's effect page (type, settings, knobs, LEARN, plug-in window). **BACK** returns to the instrument. Right-click a slot for OPEN, BYPASS, COPY, PASTE and CLEAR. A lit slot is on; a slot that's bypassed isn't lit.
* The instrument's sound goes through its effects first, then into the strip of the track it plays on (EQ, the track's inserts, sends, fader). Every note of the instrument goes through the one chain, so a reverb tail or a delay carries on across notes and tracks; the chain's output goes to the track of the instrument's **latest** note.
* The effects belong to the instrument: they're saved in the song (and Live sets), are undo steps, and go with it when you COPY / PASTE / DUPLICATE the instrument. CLEAR on the instrument clears them too. RENDER WAV and bouncing include them.
* A plug-in's delay (latency) on an instrument's slots is compensated: everything the instruments play waits for the latest of them (a plug-in instrument's own latency plus its slots'), so they stay in time whichever track they play on.

## Arrange page

**ARRANGE** in the sequence panel opens the song order full size, each position with a picture of its block's notes:

* Drag over positions to highlight them (or click one and Shift-click another); drag the highlight to move it (a red line shows where it will land).
* ▲ MOVE / ▼ MOVE (or `Alt+↑/↓`), COPY, CUT, PASTE, DUPLICATE (`Cmd+D`), DELETE — the same highlight and clipboard as the sequence panel.
* INSERT adds the BLOCK number after the cursor; SET makes the selected positions play that block.
* `Cmd+Z` / `Cmd+Shift+Z` undo and redo; double-click a position or press Enter to go back to the pattern.

**Instrument VOL** is a level for the whole instrument, on top of each note's own volume. `Cxx` still sets a note's volume, so you can write hats with `C20` on every other one for the groove and then pull all the hats down with VOL without touching the pattern. (MOD and MED files load with their instrument volumes written onto the notes as `Cxx` in the second effect column, so they sound exactly as before; SAVE MOD writes each `Cxx` at the level it actually plays at.)

## Selecting notes and effects with the mouse

Drag across the pattern to select notes and effects: the selection snaps to whole fields (note + instrument, FX1, FX2) and can span tracks. Shift-click selects from the cursor to the click; `Cmd+A` selects the whole block.

* `Cmd+C` / `Cmd+X` copy / cut the selection, `Cmd+V` pastes it at the cursor (each part goes back into the same kind of field, so effects land in effect columns), `Delete` clears it. The pasted part stays selected.
* Without a selection, `Cmd+C/X/V` still copy a whole track (add `Shift` for the whole block).
* A plain click moves the cursor and drops the selection. It's all undoable.

**The instrument lane:** the instrument numbers can be highlighted on their own, without their notes. With the cursor in a note's instrument number, `Shift+↑ / ↓` marks the numbers line by line; a drag (or a Shift-click) that starts and ends in the numbers does the same over several lines and tracks. The highlight is drawn on the two digits, with an outline. Then:

* `↑ / ↓` step every highlighted number by one, the same way as the INSTRUMENTS list (`↓` the next instrument, `↑` the one before). They stop at 01 and 3F and never wrap round. When the highlight holds one instrument, the INSTRUMENTS list follows it.
* **Right-click** in the highlight: **CHANGE INSTRUMENT...** comes first, listing the instruments that have something in them; pick one and every highlighted note plays it. A note with no number of its own gets the new one too; an OFF or a line with only a command stays as it was. The same menu has the next instrument (+1), the one before (−1) and **CLEAR THE NUMBERS** (the notes stay and play the track's last instrument).
* `Delete`, `Cmd+C / X / V` and Alt+drag work on the numbers alone: the notes and effect columns stay where they are, and a paste puts only numbers on the notes it lands on.

Each change is one undo step. With ordinary notes highlighted, the right-click menu ends with **CHANGE INSTRUMENT...** (the same list) and **TRANSPOSE...** (±1, ±5, ±7 or ±12 semitones), and `Cmd+↑ / ↓` transposes them. A transpose moves the notes alone, leaving their instruments, OFFs and effect columns as they were. A note that would go past `C-0` or `B-7` stops there, as a track transpose always has.

**MUTE / UNMUTE THE NOTES** (in the same menu, or `Cmd+Shift+U`; for a single note, its right-click **MUTE THIS NOTE**):
- The highlighted notes, or the one under the cursor, stay in the pattern with their pitch, drawn dimmed and struck through, but play nothing. Their instrument number and effect commands don't play either.
- The same again unmutes them. TRANSPOSE moves a muted note too. One undo step.
- A song with a muted note is saved in the newer song format, which earlier versions refuse rather than lose the notes.

**TRIPLETS...** (last in the same menu): highlight notes in one track and pick **3 IN 4 LINES** (eighth-note triplets on sixteenth-note lines), **3 IN 8** or **3 IN 16**.
- The notes, in order from the top of the highlight, go onto the triplet points. Each lands on its nearest line, with an `Mxx` in a free effect column for the rest: `M2B` a third of a line late, `MAB` a third early.
- A note that already has its own timing (`Mxx`, `EDx` or a slide) stays where it is. If both its effect columns are full, it goes on the nearest line only.
- Nothing moves if the highlight spans two tracks, another note is in the way, or the block runs out of lines. One undo step. Songs stay readable by earlier versions (`Mxx` is an existing command).

**Effect columns (FX1 / FX2):** typing a command moves the cursor along it - type `C`, the cursor goes to the first digit; `4`, the second; `0`, and the command is done: the cursor goes back to the column's first place on the next line (your EDIT STEP), as a finished entry always did. With the cursor in FX1 or FX2, `Shift+↑ / ↓` marks that column alone, line by line (past the lines shown: the view follows); copy, cut, paste, `Delete` and FILL then touch only that column's entries - not the notes, the instrument numbers or the other column. **SELECT ALL MATCHING** (right-click an effect command; the button at the bottom of the command window) marks every entry of that command in the same column, track and block, whatever its value - every `Cxx`, say, out of sight too; the lines between aren't marked, and copy, cut, `Delete`, FILL and conditions leave them alone. Each change is one undo step.

**Moving notes with the mouse:** hold **Alt** and drag a note - or the highlighted part, dragged from inside it - to another line or track; it lands where you let go, whole lines and whole tracks, kept inside the block (the highlight shows where while you drag). **Alt+Shift** and drag copies instead. A single note moves with its effects. One undo puts it all back.

## Bouncing highlighted notes to a sample

Highlight some notes (drag over them; it can cover several tracks), then right-click inside the highlight and pick one of these — or press `Cmd+B` for the BOUNCE dialog (below), whose THE HIGHLIGHTED NOTES offers the same four:

* **NO FX** — just the instruments' sound (with their UTILITY and own EQ), before their own effects and the tracks' mixer strips. Use it when the new sample will play through the same effects.
* **INSTRUMENT FX ONLY** — through the instruments' own inserts (see Instrument EQ and effects), but not the mixer.
* **MIXER FX ONLY** — after the tracks' strips (EQ, inserts and fader), plus what they send to SEND A / B, so a reverb or delay tail is in it; a track routed into a group is taken through that group (its effects and fader, and the groups it goes on into), as you hear it; the instruments' own effects are left out.
* **ALL FX** — both: the instruments' own effects, then the mixer.

The master's inserts and the Paula / Akai output stage are never in it. The new instrument's name says which (`BOUNCE T1`, `BOUNCE+IFX`, `BOUNCE+MFX`, `BOUNCE+FX`).

It plays just those lines of just those tracks, from the first highlighted line at the tempo and speed set there - in the BOUNCE dialog, with a progress bar and **CANCEL**, away from the playing sound (see below). Plug-in instruments are included; MIDI-out instruments can't be (they're hardware). After the last line it records on until the sound has died away (up to 10 seconds), so tails aren't cut. Plug-in delay is taken off the start.

The result is a new instrument in the first empty slot, named like `BOUNCE T1-2 000-015` (`BOUNCE+FX` with FX), at 44.1 kHz, stereo when it's stereo. `C-3` plays it exactly as recorded. It becomes the current instrument. Nothing else changes: the pattern and the instruments that played it stay as they are. Undo removes it.

### The BOUNCE dialog: one instrument (A / B / C) or a group

`Cmd+B`, or **BOUNCE... (ONE INSTRUMENT OR A GROUP - MODES A / B / C)** at the end of the highlight's right-click menu, opens the BOUNCE
dialog on the highlight. Nothing changes until you press BOUNCE; **CANCEL** (or `Esc`) closes it,
and while it renders stops at once and makes nothing.

* **WHAT TO BOUNCE** — **THE HIGHLIGHTED NOTES** (as above: NO FX, INSTRUMENT FX, MIXER FX or ALL FX, and RESAMPLE), **ONE INSTRUMENT**
  (pick it on the right: the instruments playing in the range, with their tracks) or **A GROUP** (a group something goes into).
* **MODE** (one instrument) — **A PROCESSED - NEW INSTRUMENT**: its EQ, effects and what moves them printed in; nothing copied; your notes
  stay as they are. **B RAW + ITS PROCESSING - NEW INSTRUMENT**: its sound before its EQ and effects, with those copied to the new instrument
  (plug-ins with their settings); what moves them stays with the original (listed); your notes stay as they are. **C REPLACE IN PLACE**: the
  instrument becomes its raw bounce, keeping its EQ, effects, MACROs, modulators and automation, and its notes in the range become one C-3
  (on its other tracks: OFFs). If it is used anywhere else (other blocks, elsewhere in this block, a LAYER, a table, a block played twice),
  those places are listed and BOUNCE waits until you choose **CLONE AND REMAP** (a new instrument for this range only - the original and the
  other parts stay as they are) or **REPLACE EVERYWHERE** (the parts listed change). Where another instrument plays on every track it uses,
  C can't keep the performance: use A or B.
* **A GROUP** — a new instrument from the group's output (after its EQ, inserts and fader), the tracks going into it lined up as you hear them.
* **WHAT HAPPENS** says exactly what will be made, copied, kept and changed, before you press BOUNCE.
* **OPTIONS** — **NORMALISE** OFF (the start), -0.3 DB or -1 DB (the gain is reported). The tail records until quiet (-90 dB for 1 s, at most 20 s; a
  cut tail is reported), at the session's rate, stereo (mono when both sides match), plug-in delay trimmed.

A and B and a group make a new instrument in the first empty slot and change no note; the new instrument plays **as recorded** (its sides and
voice model aren't added a second time). Every bounce - these, the highlighted notes' four and RESAMPLE - renders away from the playing sound
on a thread of its own, with a progress bar: the app keeps working, and **CANCEL** stops it at the next block and makes nothing (a plug-in in
the middle of a block finishes that block first). Hosted plug-ins are loaded and removed on the app's own thread, as they expect - loading a
slow one can pause the window for a moment before the render starts. Every bounce is **one undo step**, C's notes and instrument together.
While one renders, another can't start - no other bounce, RESAMPLE, range export or RENDER WAV; if anything in the song changes while it
renders (an edit, an undo, another song), nothing is made - bounce again.

**A plug-in that stops responding.** After CANCEL the dialog says **STOPPING** until the render really has stopped - only then does the
status line say **CANCELLED - NOTHING MADE**. If a plug-in stays inside one block for more than 2 seconds, the dialog says so in amber, by
name (**NOT STOPPED: ... ISN'T RESPONDING**). Nothing will be made, and no other render starts until it comes back. **CLOSE** puts the
dialog away so you can keep working and save your song; the render is cleared up by itself if the plug-in comes back. A plug-in that never
comes back can't be stopped safely from inside the app: quit, and open the app again. Quitting while a render runs stops it first, and the
app keeps answering while it waits. If a plug-in isn't responding, the status line says so, and quitting again then quits at once: the
song is saved first, and the next start also offers the autosave. The same goes for **RENDER THE RANGE** (its files are removed, so nothing
is left half-written).

**When a plug-in it needs can't be loaded** (not installed, or failing to load) nothing starts: the dialog names it. **C** never replaces
an instrument without it. For anything else, **BOUNCE ANYWAY - INCOMPLETE** renders without it: the new instrument's name starts
**INCOMPLETE** and the status line says what was left out - it won't sound like the original. Plug-ins the range doesn't use (another track's)
are never loaded, so they can't stop it. A render whose audio a plug-in broke, or that came out silent, is never taken in.

### AND THEN? (resampling)

Straight after a bounce it asks what to do with the new sample (each choice is one undo step; **KEEP IT AS IT IS** leaves it alone):

* **SLICE IT IN BREAK LAB** — opens BREAK LAB with it chopped at its hits, ready to play from the pads or rearrange.
* **MAKE IT A GRANULAR** — the instrument becomes a GRANULAR synth whose grains come from the bounce (SOURCE: SAMPLE, the same slot), and the ENGINE page opens: play it, scan it with POSITION, freeze it.
* **CRUNCH: AMIGA 8-BIT / SP-1200 (GRITTY) / MPC60 (WARM)** — re-samples it through that old sampler's converter: Amiga 8-bit at 16.7 kHz, SP-1200 12-bit at 26 kHz with a little drive, MPC60 12-bit at 40 kHz. The pitch and timing stay the same (its slices and loop move with it); the grit and the dull top end are in the sample itself.
* **REVERSE IT** — backwards.
* **STRETCH IT TO FIT A NUMBER OF LINES** — opens the sample editor's STRETCH, set to the nearest whole number of beats at the song's tempo; change LINES, PREVIEW, APPLY.

## Playing a block

While a block plays (▶ BLOCK, `Space`), picking another block — in the sequence, the BLOCK box, or the BLK corner — plays it **next, in time**: the block playing carries on to its end, then the new one starts from its top and loops, without a stop or a restart. The pattern shows the block that's waiting, and the status line says so (`BLOCK 005 PLAYS NEXT`). Pick the block that's playing to call it off.

**▶ BLOCK** while anything plays does the same: the block playing just loops from where it is (the song stays on it - nothing restarts), and another block waits for this one to end.

## Looping part of a block

Drag down the **line numbers** to mark some lines (or Shift-click a line number to mark from the cursor to there; `Cmd+[` / `Cmd+]` set the start / end at the cursor; `Cmd+Alt+Down` / `Up` move the loop on by its own length, `Cmd+Alt+Right` / `Left` double / halve it). The marked lines turn red and playback goes round them: `Space` starts at the first marked line, and song playback also loops there once it reaches that block. `Bxx`/`Dxx` jumps inside the loop are ignored so it keeps going. **LOOP** on the transport row turns it off and on again; marking new lines turns it on.

## Undo and redo

One history covers everything: notes and effects, block lengths, the sequence and block numbers, instrument settings and sound shaping, sample edits, loop points and slices, the built-in synths' knobs, **what you change in a VST3 / AU plug-in's own window** (an instrument or a mixer insert: once you let go and stop for about half a second, so a knob sweep is one step; Paula's own KNOB automation isn't counted), and song settings (BPM, speed, name, tracks, pans). With CHOPPAGE on screen, `Cmd+Z` / `Cmd+Shift+Z` are CHOPPAGE's own undo and redo (it keeps one for everything in it). `Cmd+Z` / `Cmd+Shift+Z` work on every page, and so do the **UNDO** / **REDO** buttons in the title bar (the sample editor and arrange page have their own buttons too). The status line says what was undone, e.g. `UNDO: TRANSPOSE TRACK +1`. It keeps the last 200 steps; loading or starting a song clears it.

## Sequence tools

* **Add a position**: **ADD** puts a new position straight after the selected one, playing the same block; change which block it plays with BLOCK − / + (any existing block). **NEW** makes a new, empty block (as long as the selected one) and puts it in a new position straight after the selected one, ready to fill. The arrange page's INSERT and SET do the same with the block number you pick there.
* **Highlight positions**: drag over them in the list (it scrolls by itself past the ends), or Shift-click to stretch the highlight. `Cmd+A` highlights the whole song. The arrange page shows the same highlight.
* **Highlighting**: drag over the names (anywhere right of the position numbers) to highlight positions — starting inside a highlight starts a new one — or click one and Shift-click another. The list scrolls as you drag past an edge, and follows the song while it plays.
* **CUT** (`Cmd+X`), **COPY** (`Cmd+C`), **PASTE** (`Cmd+V`, goes in after the highlight), **DUPLICATE** (`Cmd+D`, a copy straight after the highlight, which then gets highlighted) and **DEL** (`Delete`) work on the highlighted positions, or on the one selected.
* **COMBINE INTO ONE BLOCK** (right-click a highlight): the highlighted positions' blocks, one after another, become one new block (named after the first) in their place — 4 positions of 64 lines make one 256-line block. Up to 256 lines; the old blocks stay as they were for other positions. Sections that started inside the highlight go. One undo step.
* **LOOP SELECTION** (the button, or right-click): song play loops the highlighted positions, marked down the left edge. Press it again (or LOOP SECTION) to stop. The sequence panel and the arrange page share one clipboard: copy in one, paste in the other. Section dividers move with the music.
* The keys work after clicking in the list; any other key (notes, Space, undo) goes straight on to the pattern.
* **Move positions**: drag the highlight (or the selected position) by its **position numbers** (the hand pointer shows there) to a new place, press ▲ / ▼, or use `Alt+↑` / `Alt+↓` in the pattern. (Section dividers stay where they are when you move positions.)
* **CLONE IN PLACE**: if position 1 plays block 2, CLONE IN PLACE copies block 2 into the **next free block** and points position 1 at it. The next free block is the lowest-numbered block that's empty and not used anywhere in the song, or else a new block at the end. No other block numbers change and the song order keeps its length. Now you can change the copy without touching the other places block 2 is used. The status line says which block it used. With several positions highlighted, CLONE IN PLACE (the button or the right-click) gives **each highlighted position its own copy**, in the next free blocks: two highlighted positions that played the same block get a copy each. It's one undo step. If there aren't enough free blocks for all of them, nothing changes and the status line says so. **Cmd-click** positions in the SEQUENCE list to pick ones that aren't next to each other (Cmd-click again takes one away; a plain click or Shift-click goes back to a range): CLONE IN PLACE then gives each picked position its own copy, the others untouched, in one undo step.
* **NUM − / NUM +** (Block panel): swap the current block's number with the one before/after.
* **Block names**: double-click a position (or right-click → **BLOCK NAME...**) to name the block it plays (`AMEN CHOP`, `REESE`…). The name takes the place of the word BLOCK in the sequence list — `000  AMEN CHOP  003  DROP` — with a gap before the block number (which never changes) and a gap before the section name. A name too long for its space scrolls along on the playing, highlighted or pointed-at row. Every position playing that block shows it, and the BLOCK panel's title shows the current block's name. Saved in the song, undoable, copied by CLONE.
* UNDO / REDO (`Cmd+Z` / `Cmd+Shift+Z`) undo and redo all of these.

## Song sections

Mark the parts of a song (intro, drop, break…) with dividers in the sequence:

* **Click at the right of a row** in the sequence list (`+ SECTION` appears when you point there) to start a section at that position and name it. A line appears above the row with the name on the right. Click the name again to rename it or **Remove** it.
* A section runs from its divider to the next one (positions before the first divider count as one too).
* **LOOP SECTION** makes song play loop the section of the selected position. Pick a position in another section and playback goes there when the current block finishes, so you can jam between parts. The looped section is marked down the left edge.
* The **arrange page** shows the same dividers and names, has SECTION (add / rename / remove at the selection) and LOOP SECTION buttons, and clicking the name area at the right of a row works there too. Inserting, deleting, cutting and pasting positions moves the dividers with the music.
* Sections are saved in the song (`.prv`) and are undoable.

**Jumping while the song plays.** While SONG plays, click a position in the sequence list or the arranger, or a section's name at the top of the arranger, to go there. By default it waits until the block playing ends, then the song goes on from that position. The arranger marks the waiting position with a ring and **NEXT**. Click it again to call the jump off.

* Right-click a position for both kinds of jump: **PLAY THIS POSITION WHEN THIS BLOCK ENDS** and **JUMP TO THIS POSITION NOW**. NOW goes at the next line, from the top of the position, marked **NOW**. A jump waiting can be called off from the same menu.
* "When this block ends" means the block's last line, a `Dxx` or `Bxx` that ends it early, or the end of a marked line loop. Nothing restarts: notes ring on as they do across any block change.
* **A CLICK WHILE THE SONG PLAYS...** (on the same menu) sets what a click does: **PLAYS IT WHEN THIS BLOCK ENDS**, **JUMPS TO IT NOW** or **ONLY SELECTS IT** (no jump, as before). The setting is kept for every song.
* With LOOP SECTION or LOOP SELECTION on, a click picks the part to loop as it always has. A jump from the menu still goes, and then song play returns to the loop.
* STOP, a new start, or switching to block play calls a waiting jump off.

## Saving and your samples

**The song's name is its file's name**: SAVE AS `amen roller.prv` and the song is called `AMEN ROLLER` (shown at the top); load a `.prv` and it takes that file's name. It's also in the window's title bar. A new song is `UNTITLED` until it's saved. **NEW** (after "Clear") is a blank canvas: no instruments, one empty block, the mixer as new, 125 BPM. MODs keep the name inside them until you save them as `.prv`.

**SAVE** writes straight to the song's file with no window (the status line says where); the first save asks for a name. Saving happens **in the background**: the pattern and the music carry on while a big song is written (the status line says SAVING..., then SAVED), and the file is only replaced once the new one is complete. If something else has changed the file since you opened it, or changes it while it is being saved, SAVE doesn't ask: it first keeps that version in the app's own folder (`~/Library/Application Support/Paula's Revenge/Kept before saving` on a Mac), and the status line says so. **SAVE AS** always asks for a name, so you can keep versions (`tune v1.prv`, `tune v2.prv`…). If a name is taken: **OVERWRITE**, **RENAME / SAVE AS** or **CANCEL** (on a Mac its own save window asks). **LOAD** (`Cmd+O`) lists the ten projects you last opened or saved, the latest first: double-click one, or press **NEW SONG**, **BROWSE FILES** or **OPEN SONG**. One that has been moved says **NOT FOUND**. Opening or starting another project with unsaved changes asks: **SAVE FIRST**, **DON'T SAVE** or **CANCEL**. `Cmd+N` always asks before it starts a new one. The save folder and the song's file are remembered, the next time too. `Cmd+S` saves, `Cmd+Shift+S` is SAVE AS. **SAVE*** with a star (and a `*` after the song name) means there are unsaved changes.

**Autosave and crash recovery** (the app): every two minutes, when something has changed, a copy of the song goes into the app's own folder (written in the background, so the music doesn't stutter; the one before is kept too). If the app doesn't close properly — a crash, a plug-in taking it down, the power going — it asks next time: **RECOVER** the song (as it was at the last autosave, still pointing at its own file and marked unsaved, so SAVE puts it back where it belongs) or **START AS NORMAL** (the autosave is kept until the next one). A normal quit never asks. The folder: `~/Library/Application Support/Paula's Revenge/Autosave` on a Mac, `%APPDATA%\Paula's Revenge\Autosave` on a PC.

The window's title shows the song, a `*` for unsaved changes, and the block you're editing — `[BLOCK 003: AMEN CHOP]`.

A WAV that has its own loop points (a 'smpl' chunk, as sample libraries and samplers save them) loads with that loop, and a looped one with its root note too, so C-3 plays a C. Songs are self-contained: SAVE (`.prv`) stores every sample inside the song, stereo included, and a Live set stores the whole song with its samples. You can delete or move the original WAVs. **EXPORT SAMPLES** writes every instrument that has a sample to a folder you choose as `01 NAME.wav`, `02 NAME.wav`… (16-bit, stereo kept, at the rate that plays them at C-3).

## Projects, archives and where files go

Everything here is optional: a song is still one `.prv` file that saves and opens as it always did, and its format is unchanged.

**File Locations...** (the menu, or Cmd+K) says where each kind of new file goes - songs, samples, instruments, copies of your presets, exports, bounces, backups, archives, feedback reports, Drum Lab kits and patterns, tables and banks, colour schemes - and which folders HELIX and the ROM sounds look in. **DEFAULT FOLDER** is one folder for all of it: each kind then gets its own folder inside, made when it is first needed, unless you choose another place for that kind (samples you browse, and backups, don't follow it). **CHANGE...** picks a folder; **RESET** goes back to the default. Changing a place never moves, copies or deletes a file you have. If a place is on a drive that isn't connected the page says so, and nothing is saved anywhere else without asking you. The crash-recovery autosave always stays on this computer.

**Project Folder...** turns the open song into a project: one folder with the song, `Song Notes.md`, and what belongs with it (`Images`, `References`, `Exports`, `Versions`, `Assets`). The song you started from stays where it is, unchanged. Put the folder in iCloud Drive, Dropbox, OneDrive or Google Drive if you like: the app doesn't sign in anywhere, your cloud app does the syncing. Let it finish before you open the song on another computer.

* **Wavetables and breaks:** the wavetables of your own that HELIX plays and the breaks CHOPPAGE plays are copied into the project, and played from there. They are known by their contents, so two different files with one name are both kept, and another file with the right name is never used by itself. One that can't be found is named; **FIND IT...** (ARCHIVE > CHECK FIRST) looks for it, and asks before it uses a file that is different.
* **Song Notes.md** is plain text you can edit on a phone. SAVE writes the notes into the song and the file. If the file was changed outside, NOTES says so; **SHOW THE NEW NOTES** takes them. If both were changed, **COMPARE...** shows the two side by side: **JOIN THEM**, **USE THIS ONE** or **USE THE OUTSIDE ONE** - the copies not used go into `Versions`. A song keeps up to 20,000 bytes of notes (about 20,000 letters without accents).
* **KEEP THE LAST 5 SAVES** puts a copy of each save in `Versions` and keeps the newest five.
* **OFFER A LATEST PREVIEW WAV** asks after each save whether to render `Latest Preview.wav`.
* **The song itself changed on two computers:** songs are never merged. SAVE saves yours, and keeps the other version in the app's own folder first (Kept before saving).

**Collect All & Save...** puts the project into one ZIP: always the song, its notes, its wavetables and breaks and the list of plug-ins it needs; if you leave them on, a mixdown, a file for each instrument, the project's images and this version's installer; if you turn them on, stems, the untrimmed original samples and all your presets. It is made from one copy of the song taken when it starts, so you can play and work on meanwhile. Every file is read back and checked before it is called done. At the end four things are said separately: whether every file is whole, whether everything of the song's own is in it, which plug-ins it needs, and whether the mixdown and stems have the whole sound. Plug-ins, their licences and their own sample libraries are never copied.

**Where the samples are:** inside the song file (.prv), and again in each instrument's .prvi file: the sound itself, not a link to a WAV. So an archive has no loose WAV files unless you turn on the original samples, and it opens and plays after the folders they came from have gone.

**The installer:** the app can't make its own installer, so choose the file you installed it from once (ARCHIVE > **CHOOSE IT...**). It is checked against the app that is running; one that can't be checked is marked NOT VERIFIED everywhere. Nothing is downloaded or run.

**Open Project Archive...** unpacks an archive into a new folder of its own, checks every file, opens the song, and says what isn't installed on this computer. A damaged archive isn't unpacked, and nothing is ever written over.

## Saving instruments (MY INSTRUMENTS)

An instrument can be kept on its own, to bring into any song:

* Right-click it → **SAVE INSTRUMENT...**, and give it a name. It's saved whole, as a `.prvi` file in your instruments folder (**Documents / Paula's Revenge / Instruments**): its sample or its synth (a built-in synth's settings, a VST / AU's own state), loop, slices, phrases, chords, its EQ, its three insert effects and its MACRO knobs. A name you've used before replaces that one.
* Right-click any slot → **LOAD INSTRUMENT...** lists the instruments you've saved, by name; pick one and it goes into that slot (one undo step). **ANOTHER FILE...** opens one from anywhere else (one a friend sent you, say), and **SHOW THE INSTRUMENTS FOLDER** opens the folder, to back it up or share it.
* A VST / AU instrument needs that plug-in on the computer that loads it. A GRANULAR that plays its own sample keeps playing it in its new slot.

## Sharing songs between computers (Mac and PC)

Use a folder that your computers keep in step — **Dropbox**, **iCloud Drive**, **OneDrive** or Google Drive:

* **File → Shared Folder...** lists the synced folders it finds on this computer (or **CHOOSE ANOTHER FOLDER...**). Pick the same one on each computer, once; the songs go in `Paula's Revenge/Songs` inside it.
* **File → Save to Shared Folder** puts the song there; **File → Open from Shared Folder...** opens one. SAVE AS starts there too. Songs are self-contained (every sample is inside), so nothing else needs copying.
* **Plug-ins** are found on the other computer by their name and ID, wherever they're installed. The same plug-in in the same format (**VST3 on both** — install the VST3 on the Mac too, not only the AU) keeps its sound and settings; if only the other format is there (an AU on the Mac, the VST3 on the PC) it loads with its own default settings, and the log says so. A plug-in that isn't installed shows `!NAME` and keeps its settings for when it is.
* Let the sync finish before opening a song on the other computer. If a song won't open straight after it was saved elsewhere, it may still be syncing: wait a moment and try again. If both computers changed the same song, SAVE keeps the other one's version before it replaces it (see Saving).

## Bugs & requests (notes for the developers)

**Help > Bugs & Requests...** opens the notebook's **BUGS & REQUESTS** tab, next to SONG NOTES. It is one notebook on this computer, kept whatever song is open, and whatever was written in it before stays as it is.
- **+ BUG**, **+ FEATURE** and **+ GUI** start a numbered entry (BUG 001, FEATURE 002, GUI 003 ...). Type its title after the dash, then fill in its lines: a BUG asks what happened, the steps, what you expected and what happened instead; the others ask for a description. A session line above the entries says the date, the build, the computer and the song. A new one is written only when one of those changes.
- **Images** go with the entry the cursor is in, and are shown at the right with **VIEW** (full size; a click or Esc closes it) and **REMOVE** (out of the entry; its file is kept in "Feedback Images/Removed"). To add one:
  - **ADD IMAGE** (PNG or JPEG);
  - drop the file on the notebook;
  - paste a screenshot (Cmd / Ctrl+V, Mac and Windows);
  - **CAPTURE**, a picture of this window behind the notebook.

  An image with no entry yet starts a new BUG. Images are kept as files in "Feedback Images" beside the notebook, never in the song. A damaged file, WebP, or an image over 25 MB or 12000 pixels a side is refused and the status line says why.
- **COPY ALL** puts the text on the clipboard. **EXPORT TEXT** writes a copy to the Desktop.
- **EXPORT FEEDBACK ZIP** writes Twisted_Tracker_Feedback.zip to the Desktop: Feedback.txt, Report_Metadata.json, and the images named by their entries (Images/BUG_001_Mixer.png). It reads the ZIP back before saying it is done.
- Nothing is ever uploaded or sent: where it goes is up to you.

## Diagnostics (dropouts and other problems)

The app keeps a log of anything that could make the sound drop out: every audio block that took too long (and whether it waited for a page changing the song), the audio driver's own dropout count, the window stalling, saves and loads (with how long they took), the radio running dry or reconnecting, plug-ins that wouldn't load, and the audio device in use (its sample rate and buffer size).

* **Help → Save Diagnostics Report...** writes it all to a text file on your desktop — send that file in. **Help → Show the Log Folder** opens where the log is kept (`~/Library/Logs/Paula's Revenge` on a Mac, `%APPDATA%\Paula's Revenge\Logs` on a PC).
* The report starts with the counts for this session: blocks too slow (each one is a dropout), nearly too slow, the driver's dropouts, window stalls. A larger buffer in Audio/MIDI Settings (512 or 1024 samples) gives the computer more room.

## The standalone app window

The app uses the normal Mac window: **red** quits, **yellow** minimises to the Dock, **green** goes full screen. The app remembers its window size and position.

* **File:** New (`Cmd+N`), Load… (`Cmd+O`), Save (`Cmd+S`), Save As… (`Shift+Cmd+S`), **Autosave**, **Song Notes…**, **Save MOD…**, **Render WAV…**, **Export Samples…**, **Open from Shared Folder…**, **Save to Shared Folder**, **Shared Folder…**, Audio/MIDI Settings… (`Cmd+,`); on a PC also Follow System Output and Exit.
* **View:** Capture What I Played (`Cmd+R`), Sample Audio… (`Cmd+4`), **Record Note-Offs**, **Full Velocity** and **Auto Instrument** (ticked when on), **Pattern Grid…**, **Add a Track**, **Take the Last Track Away**, **Stereo Separation…**, **Follow MIDI Clock**, **CRT Scanlines**, **Track Scopes**, **Arranger**, **Pads**, **Command Palette…** (`Cmd+K`), Toggle Full Screen (`Ctrl+Cmd+F`; F11 on a PC), and on a Mac Follow System Output.
* The Mac's app menu has Audio/MIDI Settings, Follow System Output and **Quit** (`Cmd+Q`).
* **Help:** **Bugs & Requests…**, **Save Diagnostics Report…** and **Show the Log Folder** (see Diagnostics).

**Headphones (FOLLOW SYSTEM OUTPUT):** the app plays through whatever output your Mac (or PC) is using, and moves with it: plug in headphones, connect AirPods or another Bluetooth set, or plug in a USB interface that the computer switches to, and the sound goes there straight away (with a quick fade, so no click); unplug them and it goes back. The status line says where the sound went (`OUTPUT: EXTERNAL HEADPHONES`). It keeps your sample rate and buffer size when the new output can do them. **Follow System Output (Headphones)** in the app menu (next to Audio/MIDI Settings; on a PC in the File menu) turns it on and off; it's on to start with. Choosing a different device by hand in Audio/MIDI Settings (an audio interface you always want, say) turns it off, so your choice stays — the status line says so.

## Sample browser

LOAD in the instrument panel opens a browser in place of the pattern. Every sample you highlight **plays straight away** (turn AUTO PLAY off to stop that), with its rate, length, mono/stereo and a waveform shown underneath.

* **Click the waveform** to play from that point (drag to scrub).
* **Play it at different pitches** with the computer keys (same layout as the pattern, `C-3` on `Z` at octave 3 = as recorded, `[` `]` change octave) or a MIDI keyboard (MIDI 60 = as recorded).
* Samples load at their own rate, so they sound exactly as recorded. To lower the rate, use RATE / RESAMPLE in the sample editor.

| Key | Action |
|---|---|
| `↑` `↓` / `PgUp` `PgDn` | Move (and hear) the next sample |
| `→` / `Enter` on a folder | Open it · `←` or `Backspace` goes up |
| `Enter` / double-click | Load into the current instrument |
| `Space` | Play / stop (on every page: Space plays or stops; Return plays and records, or stops and switches EDIT off) |
| Note keys | Play the sample at that pitch |
| `Alt` + a letter | Jump to the next name starting with it |
| `Esc` | Close |

LOAD has five tabs: **SAMPLES**, **SYNTHS**, **VST / AU**, **MIDI OUT** and **CV OUT**. **SEARCH SAMPLES** shows only the files and folders here whose names hold what you type. **SAVED INSTRUMENT** (LOAD's first question, or MORE > LOAD INSTRUMENT...) lists your saved instruments, with a search, **ANOTHER FILE...** and **SHOW THE FOLDER**. SYNTHS shows every built-in synth as a large key: a press picks it, a second press, `Enter` or **LOAD INTO** loads it. An effect slot's **EFFECT...** opens the same kind of page for effects, with **BUILT-IN** and **VST / AU** tabs, a search and CANCEL.

Shortcut buttons cover Home, Music, Desktop, Downloads, Documents and Drives; FINDER… opens the normal Mac file dialog.

**Favourite folders**: **FAVOURITES** shows or hides a list of your own folders beside the files, as many as you like. **+ THIS FOLDER** adds the folder you are in (or the folder picked in the list). Click one to go there; right-click it to **RENAME**, **MOVE** or **REMOVE** it, or drag it to another place. Removing one only takes it off the list: the folder isn't touched. They're remembered on this computer, for every song and for the Twisted Drum Lab's lanes, and the four FAV folders of earlier versions are in the list already. If a favourite's drive isn't plugged in, the status line says so and the favourite stays.

## Sampling (recording audio)

Record audio straight into the selected instrument: from an audio interface, the mic or line-in, or from the app's own output (**RESAMPLE**).

* **Open it:** `Cmd+4` (`Ctrl+4` on a PC), **Sample Audio...** in the View menu, right-click an instrument → **SAMPLE (RECORD AUDIO)...**, or click an empty instrument's **NO SAMPLE - CLICK TO RECORD**. `Cmd+4` again (or Esc, or CLOSE) goes back.
* **SOURCE:** **INPUT** records the audio input chosen in Audio/MIDI Settings (the button at the bottom right of the page opens them); **RADIO** records the internet radio as it comes in (see Internet radio); **RESAMPLE** records everything the app plays — play the song or a block, or jam, and record what comes out, the classic way to build breaks and stabs. **MONITOR** lets you hear the input through the app (off to start with: with a mic, use headphones or it feeds back). The first time on a Mac, macOS asks whether Paula's Revenge may use the microphone: say OK, or there's only silence (System Settings → Privacy & Security → Microphone changes it later). On a PC, if it only records silence, allow desktop apps to use the microphone in Windows Settings → Privacy & security → Microphone.
* **CHANNELS:** STEREO, MONO (left and right mixed), LEFT or RIGHT — what goes into the instrument when you keep the take.
* **TRIGGER:** **MANUAL** records from the moment you press RECORD. **THRESHOLD**: RECORD arms it, and it starts when the sound goes over the THRESHOLD level (the red line on the meter), keeping the 20 ms before so the attack isn't cut. **WITH PLAYBACK**: RECORD arms it, and it records from when the song or block starts to when it stops — perfect for resampling exactly one block.
* **INPUT GAIN** (−24 to +24 dB) sets the level; the big L / R meter shows it, with a peak hold and a **CLIP** light. The clock shows how long you've recorded, up to 5 minutes.
* **RECORD** (or `R`) starts / arms it; **STOP** (or RECORD again) ends it. Armed and stopped before anything came in: nothing is recorded. You can go to another page while it records; the take waits on the SAMPLE page. The source, sampler, rate, channel and trigger keys wait until you STOP.
* **The take** shows as a waveform. **KEEP** (`Enter`) puts it in the instrument (one undo step) as `SAMPLE 05` and so on; **AGAIN** (`Backspace`) throws it away and records again. **TRIM SILENCE** cuts quiet at both ends and **NORMALISE** makes the loudest point full level; both are on to start with.
* **SAMPLER:** how the sound gets in. **CLEAN** (the default) is your interface as it is. The other two sample the way the old machines did — and you hear it while you sample (with MONITOR on), so what you keep is exactly what you heard:
  * **AMIGA**: 8-bit, at **8363 / 16726 / 22050 / 28867 Hz**, with no anti-alias filter — so high sounds fold back down as aliasing, the grit of the old Amiga samplers.
  * **S950**: 12-bit, at **7.5K / 10K / 15K / 22K / 24K / 32K / 40K / 48K**, through the S950's 6-pole anti-alias filter, which follows the rate (so 15K sounds dull and warm, not aliased).
  * **8 BIT / 12 BIT** pick the bits for either (an S950 at 8 bits, an Amiga at 12).
  * **INPUT DRIVE** (0 to +24 dB) overloads the sampler's input, as people did on the S950: its input goes soft and fat, then hits the converter's ceiling (the CLIP lights show it). On AMIGA it just clips hard.
  * The take is recorded at the sampler's rate and bits, and kept on those bits after NORMALISE.
* **AMIGA RATE** (CLEAN only): NONE keeps the recording's own rate (44.1 / 48 kHz…). 8363, 16726, 22050 or 28867 Hz resamples the take when you keep it; it still plays at the pitch you recorded.
* Then it's like any other sample: EDIT for the sample editor (slice, loop, rate), and it's saved inside the song. Your settings on the page are remembered.

## Internet radio

**RADIO** (bottom row, or `Cmd+5`) opens stations from all over the world to listen to and sample from — straight into the sampler, no effects. The stations come from [Radio Browser](https://www.radio-browser.info), a free community directory; it needs an internet connection.

* **GENRE**: jungle, drum and bass, breakbeat, hardcore, UK garage, dub, reggae, techno, house, jazz, funk, soul, hip hop, classical, world… (52 of them). **COUNTRY**: every country with stations, the busiest first. **Type** anywhere on the page to search by name or genre, then `Enter`. **STARRED** and **RECENT** are your starred stations and the last 30 you played.
* Stations that were working at the directory's last check are listed, the most played first, with their country, format and bit rate: **MP3**, **AAC** and **AAC+** (HE-AAC, good sound at low bit rates), and **HLS** — the way big broadcasters such as the BBC stream, a playlist of short pieces that keeps updating (in MPEG transport streams, fMP4 or plain AAC / MP3). AAC is decoded by the computer's own decoder (macOS's or Windows'). Ogg Vorbis, Opus, FLAC and encrypted (DRM) streams aren't played yet; if a station turns out to be one, the page says so. The last lists are saved, so the page opens straight away (and still shows them offline).
* **Double-click** a station (or `Enter`, or **PLAY**) to play it; **STOP** stops it. Right-click one (or **STAR**) to star it. NOW PLAYING shows the station, the track the station says is playing, and what it's doing: CONNECTING, BUFFERING (it gathers 3 seconds first, so a slow connection doesn't stutter), PLAYING, RECONNECTING 2/5 (a dropped stream is tried again by itself, waiting a little longer each time, up to 5 times) or FAILED and why.
* **VOL** is the radio's own level. The radio goes **straight to the output**: not through the mixer, the instruments' effects or the Amiga / Akai sound, and never into RENDER WAV or bounces. It keeps playing on the other pages (RADIO stays lit); the song plays over it.
* **GRAB BUFFER**: **5**, **10**, **20** or **30** seconds (remembered). The radio always keeps that much of what it just played. **GRAB** puts it in the **first empty instrument**, named after the station, exactly as it came off the stream — stereo, at the app's rate, not trimmed or normalised — **stops the radio**, and opens it in the sample editor to cut and slice (one undo step). The bar shows how much it holds: grab 6 seconds into a 20-second buffer and you get those 6. Changing the length keeps what it holds, up to the new length.
* For longer takes, or the AMIGA / S950 sampler, use the **SAMPLE** page with **RADIO** as the source.
* **Streams are copyrighted** — sample for your own sketches, and clear samples before releasing anything with them in.

## Sample rates

Each instrument has a **RATE**: the speed (Hz) it plays at on C-3. Samples load at their own rate (a 44.1 kHz WAV plays at 44100 on C-3, so it sounds as recorded). Rates are set in the sample editor:

* **RATE** (drag, use +/−, or double-click to type), **PRESET** steps through 8363 / 11025 / 16574 / 22050 / 32000 / 44100 / 48000. This leaves the sample data alone, so a lower rate plays lower and slower. The status line says how far it moves the pitch, e.g. `RATE 44100 > 22050 HZ: DOWN 12 ST (C-3 PLAYS AS C-2)`, and the header keeps showing the total, e.g. `22050 HZ (-12.0 ST)`. (The shift in semitones is 12 × log₂(new rate ÷ old rate).)
* **RESAMPLE** converts the data to the TO rate while keeping the pitch: use a low rate (11025, 8000…) for lo-fi grit, with **RAW** for no anti-alias filtering, the rough old-sampler way.

The rate is shown on the instrument's waveform, saved in songs, used for EXPORT SAMPLES, and converted for SAVE MOD.

## Time stretch (Akai style)

**STRETCH** in the sample editor opens the old-sampler time stretch, the warbly, metallic jungle stretch, for the selection or the whole sample:

* **CLASSIC**: the Akai sound, matched sample-for-sample to recordings of the real thing. The output is built from fixed-length cycles. Each cycle starts reading the source at the point the output has reached (so slices repeat when stretching and get skipped when squashing), and it fades in over two-thirds of the cycle while the previous slice carries on and fades out. The long, linear blend gives the smooth, phasey, metallic buzz of 90s jungle stretches.
* **REVISED**: cleaner. Each join is lined up by waveform shape (within 5% of a cycle) and crossfaded over 30% of a cycle.
* **HARD**: no lining up and no blend, so every join can click. Rougher than real hardware.
* **AKAIZER**: the method of Ben Burchett's Akaizer v1.2 (2006), rebuilt line for line and checked sample-for-sample against that routine. The sample is cut into grains of 2 × CYCLE samples, each shaped with a half-sine window, laid down at the grain rate and added up, clipping to 16 bits a grain at a time — the overlaps give it its own granular, slightly chorused sound.
  * **CYCLE** here is in the sample's own samples, as in the original (try 800).
  * **FREQ LINKED** (on): grains per second = 41000 ÷ CYCLE, the original's own constant. Turn it off to set **FREQ** (20–2050) by hand.
  * **STEREO QUIRK** (on, stereo samples): processes left and right interleaved like the original, so odd grain spacings swap the sides between grains. Off: each side separately with the same grains.
  * **SEMI / CENTS** first repitch the sample, then the grains stretch it to the length you asked for — the jungle trick of pitching a break up and stretching it back, in one go.
* **LOOP BPM → TO BPM** and **SET TIME**: sets TIME % to turn a loop at one tempo into another (136 → 170 = 80%).
* **TIME %** (25–2000%), **SEMI** and **CENTS** (pitch, independent of time), **CYCLE** (20–2000, default 1000; in 44.1 kHz samples like Akaizer, converted for the sample's own rate). A shorter cycle gives a faster, more metallic buzz; a longer one gives more robotic, echoey repeats.
* **FIT TO LINES** sets TIME % so the selection lasts that many lines at the song's speed and BPM.
* **PREVIEW** to hear it, **APPLY** to keep it (undoable).

The controls follow Akaizer (CLASSIC/REVISED, time factor, cycle length, transpose). The Akai firmware isn't open, so CLASSIC was measured instead: an Amen break and recordings of it stretched ×2 and ×4 on the real unit (one played back +12 and +24 semitones). Tracing every slice of the recordings back to the original showed fixed cycles, a constant jump back at every join (no searching for a better join point), and a straight-line crossfade lasting 2/3 of the cycle. Rendered with the same settings, CLASSIC matches those recordings to within 19–24 dB, about as close as the recording itself allows; the old splice methods managed 2–5 dB.

## Sample editor

EDIT in the instrument panel (or double-click the little waveform) opens a full-size editor. Stereo samples show left and right separately.

* **LOAD...** (beside TOOLS...): another sample into this instrument - the sample browser, and back here when it's loaded.

* **Select:** drag in the waveform, Shift-click to extend, double-click or SEL ALL for everything. Click once to place the cursor (where PASTE inserts). **Grab either end of a selection** (the pointer changes to ↔) to move just that end; clicking inside a selection keeps it.
* **Play it from the keyboard:** the computer keys (same layout as the pattern, `[` `]` for octave) and a MIDI keyboard play the sample at the key's pitch through the full instrument sound, several notes at once, with a playhead for each. **SEL KEYS** makes them play only the selection (looped when LOOP is on).
* **Zoom:** mouse wheel or ZOOM +/-, FIT SEL, FIT ALL. Click or drag the overview strip to move around. Zoomed right in, you see each sample as a step, the way Paula plays it.
* **DRAW:** draw the waveform with the mouse.
* **Edit:** CUT, COPY, PASTE, DELETE, CROP, SILENCE, REVERSE, MAX VOL (normalise), VOL −/+ (3 dB), FADE IN, FADE OUT, TO MONO. Edits work on the selection, or the whole sample if nothing is selected. Loop points, START / END and slices move with the audio when you cut, paste, resample or stretch.
* **Copy a part to a new instrument:** highlight it, then `Cmd+D` (or right-click, or **TOOLS...** → **COPY TO A NEW INSTRUMENT**). It goes in the first free slot with this instrument's sound settings (volume, OUT, envelopes, filter, EQ, TABLE), the loop, slices and START / END that fall inside it, and effects of its own set as they are now, a plug-in's settings included. Automation, modulation, macros and phrases stay with the original. This sample stays as it is. UNDO takes the copy away. With nothing highlighted, the whole sample is copied.
* **TOOLS...**: GAIN (any dB), NORMALISE, REMOVE DC, TRIM SILENCE (both ends), INSERT SILENCE (at the cursor), CROSSFADE LOOP (blends the end of the loop into what comes before its start, so the jump back is smooth), PITCH (± semitones, resampled: higher is shorter), SWAP LEFT / RIGHT, START / END from the selection or back to the whole sample, and SAVE SAMPLE. Each is an undo step.
* **SAVE...** writes the sample to a WAV wherever you choose (16-bit, stereo kept, at the rate C-3 plays it at, so it sounds the same anywhere). The folder is remembered.
* **START / END:** the **START** and **END** handles at the middle of the waveform set the part that plays (notes on the keys start at START) — drag them in and the rest is shaded and silent, but nothing is deleted (drag them out again for all of it). They're separate from the loop's **LOOP** / **LOOP END** handles at the top; a loop is cut at END. `9xx` offsets count from START, and SAVE MOD writes just START to END. Saved in the song, undoable.
* **Loop:** **LOOP** turns the instrument's loop on (the selection, or the whole sample) and off. Drag the **S** and **E** handles at the top of the waveform to move the start and end; you hear the loop while you drag. LOOP / TO type exact values, SET LOOP loops the selection. **PING-PONG** plays the loop forwards then backwards instead of jumping back to the start (saved in songs; SAVE MOD stores it as a normal loop).
* **Play:** PLAY plays from the cursor, ▶ SEL plays just the selection, REPEAT loops whatever's playing.
* Keys: `Space` stops whatever is playing (the song too); when nothing is, it plays the sample, `Cmd+X/C/V`, `Cmd+D` (the highlight to a new instrument), `Cmd+A`, `Delete`, `Cmd+Z` / `Cmd+Shift+Z`, `←` `→` scroll, `↑` `↓` zoom, `Esc` close.
* UNDO/REDO share the one history with every other page.


**Loop handles**: the **LOOP** and **LOOP END** handles at the top of the waveform set the loop start and end (the sample plays from START, then repeats LOOP to LOOP END). With no loop they wait at the two ends of the sample ("DRAG LOOP OR LOOP END IN TO LOOP"); drag either one in and the loop switches on. While you drag a handle the loop plays so you can hear the join. Exact numbers go in START / END below; LOOP switches it off again.
## Stems (splitting a sample)

**TOOLS → SPLIT INTO STEMS...** in the sample editor splits the instrument's sample into **DRUMS**, **BASS**, **OTHER** and **VOCALS** — four new instruments in the first empty slots (`AMEN BREAK DRUMS`, `AMEN BREAK BASS`…), stereo at 44.1 kHz, ready to slice, loop and play. It uses **Demucs v4** (Meta AI Research's hybrid transformer, the best open separator), running on your computer — nothing is uploaded.

* **BEST** runs the four fine-tuned models (each one the specialist for its stem): the cleanest split, about four times slower. **FAST** runs one model, for a quick listen or a rough idea.
* The models download **once**, the first time you use each (FAST about 175 MB, BEST about 700 MB), checked against their SHA-256; they're kept in the app's folder (`Stem Models`).
* It works in the background: a box shows how far it's got and about how long is left; the music and the other pages carry on, and **CANCEL** stops it. How long it takes depends on the computer's processor: as a guide, FAST takes about as long as the sample lasts (a bit less on a fast computer, a few times longer on an older or smaller one), and BEST about four times as long — a 30-second break: about half a minute FAST, two minutes or so BEST. The box tells you as it goes.
* The four stems add back up to the original. Each is one undo step. Long samples (whole songs) work too; they just take longer.
* The log (Help → Save Diagnostics Report) notes each split and how long it took.

## Groove and break tools

* **GROOVE** (bottom row; lit when on): the song's feel. Pick one, then how much (25, 50, 66, 75 or 100%). Notes on some lines play a little late — the pattern itself isn't changed, it's applied as the song plays (and in renders and bounces):
  * **SWING 16THS** — every second line late (at 100%, two thirds of a line: a triplet shuffle; 50% is a light swing).
  * **SWING 8THS** — lines 2 and 6 of every 8 late.
  * **LAZY BREAK** — a laid-back break: the beats on time, everything between dragging a little.
  * **PUSHED HATS** — the off 16ths on tracks 2, 4, 6, 8 a touch late.
  * **HUMANISE** — a small drift per line and track (the same every time, so it doesn't wander).
  * A note with its own `Mxx`, `EDx` or a slide keeps its timing. Saved in the song; undo takes it back.
* **CHOP TO PHRASE...** (right-click an instrument): the break cut up — **BY ITS HITS (AUTO)**, **ITS OWN SLICES**, or **4 / 8 / 16 / 32 / 64 EQUAL SLICES** — and written into a **new phrase** of the instrument, every hit a note of it (`C-3` = hit 1, SLICE TO KEYS on), each on the line where it falls, at enough lines a beat (LPB) that every hit has a line. TRANSPOSE is off, so any note on the instrument plays the chopped break (with other phrases already there, `@xx` picks it). The PHRASES page opens on it, to re-order the hits. BREAK LAB's **TO PHRASE** does the same with its slices. One undo step.
* **CHOP TO PATTERN** (right-click an instrument): a break, sliced — by its hits, when it has no slices yet — and laid out as notes on the cursor's track of the current block, each slice on the line where it falls in the break (over the block's lines, or BEAT SYNC's LINES when that's set). SLICE TO KEYS goes on, so `C-3` is slice 1, `C#3` slice 2… Two undo steps: the notes, then the slicing.
* **Right-click a highlight** for the break tools (as well as BOUNCE and the effect commands):
  * **REVERSE THE LINES** — the highlighted lines last first.
  * **STUTTER** — the first quarter of the highlight over and over to its end.
  * **RATCHET** — every note gets a roll that speeds up across the highlight (`R40` at the start down to `R10` at the end), in a free effect column (an occupied one is kept).
  * **RE-SEQUENCE THE SLICES** — the slice notes shuffled: the rhythm stays, which slice plays changes (a slice 1 on the downbeat stays put). Again for another order; undo goes back.
  * **FILL...** — **EVERY LINE**, **2**, **3**, **4**, **8** or **16 LINES**: the first note in the highlight (with its instrument and effects) from the top of the highlight to the bottom, on each highlighted track; the lines between are emptied. Without a highlight, right-click a note → **FILL DOWN FROM HERE...** fills from the cursor's note to the end of the block. The same list fills an effect column (FX1, and FX2 when it's shown) without touching the notes:
    * **FADE ITS FIRST VALUE TO ITS LAST**: put the start value at the top (say `C10`) and the end value lower down with the same command (`C40`). The lines between take values in proportion. Choose **EVERY LINE** or **ON THE NOTES** (only the lines with a note).
    * **ALTERNATE ITS FIRST TWO VALUES**: put two values in (say `C40` on the first hi-hat and `C20` on the next). They take turns from the first one down: **ON THE NOTES** for every other hit, or **EVERY LINE**.
    * Each highlighted track uses its own values. If a track has nothing to fade or alternate, it's left alone; if none has, nothing changes and the status line says what to put in first.

    Each fill is one undo step.

## Conditions and FILL

A short block can play differently each time round, like the conditional steps on Elektron boxes:

* **`?xy`** in an effect column: the step plays only on pass **x** of every **y** — `?12` the 1st time of every 2, `?22` the 2nd, `?14`…`?44` one time in four, `?48` the 4th of every 8. A block's passes count from when play starts: each time it starts again (looping, the song coming back to it, another position playing it) is the next pass.
* **`?01`** plays only in a **FILL**, **`?02`** only when not in one, **`?03`** only the first time the block plays, **`?04`** every time but the first.
* **FILL**: hold **F2** while it plays (the corner of the pattern turns red), or **Shift+F2** to latch it on and off. Put a snare roll on `?01` and the kick it replaces on `?02`, and F2 drops the fill in.
* **Highlight notes and right-click → CONDITION (WHICH PASSES PLAY)...** for the usual ones (1st / 2nd of 2, 1st–4th of 4, 4th / 8th of 8, FILL, NOT FILL, FIRST, NOT FIRST, NONE). It goes in a free effect column, or replaces a condition already there. Type `?` (Shift+/) in an effect column to write one by hand.
* `Kxx` (chance) works with it: a step with both plays on its pass, xx/FF of the time.

**FILL... on an effect column** (right-click highlighted notes, or `Cmd+Shift+F`): **FADE** from its first value to its last, **ALTERNATE** its first two, or **RANDOM BETWEEN TWO VALUES** - put one limit in FX1 (or FX2) on the first line and the other, the same command, on the last; it goes on the notes or on every line between them. The result is shown in the pattern in amber first, and the song plays unchanged: **APPLY** (Enter) writes it as one undo step, **ROLL AGAIN** (`R`) tries other values, **CANCEL** (Esc) leaves everything as it was. Once applied the values are ordinary ones and don't change by themselves. A line that holds another command is left alone, and a command that moves the song (a jump, a pattern loop), a condition, or one that names a chord or a table can't be randomised.

## BREAK LAB

**Cmd+6**, the **BREAK LAB** key (beside MODULATION, and in the bottom row), right-click an instrument → **BREAK LAB...**, or Cmd+K → PAGE: BREAK LAB. Again (or **CLOSE**, or Esc) goes back. A break from start to finish: its waveform and slices, four tabs beside it, and a pattern preview under it.

**Nothing here changes your sample or your song** until you press **KEEP SLICES**, **SAVE NEW**, **CHOP HERE**, **MAKE BLOCK**, **TO PHRASE** or **4 VARIATIONS** (or put a groove on ALL TRACKS). What you do is kept with the instrument and saved with the song. Every change is an undo step. **START AGAIN** forgets it and goes back to the instrument's own slices.

**SOURCE - the break**

* The waveform is cut into slices, each in its drum's colour: **K** kick, **S** snare, **H** hat, **O** something else. Click one to pick it and hear it.
* **CUT**: **AUTO** finds the hits; 4, 8, 16, 32 or 64 **EQUAL** cuts equal parts. **DETECT** cuts again; **SENS** up finds quieter hits. A **locked** slice never moves, whatever is cut again.
* **Markers**: drag one; Left / Right nudges the picked one (Shift: further); double-click the wave (or **ADD**) for a new one, on the nearest zero crossing; double-click a marker, Alt-click it or press Delete to take it away. Right-click for what the drum is, LOCK and the rest. The preview's notes go on playing what they played. Up to 64 slices.
* **- / +** zoom (or Cmd+wheel over the wave); the wheel moves along.
* **SOURCE BARS** gives the break's tempo; **BPM** sets it by hand. **FIT TO TEMPO** (BEAT SYNC) makes it last as many lines as it has beats at any song tempo; with **KEEP PITCH** it is stretched instead of repitched.
* **PLAY BREAK** plays all of it once, as it is set. A long break is made in the background while the song and the window go on; **STOP** or Esc cancels. The result can be 10 minutes long, or as long as the sample when that is more.

**SLICE - each slice's own sound**

* **GAIN**, **PITCH** (a sampler's: higher is shorter), **STRETCH** (the Akai kind, 25% to 2000%; **GRAIN CYCLE** sets its grains), **FILTER** (left low-pass, right high-pass), **BITS**, **ATTACK**, **DECAY**, **REVERSE**, and **LENGTH** (a note value at the break's tempo: 1/32 to 1/2, each also as a triplet, `T`, or dotted, `D`; 1 BAR, 2 BARS). A length the stretch can't reach (under 25% or over 2000% of the slice) is marked in the list and can't be chosen; if the tempo puts one out of reach later, the page says so in amber. **CROSSFADE** is the whole break's.
* **KEEP TIME** on: every slice starts where it did, whatever is done to them. Off: a longer one pushes the rest along.
* **TO ALL**, **RESET SLICE**, **RESET ALL**. A dot on a slice: it has settings of its own. A bar over it: it is locked.
* **KEEP SLICES** puts the markers on the instrument: C-3 plays slice 1, C#3 slice 2, and so on. The sound stays as recorded. If the song already has notes of this instrument, it asks first, also when they play its whole sample and not slices.
* **SAVE NEW** makes a new instrument of the break as you hear it, settings and layer included. The one you started from stays as it is.

**GROOVE - the break's feel**

* **GET GROOVE** measures how late each 1/16 of a bar is played, and how loud. The graph shows it. **GROOVE** also has ready ones (SWING, 2-STEP, LAZY SNARE, ROLLER, DRAG, BOUNCE) and the four you can keep with **SAVE GROOVE**, for any song.
* **AMOUNT**, **TIMING** (`Mxx` commands) and **VOLUME** (`Cxx`) say how much of it is used. **APPLY TO PREVIEW** puts it on the preview. If notes have timing of their own, it says how many and asks.
* **TARGET: ALL TRACKS** puts it on every track of the block you are on instead. That changes the song, so it always asks. The block's length and its lines stay as they are.

**LAYER - live drums under it: 4 ONE-SHOTS**

* **KICK 1**, **KICK 2**, **SNARE 1**, **SNARE 2**: a sample of your own in each. **BROWSE** opens the sample browser, favourites and all, and comes back. **×** takes the sample out; **M** switches a slot off; **S** is for listening here only, the song plays as it did.
* They are **live**. Both kick slots play under every hit that is a kick, both snare slots under every snare, started by the hit itself on the same sample. Move, copy, roll, swing or delay the note, change the tempo: they go with it. No extra notes, no extra track, nothing rendered. Turn a dial and the song has it at once.
* What counts as a kick or a snare is the letter on the slice. Right-click a slice to change it.
* Each slot has its own **START** and **END**, **VOLUME**, **COARSE** and **FINE** tuning, **PAN**, envelope (**ATTACK**, **DECAY**, **SUSTAIN**, **RELEASE**), **FILTER** (LP, HP, BP), **POLARITY**, and:
  * **MODE**: **ONE SHOT** rings through to its END, over other hits and note-offs; the next hit of the same slot, another instrument on the track, or STOP lets it go. **GATED** lets go when its hit ends.
  * **VELOCITY**: **FOLLOW HIT** goes up and down with the hit (`Cxx`, accents, slides); **FIXED** doesn't. Pitch commands move the break only.
  * **ALIGN**: up to 50 ms after the hit, or 10 ms before it. Before: the rest of the song is lined up to it by itself, and keys you play on that instrument come that much later.
* **AUDITION**: **SOURCE** is the break alone, **LAYERED** both, **SELECTED** only the picked slot. **BREAK** is the break's level beside the layers, **MIX TRIM** the level of both, in the song too. Nothing is turned down, compressed or limited for you: **PEAK** goes amber over 0 dB.
* The layers go through the instrument's VOL, effects and OUT, and its one track. They follow its ANTI-CLICK.
* They are saved in the song, in an instrument file (`.prvi`) and in archives, samples included. A song with live layers doesn't open in PW.19, RC1 or earlier: saving says so.
* **The whole break from one note** works too: each kick and snare has its layers as the playing gets there, at any pitch or tempo, from any offset, round a loop, and with **PLAY THRU**. Played backwards (`U01`), or on a ping-pong loop's way back, they start, forwards, as it gets down to each hit.
* A layer you take out, swap or switch off while it sounds goes in a few milliseconds, not with a click. A clean ending and the start of a hit are never faded.
* **SAVE NEW** asks: **KEEP THEM LIVE** in the new instrument, or **BAKE THEM IN** to its sample. Live is the exact one. Baked differs:
  * a long tail is part of the sound after it: in order it is the same, but a slice moved elsewhere takes the tail that lay over it along, and its own stops with it. Past the break's end a tail is cut;
  * a layer **ALIGN**ed before its hit begins in the slice before. That slice ends with it, and the hit's own slice lacks it;
  * pitch, **REVERSE**, `Cxx` and note-offs work on break and layers as one sound: **FIXED**, **ONE SHOT** and a tuning of their own are gone;
  * it has the break's sample rate: under a 22 kHz break the layers lose what is above 11 kHz. What would clip is turned down, and it says so;
  * the instrument's VOL, effects and OUT are not baked in. They stay on the new instrument, as do the track's and the master's where they are.

**LAYER - MATCHED BREAK**

* Pick another sample instrument and its **LEVEL**, and which hits it goes under. One sample goes under every chosen hit. A sliced break goes hit by hit, kick under kick, snare under snare. **SLICE + LAYER** plays the picked slice with it; **SAVE NEW** makes the two one instrument.

**PATTERN PREVIEW**

* One row is a bar of 16 steps: which drum, and which slice. Click a step to pick and hear it, **double-click** to put the picked slice there, **right-click** to clear it. A mark at a step's foot: it is off its line by that much. An amber dot: it has another command.
* **PREVIEW** (or Space) plays it round and round at the song's tempo; **STOP** (or Space). It plays on while you change things.
* **MIX** (the way it starts) plays it as the song will: the instrument's effects, the track you are on, its sends, group, the master. While the song plays it goes in time with it, in place of that track's notes; they come back when it stops. It also stops with the song, when you leave the page, or open another project. Notes, mutes and routing are never touched. If the song plays this instrument on another track too, its effects stay with that track and the preview is heard there; the page says **HEARD THROUGH TRACK 3**. To hear it by itself: stop the song, press **DRY**, or preview a copy of the instrument. Long tails, groove, rolls and modulators started by notes come as they will in the song. **DRY** plays it here alone, without effects or the mixer.
* **BARS** 1, 2 or 4. **STYLE** has twelve: '94 ROLLERS, '96 TECHSTEP, AMEN CHOPS, DRILL'N'BASS, '93 HARDCORE, RAGGA, LIQUID, CLASSIC '94, ROLLER, TWO-STEP, HALF-STEP, GARAGE - and **AS RECORDED**, which puts the break's own pattern back. **WRITE BEAT** writes one from the break's own drums; **MUTATE** changes a few things; **RE-ROLL BAR** writes only the picked bar again (click BAR 1, BAR 2...). **COPY BAR** / **PASTE BAR**.
* **TIMING**: **EXACT** puts each hit where the break has it (`Mxx`); **1/16 GRID** puts them on the lines. Hits too close together for a line each are counted under the steps, never dropped silently.

**PATTERN - tools for the preview**

* **CUT UP**, **GHOST NOTES**, **RANDOM SLICES**, **RATCHETS**, **SHUFFLE**, **GHOST ROLL**, **HALF-TIME**, **DOUBLE-TIME**, **ROTATE**, **HUMANISE**, **MORPH** and **SHIFT TIME**, each with its own amounts and choices. **APPLY / EDIT ME** does it (again for another go); **REVERT** or UNDO goes back. **WILD** is for WRITE BEAT, MUTATE and RE-ROLL BAR.

**Into the song**

* **TRACK**, then **CHOP HERE** (onto this block), **MAKE BLOCK** (a new block after this position), **TO PHRASE** (one note plays it) or **4 VARIATIONS** (four new blocks: two changed a little, a new beat, and a new beat that ends in a ghost roll; the other tracks are copied).
* They are ordinary notes: edit them as any others. A track with something on it is asked about first: replace it, or write only where it is empty.
* Notes can't play a slice's settings or the layer. So with those, it offers to save the break as a new instrument and use that.

## Slicing

**SLICE** in the sample editor opens the slicer:

* **AUTO** finds the hits (drum hits, notes) by jumps in loudness; **SENS** (1–100) sets how quiet a hit it will catch. **EVEN** cuts **COUNT** (2–64) equal slices.
* The slices show as numbered tabs along the bottom of the waveform. Drag a tab to move that slice point, double-click the waveform to add one, Alt-click a tab to remove it (or ADD AT CURSOR / REMOVE / CLEAR ALL). Click a tab to select and hear that slice.
* **SLICE TO KEYS**: notes play slices instead of the whole sample: `C-3` = slice 1, `C#3` = slice 2, `D-3` = slice 3 and so on, each at its own pitch and stopping at the end of its slice. This works in patterns, from the computer keys and from MIDI. Every note plays a slice: past the last one they wrap round to slice 1 again, and below `C-3` they count back from the last (with 8 slices, `B-2` is slice 8 and `C-2` slice 5) — so a note typed in the wrong octave is never silent. To pitch one hit up or down, add `Ixx` to that note (`I8C` = an octave up, `I7B` = 5 semitones down).
* Without SLICE TO KEYS, `Sxx` plays slice xx+1 of the instrument's slices (`S00` = slice 1). Instruments with no slice points still split into 16 equal parts, as before.
* **No slices: the `Sxx` parts are shown.** With no slice points, the sample editor draws the 16 equal parts `Sxx` plays — faint lines across the wave between START and END, with **S00**…**S0F** tags along the bottom (as Renoise shows its slices). When the wave is too narrow for all 16 tags, only some are labelled; zoom in to see them all. Move START or END and the parts move with them. Add a slice point and the parts give way to the slices.
* **SXX PARTS** — how many parts: **16** (a one-bar break in 16ths), **32**, **48** or **64** (a four-bar break in 16ths, `S00`…`S3F`). Click an Sxx tag on the waveform, **SXX: 16 PARTS** in the slicer, or **SXX: … PARTS...** in the waveform's right-click menu. The bars are marked with stronger lines; when the tags don't all fit they go every 2, 4, 8 or 16 parts, so they stay on the beats. Each instrument keeps its own (saved in the song and in instrument files; songs from before keep 16). `Sxx` past the last part goes round again: with 32 parts, `S20` is `S00`.
* **SNAP TO HITS** (on / off, in the SXX PARTS menu) — on, each Sxx part starts on the drum hit nearest its equal cut (within a quarter of a part) instead of exactly on the cut, so a break that isn't on the grid plays each hit whole; the tags on the waveform move with them. `S00` stays at START; where there's no hit near a cut, the part stays on the cut. On for new instruments; songs from before keep it off, so they play as they did. Saved in the song.
* **PLAY THRU** (on / off, in the slicer beside SXX PARTS, or the waveform's right-click menu) — on, a slice (SLICE TO KEYS or `Sxx`) or an Sxx part starts at its point but doesn't stop at its end: it plays on to the sample's END (and round its loop, if it has one). Off (as before), each stops at its own end. Each instrument keeps its own, saved in the song and in instrument files; one undo step. Handy for starting a break from any hit and letting it run, then cutting it with the next note or `ECx`.

## Stereo samples

Stereo files stay stereo. A stereo sample plays with its own stereo image, centred, instead of following the Amiga left/right track layout (`8xx` still pans it). Mono samples behave exactly as before. Stereo is saved in `.prv` songs; SAVE MOD mixes stereo samples down to mono because the MOD format can't hold stereo. TO MONO in the sample editor converts one yourself.

A song has **8 tracks** to start with, and up to **16**. **+** at the top right of the pattern adds one (it goes to the new track); right-click **+** — or right-click a note, or View → Add a Track / Take the Last Track Away — to **ADD A TRACK**, have **ALL 16 TRACKS**, **TAKE AWAY** the last one or go **BACK TO 8 TRACKS**. A track taken away keeps its notes (hidden, not played) until it's added back; it's one undo step. Old songs open with their 8 tracks, a 4-channel MOD fills tracks 1–4, and a module with more channels opens with up to 16.

**Moving a track.** Drag a track's name left or right in the pattern's header and let go where it should be (**Esc** while dragging cancels) — or right-click a note: **MOVE THIS TRACK LEFT** / **RIGHT**. Everything goes with the track: its notes and commands in every block, its name, pan, mixer channel (EQ, inserts and their effects — the same ones, a plug-in keeps its settings — sends, fader), destination, AUTO knobs, automation lanes, the modulation aimed at it, a modulator's TRACK / NOTES FROM, the duck, an instrument's output and layer tracks, the CV sources, mute and solo. Tracks without a name are numbered by their place, so they renumber. A moved track keeps the Paula channel it played on — its AUTO side (the mixer's pan shows **AUTO L** / **AUTO R**) and the track it shares a channel with under 8CH GRIT — so the song plays exactly as before. It is one undo step. A track can't be moved while the song plays (stop first).

Tracks are shown a page at a time: **BIG VIEW** (on by default, large text) shows 4, with a tab beside them to the next 4 — **TRACKS 5-8 ▶**, **TRACKS 9-12 ▶**… and from the last page **◀ TRACKS 1-4** (in a small window just the numbers). With BIG VIEW off, or the panels hidden, a page is 8 tracks (**TRACKS 9-16 ▶**). Moving the cursor past the page's last track turns the page. Every track 9–16 has its own mixer strip (EQ, inserts, sends, fader), panning and AUTO knobs, like 1–8; on the mixer's strips page **TRACKS 9-16 ▶** shows their strips. The colours of tracks 9–16 are those of 1–8. Saving a MOD with tracks 9–16 in use makes a 16-channel module (`16CH`, as FastTracker 2 and OpenMPT play).

## LIVE MODE

**LIVE** (bottom row, or `Cmd+7`) is for playing the song live: launching blocks in time, playing slices, and throwing effects over the whole mix.

* **PADS** - 16 big pads, also on the keys `1 2 3 4`, `Q W E R`, `A S D F`, `Z X C V` (four rows of four, as on the screen).
  * **BLOCKS**: each pad is a block (`-` / `+` for the next 16). Stopped, a pad starts its block playing; playing, it's next - it takes over **AT** the next bar (16 lines), beat (4 lines), line, or at once (click **AT:** to change it), and loops until you launch another. The playing pad is lit; the one waiting blinks.
  * **SLICES**: each pad plays the current instrument's slices (C-3 = slice 1), or its notes up from C-3 if it has none. With **EDIT** on while the song plays, what you play goes into the pattern on the cursor's track, on the line playing.
* **REC ARRANGE**: press it, launch blocks, press it again - the blocks you played, in order (and every time one looped round), become the song's **sequence**. One undo brings the old sequence back. A quick way to jam out an arrangement.
* **Held effects** on the whole mix - hold the button (or its key) and let go to stop. Every one fades in and out, so nothing clicks:
  * **REPEAT 1/4**, **1/8**, **1/16** and **STUTTER 1/32** (keys `5 6 7 8`): the next slice of that length is caught and repeats, in time with the tempo.
  * **TAPE STOP** (`T`): the mix slows to a stop, pitch and all; let go and it spins back up.
  * **FILTER DOWN** (`G`) sweeps a low-pass down while held, **FILTER UP** (`B`) a high-pass up; let go and it opens again.
* **PLAY** / **STOP** (or `Space`), **VISUALS** (below), **CLOSE** (or `Esc`).

## VISUALS

**VISUALS** (`Cmd+8`, or the button on the LIVE page) fills the whole window with a light show that moves with the song's sound - for live sets, or a screen recording to go with a release. The mix's lows, mids and highs move the bars and waves; the notes as they play make the flashes. Five scenes: **PRISM** (glowing bars in four lobes of colour, wave strands woven through), **RAINBOW** (a rainbow of thin bars with a stave of notes flowing along it, a note for each note played), **RIBBONS** (glowing crossing waves, cyan to gold to red, with their reflection), **PASTEL** (rounded pastel bars on navy, mirrored below) and **MESH** (twisting ribbons of dashed lines with soft lights behind). **AUTO** moves to the next one every 20 seconds or so. **Tab** (or the buttons at the top) changes the scene. The buttons hide when the mouse is still. Space / Return play and stop as usual; `Esc` or `Cmd+8` goes back.

## Keys

**Menu > Keyboard Shortcuts...** (under All Commands...) shows every key in the app, Mac and Windows, grouped and searchable by what it does or by the key itself (type `space`, or `shift+space`). It is a reference: nothing in it runs, and playing goes on.

| Key | Action |
|---|---|
| `Z S X D C V G B H N J M` | Notes, lower octave (`, L . ; /` continue upwards) |
| `Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0 P` | Notes, upper octave |
| `1` | Note off |
| `0–9 A–F` | Hex entry in the instrument / command columns |
| `Space` | **Play / stop** without touching EDIT: the block (from the loop start when a loop is marked) · `Shift+Space` the song |
| `Esc` or `\` | Edit mode on/off (`\` is the key next to Return on a UK Mac keyboard) |
| `Return` | **Play and record**: plays the block with EDIT switched on; press again to stop, and EDIT goes off · `Shift+Return` the song · `Cmd+Return` plays the block from the cursor line (no record) |
| Arrows | Move · `Shift+↑/↓` 4 lines · `Shift+←/→` track |
| `Tab` / `Shift+Tab` | Next / previous track (in the pattern). On an instrument's pages: **EDIT → EQ/FX → PARAMS → the pattern**, and round again (`Shift+Tab` back) |
| `Alt+←/→` | **The tracks before / after** (1-8, 9-16): the cursor keeps its line and column |
| `Alt+Shift+←/→` | **The part of the block before / after** in VIEW 1/2, 1/4 or 1/8; otherwise 16 lines |
| `Cmd+Alt+1` | **VIEW FULL**: the whole block |
| `Cmd+Alt+2` | **VIEW 1/2**: half the block to a page |
| `Cmd+Alt+3` | **VIEW 1/4**: a quarter to a page |
| `Cmd+Alt+4` | **VIEW 1/8**: an eighth to a page |
| `PgUp` / `PgDn`, `Home` / `End` | The same as `Alt+Shift+←/→`; the first / last line (on a MacBook: `Fn` with the arrows) |
| `[` `]` | Octave down / up — on every page (PARAMS, plug-in, MIDI out, sample editor, CHORDS, SAMPLE, mixer), also with a plug-in's own window in front |
| `-` `=` | Previous / next instrument |
| `Delete` (⌫) | Clear the selection, or the field under the cursor |
| `Shift+Delete` | Remove the line (pulls the track up) |
| `Alt+Delete` | Insert a blank line (pushes the track down) |
| `Cmd+C / X / V` | Copy / cut / paste the mouse selection, or the track · add `Shift` for the whole block |
| `Cmd+A` | Select the whole block |
| `Cmd+B` | Bounce the highlighted notes to a new instrument (asks NO FX, INSTRUMENT FX ONLY, MIXER FX ONLY or ALL FX) |
| `Shift+Cmd+B` | RESAMPLE: the highlight (or the block) into a new instrument, sliced and BEAT SYNC'd |
| `Cmd+↑ / ↓` | Transpose the highlighted notes a semitone, or the whole track when nothing is highlighted · add `Shift` for an octave (see The instrument lane) |
| `Cmd+Z` / `Cmd+Shift+Z` | Undo / redo (everywhere, plug-in windows included; with CHOPPAGE on screen, its own undo) |
| `Cmd+[` / `Cmd+]` | Loop start / end at the cursor line |
| `Cmd+Alt+Down` / `Cmd+Alt+Up` | Move the loop down / up by its own length (0-15 becomes 16-31) |
| `Cmd+Alt+Right` / `Cmd+Alt+Left` | Double / halve the loop's length (from its first line) |
| `Cmd+S` / `Cmd+Shift+S` | Save / save as |
| `Cmd+2` / `Cmd+1` | Mixer / pattern |
| `Cmd+Shift+2` | The MODULATION page |
| `Cmd+0` | The ARRANGER over the pattern (again to close it) |
| `Cmd+N` | NEW song (it asks first) |
| `Cmd+L` | LOOP on / off (mark a loop first, or pick a paged view) |
| `Cmd+Shift+D` | CLONE IN PLACE: the sequence position (or each highlighted / picked one) gets its own copy of its block |
| `Cmd+I` | CHANGE INSTRUMENT... on the highlighted notes or instrument lane (nothing highlighted: the note under the cursor) |
| `Cmd+Shift+F` | FILL...: the first note every n lines, or FADE / ALTERNATE / RANDOM values in an effect column, shown before they are written |
| `Cmd+J` | CONDITION... on the highlighted notes (which passes play) |
| `Cmd+Shift+I` | SOLO the selected instrument (again: off) |
| `Cmd+Shift+M` / `Cmd+Shift+O` | MUTE / SOLO the cursor's track (again: off) |
| `Cmd+Shift+U` | MUTE / UNMUTE the highlighted notes (or the one under the cursor): kept, but playing nothing |
| `Cmd+3` | CHORDS: the chord table (again to go back) |
| `Cmd+4` | SAMPLE: record audio into the instrument (again to go back) |
| `Cmd+5` | INTERNET RADIO (again to go back) |
| `Cmd+6` | BREAK LAB (again to go back) |
| `Cmd+7` | LIVE MODE (again to go back) |
| `Cmd+8` | VISUALS, the whole window (again, or `Esc`, to go back) |
| `Cmd+9` | The instrument's TABLE (again to go back) |
| `F2` (hold) / `Shift+F2` | FILL while held / latched on or off |
| `F4` | **HOLD KEYS** on / off: notes stay on after their keys come up (play one again to stop it) |
| `Cmd+F` | FOLLOW on / off (the view moves with playback) |
| `↑ ↓` `Page Up` `Page Down` `Home` `End` | with the sequence clicked last: pick the position before, after, a list's height on, the first or the last (`Shift`+arrow highlights on to it). With the instrument list clicked last: the same for the instrument |
| the note keys, `[` `]`, `Cmd+C` `Cmd+X` `Cmd+V` | with the instrument list clicked last: play the instrument (nothing is written into the pattern), its octave, and copy, cut or paste the instrument with its effects, settings and modulation |
| `Cmd+R` | CAPTURE: what you just played goes into the pattern · with the instrument list (or the sequence) clicked last, it **renames** the instrument (or the block) instead |
| `Cmd+O` | Load a song · in the LOAD window: `↑` `↓` pick a project, `Return` opens it, `Esc` closes |
| `F1` / `Cmd+/` | HELP: this manual, inside the app |
| `Cmd+K` | All Commands: find anything by its name or its key, and do it |

A MIDI keyboard plays the current instrument, and records notes at the cursor when edit mode is on. MIDI 60 = `C-3`.

**STOP** pressed while already stopped is a **panic**: every MIDI-out instrument sends note-offs and All Notes Off.

## Recording, note-offs and CAPTURE

* With **EDIT** on, notes from a MIDI keyboard or the laptop keys go in at the cursor (while playing with FOLLOW on, on the nearest line — see **QUANTISE** below).
* **HOLD KEYS** (`F4`, or HOLD KEYS in the `Cmd+K` palette): a note you play stays on after its key comes up; play the same note again to stop it, and `F4` again stops them all. It's for laptops: while a key is held, macOS ignores the trackpad (so your palm can't move the pointer as you type) — which is why the mouse won't move while you hold a note. With HOLD KEYS your hands are free; an external mouse isn't affected either way.
* **Note-offs:** on a plug-in or MIDI-out instrument, letting go of a key while the song or block plays writes `OFF` on the line playing at that moment (the next line if it's still the note's own line), so held sounds stop where you stopped them. It never writes over another note.
  * **Legato:** if you let go of a key as (or just after) the next one goes down, no `OFF` is written — the next note ends the old one by itself. So the OFF never lands on top of the next note, and the next note isn't pushed onto another track. The same goes for CAPTURE.
  * **NOTE-OFFS** in the title bar (also right-click EDIT, and the View menu) switches note-off recording off altogether: live, step entry and CAPTURE then write notes only. It's remembered. In step entry (stopped) that's off to start with, because the OFF would land where your next note goes: right-click **EDIT** and switch **STEP ENTRY NOTE-OFFS** on if you want them.
* **CAPTURE** (like Ableton's Capture MIDI): the app always listens to what you play, even with EDIT off, and keeps the last two minutes. Liked what you just noodled? Press **CAPTURE** in the title bar (or `Cmd+R`, or right-click EDIT, or the View menu) and it goes into the pattern as one undo step:
  * played while the song or block was playing: each note on the line where you played it, in the block that was playing (snapped to the grid — see QUANTISE below). **One take is one time round**: each time playback goes back to the start (the end of the song, a looping block, the loop lines) a new take begins, so loops never pile up on each other. CAPTURE takes the latest time round that had notes in it: play on the 2nd time round, let it go round 5 more times without playing, and CAPTURE still writes the 2nd. A note held over the wrap gets its `OFF` where you let go, early in the block, so it rings over the loop as played;
  * **QUANTISE** (right-click EDIT → QUANTISE...; remembered) — for live recording and CAPTURE alike. **EVERY LINE** to start with: each note goes on the nearest line, with no `Mxx` — so a note hit a hair early lands on the beat it was meant for, not the line before. **EVERY 2 / 4 / 8 LINES** snaps to a coarser grid (from the top of the block). A live note snapped onto a line playback hasn't reached yet isn't played again when it gets there (you heard it as you played it). **OFF**: live notes go on the line playing, as before, and CAPTURE keeps your timing with `Mxx` micro-moves;
  * played while stopped: from the cursor, at the song's BPM and speed, the first note on the cursor line (the notes since your last pause of more than 4 seconds).
  * Notes go on the cursor's track; chords that match the chord table go in as one note + `#xy` (see below), other notes played together spread across the next free tracks. It never writes over a note (it moves along, or skips and says how many). Plug-in and MIDI-out notes get their note-offs. After a capture it starts listening afresh.
* **FOLLOW INSTRUMENT** (on to start with; right-click EDIT, or the View menu): clicking a note in the pattern — its note, instrument number or effect columns — picks its instrument in the INSTRUMENTS list (scrolling to it). A cell without an instrument number uses the last one above it on that track; clicking an empty cell changes nothing. It works on every page of tracks. It's remembered.
* **FULL VEL** (title bar; also right-click EDIT and the View menu): ignores how hard you hit the keys on a MIDI keyboard — every note plays and records at full velocity (127). Off: the keyboard's velocity is used. It's remembered.
* **Chords you play** (DETECT CHORDS, on to start with): on a plug-in or MIDI-out instrument, notes pressed together (within 60 ms) that match a slot in the song's chord table go in as **one note, the root, with `#xy`** on one track — when recording with EDIT on, and when CAPTURE writes them in. See Chords.

## Effect commands

**Right-click an effect cell** in the pattern (FX1, or FX2 when it's shown) for **EFFECT COMMANDS** (a cell holding a chord, `#xy`, gives the chord list instead). The commands are down the left, code and name (the arrows move through them; typing a command's letter jumps to it, and `E` again steps through the E commands). On the right is a how-to card for the one you've picked:
* its name, and what it does;
* its digits, big, each with what it means under it (`U` FX PAD, `2` WHICH PAD, `3` HOW MANY LINES) and, beside them, what it'll do in words (`= ROLL FOR 3 LINES`). **Click a digit** and type `0`–`F` into it (Tab goes from digit to digit), or turn the mouse wheel over it; `←` / `→` nudge it;
* what each digit can be (`WHICH PAD: 0 LET GO - 1 STUTTER - 2 ROLL...`);
* **EXAMPLES**: click one to put it straight in the cell.
* **`#` CHORD**: clicking it in the list (or `Enter` on it) opens the chord list, as before; its card lists the song's chords as examples, so a click there puts that chord straight in.
It opens on the command and value already in the cell (a new command starts from its first example). **INSERT** (or `Enter`, or a double-click on a command) puts it in, as one undo step; `Esc` closes it.

Same numbering as ProTracker, so MOD files load straight in.

| Cmd | Effect |
|---|---|
| `#xy` | **Chord**: plays chord slot `xy` from the song's chord table, held, on plug-in / MIDI-out instruments (on a sample instrument, just the note). Type `#` with Shift+3; first in the right-click list. See Chords |
| `?xy` | **Condition**: the step plays only on pass `x` of every `y` times its block plays (`?12` the 1st of every 2, `?44` the 4th of every 4). `?01` only in a FILL (hold **F2**), `?02` not in a FILL, `?03` only the first time, `?04` every time but the first. Highlight notes and right-click → **CONDITION...** for the usual ones |
| `@xx` | **Phrase**: the note plays the instrument's phrase `xx` (`@01`–`@10`); `@00` plays its sample, not a phrase. See Phrases |
| `$xx` | **Table**: the note plays with instrument `xx`'s TABLE (`$00`: none). See Tables |
| `&xx` | **Table bank**: the note plays with TABLE BANK table `xx` (`&01`–`&FF`), this note only; it wins over `$xx` and the instrument's own table. `&00`, or a slot with no rows: no effect. Type `&` with Shift+7. See Tables |
| `%xy` | **Reverb throw**: the track into the reverb (SEND A) at `x`/F, for `y` lines (0: to its next note). See *Reverb throws* |
| `!xy` | **Dub throw**: throws this track into the dub echo on SEND B - `x` how much (`1`–`F`), `y` for how many lines (`0` = until the track's next note). `!0y` rides the echo's feedback up (`!0F` nearly endless, `!00` back to its own setting). Type `!` with Shift+1. See Dub throws |
| `0xy` | Arpeggio (+x, +y semitones) |
| `1xx` / `2xx` | Slide pitch up / down |
| `3xx` | Slide to note |
| `4xy` | Vibrato (speed x, depth y) |
| `5xy` | Slide to note + volume slide |
| `6xy` | Vibrato + volume slide |
| `7xy` | Tremolo |
| `8xx` | Pan (00 left – 80 centre – FF right) |
| `9xx` | Sample offset (xx × 256) |
| `Axy` | Volume slide (x up / y down) |
| `Bxx` | Jump to sequence position |
| `Cxx` | Set volume (00–40 hex) |
| `Dxx` | Next block, start at line xx (decimal) |
| `E0x` | LED filter: `E00` on, `E01` off |
| `E1x` / `E2x` | Fine slide up / down |
| `E4x` / `E7x` | Vibrato / tremolo waveform |
| `E5x` | Set finetune |
| `E6x` | Loop: `E60` set start, `E6x` repeat x times |
| `E8x` | Coarse pan |
| `E3x` | **Fade out** over `x` ticks what is already sounding on the track; `E30`: over the whole step. It follows the tempo. See *Fading out* |
| `E9x` | Retrigger every x ticks |
| `EAx` / `EBx` | Fine volume up / down |
| `ECx` | Cut note at tick x |
| `EDx` | Delay note by x ticks |
| `EEx` | Delay the line by x lines |
| `EFx` | **Fade out** over a time, the same at any tempo: `x` = 1–F is 1, 2, 3, 4, 5, 8, 12, 20, 30, 50, 75, 100, 150, 250, 400 ms. `EF0` does nothing |
| `Fxx` | `01–1F` speed, `20–FF` BPM, `00` stop |

### Fading out (E3x and EFx)

A fade acts on **the sound already playing** on the track, never on the note you write on the same step:

* **No note on the step:** the sound fades to silence. `EF8` closes it in 20 ms; `E36` takes six ticks, in time with the song.
* **A note on the step:** the old sound fades *under* the new note, which starts on time and at full level. `EF3` or `EF5` on a retriggered break takes the edge off the join; `EFD` lets one bass note melt into the next.
* **Note timing (new and old songs):** a late note (`Mxx` or groove) followed by an early one on the next line now plays both, and an `EDx` note takes the volume of a `Cxx` on its line. A song saved by an earlier version that has such notes keeps sounding as it did: right-click **SONG** -> **NOTES: LEGACY TIMING** to correct it, and the same line to go back. The same switch covers a note that `Mxx` or GROOVE makes late: it now keeps its `Cxx` (earlier versions played it at full volume). One undo step. A song that uses the correction needs this version or later to open; every other song is saved as before.
* With `EDx` the fade waits for the delayed note. An OFF doesn't cut a fade short. `E9x` carries on inside one: a fading ratchet. A fade in both effect columns: the shorter one.
* Samples only. Synths and plug-ins have their own release.
* A song with a fade in it won't open in earlier versions: the first time you save one, the older file is kept beside it.
* A MOD's own `E3x` and `EFx` mean something else (glissando, invert loop). They are kept, shown as `~3x` and `~Fx`, play nothing, and go back into a MOD you save. Your fades are left out of a MOD, and the app says how many.

### Extra commands (G–Z)

Inspired by the Polyend Tracker's step FX. Type the letter in an effect column, then two hex digits. Put the cursor on any command to see what it does in the help strip under the pattern.

| Cmd | Effect |
|---|---|
| `Gxx` | Glide to the note over xx ticks |
| `Hxx` | High-pass filter, cutoff xx (`00` 20 Hz – `FF` 20 kHz) |
| `Ixx` | Transpose just this note: `80` = none, `8C` = +12, `74` = −12 (±48 semitones). Handy for pitching single slices |
| `Kxx` | Chance: the step plays xx/FF of the time |
| `Lxx` | Low-pass filter, cutoff xx |
| `Mxx` | Micro-move: `01–7F` late by xx/128 of a line, `81–FF` early by (xx−80)/128 (early works inside a block, not across into the next) |
| `Nxx` | Note length: release after xx ticks |
| `Oxx` | Overdrive amount |
| `Pxx` | Start at xx/256 of the sample |
| `Qxx` | Filter resonance |
| `Rxy` | Roll: retrigger every x ticks; y `1–7` quieter, `9–F` louder each time |
| `Sxx` | Play slice xx+1 of the instrument's slice points, or of its SXX PARTS (16 equal parts, or 32, 48, 64) if it has none (stops at the slice end; with PLAY THRU on, plays on to END) |
| `Txx` | Micro-tune: `80` = 0, each step = 1 cent |
| `U01` / `U00` | Play backwards / forwards. **On a CHOPPAGE track, `Uxy` holds FX pad x for y lines** (see CHOPPAGE) |
| `Wxx` | Band-pass filter, cutoff xx |
| `Xxy` | Randomise: x `0` note ±y semitones, `1` volume ±y×4, `2` pan ±y×16, `3` start up to y/16 |
| `Zxx` | Bit crush to xx bits (`01–0F`) |
| `Vxx` | AUTO A: sets the track's first automation knob (see Automation); an ON/OFF knob: `00` off, `01`–`FF` on |
| `Jxx` | AUTO B: sets the track's second automation knob |
| `Yxx` | Knob glide: the next knob change on this track slides there over xx ticks |

Every track has a **second effect column** so a note can carry two effects; **FX2** on the bottom row shows or hides it (it starts hidden so the pattern text stays big). SAVE MOD keeps only one 0–F command per note and tells you when something was dropped.

### FX tricks (the short list)

* **Chop a break:** one note, `9xx` to jump in (256 samples a step; `900` repeats the last). `9FF` only reaches about 1.5 s in: use `Pxx` (xx/256 of the whole sample) or slices (`Sxx`) beyond that.
* **Rolling break:** retrigger the whole break on lines 0, 6, 16, 26, 32, 42, 48, 54; a second copy panned opposite on 0, 10, 16, 22, 32, 38, 48, 58.
* **Phased break:** the same break on two tracks, one `T86` (+6 cents), panned apart.
* **Rolls:** `Rxy` (`R39` builds up, `R23` fades), `E9x` (even), RATCHET on a highlight. **Stutter:** `EC2` on every line. **Tape stop:** `2FF` down the last beat.
* **Swing:** alternate `F07` / `F05` (light) or `F08` / `F04` (hard) every line; or `EDx` / `Mxx` on the off-beats. **Flam:** a second snare with `M10`.
* **Hold, then drop:** `EEx` holds a line; `E60` … `E6x` loops lines.
* **Bass:** `Gxx` glides between notes; `Lxx` + `Qxx` on each line for a wobble; `4xy` (and `E42`) for a growl.
* **Chip chords:** `0xy` (`037` minor, `047` major, `0C0` octave flutter — on a break, the hardcore chipmunk stab).
* **Width:** two copies, `T7A` and `T86`, panned left and right.
* **Hand-made echo:** copies on a spare track 3 lines apart at `C20`, `C10`, `C08`, panned alternately. **Dub throw:** `!F1` on the last snare.
* **Gate:** `E72` then `7xy` (square tremolo). **Auto-pan:** `840` / `8C0` on alternate hats.
* **Mangle one hit:** `Z04` (bits), `Oxx` (drive), `Hxx` (thin). **Suck-in:** `U01` on a cymbal before the drop.
* **Humanise:** `X12` (volume) on every hat; `X34` for random start points; `K80` for ghost notes that come and go.
* **Variations without copying:** `?14` crash every 4 bars, `?44` fills every 4th time, `?01` / `?02` with FILL (F2), `Bxx` on a `?44` line to jump to a fill.

* **More:** a pitched-up snare roll (`Rxy` faster while `Ixx` rises), restarting the break from any hit with PLAY THRU, ghost snares with `C08`–`C14` and `Kxx`, a four-bar break in 64 Sxx parts, the high-pass build (`Hxx` up each bar, `H00` on the drop), a rising `1xx`, the gap before the drop (`ECx` + `EE2`), a beat repeat (`E60` … `E63`), the 808 slide on SUB, a written-in stepped wobble (`Lxx` every line), a hand-drawn pump (`C10` then `A40`), Haas width (`M04` on one of two hard-panned copies), the runaway dub echo (`!F0`, `!0F`, `!00`), buzz rolls (`E91`), gated pads (`N02`), switching a synth's on/off control from the pattern (`V01` / `V00`), `?03` / `?04` / `?12` / `?22` for intros and call and response, `D00` half-length bars, and a whole combo fill.

## The Paula sound (and the Akais)

| Control | What it does |
|---|---|
| A500 | The A500 (also the A600 and A2000): a 4.42 kHz output filter — warm and dull |
| A1200 | The A1200: a much brighter output, about −3 dB around 14 kHz and −4.4 dB at the top, as measured |
| A4000 | The A4000: about 4.6 kHz, falling a little faster towards 20 kHz, as measured |
| CLEAN | Paula's playback with no output filtering at all |
| S950 | Akai S950: 12-bit, stepped variable-rate playback, its 6-pole voice filter (see below) |
| S1000 | Akai S1000: 16-bit, interpolated playback, clean 44.1 kHz-style output (see below) |
| STEPPED | Paula's stepped (sample-and-hold) playback, exactly as the chip makes it (off = smooth interpolation) — see "How the Paula modes work" |
| 8-BIT | Samples are played at 8-bit resolution |
| 8CH GRIT | OctaMED's 8-channel sound on every track: the real Amiga has 4 channels, so 8-channel trackers mixed two tracks into each one (1+5, 2+6, 3+7, 4+8 — and 9+13, 10+14… on tracks 9–16) at half level and squashed the result back to 8 bits. 8CH GRIT does that squashing, then brings the level back up — the grit without the quieter mix. On to start with on the Amiga models; not on CLEAN or the Akais. Every track plays at full level whether it's on or off, and a safety limiter on the output stops eight loud tracks clipping (it holds its level for a moment rather than following each wave, so a loud sub comes through clean instead of buzzing) |
| LED | The "LED" low-pass filter (12 dB/oct Butterworth at 3.2 kHz), on at the start of the song (commands `E00`/`E01` switch it while playing) |
| SEP | (Right-click a machine button, or View → Stereo Separation...) How far tracks lean to the Amiga sides (tracks 1, 4, 5, 8 left; 2, 3, 6, 7 right): 0% (mono), 10, 20 (the default), 35, 50, 75 or 100% (the full Amiga split). Track pans, instrument pans and `8xx` ignore it |
| MONITOR (VOL) | Your listening level through speakers or headphones (0–100%, 100 = as it is), applied after everything, just before the audio device. It is not part of the mix: the mixer's MASTER channel and fader make the mix, the meters show the master before MONITOR, and renders, exports, stems and bounces are the same at any MONITOR setting. Kept as an app setting, not in the song. Drag or wheel it (Shift: fine), double-click to type, Alt-click for 100% |

For breaks, load the break, put `C-3` on line 0 and use `9xx` sample offsets to jump around it, or slice it (see Slicing).

**8CH GRIT and shut tracks.** Two tracks that share a Paula channel share its roughness. In songs from earlier builds that stays so even when one of them can't be heard, because its group is muted or its fader is right down: a faint gritty trace of it is left in its partner. In a new song it leaves nothing. Any song can have it either way: right-click **SONG** → **8CH GRIT**. A track that is heard anywhere, through a send too, sounds the same both ways.

**ANTI-CLICK** (each song's own; **CLEAN** only): right-click **SONG** → **ANTI-CLICK** → **ON, 1 MS** or **ON, 2 MS**. A sound that the next note, `E9x` or an `R` roll cuts fades out under it over that time instead of stopping dead, and `OFF`, STOP, a sample that ends abruptly, the sample browser and the change to another song end softly too. The new note itself isn't touched. Where a loud note lands on another, the two sound together for that moment, so the peak can be a little higher: least with 1 MS. The Amiga and Akai machines never change. Above 96 kHz it isn't available; the song keeps the setting. Three things still cut hard: `ECx`, on purpose; RET in a **TABLE**; and the end of a slice (`Sxx`) with nothing after it. It starts OFF. A song saved with it on needs this version or later.

**One instrument's own ANTI-CLICK:** on the instrument's PARAMS page, beside POLY / MONO (a DRUM LAB has it too). **SONG** follows the song, as every instrument does to begin with; **OFF**, **1 MS** or **2 MS** is its own choice, whatever the song says. It goes by the sound that is *cut*, not by the one that cuts it: with the song OFF and a bass on 2 MS, the bass fades out under the next note and the drums still stop dead. A song that uses it needs this version or later, and the choice is kept in a saved instrument.

### How the Paula modes work

Based on Henryk Richter's measurements in *Amiga Paula vs. System Theory*, with the band-limited step method of OpenMPT and Antti S. Lankila:

* **The staircase, without false notes.** Paula holds each sample until the next one, so its output is a staircase, and the staircase's copies of the sound (images) go far above hearing. Played straight at the computer's rate, those copies fold back down as out-of-tune tones. With STEPPED on, every change of level is added as a *band-limited step* instead: everything a real Paula puts out below 20 kHz — its own images included, which is a big part of the sound of low-pitched samples — is there at its true level, and nothing folds back. It sounds the same at 44.1, 48 or 96 kHz.
* **Volume below 64.** At volume 64 a real Paula changes level exactly when the next sample is due. At 63 and below it works on a fixed 55.4 kHz grid instead (its volume is made of short pulses in that grid), so each change waits for the next grid point. That adds a faint extra grit — small distortion products that come and go with the pitch — on everything that isn't at full volume. The A500, A1200 and A4000 modes do this; CLEAN doesn't.
* **The output filters** are the real models': the A500/A600/A2000's 4.42 kHz RC filter (100 nF, 360 Ω), the A1200's and A4000's measured responses, and the LED filter as a 3.2 kHz Butterworth. The A600 sounds like the A500, so it has no separate button.

### The Akai modes

These model the playback side of the two samplers behind so much 90s jungle. What's known about the hardware, and what the model does with it:

* **S950** — 12-bit samples and a variable sample rate up to 48 kHz ([Wikipedia](https://en.wikipedia.org/wiki/Akai_S900), [polynominal.com](https://www.polynominal.com/akai-s950/)). Like the S900 it plays samples back at a variable rate rather than interpolating (the S1000 review below contrasts the two). Its filter is a 6th-order Butterworth switched-capacitor low-pass with no resonance ([ALM's MUM M8, a recreation of it](https://www.juno.co.uk/products/alm-busy-circuits-alm-mum-m8-akais-s950/679163-01)). The model: sample data cut to 12 bits, stepped (sample-and-hold) playback at each voice's own rate, so pitched-down samples keep their grit and steps, and the 6-pole Butterworth low-pass at its open setting (16 kHz, an estimate; the real one is set per sample) plus output coupling. STEPPED, 8-BIT, 8CH GRIT and LED are Amiga features and switch off in this mode.
* **S1000** — 16-bit, 44.1 kHz, pitched with an interpolation algorithm that a 1988 review found "extremely clean" and brighter than variable-rate playback; its filter is an 18 dB/octave low-pass with no resonance ([Music Technology, Dec 1988](https://www.muzines.co.uk/articles/akai-s1000/2303)). The model: full 16-bit data, interpolated playback and a steep 8th-order reconstruction filter at 19.5 kHz. The per-sample filter isn't part of the mode (use the instrument's PARAMS filter).

Neither mode alters the samples; switch back to A500/A1200/A4000/CLEAN any time. For the full old-sampler sound, also lower the sample's rate (RESAMPLE, with RAW for no filtering).

## Rendering

**RENDER WAV** asks **SONG**, **STEMS**, **THE HIGHLIGHTED RANGE** or **THE SONG AS AN MP3**:

* **SONG** writes the song once through as a 24-bit stereo WAV, mixer and all.
* **STEMS** makes a folder next to the name you pick (`<name> STEMS`) with one 24-bit WAV per used track (after its EQ, inserts and fader), SEND A, SEND B and the master: `01 TRACK 1.wav` … `16 TRACK 16.wav`, `17 SEND A.wav`, `18 SEND B.wav`, `19 MASTER.wav` — and, for a song with groups, one per group something is routed into (after its effects and fader): `20 GROUP 1.wav` … `27 GROUP 8.wav` (a routed track's own file is before its group). Every file starts at the same moment and is the same length, so they line up when you drop them into Ableton. (The machine's output stage — A500 filter, LED and so on — is only on the master.) So that nothing is imported twice, a track or group whose sound is also in a group's file says so in its name — `02 TRACK 2 - IN GROUP 1.wav`, `21 GROUP 2 - IN GROUP 1.wav` — and a song with groups gets `00 STEMS GUIDE.txt` beside them: the files that add up to the mix, and those already inside a group (import either them or their group, not both). `19 MASTER.wav` is the whole song on its own.
* **THE HIGHLIGHTED RANGE (A WAV PER TRACK, LINED UP)...** renders just the highlighted lines of the highlighted tracks (nothing highlighted: the whole block on the screen) — one WAV per track in it that plays, SEND A, SEND B, each group those tracks go into, and the master, named as STEMS names them. Its page lists every file it will write and what each holds; a file whose sound is also inside a group's file is marked in amber (import one or the other, not both), and `00 LANES GUIDE.txt` says which files make the mix. Pick the **RATE** (the session's, 44100, 48000 or 96000 Hz) and **BIT DEPTH** (16-bit, 24-bit or 32-bit float), **CHOOSE WHERE...**, then **EXPORT**: it always makes a new folder beside the name (`<name> LANES`, then `<name> LANES 2` …), never writing over anything. Every file starts at the range's first line (plug-in delay taken off alike) and has the same length, tails included. It renders away from the playing sound with a progress bar; **CANCEL** stops it at once and writes nothing. The song, its pattern and its instruments don't change (it isn't an undo step). While it renders it checks the guide's claim sample by sample: the report and the guide say **EXACT** when the files under THE MIX add up to MASTER, or **MASTER IS THE MIX** - naming what acts on the sum (the master's EQ, inserts or fader, the output model, the safety limiter) - when they can't; then use MASTER for the finished mix. A track with notes in the range that comes out silent is named. A plug-in the range needs that can't be loaded stops it until you choose **EXPORT ANYWAY - INCOMPLETE**; the guide then opens with a warning.
* After the song ends, the render carries on until everything has been quiet (below −90 dB) for a second, up to 20 seconds, so reverb and delay tails aren't cut off.
* Plug-in delay is taken off the start, so the render starts on the beat.
* MIDI-out instruments play hardware, so they can't be in a WAV: the render finishes without them and the status line says which ones were left out. (Record the hardware back in, or sample it.)

**An export is what you hear.** Automation, modulation and glides move once in each of your sound card's buffers, so WAVs, stems, MP3s, the range and bounces are made in buffers of the same length (at another sample rate, as long in time). Change the sound card's buffer and moving sounds shift slightly, in the song and in its exports alike. If no sound card has run since the app started, they are made with buffers of 1024 samples, and RENDER WAV says so. What still differs from one playing to the next: effects with a free-running LFO start wherever they happen to be.

**If something is missing** - a plug-in that didn't load, one of CHOPPAGE's breaks that isn't found, can't be read, took too long to load, or that another file stands in for - nothing is written until you have seen the list: **SHOW ME** opens the instrument, **EXPORT ANYWAY - INCOMPLETE** goes on without it and says so. An archive and its mixdown are made, and say what isn't in them.

**EXPORT MP3** (in the menu, and under RENDER WAV; Mac): the whole song as an MP3 at **320** (the usual choice), 256, 192 or 128 kbps, or **VBR** at LAME's best setting (V0). It starts in the folder set for EXPORTS, runs while you work, and has a STOP. It is the master bus, as a WAV is: MONITOR isn't in it. It is made at 44.1 or 48 kHz, the most an MP3 holds. The song's name goes into the file, and the tempo when the speed is 6. At 192 and 128 LAME lowers the level by 0.3 and 0.4 dB against clipping. The encoder is LAME 4.1, a separate program inside the app: its licence, its source and how it is built are in `Contents/Resources/LAME`.

## Plug-in effects (VST3 / AU)

(On a PC: VST3 only.)

Every insert slot in the mixer (tracks, SEND A / B and the master) can hold one of your own effect plug-ins:

* Double-click an empty slot (or right-click a full one: REPLACE...) and pick **VST / AU**. The first time, it looks for the plug-ins on your computer in the background (only effects are listed here; instruments are chosen with LOAD → VST / AU); **RESCAN** looks again after you install more.
* **Finding one**: just type — the list narrows to plug-ins with every word in their name, maker or format (`VALHALLA`, `U-HE ZEB`, `AU`); Backspace takes a letter off, Esc clears it. **Favourites**: right-click a plug-in (or highlight it and press **FAVOURITE**) to star it — starred ones are marked `*` and listed first, and **FAVOURITES ONLY** shows just those. The same goes for the instrument list (PLUG-IN / MIDI OUT... → VST3 / AU), and the stars are remembered on this computer. Each plug-in is looked at in a separate, hidden copy of the app, so one that crashes or hangs while being looked at can't take Paula's Revenge down — it's just listed as skipped (RESCAN gives it another try).
* Double-click a plug-in to load it. **OPEN PLUG-IN WINDOW** shows its own controls. Minimising that window puts it away with the plug-in still running; its slot, or OPEN PLUG-IN WINDOW, brings it back where it was. BYPASS works as for the built-in effects; DEFAULTS starts the plug-in from its own default settings.
* The plug-in's settings are saved in the song (and in undo steps when you change the slot), and RENDER WAV includes it. Plug-ins get the song's tempo and whether it's playing, so synced delays follow the song.
* The mixer strip shows the plug-in's name. If a song uses a plug-in this computer doesn't have, the slot shows `!NAME` and MISSING, the audio passes through untouched, and the plug-in's settings stay in the song for when it's back.
* Changes made inside a plug-in's own window aren't separate undo steps. Plug-in latency is compensated (see Mixer).

## Modulation

**MODULATION** on the mixer's strips page opens the song's **32 modulators** — up to 256 targets in all. The list shows 16 at a time: **1-16** and **17-32** above it switch between them, and each says how many of its modulators are in use. Each modulator has a **SOURCE** that moves, and up to 8 **TARGETS** it moves — any control of a built-in effect, a plug-in effect's parameter, or a track's **VOLUME**, **SEND A** or **SEND B** — each by its own **AMOUNT** (−100% to +100%; negative turns it the other way).

When all 32 are in use the list says **ALL 32 IN USE: CLEAR ONE**. Nothing ever takes a modulator over: an effect's modulation section and anything else that adds one asks for a free one and says so when there is none, and the modulators and targets you have stay exactly as they are until you change them. A song that uses modulators 17–32 (or turns the MACRO of one with `Vxx` / `Jxx` or an envelope) is saved in the newer song format, which earlier versions refuse rather than open with modulation missing; a song using only 1–16 is saved as before.

The sources (click **SOURCE: …**):
* **LFO** — **SHAPE** (SINE, TRIANGLE, SAW UP, SAW DOWN, SQUARE, RANDOM S&H), **RATE** in Hz or, with **SYNC**, a note length from 1/32 to 4 BARS (locked to the song position, so it's the same every time the song plays), **RETRIG** (starts again on each note from **NOTES FROM**), **PHASE**.
* **FOLLOWER** — the level of a **TRACK** (**ATTACK**, **RELEASE**, **GAIN**). Point it at another track's VOLUME and it's sidechain ducking: a new FOLLOWER → VOLUME target is set to −100% for you.
* **STEPPER** — 16 steps you draw with the mouse, played at **RATE** (in time with the song), **STEPS** long, with **GLIDE** between them and **RETRIG**.
* **RANDOM** — a new value every **RATE** (synced or free), stepped or **SMOOTH**.
* **KEY** — how high the notes are, from **LOW NOTE** to **HIGH NOTE**; **VELOCITY** — how loud. Both follow **NOTES FROM** (a track, or ANY TRACK — the keys you play count too).
* **MACRO** — one **VALUE** knob for as many targets as you like, each with its own amount. **AUTO A (V)** / **AUTO B (J)** give it to a track's automation knob, so `Vxx` / `Jxx` in the pattern turn it.
* **ENV** — an ADSR envelope from the notes of **NOTES FROM**: **ATTACK** (a straight rise), **DECAY** and **RELEASE** (curves, each done in its time), **SUSTAIN** level while the note is held. **ONE-SHOT** goes through attack, decay and release whatever the note's length. A note that ends during the attack lets the attack finish (to the top) and then releases from there.
* **MSEG** — a shape you draw (up to 16 points, each line bent as you like) over **LENGTH** (a note length with **SYNC**, else 10 ms to 30 s), once from each note (**RETRIG**) or from PLAY, or round and round (**LOOP**). A **SUSTAIN** point holds it there while the note is held.
* The LFO also has **OFFSET** (moves the wave up or down), **DELAY** and **FADE** (from its trigger it waits, then grows to full depth), **UNIPOLAR** (0 to +100% instead of −100% to +100%), **ONE-SHOT** (one cycle from each note, then it holds) and a **DRAWN** wave of your own; the STEPPER up to **32 steps**, **SWING** and **ONE-SHOT**. Left alone, these change nothing: a song that doesn't use them plays and saves exactly as before.

**SMOOTH FX MOVES** (under the list) is the song's switch for how modulation and automation move the built-in **FILTER**, **AUTO-FILTER**, **MORPH FILTER**, **DELAY**, **DUB DELAY**, **BBD DELAY**, **MULTI-TAP**, **TAPE ECHO**, **DRIVE**, **PHAT CRUSHER**, **REVERB**, **VAST**, **SPACE**, **ROOMS**, **SPRING**, **CHORUS**, **FLANGER**, **PHASER**, **ENSEMBLE**, **DIMENSION**, **FREQ SHIFTER** and **COMP**: on, a control moved by a modulator, a MACRO, `Vxx` / `Jxx` or an envelope glides to each new value instead of stepping — the FILTER's CUTOFF in pitch, its RESO and MIX straight; DELAY's FEEDBACK, TONE and MIX; DRIVE's DRIVE, TONE and MIX (its BITS and RATE still step — the crush is the point); REVERB's SIZE, DAMP, WIDTH and MIX; CHORUS's DEPTH, DELAY, FEEDBACK and MIX; COMP's THRESH, RATIO, MAKEUP, MIX and KNEE; TAPE ECHO's and MULTI-TAP's TONE; the reverbs' DECAY, damping (DAMP, TONE, HIGH CUT) and LOW CUT; the other effects' moving controls (FEEDBACK, MIX, DEPTH, MANUAL, CENTRE, FREQ, DRIVE, FILTER and the like) follow fast modulation and rhythmic steps closely instead of lagging behind their usual slow smoothing. An echo's **TIME** and a reverb's **SIZE** and **PRE-DELAY** (the studio reverbs') keep their own slow glide, and TAPE ECHO's WOW, FLUTTER and WEAR (WEAR's dulling too), DUB DELAY's HOLD throws, SPACE's FREEZE, THRU-ZERO, SPRINGS, STAGES and the modes are exactly as before. Controls nobody moves sound exactly as before either way. A new song has it on. A song from an earlier version opens with it off if anything moves one of those effects (so it plays as it always did — switch it on to hear the difference), and on otherwise. A song that has it on and moves one of them is saved in the newer song format, which earlier versions refuse.

**BYPASS** (beside CLEAR, and on an effect's modulation section) stops a modulator moving anything while keeping its source, settings and targets; press it again to have it back. A bypassed modulator reads **(OFF)** in the list.

**An effect's own modulation section.** Under a built-in effect's knobs, the **LFO 1**, **LFO 2**, **ENV 1**, **ENV 2**, **FOLLOWER** and **STEP** tabs show the modulators that move that effect (ENV only on an instrument's or a track's inserts, where notes reach it — not on the send buses or the master). They are the same modulators as on the MODULATION page, not copies: change one in either place and both show it. An empty tab's **ADD ...** asks which of the effect's controls it should move and takes the first free modulator (LFO 2 and ENV 2 after LFO 1 and ENV 1); on a track's insert it follows that track's notes, on an instrument's any track's (the notes key changes it). A tab shows a graph of what the modulator does — drawn from the engine itself — its controls as the effect's own knobs, and an **AMOUNT** knob for the control it moves (bipolar: left of the middle turns it the other way). Right-click the AMOUNT knob, or open **TARGETS**, for the polarity, set amounts, removing that target, or moving another control. Keys: **SYNC**, the trigger (**FREE**, **RETRIG**, **ONE-SHOT** — click to step through), **UNIPOLAR**, **DRAWN**, the notes it follows, **MSEG** / **ADSR** to swap an ENV tab's kind, **LOOP**, **RESET**. The header has **BYPASS**, the modulator's number (**MOD 17**: open it on the MODULATION page, bypass it, or **REMOVE IT FROM THIS EFFECT**) and a key that folds the section away. Removing takes away only this effect's targets: a modulator that still moves something else is kept (and keeps its number); one with nothing left is free again. A tab's LED is lit when it holds a modulator. If other modulators move the effect too (a third LFO, a RANDOM), the section says how many are on the MODULATION page.

The graphs: on an **LFO** tab, one cycle of the wave as it plays (BIPOLAR about the middle line, UNIPOLAR from the floor); with **DRAWN**, drag its points, double-click to add one or take one away, drag between two points to bend the line, right-click a point for more. An **ENV** graph shows the envelope for a note held a while and then let go (the dashed line); drag its handles for ATTACK, DECAY with SUSTAIN, and RELEASE. An **MSEG** graph works like the DRAWN wave, with **SUSTAIN HERE** on a point's right-click menu; the first point stays at the start and the last at the end, and no point can pass its neighbours. Points snap to sixteenths across and eighths up — hold Shift to place them freely. A **STEP** graph's bars are drawn with the mouse, the step playing lit. Every change is an undo step (a drag is one).

Adding targets: **ADD TARGET...** lists a track's VOLUME and SENDS and every effect in the song, then its controls. Or open an effect page, press **MODULATE**, and move the control you want — the selected modulator gets it (for a plug-in, move it in the plug-in's window). Click a target's name to **TURN IT THE OTHER WAY**, **GO TO THE EFFECT** or **REMOVE THIS TARGET**; double-click AMOUNT for +50%. **CLEAR** empties a modulator.

**Right-click an effect's control** for its modulators: **A NEW LFO MOVES IT** (or **A NEW ENV** / **A NEW STEPPER** - it takes the next free modulator and opens its tab in the effect's section), **MOD n (…) MOVES IT TOO**, **MOD n (…) STOPS MOVING IT**, and **EDIT MOD n (…)** - **ITS LFO 1 TAB HERE** selects the tab in the effect's section; a modulator that isn't on a tab (a RANDOM, a third LFO, one made on the MODULATION page) says **ITS MORE TAB HERE**: the section's **MORE n** tab lists the modulators moving this effect that no tab shows - pick one and it is shown and edited in the section, as a tab's; its last line opens the MODULATION page. Hover the control and its tooltip names each modulator moving it, where to edit it and by how much (**MOVED BY MOD 1 (LFO, ITS LFO 1 TAB) +50%**). The MODULATION page keeps all 32 in one list.

A modulated control shows an orange band on its slider for the range it moves in and a line where it is right now. The sliders keep the value you set; modulation moves the sound around it. The list on the left shows each modulator's source and how many targets it has, with a live meter, and **NOW** shows the selected one. Everything is saved in the song (songs with modulation need v0.36 or later) and is undoable; VOLUME and SENDS glide smoothly, and switches (SYNC, PING and the like) flip when they're pushed past the middle.

### Modulation banks: every instrument's and every mixer channel's own

Every **instrument** and every **mixer channel** - tracks, groups, SEND A / B and the master - has a bank of its own: **LFO 1-8**, **DRAW 1-4** (LFOs you draw) and **ENV 1-8**. An instrument's bank is shared by its EDIT, PARAMS and FX pages; a channel's by its strip and its inserts. Banks never mix: a source moves controls of its own instrument or channel only. The song's 32 modulators above work as before.

* **The dock** sits along the bottom of those pages. On the mixer, press **MODULATION**: the dock opens under the strips and follows the strip you touch; **CLOSE** gives the faders their full travel back.
* **Mapping:** drag a source's tab onto a control, or right-click the control → **MAP MODULATION...**. A source moves up to 8 controls, each by its own amount, positive or negative. Several sources can move one control.
* **The ring:** a thick ring round a knob, in its source's colour, shows how far the knob moves, with a marker where it is now and the source and amount under it ("LFO 1 +42%"). Drag the ring for the amount; drag the knob for its value. On the mixer the same is drawn beside the fader and along the SEND and PAN bars.
* **RATE MODE:** **SYNC** takes the rate from the song's tempo (1/32 T to 8 BARS), **HZ** is a rate of its own.
* **TRIGGER:** **FREE** runs on and is never restarted - also in SYNC; **SONG** follows the song's position; **TRACK** and **INSTRUMENT** start again on that track's or instrument's notes (**FROM** picks which); **MANUAL** starts from its **TRIGGER NOW** key.
* **DRAW:** drag the points, double-click to add one, right-click one to delete it, or **EDIT MODE: FREE DRAW** to draw the line. **CYCLE GRID** divides the cycle into **8**, **16** or **32** (whatever its RATE); **SNAP** puts the points you add or move on those lines, **Y SNAP** on eight levels - changing either never moves a point or the sound. Every slope has its own bend: drag its **diamond** up or down (double-click or right-click it: straight), or pick it and use **SELECTED SLOPE** at the right - the line, **BEND DOWN**, **LINEAR**, **BEND UP**. **SHAPE** has five shapes to start from, and **SMOOTHED LINE** (songs that had CURVE: SMOOTH keep it); **RESET SHAPE** starts again.
* **ENV:** DELAY, ATTACK, HOLD, DECAY, SUSTAIN, RELEASE, a **CURVE** for the attack, decay and release, and **ONE-SHOT**.
* Stopped, the rings show what the modulators really do too: a FREE LFO goes on moving, an ENV moves when you play a key.
* **PREVIEW** (stopped): the sources run for the pictures only, their envelopes struck in time; nothing sounds different. While you play a key the rings show the real thing.
* **AUTO** on a control says an automation lane plays it.

**The modulation matrix.** **MODULATION** beside MIXER in the transport row lists every route in the song, grouped by instrument and channel, with the song's older modulators under **SONG MODULATORS (LEGACY)**. Change a route's source, destination, amount, polarity or trigger, switch it off, or **REMOVE** just that route; **OPEN** goes to the page the control is on. **SONG MODULATORS** opens the older modulators' own page.

**The navigation bar** under the transport row: **HOME**; the picked instrument's **PARAMS**, **EDIT** (a sample's editor, a synth's page or a plug-in's) and **INSTR FX**, with the instrument itself beside them (click it to pick another); then **MIXER**, **GROUPS**, **MODULATION** and **MIXER FX...**, a list with the track's, the group's, SEND A's, SEND B's and the master's effects. A greyed key's tip says why it can't open. In GROUPS, MIXER goes back to the tracks.

**PARAMS' own knobs.** An instrument's bank also moves its filter (**CUT**, **RES**, **AMT**, **KEY**, and with another filter model **DRV**, **MIX** and the character knob), the four knobs of its **FILTER ENVELOPE** and its **VOL ENVELOPE**, and **WIDTH**, on a sample, a built-in synth or a plug-in. The amount is a part of the knob's whole travel, so +50% on CUT opens it halfway up the dial from where it is set. An envelope's **REL** is read when the note is let go. DRV and MIX need a filter model other than PAULA SVF, and the character knob one of the character models. **MONO**, **PITCH** and **FINE** aren't modulated.

**Plug-ins: five dials.** On a VST3 / AU's page, press **LEARN** under a dial and move a control in the plug-in's window: the dial is now that parameter, kept in the song. Drop a tab on it to modulate it. **ALL PARAMETERS** opens the whole list, with a search; right-click a parameter to map or automate it. A mapping remembers the parameter itself; one the plug-in no longer has is kept and marked missing. LEARN takes the control you grab, even while the song plays and other parameters are being modulated or automated. While it waits its key reads **MOVE IT...**; press it again or **Esc** to cancel. If a plug-in moves several parameters at once, nothing is taken and the status line says so: right-click a dial → **PICK IT FROM THE LIST...**, or right-click a parameter in ALL PARAMETERS → **PUT IT ON DIAL 1** … **5**.

A song using what is new in the banks is saved in a newer song format, which earlier versions refuse rather than play with its modulation missing. A song that doesn't is saved as before.

**Not in the banks:** choices and switches, and the sample engine's FILTER and envelope knobs on PARAMS (its VOL, OUT and PAN are).

## Automation (V, J and Y)

Each track has two automation knobs, **AUTO A** and **AUTO B**. Point one at any control of an insert effect and the pattern can move it:

* Open an insert's effect page in the mixer. Pick the track in the **TRACK** box, press **LEARN AUTO A (V)** (or B), then move the control you want — on a built-in effect drag its slider, on a plug-in move the knob in its own window. The first control that moves is learned, and the status line says what it is. Press LEARN again to cancel.
* The knob can control an effect on any track, a send bus or the master, not just its own track.
* In the pattern, `V00`–`VFF` sets AUTO A (`00` = the control's lowest, `FF` = its highest) and `Jxx` sets AUTO B. The value holds until the next one.
* Put `Yxx` on a line before (or on the same line as) a `V` or `J` and the change glides over xx ticks instead of jumping.
* The channel page shows what each knob controls under **AUTOMATION KNOBS**, with CLEAR buttons (right-click the track's name on its strip - **CLEAR AUTO A (V): …** / **CLEAR AUTO B (J): …**), and the strip's EQ button reads `EQ  AB` when a knob is set. Right-click the effect column, or put the cursor on a `V` or `J`, and the list and the help strip name the learned control.
* **Switching an effect on and off**: press LEARN AUTO A (or B), then click the effect's **BYPASS** button instead of moving a control. The knob is learned as `ON/OFF`: `V00` switches the effect off and `V01`–`VFF` switch it on, whatever its BYPASS button says. This works for built-in effects and plug-ins on any track, send bus or the master.
* **Recording by hand (REC AUTO)**: switch on **REC AUTO** on the bottom row, turn EDIT on and play the song or block. Moving a learned control then writes its command on the line that's playing: AUTO A writes `Vxx`, AUTO B `Jxx`, and a plug-in or MIDI-out instrument's own knobs write `Lxx` / `Qxx` / `Hxx` / `Wxx` on the track that's playing that instrument. A learned control can be a built-in effect's slider, a knob in a plug-in's own window, or a MIDI-out instrument's SEND bars. It goes in the first effect column if that's empty (or already holds the same letter), otherwise in the second (FX2 shows it). If both hold other commands, that line is skipped (never overwritten) and the status line says so. Each line gets at most one value per knob, and a value the same as the last one written isn't written again. Values the pattern itself plays back aren't recorded again. Everything recorded in one pass (until you stop) is one undo step. Nothing is written when EDIT is off. (ON/OFF knobs aren't recorded: type `V00` / `V01`.)
* Knobs are saved in the song and are undo steps. Built-in effects go back to their slider settings when automation stops. On/off switching starts again from the BYPASS and ON buttons each time the song or block starts or stops, and clicking BYPASS (or ON) takes back control from the pattern.

## Automation envelopes (drawn)

**AUTOMATION** on the bottom row opens the envelope panel under the pattern, in place of the spectrum (drag its top edge to make it taller or shorter). It shows the current block, and follows the block and track you're on.

* **Left:** the current track's controls — VOLUME, SEND A, SEND B, every control of its three inserts, the send buses' and the master's inserts (`BUS A`, `BUS B`, `MASTER`), the current instrument's own inserts, **every control of a built-in synth** (SUB, REESE, RAVE, MORPH, ACID, TG 101, HELIX, CRAFTY, PAD, GRANULAR, ROM, 808, 909 — as `I04 CUTOFF`, PAD's layers as `I04 A LEVEL`), all of a plug-in instrument's parameters, and any MACRO modulators. `*` marks the ones with an envelope in this block. Type to search (Backspace, Esc clears); **AUTOMATED ONLY** shows just the ones with envelopes.
* **Move a control and it's picked:** turn any built-in synth's control, a mixer effect's slider, a track's FADER or SEND A / B, and the list on the left picks it (keeping your search when it's in the list), so its envelope is there to draw next time you look.
* **Right-click a control → AUTOMATE (DRAW ITS ENVELOPE)**: on any built-in synth's control, a mixer effect's slider, a track's FADER or SEND A / B. The AUTOMATION panel opens under the pattern with that control picked (moving to its track or instrument), ready to draw. An envelope on a synth's control moves it as the block plays; when it stops, the control goes back to its own setting.
* **Right:** the selected control's envelope across the block, a line per row, beats and bars marked. While the block plays, a line moves across it.
* **Double-click** to add a point (snapped), **double-click a point** to remove it, **drag** a point to move it (it can't pass its neighbours; hold Shift to leave the snap). A readout shows the line and the real value (Hz, ms, dB…). **Delete** removes the selected point.
* **POINTS** holds each value until the next point (steps), **LINES** goes straight between them, **CURVES** bends them: drag a line up or down to bend it.
* **DRAW**: drag across the graph to paint a point on every line (beat, or quarter-line with snap off). **LINE**: drag a straight ramp — the points under it are replaced by its two ends.
* **SNAP: LINES / BEATS / OFF**, **COPY** / **PASTE** (between controls and blocks) and **CLEAR** (the envelope).

**Timing.** A song's envelopes are read at the tick you hear. A song saved before this version that has envelopes keeps the timing it was made with — they played **a tick early** (and held at a line's end through its last tick) — so it sounds exactly as it did; right-click **SONG** shows which timing the song uses (**AUTOMATION LANES: LEGACY TIMING** or **CORRECTED TIMING**) and offers to change it, asking first; it is one undo step, and DIAGNOSTIC: TIMING AND LATENCY shows it too. Saved with corrected timing and envelopes, a song needs this version or later to open. Bounces and RENDER WAV play the envelopes exactly as the song does.

Envelopes belong to their block: a block played twice plays its envelopes twice, and DOUBLE / HALVE take them along. Before the first point the control sits at the first point's value, after the last at the last's. When the block stops (or the next block has no envelope for that control) the control goes back to its own setting. They're undoable, saved in the song (v0.37 or later), and used by RENDER. An envelope and `V` / `J` on the same control: the latest wins.

## Tables

A **TABLE** is the M8's trick: 16 rows that step along **with every note** an instrument plays, so one note can arpeggiate, ratchet, flam, pan or open its filter in steps — without writing any of it in the pattern. Every instrument has one (samples and synths alike).

**Right-click an instrument → TABLE...**, `Cmd+9`, the **TABLE** key on POLAR's bottom row, or Cmd+K → PAGE: TABLE opens its page; again (or **CLOSE**, or Esc) goes back. The page has two views, picked at its top — **INSTRUMENT TABLE** (the selected instrument's table, below) and **TABLE BANK** (the song's shared tables, further down) — and a **?** button at its top right that opens the full TABLE help (offline, scrollable; Esc closes it).

* **The rows** (`00`–`0F`): each has
  * **NOTE** — semitones from the note played (`+07` a fifth up, `-12` an octave down). Empty (`---`): the pitch stays as the last row left it.
  * **VOL** — the note's level, `00`–`40` (hex, `40` = as played). Empty: it stays.
  * **FX1**, **FX2** — a command each (right-click for the list). In a table: `E90` plays the note **again** (a ratchet, a flam), `9xx` / `Pxx` again from a point in the sample, `Sxx` a slice from here on, `Cxx` volume, `EC0` cut, `8xx` pan, `1xx` / `2xx` a step of pitch, `Txx`, `Lxx` / `Hxx` / `Wxx` / `Qxx` the filter, `Oxx`, `Zxx`, `Rxy`, `Nxx`, `U01`, `X1y` / `X2y`, and on a track `Vxx` / `Jxx` (its AUTO knobs). Jumps, tempo and the like mean nothing in a table.
  * **`>xy` (HOP)** — back to row `y`: `x` = `0` for ever (a loop), or `x` more times and then on (`>34` plays rows 4 onwards four times in all).
* **SPEED** (`-` / `+`): ticks a row — **1** steps every tick (fast arps), **6** a line at speed 6; **0** is **A LINE** (a row a line, whatever the song's speed). Without a HOP a table plays its 16 rows once and holds where it ended.
* **ON**: every note of the instrument plays with its table. Off, it's kept but not played — except by `$xx`.
* **`$xx`** in the pattern: this note plays with **instrument xx's** table (on or not); `$00`: no table for this note. Keep a few tables on spare instruments and pick one per note.
* **Typing**: arrows move (Tab across); NOTE takes digits (`7`, `1` `2`; `-` first for down), **Shift+↑/↓** nudges, **Alt+↑/↓** an octave; VOL takes two hex digits; FX a command letter (or `>`) then two hex digits. **Delete** clears a cell, right-click a NOTE or VOL to clear it, the wheel changes them. Every change is an undo step; tables are saved in the song and in saved instruments.
* **HOLD TO PLAY** (or Space) plays the instrument's note through its table (at the octave you're on), with the song stopped or playing; the row playing lights up, from the song too.
* **PRESETS...** opens the preset browser: 512 factory tables in 18 categories (ARPEGGIO, CHORD SHIMMER, PITCH, VIBRATO, TREMOLO + GATE, VOLUME, RETRIGGER, AMEN EDITS, APACHE EDITS, BREAK TRICKS, GHOST NOTES, RANDOM, DUB, REESE + MACRO, GARAGE, TRACKER CLASSIC, FILTER, DRUM DESIGN - the 14 earlier versions had among them, unchanged) and yours under **MINE**. Type to search, pick a category, read what it does and what it suits; **LOAD** copies it into the table (rows and SPEED, switched on; one undo step), **SAVE AS MINE...** keeps this table on this computer, **DELETE MINE** removes one of yours. The AMEN and APACHE edits play slices: slice the break into 16 or 8 first. A table that uses the NEW TABLE COMMANDS says so, and plays them once that switch is on. **COPY** / **PASTE** a whole table between instruments; **CLEAR** empties it.
* On a **synth**, NOTE bends the pitch within its BEND range (smooth, like the M8); further than that it plays the note again, moved. VOL sets how hard the notes the table plays are struck.
* After the note's OFF (or N, a live key let go, HOLD TO PLAY let go) a table runs on until its rows end (or for ever with `>0y`), so it keeps shaping the release, but no row starts the note again: E9 / 9 / P / S / R after the OFF do nothing (Test Build 4; earlier builds played the sound again). A held synth note's release still comes from its own envelope.
* **TO BANK** copies the instrument's table into the TABLE BANK (the first empty slot, named after the instrument).

### The TABLE BANK

Up to **255 tables the whole song shares**, numbered `01`–`FF`, each with a **name** and a **category**, saved in the song. Any note of any instrument can play one with **`&xx`** in the pattern — for that note only. A bank table has no ON of its own, and `&` never changes an instrument's TABLE ON.

* **The list** (left): number, name, category. **SEARCH** finds a name, category or number; **SHOW** picks one category; **EMPTY SLOTS** lists all 255 (to fill one by its number). ↑ / ↓ pick a table; **Tab**, → or **EDIT** go to its table editor (the same 16-row editor as an instrument's, every change undoable); Esc comes back to the list. The Delete key never deletes a table in the list.
* **ADD** makes a table in the first empty slot; **CLONE** copies the one picked into the first empty slot; **RENAME**; **CATEGORY** (one the bank uses, a new one, or none); **DELETE** empties the slot after a question that says how many notes use it (they then play without it; undo brings it back). A slot's number never moves, so `&xx` keeps meaning the same table.
* **PRESETS...** opens the same browser for the slot: an empty slot takes the table with its name and category; a slot that holds rows is replaced only after **REPLACE** (undo puts it back); **COPY** / **PASTE** work across both views; **TO INSTRUMENT** copies the bank table into the instrument shown at the top (its ON stays as it was).
* **HOLD TO PLAY** (or Space) plays the instrument shown at the top through the bank table picked.
* **IMPORT...** / **EXPORT...**: one table (`.ttable`) or the whole bank (`.ttbank`, every table with its number) as plain-text JSON. Importing a bank either **adds** to the song's (each table in its own number when that slot is free, else the first free one) or **replaces** it. One undo step.
* **`&xx`** in the pattern: type `&` (Shift+7) in an FX column, or right-click an FX cell → **& TABLE BANK**, whose examples are the bank's tables by name. `&` and `$` on one note: `&` wins. `&00`, or a slot with no rows: the note plays as if there were no `&`. SPEED, HOP, OFF and a note taken over by another work as for an instrument's table.
* A song with bank tables, `&` commands or a bypassed AUTOMATION lane is saved in song format **v40**; Test Build 3 and earlier refuse it ("saved by a newer version"). Every other song is saved exactly as before. A .MOD export leaves `&xx` out.

## Phrases

A phrase is a little pattern stored with an instrument: when the instrument's note plays, the phrase plays instead of the sample — like Renoise's phrases. An instrument can have up to **16**.

**PHRASES** (in the bottom row, beside TABLE) shows the picked instrument's phrases; press it again to go back. **SOUND** turns the page over to its PARAMS. The key's tip says how many it has.

* **The list** (left): each phrase's number, the keys that play it, its length, and LOOP if it loops. Click one to pick it. **ADD** makes a new, empty 16-line phrase, **CLONE** a copy of the one picked, **DEL** deletes it (the ones after it move up). Right-click a phrase for **EDIT IT IN THE PATTERN**, **MOVE UP / DOWN**, **ALL KEYS**, the **TRACK** of its block, **ANOTHER BLOCK...** (a track of any block can be a phrase) and **DELETE**.
* **The phrase** (right): written in the pattern editor itself, showing just the phrase's track — everything the pattern does works here: note keys, `1` for OFF, hex digits, the command list (right-click an effect cell), **STEP**, **Shift-click or drag to highlight**, `Delete` on a highlight, copy / cut / paste (`Cmd+C` / `X` / `V`), transpose, insert / delete line, undo. EDIT is always on here; the octave and STEP are the pattern's. Write it from **C-3**: the note played moves it up or down. A note with no instrument plays this instrument's sample; one with another instrument plays that one. Notes, `Cxx` volume and the commands a note takes when it starts (`9xx`, `Ixx`, `Pxx`, `Sxx`…) all work.
* **LOW KEY / HIGH KEY**: the notes that play this phrase. A note plays the **first** phrase in the list that holds it; a note no phrase holds plays the sample. So C-0 to B-3 can play a bass riff and C-4 up an arpeggio.
* **LINES**: its length. **LPB**: its speed in lines a beat — **4** is the song's own, **2** half as fast, **8** twice as fast (1 to 32).
* **LOOP** with **START** and **END**: it plays to END, then goes round from START until the next note or OFF. Off, it plays once.
* **TRANSPOSE**: on, its notes move with the note played (C-3 = as written); off, they play as written whatever note starts it.
* **PLAY** hears the phrase (from C-3), with the song stopped or playing; the line playing lights up — in the song too.

**`@xx`** in an effect column picks the phrase a note plays: `@01` the first, `@02` the second… up to `@10` (16); **`@00`** plays the sample, no phrase. Without `@`, the keys decide.

A phrase stops at its end (unless it loops), on the track's next note, or on OFF. Phrases are saved in the song (v0.38 or later; more than one, keys, LPB, the loop's START / END and TRANSPOSE need v0.52 or later).

## Instrument macros

An instrument's **EQ AND EFFECTS** page has **MACROS**: four knobs, **MACRO 1–4**. **TARGETS...** next to one adds controls from the instrument's own inserts (up to 4 a knob: pick the insert, then the control); clicking a target there lets you **TURN IT THE OTHER WAY** or **REMOVE IT**. Turning the knob moves all its targets together, each from where its own slider is set (an orange ring shows on the effect's page). Envelopes can move them too (they're in the AUTOMATION list as `I01 MACRO 1`…), and so can `V` / `J`. Saved in the song (v0.38 or later).

## Resampling in one step

**Shift+Cmd+B** (or **RESAMPLE** at the bottom of the bounce menu, Cmd+B) records the highlighted lines and tracks — or, with nothing highlighted, the whole block — with all their effects, into the first empty instrument, and gets it ready to play: cut to exactly that many lines, sliced a beat a slice (a line a slice when it's under 8 lines), notes play the slices (C-3 the first, C#3 the next…), and BEAT SYNC'd so it stays in time at any tempo.

## Following a MIDI clock

**View → Follow MIDI Clock** makes another app or a drum machine lead: the tempo follows the clock on the MIDI input (24 a beat; a steady average, so a jittery clock still gives a steady tempo), **Start** plays the song from the top, **Continue** carries on from the last Song Position Pointer, **Stop** stops. Turn on the MIDI input device in Audio/MIDI Settings. The status line shows the tempo it's following. (Ableton Link isn't built in: its free licence is the GPL.)

## Built-in synths: SUB, REESE, RAVE, ROM, MORPH, ACID, TG 101, HELIX, CRAFTY, PAD, GRANULAR, 808, 909, DRUM LAB and CHOPPAGE

**Presets:** every built-in synth's page has **PRESETS...** (next to CLOSE): the synth's own (RAVE's nine sounds and five layered ones; SUB's, REESE's, MORPH's, ACID's, PAD's and GRANULAR's ten; HELIX's 54; CRAFTY's 64; TG 101's fourteen; for ROM, **DEFAULTS**) and yours. **SAVE THESE SETTINGS AS MY PRESET...** keeps the synth's settings under a name on this computer, so they're there for that synth in any song (**MY ...** in the list); **DELETE ONE OF MY PRESETS...** removes one. Picking a preset is one undo step. (To keep a whole instrument - the synth with its EQ, effects and knobs - use SAVE INSTRUMENT... - see Saving instruments.)

**The pages:** every built-in synth's page has the same look: its tabs and presets at the top, a live display that changes as you turn its controls (a scope, the detuned saws, the four tones or layers, HELIX's wavetable, MORPH's filter curve...), dials with their value under them (drag up or right to turn one up), and keys for a choice of a few. The modulation dock below can be folded away for more room; so can the panels (PANELS). Right-click a control to make it a knob, automate it or map modulation to it. CHOPPAGE fills the page with its own panel.

### How a new note starts: ENV START and OSC PHASE

Two choices on the pages of SUB, REESE, ACID, TG 101, RAVE, MORPH, PAD, ROM and GRANULAR (ROM and GRANULAR have no OSC PHASE: they play samples). Both start at **AS NOW**: the synth as it always was. Only what a synth can't do already is offered.

* **ENV START**
  * **FROM ZERO** (SUB, REESE, ACID, TG 101, GRANULAR): each new note's envelope starts at nothing, also when the last note still sounds, whatever **MODE** says. What was sounding goes in 4 ms; the new attack is as fast as **ATTACK** sets it. Good for rolls and repeated bass notes. ACID's slides stay slides. RAVE, MORPH, PAD and ROM start every note from nothing as it is.
  * **LEGATO** (SUB, REESE, TG 101, RAVE, MORPH, PAD, ROM, GRANULAR): a note that overlaps the last one, or follows it at once as notes on a track do, carries on with its envelope. After a rest it starts afresh. ACID has its slides for this.
* **OSC PHASE**
  * **RESTART**: every new attack starts the waves at the same place, so every bass hit is alike. Notes that carry on (legato, slides) aren't restarted. So on SUB and REESE, where **MODE: LEGATO** joins notes that follow each other, use it with **ENV START: FROM ZERO** (or **MODE: OFF**) for bass hits that are all alike.
  * **RUN ON** (SUB in POLY, RAVE, MORPH, PAD): the waves go on from where the last note's were. ACID, REESE and TG 101 do that as it is.
* **PAD** has one more, **STEAL**. It plays 12 notes at once; one more takes the oldest's voice. **AS NOW** cuts that note off, as always, and a fast roll can click. **FADE** lets it go in 4 ms. The new note isn't touched either way.
* They are switches. An **AUTOMATION** lane, a track's **V** or **J** and the instrument's own knobs (**L Q H W**) step them from one choice to the next, and a note reads them as it starts. Their lanes begin as **POINTS**. LFOs, envelopes and MACROs never move them, as they move no synth's choices.
* They are saved with the instrument and in presets of yours. A song that uses or automates any of them doesn't open in PW.20 or earlier: saving says so.

### LAYER: one instrument playing another track's notes

Right-click an instrument → **LAYER: PLAY ANOTHER TRACK'S NOTES...** → **FOLLOW TRACK n'S NOTES...** → **PLAY ON TRACK m** (an empty one, or **ON A NEW TRACK**). From then on the instrument plays every note of track *n* — and its `OFF`s, its volume (`Cxx`) and its timing (`Mxx` micro-moves, `EDx` note delays) — on track *m*, through track *m*'s mixer strip, without a note of its own in the pattern. The classic use: a **SUB** under a bassline — put the bass on track 3, layer SUB on track 4, set SUB's **TRNS** to −12 for an octave down, and EQ / duck track 4 on its own. A note written on track *m* plays instead of the layered one there; a step of track *n*'s that doesn't play this time (`Kxx`, `?xy`) isn't layered either. Right-click the instrument again to change it or turn it **LAYER OFF**. It's saved in the song, one undo step.

### SUB

**SUB** is a sub bass synth built into Paula's Revenge. Pick an instrument, press **LOAD** → **BUILT-IN SYNTH** and pick SUB. The instrument becomes SUB and its page opens; **EDIT** opens the page again later. Its controls are on three tabs - **SOUND**, **SHAPE** and **LFO + AMP** - and **PRESETS...** has ten: CLEAN SUB, 808 DROP, 808 KNOCK, WARM TUBE, SQUARE SUB, GROWL SUB, VIBRATO SUB, FOLDED SUB, BEAT SUB and SMALL SPEAKERS. (A SUB from an older song sounds as it did.)

It never clicks when notes overlap or follow each other: its oscillator is never restarted (a new note only moves its pitch), its envelope carries on from where it is instead of starting from silence, and anything that has to start afresh starts where the wave crosses zero or fades in.

* **MODE**: **LEGATO** — one note at a time; a note played while another is still held slides to it without a new attack (glide only then). **ALWAYS** — one note at a time, always gliding. **OFF** — one note at a time, every note gets a new attack (still without a click). **POLY** — up to 8 notes at once.
* **GLIDE**: how long a slide takes.
* **OSCILLATOR** (SOUND): **SHAPE** goes from a pure sine to a rounder, brighter wave; **OCTAVE** and **FINE** tune it.
* **OSC 2 + HARMONICS** (SOUND): **OSC 2** adds a second sine (its level, and **INTERVAL**: an octave up, a fifth up, both, or an octave down). **HARM 2** and **HARM 3** add the 2nd and 3rd harmonics - the sub heard on laptop speakers and phones, still click-free.
* **808 DROP + CLICK** (SHAPE): each note starts higher (**DROP**, in semitones) and drops to its pitch over **DROP TIME**, like an 808 kick-bass; **DROP ON** - **ATTACKS** (new attacks only) or **EVERY NOTE** (legato ones too, for 808 slides). **CLICK** puts a short knock at **CLICK HZ** on each attack; **NOISE** adds a short burst of noise at the start of a note (**NOISE DEC**).
* **FILTER** (SHAPE): **TONE**, the low-pass, with **RES**, its own envelope (**ENV AMT** ±, **ENV DECAY**: a pluck or a "bwow" on each note) and **KEY TRACK**. With all those at 0 it's the plain, gentle TONE of before.
* **DRIVE** (SHAPE): saturation and its **TYPE**: **TAPE** (soft), **TUBE** (warmer, uneven), **FOLD** (folded back on itself - growly), **CLIP** (flat-topped) or **BITS** (fewer steps, lower rate). It runs at four times the song's rate: no aliasing whistle on high notes (BITS keeps its grit). **HIGH-PASS**: the rumble below it taken off (OFF to 80 Hz) - tidy subs for big systems.
* **LFO** (LFO + AMP): **RATE**, **DEPTH**, **TARGET** (**PITCH** - vibrato, **LEVEL** - tremolo / a sidechain-style pump, **FILTER** - a wobble), **SYNC** to the song's tempo (FREE, 1 BAR to 1/16), **SHAPE** (SINE, TRI, SQUARE, SAW).
* **ENVELOPE** (LFO + AMP): **ATTACK**, **DECAY**, **SUSTAIN**, **RELEASE**. **VELOCITY** — how much the velocity (`Cxx`) changes the level.
* **BEAT** (in the OSCILLATOR box) makes one note sound like two held together, so the sub swells and dips (the beating of two notes) without playing two keys. Choose:
  * **BEAT ST** — the whole sound again, **BEAT ST** semitones up (−12 to +12; +1 to start), at the same level: exactly what holding that second key too sounds like (in POLY), wobble and all. Like two keys, the wobble follows the note — faster up the keyboard (a semitone over a low A beats about 3 times a second; an octave higher, 6) — and it glides with LEGATO.
  * **BEAT HZ** — a copy of the oscillator **BEAT RATE** Hz higher (0.1 to 10 Hz): the same wobble speed on every note, for a steady pulse.
  * **OFF** — no BEAT.
  **BEAT AMT** is how strong the second one is (100% = as loud as the first: with BEAT HZ the dips go right down to nothing). **BEAT WAIT** is a delay before the beat comes in (0 to 4 seconds): each note starts as a plain, steady sub, then the wobble swells in after that long — and again from each new attack (0 = straight away, as before). Only the controls for the BEAT chosen are shown. Switching it, even mid-note, never clicks, and it works in every MODE. Right-click the BEAT buttons to put them on a knob and switch BEAT from the pattern. (Songs from before v0.72 keep their BEAT as BEAT HZ.)
* **LEVEL**: the synth's output level.

Click a control and drag, or use the buttons. **Right-click** a control to make it one of the instrument's knobs (`L`, `Q`, `H`, `W`) or the track's AUTO A / B, so the pattern can move it. Hold **▶ HOLD TO PLAY**, or play the computer or MIDI keyboard, to hear it. **OUTPUT & KNOBS...** opens the same page a plug-in instrument has (OUTPUT, BEND, ON, the filter and envelopes, EQ / FX, chords) — everything in Plug-in instruments below works for SUB too. Its settings are saved in the song and every change is an undo step.

### REESE

**REESE** is the reese and hoover bass: detuned saws drifting against each other so the phasing never sits still, or the hoover's hollow pulse-saws swooping up into each note. It's click-free like SUB (the oscillators never restart, the envelope carries on from where it is), so it pairs with SUB for a mid bass over a clean sub. Load it from LOAD → **BUILT-IN SYNTH** → REESE. Its controls are on five tabs: **OSC**, **MOVEMENT**, **FILTER**, **FX** and **AMP**; **PRESETS...** has ten to start from: CLASSIC REESE, DARK ROLLER, NEURO GROWL, HOOVER, WOBBLE REESE, FOLDED, LIQUID REESE, CRUSHED, TECHSTEP and SUB REESE. (A REESE from an older song sounds as it did: the newer controls start where they change nothing.)

**OSC**:

* **MODE** and **GLIDE**: as on SUB (LEGATO, ALWAYS, OFF, POLY - up to 6 notes).
* **OSCILLATORS**: **TYPE** **REESE** or **HOOVER** (pulse-saws, a square sub). **VOICES** (1-7 oscillators), **DETUNE** (cents between the outermost two - more is wider and faster phasing), **SPREAD** (left and right), **OCTAVE**. **WAVE**: **SAW**, **SQUARE**, **SAW+SQ** or **TRI** (REESE). **SPREAD BY**: how the detune is shared out - **EVEN**, **OUTSIDE** (the middle ones close, the outer ones far: a thick centre with a wide shimmer) or **RANDOM** (uneven, so the beating never repeats). **STACK**: every other oscillator **+OCT**, **-OCT** or a **+5TH** away - instantly bigger. **NOISE**: a little hiss into the filter.
* **SUB**: its level, **-1 OCT / -2 OCT**, and its shape: **AUTO** (a sine on REESE, a square on HOOVER), **SINE**, **TRI** or **SQUARE**. A sine or triangle sub is added after the filter, so the resonance, the filter sweep and the wobble never touch it - a steady low end under moving saws; a square goes through the filter with the rest.

**MOVEMENT**:

* **MOVEMENT**: **MOVE** breathes the detune wider and narrower at **MOVE RATE**; **DRIFT** lets each oscillator wander on its own, like an old analog.
* **HOOVER**: **BEND** - each note swoops up from this many semitones below over **BEND TIME** (works on REESE too). **PWM** and **PWM RATE** move the pulse width (HOOVER).
* **WOBBLE**: **WOB RATE** and **WOBBLE** (amount); **SHAPE** - SINE, TRI, SAW (down), RAMP (up), SQUARE or S&H (random steps); **SYNC** - **FREE** (WOB RATE) or locked to the song's tempo: **1 BAR**, **1/2**, **1/4**, **1/8**, **1/16**, **1/4 T**, **1/8 T**; **TARGET** - what it moves: **CUTOFF**, **PITCH**, **LEVEL**, **DETUNE**, **PHASER** or **FLANGER**; **RESTART** - **FREE**, or **EACH NOTE** (every note's wobble starts in the same place: tight, repeatable wubs).

**FILTER**:

* **FILTER**: **TYPE** - **LOW 24** (as ever), **LOW 12**, **BAND**, **HIGH**, **NOTCH**; **CUTOFF**, **RES**, **KEY TRACK** (higher notes open it), **DRIVE** (into the filter, so the resonance growls).
* **FILTER ENV**: **ENV AMT** (how far each note opens it, or closes it below 0), **ENV ATK**, **ENV DECAY**.

**FX** (in this order, after the voices):

* **DRIVE**: **DRIVE** and its **TYPE**: **WARM** (as ever), **HARD** (clipped), **FOLD** (wavefolded - the metallic neuro edge), **RECTIFY** (a gritty octave-up), **CRUSH** (fewer bits and a lower rate); **SQUASH** - loud parts down, quiet parts up, everything in your face. The drive runs at four times the song's rate, so the harmonics it makes can't fold back down as a whistle on top of the note (CRUSH keeps its grit: that's its sound).
* **PHASER**: **MIX**, **RATE**, **DEPTH**, **FEEDBACK** - six stages sweeping (or swept by the WOBBLE).
* **FLANGER**: **MIX**, **RATE**, **DEPTH**, **FEEDBACK** (± - below 0 is the hollow, tubey one): with the phaser, the neuro reese's twist.
* **STEREO**: **CHORUS** (the wide, swirling hoover chorus), **WIDTH** (0 mono - 150 extra wide), **MONO BASS**: below this frequency both sides are the same, so a wide reese still has a solid, centred low end in a club (OFF, or 20-300 Hz).

**AMP**: **ENVELOPE** and **OUTPUT** (VELOCITY, LEVEL).

Right-click, HOLD TO PLAY, OUTPUT & KNOBS..., saving and undo work as on SUB. Knobs and automation make a slow `WOBBLE` or `CUTOFF` ride easy.

### RAVE

**RAVE** is the jungle and hardcore keys — the sounds over the breaks rather than under them. Load it from LOAD → **BUILT-IN SYNTH** → RAVE and pick a sound; every control is set for it, and you can change any of them afterwards (TYPE too). Three tabs: **SOUND**, **SHAPE** and **FX**. **PRESETS...** has the nine sounds and five layered ones: STAB + ORGAN, PIANO + PAD, HOOVER STACK, CRUSHED STAB and STRUM CHORDS. (An older song's RAVE sounds as it did.)

* **STAB** — the rave chord stab: three detuned saws over a square an octave down, the filter snapping shut. CHORD starts on MINOR, so one key plays the whole chord.
* **PAD** — five wide saws drifting against each other, slow in and slow out: the rolling, atmospheric side of jungle.
* **ORGAN** — drawbar organ with a click at the front: house and hardcore organ stabs and basslines.
* **BLEEP** — a sine with a touch of its third harmonic, and an echo: bleep-and-bass tones.
* **BELL** — FM electric piano / bell, bright at the start and mellowing as it rings: the soulful, Rhodes-y side.
* **HOOVER** — the hoover stab: three chorused pulse-saws swooping up into each note, a square under them.
* **MENTASM** — the scream: pulse-saws an octave apart falling into each note, the pulse width racing.
* **PIANO** — the rave / house piano stab: two strings a note, the brightness dying away as it rings, a thump of the hammer.
* **BELGIAN** — the Belgian techno stab: a saw and a square an octave up, driven hard, CHORD on 5TH so one key plays the fifth.

The controls:

* **SOUND** tab:
  * **SOUND**: **TYPE** (any of the nine); **DETUNE**; **OCTAVE**.
  * **LAYER**: a second of the nine sounds under every note - **OFF** or any of them, its **LEVEL** and **OCTAVE**. A stab with an organ an octave up, a piano over a pad, a hoover on a mentasm.
  * **CHORD** (OFF, MINOR, MAJOR, MIN 7, MAJ 7, 5TH, SUS 4, OCT) — one key plays the chord, the old rave chord-memory trick, at the level of one note; **INVERSION** (0-3: the lowest notes up an octave), **SPREAD** (the chord's notes across the stereo) and **STRUM** (one after another, up to 200 ms apart).
* **SHAPE** tab:
  * **FILTER**: **TYPE** (**LOW**, **BAND**, **HIGH**), **CUTOFF**, **RES**, **ENV AMT** (how far each note opens it) and **ENV DECAY**, **KEY TRACK**.
  * **ENVELOPE**: ATTACK, DECAY, SUSTAIN, RELEASE.
  * **PITCH**: **PITCH ENV** (± semitones each note starts away, falling over **PITCH TIME** - a zap or a swoop), **GLIDE** (each note slides from the last), **VIB RATE**, **VIB DEPTH** and **VIB DELAY** (the vibrato eases in after it).
* **FX** tab:
  * **DRIVE + CRUSH**: **DRIVE**, and **CRUSH** - an old sampler's fewer bits and lower rate.
  * **SPACE**: **CHORUS**, and **ECHO** — a stereo ping-pong echo, each repeat a little darker — with **ECHO TIME** and **FEEDBACK** (AUTO: as the ECHO amount decides, as before); **WIDTH**.
  * **OUTPUT**: VELOCITY, LEVEL.

Up to 16 notes at once; when it's full, the oldest fades out in a few milliseconds instead of cutting off. Right-click, HOLD TO PLAY, OUTPUT & KNOBS..., saving and undo work as on SUB.

### ROM

**ROM** is a ROMpler in the spirit of the JV-1080 and the M1: small looped samples spread across the keys, layered up to four deep - from **your own** samples (a sample library, a sampler's disks, a ROM dump of your synth). Load it from LOAD → **BUILT-IN SYNTH** → ROM. Its page has three tabs - **TONES**, **SOUND + FILTER** and **MORPH** - and, at the right of them, **ROM FOLDER...**.

* **ROM FOLDER...** (beside the tabs): point it once at the folder your WAVs are in (sub-folders too); **LOOK THROUGH IT AGAIN** after you add some. Names like Roland's (`WND_XACORD0A.wav`: the category, then X and the sound's name, then two for which sample) are grouped by category and sound; other libraries by the name without its numbers or notes at the end.
* **TONES 1-4**: each tone is one sound's multisample; its box's title says what's in it (`TONE 1: STR WARM (2)` - the sound and how many samples, or just its name in a narrow box). Two buttons along its top:
  * **ROM...**: the **ROM browser** - every category in your ROM folder on the left (`WND (52)`), every sound in the one picked on the right, both scrolling (the wheel, the scroll bar, or the arrow keys), however many there are. **Click a sound and play the keys to hear it**; `↑` / `↓` step to the next sound (loaded as you go - just keep playing), `←` / `→` the next category. **KEEP** (or `Enter`, or a double-click) keeps it; **CANCEL** (or `Esc`) puts back what was there. **EMPTY TONE** empties it; **LOOK AGAIN** looks through the folder again. The whole browse is one undo.
  * **SAMPLE...**: pick one sound's WAV files yourself, from anywhere.
  * Each WAV's own **root note and loop** (its 'smpl' chunk) are used: each sample plays the keys nearest its root, and its loop plays for as long as the note (and through the release) - a sample without a loop plays once. Stereo samples are mixed to mono.
  * Each tone has **LEVEL**, **PAN**, **TUNE** (semitones: +12 layers it an octave up) and **FINE**. Every tone with samples plays on every note - layer a pad with a choir, a bass with an organ.
* **SOUND**: **CHORD** (one key plays the chord, like RAVE), **OCTAVE**, **VIBRATO** and **VIB RATE**.
* **FILTER**: a 12 dB low-pass - **CUTOFF**, **RES**, **ENV AMT**, **ENV DECAY** (wide open, as it starts, the samples play as they are).
* **MORPH** (the third tab): the **MORPH FILTER** on every note in place of the low-pass. **FILTER: LOW-PASS / MORPH** picks which one plays. **MODEL** (the same 12 as the MORPH FILTER effect: AH > EE, TALK, PHASER, COMB, ACID...), **MORPH**, **ENV>MORPH** (± - moved by the filter envelope, its ENV DECAY on SOUND + FILTER), **LFO>MORPH** and **LFO RATE**, **VEL>MORPH** (harder notes further along, or back), **FREQ** (semitones), **KEY TRACK**, **EMPHASIS**. A choir that says "OO" to "AH" as it opens, a string pad whose phaser notches slide.
* **ENVELOPE**: ATTACK, DECAY, SUSTAIN, RELEASE. **SPACE**: CHORUS, ECHO, ECHO TIME. **OUTPUT**: VELOCITY, LEVEL.
* Up to 16 notes at once. The samples are stored in the song (and in a saved instrument), so a song with ROM plays anywhere - which also means anyone you send it to has those samples. PRESETS keep ROM's settings, not its samples: to keep a whole ROM sound, use SAVE INSTRUMENT...

### MORPH

**MORPH** is a synth built round the MORPH FILTER, in the spirit of E-mu's Morpheus: every note has a morphing filter of its own, moved by its own envelope - so a pad can open from "OO" to "AH" as it swells, a bass can talk, a phaser's notches can slide as a chord rings. Load it from LOAD → **BUILT-IN SYNTH** → MORPH. Three tabs: **OSC**, **MORPH** and **AMP + FX**. **PRESETS...** has ten: VOWEL PAD, TALKING BASS, PHASE STRINGS, COMB BELLS, ACID MORPH, SCREAM LEAD, DOUBLE VOWEL (two filters in series), SYNCED SWEEP (the LFO locked to the tempo), RANDOM CHOIR (every note a different vowel) and ZAP BASS. (A MORPH from an older song sounds as it did.)

**OSC**:

* **OSCILLATORS**: **WAVE 1** and **WAVE 2** (SAW, PULSE, SQUARE, TRI, SINE, NOISE, SUPERSAW, ORGAN), **OSC 2** (its level), **DETUNE** (OSC 2 against OSC 1, and the SUPERSAW's spread), **OSC2 TUNE** (semitones), **PW** (the PULSE's width). **SUB** (a sine an octave down, for weight), **NOISE** (hiss into the filter, for breathy vowels), **DRIVE** (into the filter, so the peaks growl).
* **SOUND**: **CHORD**, **OCTAVE**.
* **PITCH**: **GLIDE** (each note slides from the last), **PITCH ENV** (± semitones each note starts away) and **PITCH TIME** - a zap on a bass, a swoop on a lead.

**MORPH**:

* **MORPH FILTER**: **MODEL** (the same 12 as the effect), **MORPH**, **FREQ** (semitones), **EMPHASIS**, **KEY TRACK** (the filter follows the notes: 100% = all the way), **VEL>MORPH** (harder notes further along, or back), **RANDOM** (each note sits a random amount along or back - a choir where no two notes say quite the same vowel).
* **FILTER 2**: a second morph filter. **ROUTE**: **OFF**, **SERIES** (after the first - two vowels at once, deeper and more vocal) or **PARALLEL** (beside it - two shapes mixed); its own **MODEL**, **MORPH +/-** (where it sits against the first: both move together with the envelope and LFO) and **FREQ**.
* **MORPH ENV**: **AMOUNT** (± how far it moves MORPH), ATTACK, DECAY, SUSTAIN, RELEASE.
* **MORPH LFO**: **RATE**, **DEPTH**, **SHAPE** (SINE, TRI, SQUARE, SAW, S&H - a new vowel every step) and **SYNC** to the song's tempo (FREE, 1 BAR to 1/16).

**AMP + FX**: **ENVELOPE** (the amp), **SPACE** (CHORUS, ECHO, ECHO TIME, **FEEDBACK** - AUTO: as the ECHO amount decides, as before - and **WIDTH**), **OUTPUT** (VELOCITY, LEVEL). Up to 16 notes.

### ACID

**ACID** is a 303-style bass line synth with the **Devil Fish** mods - our own model of the sound, not a copy of any circuit. LOAD → **BUILT-IN SYNTH** → ACID. One voice (a bass line plays one note at a time): a saw or square into a resonant low-pass whose envelope and **ACCENT** give the squelch, and **SLIDE** between notes. The whole voice runs at four times the song's rate, so a screaming filter or the drive doesn't fold harmonics back down as a whistle. Its page has two tabs: **303** (the original's controls) and **DEVIL FISH** (the mods).

**303** tab:

* **OSCILLATOR**: **SAW / SQUARE**, **TUNE**, **FINE**, **SHAPE** (the square's width), **SUB** (a square an octave down, for weight - not a 303's, but handy).
* **FILTER**: **CUTOFF**, **RESONANCE** (all the way up it whistles on its own), **ENV MOD** (how far the envelope opens it).
* **ENVELOPE + ACCENT**: **DECAY** (the filter envelope on a plain note), **ACCENT** (how much harder an accented note hits - brighter and louder), **ACCENT FROM**: to accent a note, put a volume command this loud or louder **on the note's own line** - **C40** (ACCENT FROM is C38). Notes without one aren't accented. It works in either command column, and on a sliding note too (the slide carries on, the accent still hits). Played from the keyboard, notes are accented by how hard you play.
* **OUTPUT**: **VELOCITY** (how much quieter soft notes are - 0, as a 303), **LEVEL**.

**DEVIL FISH** tab:

* **DEVIL FISH ENVELOPES**: **ACC DECAY** (the accented notes' own filter decay - a 303's was fixed), **ATTACK** (0.3 ms to 2 s: up to 30 ms it's the Devil Fish's soft attack on plain notes and accents still hit at once; longer, every note fades in, accents too), **SWEEP** (the accent sweep: down, a run of accents builds up, each one brighter than the last; up, every accent the same), **AMP DECAY** (the amp's own decay - all the way up, 5.00S, it holds while the note does), **RELEASE**.
* **DEVIL FISH FILTER**: **TRACKING** (the cutoff follows the notes), **FILTER FM** (the output back into the cutoff, at audio rate - growl and grit), **RES BASS** (how much of the low end survives a high resonance).
* **SLIDE**: **TIME** (how long a slide takes, 10 ms - 1 s; a 303's was about 60 ms) and which notes slide: **OVERLAP (KEYS)** - a note played while the last is still held (on the keys or MIDI) - or **TIED NOTES**: in the pattern, a note that runs straight into the next one, **with no OFF between**, slides into it with no new envelope (a 303's slide step). Put an OFF (or leave a gap) where a note should play fresh. The tracker's **3xx** slide works too, as on any synth.
* **MUFFLER + DRIVE**: the **MUFFLER** - **OFF / SOFT / HARD** - clips the output, softly or hard; **DRIVE** pushes into it.

**PRESETS...** has ten to start from: CLASSIC, SQUELCH, RUBBER BASS, SQUARE ACID, DEVIL SCREAM, SLOW SWEEP, MUFFLED SUB, SELF-OSC BLEEP, TIED SLIDES and HARDCORE ACID.

### TG 101

**TG 101** is a classic one-voice monosynth in the style of the early-80s ones - our own model of the sound, built and tuned by ear, not a copy of any circuit or code. LOAD → **BUILT-IN SYNTH** → TG 101. Like the original it plays one note at a time: a saw, a pulse and a sub-oscillator, mixed into a resonant 4-pole low-pass, one envelope, an LFO, portamento and an arpeggio. The whole voice runs at four times the song's rate, so a screaming filter or the drive doesn't fold harmonics back down as a whistle. Four tabs:

* **VCO + MIXER**: **RANGE** (16' 8' 4' 2' - the octave), **TUNE** (±12 semitones), **FINE** (±50 cents), **VIBRATO** (the LFO on the pitch), **PW** and **PWM** - the pulse's width: **PWM: MAN** sets it by hand (0 = a square, up to a thin pulse), **PWM: LFO** and **PWM: ENV** move it, PW saying how far. The **SOURCE MIXER**: **PULSE**, **SAW**, **SUB** and **NOISE** levels; **SUB TYPE** is a square an octave down, two octaves down, or a narrow pulse two octaves down (the hollow one). The sub follows the VCO exactly, as the original's does.
* **VCF + ENV**: **FREQ** (20 Hz - 18 kHz), **RES** (at the top it whistles on its own: play it with the keys, KYBD 100), **ENV** (how far the envelope opens it), **LFO** (the LFO on the cutoff - wobble), **KYBD** (the cutoff follows the notes), **BENDER** (the pitch bend opens it too). **ATTACK**, **DECAY**, **SUSTAIN**, **RELEASE**; **TRIGGER**: **GATE+TRIG** starts the envelope on every note, **GATE ONLY** only when no key was down (legato notes keep it going), **LFO TRIG** re-fires it every LFO cycle while a key is held (a pulsing, gated sound from one long note). **VCA: ENV** follows the envelope, **VCA: GATE** is plain on / off - the organ sound.
* **LFO + PORTA**: the **LFO** - **RATE** (0.1 - 30 Hz), **WAVE** (TRI, SQUARE, RANDOM - a new value each cycle, the bleepy sample-and-hold - or NOISE), **SYNC** (FREE, or locked to the song: 1 BAR, 1/2, 1/4, 1/8, 1/16). **PORTAMENTO**: **GLIDE OFF**, **GLIDE ON** (every note glides) or **GLIDE AUTO** (only a note played while the last is still held - in the pattern, notes on two tracks, or the keys), **TIME**. **OUTPUT**: **VELOCITY** (0: every note the same, as the original), **DRIVE**, **LEVEL**.
* **ARPEGGIO**: **ARP OFF**, **UP**, **DOWN** or **UP+DOWN** over the keys held, **STEP** (1/4 to 1/32, triplets too) at the song's tempo, **OCTAVES** (1, 2 or 3), **GATE** (how long each step plays), **HOLD ON** (it keeps going with the keys up, until the song stops or all notes go off). A chord command (`#`) or notes on several tracks gives it a chord to play.

**PRESETS...** has fourteen: TG BASS, RUBBER SUB BASS, RAVE STAB, ACID 101, BLEEP, PWM LEAD, SQUELCH LEAD, SQUARE WOBBLE (the LFO synced to 1/8s), ZAP TOM (just the filter whistling), NOISE SNARE, ARP RAVE, ORGAN GATE, RES SWEEP and MINI HOOVER.

### TWISTED DRUM LAB

A drum machine for your own samples: up to 16 drums and eight step patterns, all heard through **one track**. LOAD → **BUILT-IN SYNTH** → DRUM LAB.

* **Samples:** double-click a lane's name (an empty lane's too) and the sample browser opens for that lane; or pick a lane, then **BROWSE SAMPLES**, drop files from the Finder on the lanes, or **FROM AN INSTRUMENT** for a copy of one the song has. A new sample keeps the lane's settings and steps.
* **FOLLOW SONG GROOVE** (off until you press it; saved with the song): every step moves with the song's GROOVE as a tracker note on its line would. A step with its own DELAY keeps that. Bounces, stems and TO TRACKER follow. A song with it on needs this version or later to open.
* **Steps:** click for on or off, drag up or down for velocity, right-click to select. A selected step has **VELOCITY**, **PITCH**, **ROLL** (2 to 16 hits), **DELAY** (1 to 5 ticks) and one tracker command. **M** mutes a lane, **S** solos it.
* **Rolls:** a **ROLL** plays the whole drum again for every hit, from its START and with its envelopes, and the last hit rings out. **ROLL INSIDE ITS STEP** fits all the hits into one step, so they come very close together (a buzz, and hardly longer than one hit). Press that key for **OVER** 2, 3, 4, 6, 8, 12 or 16 **STEPS**: the hits spread evenly over them, until the lane's next step. **FLAT** plays every hit at the step's velocity; press it for **FADE UP** or **FADE DOWN**, then set **START VEL** and **END VEL**. The grid and the picture under the keys show each hit as tall as it is loud. In the tracker, `E9x` starts the sample again but leaves its envelopes running, as it always did; `Rxy` strikes the whole note again every x ticks until the next note.
* **Patterns:** 1, 2, 4 or 8 bars of 16 steps. A longer one is filled by repeating what is there (one bar to four: four times the same; two to four: 1 2 1 2); **MORE** > **EXTEND WITH EMPTY BARS** leaves the new bars empty. Making one shorter asks first when steps would be lost. **COPY PATTERN**, **PASTE PATTERN**, **CLEAR PATTERN** are the whole pattern; **MORE** also duplicates, saves and loads one.
* **In time:** **PLAY** while the song plays joins it at its own place in the bar; the marker is on the step you hear. With the song stopped, a drum tried out and PLAY are heard at once even when the song has effects that are late (at the track's level, without its effects); a late effect on the master still counts.
* **Bars:** pick one with **BAR 1** to **BAR 8**; **COPY BAR**, **PASTE BAR** and **CLEAR BAR** work on that bar alone, all 16 lanes with everything in their steps, hidden lanes too. Paste as often as you like, into any bar of any pattern of the kit; it asks before a bar with steps is replaced. The pattern's own copy is kept apart. **KIT** saves and loads the whole kit.
* **In the song:** drag a pattern's number onto a line of a track. The notes C-3 to G-3 are patterns 1 to 8. A pattern repeats until a note-off, another pattern, or another instrument's note on that track. Double-click its note to edit it. A pattern asked for while one plays comes in at once, at the next bar or at the pattern's end, as the page says.
* **The lane:** pitch, start and end, filter and envelope on **SOUND**; **LOOP AND EQ**; four **EFFECTS**, the tracker's own or a VST / AU plug-in. **MODULATION** opens the instrument's LFOs and envelopes: they, and automation, move any of the lane's knobs. A plug-in has five dials here: **LEARN** one, move a control in the plug-in's window, and that dial can be modulated and automated too.
* **EXPORT, TO TRACKER:** the pattern written out as ordinary notes and instruments. What it needs is shown first, and nothing is written unless all of it fits. **EACH LANE ITS OWN TRACK**; or **KICK + SNARE** on the track the cursor is on, each with its own instrument, and the percussion on as few tracks after it as it fits on without one drum cutting another; or **ALL ON** one track. A lane's **role key** says whether it is KICK, SNARE or PERCUSSION (a `?` means it was taken from the sample's name). A kick and a snare at the same moment, or one still sounding when the other comes, is said and nothing is written. Exported again unchanged, the same instruments are used. All on one track is written only when it sounds exactly the same. A roll that fades is written when each of its hits has its own line; several fading hits inside one line are refused, as no command can say each one's level; otherwise give each lane a track, or use AS AUDIO. Tracks and instrument numbers that look empty but are set up or used in the song are left alone. **AS AUDIO:** into a new instrument, a WAV file, a file for each lane, or only the soloed lanes.
* Commands that move the whole song (F, B, D, E6, EE) and the sends (`!`, `%`) go beside the pattern's note in the tracker, not in a step.
* A song with a Drum Lab doesn't open in builds before it, and one with a one-bar pattern, a roll over steps or a role set doesn't open in PW.11. One with a roll of more than 6 hits, over a new length, or that fades, doesn't open in PW.12. The first save over an older file keeps that file beside it.

### 808 and 909

**808** and **909** are drum machines built in — the TR-808 and TR-909 sounds, made the way the originals make them (no samples). LOAD → **BUILT-IN SYNTH** → 808 or 909. One key per drum, **the same in every octave**:

| Key | 808 | 909 |
|---|---|---|
| `C` | KICK — the long, deep boom | KICK — punchy, swept down from high |
| `C#` | RIM SHOT | RIM SHOT |
| `D` | SNARE | SNARE |
| `D#` | CLAP | CLAP |
| `E` / `F#` / `G#` | LOW / MID / HI TOM | LOW / MID / HI TOM |
| `F` | CLOSED HAT | CLOSED HAT |
| `G` | OPEN HAT | OPEN HAT |
| `A` | CYMBAL | CRASH |
| `A#` | COWBELL | RIDE |
| `B` | CLAVE | KICK (again) |

So on the laptop keys `Z` is the kick, `S` the rim, `X` the snare, `D` the clap, `V` the closed hat, `B` the open hat. A closed hat cuts off an open one, as on the machines.

* Every drum has **LEVEL**, **TUNE** (±12 semitones), **DECAY**, **TONE** and **PAN**. TONE is what that drum's tone knob was: the 808 kick's edge, the 909 kick's **ATTACK** (its click), the snare's **SNAPPY** (the noise), the toms' **NOISE**, the hats' and cymbals' brightness, the clap's colour.
* The page is laid out like a drum machine: a column for each drum and an **OUTPUT** column. When there's no room for every drum, **VOICES 1-4**, **VOICES 5-8** and **VOICES 9-12** show four at a time. Along the bottom is a pad for every drum (click to hear it) beside a display of the kick.
* **OUTPUT**: **LEVEL**, **DRIVE** (soft clipping over the whole kit) and **ACCENT** (how much a note's volume — `Cxx`, or how hard you hit a key — changes the hit: 0, every hit the same).
* **PRESETS...**: 808 CLASSIC, 808 LONG BOOM, 808 TIGHT, 808 DIRTY / 909 CLASSIC, 909 HARD, 909 DEEP, 909 SHORT.
* Each drum's controls can be automated, or put on a knob (`Lxx`…), like any built-in synth. One instrument plays a whole kit on one track — or put the kick on its own track with its own EQ and effects by making a second 808.

### PAD

**PAD** is a layered pad synth: **four layers**, each a whole sound of its own, played together on every note. LOAD → **BUILT-IN SYNTH** → PAD. Up to 12 notes at once. Its page has eight tabs: **LAYER A**, **LAYER B**, **LAYER C**, **LAYER D**, **MIX**, **MOD**, **SPACE** and **SAMPLES** (the layer tabs are just **A B C D** when they don't all fit).

Each **LAYER** tab:

* **SOURCE**: the layer **OFF / ON**; **WAVE** - **SAW**, **SQUARE**, **PWM** (a square whose width moves slowly), **TRI**, **SINE**, **ORGAN** (drawbars), **VOX** (a sung "ah"), **GLASS** (an FM bell, brighter as it starts), **NOISE**, **AIR** (breath, tuned to the note), **SAMPLE** (a sample of your own - see SAMPLES below); **OCTAVE**, **TUNE** (semitones, to stack fifths and octaves), **FINE**. **LOAD SAMPLE...** (at the top of the box) loads a sample into the layer.
* **UNISON**: **VOICES** (1-7 copies of the wave), **DETUNE** (how far apart, cents), **SPREAD** (how wide across the stereo), **DRIFT** (each copy wanders a little on its own, like an old analog).
* **FILTER**: the layer's own - **OFF / LOW / BAND / HIGH**, **CUTOFF**, **RES**, **ENV>CUT** (± - its envelope opens or closes it).
* **ENVELOPE**: the layer's own **ATTACK**, **DECAY**, **SUSTAIN**, **RELEASE**, and **DELAY**: how long after the note the layer starts - so a bell can strike and a pad swell in after it.

**MIX** - the four layers side by side, for layering:

* **LEVEL** and **PAN** for each.
* **KEY LOW** / **KEY HIGH**: the keys the layer plays - set two layers to meet at a key and they **split** the keyboard (a bass below, a pad above).
* **ALL / SOFT / HARD**: a **velocity layer** - SOFT plays only on softer notes, HARD only on harder ones, so playing harder changes the sound, not just its level.

**MOD**:

* **MAIN FILTER** (after the layers, on each note): **TYPE** (OFF, LOW 12, LOW 24, BAND, HIGH), **CUTOFF**, **RES**, **ENV AMT** ±, **KEY TRACK**, **VEL>CUT**; its own **FILTER ENV** (ADSR).
* **LFO 1** and **LFO 2**: **SHAPE** (SINE, TRI, SAW, SQUARE, S&H), **RATE**, **DEPTH** and **TARGET**: **CUTOFF**, **PITCH** (vibrato), **LEVEL** (tremolo), **PAN** (auto-pan), **A<>B** (fades between layers A and B), **C<>D**, or **WIDTH**.

**SPACE**: **CHORUS** (and its **RATE**), **ECHO** (**TIME**, **FEEDBACK** - a ping-pong), **REVERB** (**SIZE**, **TONE**), and the **OUTPUT**: **GLIDE**, **VEL SENS**, **WIDTH** (0 mono, 100 as it is, up to 150 wider), **LEVEL**.

**SAMPLES** - any layer can play a sample (a choir, strings, a vocal, a texture from a record) with everything a layer has - unison, its filter and envelope, a key split or velocity layer - under or over the synth layers:

* **LOAD SAMPLE...** (on each layer's tab, and on SAMPLES): the sample browser opens, just as for any instrument - click a sample to hear it (AUTO PLAY plays each one you pick), then **LOAD INTO** (or double-click). The layer's **WAVE** becomes **SAMPLE** and it plays it; the instrument stays PAD. The sample is kept in the PAD (in the song and a saved instrument). If another layer already plays the PAD's own sample, the new one goes into the next free instrument instead (and that layer's SAMPLE is its number), so both keep their sound - that one is in the song, but not in a saved PAD instrument. Undo takes it out again (two undos when it went into another instrument).
* **SAMPLE**: **OWN** (the one loaded into the PAD) or any instrument's number - play another instrument's sample in a layer.
* **ROOT**: the key that plays it at its own pitch (C-3, as everywhere in the tracker).
* **START**: where in it every note starts (0-100%).
* **LOOP**: **AUTO** - its own loop if it has one (from the WAV, or set in the sample editor), else the whole of it from START; **WHOLE** - always the whole; **ONE SHOT** - once through. **XFADE**: how much of the loop is crossfaded at the join, so a sample with no loop of its own still loops without a click.
* A layer's SAMPLES box shows only LOAD SAMPLE... until it plays a sample; its title says which (`LAYER A: CHOIR AAH`).

**PRESETS...**: WARM ANALOG, JUNGLE ATMOS, GLASS CHOIR, STRING ENSEMBLE, AIR PAD, ORGAN SWELL, PWM DREAM, BELL + PAD (a delayed layer), SPLIT BASS / PAD (a key split at C-3) and SOFT / HARD (velocity layers).

### GRANULAR

**GRANULAR** plays a sound as a cloud of tiny overlapping pieces ("grains"), so it can hold one moment of a sound for ever, smear it into a pad, stretch it, or scatter it into glitter. Load it like SUB (LOAD → **BUILT-IN SYNTH** → GRANULAR). Notes play it at their pitch (`C-3` plays the sound at its own pitch), up to 6 at once. In a small window with the modulation dock open, the sound and **SOURCE** have a page of their own, the key **SOURCE**, so that every control stays large enough to read.

* **SOURCE** — what the grains are cut from. **TABLE**: one of 8 built-in sounds that change from start to end (**SINE**, **SAW** dark to bright, **SQUARE** to thin pulse, **VOCAL** through the vowels A E I O U, **BELL** ringing away, **GLASS**, **NOISE** dark to bright, **CHOIR**). **SAMPLE**: a sample of its own — press **LOAD SAMPLE...** (under the SOURCE box) and pick one in the sample browser just as you load any sample (or press LOAD on the instruments panel → SAMPLES with GRANULAR picked); it stays GRANULAR, takes its grains from that sample and keeps it in the song — or any other instrument's sample: set **SAMPLE** to its number. (Only what the SOURCE uses is shown: the table's name for TABLE, the SAMPLE number for SAMPLE.) **RECORDING**: the audio input, live — it keeps the last 8 seconds of what comes in (set the input in the audio settings, as for SAMPLE recording).
* Across the top, next to the SOURCE box, is the sound itself, with a line at **POSITION** and a thin line where the grains are reading now. **Click or drag on it** to set POSITION. Under it, three tabs show the rest of the controls: **GRAINS** (GRAINS, PITCH), **LFOS + FILTER** (LFO 1, LFO 2, ENV MOD, FILTER - **MOD** in a narrow window) and **AMP + FX** (ENVELOPE, SPACE, OUTPUT). **PRESETS...** has ten: DEFAULTS, CHOIR CLOUD, GLASS SHIMMER, FROZEN VOCAL, STUTTER SYNC, SCALE SPARKLE, REVERSE SWELLS, TEXTURE DRONE, PERC SCATTER and KEY SCAN (presets keep the settings, not a sample). A GRANULAR from an older song sounds as it did.
* **GRAINS**: **POSITION** — where in the sound they come from. **SCAN** — moves the position on as the note plays (100% = at the sound's own speed, so it plays through it; less stretches it; minus goes backwards). **SIZE** — how long each grain is. **DENSITY** — how many grains a second. **SPRAY** — scatters where (and when) each grain starts. **FREEZE** — holds the position where it is (and, on RECORDING, stops taking in new sound, so you can play what was caught). **WINDOW** — each grain's shape: **SMOOTH** (as before), **TRIANGLE**, **FLAT** (hard-edged, fuller), **PERC** (a sharp start dying away - stuttery, rhythmic grains) or **SWELL** (fading in, cut off at the end - backwards-sounding). **KEY>POS** — higher notes read from further along the sound (or further back, below 0): the keyboard scans the sample.
* **PITCH**: **PITCH** (semitones), **SPREAD** (each grain a random amount out of tune — shimmer and clusters), **REVERSE** (how many grains play backwards), **STEREO** (how far apart left and right the grains are spread). **SCALE**: SPREAD's random pitches snap to **OCTAVES**, **FIFTHS**, **MAJOR**, **MINOR** or **PENTA** notes instead of anywhere (**FREE**) - a cloud that sparkles in key. **DETUNE** (cents, each grain a little out - a chorus of grains). **SHIMMER** (how many grains play an octave up).
* **ENVELOPE**: ATTACK, DECAY, SUSTAIN, RELEASE — slow ones make pads.
* **LFO 1** and **LFO 2**: **RATE**, **AMT** and **TO** — POSITION, SIZE, DENSITY, SPRAY, PITCH, STEREO, CUTOFF or LEVEL; **SHAPE** (SINE, TRI, SQUARE, SAW, S&H - LFO 1 starts as a sine, LFO 2 a triangle) and **SYNC** to the song's tempo (FREE, 1 BAR to 1/16): a synced square on POSITION is a grain stutter in time with the break. **ENV MOD**: the envelope moves one too (**ENV AMT** can be minus).
* **FILTER**: **CUTOFF** and **RES** (a resonant low-pass), **DIFFUSE** (smears the grains into a wash).
* **SPACE**: **ECHO** (a ping-pong echo), **ECHO TIME**, **FEEDBACK**, **WIDTH** (0 mono to 150 extra wide).
* **OUTPUT**: **LEVEL**.

On TABLE, grains of the same note line up with each other, so with SPRAY and SPREAD at 0 a note is a clean, steady tone; turn them up to break it apart. Right-click, HOLD TO PLAY, OUTPUT & KNOBS..., saving and undo work as on SUB.

### HELIX

**HELIX** is Twisted Genetics' own wavetable synth, built in with its own engine. LOAD → **BUILT-IN SYNTH** → HELIX. **PRESET** (on the MAC tab) picks one of its 54 factory sounds, and the whole sound comes with it: its modulation, effects and wavetables. The page's controls shape it from there; **PRESETS...** has the same 54, and yours. Seven tabs:

* **A** and **B**: the two wavetable oscillators - on / off, **TABLE...** and **TABLE** (a built-in table, or yours - below), **WT POS** (where in the table), **OCTAVE**, **SEMI**, **FINE**, **LEVEL**; **WARP** and **WARP AMT**, **UNISON** (voices), **DETUNE**, **SPREAD**.
* **SUB**: the sub (on / off, **SHAPE**, **OCTAVE**, **LEVEL**) and the **NOISE** (on / off, **TYPE**, **LEVEL**).
* **FLT**: **FILTER 1** (on / off, **TYPE**, **CUTOFF**, **RES**, **DRIVE**, **KEY TRACK**) and **FILTER 2** (on / off, **TYPE**, **CUTOFF**, **RES**, **SER > PAR**: one after the other, or side by side).
* **ENV**: **AMP ENV** and **FILTER ENV** - ATTACK, DECAY, SUSTAIN, RELEASE.
* **LFO**: **LFO 1** and **LFO 2** - **SHAPE**, **SYNC**, **RATE** (free) or **DIV** (locked to the song).
* **MAC**: **MACRO 1** to **8** (the preset sets what each moves) and **VOICE**: **PRESET**, **POLY** / **MONO** / **LEGATO**, **GLIDE**, **VELOCITY**, **LEVEL**.

**PRESETS...**: CLASSIC REESE, MOVING REESE, NEURO REESE, DONK, GROWL, WOBBLE 1/8, SUB SINE, DIRTY 808, ROLLING REESE, TALKING BASS, HOOVER 91, MENTASM, RAVE LEAD, SCREAMER, SYNC LEAD, 90S PAD, DARK ATMOS, VINYL DUST PAD, CHOIR PAD, GLASS PAD, RAVE STAB, DUB CHORD, FX RISER, LASER ZAP, DRIFT REESE, GROWL REESE, NEURO JUMP, HOOVER REESE STACK, STEPPA REESE, HALF-TIME REESE, LADDER REESE, 303 REESE, ROLLERS REESE, DREAD REESE, GUARDIAN SUB, ROLLERS SUB, 808 DROP, DONK SUB, PLUCK SUB, TRI SUB DRIVE, UNIT HOOVER, MENTASM UNIT, RAVE SCREAM, RAVE STAB CHORD, DUB STAB CHORD, HOOVER OCT STAB, REINFORCED PAD, DREAD PAD, AMEN AIR, SCENE PAD, DIVE BOMB, JUMP SIREN, REWIND and FILTH SWEEP.

**Your own wavetables:** **WAVETABLES...** (right of HELIX's tabs) → **SET YOUR WAVETABLE FOLDER...**: HELIX looks through that folder and every folder in it, for WAV wavetables (Serum-style, or single cycles) and folders of single cycles (each such folder is one table, its files the frames; shown as `NAME (CYCLES)`). **TABLE: name...** at the top of OSC A and OSC B lists **BUILT-IN TABLES**, then your folders with how many tables each holds: pick one and it loads at once (play the keys to hear it; undo goes back). **A WAV FILE FROM ANYWHERE...** picks any file. While an oscillator plays one of yours its TABLE knob is hidden; a built-in table brings it back, and another PRESET brings the preset's own tables. **LOOK THROUGH IT AGAIN** finds new files. The display shows the real table - its frames, the one WT POS plays lit, `A: FM GROWL - FRAME 22/32` (OSC B's on the B tab). The song keeps where each table is on your computer.

### CRAFTY

**CRAFTY** is Twisted Genetics' Crafty Synth built in: a wavetable monosynth (one note at a time) with its own filter, envelopes, LFOs, effects and arpeggio. LOAD → **BUILT-IN SYNTH** → CRAFTY. Every control runs 0 to 127 like the hardware's knobs and shows its value the synth's way. **PRESET** (on ARP + OUT) picks one of its 64 factory sounds, with its modulation; **PRESETS...** has the same 64, and yours. Five tabs:

* **OSC**: **WAVES** (**BANK 1**, **WAVE 1**, **BANK 2**, **WAVE 2**, **MIX**), **MODIFIER** (**MOD MODE**, **OSC MOD**, **B MODE**, **B MOD**, **SPREAD**) and **PITCH + SUB** (**TUNE**, **FINE**, **OCTAVE**, **GLIDE**, **SUB LVL**, **SUB OCT**, **SUB WAVE**).
* **FILTER + AMP**: **FILTER** (**TYPE**, **CUTOFF**, **RESO**, **MORPH**, **FILT EG**), **FILTER EG** and **AMP EG** (ATTACK, DECAY, SUSTAIN, RELEASE). The **AMP EG** amount at 64 (the middle) leaves the level alone, so the note drones on; above it the envelope shapes it, below it works upside down.
* **MOD**: **MOD EG** and **LFO 1** / **LFO 2** (**RATE**, **SHAPE**, **MODE**, **SYNC**); the preset sets where they go.
* **FX**: **DRIVE + DELAY** (**DISTORT**, **DELAY**, **TIME**, **FEEDBACK**, **SYNC**), **SPACE** (**MODE**, **SIZE**, **DECAY**, **REVERB**, **WARP**, **DENSITY**, **MOD**) and **COLOUR** (**CHORUS**, **CH RATE**, **PHASER**, **PH RATE**, **ERA**, **CRUSH**, **OTT**).
* **ARP + OUT**: **ARP** and its **RATE**, **PRESET**, **VOLUME**.

**PRESETS...**: INIT SAW, PWM LEAD, SYNC SWEEP, FM BELL, ROUND PAD, WARM BASS, RING BELLS, WEST COAST, SUB BASS, DREAD, DONK, REESE, ROLLER, ACID, FM GROWL, 808 BOOM, HOOVER, RAVE STAB, PHRYG STAB, DUB SIREN, NEURO, TECH STAB, WOBBLE, MIN REESE, VOCAL LEAD, FORMANTS, CRUSH LEAD, GLIDE LEAD, PPG SWEEP, SCREAMER, WHISTLE, POLY LEAD, MAJOR STAB, MINOR STAB, MAJ6 KEYS, SUS STAB, FIFTHS, ORGAN, DETROIT, DUB CHORD, DRONE, VOWEL PAD, GLASS DRONE, NOISE WIND, SLOW VOWELS, DARK SWELL, POLYGONS, SHIMMER, DE-REZ, GLITCH SINE, WINDOW AMP, MIN MOD, SINE FOLD, SCRUNCH, LO-FI PHASE, WINDOW SYNC, ARP PLUCK, PHRYG SEQ, ACID SEQ, OCTAVES, DUB SEQ, TRIPLETS, BLIPS and RAVE SEQ.

### CHOPPAGE

**CHOPPAGE** is Twisted Genetics' break chopper, built in. LOAD → **BUILT-IN SYNTH** → CHOPPAGE. It works like a plug-in instrument that comes with the app, but with no window of its own: its front panel fills the instrument's page. **PLUG-IN PAGE...** at the right of its title shows the instrument's page as for any plug-in, and **OPEN PLUG-IN WINDOW** there brings the panel back. Everything in it is saved with the song. Its controls can be `Lxx` knobs and automated like any plug-in's.

* **Eight breaks** are loaded at once; one plays at a time. Drop WAV, AIFF, FLAC, MP3 or REX files on its panel (several fill the slots in turn), or use LOAD or its DISK tab.
* **The notes:** `C-1` to `G-1` start breaks 1 to 8, in time with the song. `G#1` to `D#2` are its FX pads while held (STUTTER, ROLL, REVERSE, TAPE STOP, HALF-TIME, AKAIZE, FILT DIVE, S950 DROP). `E-2` to `G-3` play slices 1 to 16 of the playing break; `G#3` to `B-4` recall its 16 pattern memories.
* It slices each break and marks every hit (kick, snare, ghost, hat, open hat); **PATTERN** and **FX** roll new patterns and effects from the break's own hits. Its **SEQ**, **FX**, **SET**, **AKAI** and **DISK** tabs hold the rest.
* Its sound goes into the instrument's track like any instrument's: EQ, effects, the mixer and SXX parts all work.
* **A break that isn't there:** a song keeps where each break's file is. If one was moved or renamed, its page says so in amber and the break is silent, but its slices, patterns and memories stay in the song. **FIND IT...** picks the file; **USE THE ONE FOUND** takes one of the same name beside the song, in CHOPPAGE's folder or in your samples folder. SAVE keeps the new place. A file that can't be read isn't used, and the line says so. If another file of the same name plays in its place (CHOPPAGE found it in its own folder), the line says that too: **KEEP THIS ONE** makes it the song's, **FIND IT...** picks another; until then the song keeps its own break. A project, and the ZIP of **Collect All & Save...**, carry copies of the breaks.
* **Its own commands** (on its track; they only mean this on CHOPPAGE):
  * **`Uxy` FX PAD**: holds pad **x** for **y** lines, as if you held its key. x: `1` STUTTER, `2` ROLL, `3` REVERSE, `4` TAPE STOP, `5` HALF-TIME, `6` AKAIZE, `7` FILT DIVE, `8` S950 DROP. y: `1`–`F` lines, `0` until the next `U` on the track. `U00` lets go. `U23` = ROLL for 3 lines; `U61` = AKAIZE for one line; `U40` = TAPE STOP until the next U.
  * **`9xx` PAD SETTING** (in the other effect column, beside the `U`): that hit's setting, without touching the knob. STUTTER / ROLL `00`–`03` = 1/8, 1/16, 1/32, 1/64; TAPE STOP `00`–`FF` = 0.1–3 s; HALF-TIME `00`–`04` = 1/2, 3/4, 2/3, 1/4, 1/2 TAPE; AKAIZE `00`–`03` = stretch 1.5, 2, 3, 4; FILT DIVE `00`–`FF` = resonance; S950 DROP `00`–`FF` = 4–15.6 kHz. `U23` + `903` = ROLL at 1/64 for 3 lines. On its own, it changes the pad the track is holding.
  * **`Sxx` SLICE**: plays slice xx+1 of the break playing, over the top (`00`–`3F` = slices 1–64). `S13` = slice 20.
  * `Kxx` (chance) and `?xy` (conditions) work on these lines too, so pad hits can be random or fill-only. The right-click EFFECT COMMANDS list explains them on a CHOPPAGE track.
* **0.17.1:** **ROLL** is a step FX on the SEQ FX row (RL; RATE is the roll's size). STRETCH steps and the AKAIZE pad share one Akaize setup on the AKAI tab; with a STRETCH step picked, **AKAI >** opens it. A pad held while the FX lane plays another effect now keeps time. **EDIT** (or a double-click on the instrument) opens CHOPPAGE's panel from any page.
* **0.17:** LOAD opens its **DISK** tab, which keeps **8 PLACES** (STORE, then a PLACE key) and lets `↑` / `↓` step through the breaks, playing each one (`Return` loads, `←` goes up a folder). **SEQ** shows hits as letters (K S GS H O, P for perc) and has **N PROB** and **FX PROB** rows: Elektron-style conditions for each step's note and FX (click a cell for the list, right-click for ALWAYS; FILL uses SEQ's **FILL** key). **UNDO** / **REDO** (and `Cmd+Z` / `Cmd+Shift+Z` while it's on screen) take back anything in it. On its FX tab, hold Shift and use the mouse wheel to change a value. ROLL has six MODEs (pitch up or down, velocity up or down, with or without pitch), HALF-TIME has 1/2, 3/4, 2/3, 1/4 and 1/2 TAPE, and the PATTERN dice builds from real break grooves for each STYLE.

## Plug-in instruments (VST3 / AU)

(On a PC: VST3 only.)

Any instrument slot can play one of your instrument plug-ins instead of a sample:

* Pick the instrument, press **LOAD** and the **VST / AU** tab (or right-click the instrument → **LOAD A VST / AU SYNTH...**), and double-click a plug-in in the list — type to search; RESCAN looks again after you install more. (PARAMS → **PLUG-IN / MIDI OUT...** gets there too.) The instrument list shows a note sign in front of the name.
* **EDIT** (or OPEN PLUG-IN WINDOW) opens the plug-in's own window. **CHANGE PLUG-IN...** swaps it. **BACK TO INSTRUMENT** only goes back to the instrument's own page: it never changes it. To make the slot a sample again, load a sample into it or CLEAR it; both ask first, and UNDO brings the synth back.
* **FILTER AND ENVELOPES...** opens the PARAMS page for the plug-in: the same **VOL ENVELOPE**, **FILTER** (low / high / band-pass, cutoff, resonance, KEY) and **FILTER ENVELOPE** as a sample has, on the plug-in's sound. They start with each note the song or your keyboard plays on it (from where they are, so there's no click) and release when its last note ends — use VOL ENVELOPE to give a pad a slow fade-in or a drone a release, or the filter envelope for a pluck on any synth. **BACK TO THE PLUG-IN** returns. The button is lit, and the text next to it says what's on (`VOL ENV + LOW 2.0K`), while any of them is on. (They play with the plug-in as a whole, so with several notes at once they follow the newest one.)
* **EQ** and **FX** on its bottom rows: its own EQ and effects (see Instrument EQ and effects).
* **OUTPUT** picks the mixer strip it plays into. **AUTO** means the track that played its latest note (and for what you play on the keys, the track the cursor is on), so that track's EQ, inserts and sends apply — the same in the song, in RENDER WAV and when you bounce a highlighted part.
* Each instrument is one copy of the plug-in. Notes play with the instrument's VOL, `Cxx` sets the velocity, a new note on a track ends that track's previous note, and note-off, `ECx`, `EDx`, `Nxx`, `Kxx`, `Mxx`, `E9x` and `Rxy` work. Commands that only make sense for samples (offsets, slices, loops, filters and so on) are ignored.
* Pitch commands (`1`, `2`, `3`, `4`, `0`, finetune, `Txx`, `Gxx`) are sent as pitch bend. Set **BEND** to the plug-in's own bend range in semitones (2 by default) so they land in tune.
* **ON** (next to BEND) switches the instrument off and on: while it's off, its notes are silent. To switch it from the pattern, press LEARN next to a knob (`L`, `Q`, `H` or `W`, or LEARN AUTO A / B), then click **ON**: that knob becomes the instrument's `ON/OFF`, with `00` = off and `01`–`FF` = on. It's saved in the song.
* **Chords**: `#xy` on a note's line plays chord slot `xy` from the song's chord table, held (`#01` = slot 01, a minor chord to start with). See **Chords** below. **CHORDS...** (bottom row) opens the chord table.
* A plug-in instrument's own delay is compensated: the samples on its track wait for it.
* Four knobs of the plug-in's own can be learned on its page (**LEARN** next to `L`, `Q`, `H` and `W`). On that instrument's notes, `Lxx`, `Qxx`, `Hxx` and `Wxx` then set those knobs instead of the filters, and `Yxx` makes them glide. `Oxx` sends the mod wheel (MIDI CC 1). The track's AUTO A / B can be learned here too.
* The computer keyboard and a MIDI keyboard play it live, on the pattern, the mixer and its own page — also while the plug-in's own window is in front, so you can play and tweak the sound without clicking back. (Text boxes inside the plug-in still get your typing; Esc and Tab stay with the plug-in.)
* Its settings are saved in the song, changes made on its page are undo steps, and RENDER WAV includes it. If a song uses a plug-in this computer doesn't have, the instrument shows `!NAME`, plays nothing and keeps its settings for when the plug-in is back.

## Chords

A plug-in or MIDI-out instrument plays a whole chord from one note: put **`#xy`** on the note's line and it plays **chord slot `xy`** from the song's **chord table**, held. The note you type is the chord's root: `C-3` with `#01` (slot 01 = MIN) plays C, D#, G. A slot can hold up to 8 notes, below the root as well as above it, and an inversion doesn't play the root at the bottom (`C-3` with MAJ INV 1 plays E, G, C above). The chord ends like a note does: the next note on the track, note-off, `ECx` or `Nxx`. Pitch commands bend the whole chord. On a sample instrument `#xy` plays just the note. `0xy` is the ordinary arpeggio everywhere.

* **Putting a chord in:** right-click the effect cell and click **`#  CHORD`** at the top of the list (it says what it does): `#` goes in and the song's chord list opens straight away — click a chord (or arrows and Enter; type a slot number to jump) and `#xy` is set. Cancel it and the cell keeps `#01` (the first filled slot). Or type `#` (Shift+3, the same key on a UK keyboard where it shows £) and then the slot number.
* **Playing one in:** with EDIT on (or for CAPTURE), play the chord on a MIDI keyboard or the laptop keys. If the notes match a slot in the song's table, they go in as the root note plus `#xy` on one track, and the status line says which (`CHORD MIN7 (#03) ON A-2`).
  * Inversions and spread voicings match their own slots (MAJ INV 1, MIN7 DROP 2...). If no slot has exactly the notes you played, a slot with the same note names in another octave is used, and the status line says the voicing may differ.
  * When two slots have the same notes (C6 and Am7), the one whose root is your lowest note wins, then the one starting on the first key you pressed, then the lower slot.
  * The notes go in as you play them; the moment they make a chord they're rewritten as one, still one undo step. The cursor moves on once for the chord in step entry. The chord's OFF goes on the line where you let go of its last key.
  * `#` goes in the first effect column, or the second if the first already has a command. If both are taken, the notes go in one by one and the status line says so.
  * Only plug-in and MIDI-out instruments (a sample plays just the root). Notes rolled slower than 60 ms stay separate notes. Turn it off with right-click **EDIT** → **DETECT CHORDS**; it's remembered.
* **Changing one:** right-click a `#xy` cell for the chord list. **EDIT CHORDS...** opens the CHORDS page on that slot, **EFFECT COMMANDS...** the usual list. Moving through the list with the arrow keys or the mouse plays each chord on the cell's note with the track's instrument (AUDITION); clicking picks it.
* **Colours in the pattern:** a `#xy` is drawn in its slot's group colour (see below), so chord groups stand out while you write.
* **The CHORDS page** (`Cmd+3`, or **CHORDS...** on the instrument's page): the slots 01–FF on the left, the chord database on the right. Click a slot, then double-click a chord (or Enter) to put it in the slot. The category buttons (MAJOR, MINOR, DOM, SUS, DIM, AUG, OTHER) narrow the list, and typing searches it (`MIN7`, `SUS4`, `DROP 2`, `7B9` for 7♭9; Backspace and Esc clear it). **PLAY** (or Space) plays the chord on `C-3` with the current instrument, **CLEAR SLOT** (Delete) empties a slot (its `#xy` then plays just the note). Right-click a slot for COPY, PASTE, CLEAR, COLOUR, PLAY, RECORD CHORDS and NOTE. Shift+↑/↓ moves through the slots.
* **The slot list** has fixed columns: `#`, NAME (a long name is shortened with `..`) and NOTE, so the notes line up. The selected slot's notes (`+0 +3 +7`), colour and full note are on the line under the lists.
* **AUDITION** (top right, on to start with, remembered): clicking a slot or a chord in the database plays it with the current instrument while you hold the mouse, rooted on **the last key you played** (MIDI keyboard or laptop keys; C of the octave before you've played any). Moving through either list with the arrow keys plays each one briefly.
* **Recording your own chords:** click the slot to start at, press **RECORD CHORD** above the slot list (it stays down), then play chord after chord on a MIDI keyboard or the laptop keys, letting go between them. Each chord goes into the selected slot and the selection moves on to the **next empty slot**, so nothing is written over; the status line counts them. Click RECORD CHORD again (or Esc) to stop. The notes you held become the slot's chord (up to 8; with more, the lowest 8). If they're one of the database's chords it takes that name and root (E G C becomes MAJ INV 1, so typing `C-3` with it plays your E G C); anything else is called USER and is measured from your lowest note. One note on its own isn't a chord and is ignored. While recording, the MIDI keyboard doesn't write into the pattern, and the laptop keys don't type into the search. Each chord is an undo step.
* **Notes on slots:** **double-click a slot's NOTE column** (or right-click → NOTE...) and type a note of your own right there, up to 24 characters, such as `VERSE PROG 1`; Enter keeps it, Esc doesn't. It shows in the slot list's NOTE column, in the chord list over the pattern and in the help line for a `#xy`, and it stays with the slot when you change its chord. Notes are saved in the song and in the global set.
* **Colour groups:** pick several slots by dragging down the list, Shift+click (a range) or Cmd+click (one at a time), then **COLOUR** (or right-click → COLOUR...) and one of 8 colours (RED, ORANGE, YELLOW, GREEN, CYAN, BLUE, PURPLE, PINK) or NONE. The colour shows as a stripe left of the slot number, in the chord list over the pattern, and on the `#xy` in the pattern itself. COPY, PASTE and CLEAR work on all the picked slots. Colours are saved in the song and in the global set.
* **The database**: 116 chord types — major, minor, dominant, suspended, diminished, augmented and more, from the tonal music library's list (which comes from Wikibooks' complete list of chord patterns) — each as written (ROOT), in every inversion (INV 1, INV 2...), as DROP 2 and DROP 3 voicings for four-note chords and OPEN for triads: 638 voicings. The flat sign is drawn as ♭ (MIN7♭5).
* **Each song has its own table**, saved in the song. **The global set** is the table every new song (and every MOD or old song without a table) starts with; it's kept on this computer. Changing a song's chords doesn't change the global set, and changing the global set doesn't change any song — so a saved song always plays its own chords, whatever the global set is now.
* **THIS SONG / GLOBAL SET** (top right) picks which table you're editing. **SAVE AS GLOBAL SET** makes the song's table the global set (it asks first); **USE GLOBAL SET** gives the song the global set (undo takes it back). Slots marked `*` differ between the two, and the line under the lists says how the song's chords compare with the global set.
* Loading a song tells you how its chords compare with the global set (for example `SLOTS 05 1F DIFFER FROM THE GLOBAL SET`); it plays its own either way.
* Older songs are converted when they load, so they sound the same: v0.13 songs' chords (`0xy` on an instrument that had CHORD on) become `#xy`; v0.11 songs' interval chords (`0xy` = x and y semitones up) each get a slot with the same notes, as `#xy`.
* Changes to the song's table are undo steps.

## MIDI out (hardware)

An instrument slot can play your hardware — the MPC, a microKORG, an NTS-1 — over MIDI instead of a sample:

* Pick the instrument, press **LOAD** and the **MIDI OUT** tab (or right-click the instrument → **MIDI OUT TO HARDWARE...**), and double-click a MIDI output in the list (RESCAN looks again after you plug one in). The instrument takes the device's name and shows a note sign in the list. EDIT (or PARAMS) opens its page again.
* **CHANNEL** (1–16) and **BEND** (the hardware's pitch bend range, so pitch commands land in tune).
* It plays exactly like a plug-in instrument: note on/off, `Cxx` velocity, a new note ends the track's previous one, pitch commands as pitch bend, `Oxx` the mod wheel, and `E9x`, `ECx`, `EDx`, `Nxx`, `Kxx`, `Mxx` and `Rxy` work. Chords (`#xy`) and **ON** work as above. The computer keyboard and a MIDI keyboard play it live.
* **KNOB L / Q / H / W**: the CC each one sends (74, 71, 73 and 10 to start with). `Lxx`, `Qxx`, `Hxx`, `Wxx` on its notes send them (`00`–`FF` → 0–127), and `Yxx` glides them. **LEARN CC** takes the CC number from the next knob you turn on a MIDI controller. Each knob's **SEND** bar sends that CC straight away; with REC AUTO it's recorded, and LEARN AUTO A / B can learn it (or the ON button) for the track's `V` / `J`.
* **DELAY** (−50 to +200 ms) lines the hardware up with the audio: positive values send the MIDI later; negative values make all the audio later instead (through the delay compensation).
* **SEND MIDI CLOCK**: sends 24-a-beat MIDI clock plus start / stop / continue and song position to that device, following BPM and SPD changes (4 lines = a beat), so the MPC One / microKORG 2 / NTS-1 follow the song. If two instruments use one device, only the first sends the clock.
* Messages are timed from the audio and sent by the device's own thread at the moment the audio is heard.
* STOP sends note-offs for everything sounding plus All Notes Off on its channels. **PANIC** on its page (or STOP while already stopped) does that for every MIDI output.
* All its settings are saved in the song and changes are undo steps. If the device isn't connected, the instrument shows `!NAME`, sends nothing and keeps its settings; CHANGE DEVICE... and the same device again reconnects it.

### GEAR: a synth's controls by name

**GEAR: NONE** (under CHANGE DEVICE...) says what synth is on the other end: **MICROKORG 2**, **NTS-1 MKII**, **NTS-1 MKII + ROLLERS** (the NTS-1 with your Rollers oscillator loaded), **DREADBOX ARTEMIS**, **ACCESS VIRUS TI**, **DREADBOX TYPHON**, **KORG M1 / M1R (SINGLE)** or **(DOUBLE)**, or **ROLAND JV-1080** (and the AKAI S1000 / S950 editors, below). Then:
* The knobs get that synth's usual four (microKORG 2: FILTER CUTOFF, RESONANCE, FILTER EG INTENSITY, AMP EG RELEASE; NTS-1: CUTOFF, RESONANCE, OSC A, OSC B; with Rollers: CUTOFF, BLEND, DETUNE, PITCH DROP; Artemis: LPF CUTOFF, RESONANCE, EG AMOUNT, VCA RELEASE; Virus: FILTER 1 CUTOFF, RESONANCE, EG AMOUNT, OSC 1 SHAPE). Click a knob's name to pick another: a part (FILTER, AMP EG, DELAY…), then the control, each shown with what it sends. **A CC NUMBER INSTEAD** goes back to a number (and LEARN CC).
* Each control is sent the way that synth wants it: the microKORG 2's CCs, the NTS-1's 14-bit CC pairs (finer steps), its TYPE switches on the values Korg lists, and Rollers' own controls (SUB SHAPE, PITCH DROP, DROP TIME, VOICES, DRIFT RATE, DRIVE, CRUNCH, MODE) as NRPNs. On the NTS-1 switch on **MIDI RX SHORT MESSAGE** (and **MIDI NRPN** for Rollers) in its global settings; on the Artemis, **CC IN**; on the Virus, its MIDI CONTROL **PAGE A** to **CONTROLLER DATA**. The Virus's switches (filter modes, waves, LFO shapes, chorus type) go as their position, so 1/8 is the first filter mode.
* **ALL CONTROLS...** shows every control of the synth, a page per part, as bars that send as you move them — for sound design from the tracker. (What you send isn't saved: the synth keeps it.)
* **Every control can be automated:** the AUTOMATION panel's list has all of the GEAR's controls by name (as `I03 FILTER: CUTOFF` and so on), so a lane drawn on any of them sends it to the synth as the block plays — sweeps, steps, the lot. Only changes are sent (a slow sweep doesn't flood the MIDI cable). The knobs' four also work from the pattern (`LXX`, `QXX`, `HXX`, `WXX`).
* **Dreadbox Typhon:** its CC list for firmware 3 (the numbers changed from firmware 1): oscillators, both filters, both envelopes, the three effects, the three modulators (their parameters, where they go and the custom slots), the sequencer's length, division, probability and swing. Set **MIDI CC: ENABLED** in its menu.
* **Korg M1 / M1R:** Korg's own PARAMETER CHANGE messages (System Exclusive) — oscillators, pitch EGs, VDF (filter) and VDA (amp) with their envelopes, velocity and key tracking, both MGs, aftertouch, joystick, effect types. A **SINGLE** program and a **DOUBLE** one number their pages differently, so pick the one that matches the program (DOUBLE adds OSC 2 and its VDF 2 / VDA 2). The M1 must be in **EDIT PROGRAM**, its global channel this instrument's CHANNEL, and System Exclusive enabled in its MIDI filter.
* **Roland JV-1080:** Roland's DT1 messages to the patch being played (the temporary patch): the patch's level, pan, portamento, EFX, chorus and reverb; filter, both envelopes, pitch, LFOs, level and pan on all four tones at once; and each tone on its own (on/off, wave, cutoff, resonance, level, pan, coarse tune). It must be in PATCH mode with its unit number 17 (the default) and System Exclusive reception on.
* **Behringer TD-3:** its filter, envelope and accent knobs are analog with no MIDI control, so there's no GEAR page for it — it plays from the pattern as a MIDI-out instrument (notes, and its own accent and slide).
* The numbers come from the makers' own documents (the microKORG 2 Owner's Manual's MIDI chart, the NTS-1 mkII MIDI Implementation, the Artemis Product Manual v1.20, the Typhon manual for firmware 3, the M1's System Exclusive tables, the JV-1080's parameter address map); the Virus TI's are its **PAGE A** (about 90 controls: oscillators, mixer, both filters, envelopes, LFOs, unison, chorus, delay, reverb), from the midi.guide chart, since Access's manuals leave the list to their website. Its PAGE B and C controls (sent as poly pressure and SysEx) aren't in yet. Units loaded into the microKORG 2 (oscillators and effects) have no MIDI messages in Korg's chart, so they're set on the synth. Rollers on the NTS-1 is untested on hardware: if a control lands wrong, that's worth reporting.
* RENDER WAV writes its voltages into their own files (see CV out below).

### AKAI S1000 EDITOR

**GEAR: AKAI S1000** on a MIDI-out instrument, then **S1000 EDITOR...**, edits the sampler itself over System Exclusive:
* Connect both ways: this instrument's MIDI output to the S1000's MIDI IN, and the S1000's MIDI OUT to a MIDI input switched on in Settings. The S1000's exclusive channel (its MIDI page) must be this instrument's **CHANNEL** minus one (CHANNEL 1 = exclusive channel 0, the S1000's default).
* **GET PROGRAMS** asks the S1000 what's in its memory; **PROGRAM:** picks one, and its settings and every keygroup are read.
* **PROGRAM** edits the program's own settings, by part: PROGRAM (loudness, polyphony, priority, stereo level, pan, output), RANGE (play range, octave shift, tune), MODULATION (velocity, key and pressure to loudness, bend range...), LFO, LFO KEYS, PAN LFO, VOICES (crossfade, coherence, reassign, soft pedal).
* **KEYGROUP** (with **KG** for which one) edits a keygroup: KEYS (range, tune, velocity crossfade, attack hold), FILTER (cutoff and what moves it), AMP ENV and FILTER ENV (with their velocity and key modifiers, and env to pitch), and its four velocity **ZONES** (velocity range, tune, loudness, filter, pan, PLAY mode; the line at the top names the zone's sample).
* A change goes to the S1000 at once. The S1000 only takes whole blocks, so the program's (or keygroup's) block is sent back - at most every 80 ms while you drag. Nothing is saved on the S1000's disk: save there as usual.
* If nothing comes back it says **NO ANSWER**: check the two cables, the MIDI input in Settings and the exclusive channel.
* The layout comes from Akai's S1000 MIDI Exclusive Communication document (as transcribed for the lakai project).

### AKAI S950 EDITOR

**GEAR: AKAI S950**, then **S950 EDITOR...**, does the same for an S950 (or an S900: the S950 speaks its protocol, from Akai's "MIDI System Exclusive Data Format for S900"):
* Connect both ways, as for the S1000. Its MIDI channel (the S950's MIDI page) must match this instrument's **CHANNEL**.
* **GET PROGRAMS** reads the S950's catalogue (its programs; GET A SAMPLE... lists its samples); **PROGRAM:** reads that program and all its keygroups in one go.
* **PROGRAM** has the program's own settings (KEY TILT, POSITIONAL XFADE). **KEYGROUP** (with **KG**) has KEYS (range, velocity switch, MIDI channel offset, transpose on/off, one shot), AMP ENV, VELOCITY (to attack, release, loudness, filter; release velocity from note-off or note-on), FILTER (key track, envelope amount and its ADSR), PITCH WARP, LFO (rate, depth, delay, aftertouch, mod wheel, desync), CROSSFADE, and the SOFT and LOUD samples' tune, filter and loudness. The line at the top names the keygroup's soft and loud samples.
* The S950 only takes a program whole, so every change sends the program and all its keygroups (at most every 150 ms while you drag) - and, as Akai's document says, the program it receives becomes the selected one. Save on the S950 as usual.

### Samples over MIDI (S950 and S1000)

Both editors have **SEND A SAMPLE...** and **GET A SAMPLE...** (under GET PROGRAMS), to move sounds between this song and the sampler without re-sampling the audio:

* **SEND A SAMPLE...** lists this song's samples, each with how long it'll take, and sends the one you pick to the sampler as a **new** sample, with its name, rate and loop (a ping-pong loop as alternating on the S950). Stereo samples are mixed to mono; above 48 kHz a sample is brought down to 44.1 kHz first. If the sampler already has a sample with that name, the new one gets `-2` (and so on) on the end, so nothing is replaced.
* **GET A SAMPLE...** lists the sampler's samples; the one you pick comes into **the first free instrument** here (no sample, not a synth or MIDI out) with its name, rate and loop. Undo takes it out again.
* **It's slow - that's MIDI.** MIDI moves about 3,000 bytes a second, so a second of 44.1 kHz sound takes roughly 45 seconds to the S1000 and 30 to the S950. The info line counts it up; **STOP** stops it.
* **The S950** (and S900) speaks Akai's sample dump from before the MIDI standard, in 12 bits: the whole sample goes as one message, then its name and loop. Its reception of that is switched on for you first (Akai's 'SECRE' message). While a sample comes from the S950, answers (ACKs) go back every 40 ms in case it waits for them.
* **The S1000** takes the sample's header first (it makes the sample), then the sound as standard MIDI sample dump packets in 16 bits; each packet waits for the S1000's answer, and one it says was damaged is sent again. If no answers come at all, it carries on without them, at MIDI's pace.
* Connect both ways, as for the editors. The formats come from Akai's own documents (the S900's System Exclusive format, and the S1000's as transcribed for lakai) and the MIDI Sample Dump Standard; this hasn't been tried on a real S950 or S1000 yet, so if a transfer goes wrong, say what the sampler showed.

## CV out to a modular (ES-9)

With a **DC-coupled** audio interface — an Expert Sleepers **ES-9** or anything that can put out steady voltages — Paula's Revenge plays and clocks a Eurorack modular, like Ableton's CV Tools.

* **Setting up:** choose the interface in Audio/MIDI Settings. With more than 2 outputs the app switches them all on (up to 16), in order, so "output 5" in the app is the interface's output 5. Outputs **1–2 are the music**; CV goes on **3–16**. (Keep all its outputs and inputs on in Audio/MIDI Settings, or the numbers move.) Ordinary interfaces block DC: CV won't work through them.
* **A CV OUT instrument:** **LOAD** → the **CV OUT** tab (it asks first), or right-click the instrument → **CV OUT TO A MODULAR...** (or PARAMS → PLUG-IN / MIDI OUT...). Its page sets **PITCH OUT** (1 V / octave, `C-3` = 0 V), **GATE OUT**, **VEL OUT** (velocity / `Cxx` as 0 V to the gate level) and **MOD OUT** (the `Lxx` knob as a voltage), **FULL SCALE** (the volts the interface puts out at full level; 10 V for the ES-9), **GATE** (the gate's level), **OCTAVE** and **BEND** (the range pitch commands bend over).
* Notes in the pattern (and the computer keys or a MIDI keyboard on its page) play the modular: mono, the newest note wins, a released key goes back to one still held (legato), and a new note while the gate is open closes it for 2 ms so envelopes start again. `OFF` closes the gate; slides, vibrato and chords' root bend the pitch CV. It plays in step with the song, sample by sample.
* **TUNER and AUTO-TUNE:** set **INPUT** to the interface input the oscillator comes back on. **TUNER** holds `C-3`'s voltage with the gate open and shows the pitch it hears (note, cents, a needle): tune the oscillator to a C. **AUTO-TUNE** then steps the pitch CV from −2.5 V to +2.5 V, measures the pitch at each step (about 10 seconds; leave the oscillator alone) and makes a **map**: from then on every note is sent at the voltage that plays it in tune, even on an oscillator that isn't exactly 1 V / octave (or the interface's own scaling). The page shows how far each measured point is from 1 V / octave. The map is saved in the song with the instrument (and copied with it); **MAP...** loads a map AUTO-TUNE made before (each is kept on this computer under the instrument's name, so name the CV OUT instrument after the synth — `MOOG`, `PLAITS` — before AUTO-TUNE), or CLEAR MAP goes back to plain 1 V / octave.
* **CV SOURCES...** (on the page; saved in the song): up to 8 voltages of the song's own, each on an output:
  * **CLOCK** — pulses while playing (PULSES/BEAT: 4 = 16ths, 24 = 24 ppqn), **RESET** — a pulse as play starts, **RUN** — high while playing (all at LEVEL);
  * **LFO** — sine, triangle, saw, square or random, BEATS a cycle in step with the song, DEPTH and CENTRE;
  * **ENVELOPE** — attack, decay, sustain, release (ms), started by each note on its TRACK and released by OFF, up to PEAK;
  * **KNOB** — a track's `Vxx` (AUTO A) or `Jxx` (AUTO B) from the pattern as a voltage between BOTTOM and TOP (`Yxx` glides it) — automation for the modular.
  * **FULL SCALE** at the top is the interface's (10 V for the ES-9).
  * **CV DELAY** (beside it, −100 to +100 ms): lines the modular up with the music. Positive: the voltages go later. Negative: the music on outputs 1–2 goes later instead — for a modular you hear back through the interface's inputs, which arrives late. Saved in the song.
* **RENDER WAV** writes the CV too: one 32-bit float WAV per output the song uses, next to the render (or in the stems folder) — `song CV OUT 3.wav`, `song CV OUT 4.wav`… — the same length as the audio, 1.0 = the interface's full scale. Play them back out of the ES-9 from a DAW and the modular plays the song.
* **Safety:** the voltages are clamped to the interface's range; STOP closes every gate and drops RUN, and STOP twice (panic) also releases a tuner or AUTO-TUNE voltage.

## Credits

Paula's measured behaviour and filters come from Henryk Richter's *Amiga Paula vs. System Theory*; the band-limited steps follow OpenMPT's Paula emulation and Antti S. Lankila's work. The chord database's chord types come from the [tonal](https://github.com/tonaljs/tonal) music library (MIT licence, see `third_party/tonal`), whose list comes from Wikibooks' *Complete List of Chord Patterns*. Stems use [Demucs v4](https://github.com/facebookresearch/demucs) (MIT, Meta AI Research), converted to ONNX after [demucs.onnx](https://github.com/sevagh/demucs.onnx), and [ONNX Runtime](https://onnxruntime.ai) (MIT, Microsoft). MP3 decoding is [minimp3](https://github.com/lieff/minimp3) (CC0, see `third_party/minimp3`); MP3 files are made by [LAME](https://lame.sourceforge.io) 4.1 (GNU Library GPL version 2, a separate program, see `third_party/lame`), AAC the computer's own decoder (Apple AudioToolbox / Microsoft Media Foundation); the radio stations come from the [Radio Browser](https://www.radio-browser.info) community directory. The voicings are worked out from them by `Tests/tools/make_chord_db.py`.

## Files

* `.prv` — Paula's Revenge song with samples (compressed); every older `.prv` still loads. A song saved by a newer version may not open in an older one.
* `Resources/icon.svg` — the app icon (a 90s monitor showing tracker rows); `icon_small.svg` is the simplified version used at 16–32 px.
* `.mod` — load 4/6/8/16-channel MODs (M.K., xCHN, xxCH, 15-sample SoundTracker). SAVE MOD writes `M.K.` when only tracks 1–4 have anything in them, `8CHN` up to track 8, `16CH` when tracks 9–16 are used (64 lines per block, 31 instruments, 128 KB per sample — anything beyond that is reported in the status line).
* MED / OctaMED — `MMD0` and `MMD1` modules import with their blocks, sequence, samples, names and finetune. Synth/hybrid instruments and MED-only commands aren't supported; tempos of old 8-channel-mode songs are converted as closely as possible.

## Building

Release builds can be signed and notarised automatically: see [docs/SIGNING.md](docs/SIGNING.md) for the certificates and the GitHub secrets.

Actions does this on every push to `main`. Locally:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/prv_engine_test
```

The tracker engine (`Source/engine`) is plain C++ with no JUCE dependency; `Tests/EngineTest.cpp` checks rendering, pitch, MOD round-trips, MED import and loader robustness.
