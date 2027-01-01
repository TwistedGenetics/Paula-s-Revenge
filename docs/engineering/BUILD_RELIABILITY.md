# Build reliability: past failures and the readiness checklist
Owner, 27 Dec 2026 (docs/tasks/PW8_BUILD_RELIABILITY_AND_DELIVERY_2026-12-27.md s3). Read and fill in part 2 before **every** paid Mac run. Add every failure to part 1.
Kind: APP = a fault in Paula; TEST = a fault in our tests; INFRA = the build machine.

## 1. Failed Mac runs since 21 Dec 2026
| Run | What failed | Kind and cause | Correction | What stops it coming back |
|---|---|---|---|---|
| 50927776563 (PW CP13) | Compile | TEST: a narrowing Apple's compiler refuses | The value converted | Clang pass over changed files; the preflight compiles first |
| 51175282633 (PW.2) | GUI 1874 / 1875 | TEST: a fixed wait raced a timer (NEW-042) | Bounded waits | `settle()` / `waitUntil`, never a fixed pump for a message |
| 51349989728 (PW.4) | GUI 1943 / 1946 | APP, display only: 0 dB shown as "-0.0" after fused arithmetic | Rounded before it is written | Clang / FMA run (rule 9) |
| 51568794160 (PW.5) | Engine 19 / 20 | TEST: exact zero expected after fused arithmetic (NEW-069) | Reviewed -140 dBFS bound on that path only | Clang / FMA run of the engine suites |
| 51600291308 (PW.5) | GUI 2024 / 2025 | TEST: a plug-in window put partly off the machine's small display, then rightly brought back inside (NEW-070) | 4d69fcb; passed natively in 51800112596 | `UI2_MAC_DISPLAY=1` |
| 51788505661 (PW.6) | Disk image; GUI checks | INFRA: disk image service busy (NEW-074). TEST: windows larger than the machine's display | Up to four tries, then a failure; windows fitted to the display | build.yml; `UI2_MAC_DISPLAY=1` |
| 51800112596 (PW.6) | One GUI check | TEST: a race (NEW-075) | Bounded wait | As NEW-042 |
| 51931947410 (PW.7) | Engine 177 / 178; GUI ended early | TEST: a bare program expected to count as a signed app (NEW-089). APP: an exception in our Mac window code (NEW-088; suspected then, shown by 51964168506) | 974c6bd | `signed_project_test.sh`; exceptions end the run and are named |
| 51951890448 (PW.7) | Machine stopped answering | TEST: helper copies ran the whole test again (NEW-091) | 9af4158 | A helper copy ends at once; processes and memory watched |
| 51964168506 (PW.7) | The runner's memory control; the PW.7 window code's crash shown | TEST: the memory limit read a figure that leaves out compressed memory. APP: the old code of NEW-088, run on purpose; it changed a window's class while macOS observed it. The new code passed 300 windows three times | 4667e20; 974c6bd | The window code runs first, on its own; memory read as macOS counts it |
| 51969622419 (PW.7) | Paint time; machine stopped answering | APP: property names and text shaped again for every cell (NEW-092). TEST: NEW-091 | e435081; 9af4158 | Paint budget check; NEW-091's control |
| 51981937420 (PW.7) | Machine stopped answering | TEST: NEW-091, explained here | 9af4158 | As above |
| 52098351126 (PW.8) | Whole test 2355 / 2362 | TEST (NEW-093): the test window became 1280 wide at full size on a display 1024 wide, and presses past its edge can't arrive. The scale was chosen from the size asked for, not the size macOS holds it to | First explained wrongly, see the next line | The next line |
| 52112416239 (PW.8) | Whole test 2355 / 2363 | TEST: NEW-093 again. My correction rested on a mechanism that gave the same seven failures on Linux but was not the Mac's: I had not looked for other display sizes that fit as well. Also NEW-094: MUTATOR's paint 46.2 ms, limit 43.9, cause not established | The final size first, then the scale; passed natively in 52135864162 and 52139830015 | `UI2_MAC_DISPLAY` at 681, 743 and 768; planted control. NEW-094: a retired skin; the owner put it outside a studio beta (27 Dec 2026). Measured and said, same limit |
| 52283409038 (PW.9) | Whole test 2395 / 2396; the same section alone | TEST (NEW-098): two pictures of a page compared pixel for pixel while parts of it moved by themselves: RADIO asking the internet for stations, the plug-in list scanning, the spectrum before its first reading. The Linux machine has no internet and no plug-ins, so it never showed | The test waits for the first reading, brings a station and a plug-in of its own, and compares only what is seen to be still. The spectrum's place reproduced to the pixel (386, 858, 1018 x 2) | Planted controls: one colour a shade wrong is caught on all 17 pages; UI2_PLANT_MOVING=1 gives the Mac's failure, =live a diagnostic only. Readiness line 13 |
| 52297927988 (PW.9) | Whole test 2394 / 2397; the same checks passed alone and with the other window sections in this run | TEST (NEW-099): three checks of the historical DETACH view read macOS's "unobscured" notice once, 150 ms after the window opened. The facts were right: shown, on this space, in front of the app. That the notice was only late is the likely cause, not proven: this machine was slower (949 s against 814). NEW-098 passed natively | Facts waited for, up to 5 s; the notice said, not judged, as for the product's own floating windows | `windowFacts` with planted wrong windows. Every native window and focus check gone through; when the notice is late the log says how late and what lies there. Readiness line 14 |
| 52682556235 (PW.13 studio; delivered) | `engine.drumlab` 12 / 13: the marker check, no late effect, song from its start | TEST: the check looks 40 samples before each hit; the first hit is at sample 1, so it read outside its own list. Linux happened to read a harmless value there. Shown on Linux: index -39, only in the two cases of this kind, the one the Mac named among them | The first hit has no "before" to look at | A check that looks back or ahead of a sound tests its bounds first |
| 52833317472 (PW.14 studio; delivered) | `pw14Choices`: with no audio running, a song change waited 338 ms, not 40 | APP, minor (NEW-109): a wait counted 1 ms sleeps as milliseconds; a sleep took about 8 there. Every other check of the section passed | By the clock | A wait is measured, never counted in sleeps; the check runs with 9 ms sleeps, so Linux shows it too |
| 53064382339 (RC1 preflight; nothing built) | EXPORT MP3; CHOPPAGE's breaks; the whole test in one process stopped at 3001 MB. 108 of 110 sections passed alone | INFRA: LAME not handed to the test machines (preflights are older than EXPORT MP3; the last was at PW.9). TEST: a fixed 60 ms wait. APP, minor (NEW-119): the manual laid out at every window size with HELP shut, so windows cost 2 to 5 times as much. MEMORY: likely the test program never letting the system's pool go; not shown | NEW-119, NEW-120 | What a section needs beside its program is handed over or the build stops; waits by the clock; the whole test is run in ONE process on Linux too before a Mac run |
| 53117320416 (RC1 delivery; nothing packaged) | One check of 1,896: the app's drawing 22.3 ms, limit 22.2. Everything before it passed, and all 110 sections alone | TEST: the drawing and the measure its limit comes from were timed at different moments, so a busy spell of a shared machine could meet one only. Shown on Linux with load made on purpose: 20 of 72 | NEW-121: timed together, the rule unchanged | A limit that goes with the machine's speed is measured at the same moment as what it judges, and is tried under load on Linux, with a planted slow app that must fail |

