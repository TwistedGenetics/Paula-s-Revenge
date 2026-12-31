# PW.14: release-candidate preparation
30 December 2026 · `pw/pw14` from `pw/pw13` · 1.01.0-beta.3.1-pw.14 · Brief: docs/tasks/PW14_RELEASE_CANDIDATE_PREPARATION_2026-12-30.md. Checked on Linux; one Mac studio build (s9).

## 0. After ChatGPT's review (30 December, `8e9278a`)
Its findings: docs/tasks/PW14_INDEPENDENT_REVIEW_2026-12-30.md. This section is what to review now.

| Finding | What was done | Proof |
|---|---|---|
| **2. NEW-108, export against live** | Every export (WAV, MP3, stems, range, bounce, preview, archive, Drum Lab) is made in buffers of the sound card's own size, read when the export starts. At another sample rate, as long in time. No sound card yet this session: 1024, and RENDER WAV says so | `engine.pw14`: **the WAV is what is heard to within 24 bits**, at buffers of 64 to 2048 and at 44.1 and 48 kHz; automation, 28 modulation banks, synths, plug-in stand-ins, nested groups, returns, and a plug-in 3000 samples late |
| **3A. Missing breaks in an export** | Each break is asked for by itself: not found, can't be read, still loading, or another file in its place. **Nothing is written until the list has been seen**: SHOW ME, EXPORT ANYWAY - INCOMPLETE, or NOT NOW. (Collect All & Save doesn't ask: it makes the archive and says in its result what the mixdown and stems are without) RENDER WAV now does the same for plug-ins that didn't load, which it left out without a word | `pw14Breaks`: the files, the messages and the sound itself, for each reason |
| **3B. Saving while a break is relinked** | Confirmed: the old path was saved. Now the new path and the song's own chops are in a save from that moment. A file that can't be read isn't used, and everything stays as it was | `pw14Breaks`, saved in the same instant |
| Found on the way | A file of the same name standing in for a missing break was saved as the song's own, its chops cut to that file's length. Now the song keeps its own until KEEP THIS ONE. And a save while another break loaded held the new file with the last one's chops | `pw14Breaks` |
| **1. PB-008 anti-click** | The song's own setting: right-click SONG, OFF / 1 MS / 2 MS. **OFF in every song, new ones too, until Jamie approves it by ear in the studio**; then one constant (`kAntiClickInNewSongs`) turns 1 ms on for new songs. CLEAN only. Left out above 96 kHz with the setting kept, and the menu says so. The browser's player follows it. Before another song takes its place, everything fades over 5 ms | `engine.pw14`: s3 |
| **4. NEW-065, 8CH GRIT** | **Approved by Jamie: corrected in new songs; off in every saved one, with the choice in the same menu.** It goes by the levels being played, not by where a fader is set | `engine.pw14`, 17 routings: a track heard anywhere plays the same bits; one shut all the way leaves nothing in its partner |
| **5. Old skins** | Waiting for Jamie's four lines | |

**What NEW-108 doesn't do:** exports aren't independent of the buffer. Change the sound card's buffer and moving sounds shift a little, in the song and its exports alike. Songs exported before will export slightly differently if they have automation or modulation. A free-running LFO effect starts wherever it is. Exact timing stays with the study branch.

**One new song level, 48** (chunk `PLAY`): a song with anti-click on, or with the corrected GRIT and a track that can be shut (a muted group, a fader down, automation of one). Any other new song keeps the choice as an optional note that PW.13 passes over: it still opens there and sounds the same.

Jamie's decisions: docs/tasks/PW14_OWNER_DECISIONS_2026-12-30.md.

**ChatGPT's second look (`1d50227`): approved, one finding, corrected.** `Song::gritCanMatter()` left out the modulation banks. Now a route to a track's or group's fader counts wherever it lives: the old modulators, the mixer's bank, a track's, a group's or an instrument's. Such a song asks for PW.14 and an earlier build refuses it. `engine.pw14` checks all five places at both kinds of fader, written and read back.
To be exact: no song played differently because of it. The correction goes by faders that are shut or automated, not by one that modulation takes to nothing for a moment, so there both versions still sound the same. The file now errs on the safe side.

