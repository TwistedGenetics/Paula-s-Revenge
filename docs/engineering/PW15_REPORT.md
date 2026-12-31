# PW.15: owner corrections, on the way to a release candidate
30 December 2026 · `pw/pw15` from `pw/pw14` (`ad295ac`) · 1.01.0-beta.3.1-pw.15 · Brief: docs/tasks/PW15_OWNER_CORRECTIONS_2026-12-30.md. Checked on Linux; one Mac studio build (s7), authorised by Jamie before ChatGPT's review.

## 0. PW.14 in the studio (`cd074f5`, M2 Max, POLAR)
1 PASS, 0 FAIL, 8 UNTESTED. Test 09, 8CH GRIT with a muted group: **owner accepted** (NEW-065). Tests 01 to 08 are untested and stay on the list. Test 08 brought the bass clicks (s1). PB-008: no time chosen, not approved; off everywhere, CLEAN only.

## 1. The two audio faults
### Sampled bass clicks in the sequencer (PB-048)
**Cause, measured, two faults:**
- **NEW-113.** On a track, a new note took over the last note's voice and cut it dead, whatever its amp release. Keys have a voice each, and are released. That is why the same bass was clean from the keys.
- **NEW-114, found by the same measurement.** With stepped playback (every Amiga model, and CLEAN with it on) the end of every release clicked, from the keys too. The band-limited steps are made before the envelope, so the last one came out at full level after it.

| Sharpest bend at a note change (looped bass) | Before | Now | The sound's own |
|---|---|---|---|
| CLEAN | -21 dB | -51 | -58 |
| A500 | -34 | -60 | -67 |
| S950 | -26 | -51 | -53 |
| CLEAN, stepped, end of a release, from the keys | -20 | -48 | |

**Correction: NOTE RELEASE, one setting per project.** POLY: the old note goes into its own amp release under the new one, through its own filter. MONO: it gives way over 5 ms. It uses PB-008's existing tail voices; no second engine.
- The new note is, sample for sample, what it is alone: checked with offsets, slices, EDx, Mxx, GROOVE, rolls, filters and another instrument taking over.
- At most 6 releases on a track, 72 voices in all; nothing allocated; every release ends; STOP and another project end them.
- OFF, ECx, slides, E9x, rolls: unchanged. A sound without an amp envelope is still cut: that is what anti-click is for.
- Built-in synths and AU / VST already get a note-off, then a note-on, from tracks as from keys: nothing to correct.

**Compatibility, for your attention: on in new projects, off in every saved one**, which plays as it did. Jamie turns it on in his bass project: right-click SONG, or POLY. A song that uses it needs PW.15 (level 49, chunk `RELS`); PW.14 refuses it rather than play it differently.

### Delay kept after changing projects (PB-049, NEW-110)
**Cause of what could be shown:** the mixer works out the delay compensation only while it runs. A project with one sample has nothing for it to do, so the last project's figure stayed: up to 27,000 samples in the tests. The play line, the meters, the key latency and the Drum Lab's audition go by it. Quitting cleared it. The tracks' delay lines also kept the last project's sound, which was heard in the new one. Taking the last plug-in off in one project left the figure too.
**Correction:** nothing is kept across NEW, LOAD or an exchange of project; with the mixer at rest the delay is 0. Needed compensation is untouched.
**Not proven:** in every case measured, before the correction too, the note itself left the engine on time (6 places for late effects, 4 kinds of new project, keys and pattern; real hosted test plug-ins with NEW, LOAD and three times back and forth). So what Jamie *heard* late may be this figure seen against the sound, or something only his Mac or his plug-ins show. If it is still there, the TIMING AND LATENCY page will tell where.
**NEW-109 is not related:** that is how long the window waits before it opens a song.

## 2. The rest
| | What was wrong | Now |
|---|---|---|
| **Logo** (PB-050, NEW-111) | macOS colours text letter by letter through a mask. The space between the words has no shape, so no mask, and the colour filled the box | The letters are one shape. Checked on the Mac in the studio build (s7) |
| **Save question** (PB-051, NEW-112) | After a restart the app knew the file's name but not what it had saved, so the first save took its own file for another computer's | The open project never asks. If something else did change the file, that version is kept aside first and the status line says so. A taken name: OVERWRITE, RENAME / SAVE AS, CANCEL |
| **LOAD** (PF-086) | | Jamie's approved picture (31 Dec, docs/design/approved-load-screen-2026-12-31): NEW SONG, BROWSE FILES, RECENT SONGS with when each was last opened, CANCEL, OPEN SONG. Missing ones said. Also: opening a project never asked about unsaved changes, only NEW did. Now every way does; NEW still asks when everything is saved, too |
| **PHRASES** (PG-047), **navigation** (PG-048) | | As the brief says, the same on every page at three window sizes |
| **NEW-014** | No song files from earlier builds to test against | Files written by PW.8, 9, 11, 12, 13 and 14 themselves, read and written again to the byte. v1 to v36 are left |
| Anti-click with a written fade (E3x, EFx) | The old sound went into two tails, twice as loud for a moment | One |