## Which checks stop what (validation levels: CLAUDE.md)
A studio beta stops on any failed check in `ui2_test`, the engine suites, project files, launch, signing or the DMG. Lines marked **EXTENDED** (today only MUTATOR's paint time) are measured, reported
with their unchanged limit and never called passed.

## What a test may stop a build for (owner, 28 Dec 2026; docs/tasks/PW9_RECOVERY_AND_DELIVERY_2026-12-28.md s3)
**Automated tests must distinguish actual product defects from environmental variation and nondeterministic interface content.**
- Mandatory gates: compilation; the app's launch; crashes and memory safety; the audio engine; project integrity and compatibility; core functions; genuine interface defects.
- Live meters, the spectrum, loading messages, scan progress and the like never fail a still picture's comparison on their own. Hold them still with fixtures, check that the picture is
  still before comparing, and compare exactly. What moves all the same is left out, said (EXTENDED) and never called passed.
- Every such comparison carries a planted fault: one that is really wrong must be caught in what is left.

## 2. Readiness checklist (every line answered with evidence in the build's report)
| | Before a paid Mac run | How |
|---|---|---|
| 1 | Compile risks | Changed files through Clang, warnings read; Mac-only code syntax-checked or in the preflight's first step |
| 2 | Native windows | Made at their final size, inside the display; window code runs first on the Mac |
| 3 | Keyboard and mouse | Full interface test, normal and `UI2_MAC_DISPLAY=1`; Cmd / Ctrl differences read |
| 4 | Small displays | 1024 wide, 681 **and** 743 high: `UI2_MAC_DISPLAY=681` and `=743`. The same machine type gives different free heights |
| 5 | Test isolation | Whole test together, and changed sections alone |
| 6 | Settings and window state | Every section starts from and leaves the run's own settings; windows closed; levels never raised |
| 7 | Dependencies | JUCE and ORT versions unchanged, or the change named |
| 8 | Signing and packaging | build.yml order unchanged; `tools/ci/test_ci_gates.sh` |
| 9 | Build identity | `tools/ci/build_identity.sh`; delivery only from sources that passed the preflight |
| 10 | Past failures | Every line of part 1 covered; none recurred, or the recurrence explained |
| 11 | Delivery-only steps | Anything the full build does and the preflight does not (Intel half, engine suites, page pictures, launch, disk image) looked at against the change |
| 12 | An explanation is not a proof | Before a paid run rests on a cause worked out on Linux: list what else would give the same result, and what in the Mac's own log tells them apart |
| 13 | What Linux doesn't have | A new test that shows pages: internet, plug-ins, sound devices and a slow first second change them on a Mac. Hold them still, or say why they can't matter |
| 14 | What the system tells us late | No native check reads a window's or the focus's state once after a fixed pause: `windowFacts` / `waitUntil`. After any native failure all checks of its kind are gone through, not only the one that failed |

## 3. Repeated compiling
The preflight compiles once and hands its programs to four machines. The delivery build compiles again because it is universal (Apple Silicon and Intel) and the
preflight is Apple Silicon only: the objects differ, so the cache can't be shared. Reusing them would mean building the two halves apart and joining them, a pipeline change that is
not needed now. The delivery build keeps its own cache between runs.
