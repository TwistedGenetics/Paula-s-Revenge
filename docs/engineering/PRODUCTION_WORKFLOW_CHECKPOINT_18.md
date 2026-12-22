# Paula's Revenge - Production Workflow Checkpoint 18 (the CP17 review)

22 December 2026. Branch `pw/programme`. Engineering name Paula's Revenge (app branding Twisted Tracker, unchanged; not the
Twisted-PolyEnd-Tracker firmware). Task: the Checkpoint 17 independent review (docs/tasks/PW_CP17_REVIEW_2026-12-22.md, word for word).
Single stream, POLAR only; no deferred appearance work; no GitHub Actions build started. Everything here is **implemented and tested on
Linux** - not native validation, not owner acceptance, and not accepted by this report (Claude never accepts its own work).

## Summary

| Review section | State at CP18 |
|---|---|
| s2 FULL / FADERS | kept as accepted in principle; no redesign; modes change no audio or song data (unchanged, tests kept) |
| s3 group automation / modulation | every modulator route on a group send is a routing edge, **on or off**; modulator edits that would loop refused on a copy; lane / routing / undo / redo checked (779aee3) |
| s4 ducking rule 1 | **detailed design** `PW_DUCK_RULE1_DESIGN.md` - integration **waits for the owner's agreement** to the routing restrictions |
| s5 corrected timing | lined-up track ducking **in the engine, inactive and unsaved** (all 10 timing cases on time, latency changes crossfaded, 0 allocations); legacy policy **an owner decision** |
| s6 bounce responsiveness | hosted-plug-in bounces render on their own thread; lifecycle on the message thread; CANCEL answers at once (5914741) |
| s7 bounce transactions | nothing committed from a render the song changed under (edits, undo, redo, loading; closing the window) (5914741) |
| s8 bounce design | recommendations followed (A / B / C order, Mode A default, NORMALISE **OFF** by default, no destructive preselection, WHAT HAPPENS, Cmd+B) - owner acceptance pending (72db60a) |
| s9 multi-lane export | RENDER WAV - **THE HIGHLIGHTED RANGE** (6647a1d, 0079302) |
| s10 DSP-Lab | `DSP_LAB_SUBMISSION_PW_MIXER_CP18.md` (items 15 - 24) - **NOT RUN** |
| s11 regression | ctest 41 / 41, ui2_test 1858 / 1858, heritage 152 / 152, legacy hash unchanged, 0 allocations |
| s12 documents | registers, roadmap, status, checklist (tests 47 - 52), governance updated |
| s13 Mac candidate | **not built**; waits for the ducking decisions (s4 / s5) per the review's order, then the owner's authorisation |

## 1. Implementation summary and commits