**For ChatGPT:** `Session.h` / `Session.cpp` again (third_party/choppage/PAULA-NOTES.md lists every change); the 5 ms fade before a song change, for which the window waits up to 80 ms.

## 1. Corrected
| | What was wrong | Now |
|---|---|---|
| **NEW-106, high** | **CHOPPAGE was silent in every export**: RENDER WAV, stems, MP3, the archive's preview, bounces | The export waits for the breaks, up to 30 s, and names any it had to leave out |
| **NEW-107, high** | A song saved while a break was missing, or still loading, lost that break's chops, patterns and memories | They stay in the song word for word. Chops lost by an earlier save can't come back |
| **NEW-079** | A missing break was silence, unexplained | CHOPPAGE's page names it, with FIND IT... and USE THE ONE FOUND |
| Drum Lab direct audition | Skips the track's effects; nothing on the page said so | It says so while it applies. A test proves that trying a drum changes neither the song nor its export |
| Drum Lab marker index | Bounded forwards | Bounded both ways, with a check at the first and last sample and beyond both |
| Help and tips | Two tips named DETACH / ATTACH, which are gone. Three Drum Lab keys were missing. README still described the old instrument panels | Corrected; manual and PDFs made again |

**For ChatGPT's review:** NEW-106 and NEW-107 changed CHOPPAGE's `Session.cpp` and `Session.h`, which are protected. A song whose breaks are all present plays as before.
**PB-046:** nothing new from Jamie yet.

## 2. What still blocks a release
1. The whole native test hasn't run since PW.9. Studio builds run only their own checks. Intel isn't in them.
2. PW.13 and PW.14 used in the studio, the anti-click approved or left off for 1.0.
3. Jamie's largest project on his own Mac with DIAGNOSTIC open (PR-AUD-001).
4. Freeze, then the last pictures and the manual.

The same list with whose it is and the hours: ROADMAP.md. 97 finished features wait only for Jamie's word: ACCEPTANCE_REGISTER.md.

## 3. PB-008, the anti-click
**Offered per song, off** (s0). The review package is PB_008_REVIEW_PACKAGE.md, with 25 listening files.
- Clicks where a note is cut are gone, 26 to 28 dB down on bass. New notes' attacks are untouched, and the Amiga and Akai machines play the same bits.
- The price: up to 2.9 dB more at the loudest moment when drums land on a sub. 1 ms gives less than 2 ms.
- Since the review, measured in `engine.pw14`: drums that nothing cuts and the five Amiga and Akai machines play the same bits. 22.05 to 96 kHz pass. No fade is cut short with a note on all 16 tracks every 10 ms and keys besides, or a key every 8 samples. Nothing is allocated. A full-scale mix stays under full scale.
- **Left: Jamie's ears, during studio acceptance.** Then the constant for new songs.

## 4. Audio reliability, measured
| | Result (Linux, 48 kHz / 256) |
|---|---|
| A large song played while notes, UNDO, instruments, effects, routing, SAVE and OPEN happen | 1 late buffer in 18,619, with nothing being done; no silent buffer; no lock wait recorded |
| Longest hold of the window | 29.6 ms, by SAVE |
| Studio song, 16 tracks and 43 effects | 29 % of a core; 34 % with 28 modulation banks; no allocation on the audio thread |
| Soak, 12 minutes with edits and autosaves | No failure, bad number or lock wait. 36 late buffers in 270,006, and 52 when repeated idle. They come at different places each time, and a fixed calculation beside them slows too: this virtual machine, as far as Linux can show. His Mac has to confirm it (RELIABILITY_BETA2.md) |
| Changing latency, compensation, AU / VST hosting | The existing engine and processor tests: s5 |

**NEW-108, found here: an export isn't always what you hear.** Exports work in buffers of 1024 samples, playing in your sound card's. Without moving controls they are the same. With automation or synths at 256 the difference is 33 to 35 dB under the song; with 28 modulation banks only 5 dB under, so audibly different. At 1024 or more they match.
**Corrected after the review: s0.** These figures are the fault.

