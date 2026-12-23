# PW.5 correction package - the PW.4 owner feedback C01-C11 (23 Dec 2026)

Branch `pw/programme`. Specification: `docs/tasks/PW4_OWNER_FEEDBACK_C01_C11_2026-12-23.md` (saved word for word). Owner results for PW.4:
36 PASS / 2 FAIL (test 14 replace a sample, test 36 keyboard focus), modulation excluded - recorded in `PW4_BUILD_REPORT.md`.
PW.3 and PW.4 stay the fallbacks. **No packaging run was started** (none is authorised). Everything below is Linux only: native NOT RUN.

## 1. What was done

| C | Register | What | Commit |
|---|---|---|---|
| C03 zipper | PB-019 | Every level set by hand glides over 15 ms (`GainGlide.h`): track / group / return / master faders, sends, group and return MUTE, instrument VOL (samples and synths) and OUT (it ramped over one block: now the same at any buffer size). At rest exactly the old values: a song nobody moves renders bit-identically. Automation keeps its own values and timing. SOLO keeps its one-block ramp (item 41) | `a54eba2`, `01e9a68` |
| C04 MONITOR | PF-058 | The top-right MASTER is **MONITOR**: 0-100 % (no gain above unity), applied by the processor last, on outputs 1-2 only, after the master, the meters and RESAMPLE; never in a render / export / stem / bounce (the player no longer applies it). An app preference (`monitorLevel`); an older state's MASTER taken once, capped at unity. README / manual updated | `01e9a68` |
| C05 list OUT | PF-059 | The instrument list's level box is OUT (dB, -INF..+12, the same undo step as PARAMS' OUT, in step both ways); VOL untouched | `01e9a68` |
| C11 focus (test 36) | PB-021 | INSTRUMENTS list: Delete asks CLEAR / CANCEL (the safeguard) and never reaches the pattern. BLOCK section: the arrows did step the block, but with FOLLOW on while a song played the view went straight back to the playing block - now stepping lets go of FOLLOW (said) | `b3a777c`, `820b2c9` |
| C06 replace (test 14) | PB-020 | A sample, built-in synth, VST3 / AU or CHOPPAGE loaded into an occupied instrument asks KEEP SETTINGS & LOAD / CLEAR SETTINGS & LOAD / CANCEL (`LoadAsk.h`): the sound made first (a failed load touches nothing); KEEP = REPLACE - KEEP SETTINGS's rules (what can't be kept is said); CLEAR = a new instrument, inserts emptied; one undo step; empty slots load as before | `820b2c9` |
| C07 cloning | PF-060 | Cmd-click picks SEQUENCE positions one by one; CLONE IN PLACE gives each its own copy, all or nothing (`cloneSetInPlace`), one undo step | `f4299db` |
| C08 FX entry | PF-061 | Typing C, 4, 0 in FX1 / FX2 moves the cursor along the command, then back to its first column with the edit step | `f4299db` |
| C09 FX selection | PF-062 | Shift+Up / Down in FX1 / FX2 marks that column alone (past the rows shown); copy / paste / clear / fill touch only it | `f4299db` |
| C10 matching | PF-063 | SELECT ALL MATCHING (the command window, on a cell with a command): every entry of that command in the column / track / block, any value; the lines between not highlighted and not touched by copy, cut, Delete, FILL, conditions; break tools refuse it | `f4299db` |
| C02 key latency | PB-018 | **Measured** (EngineTest `keylatency`, sample counts): through the selected track a key waits the whole compensation (by design: in time with the track); DIRECT it also waited the slowest return's delay (3000 samples = 62.5 ms with a return insert late by 3000) - **corrected**: keys join after that wait. TIMING's PLAYING LATENCY now true for sample keys | `688c888` |
| C01 dropouts / double hits | PB-016 / PB-017 | **Diagnostic added**: the compensation lines count their latency changes while playing (a longer delay PAUSES the sound - a gap -, a shorter one SKIPS); shown as DELAY CHANGES WHILE PLAYING on the DIAGNOSTIC page. **Not reproduced yet** (see s3) | `688c888` |