| Commit | What |
|---|---|
| `5914741` | s6 / s7: every bounce renders on its own thread; hosted plug-ins made, prepared and destroyed on the message thread, only played on the render thread through non-owning stand-ins; CANCEL stops at the next block, discards the render, releases the plug-ins; the live song must still equal the rendered one (plug-in states captured again) and the scope must still be valid, else "NOTHING MADE: THE SONG CHANGED WHILE IT RENDERED - BOUNCE AGAIN TO SEE WHAT WOULD HAPPEN NOW" |
| `72db60a` | s5 / s8: lined-up ducking in the engine (`DuckSettings::aligned`, a gain ring read at the tracks' alignment, crossfaded when the alignment changes; off and unsaved - legacy bit-identical); NORMALISE OFF by default |
| `779aee3` | s3: `modMovedSends` counts every modulator's routes (on or off); `ModPage::edit` probes a copy and refuses an edit that would loop ("NOT CHANGED: ...") |
| `6647a1d` | s9: RENDER WAV - THE HIGHLIGHTED RANGE (`RangeExportPanel.*`, `rangeSong`, `RangeExport`, `newLaneFolder`); the held-plug-in code shared with BOUNCE (`RenderPlugins.h`); EXPORT-001; GUI check; screenshots |
| `0079302` | s9: a cancelled range export removes its new empty folder in the renderer itself (also when the app quits mid-render) |
| `ab4abb8` | s5: the lined-up read counted for allocations while processing (latency change included): 0 |

No change to heritage DSP, to the 152 references, to saved-song formats (no new chunk: `aligned` is not saved yet) or to `.github/workflows/`.

## 2. Ducking (s4 / s5)

**Timing - implemented, inactive.** With `aligned` on, a ducked track's gain is read `alignNow` samples back from a 2^17-sample ring the
duck envelope writes every block, so the dip meets the trigger as heard. Measured (`ducktiming`, the CP17 table A - J): **every case on
time, within the 6-sample attack** - including B / C / D, which the legacy read leaves 394 / 394 / 691 samples early (legacy table
unchanged). A latency change while ducking (0 → 400 samples at block 30): largest gain step 0.00007 per sample, the same as before the change;
planted (no crossfade): 0.02660 - caught. **0 allocations** while processing. Evidence `evidence/pw_2026-12-22/cp18/ducktiming_linux.txt`.

**Rule 1 - designed, not integrated.** `PW_DUCK_RULE1_DESIGN.md`: G1 - G8 as duck destinations (one key for "duck the bass group from the
kick"); a ducked group dips after its inserts, lined up at its output time (`alignNow + gOut`); every path ducked exactly once at its
outermost destination; `prv::duckrules::check` on a copy before every relevant edit, over active **and potential** edges (sends automation
or a modulator can move); refusals name the tracks / groups / returns involved and give the practical fix; triggers can't reach a ducked
group by any route (direct, nested, FX send into a return routed into the group, moving sends) - the selection is prevented with the reason;
a conflicting file opens with that duck suspended and explained, **never described as damaged**, the file unchanged. Tests planned there
(s7). **Integration waits for the owner's agreement** (review s4: "Obtain final owner agreement to these product-level routing restrictions
before final integration").

**Legacy timing - owner decision.** The review recommends: existing songs keep their timing with a per-song LINE UP; new songs lined up;
saved with the song; never silently altered. Not applied - "This remains an explicit owner decision."

## 3. Bounce responsiveness and cancellation (s6)

Rendering is separated from plug-in lifecycle: the dialog makes and prepares every hosted plug-in the render can use on the message thread
(with its saved state), hands each to the render thread once as a non-owning stand-in, and destroys them on the message thread after the
render thread has been joined. No nested message loop; no lifecycle call off the message thread; the render thread only calls process /
reset / parameters, as an audio thread does. Measured with a probe plug-in (ui2 "CP17 review s6"): 2 instances (one finished bounce, one
cancelled) each made, prepared and destroyed on the message thread; 322 blocks processed on the render thread, **0 on the message thread**;
while rendering the window keeps pumping and CANCEL (clicked) stops it - nothing made, undo list untouched, plug-in released.
**Limitation (documented):** making and preparing an AU / VST3 still happens on the message thread before the render starts - a plug-in
that is slow to instantiate pauses the window for that moment (as loading it into a slot does). **Native AU / VST3 behaviour is NOT RUN**
- the claim is Linux with a probe plug-in (checklist tests 47 - 49).

## 4. Transaction protection (s7)

At commit the dialog captures plug-in states again and compares the live song's bytes with the rendered copy's, and re-checks the scope.
Any difference: nothing made or replaced, a fresh decision needed, the mode never changed silently; one-step undo preserved. ui2 "CP17
review s7": an edit during the render (mode A and mode C), an undo, a redo, another song loaded - **nothing made, the undo list only the
user's own steps**; the window closed while rendering - stopped in under 5 s, nothing left (probe instances 0). All pass.

## 5. Multi-lane range export (s9)

RENDER WAV now offers **THE HIGHLIGHTED RANGE (A WAV PER TRACK, LINED UP)...** (nothing highlighted: the whole block on screen). Its POLAR
page lists every file it will write and what each holds - a file also inside a group's file in amber ("IMPORT ONE OR THE OTHER") - and the
new folder; RATE (the session's / 44100 / 48000 / 96000 Hz), BIT DEPTH (16 / 24 / 32-bit float), CHOOSE WHERE..., EXPORT, CANCEL with
progress. Output: a WAV per highlighted track that plays, SEND A / B, each group the tracks reach, the master, `00 LANES GUIDE.txt`; all
from the range's first line with plug-in delay trimmed alike, one length with tails; always a new `<name> LANES` / `LANES 2` folder. The
song, its sequencer and instruments are not changed and no undo step is made. BOUNCE stays focused on instruments; whole-song SONG / STEMS
unchanged (D9 preserved).

| Check | Result (Linux) |
|---|---|
| EXPORT-001 (300-sample plug-in on track 1; block 0 lines 8 - 23, tracks 1 - 3) | the guide's files sum to the master **2.4e-07** (peak 0.46; planted - adding the files already inside a group: 0.352, caught); one length; track 1's first sound at sample 14 (latency trimmed); 24 / 16 / 32 bits as chosen; progress to 1.00; new folders LANES / 2 / 3; CANCEL: no folder left; song bytes unchanged |
| ui2 "CP17 review s9" (in the app, probe plug-in) | 6 WAVs at 48000 Hz / 24-bit, one length, the guide; CANCEL while rendering writes nothing, the window answering; plug-in made / released on the message thread, played on the render thread; a second export into a new folder, the first untouched; song, pattern, undo list unchanged |

Screenshots (`gui_audit GA_PW18R`, 1440 x 940 and 2560 x 1440): `docs/design/production-workflow/PW08_bouncing/app_cp18/` - `0_before`
(RENDER WAV's two choices, drawn by the same ChoiceBox with the previous list) / `1_after` (three), the page, options changed, rendering,
cancelled.

## 6. Regression (Linux, run idle)

| Suite | Result | Code |
|---|---|---|
| ctest 1 - 34 and 36 - 41 | 40 / 40 passed (heritage.baseline: 152 cases, 0 changed, 0 missing, largest difference 0) | `0079302` |
| ctest 35 engine.all | 1 / 1 passed (after `ab4abb8`, the only later change, which is in this suite) | `ab4abb8` |
| ui2_test (full, Xvfb + openbox) | **1858 / 1858 PASSED** (1854 at CP17 + 4 new: s3, s6, s7, s9) | `0079302` (GUI code unchanged since) |
| prv_file_test | ALL PASSED (EXPORT-001 new) | `0079302` |
| routinglegacy | render hash `3c4c1b36663f5659` unchanged | `0079302` |
| allocations | 0 in the lined-up duck read; the mixer's existing counts unchanged (engine.all) | `ab4abb8` |

Evidence: `docs/engineering/evidence/pw_2026-12-22/cp18/` (ctest, ui2_test, file test, ducktiming, routinglegacy). NEW-050 (the VST3 DETACH
window placed at 65, 84 once at CP17) did **not** recur in this full run; kept open, its recurrence recorded, the test unchanged. No threshold
weakened, no test removed.

## 7. DSP-Lab (s10)

`DSP_LAB_SUBMISSION_PW_MIXER_CP18.md` extends the CP17 package with items 15 - 24: corrected timing (tracks) and latency change, the
exactly-once study, loop rejection incl. potential edges, rule 1 validation and trigger exclusion (**NOT IMPLEMENTED** - planned measurements
only), bounce transactions, cancellation / cleanup, multi-lane alignment and nulls, legacy. Tolerances and negative controls kept;
sample-accurate alignment kept apart from display-frame metering. **External verification NOT RUN.**

## 8. Progress (s12)

| | Count |
|---|---|
| Positions mapped | 57 of 57 (19 blank) |
| Requirements | 52: implemented 31, partial 3 (8, 13, 38), audit / concept 5, not started 13 |
| Automated tests passed (Linux) | 31 of 31 implemented |
| Native validation passed | 25 (CP13 Mac build); everything changed since needs the next native run |
| Owner accepted | 0 |

Item 8 moved forward (responsive bounces, transactions, multi-lane export) and item 13 (lined-up timing, rule 1 design); neither changed
category.

## 9. Owner decisions needed

1. **Rule 1's routing restrictions** (PW_DUCK_RULE1_DESIGN.md s2 - s5): refuse choices that can't be ducked exactly once, with a message
   naming the parts and the fix; a duck trigger can never pass through a ducked group (by any route). Agree, or name what to change.
2. **Legacy ducking timing:** keep existing songs' timing with a per-song LINE UP and line up new songs (the review's recommendation), or
   correct every song.
3. **Bounce design recommendations** (s8): A / B / C order, Mode A default, NORMALISE OFF, explicit CLONE AND REMAP / REPLACE EVERYWHERE,
   Cmd+B and the context-menu entry - accept or change.
4. **Mac build authorisation** - only once the candidate of s13 is complete (section 10).

## 10. Mac candidate readiness (s13)

Not built. The review's order puts the completed ducking work before the candidate, and that waits for decisions 1 and 2. Once they are made
and implemented (group ducking with rule 1, the timing and legacy policy, DKGR, the planned tests), the proposed candidate is:

* **Version identifier:** 1.01.0-beta.3.1-pw.2 (label only).
* **Source:** the `pw/programme` code commit at that point, on a new `integration/pw-cp18-mac` branch with the label as its unique commit,
  `[mac only]` (Windows not built).
* **Estimated duration:** one macOS job, about 40 - 55 minutes.
* **Expected cost / billing assumptions:** public repository on GitHub's standard macOS runner, which GitHub lists as free for public
  repositories - **expected $0, not confirmed from the account**.
* **Native test scope:** ctest's engine-labelled suites incl. heritage, ui2_test's N / N summary with the real VST3 test plug-ins and Apple
  AU checks, the profile saved to evidence; then the owner's checklist tests 25 - 52 (incremental).
* **Fallbacks kept:** the CP13 validation DMG (run 50937740186, SHA-256 b9569edc...bb43) and Mac R3 (run 49445325025).
* **Known limitations (today):** group ducking not integrated; lined-up track ducking inactive; real AU / VST3 bounce behaviour only
  checked natively by the owner's tests; Windows not built; nothing owner-accepted.
* **Owner walkthrough:** PW_NATIVE_VALIDATION_CHECKLIST.md, Checkpoints 15 - 18 tables.

**No GitHub Actions packaging without the owner's explicit authorisation.**

## 11. Next

While decisions 1 - 3 are open: the remaining priority-3 roadmap items in dependency order (unrelated to ducking and bounce), keeping this
stream single and POLAR-only. After decisions 1 and 2: group ducking with rule 1, the timing and legacy policy, DKGR and the tests of
PW_DUCK_RULE1_DESIGN.md s7; then the consolidated Mac-only candidate on the owner's authorisation.