**NEW-065, 8CH GRIT through a closed group:** -48 dB. Corrected in new songs, a choice in others: s0. Songs in which every track is heard play the same bits.

PR-AUD-001 stays outstanding. Nothing measured asks for a new architecture.

## 5. Compatibility and tests
| | Linux |
|---|---|
| Whole interface test, on the final code | 2384 of 2384 |
| Engine, format, hosting, project and export suites (GCC) | 51 of 51, the 152 heritage renders among them |
| Clang with FMA, as Apple's compiler does | 27 of 27 |
| 300 random old songs, engine before and after | The same bits |
| The changed and layout-heavy sections on displays 681 and 743 high | 46 of 46 at each height; after Jamie's decisions, the help and PW.14's own again: 4 of 4 |

PW.14 opens every earlier song unchanged. PW.13 opens PW.14's songs, but not those that need level 48 (s0).

## 6. The old skins
**Pending.** The archive is complete: 13 instruments pictured, 8 source files identical to `0e20fec`. The other condition, PW.8's studio acceptance, was never recorded. Four features need Jamie's word; they are first in ACCEPTANCE_REGISTER.md. Then 4 to 6 h. It doesn't hold a release: nothing of the old skins can be reached.

## 7. Research, kept apart
| | Evidence | Recommendation |
|---|---|---|
| Exact modulation timing (`pw/pw10-modtiming-study`) | Group, send, return and master moves are exact at any buffer size. Track pan and an instrument's own volume, pan, filter and envelopes are still one buffer late | After 1.0. It changes the order the engine works in and how songs sound, so a choice per song. It would also settle NEW-108 fully |
| PF-023 OctaMED | PAL rates settled: 15,625 and 28,604 Hz. Which tracks pair, and the rounding, are open | DSP-Lab first. Claim nothing until then |
| PF-009 shared MUTATOR core | Nothing new; it belongs with the MUTATOR work | Not for 1.0 |

Per-track grids stay withdrawn.

## 8. Roadmap
ROADMAP.md, "The way to a release candidate": 171 of 173 wanted features implemented, 74 accepted, 97 waiting for Jamie's word. Left: PB-008, and PF-023 with DSP-Lab.

## 9. The studio build
Authorised by Jamie, 30 December 2026, 20:03; one run, delivered. PW.13's short route, unchanged: Apple Silicon, no preflight, no whole native test, no retry. Never merged; not a validated release.
- **Run 52833317472**, 26 minutes, commit `cd074f5` (source `pw/pw14` `2f0e76d`). [The disk image](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/52833317472/artifacts/18275723392); GitHub keeps it until 30 March 2027. `TwistedTracker-macOS.dmg`, 42,469,866 bytes, SHA-256 `f4a33d017cc641a73ec228a98f351fbe53c339e7107543a1db1462889657b427`.
- **Passed on the Mac:** exports against live sound, anti-click, 8CH GRIT, the Drum Lab, note timing, MP3 and first notes (engine, 5 of 5); project files, 3 of 3; installers; 5 of 6 interface sections: CHOPPAGE's breaks, projects and archives, the Drum Lab, EXPORT MP3, HELP; signature; start-up from the disk image; its MP3 encoder.
- **Not passed: 1 check in the sixth section** (`pw14Choices`), so the image's READ ME says so. **A small fault in the app, NEW-109:** with anti-click on, CLEAN, and no sound card running, opening another song takes up to about half a second longer. Nothing is heard or lost. Corrected in the source after the build; in the next one.
- NOT RUN on a Mac: the whole interface test and the rest of the engine tests. The disk image wasn't opened by Claude: it can't be downloaded from here.

A release needs the full route besides: preflight, the whole native test, universal build: about 1.5 to 2 hours, plus whatever it finds.

## 10. Studio checklist
PW14_OWNER_CHECKLIST.md: nine lines, only what changed.
