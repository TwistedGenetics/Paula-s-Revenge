# Paula's Revenge - Production Workflow Checkpoint 19 (owner decisions D1 - D3; the CP18 review)

22 December 2026. Branch `pw/programme`. Engineering name Paula's Revenge (app branding Twisted Tracker, unchanged; not the
Twisted-PolyEnd-Tracker firmware). Task: the Checkpoint 18 owner approval and independent review (docs/tasks/PW_CP18_REVIEW_2026-12-22.md,
word for word). Single stream, POLAR only; no deferred appearance work; **no GitHub Actions build started** (not authorised). Everything
here is **implemented and tested on Linux** - not native validation, not owner acceptance, and not accepted by this report (Claude never
accepts its own work). In-app plug-in checks use a Linux **probe plug-in**, not real AU / VST3.

## 1. Owner decisions recorded

| Decision | Recorded in |
|---|---|
| **D1 = A** - prevent conflicting ducking routings (rule 1) | GOVERNANCE.md (22 Dec rows), PRODUCTION_WORKFLOW_REGISTER.md ("Owner decisions of 22 Dec 2026"), PF-035 history |
| **D2 = A** - legacy songs keep their ducking timing with LINE UP; new songs line up; groups always lined up | as D1 |
| **D3 = A** - the bounce interface as built (A / B / C, Mode A default, NORMALISE OFF, explicit CLONE AND REMAP / REPLACE EVERYWHERE, no destructive preselection, Cmd+B and the selection menu, WHAT HAPPENS, multi-lane export in RENDER WAV); D4 kept | GOVERNANCE.md, the register, PF-032 history |
| The next GitHub Actions Mac build is **not** authorised | GOVERNANCE.md |

## 2. Implementation summary

* **Subgroup ducking (s2).** G1 - G8 in the DUCK panel's DUCKED row: "kick on top, G3" ducks the bass group in one key. A ducked group dips
  after its inserts, lined up at its own output time (alignNow + gOut - PDC through nested groups and returns), and every path dips exactly
  once at its outermost destination's way out (`Source/engine/DuckRules.h`). Rule 1 is checked before every mixer edit (keys, menus, strip
  pastes, presets), a destination (tracks, groups, returns), a send raised from zero, a lane or a modulator's route put on a send - refused
  with no undo step and the parts named in full under the panel. A file, an undone step or anything else that holds a conflicting group duck
  gets it **suspended** (kept, saved as is, shown as !Gn, named); clicking !Gn turns it off.
* **Legacy timing (s3, D2 = A).** LINE UP in the DUCK panel (one undo step, saved); DKGR (REQUIRED, gated: only for ducked groups or a track
  duck that lines up); a song without DKGR opens with its historical timing when it has a track duck, lined up otherwise; new songs line
  up; group ducks always line up. Nothing migrates silently.
* **Older bounce paths (s6).** The highlighted notes' right-click BOUNCE (four effect choices) and RESAMPLE now render in the BOUNCE
  dialog like every bounce: on their own thread, progress, CANCEL, the plug-ins made / released on the message thread; the post-bounce
  choices (AND THEN?) and RESAMPLE's slicing are as before. Never two renders at once.
* **Plug-in safeguards (s7).** A render loads only the plug-ins its range needs (`renderNeeds`); a needed one that can't load stops it:
  Mode C is refused; anything else waits for **BOUNCE / EXPORT ANYWAY - INCOMPLETE**, and the result says so (name INCOMPLETE..., status,
  guide). Broken (NaN) or silent renders are never taken in; a range export names silent lanes.
* **Transactions (s8).** Mode, instrument, range, remap and options frozen with the job; CANCEL after the render ended but before it was taken
  in makes nothing; reopening BOUNCE while one renders keeps it; the CP18 song comparison retained; one undo step on success.
* **Range export (s9).** All CP18 functions kept; while rendering, the files under THE MIX are summed against MASTER sample by sample: the
  guide and the report say **EXACT** or **MASTER IS THE MIX** (naming what acts on the sum - the master's EQ / inserts / fader, the output
  model, the safety limiter).

**Implementation choices for the review** (PW_DUCK_RULE1_DESIGN.md, top): DUB THROW counts as every track's way into return B (so return B
into a ducked group is refused while any trigger exists); the engine plays only routes it was checked against and leaves group ducks out
(never doubling) should it ever meet a refused configuration, the editor then suspending them with the reason; undo never refused -
conflicts after a restore are suspended.

## 3. Commits

