# PW.13 - the manual, the roadmap, and the owner's PW.12 observations (30 December 2026)

Briefs, in docs/tasks: PW13_CONTINUOUS_DEVELOPMENT_2026-12-29.md, PW13_ADDITIONAL_FEEDBACK_2026-12-29.md, PW13_OWNER_DECISIONS_2026-12-30.md. Branch `pw/pw13`. **Tested on Linux; the Mac: s8.** Nothing is closed without Jamie's confirmation.

## 1. In short
- PW.12: **17 PASS, 0 FAIL**, recorded.
- The Drum Lab's delay in existing projects: found and corrected. Rolls of 2-16 hits that can fade. Lanes in the scheme's track colours. The logo's name moves too.
- The manual is written: in HELP, and as three PDFs.
- Roadmap: 170 of the 172 entries still wanted are implemented; 72 are formally accepted by Jamie.
- **New, 30 Dec:** EXPORT MP3, and FOLLOW SONG GROOVE in the Drum Lab (s6). No decision is open.

## 2. Drum Lab latency (PB-046)
**Cause: delay compensation, in three places. No timing offset was used to hide it.** Measured with an effect 4,000 samples (83 ms) late, anywhere in the song:

| | PW.12 | Now |
|---|---|---|
| A drum tried out, or PLAY, song stopped | 4,000 samples late: it went through the selected track, which waits for the song's slowest effect | At once |
| PLAY on the page while the song plays | Began on the next **line**, so its bar wasn't the song's bar | Joins at the song's own place in the bar |
| The same with DIRECT AUDITION, or the selected track muted | 4,000 samples **ahead** | In time |
| The step marker | Showed the step being worked out: 4,000 samples and the sound card ahead of the sound | The step that is heard |
| The pattern's note on a track | In time | In time (150 random songs with late effects on tracks, groups, returns, instruments, lanes and the master; the Drum Lab there from the start, and added while it plays) |

- Not found: a note of the pattern on a track coming late. If Jamie still hears that, his song and a diagnostics report are needed.
- **Limits.** A late effect on the **master**, or on the Drum Lab itself, is still waited for: the sound goes through it. When a drum goes straight out past a wait (over 5 ms), it has its track's level but not its track's effects. In a song without late effects nothing changes.

## 3. The other observations
| | Now | Checked |
|---|---|---|
| Rolls (PF-083) | 2-16 hits over 1, 2, 3, 4, 6, 8, 12 or 16 steps; FLAT, FADE UP, FADE DOWN; START VEL, END VEL; every hit drawn where it falls, as tall as it is loud | 120 combinations: every hit struck, within 2 samples of its place, at its level. Played, bounced, copied to another bar and written out alike |
| ... to the tracker | Written when each hit has its own line. Several fading hits in one line: refused, with the reason. No hit is dropped | |
| ... old songs | Same sound, same file. Only a song with a new roll needs PW.13 (`DLB3`, level 47) | |
| Lane colours (PB-047) | Lane n has track n's colour from the scheme, as the mixer. The eight fixed colours are gone; Original POLAR is unchanged | Pixels, a scheme with 16 colours |
| Logo (PF-084) | The band runs through TWISTED TRACKER. Same letters, place and setting | At rest and off: no pixel differs |

