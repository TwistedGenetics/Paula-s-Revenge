# Twisted Tracker — Beta 3.1 owner-testing build 2

10 December 2026. **An owner-testing build, not a release candidate.** Built by the repository's existing GitHub Actions
workflow in answer to "Twisted Tracker — Checkpoint 6 Review and Next Development Instructions" (kept word for word in
`TASK.md`). Written by engineering (Claude); nothing here is independently verified, and nothing an owner reported is
resolved until the owner says so. **Test Build 1 stays available as the fallback** (run 48410084649, section 2).

## 1. Identification

| | |
|---|---|
| Version and label | **1.01.0-beta.3.1-test.2** (DIAGNOSTICS, the diagnostics report and About show it) |
| Source commit | **`b341dba0946f1476425f731d90c24d5ef1fa4767` (b341dba)** on `integration/beta-3.1` and `b3.1/checkpoint-7` = checkpoint 6 (`8958dd2`) + PG-016–019 (`882c49e`) + the DSP-Lab studies in the native profile run (`f9ccd0f`) + the build label (`f0ddd83`) + the Windows ASIO SDK guard (`0dac5c5`, which also carried the PG-016–019 register update, and `b341dba`). No application code differs from `f0ddd83` |
| Build | GitHub Actions run **[48530277931](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48530277931) (started 10:56 UTC, finished 12:08 UTC, 10 Dec 2026; both jobs green)** (workflow "Build", push to `integration/beta-3.1`) |
| Earlier attempts | Runs 48522969000 (`f0ddd83`) and 48526592793 (`0dac5c5`): macOS green, Windows failed compiling JUCE's ASIO code against Steinberg's new SDK (section 6). Not test builds; no artifacts to use |
| Sound | Unchanged: no production DSP change. Heritage renders 152 / 152, the drum correction 3 ms, the held DSP off, every anti-click study off in the app |

## 2. Downloads

Both packages are on the run's page, under **Artifacts**. A GitHub sign-in is needed; they expire on **10 March 2027**.

Run page: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48530277931 (scroll to **Artifacts**). Direct links (each downloads that artifact after sign-in):

| For | Artifact | Direct link | Size (as downloaded) | GitHub's SHA-256 of the download |
|---|---|---|---|---|
| **Mac — disk image** | TwistedTracker-macOS-DMG | https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48530277931/artifacts/16400375906 | 57 111 794 bytes | `188d11bbcf215f890985a4e940693364e28c1a5fe3bd4442dead37b601cc522d` |
| Mac — zip (same app) | TwistedTracker-macOS | https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48530277931/artifacts/16398858992 | 53 897 725 bytes | `2e192dbe73f607f231c19ef7e5b52627092f5fc6e1fc2e70c6d8996e2e899790` |
| **Windows** | TwistedTracker-Windows | https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48530277931/artifacts/16403293147 | 22 389 118 bytes | `bd9e5664bf6be1e068c9619872bdd69d69230c34ae8db79a8bc2b1f1d9e4438a` |

Inside them, as hashed on the build machine: `TwistedTracker-macOS.dmg`
`119abb805b6190970e444a93b74507cd2cb60df401a96d85677d5b527bba537a`; `TwistedTracker-macOS.zip`
`fed4cbb3fa8eeefdb13858a14f54d5979309e7a08a14beb572bfe198da1751cf`.