| Commit | What |
|---|---|
| `41a2cf3` | engine: DuckRules.h, the group duck point, per-way-out dips and glides, ring sized for the longest read; PRV_ONLY=duckgroups |
| `fb85853` | app: G1 - G8 and LINE UP, rule 1 on every edit path, DKGR, suspension (load, undo / redo, safety net); COMPAT-024; GUI check; README |
| `39c9d86` | every bounce in the dialog; frozen jobs and race-safe CANCEL; plug-in safeguards; the range export's mix check; EXPORT-001 extended; GUI checks |

No change to heritage DSP, to the 152 references, or to `.github/workflows/`. Pushes to `pw/**` start no build.

## 4. Subgroup ducking measurements (`PRV_ONLY=duckgroups`, Linux)

| Measurement | Result | Planted control |
|---|---|---|
| Rule 1 against the study's exhaustive answers (13 routings, same routes) | 13 / 13 agree; placement identical way out by way out | - |
| Exactly once (dip at full depth 0.75: 0.250 of undipped) - ducked track in ducked group; nested ducked groups; pre-fader group send | 0.250 / 0.250 at master and return A in each | innermost: 0.125 / 0.062 - caught |
| Timing at ducked groups - 15 cases: none latent; trigger 400; destination track 400; unrelated track 700; group insert 300; nested 300 / 500 (inner and outer ducked); trigger in a latent group 500; a return (250) into the ducked group (300); the group's post / pre sends; an automated send at zero; a legacy song (LINE UP off); PERFORMANCE (trigger's insert out); STUDIO | **15 / 15 on time** (6 samples - the attack) | group read at the tracks' time: 291 early - caught |
| The longest read (4 x 16383 on a track, 2 x 16383 on the group: 98298 samples) | on time (8 samples); ring 131072 >= 65535 + 32767 + 512 (static_assert) | history cut to 50000: 48289 early - caught |
| Glides: G1 put into the duck while ducking; G1's latency 0 -> 300 | largest step 0.00156 / 0.00128 | 0.40000 / 0.00854 - caught |
| Allocations in process() | 0 (timing cases, glides) | - |
| Track reorder; suspension | same placement renamed; suspended, kept, named | - |
| Legacy track ducking table (CP17) and LINED UP table | unchanged; all on time | (ducktiming's) |

## 5. Legacy compatibility (COMPAT-024)

Legacy track duck: no DKGR, LINE UP off, saved again byte for byte. No duck: no DKGR, lines up. A new song's duck: v43, DKGR, LINE UP on.
A ducked group: DKGR, read back and played the same (0.0); planted (groups dropped as an earlier build would): 0.370 - heard. An older
reader refuses; damaged / optional / unknown-flag DKGR refused (3 / 3). A conflicting file (the trigger inside the ducked group) **opens,
not called damaged**, the duck suspended and named, saved again byte for byte. Routing hash `3c4c1b36663f5659` unchanged.

## 6. Bounce and resample responsiveness (ui2 "CP18 review s6")

Highlighted notes ALL FX and RESAMPLE with a probe plug-in: the dialog shows the render, the interface answers, a second start is refused,
CANCEL makes nothing and leaves the undo list; done: the new instrument in one undo step (AND THEN? asked), RESAMPLE sliced; the probe made
and released on the message thread, processed only on the render thread. **Limitation (unchanged):** creating / preparing an AU or VST3
happens on the message thread before the render; a slow one pauses the window for that moment. Cancellation stops at the next block (a
plug-in inside a block finishes it).

## 7. Plug-in failure and cancellation tests (ui2 "CP18 review s7", "s8", "s7 / s9")

Needed insert missing: nothing starts (named), BOUNCE ANYWAY makes INCOMPLETE T1-3 and says so; Mode C with a missing hosted synth: refused,
nothing replaced, no ANYWAY; a plug-in on a track the range doesn't play: ignored; NaN: refused (it reached the bounce flattened to silence -
refused as SILENT; BROKEN AUDIO when NaN reaches the result); silence: refused. Late CANCEL (render ended, not yet taken in): nothing made;
reopening BOUNCE keeps the running job; a mode changed on the panel under a running job: the result in the job's own mode. Range export: a
needed plug-in missing - nothing written until EXPORT ANYWAY; the guide opens with WARNING - INCOMPLETE. **Not verifiable on the host
side:** a plug-in that accepts its saved state or the sample rate but silently ignores it (JUCE reports neither) - only the audio checks
(NaN, silence) catch its effects. **Native AU / VST3: NOT RUN.**

## 8. Multi-lane export verification (EXPORT-001)

