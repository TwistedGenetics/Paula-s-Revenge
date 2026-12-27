# PW.8 — Aligned mixer, DRAW editor, Keyboard Shortcuts, loading from the slots (26 Dec 2026)

**Development candidate for ChatGPT's review. Linux only: nothing here has run on a Mac, and no Mac build was started.** The PW.7 download is untouched.

## 1. Candidate
Branch `pw/pw8-polar`, code `3b0c1bb`, label `1.01.0-beta.3.1-pw.8`, on top of `pw/pw7-polar` `f762dfb` (PW.7's delivered app code and the build recovery's corrections included). Instruction: docs/tasks/PW8_AUTHORISATION_2026-12-26.md.

## 2. What changed
| | Change |
|---|---|
| PW8-A Mixer | Every strip follows one row plan, so inserts, sends, G keys, faders and meters are level whatever is loaded. COMPACT: inserts 1-3 and one key for 4-8. FULL: all eight. FADERS: none. Grey areas on SEND A / B and the master. The overflow key opens the channel's eight slots |
| PW8-B DRAW | CYCLE GRID 8 / 16 / 32, SNAP, Y SNAP, POINTS and FREE DRAW, a diamond on every slope, SELECTED SLOPE (BEND DOWN / LINEAR / BEND UP), SHAPE, RESET SHAPE, undo. The same editor for instruments and mixer channels |
| PW8-C Shortcuts | Help > Keyboard Shortcuts..., under All Commands...: 140 entries in nine groups, searched by words or keys, Mac and Windows, and where each works |
| PW8-D Inserts | The slots row on every insert page: 4 on an instrument, 8 on a channel. One click picks, a double-click or Return on an empty slot opens the loader, right-click manages. EFFECT and PLUG-IN keys gone |
| PW8-E Studio feedback | No new studio feedback has reached this session, so nothing was changed under it. A2, A8, A9 and D3 stay unconfirmed by the owner |

## 3. Pictures against the designs
evidence/pw8_2026-12-26/compare_*.jpg: design left, app right, at 1024 x 700, 1280 x 800, 1440 x 940, 1920 x 1080 and 2056 x 1224. Looking at them found two faults, both corrected in `71c6e3a`: marks covering the overflow key's words in ALL 16, and an empty instrument insert without its signal path.

Differences left on purpose:
- The app keeps its real keys (DUCK, LOW-END CHECK, METER, CLOSE...). The designs' demonstration keys were not copied.
- Lit grid and snap keys are POLAR's cyan; the design colours them like the source.
- PULSE and STEPS use steep edges 1/32 of a cycle wide.
- At 1024 x 700, and with MODULATION open, COMPACT and FULL strips scroll together. Names stay in sight.
- One click on an empty slot on a **mixer strip** still opens the loader (PW6-C03, agreed). The double-click is for the insert pages.

## 4. Tests (Linux)
| Check | Result |
|---|---|
| Interface suite, all sections | **2312 / 2312** on `3b0c1bb`, in the second of two runs. The first was 2311 / 2312: NEW-050, below |
| New sections | pw8Mixer 6, pw8Draw 22, pw8Keys 5, pw8Inserts 13: all pass |
| Five planted faults | All caught; removed again |
| Engine, file, profile and heritage suites | 45 / 45, on `71c6e3a`. `3b0c1bb` changes one interface function only |
| Other skins (0, 5, 11, 14) | **Not valid** (27 Dec): the program compared was built before PW.8. Redone: PW8_REVIEW_REPORT.md section 9 |
| Address and undefined-behaviour checks, new sections | No reports; 46 / 46 pass |

**NEW-050** (open since 13 Dec): a test plug-in's window opened at the top left, not over the app's window. PW.8 doesn't touch that code. Repeated in turn: PW.7 failed 1 of 8, PW.8 0 of 8. The cause is still not known; both logs are kept.

Seven older expectations were changed because the approved designs replaced what they described (folding inserts, the EFFECT / PLUG-IN keys). ChatGPT should read that part of `1da56cf`.

## 5. Compatibility
`Source/engine`, `SongFile.cpp`, `PluginProcessor.cpp` and `PluginHost.cpp` are identical to PW.7. No new song data and no format change: DRAW's bends use a value that songs already store. Grid and snap settings are kept only while the app runs.

## 6. Speed
evidence/pw8_2026-12-26/paint_pw7_vs_pw8.txt (whole window, 1440 x 940). HOME 7.7 to 8.4 ms, COMPACT 15.3 to 17.6, FULL 16.8 to 18.0, FADERS 9.6 to 10.9, mixer with MODULATION 12.9 to 15.5. The empty insert page 6.9 to 10.9, as PW.7 drew nothing there. HOME's 0.7 ms isn't explained. A repeated text measurement found here was removed (`3b0c1bb`). Audio code is unchanged. **Not measured on a Mac.**

## 7. Not done, not tested, still open
- Everything on macOS: trackpad and mouse drags on the diamonds, Mac keys, real AU / VST plug-ins, Retina, paint times.
- Still unproven from PW.7: second display, external drives, iCloud, real audio hardware, the Intel half.
- Open: NEW-050. Deferred: NEW-079, NEW-087 (FOCUS in the smallest window). Awaiting the owner: A2, A8, A9, D3 and every PW.8 item.

## 8. Roadmap
**49 of 52 requirements implemented**, 48 validated on Linux and on the Mac (PW.7's run), 0 formally accepted. Left: 27's per-track grid (partial), 34 Twisted Drum Lab (deferred), 25 animated logo (not started). PRODUCTION_WORKFLOW_REGISTER.md "Reconciliation, PW.8"; the recommended Beta 4 / 5 / 6 order is in ROADMAP.md.

## 9. Owner's checklist
PW8_OWNER_CHECKLIST.md, for the build once there is one.

## 10. Recommendation
Ready for ChatGPT's review. If it passes and Jamie approves: one Mac preflight, then one delivery build only if the preflight passes. PW.7's serious studio findings, if any, should go in first, so one build covers both. PW.7 took more than one preflight, so a first-time pass can't be promised.