**Link check, and its limit.** All three artifacts are listed by GitHub as present and not expired. A download request
for the disk image was accepted (HTTP 302 to GitHub's storage); this environment may not reach that storage, so
engineering could not download a file to open it. The DMG was verified on the build machine (`hdiutil verify`: checksum
VALID). **The first download and opening is the owner's.** GitHub delivers the DMG inside `TwistedTracker-macOS-DMG.zip`.

**Fallback, Test Build 1** (`1.01.0-beta.3.1-test.1`): run 48410084649, unchanged, artifacts until 9 March 2027
(BETA_3_1_TEST_BUILD_1.md section 2).

## 3. Installing

As for Test Build 1 (BETA_3_1_TEST_BUILD_1.md section 3): on the Mac, open the DMG, drag Twisted Tracker to
Applications, then allow it once (System Settings > Privacy & Security > Open Anyway, or
`xattr -dr com.apple.quarantine "/Applications/Twisted Tracker.app"`). It replaces build 1; settings, songs and Feedback
Notes are kept. Windows: unzip, run `Twisted Tracker\Twisted Tracker.exe`, More info > Run anyway.

## 4. What changed since Test Build 1

The four owner-requested GUI corrections (feedback register PG-016–019), and the test-only code of checkpoints 5 and 6
(off in the app). Before / after: `evidence/beta3_1_tb2_2026-12-10/linux/pg016_019_before_after.jpg` and the full windows
beside it (Linux, POLAR, the app's own drawing; native ones in section 5).

| ID | What the owner asked | What was done | Where |
|---|---|---|---|
| PG-016 | RADIO out of MORE, a permanent bottom-row key | POLAR revision 2's bottom row has RADIO after REC AUTO, rectangular like the others, never put into MORE; GROOVE and LIVE stay in MORE; no new row. All 15 keys fit at 1280 × 800 (the smallest window) and larger. | EditorPolarR2.cpp |
| PG-017 | Slower, controlled ARRANGER scrolling, both directions; review SEQUENCE and BLOCK | Cause: the ARRANGER strip moved 2 columns for **every** wheel event, and a trackpad or Magic Mouse sends dozens a swipe, then more as it coasts. Now, for the ARRANGER, the BLOCK's lines, the SEQUENCE and the other lists: a wheel notch = one step (one column / line / row); trackpad and Magic Mouse in proportion to finger travel (ARRANGER: a column per column's width moved); the coasting after the fingers lift moves nothing; one axis per gesture; at most 3 steps from any one event (ARRANGER 2). On Windows, precision touchpads and high-resolution wheels used to count every tiny event as a notch: now they add up. ARRANGER drag edge-scroll builds up more gently (full speed 3.6 columns out, was 2.1). No new settings. BPM, sliders and other value controls unchanged. | Widgets.h (ScrollSteps), LanePads.cpp |
| PG-018 | PAN off the sequencer track headers; full panning in the mixer | MUTATOR and POLAR headers: no pan value or bar; a click there selects the track, a double-click names it. The mixer keeps PAN and AUTO; song pan values, automation and commands untouched. M, S, activity lights, meters, automation kept. | PatternEditor.cpp |
| PG-019 | Track names in the recovered space, normal 8-track view | Normal view: the name (own, else TRACK n) across the key's lower row; the number, M and S above. Long names narrow slightly, then shorten (about 11 of 16 letters at 1440 × 940). Muted: the name dims. BIG VIEW unchanged (the name in its top row). Header height and the pattern's rows unchanged (every POLAR measurement identical before / after). | PatternEditor.cpp |

**Scope decision for review:** PG-018 / PG-019 change the MUTATOR and POLAR headers only. The 21 retro skins already show
"TRACK n" in full and keep their header (pan included) as it was. Say if PAN should leave them too.

Also in this build (test-only, never active in the app): checkpoint 6's anti-click candidates (0.5 / 2 / 3 ms,
skipUnsounded, stopAtOnset), the end-of-sample guard and the audition release studies, now **built and run on both
platforms** in the profile step (`profile.activetail`, `profile.endguard`, `profile.audition`), and NEW-026's paced
measurement (`profile.aud018`).

## 5. Native results from this build