Pictures: docs/engineering/evidence/pw15/. The "before" of the logo is Jamie's own; it doesn't happen on Linux.

## 3. For ChatGPT's review
1. `Player.cpp`: `releaseUnder`, `releaseSlot`, `startRelease`, `endTails`; the last band-limited step's envelope.
2. `Mixer.cpp` `resetExcept`, `restLatency`; `Player::forgetLines`; `DelayLine::forget`.
3. NOTE RELEASE off in saved songs: the right default?
4. `PluginEditor.cpp` `startSaving`: keeping the other version aside instead of asking.

CHOPPAGE's own code wasn't changed. The question came from Paula's save, also with CHOPPAGE's page open.

## 4. Limits
- On a Mac, SAVE AS uses the Mac's save window, which asks in its own words about a taken name. Paula's question comes where that window can't have asked. Asking twice would be worse.
- LOAD uses the app's own lettering, which is narrower than the picture's.
- A Drum Lab lane still cuts its own last hit, and rolls and E9x still restart a sound without a release: as before.
- A sound with a long release, on a track with more than six notes inside it: the quietest release ends early, over 5 ms.

## 5. Tests (Linux)
| | |
|---|---|
| Whole interface test, on the final code | 2384 of 2384 |
| Engine, format, hosting, project and export suites (GCC) | 52 of 52, the 152 heritage renders among them |
| Clang with FMA, as Apple's compiler does | 28 of 28 |
| 300 random old songs, engine before and after | The same bits |
| Changed and layout-heavy sections on displays 681 and 743 high | 105 of 105 at each |
| `engine.pw15`, new | 10 of 10. Against PW.14's mixer and player its delay check fails, as it should |

The first whole run failed one check: `Cmd+N` no longer asked when everything was saved. That was mine, and it asks again.

## 6. Where things stand
185 entries in the feedback register. Of 180 wanted, 178 implemented, 74 accepted by Jamie, 104 waiting for his word. Left: PB-008 (his ears), PF-023 (DSP-Lab). By a whole Mac test: everything up to PW.9. PW.10 to 14 by their own sections only. **PW.15 by its own sections too.**

**The four PW.8 lines, separately** (they unlock removing the old skins' code; they don't hold this up): mixer strips line up (PG-044) · DRAW's grid, SNAP and bends (PF-069) · Help > Keyboard Shortcuts (PF-070) · double-click an empty insert (PG-045).

## 7. The studio build
Authorised by Jamie, 31 December 2026, 01:46 (docs/tasks/PW15_STUDIO_BUILD_2026-12-31.md), **before ChatGPT's review: an owner-testing build, not a reviewed one.** One run, delivered. PW.14's short route: Apple Silicon, no preflight, no whole native test. Never merged; not a validated release.
- **Run 52887198344**, 28 minutes, commit `e017146` (source `pw/pw15` `cb141f8`). [The disk image](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/52887198344/artifacts/18299181951); GitHub keeps it until 31 March 2027. `TwistedTracker-macOS.dmg`, 43,828,170 bytes, SHA-256 `32094cedf7667def623aaf35e0278a92dab443b0b9647c6f1f5e360f7549070f`.
- **Passed on the Mac:** 7 of 7 interface sections (`pw15Pages` with the logo, `pw15Projects`, PW.14's two, projects and saving, the Drum Lab, HELP); 6 of 6 engine suites, `engine.pw15` among them; project files; signature; start-up from the disk image; its MP3 encoder. NEW-109's check, which failed in PW.14's build, passes.
- **NOT RUN on a Mac:** the whole interface test and the rest of the engine tests. The disk image wasn't opened by Claude: it can't be downloaded from here.
- The workflow's changes for this build: names, the PW.15 sections and suite, and two more faults that stop it (saving; songs of earlier builds). Rehearsed on Linux with a planted fault.

**Next:** Jamie's PW15_OWNER_CHECKLIST.md, and ChatGPT's review of s3. Evidence: evidence/pw15/native_run_52887198344.txt.