Also: `planReplaceKeep` keeps the knobs' MIDI CCs (item 17's rule); the item 29 check asserts the C03 glide (C03 supersedes CP21's "across one block").

## 2. Tests (Linux, this branch)

- Engine: `gainglide` (8 cases on a line within 0.5 % of the change, exact before / after, planted step; 64- vs 480-sample blocks;
  -INF silent), `keylatency` (8 measured cases + the pause / skip counter), `instworkflow`, `songjump`, `routing`, `routinglegacy`:
  0 failed. Heritage 152 / 152 unchanged. File tests ALL PASSED. `prv_processor_test monitor` (new ctest `app.monitor`, engine label):
  8 checks incl. RENDER WAV byte-identical at MONITOR 100 / 30 / 0 % and a planted gain before the meters. `app.pb002` extended.
- ui2_test full: **1951 / 1951** (new sections `c11Focus` 4, `c06LoadAsk` 5, `c07to10` 4, C05 in `instrumentWorkflow` x 3).
- Full ctest at the end of the package: see s5.
- Before / after: `evidence/pw5_2026-12-23/` (MONITOR and the list OUT after, local POLAR 1440; MASTER before, TB6 native).

## 3. Outstanding (nothing closed: owner confirmation mandatory)

- **C01 not reproduced.** Hypotheses with evidence for each, in order: (1) compensation changes while playing - a plug-in loading in
  the background after a song opens, or changing its latency, pauses every line by the difference (a gap) - the new DIAGNOSTIC line
  shows whether that is what was heard; (2) missed deadlines in large projects (NEW-064: the native profile's misses at 96 / 192 kHz;
  DIAGNOSTIC's LOAD / misses); (3) lock holds (DIAGNOSTIC records any over its limit with file and line). Double hits: no duplicate
  trigger path found by reading (keys de-duplicated by `heldKeys`, recorded notes by `skipOnce`); needs the owner's project or the
  DIAGNOSTIC page after it happens. **Asked of the owner:** the project (or its shape) and the DIAGNOSTIC page / Diagnostics export.
- **C02 default:** keys go through the selected track by default (PW CP2 decision), which waits the whole compensation in a project
  with late plug-ins. DIRECT AUDITION / PERFORMANCE avoid it. Changing the default is the owner's call (asked).
- **C11 "BLOCK page":** read as the BLOCK side section. If the owner meant another screen (the pattern itself, or BREAK), say so.
- **C03 residue:** VOL 0 after a glide leaves the band-limited steps' running level -153 dBFS from zero (the old instant step left
  exactly 0); faders, sends, returns, the master and OUT are exact. For ChatGPT's DSP review.
- **C06:** a CV OUT / MIDI OUT source isn't offered KEEP (as REPLACE - KEEP SETTINGS); their pages keep their own question.
- Other skins: the MONITOR rename is in the shared editor; POLAR is the reviewed target (IA entries below).
- NEW-065 (8CH GRIT leak) stays with its heritage decision; NEW-066 (`a352de9`) goes into the next build; NEW-064 joins C01.

## 4. Build readiness

Ready for review. A consolidated Mac-only owner-testing build of this package (PW.5 = PW.4 + C01-C11 + NEW-066) would take about
55 minutes (one macOS job; PW.3 took 55 min, PW.4 45 min) - **not started: it needs the owner's authorisation**. Its checklist would
hold only C02-C11, the C01 DIAGNOSTIC line and NEW-066.

## 5. Full regression (end of package, idle, code `688c888`)

**ctest 42 / 42** (1-34 incl. the new `app.monitor`; 35 heritage.baseline 152 / 152 unchanged; 36-41 incl. engine.all; 42 engine.modext)
and **ui2_test 1951 / 1951** - logs in `evidence/pw5_2026-12-23/`. Linux x86-64 GCC; native NOT RUN.