Measured by the build machines (GitHub's macOS arm64 and Windows Server 2025 runners), not by a person at the app.

| Check | macOS | Windows |
|---|---|---|
| Engine tests (ctest, 10 suites: files, processor, PB-002, PB-004, NEW-022, instruments, journeys, drum re-hit, **heritage 152 renders**, engine) | 10 / 10 passed | 10 / 10 passed |
| GUI acceptance tests (`ui2_test`, PG-016–019 included) | 777 / 777 (one check is Windows / Linux only) | 778 / 778 |
| POLAR layout measurements at 1440×940, 1280×800, 1920×1200 (rows, row height, pattern height) | identical to Linux and to build 1 | — |
| POLAR screenshots made on the platform | 3 (in the log) | 2 |
| Profile (measurements, not pass / fail): 5 runs incl. the 3 DSP-Lab studies, now native | 5 / 5 ran | 5 / 5 ran |
| ASIO | — | **on** (SDK 2.3.4, 2025-10-15; Steinberg's newest skipped, section 6) |

**NEW-026 (Windows), paced and unpaced, this run.** Opening a song with the audio running: unpaced mean **3.9 ms**, no
audio waits; empty `withLock` mean 0.80 ms, worst 25 ms. Paced (achieved period 2.76 ms, worst 6.1, against 2.67 asked):
opening a song mean **2.2 ms** (worst 3.1), empty `withLock` 0.007 ms, no audio waits. Build 1 measured 0.74–1.0 s on the
same image. The Windows signature **did not appear in this run, even unpaced**; that fits a load-dependent mechanism
but does not establish the Windows cause. **NEW-026 stays open.** (macOS: the headless runner's sleep achieved 19 ms
periods, not 2.67, so its paced figures are not representative.)

**DSP-Lab, native for the first time:** the active-tail, end-guard and audition studies ran on both platforms; their
full output is in `evidence/beta3_1_tb2_2026-12-10/native/{macos,windows}/` for DSP-Lab's round 14 comparison.
Engineering has not analysed the native figures yet.

Native screenshots: `evidence/beta3_1_tb2_2026-12-10/native/` — the normal view with banks 9–16 shows TRACK 9–16 in the
lower header row and RADIO on the bottom row, on both platforms.

**Not checked by the build machines:** anything heard; scrolling with real devices (a mouse, a Magic Mouse, a
trackpad: PG-017 can only be judged by hand); the menu's pop-ups; full screen; real Retina / high-DPI screens.

Local (Linux, 2 CPUs, before the push): ui2_test **778 / 778** (`evidence/beta3_1_tb2_2026-12-10/linux/ui2_test_linux.txt`);
heritage **152 / 152, largest difference 0**; app.processor, PB-002, PB-004 passed; the three studies 37 s in all.

## 6. Known limitations of this build

- **Windows ASIO:** Steinberg's current ASIO SDK (served from its "latest" link since this week) no longer compiles with
  JUCE 8.0.4 (`IASIO` takes `ASIOInt32 *`, JUCE passes `long *`): two build attempts failed on it. The workflow's SDK
  step now unpacks each SDK and skips one like that; this build used **2.3.4 (2025-10-15)**, ASIO on (build 1 used whatever Steinberg served as newest on 9 December, which compiled). A
  JUCE update will be needed before the newest SDK can be used (not proposed now).
- PG-017's rates are engineering's proposal: the owner's trial with a mouse, a Magic Mouse and a trackpad decides.
  Flicking no longer coasts, by design; a long song is crossed with more swipes, the scroll bar or the keys.
- Long track names shorten: about 11 of 16 letters in the normal view at 1440 × 940, fewer in BIG VIEW's top row (as in
  build 1). The rename box shows the whole name.
- Not notarised (no Developer ID); Windows not code-signed.
- No anti-click protection is active (PB-008): no production duration is approved. PB-009, PR-AUD-001, NEW-026 stay open.
- Not in it: MP3 export (PF-020), the fade commands (PF-007), OctaMED models (PF-023), pre-roll (not yet investigated).

## 7. Owner-testing checklist (Test Build 2)

Mark each **OK / NOT OK / NOT TESTED**, with a note (Help > Feedback Notes keeps them with the build and skin). Everything
in Test Build 1's checklist still applies (PB-002 native keyboard testing is mandatory); these are new:

**A. PG-016 RADIO** (POLAR)
- [ ] RADIO is on the bottom row, after REC AUTO, rectangular like its neighbours; MORE holds GROOVE and LIVE.
- [ ] RADIO opens the radio page; pressed again it goes back; its light shows while the radio plays.
- [ ] Drag the window to its narrowest, and try ☰ > Interface Size > Larger: RADIO stays on the row, nothing overlaps.

**B. PG-017 scrolling** (each with a **conventional mouse**, a **Magic Mouse** and the **trackpad**)
- [ ] ARRANGER (ARRANGER on): up / down and left / right both move along the song at a speed you can follow; no jumps; it
      stops when your fingers stop.
- [ ] A long arrangement (50+ positions): reach a position precisely; crossing the song takes a reasonable number of swipes.
- [ ] Drag a block to a far position: the strip scrolls at the edge steadily, faster further out, without overshooting.
- [ ] SEQUENCE list and BLOCK (the pattern): same feel; a wheel notch is one row / line.
- [ ] Windows with a precision touchpad, if you have one: no racing.
- [ ] Different window sizes, and full screen.
- [ ] Too slow or too fast anywhere? Note where and with which device.

**C. PG-018 / PG-019 track headers** (POLAR, then MUTATOR)
- [ ] No PAN in the track headers; PAN and AUTO still work in the MIXER, and an old song plays with its panning.
- [ ] Normal 8-track view: each header shows the number, M, S and the name; rename a track (double-click), try a
      16-letter name and an empty one (TRACK n again).
- [ ] 16 tracks: 1–8 / 9–16 banks show the right names.
- [ ] BIG VIEW: as in build 1.
- [ ] Mute and solo, the activity flash and the meters work as before; the header is no taller.
- [ ] The retro skins: unchanged (pan still in their header) — is that what you want?

**D. Sound** — unchanged from build 1: listen for regressions only. Windows: the NEW-026 check (open a song while
another plays) as in build 1.

## 8. Owner results (10 December 2026)

Relayed in ChatGPT's Checkpoint 8 review (§3) and clarified by the owner at the start of checkpoint 9. Seven passed, none
failed, one not tested. Accepted within this tested scope (review §3); the registers record each item
(PAULA_BETA_FEEDBACK_REGISTER.md).

| Test | Result | Recorded as |
|---|---|---|
| PG-016 RADIO button (POLAR) | PASS | PG-016 closed |
| PG-017 Arranger scrolling | PASS | PG-017 closed |
| PG-018 / PG-019 track headers (POLAR) | PASS | PG-018, PG-019 closed for POLAR only |
| Track banks and BIG VIEW | PASS | PG-013, PF-008, PB-003 closed (the mapping is engineering's, for review) |
| Mixer panning | PASS | part of PG-018 (panning stays complete in the mixer) |
| **Keyboard sample triggering** (playing samples from the computer keyboard) | **PASS** | **A separate successful owner test.** It is not PB-002, and no register item is closed by it |
| General playback | PASS | no register item |
| MUTATOR track headers | NOT TESTED | deferred to the interface alignment programme (IA-008); MUTATOR not accepted |
| **PB-002** Delete-key targeting (BLOCK / SEQUENCE / ARRANGER on macOS) | **Not tested** | **PB-002 stays open**; its native test is on Test Build 3's checklist (CHECKPOINT_9 §19) |
