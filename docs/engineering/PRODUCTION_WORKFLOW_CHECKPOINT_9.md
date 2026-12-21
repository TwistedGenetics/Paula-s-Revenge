# Paula's Revenge - Production Workflow Programme, Checkpoint 9

21 Dec 2026, continuing the CP7 review's mixer sequence (docs/tasks/PW_CP7_INDEPENDENT_REVIEW.md) after Checkpoint 8.
**Linux only - nothing here is native validation. No GitHub Actions build; nothing merged to main; TASK.md untouched; the deferred
appearance programme untouched; POLAR the only interface target.**

## Summary - mixer stages 3, 4 and 5 (decisions 2 and 4)
- **Stage 3 - destinations in the mixer, legacy default.** Every track has one destination (`MixerSettings::trackDest`: the master
  or one of 8 groups). A song whose tracks all go to the master runs the mixer's **unchanged code path** (the routing branch is taken
  only when a track is routed and the routing is valid). The plan is worked out each block on the audio thread from the song's
  settings with fixed-size arrays (`MixRouting.h`: order, depth) - no allocation, no lock, nothing freed, so no hand-over is needed
  yet; the prototype's publisher (RoutingGraph.h) stays for when the plan carries per-node delays (stage 11).
- **Stage 4 - bit-identical legacy playback, proven against the code before the change:** a mixer-heavy render (EQ, track inserts,
  pre / post sends, returns with REVERB and DELAY, a master COMPRESSOR, DUCK, balance, faders) was hashed with the mixer at `324e54b`
  before any routing code existed; after stages 3-5 the hash is the same (judged on Linux x86-64 GCC only - NOT JUDGED elsewhere,
  NEW-052). On every machine: the same song with all 8 groups set up (names, levels, sends, nesting) but no track routed renders
  identically. The 152 heritage renders are unchanged (ctest).
- **Stage 5 - groups and the GROUPS page.** 8 groups, each a mixer channel: fader, balance, MUTE, SEND A / B (pre / post), a meter,
  one destination (the master or another group - **nested**; a group into itself or a loop is **refused with the reason** where it is
  made, and a file holding one is refused as damaged - never changed silently). A group is processed after every group feeding it.
  Groups have no inserts yet (stage 6), so they add no latency and the tracks' delay compensation holds at every merge.
  **Saved** in a REQUIRED v43 chunk **ROUT** only when routing or a group is used (a named group with nothing routed is kept too);
  other songs are written exactly as before. **GROUPS page** (POLAR, big text): the 8 strips and TRACK DESTINATIONS; opened by a GROUPS
  key in the mixer's header and from the command list; every change one undo step; the first save in the new format keeps the older
  file (CP8's checked backup: "(before groups)").

Screenshots (`docs/design/production-workflow/PW05_mixer_subgroups/poc/groups/`): the mixer before / after (the GROUPS key) and the
GROUPS page while playing, each at 1440 x 940 and 2560 x 1440.

## 1. Branch and commits
`pw/programme`, after `324e54b` (Checkpoint 8): the CP9 code commit and this `[skip ci]` documentation commit.

## 2. Tests (Linux)
- EngineTest `PRV_ONLY=routinglegacy` (also in the default run): the legacy hash `3c4c1b36663f5659` equal to the mixer before the
  work; groups set up but unrouted: identical; routed, within float rounding of the same sound made without groups: a track through a
  unity group (3e-8), a group at -6 dB = the track 6 dB lower (4.5e-8), nested -6 / -6 dB = -12 dB (4.5e-8), a muted group (0), a group's
  post send = the track's send (3e-8); **control:** a group at -6 dB against none differs by 0.129 (the comparison sees a level change);
  loops and a group into itself refused with the reason; a damaged loop caught; the processing order puts a feeding group first.
- FileTest **COMPAT-014**: no routing -> written as before; groups + destinations -> v43, read back the same, played the same; a named
  group alone kept; a damaged ROUT (CRC made right) refused 7 of 7 with the reason (destination out of range, a group into itself, a loop
  of two, an unknown flag, a level out of range, an unknown layout, a wrong track count); an older reader refuses ROUT.
- ui2_test PW **100 / 100**: the GROUPS page - the mixer key and the command list; a track and a nested group routed (one undo step
  each); a loop and a group into itself refused with the reason, nothing changed; the menu marks them; rename / mute / PRE; laid out at
  1440 x 940; saved v43 and reopened the same; routing removed -> written as before.
- Full suites (idle): ctest **41 / 41** incl. heritage 152 / 152 (`evidence/pw_2026-12-21/ctest_linux_full_cp9.txt`), ui2_test
  **1791 / 1791** (`ui2_test_linux_full_cp9.txt`).

## 3. Compatibility
| Song | Written as | Opens in Test Build 6 / Mac R3 |
|---|---|---|
| Every track to the master, groups untouched | its old version, byte-identical; plays bit-identically (hash) | yes |
| Uses groups (a routed track or a group set up) | v43 with ROUT (required) | no - refused as "saved by a newer version"; the first save keeps the older file (checked) |

## 4. Decisions applied, and what is not done yet
- Decision 4: nested groups (8), one primary destination, cycles prohibited, no duplicated path (one destination per channel makes a
  second path impossible), pre / post sends, GROUPS page, invalid routing refused with an explanation, damaged routing refused.
  **Not yet:** PDC through group inserts (no group inserts yet), group latency on the DIAGNOSTIC page (zero today).
- Decision 2 (DAW-style group solo, explicit mute / solo table): **stage 9, not yet** - group MUTE exists; solo stays the tracks' S keys.
- Decision 3 (8 inserts per channel and master, 4 per instrument, screenshots at several sizes): **stage 6, next.**
- Metering: each group has a meter after its fader; the shared track / mixer metering (item 39) is stage 10.

## 5. Still open (carried, not dropped)
Mixer stages 6-13; D16 STUDIO / PERFORMANCE and DIAGNOSTIC additions; D8 mod-to-mod; track reorder; D4 bounce; EQ A/B + presets;
MONO/POLY; Drum Lab; storage + COLLECT ALL & SAVE; every item listed in Checkpoint 7 s5 as not started; native checks (VDC, activity
CPU, DIAGNOSTIC device figures, the s2B backup with a real read-only folder, plug-in editor release, the GROUPS page on macOS).

| Item | Requirement | ID | Change at Checkpoint 9 |
|---|---|---|---|
| 10 | Eight inserts per mixer channel, master included | PF-034 | In development: stages 3-5 done (routing in the mixer); the inserts are stage 6 |
| 13 | Eight subgroups, GROUPS page, single destination, no cycles | PF-035 | Groups, nesting, destinations, ROUT, GROUPS page - Linux-tested; group solo (stage 9) pending |

## 6. Risks
1. A song with groups doesn't open in Test Build 6 / Mac R3 (the older file is kept on the first save).
2. Group solo is missing until stage 9: soloing a track mutes the other tracks as before, so a group's other members go quiet too
   (as expected); a group can't be soloed yet.
3. Floating-point: a routed song sums its tracks in another order than straight to the master (differences around 1e-8); only routed
   songs are affected - unrouted ones take the unchanged path.
4. Native: the GROUPS page and the routing have not run on macOS / Windows.
