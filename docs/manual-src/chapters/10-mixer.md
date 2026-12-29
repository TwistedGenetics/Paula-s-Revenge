# The mixer

Press **MIXER**, or `Cmd+2`. The note keys still play the picked instrument, so you can set levels while you play.

![The mixer](m_mixer)
@ 4 WIDE | How many tracks to see. **<** and **>** move along.
@ COMPACT | **COMPACT**, **FULL** (all eight inserts) or **FADERS** (big faders).
@ 108,340 | **EQ** for this track.
@ 200,366 | **Inserts.** Click one to open it. Double-click an empty one to load an effect.
@ 60,502 | **A** and **B**: how much goes to the two shared effects. Drag sideways.
@ 170,528 | **PAN.** Double-click for AUTO.
@ 60,580 | **G1 to G8** send the track into a group.
@ 106,656 | **The fader.** Double-click for 0 dB. `Shift` for fine moves.
@ 846,292 | **SEND A** and **SEND B**: the shared effects.
@ 1254,292 | **MASTER.** Everything goes through here.

## How the sound flows

![The signal path](diagram:signal)

Read it from left to right. Knowing the order answers most mixing questions. For example: the fader is **after** the inserts, so turning a track down doesn't change how hard it hits its compressor.

## Sends: one reverb for everything

A send is a copy of the track, sent to a shared effect.

1. Drag **A** on the pad's strip to about 60%.
2. Open SEND A's first insert. It holds a reverb.
3. Now add a little **A** to the stab too. Both share one space.

**POST** means the send follows the track's fader. **PRE** means it doesn't.

![SEND A's reverb](m_effect crop=0,146,1440,419 w=1)

**From the pattern:** `!xy` throws one hit into the echo on SEND B. `%xy` throws one into the reverb on SEND A.

## Groups (subgroups)

Send several tracks into one group and you can treat them as one: one fader, one compressor, one EQ.

1. On each drum track, press **G1**.
2. Press **GROUPS** in the navigation row.
3. Right-click the group's name to rename it.

![Groups](m_groups)

A track goes to one place: a group, or the master. Press the lit **G** key again to send it back to the master.

## EQ

![A track's EQ](m_eq)
@ 800,250 | Double-click the graph to add a point. Up to eight.
@ 542,292 | Drag it: sideways for frequency, up and down for gain. The wheel changes its width.
@ A / B | Two versions to compare: **A** and **B**.
@ SPECTRUM | The sound itself, drawn behind the curve.

Right-click a point for its type: bell, shelf, high-pass or low-pass.

## Ducking: the bass dips under the kick (sidechain)

![DUCK](m_duck crop=0,175,1440,725 w=1)
@ DUCK | Opens the panel.
@ 120,790 | **TRIGGERS**: the tracks that push. Here, the break.
@ ALL THE OTHERS | **DUCKED**: the tracks that dip. Here, the sub, the reese and the pad.
@ 24,850 | **DEPTH** and **RELEASE**: how far, and how fast it comes back.

Start with a small depth and a release of about 150 ms. You should feel it more than hear it.

## LOW-END CHECK

Press **LOW-END CHECK** and play the song. It listens to the master and says in plain words whether the bass is mono, whether there is too much or too little sub, whether the low mids are muddy, and whether anything clips. It is a guide, not a rule.

## The effects

| Kind | Effects |
|---|---|
| Reverb | VAST, SPACE, ROOMS, SPRING, REVERB |
| Echo | TAPE ECHO, DUB DELAY, BBD DELAY, MULTI-TAP, GRAIN DELAY, DELAY |
| Movement | ENSEMBLE, DIMENSION, CHORUS, FLANGER, PHASER, ROTARY, TREMOLO, FREQ SHIFTER |
| Dirt | PHAT CRUSHER, DRIVE |
| Shape | COMPRESSOR, FILTER, AUTO-FILTER, MORPH FILTER |

Every effect has **PRESETS...**. The app's **Reference: Mixer** chapter explains each control.
