# Twisted Tracker 1.01.0-beta.3 — Private Beta 3: release notes, evidence and known issues

9 December 2026. Written by engineering (Claude).

**Release candidate. Not accepted.** It waits for ChatGPT's independent review and the owner's approval. **Nothing here is
independently verified or owner-confirmed.** It does not replace Private Beta 1 (`release/private-beta-1` at `a9ab385`), the
Beta 1.1 GUI Preview (`release/beta-1.1-gui-preview` at `6fe0f3c`) or Private Beta 2 (`release/private-beta-2` at `17dfb6e`);
all three stay as they are. Not a public release.

Twisted Tracker is the program that was called Paula's Revenge up to Beta 2.

## Exact source

| Item | Value |
|---|---|
| Release branch / commit built | `release/private-beta-3` at **`e638d0b`** (`e638d0b86eb96486bee2e3cb7675848cc14f101b`) = integration `6612471` + one commit setting the label `beta.3`. Later commits on the branch change documents only. |
| Started from | `40489f9`, the integrated Beta 2 source |
| Checkpoints on the way | `b3/checkpoint-2` `51547a5`, `b3/checkpoint-3` `c6a9038`, `b3/checkpoint-4` `7c51a34` |
| Version shown | Help ▸ Save Diagnostics Report: `1.01.0-beta.3 (commit e638d0b…)`; the app's version number stays 1.01.0 |
| Instruments | CRAFTY 0.25, CHOPPAGE 0.17.5, HELIX 0.5.5 (as Beta 1 and Beta 2) |
| DSP | reference implementations; `PRV_DSP_BLEP_OSC`, `PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4` off |

## What is new, against Private Beta 2

Register identifiers in brackets; the detail of each is in `PAULA_BETA_FEEDBACK_REGISTER.md` and the four checkpoint records.

**Corrections**
1. **Delete in a side list (PB-002).** After a click on an instrument or a song position, Delete or Backspace could clear the
   whole instrument or remove the position instead of the note under the cursor. It can't now.
2. **Undo and playback (PB-004).** UNDO / REDO of an arrangement step no longer stops playback.
3. **808 / 909 re-hit clicks (PB-005 / PB-006).** A ringing drum hit again while it sounds now fades the old hit over 3 ms
   under the new one. Single hits are bit-identical to Beta 2. **The 3 ms fade is the candidate, not the final answer:** fast
   rolls can peak up to +4.7 dB over a single hit. A per-drum proposal that brings this to +0.9 dB is with DSP-Lab
   (`DSP_LAB_SUBMISSION_DRUM_REHIT.md`) and is not in this build.
4. **Undo of DELETE BLOCK** left instrument phrases pointing at the wrong blocks. Found while building the purge; corrected.

