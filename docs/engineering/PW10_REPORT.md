# PW.10: consolidated report (28 Dec 2026)

Brief: docs/tasks/PW10_CONTINUED_DEVELOPMENT_2026-12-28.md. From `40f49d7` on `pw/pw10`. Linux only; no Mac run was started. PW.9's studio build (`8492a9e`) is untouched.

## 1. What is done

| Item | State | Where |
|---|---|---|
| 25, animated logo | **In the app**, off by default | `pw/pw10` |
| NEW-100, a delay reading past its memory | **Corrected in the app** | `pw/pw10`, `e5c82cc` |
| 27, a track's own grid | Engine, file format and tests written; playable prototype of the interface. **Not in the app** | `pw/pw10-grid-study`, docs/design/production-workflow/PW10_track_grid/poc/ |
| EXACT MODULATION | Measured. **Not in the app** | `pw/pw10-modtiming-study` |
| 34, Twisted Drum Lab | The prototype given to Jamie again; nothing built | docs/design/production-workflow/PW10_drum_lab/poc/ |

## 2. Decisions wanted
**Jamie**
1. The track grid: does the prototype look and work right? Rows as now, 25 % or 50 % taller? Enlarge the line you are on?
2. The Drum Lab: is this the workflow?

**ChatGPT**
1. The grid's timing and chunk (section 4).
2. EXACT MODULATION: which way, if any (section 5).

## 3. In the app
**Animated Logo** (☰ > DISPLAY & APPEARANCE). A slow band of the scheme's own colours moves along the mark's two strands, 8 seconds a passage. The mark keeps its shape and place.
- Off to begin with. Then nothing is shown, painted or timed beyond one comparison 15 times a second.
- It rests while a sample or chords are recorded, while EDIT is on and the song plays, and when the window is minimised or covered. With the Mac's Reduce Motion it is the still mark.
- Nothing on the audio thread. Off again, the page is pixel for pixel as before. ui2_test `pw10Logo`. Picture: evidence/pw10/animated_logo.png.
- Reduce Motion and "covered" are asked of macOS: written, not yet compiled or run on a Mac.

**NEW-100.** While checking the grid, one of the 300 comparison songs played differently after other songs than alone. DELAY could read one sample past the end of its buffer; so could CHORUS and six synths' own effects. What
that gives is whatever lies there: nothing, a click, or at worst a delay that goes dead. The fault is old. Now that one case reads the right sample. 299 songs are bit for bit as before; the 300th is the same every time. All 300
ran under the memory checks with nothing found.

## 4. A track's own grid (study)
Option B as reviewed: the song's clock stays the only one. A track of a block can have 3 lines in the time of 2, 3 in 4, or 4 in 3. Tests/GridTest.cpp:

| Checked | Result |
|---|---|
| 15,480 starts: three rates, ratios and tempos, 40 passes | Never more than one sample from the arithmetic; nothing adds up |
| Audio in pieces of 1 to 2048 samples | Bit for bit the same |
| The other tracks beside it | Bit for bit unchanged |
| Its notes on the song's own lines | Bit for bit an ordinary track's |
| Tempo change in a block, EEx, Dxx, E6x, a block cut inside a group, STOP, Mxx, EDx, LAYER, OFF, a cloned block | As worked out |
| 300 songs without a grid | Bit for bit as before (but for NEW-100's) |
| File | Read back the same; a song without one byte for byte as before; every damaged or cut chunk refused |
| The app as it is now, given such a song | Refuses it: needs a newer version (LGRD) |
| SAVE MOD | Refuses until told to go without the grids |

**Differences from the review:** a line's length counts the tempo, SPD and line delay written on that line, so a grid follows EEx too. EDx counts from the track's own line.

**Left for the integration, after approval, about 12 to 16 hours:** the pattern editor, undo and copy / paste, TRIPLETS shut out there, phrases (none planned), the choice at SAVE MOD, HELP, and the copy of the older file at the
first save. That copy's rule is ready in `songLevel`; the save itself isn't joined to it yet.

**In the prototype:** the grid key on each track's heading; cells drawn where they sound; what happens to notes when the grid changes (keep the times, keep the lines, start empty); F, B and D refused between song lines; three choices at
SAVE MOD; the difference from TRIPLETS, which stays.

## 5. EXACT MODULATION, measured
A studio song (16 tracks, 16 modulated instruments, stand-ins for hosted plug-ins) at 48 kHz / 256, share of one core on this machine:

| Pieces of | Without modulation | With it | Added | Same sound at 64, 128, 256, 512 | At uneven buffers |
|---|---|---|---|---|---|
| As now | 29.7 % | 34.8 % | | No | No |
| 128 | 30.1 % | 36.3 % | 1.5 | No | No |
| 64 | 30.9 % | 38.7 % | 3.9 | Yes | No |
| 32 | 32.2 % | 42.2 % | 7.4 | Yes | Nearly |

- **The preparation notes were wrong on one point:** cutting at 32 does not give the same bits at every buffer size. With uneven buffers a piece is cut short and a glide with it.
- Real plug-ins would be called eight times as often. That cost isn't measured here, and some plug-ins handle short buffers badly.
- **A practical finding:** exports work in 512 samples, whatever the device uses. A hard-edged modulation can therefore sit up to about 10 ms elsewhere in an export than was heard.

**Recommendation:** don't cut the whole engine up. Step only the destinations (levels, sends, pan, EQ, built-in effects) on the song's own 32-sample grid and leave hosted plug-ins at the full buffer. Opt-in for each song, as proposed.
A smaller first step: render exports at the device's buffer size. Neither is built.

## 6. Owner feedback still open
Serum AU presets, mixer and master metering, BLOCK Up / Down, instrument replacement and navigation, colour schemes in daily use. No PW.9 studio result has reached this session; nothing was changed again.

## 7. Roadmap left
Of the 52 Production Workflow items: **27** (approval, then integration), **34** (approval, then about 40 to 50 hours), **25** (done here, owner's confirmation). Deferred as before: MP3 (licence), OctaMED models (DSP-Lab), automatic
anti-click, audio architecture reliability, shared DSP, the illustrated manual and searchable help, removing the retired skins' code.

## 8. Tests (Linux)
| Check on `pw/pw10` | Result |
|---|---|
| Interface suite, once, at the end | 2368 / 2368 |
| Engine, file and project suites | 30 / 30, heritage 152 / 152 among them |
| Engine suites with Clang and FMA, as Apple's compiler works | 21 / 21 |
| 300 songs against PW.9's engine | 299 bit for bit; the other is NEW-100 |
| 300 songs under the memory checks | Nothing found |
| Grid study, its own tests, on its branch | 4 / 4 groups |

## 9. Limits
- Nothing here has run on a Mac, among it the two small macOS questions the logo asks.
- NEW-099's test correction from PW.9 has not run on a Mac either.
- The grid study has no editor: only tests make such a track.

## 10. The next studio build
`pw/pw10` can be built now, but it would hold only the logo and NEW-100. **Better: one build with the grid in it, once it is approved, and with whatever PW.9's studio test brings.** Not requested yet.

## 11. Jamie's checklist, for that build

| # | Do this | You should get |
|---|---|---|
| 1 | ☰ > DISPLAY & APPEARANCE > Animated Logo | Colour drifts slowly along the mark; it rests while you record |
| 2 | Turn on Reduce Motion in the Mac's settings | The logo stands still |
| 3 | A song of yours with DELAY or CHORUS, by ear | As before |