CP18's checks kept (aligned, one length, 16 / 24 / 32-bit, new folders, CANCEL writes nothing, song unchanged). The guide's claim checked
against the WAVs both ways: nothing on the master - EXACT, the files add up (2.4e-07); a DRIVE on the master - MASTER IS THE MIX, the DRIVE
named, the files' sum off by 0.853; knowingly incomplete - the warning first; NaN from a plug-in - refused or the silent lane named.
Whole-song SONG and STEMS unchanged.

## 9. Regression (Linux, run idle, code at `39c9d86`)

| Suite | Result |
|---|---|
| ctest 1 - 34, 35 (engine.all), 36 - 41 | **41 / 41** passed; heritage.baseline **152 / 152**, 0 changed, largest difference 0 |
| ui2_test (full, Xvfb + openbox) | **1863 / 1863 PASSED** (1858 + 5 new) |
| prv_file_test | ALL PASSED (COMPAT-024 new, EXPORT-001 extended) |
| routinglegacy | hash `3c4c1b36663f5659` unchanged |
| allocations | 0 in the counted duck processing |

Evidence: `docs/engineering/evidence/pw_2026-12-22/cp19/`. NEW-050 (VST3 DETACH window position) did not recur; kept open. No threshold
weakened, no test removed; one CP16 GUI check now waits for the (now asynchronous) highlighted bounce instead of three pumps and adds the
off-thread assertion.

## 10. Roadmap progress

| | Count |
|---|---|
| Positions mapped | 57 of 57 (19 blank) |
| Requirements | 52: **implemented 33 (63.5 %)**, partial 1 (38), audit / concept 5, not started 13 |
| Automated tests passed (Linux) | 33 of 33 implemented |
| Native validation passed | 25 (CP13 Mac build); 8, 10, 12, 13, 14, 33, 39, 40 need the next native run |
| Owner accepted | 0 |

Items 8 and 13 moved to implemented: their functional requirements are complete (D1 - D3 settled); native validation and owner acceptance
remain open and are not implied.

## 11. DSP-Lab verification status

DSP_LAB_SUBMISSION_PW_MIXER_CP18.md extended (items 19, 20 now measured; 25 - 34 added: group timing, the longest read, glides, reorder /
suspension, DKGR / legacy, the older bounce paths, plug-in safeguards, races, the export's mix check, allocations). **External DSP-Lab
verification NOT RUN.**

## 12. Native Mac candidate readiness

Ready to build when authorised - **not started**:

* **Version identifier:** 1.01.0-beta.3.1-pw.2 (label only).
* **Exact source:** `pw/programme` at code commit **`39c9d86`** (later commits documents only), on a new `integration/pw-cp19-mac` branch with
  the label as its unique commit, `[mac only]` (Windows not built).
* **Estimated duration:** one macOS job, about 40 - 55 minutes.
* **Expected cost / billing assumptions:** public repository on GitHub's standard macOS runner, which GitHub lists as free for public
  repositories - **expected $0, not confirmed from the account** (its billing pages can't be read here).
* **Native test scope:** ctest's engine-labelled suites incl. heritage (152); ui2_test's N / N summary incl. the real VST3 test plug-ins and
  Apple AU checks (TB7); the profile saved to evidence; then the owner's checklist (incremental).
* **Fallbacks kept:** the CP13 validation DMG (run 50937740186) and Mac R3 (run 49445325025).
* **Known limitations:** the plug-in lifecycle on the message thread (a slow AU / VST3 pauses the window briefly before a render); a
  plug-in that silently ignores its state or the sample rate isn't detectable by the host; Windows not built; nothing owner-accepted.

**No GitHub Actions packaging until Jamie authorises it.**

## 13. Owner walkthrough and acceptance checklist

PW_NATIVE_VALIDATION_CHECKLIST.md - the **Checkpoint 19** table (tests 53 - 62: group duck, refusals with the reason, exactly once, LINE UP,
a suspended file, the old bounce entries, a plug-in that can't load, bounce races, the export's report, export ANYWAY), after the Checkpoint
15 - 18 tables (incremental: only what's new or changed). The DUCK panel before / after: `docs/design/production-workflow/PW05_mixer/duck_cp19/`.

## Next

The remaining approved roadmap work in dependency order (items not started: 6, 7, 16 + 50, 21, 23 + 49, 24, 25, 27, 28, 41, 45, 47, 57;
item 38's list part), single stream, POLAR only - and the consolidated Mac-only candidate above as soon as it is authorised.