**Sequencer**
5. **All 8 tracks in the modern skins' normal view (PB-003 / PF-008)**, and block views FULL, 1/2, 1/4, 1/8 with pages and
   page looping. FULL on MUTATOR / POLAR shows all 64 rows at the default window size (it takes the spectrum's room while on).
6. **ARRANGER**: the song's positions as an editor — select, drag, copy, cut, paste, duplicate, sections, names.
7. **PASTE TO BLOCK (PF-014)**, as corrected at checkpoint 3: copy a block, select another existing block, and its contents are
   pasted into it. The destination keeps its number, name and place in the song. Different lengths are asked about.
8. **Live FX command editing (PF-012)**: a command's value is heard while it is being chosen.
9. **Block follows position (PF-003).**

**Instruments**
10. **LOAD goes straight to the sample browser (PG-010)**; MORE on the instrument panel in every skin.
11. **Synth presets (PF-011)** hold the synth's whole settings; preset files (`.ttpreset`) can be exported and imported.
12. **PURGE UNUSED BLOCKS (PF-016)** and **PURGE UNUSED INSTRUMENTS (PF-015)**: a preview of what nothing plays, a
    confirmation, the numbers closed up, every reference moved with them, one undo step. Refused while the song plays.
    Nothing on disk is touched.

**Names**
13. **Names edited in place (PG-006)**: blocks, sections, instruments, the song, and now **tracks** (double-click a track's
    name area in its header).
14. **Capitals (PG-004)**: a name typed in lower case gets the first letter of each word capitalised. A name typed with any
    capital in it is kept exactly as typed. The 21 retro skins and POLAR show capitals only, as they always have.
15. **Twisted Tracker (PF-010)**: the application, its window, title bar, messages and packages. The DNA logo is unchanged.

## Song files: read this before saving

- **Every older song opens**, unchanged.
- A song **without track names** is saved in the same format as before (version 37) and **still opens in Beta 1, Beta 1.1 and
  Beta 2**.
- A song **with a track name** is saved as version 38. **Beta 1, Beta 1.1 and Beta 2 will not open it.** The app says so when
  the first track is named and again when the song is saved.
- When such a save would replace a song file in the older format, the original is first kept beside it as
  `<name> (before track names).prv`.

## What kept its old name, on purpose

So that nothing already on your machines breaks: the bundle identifier, the plug-in and manufacturer codes, the `.prv` and
`.prvi` extensions, and the **Paula's Revenge** folders and settings file (Documents, settings, logs, autosave, stem models).
The manual PDFs still carry the Paula's Revenge title. The repository is not renamed.

## Unchanged

Presets, parameter and automation ids; the 21 retro skins' typography and appearance outside the approved features; CHOPPAGE
(pixel-identical under all 25 skins); the mixer; and all heritage audio — Amiga (A500 / A1200 / A4000), CLEAN, Akai
(S950 / S1000), 8-bit — 152 reference renders: no difference at all on Linux; within the test's 1e-5 (−100 dBFS) tolerance on
macOS and Windows (the native logs give pass or fail, not the figure).

## Evidence

Linux, headless, on integration `6612471` unless noted. Files in `evidence/beta3_2026-12-09/` and `evidence/beta3_2026-12-08/`.

| Check | Result |
|---|---|
| ctest, 18 tests (engine, files, app, journeys, instruments, drums, heritage, lab) | **18 / 18** |
| Heritage audio baseline | **152 cases, 0 changed** |
| ui2_test (controls, sequencer, arranger, paste to block, purges, names, views, performance) | **520 / 520** |
| Purge unused instruments against a model | **250 random songs**: every note, $ command, table row, lane, AUTO, modulator and MACRO route names the same instrument afterwards |
| Purge unused blocks against a model | **300 random songs** |
| Project compatibility (`prv_file_test`) | frozen v37 file reads as the song that wrote it (COMPAT-001); no track names → v37, names → v38 round trip, a newer version refused (COMPAT-002) |
| CHOPPAGE panel, skins 0–24, against Private Beta 1 | **25 / 25 pixel-identical** |
| Retro skins 0–20, 10 views each, against Beta 1.1 | mixer, effect editor and modulation identical in all 21; the other 7 views differ **in every skin** — by the approved features (sidebar keys, the ARRANGER key, the scroll strip) as far as engineering has looked. **Not pixel-audited view by view.** |
| CI on the release commit `e638d0b` | **green** — run 48192702517, macOS Universal (13 m 29 s) and Windows x64 (36 m 45 s): engine tests **10 / 10** on each (including `heritage.baseline`, `drums.rehit`, `engine.all`, `beta.journeys`, `files.robustness`); lock profile 2 / 2 on each; the macOS start check (arm64 + x86_64 in the binary, ONNX Runtime in the bundle) passed under the new application name |
| Soak, 60 minutes, release settings | **passed** — below |

**Soak (reported as measured).** `prv_soak_test 60`, a release-settings (link-time optimised) build of the release commit
`e638d0b`, run on the 2-vCPU Linux VM: **SOAK PASSED** — 1 349 403 blocks, 71 801 edits, 119 autosaves (0 failed), no
non-finite output, memory growth 5.1 MB. 20 blocks over budget in CPU time and 623 wall-clock deadline misses (Beta 2's
soak: 34 and 1 009); median p99 block time 457 µs.

**One long audio wait, cause not established.** In minute 45 one block waited **18.04 ms** for the lock, at the moment the
soak performed an UNDO (`soak_slow_blocks.txt`: block 1 008 975, 18.4 ms, edit kind 4 = undo, 0 blocks since the edit).
The other 59 minutes: 56 at 0.00 ms and three at 1.54, 1.70 and 2.77 ms. Beta 2's soak had a longest wait of 1.11 ms.
The undo steps the soak performs (block, mixer, instrument) and the player are unchanged in source since Beta 2, and the
native lock profile in this CI run shows an undo holding the lock for at most 3.3 ms (macOS) with no recorded audio wait.
That points at the shared VM descheduling the thread that held the lock, as found before (RELIABILITY_BETA2 §7), **but one
event cannot show it, and a Beta 3 cause is not ruled out.** It is the kind of event PR-AUD-001 describes, and that finding
stays open. Raised for the independent review.

A first soak run was cut off at minute 11 when the VM restarted (nothing wrong recorded up to then:
`soak_60min_interrupted.txt`); the figures above are the second, complete run. Timing on a shared VM is not a native
measurement.

## Packages

CI run **48192702517 — green**, release commit `e638d0b`.

| Package | Artifact | Size | SHA-256 of the artifact download (GitHub's digest) |
|---|---|---|---|
| macOS Universal (arm64 + x86_64) `Twisted Tracker.app` + INSTALL.txt | `TwistedTracker-macOS` | 53 699 127 bytes | `ad5f2202d7b61f40c77b32b93cfe8b971c48f42497c5d626d0ef88be085f6a77` |
| Windows x64 `Twisted Tracker.exe` + INSTALL.txt (ASIO included) | `TwistedTracker-Windows` | 22 317 418 bytes | `e1534d4d696b1117a6cb5510d41626e9a35e86a6791372b8dfe2d287de8dd087` |

- Download: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48192702517 → *Artifacts* (GitHub sign-in needed).
  Artifacts expire about 90 days after the run (early March 2027).
- The digests are GitHub's SHA-256 of each artifact as downloaded (the outer zip); engineering can't download artifacts to
  hash the inner files. Check: `shasum -a 256 TwistedTracker-macOS.zip` / `Get-FileHash TwistedTracker-Windows.zip`.
- macOS **ad-hoc signed, not notarised**; Windows **unsigned**.
- No GitHub Release is created (that job runs for `main` only).

**Native lock measurements (same run; measurements, not pass / fail):** PR-AUD-018 study, 100 rounds on each platform: no
recorded audio wait of 2.0 ms or more (worst 0.000 ms on both). The longest hold in the lock profile, 9.39 ms on macOS and
13.61 ms on Windows, is the test's own reconstruction of the pre-Beta-2 pattern (the song copied inside the lock), kept as
the comparison; the product no longer does that. PR-AUD-001 stays open.

## Keeping it beside the earlier betas

As `BETA_COEXISTENCE.md`: unpack into its own folder, never over an earlier beta. This build's application is named
`Twisted Tracker`, so it no longer has the same file name as the earlier betas' `Paula's Revenge`, but it has the **same
bundle identifier and the same settings**: run one at a time. Autosaves and the crash flag are kept in `Autosave/beta.3`.
A song with track names saved here will not open in the earlier betas (above).

## Known issues and limitations

Everything in `PRIVATE_BETA_KNOWN_ISSUES.md` and the Beta 2 notes still applies unless listed as corrected above. In addition:

1. **Purge Unused Instruments has not been run with a real VST / AU instrument loaded.** Engineering's test rigs cannot host
   one. The plug-in's saved settings are shown to travel with its instrument, and the plug-ins are made again from those
   settings as when a song is opened. **Check on a copy of a project that uses plug-in instruments before trusting it.**
2. **Not run on a real Mac or Windows screen by engineering.** The native builds compile, start (macOS start check) and pass
   the engine tests in CI. How the renamed app, the track names, the ARRANGER and the FULL view look and feel on both
   machines is the owner's evaluation. Whether the renamed app picks up the existing settings on each machine has not been
   seen natively.
3. **Drum re-hit: 3 ms**, with the roll level rise described above, until DSP-Lab reports.
4. **Heritage skins (23, 24) are still provisional**; the approved mockups have not reached engineering.
5. **FULL view on MUTATOR / POLAR** uses type of about 7 px at 1440 × 940 to fit 64 rows.
6. **Synth preset files**: interoperability with the stand-alone AU / VST synths has not been assessed (PF-011).
7. **Registered, not implemented:** PF-007, PF-013, PF-009 (MUTATOR integration), PG-007 (legacy skin modernisation).
8. **PR-AUD-001 is not resolved** (one lock shared by audio and interface). This candidate's soak recorded one 18 ms audio
   wait at an UNDO (see *Soak*). Keep to **128 samples or more**. NEW-024 unchanged, owner decision pending.
9. macOS ad-hoc signed, not notarised; Windows unsigned — as before.

## DSP-Lab

Cross-platform measurements for this build: `DSP_LAB_BETA_3_CROSS_PLATFORM.md`. Engineering cannot write to the DSP-Lab
repository; that document and `DSP_LAB_SUBMISSION_DRUM_REHIT.md` have to be passed to it.

## Tag (for the owner — tag pushes are refused from engineering's environment)

```
git fetch origin
git tag -a v1.01.0-beta.3 e638d0b -m "Twisted Tracker 1.01.0-beta.3 (Private Beta 3)"
git push origin v1.01.0-beta.3
```

Only after acceptance. The repository is public, so the tag is public; pushing it starts one CI build.
