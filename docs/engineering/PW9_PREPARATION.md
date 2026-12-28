# PW.9: preparation and research notes (28 Dec 2026)

Nothing on this page changes the app. One section for each item the brief asks to prepare.

## 1. Modulation timing that doesn't depend on the block size (brief s7)
**What is known** (MOD_V4_D_PACKAGE_REPORT.md s3, MIXER_TRANSITIONS.md):
- Modulators that move each other already step on a fixed grid of 32 samples (NEW-061), so their values are the same whatever the block size.
- What a modulator does to a level or a knob is still worked out once a block and glided across it. A SQUARE LFO therefore turns over at a slightly different place at a
  different buffer size, by up to one block: 10.7 ms at 512 samples, 1.3 ms at 64.

**Why it isn't simply changed:** every song with modulation would sound slightly different. The rule is that such a change is chosen song by song.

**Smallest correction (proposal, not built):** the player already splits a block for the mixer at 512 samples. A song switch, EXACT MODULATION, would make it split at 32 for songs
that have the switch on and use modulation. No new DSP: the same code runs on smaller pieces. New songs would have it on; older ones off until the owner turns it on.
- Cost to measure first: the mixer's overhead at 32 samples. If it is more than a few percent, step only the destinations.
- File: one bit in a required chunk, only for songs that have it on.
- Tests: `modbuffers` and `modv4dsp` with the switch on must be bit-identical over every partition; with it off, bit-identical to now.
- Estimate: 5 hours with measurements. **Needs ChatGPT's review: it is a DSP timing change.**

## 2. OctaMED playback models (PF-023)
Still blocked, for the same two reasons as before: DSP-Lab has not validated the candidates, and the historical points in OCTAMED_AUTHENTIC_PLAYBACK_REVIEW.md s3 are open. No research
was repeated and nothing was switched on. Next step, outside this repository: DSP-Lab's verdict on the two volume candidates (PAL preferred). When it comes: two models added at the END
of the AUDIO list, all 152 heritage renders unchanged, new reference renders for the two.

## 3. MP3 export (PF-020)
Specification and licence review are written (PF_020_MP3_IMPLEMENTATION_SPEC.md, PF_020_MP3_LICENSING_REVIEW.md). The only thing missing is the owner's agreement to ship LAME, an LGPL
program, beside the app with its notices. No dependency was added.

## 4. Clicks and reliability (PB-008, PR-AUD-001)
Automatic anti-click stays off and unchanged. PW.9 uses the same tail code for the *written* fades (PF-007), which gives it its first production use without changing a song that has no fade.
Useful for PB-008's review: 300 random songs are bit-identical to PW.8's engine, and 16 tracks each with a note every 40 ms under a 400 ms fade are the same in every block size.

## 5. Removing the retired skins' code (brief s6): the plan, not done
Waits for PW.8's studio acceptance. Then, in this order, each step its own commit:
1. Check the archive against the code (docs/design/legacy-instruments, commit `0e20fec`).
2. Remove `Theme::retiredSkins`, `allowedSkin` and the skins' menus and tables (Widgets.h / .cpp, PluginEditor.cpp, EditorPolarR2.cpp). Keep `SkinId`'s numbers: old settings and songs hold them, and they open as POLAR.
3. Remove each page's branches for the other looks, page by page, with POLAR's 20 page pictures at two sizes compared pixel by pixel after each.
4. Remove the instruments' HERITAGE panels last, only after step 1.
5. Remove the tests that turn the old skins on, and say so in the report: the number of checks goes down.

Not touched: every synth, effect, audio model and file format; CHOPPAGE; the shared MUTATOR DSP. Estimate: 8 to 10 hours. Gain: a smaller app, a faster build, fewer tests that no longer say anything.

## 6. Animated genome logo (item 25)
- Where: the mark left of TWISTED TRACKER, `EditorModern.cpp`, drawn as four lines inside the window's cached background.
- Proposal: the mark keeps its shape. A slow band of colour, taken from the track colours, moves along its two strands, about eight seconds a cycle.
- Setting: DISPLAY & APPEARANCE > **Animated Logo**, off to begin with. It never moves when the Mac's Reduce Motion is on, when the window is minimised or covered, or while recording.
- Cost: only the mark's 20 x 14 points are redrawn, 15 times a second. The mark has to come out of the cached background first. Nothing on the audio thread.
- Proof: paint time with it on and off, no repaint at all with it off, original colours pixel for pixel when off. Estimate: 3 hours. It fits any later package.

## 7. Twisted Drum Lab (item 34)
A proof of concept to try: docs/design/production-workflow/PW10_drum_lab/poc/Twisted_Drum_Lab_POLAR_POC.html (open it in a browser; its drums are synthesised, no samples).

**What it shows:** 16 lanes, 8 patterns of 2, 4 or 8 bars, velocity by dragging a step, pitch, roll, delay and one tracker command a step, mute and solo, a lane's sample and controls, patterns
started from keys 1 to 8 at once / at the next bar / at the pattern's end, and both exports with the "it doesn't fit" case.

**Proposed workflow**
1. It is an instrument. A note C-3 to G-3 on a tracker track starts pattern 1 to 8; OFF or STOP stops it.
2. Each lane is an ordinary sample instrument kept inside it, so PARAMS, effects and modulation are the ones that exist. No second sound engine.
3. EXPORT TO TRACKER writes one track and one instrument for each lane in use, so hits at the same moment all survive. It never writes over anything. If there isn't room it says so first.
4. AS AUDIO goes through BOUNCE.

**Architecture and cost (first estimate)**
- The steps are stored as cells, so the tracker's player plays them, as it plays PHRASES now. A lane needs a voice of its own: 16 more voices only while a Drum Lab plays.
- File: a required v43 chunk, only in songs that have one.
- Work: about 40 to 50 hours in three packages: engine and file; the page; export and bounce.

**Decisions for Jamie after trying it:** is this the workflow; should FL-style "one lane, one mixer channel" routing be there from the start; are there steps shorter than a sixteenth?
