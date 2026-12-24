# Modulation V4 — package C (hosted plug-ins): package report

Date: 24 Dec 2026 · Branch `pw/mod-v4` (code `3973bca`) · Plan: `MODULATION_V4_PLAN.md` rev 2. Results are from Linux only; nothing has been built natively.

## 1. What was implemented

| Part | Commit | What |
|---|---|---|
| C1 | `4845412` | **Hosted parameters by ID.** A bank route on a plug-in's parameter carries the parameter's ID (VST3 / AU, through JUCE's `HostedParameter::getParameterID`). Whenever the plug-in loads or changes, the route's index is found again from the ID. The index is only a diagnostic, never a silent fallback. If the plug-in hasn't got the ID, the route is kept but moves nothing; it is said and listed in the overview (MISSING HOSTED PARAMETERS). IBNK / MBNK layout 2 (layout 1 still read) |
| C2 | `3973bca` | **Floating editors only (M-9; CLAUDE.md's revised editor rule).** A hosted plug-in's editor always opens in its own window, at its own size, never stretched, cropped or scaled. ATTACH / DETACH / EXPAND are gone from both the FX page and the instrument page. The key reads **OPEN PLUG-IN WINDOW**, or **PLUG-IN WINDOW: IN FRONT** while the window is open. A window closed by hand stays closed (leaving the page and coming back doesn't reopen it). OPEN brings it back at the position it had. Opening, closing and moving the window never remakes the processor |
| C2 | `3973bca` | **The exposed-parameter list (`ui/PluginParamList`)** fills the room the embedded editor had, on the FX page and the instrument page. It shows every parameter with its value, and mapped ones are marked M. It has a search box and **LEARN**: move a control in the plug-in's window and it is picked here. Right-click a parameter for **MAP MODULATION** (the bank of whoever owns the plug-in, by the parameter's ID) or **AUTOMATE**, which opens its lane |
| C3 | `3973bca` | **Automation lanes by parameter ID.** A lane drawn or recorded on a hosted parameter keeps the parameter's ID. It is found again on load or change in the same way as routes. A missing one is kept and not played, and listed. The ID is saved in the optional chunk **LPID** (v43). Only a song with such a lane writes it, so every other song saves byte for byte as before. An earlier build passes LPID over and plays those lanes by their index, as it always did. Damaged or unreadable LPID data is left out and said, never half-applied |

## 2. Tests (Linux, idle)

- **ui2_test 1966 / 1966** (full run, evidence `ui2_full_c_parts2_3.log`). The `modv4Floating` section has 5 checks:
  - the editor opens in its own window, at its own size (480 x 220) and untransformed; no EXPAND;
  - the parameter list: listed, searched, LEARNed from a control moved in its window, mapped by ID from the right-click, AUTOMATE offered;
  - closed by hand it stays closed; OPEN brings it back where it was; the plug-in is never made again;
  - a plug-in instrument: its own window, its parameters in the instrument page, MAP MODULATION, and AUTOMATE opening its lane;
  - a lane on a plug-in parameter: it carries `"tone"`; when renumbered, it is found again by the ID; with an ID the plug-in hasn't got, it is kept, not played and said; with the ID restored, it plays again.

  `modv4Map` check 10 (C1's identity check) passes too. After its final edit (the window-size check), the section was rerun alone: 5 / 5.
- **The engine and file tests:**
  - modbank 1-14, 0 failed. Case 14 is new: a lane marked missing gives exactly the lane-less sound, and an ID alone changes nothing.
  - modgolden, autotiming, songops and instworkflow: 0 failed.
  - Heritage: 152 / 152 unchanged (largest difference 0).
  - File tests: ALL PASSED. COMPAT-029 is new: no LPID without an ID; read back and saved again byte for byte; an earlier reader passes it over; unknown layout, damaged and short data each left out and said.
- **Not rerun:** the full ctest. C's engine changes are one line in the player (skip a missing lane), the lane's ID field and the LPID chunk, and the affected groups above were run. The full ctest is D's regression.
- **Screenshots:** before (the embedded editor, rendered by the historical sections) and after (the floating window, with the list in the page) are in `docs/engineering/evidence/modv4_c_2026-12-23/`.

## 3. Decisions (engineering, within the plan) — for the review

- **The historical editor sections run their historical presentation.** editorReproduction, editorPresentation, expandedEditorView, nativeEditors and instrumentBackgroundLoad each set `PluginEditorArea::floatingOnly = false` for their own run. They keep testing the code they were written for, including the real VST3 test plug-ins and the AU checks (TB7), none of which are disabled. This is not the plan's rewrite of their ~97 references.
  - The floating policy itself is covered by `modv4Floating`.
  - The embed path is still in the source, but nothing in the app reaches it.
  - **For the review:** keep the historical sections as they are, or remove the dormant embed path and rewrite those sections to the floating policy (a larger change, which would carry the real-plug-in checks over). Until then, nothing in the app depends on the embed path.
- **LPID is optional, not REQUIRED.** An earlier build that ignores it plays those lanes by index. That is exactly what it did before, so no saved song's sound changes in either build. A song made before C has no IDs and plays as before.
- **The status line during LEARN.** The plug-in's own change notification also picks the control in the AUTOMATION list, and its status line can arrive after LEARN's. The picked row in the list is the reliable sign. The test reads LEARN's line at the moment it is set.

## 4. Outstanding (carried into D)

- From B: the MiniBar rings, M-10 PREVIEW, and the M-5 owner decision (the dock as default; retiring the device tabs).
- The review question in s3 (the historical editor sections vs removing the embed path).
- D: full regression (ctest, ui2, heritage, file tests, the compatibility corpus); the DSP-Lab package; CPU / memory at 63 x 9; README / walkthrough; one consolidated report; a Mac candidate only on the owner's build authorisation.

## 5. Build readiness

No build was made. The owner asked for one consolidated candidate after D. ChatGPT's review covers parameter identity (the ID as the authority, the missing-route and missing-lane rules), the LPID chunk's compatibility, and the floating-only change. None of it holds up D.