## 4. The manual (PF-024)
- **HELP (F1):** 26 chapters with 65 pictures of the app, then the whole reference. Offline, search as you type, A- / A+, a light page (or the scheme's).
- **PDFs** in docs/manual: [manual](../manual/Twisted-Tracker-Manual.pdf) (112 pages), [keyboard guide](../manual/Twisted-Tracker-Keys.pdf), [FX commands](../manual/Twisted-Tracker-FX-Commands.pdf). Sample pages: 4 (first break), 12 (typing a beat), 74-76 (rolls, GROOVE), 84 (MP3).
- **One source.** The 58 commands and 147 shortcuts are read from the app itself; a test fails when the manual and the app disagree.
- It found faults, now corrected: PHRASES and VISUALS had squashed or covered keys (PB-043); some command examples couldn't be entered (PB-044).
- Left: Jamie's reading; the pictures once more at the release candidate.
- `build.yml`'s release step names the new PDFs (a routine correction; 5 lines, no other change):
```
-  cp docs/manual/Paulas-Revenge-{Manual,Keys,Addendum}.pdf dist/
+  cp docs/manual/Twisted-Tracker-{Manual,Keys,FX-Commands}.pdf dist/     (and the same names in the release's list and text)
```

## 5. Performance and reliability
RELIABILITY_BETA2.md, "PW.13". A heavy song uses 28 % of one core here with no late block. The time is spread evenly: **no rewrite is justified.** One real fault: the first GRANULAR froze the window for a third of a second (PB-045, corrected). The shared lock (PR-AUD-001) stays open as a design risk with no fault pointing at it.

## 6. The owner's decisions of 30 December, carried out
**MP3 (PF-020).** Menu > Export MP3...: 320 kbps first, then 256, 192, 128, and VBR (V0). It starts in the EXPORTS folder, runs while he works, has a STOP, and is the master bus without MONITOR. WAV and stems are the same bytes as before.
- LAME 4.1 is a separate program inside the app. Nothing to install. Its licence, whole source and build files are in the app. Compliance, point by point: PF_020_MP3_LICENSING_REVIEW.md. As built: PF_020_MP3_IMPLEMENTATION_SPEC.md s9.
- Each MP3 is read back (length, rate, every frame's bitrate) before it takes its place. STOP, a missing or failing encoder and a disk that refuses all leave the old file as it was.
- Not on Windows yet. Not known until Jamie tries it: whether macOS lets the encoder in a downloaded, un-notarised app run at once. If not, the app says so, and INSTALL.txt has the one line that allows it.

**FOLLOW SONG GROOVE (PF-085).** A key in the Drum Lab's top box. Off in every song until pressed; saved per song (`DLGR`, level 47, only when on).
- On, each step is where a tracker note on its line would be: sample for sample the same as the drums on tracks, in every GROOVE and at any buffer size. A step with its own DELAY keeps that. Bounce, stems and export agree.
- TO TRACKER refuses one thing: a roll on a line the groove moves, because the song's GROOVE can't move a roll's hits that way. It says so.

**Found on the way (NEW-105).** A tracker note made late by GROOVE or `Mxx` lost its `Cxx` and played at full volume. Right in new songs. **A saved song keeps its sound** until he corrects it: right-click SONG, the same switch as PW.11's. A corrected song needs PW.13 (`NVOL`).

## 7. Research
- **Exact modulation** (`pw/pw10-modtiming-study`, `344cb73`, never in the app): a group's volume, sends and balance, a return's volume and balance and the master's volume now move at the same moment at any buffer size (0.000000 apart; today up to 0.37). Left: track pan and an instrument's own volume, pan, filter and envelopes
  are worked out before the modulators run and take effect one buffer later. Making those exact means changing that order: a decision for review, not a patch.
- **OctaMED (PF-023):** the PAL mixing rates are settled (15,625 / 28,604 Hz). Which tracks pair and the rounding are open; DSP-Lab next. Nothing built, nothing claimed.

## 8. The studio build
STUDIO_BUILD_HERE

## 9. Checks on Linux
| | Result |
|---|---|
| Whole interface test (`ui2_test`) | 2381 / 2381 |
| Engine, file and project tests, g++ (`ctest`) | 49 / 49. `engine.drumlabfile` was NOT RUN in the first pass (its program hadn't been built) and the two file tests had old programs: all three were built and run again, passed |
| The same with Clang and FMA, as Apple's compiler works (`ctest -L engine`) | 25 / 25, the same three again |
| 300 random songs, before and after | the same, bit for bit |
| On a Mac | **NOT RUN** |

One test was changed because the app changed: `pw12Lab` picks OVER 4 STEPS from a longer list. `StandaloneApp.cpp` was only checked for syntax here: the app itself is first built whole on the Mac.
