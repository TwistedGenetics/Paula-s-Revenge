# PW.4 - Mac-only owner-testing build: report (23 Dec 2026)

Owner-authorised 23 Dec 2026 (docs/tasks/PW4_AUTH_MOD_V4_CONTINUATION_2026-12-23.md): one Mac-only run carrying CP21, the AUTO gate corrections, PW-WP1, PW-WP2 and the song-jump thread-safety correction. This is an owner-testing build. **PW.3 (run 51194705217) stays the fallback.**

## The build

| | |
|---|---|
| Version | **1.01.0-beta.3.1-pw.4** |
| Run | 51349989728 - https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/51349989728 |
| Branch / commit | `integration/pw-cp21-mac`, 5dc9cdc (label only) on pw/programme e27a714 (code a2d90c3) |
| Artifacts | `TwistedTracker-macOS-DMG` (59.7 MB), `TwistedTracker-macOS`, `engine-tests-macos`, `native-gui-macos`. These are on the run's page; I couldn't download or open them from here (the proxy refuses artifact downloads) |

## Native results (macOS, GitHub-hosted)

| Gate | Result |
|---|---|
| Build, sign, app starts, package, disk image | passed |
| Engine tests (`ctest -L engine`) | **19 / 19** |
| Lock profile | **13 / 13** |
| Native GUI checks (ui2_test) | **FAILED: 1943 / 1946.** The three failures are one check - item 29's "0.0 DB to start" on POLAR 1024 x 700, POLAR 1440 x 940 and MUTATOR - because on the Mac an instrument's OUT at 0 dB **reads "-0.0 DB"** (NEW-066). The value stored is exactly 0 dB. Display only |

**Cause (NEW-066):** the OUT slider maps 0 dB to 60 / 72 and back. Apple's compiler fuses the multiply-add and gets about -0.000002 dB, and `juce::String (x, 1)` writes that as "-0.0". Linux reproduces the formatting.

**Corrected on pw/programme (a352de9):** OUT, the mixer faders' dB text and the automation panel's fader dB now read anything within 0.05 dB of zero as 0.0. The check now prints what it saw, and it judges the Mac's value directly, with a planted control. Linux ui2_test 1935 / 1935. **Not in this DMG.**

## Linux results for the same source (before the run)

- ctest 41 / 41
- heritage 152 / 152 unchanged (largest difference 0)
- ui2_test 1935 / 1935
- TSan: the song-jump threads test is clean, and the planted race is reported

Evidence: `evidence/pw4_2026-12-23/`.

## Owner decision needed

The DMG fails a mandatory gate (cosmetic), so it is not distributed without the owner's word. Options:

- **A.** Use the PW.4 DMG as it is. Everything else passed; OUT shows "-0.0 DB" at unity.
- **B.** One more Mac-only run from pw/programme 65c3f91 with the correction (`integration/pw-cp21-mac-2`, label pw.4, about 55 min; pw.3 reported 0 billable minutes). PW.3 stays the fallback.

## Incremental owner checklist (what's new since pw.3)

CP21's walkthrough (PW_OWNER_WALKTHROUGH_CP21.md) covers items 28 MONO / POLY, 29 OUT, 41 instrument SOLO, 57 REPLACE - KEEP SETTINGS and 32 AUTO envelopes. Then:

| # | What's new | Test | Expected |
|---|---|---|---|
| A1 | AUTO gate corrections | One ENV on AUTO 01; play the same key on 01 and 02, let go | 01's envelope releases; nothing stays stuck |
| W1 | Keyboard focus (38) | On the BREAK page press the arrows, Delete, Insert | BREAK reacts; the pattern behind doesn't change |
| W2 | Instrument lane (23) | Cursor in an instrument number, Shift+Down a few lines | Only the two digits are highlighted (outlined) |
| W3 | Step instruments (49) | With the lane highlighted, press Down / Up | The numbers go +1 / -1, stop at 01, and the list follows |
| W4 | CHANGE INSTRUMENT (23) | Right-click the lane, choose CHANGE INSTRUMENT..., pick one | Every highlighted note plays it; one Cmd+Z undoes it |
| W5 | Transpose (49) | Highlight notes and press Cmd+Up; then right-click, choose TRANSPOSE..., pick +7 | The notes move; their instruments stay |
| W6 | Clone several (42) | Highlight 3 positions in the sequence, press CLONE IN PLACE | Each gets its own new block; the song sounds the same |
| W7 | FILL ALTERNATE (48) | Put C40 on a hi-hat's first hit and C20 on the next, highlight, then FILL... > FX1: ALTERNATE ... ON THE NOTES | Every other hit alternates C40 / C20 |
| W8 | FILL FADE (48) | Put C10 at the top and C40 lower down, then FILL... > FX1: FADE ... ON THE NOTES | The hits between rise in steps |
| J1 | Song jump (16 + 50) | Play the song, click a later position | The arranger rings it with NEXT; when the block ends, the song goes on from there |
| J2 | Called off | Click the same position again before the block ends | The ring goes; the song carries on |
| J3 | NOW | Right-click a position while playing, choose JUMP TO THIS POSITION NOW | It plays from its top at the next line |
| J4 | Section name | Click a section's name at the top of the arranger while playing | That section's first position plays next |
| J5 | Click setting | Right-click a position, choose A CLICK WHILE THE SONG PLAYS..., then ONLY SELECTS IT | Clicks don't jump (as before) |
| J6 | Rapid clicks | While playing, click several positions quickly, last one held | Only the last clicked position plays next; no glitch or wrong jump |
| N1 | OUT display (NEW-066; only with option B) | Open an instrument's VOLUME module | OUT reads 0.0 DB, not -0.0 DB |

## Owner studio testing (23 Dec 2026)

PW.4 (`1.01.0-beta.3.1-pw.4`): **36 PASS, 2 FAIL**, 0 skipped, 0 untested; modulation excluded. Full owner feedback and the correction
requirements C01-C11: `docs/tasks/PW4_OWNER_FEEDBACK_C01_C11_2026-12-23.md`.
- **Test 14 FAILED - replace a sample:** the normal loading workflow must offer keeping or clearing the instrument's settings (C06, PB-020).
- **Test 36 FAILED - keyboard focus:** Up / Down do nothing on the BLOCK page; Delete does nothing on the INSTRUMENT page (C11, PB-021).
- Also reported: C01 dropouts and double hits in older, larger projects (PB-016 / PB-017), C02 keyboard audition latency at 256 samples
  (PB-018), C03 volume zipper noise (PB-019), C04 MONITOR (PF-058), C05 the instrument list's volume as OUT (PF-059), C07 non-contiguous
  cloning (PF-060), C08 FX entry cursor advance (PF-061), C09 FX column Shift selection (PF-062), C10 SELECT ALL MATCHING FX COMMANDS (PF-063).
- NEW-066 (`a352de9`) goes into the next consolidated build (not duplicated); NEW-065 stays with its heritage decision; NEW-064 joins C01.
- PW.3 and PW.4 are both kept as fallbacks. No packaging run without the owner's authorisation.

## Known, not in this build

- NEW-065: 8CH GRIT's shared Paula-channel crunch lets about -36 dB of a muted (or routed and muted) track reach the output through its partner track. Heritage behaviour; decision options a / b / c.
- The remaining roadmap items (43 of 52 implemented).
- Modulation V4 is in progress on `pw/mod-v4` (not in PW.4).
