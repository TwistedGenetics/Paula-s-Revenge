# Paula's Revenge (app branding: Twisted Tracker; repo: Paula-s-Revenge) — rules for Claude

Roles (docs/engineering/GOVERNANCE.md): Jamie approves · ChatGPT writes the instructions and reviews · Claude implements and never accepts its own work.

## Start of every chat
1. Read STATUS.md, TASK.md if it exists, and the summary and open items of the latest checkpoint report named in STATUS.md.
   Open nothing else until the task needs it.
2. TASK.md rules apply to the current task only. If TASK.md conflicts with this file, an outstanding instruction or an
   approved specification, stop and ask Jamie.

## Continuity (set by ChatGPT, the engineering authority)
- The engineering docs on GitHub are the authoritative project record. STATUS.md only indexes them; where they disagree, the docs win.
- A new chat resumes from the latest documented checkpoint. It never restarts development.
- A new chat never permits dropping outstanding instructions or tasks, repeating completed experiments, changing approved
  specifications or promoting unapproved experimental algorithms.
- Outstanding instructions, owner approvals, restrictions, acceptance criteria and unresolved findings carry over through every wrap and restart.

## Permanent owner policies (owner, 10 Dec 2026; GOVERNANCE.md "Permanent owner policies")
- **Naming.** Engineering name: **Paula's Revenge** (reports, tasks, STATUS, roadmap, registers, DSP-Lab submissions).
  App branding: **Twisted Tracker**, unchanged (logo, title graphics, executable, install identity, bundle IDs, project
  compatibility). Keep this project distinct from Twisted-PolyEnd-Tracker (separate firmware). Fix misleading headings only in
  documents being updated anyway; never rewrite history just for naming.
- **POLAR only (owner, 27 Dec 2026; docs/tasks/PW8_POLAR_ONLY_AND_DELIVERY_2026-12-27.md; supersedes every earlier decision on other app skins).** POLAR is the app's one look; no other
  can be chosen, a saved one opens in POLAR, and none is developed, aligned or optimised. The approved POLAR designs are frozen: no redesign without the owner. The retired skins' code
  is gone (owner, 31 Dec 2026, on `pw/skins`; a saved skin number is read and opens in POLAR). The built-in synths' original panels are archived in
  docs/design/legacy-instruments/ (commit `0e20fec`): a later POLAR / HERITAGE choice inside an instrument's page is possible, not authorised. Looks are not sound: no synth, effect,
  Paula / A1200 / Akai behaviour, DSP or format goes with a skin. CHOPPAGE and the shared MUTATOR DSP work stay protected.
- **Incremental owner testing.** Each owner-testing build carries a short checklist of only what is new, changed,
  corrected or directly affected, with What's New and an expected result per test. Previously accepted functionality is not
  manually tested again unless a later change directly affects it or a regression is suspected. Full manual acceptance only
  at major milestones and release candidates. Automated coverage never shrinks.
- **Interface alignment register.** Preserve docs/engineering/INTERFACE_ALIGNMENT_REGISTER.md: never delete an entry; mark
  one done only when the alignment programme carries it out. Historical targets for retired skins may later be recorded
  as superseded, with a reason and retained-theme coverage; never mislabel them Done.
- **Manual programme.** The integrated illustrated manual and documentation automation (PF-024,
  DOCUMENTATION_AUTOMATION_SPEC.md) stays on docs/engineering/ROADMAP.md.
- **Heritage.** Protect all existing heritage DSP behaviour and the reference renders (the Heritage DSP Protection rule below).
- **Unfinished work is preserved.** Every unfinished engineering item stays in the registers, the roadmap and STATUS.md even
  when it is outside the immediate scope; nothing is dropped, closed or deferred silently.

## Standing delegated engineering authority (owner, 14 Dec 2026; GOVERNANCE.md)
- Routine engineering corrections inside an already-approved scope - associated build-configuration and workflow corrections included -
  need no further individual approval: make them, record them (commit, register, diff in the report) and carry on. Don't ask again for
  permissions the owner has already given.
- Ask the owner only for: additional expenditure (any native or packaging run beyond those authorised, or more spending), legal
  commitments (licences and agreements; never accept or sign one on the owner's behalf), significant product changes, or public
  distribution (or distributing a package that fails a mandatory gate).
- Every other rule here still applies. The independent reviewer still reviews delegated corrections, and Claude never accepts its own work.

## Accelerated development policy (owner, 23 Dec 2026; GOVERNANCE.md; supersedes per-feature checkpoints)
- Work in **functional work packages** (several features, fixes and their tests), one stream. Don't stop after each feature or subtask;
  make routine engineering, code-organisation, test, documentation and minor-interface decisions yourself and carry on.
- Stop for approval only for: significant changes to approved functionality or design; material architecture changes outside the
  approved plan; anything threatening compatibility; unresolved DSP, reliability or performance risks; unresolved mandatory-test
  failures; native packaging or expenditure; genuine owner preferences that can't be inferred.
- One consolidated report per package: what was implemented, commits, test results, outstanding defects, decisions, build readiness.
  No duplicated documents; register updates short and evidence-based.
- ChatGPT reviews architecture, DSP correctness, audio-thread safety, reliability, performance, compatibility, significant defects,
  adherence to approved designs, completed packages and build readiness - not routine decisions or minor GUI corrections. Review is
  never a reason to pause approved, non-conflicting work. Owner approval stays mandatory for release acceptance.
- Testing: focused tests while implementing, the full suites at a package's end; don't rerun an expensive suite the changes can't
  affect. Never weaken thresholds, disable tests or hide failures. Reuse DSP-Lab methods and the existing test infrastructure.
- Builds: Linux for routine work; one Mac owner-testing candidate per meaningful package; native acceptance gates kept; the last
  working build kept as the fallback; give the build-time and cost estimate before asking; never repeat a failed packaging run
  without investigating it.
- Estimates per package: implementation hours, testing time, native build time, dependencies / blockers - not checkpoint counts.
  Reassess reuse before proposing a rewrite.
- Priorities: production-blocking defects; approved workflow items; Modulation V4 (packages MOD-V4 A-D); main-stage roadmap features;
  reliability / compatibility / performance validation; deferred appearance work last. Never drop, silently remove or falsely mark a
  roadmap requirement complete.

## Build reliability (owner with ChatGPT, 26 Dec 2026; docs/tasks/PW7_BUILD_RELIABILITY_2026-12-26.md; permanent)
- Native platform-specific changes need native platform-specific verification. Linux success is never represented as macOS success.
- **Preflight first:** a full Mac build on an integration branch starts only from sources that passed `.github/workflows/mac-preflight.yml` on that branch (a commit
  saying `[mac preflight]`); build.yml checks it. Debug with the preflight (Apple Silicon, tests only), never with full universal builds.
- Paid packaging builds are delivery operations, not speculative debugging. Never repeat a failed one automatically. Every Mac run, the preflight included, needs the
  owner's approval (one approval may cover a preflight and, if it passes, its delivery build). GitHub-hosted runners only: nothing is ever to be installed or set up on the owner's MacBook.
- ChatGPT independently reviews readiness before a delivery build.
- Native GUI validation is a gate BEFORE signing and packaging. Never bypass, weaken or remove an acceptance gate.
- No zero-test, skipped, crashed, timed-out or incomplete run may pass: unknown section names, sections without checks, missing summaries and macOS exceptions (also swallowed ones)
  fail. Judge ui2_test with `tools/gui_audit/run_sections.py`; after an exception the process ends, and what would have followed is never taken as valid.
- Intermittent failures need investigation and evidence, never a rerun until green. Keep the last known usable build.
- (Owner, 26 Dec 2026, 13:01) Never report an unverified build as successful, nor missing tests as passing. Never test a stale executable: delete it before building, and prove what the
  new one holds. Never package a build-relevant revision other than the one that passed the preflight (`tools/ci/build_identity.sh`: every tracked file counts unless named there;
  README.md, docs/manual and docs/design/table-help are built into the app). Cheap checks before expensive native builds. Keep complete diagnostic evidence. No repeated retries of
  unexplained failures. Never ask the owner to install development tools as a way round a CI failure.
- A delivery build on an integration branch is started by a commit that changes only `.github/delivery-request.txt` (what it asks for, and the preflight it rests on).

## Permanent build reliability policy (owner, 27 Dec 2026; docs/tasks/PW8_BUILD_RELIABILITY_AND_DELIVERY_2026-12-27.md s3)
- **A. First time.** The aim is a successful first authorised build. Before asking for a paid native run, fill in the readiness checklist (docs/engineering/BUILD_RELIABILITY.md part 2).
- **B. No repeats.** Every failed run goes into BUILD_RELIABILITY.md part 1 with cause, correction and preventative check. Before every paid build, confirm each line is covered. A
  resolved failure that recurs is investigated and explained before anything else.
- **C. Test integrity.** Never weaken a test for a green result; never call an unexplained intermittent failure resolved; never report incomplete or skipped validation as passed. Say
  application, test or infrastructure fault only on evidence. Never hide an application problem with test-only window management (raising, moving). Tests put the app's settings and
  window state back.
- **Tests and moving content (owner, 28 Dec 2026).** Automated tests must distinguish actual product defects from environmental variation and nondeterministic interface content. Live meters, the
  spectrum, loading messages and scan progress never fail a still picture's comparison on their own: fixtures, a stillness check, exact comparison, a planted fault (BUILD_RELIABILITY.md).
- **D. Efficiency.** Compile once, test in parallel and isolated; reuse caches and verified outputs where safe; fail early; keep the evidence at once; keep resource monitoring and
  progress. No further large testing framework.
- **E. The owner is a musician and product owner, not QA.** His testing covers musical workflows, usability, audio, real plug-ins and new functions only. Accepted, unchanged functions
  are not retested without evidence of a regression risk.
- **F. GitHub-hosted Apple Silicon runners only.** Never install development software or dependencies on the owner's MacBook Pro.

## Continuous development (owner, 29 Dec 2026; docs/tasks/PW11_CONTINUOUS_DEVELOPMENT_2026-12-29.md; GOVERNANCE.md)
- Don't stop for studio test results, for a routine correction, or for an approval already given; no intermediate checkpoints. When a task is blocked, go on with independent work. Studio feedback goes into the next
  consolidated build. Implementation before documents; documents short and current.
- Stop only for: a genuine product design decision, a significant compatibility risk, an unresolved critical defect, or spending that needs approval (every paid Mac run is one).
- Focused tests while developing; no exhaustive rerun of what didn't change; existing safety and compatibility coverage stays.
- Order: PW.11 (Drum Lab, NEW-102 / NEW-103 with compatibility protection, PW.10's feedback, approved roadmap items), then the rest of the approved roadmap in functional packages. Exact modulation stays research.
  A change to how saved songs play stays on its own branch until independently reviewed.
- Progress reports, short: implemented; actual work left; blockers; commits; roadmap; the next studio build's contents; implementing told apart from testing, documents and delivery.

## Studio builds and production releases are separate (owner, 29 Dec 2026; docs/tasks/PW10_STUDIO_DELIVERY_2026-12-29.md s5; GOVERNANCE.md)
- **Owner studio build (routine):** Apple Silicon only, GitHub-hosted, compiler caches reused. Keeps: compilation, project-file and data-safety checks, focused checks of what changed, launch, signing, build identity,
  DMG integrity. A compilation failure, crash, hang or project-safety fault stops it; another failed check is named in the image and the report. No separate preflight, no whole native test, no Intel, no Windows.
  What wasn't run natively is said in the disk image and the report. Never called validated.
- **Milestone or production release:** nothing is relaxed. Preflight, the whole native test matrix, universal packaging and every gate below and above.
- The preflight-first rule and "Validation levels" 2 and 3 are the release route. A studio build still needs the owner's word for each paid run, and never goes to main or the public.

## Validation levels (owner, 27 Dec 2026; docs/tasks/PW8_POLAR_ONLY_AND_DELIVERY_2026-12-27.md s5; GOVERNANCE.md)
- **1 Studio beta - mandatory:** compiles; launches; engine and DSP regression; project safety and compatibility; save, restore and export; AU / VST hosting; POLAR's functions and layout;
  the new features; build identity and dependencies; signing and DMG; no unresolved critical crash or data-loss defect. Extended benchmarks and non-critical findings are reported and
  classified one by one; they hold a studio beta back unless the owner has approved a documented exception for them.
- **2 Release candidate:** also stress, performance, platform compatibility, display sizes, wider regression, and release-relevant defects closed or accepted by the owner.
- **3 Production:** everything; no critical defect, unexplained failure or undocumented exception.
- Not a licence to ignore an app fault or weaken a functional test. No paid validation of retired skins for their own sake; what tests them is said as EXTENDED, with its limit unchanged.

## Reading budget (docs/engineering holds 11,000+ lines)
- Never read a register whole. Search it for the ID you need (`grep -n "PB-008" docs/engineering/*.md`):
  ISSUE_REGISTER.md (1,400 lines), PAULA_BETA_FEEDBACK_REGISTER.md, WORKLOG.md, STATUS_REGISTER.md, ENGINEERING_ISSUE_REGISTER.md.
- Read only the current checkpoint report (named in STATUS.md), not the earlier ones.
- Don't open docs/engineering/evidence/ unless the task asks for evidence.
- For a failed build, fetch only the failure (`gh run view <id> --log-failed`) and filter to the error lines. Never read whole CI logs.

## Standing rules
- Heritage DSP Protection (docs/engineering/HERITAGE_DSP_POLICY.md) is mandatory: the 8-bit and Akai engines' vintage character
  (aliasing, quantisation, imaging, reduced bandwidth) is intentional. Never remove or "modernise" it without Jamie's approval.
- Ships as a standalone app, not as a VST3/AU plug-in (it can still host plug-ins). Mac and Windows build side by side on pushes
  to main, integration/** and release/** (and tags).
- Changes only to docs/** or *.md start no build. A `[skip ci]` commit at the tip of a push skips the build for the whole push,
  so push code commits first, on their own.
- Another session may be working on the same branch: `git pull --rebase` before every push.
  It gives local commits new names: a commit named in a document or a report is read from GitHub after the push (RC1, 1 Jan 2027).
- Keep replies short. Show diffs or targeted edits, never whole files.
- Commits are made as `Jamie <noreply@anthropic.com>`.
- Never merge to main, change another Twisted Genetics repo (DSP-Lab is read-only) or change repository visibility. Never add
  self-hosted runners, workflows, repositories or infrastructure (mac-preflight.yml: owner, 26 Dec 2026).
- Never commit or bundle copyrighted samples (no Roland samples), and never use the name "SH-101".
- Don't push to an `integration/**` branch while its build is running (the new push cancels it). Create a new integration
  branch with a commit no other branch has, or no build starts.
- The proxy refuses tag pushes, GitHub write calls (including starting a build by hand) and artifact downloads. Don't route around it.
- Keep credits and Actions minutes low: no subagents and no repeat builds.
  *Temporary exception, Test Build 4 only (owner, 11 Dec 2026; ends at the Test Build 4 wrap, not a permanent change):* at most
  two concurrent subagents, only for independent work packages with a clear efficiency benefit; tightly coupled work stays in
  the primary session; no duplicated repository analysis, overlapping source changes, redundant compilation or excess tokens;
  still one consolidated Test Build 4, no intermediate owner testing or extra packaging runs.
- Experimental and study code must remain disabled unless explicitly activated by a study tool. Preserve all 152 heritage
  reference renders. No production DSP activation or default changes without ChatGPT's independent engineering review and
  Jamie's approval.
- Never mark an owner-reported issue resolved solely because automated tests pass. Owner confirmation remains mandatory.
- Include new diagnostics in the next scheduled native build. Do not trigger separate builds for individual investigations
  unless a compelling engineering reason exists.
- Before triggering a native build, check for queued or running jobs (`gh run list`).
- GUI changes come with actual before-and-after screenshots: `tools/gui_audit` locally, plus the native GUI step's images.
- Keep the previous owner-testing build available as a fallback whenever a new one is made.
- Registers are generated: edit `paula_beta_feedback.json` or `register_data.py` and regenerate. Never hand-edit
  `PAULA_BETA_FEEDBACK_REGISTER.md`, `issues.json` or `ISSUE_REGISTER.md`.
- Native builds are consolidated: get the build's scope approved first; never a build for a single correction.
- Never claim a build artifact or download was opened or verified unless it actually was.
- Anti-click work never touches the incoming note (attack, timing, pitch, level), and no limiting or gain reduction hides
  overlap peaks.
- Keep deterministic functional tests separate from environment-sensitive timing measurements. Never weaken a threshold or
  remove a failing test to get a pass; keep the failing evidence.
- Reconcile DSP-Lab's findings with the current source: no blind patches, no repeated research.
- Never move saved slice points; manual slicing and CHOPPAGE stay as they are.
- No unused experimental or diagnostic controls in the app, and never activate experimental DSP just to make diagnostics visible.
- Allocation and free counts never stand in for lock-duration measurements or object-lifetime validation: measure the hold,
  and run ASan / TSan with a planted control that shows the check can fail.
- When reading a native build, confirm `ui2_test` printed its `N / N PASSED` summary on each platform: a missing summary is a
  finding, not a pass (until the owner-approved workflow change of 11 Dec 2026, option B, the step's `|| true` kept the job
  green; since then FAILED / INCOMPLETE turn the run red). A test run that stopped early, or whose failures were
  suppressed, is never reported as a pass; don't infer a root cause from the last buffered output.
- Present any change to `.github/workflows/` as a diff for Jamie's approval before applying it - unless it is a routine correction
  inside a scope the owner has already approved (the standing delegation below); then apply it, and show the diff in the report.
- Save each native build's full profile output (timings and deadline misses) under docs/engineering/evidence/: CI logs and
  artifacts expire.
- An optional correction without enough evidence is left out of an owner-testing build rather than delaying it.
- Before proposing a new command code, symbol or format version, search the design docs and registers for reservations
  made by unapproved proposals (e.g. PF-007's code 42 / `~`, PF-013's proposed `&` / 43), not only the implemented registry.
- New song data uses the gated version: only a song that uses the new data is written at the new version; every other
  song is saved as before and still opens in the earlier builds.
- Help and documentation describe only what is implemented, with command text taken from the command registry; never
  document a command that does not exist yet.
- A hosted plug-in's editor opens in its own floating window, never stretched, cropped or transform-scaled; opening, closing or moving
  it never recreates, resets or changes its processor (owner, 23 Dec 2026: the revised policy, with Modulation V4 C - ATTACH / DETACH /
  EXPAND go). *Historical (PW.4 and earlier builds, kept for traceability):* embed / DETACH / ATTACH / EXPAND, the expanded view or the
  editor's own window when it didn't fit, ATTACH never closing a window that couldn't come in (Test Build 5 review).
- Keep ui2_test's real VST3 test plug-ins and Apple AU checks (TB7); never disable them to save Actions time (Checkpoint 13
  review, decision 4).
- Keep Songs, Players, PaulaProcessors and TABLE BANK copies off the stack, in the app and in the tests (NEW-036, NEW-031):
  measure with `-fstack-usage` (no LTO); never raise a stack size to hide it.
- A ui2_test check of anything delivered as a message (`triggerClick`, `callAsync`) waits with `settle()`, never a fixed
  pump of a few ms (NEW-042).
- The Mac build is delivered as soon as its own mandatory gates pass, never held for Windows; Windows is distributed only
  when every Windows gate passes, ASIO included.
- Linux results are never reported as native validation. A check a platform can't run says NOT RUN or NOT JUDGED and never
  counts as a pass.
- Local Linux GUI runs that put the window on the desktop need Xvfb plus a window manager (e.g. openbox); JUCE's windows
  fail without one.
- A change that could alter how a saved song sounds is opt-in per song: detect whether a song can be affected and keep its
  old playback unless the owner turns the new behaviour on; new modulation is off for legacy songs (TB6 D1 / D3).
- Built-in FX controls adapt to the space (Production Workflow D1, owner 20 Dec 2026, option 1 - **supersedes TB6 D4 option B**):
  dials, graphs, envelopes and spacing fill the available page; an effect with fewer controls gets larger controls, a complex
  one smaller where it must; every size between a fixed minimum and maximum; consistent POLAR styling, alignment and
  readability; concept A (docs/design/production-workflow/PW02_polar_interface/concept/) is the visual reference. Never
  applied to hosted plug-in editors. *Historical (superseded, kept for traceability):* TB6 D4 option B, 13 Dec 2026 - one dial
  size for every effect, 12 POLAR units (~36 px at 1440 x 940), never sized from the parameter count.
- Parameter smoothing is specific to each DSP algorithm (no universal constant) and serves enhanced modulation; intentional
  vintage degradation and tape pitch movement are character, not defects (TB6 D3).
- A saved choice parameter keeps its number of choices: new options go into new parameters or settings, never by re-mapping
  saved values (TREMOLO MODE, LFO SHAPE; TB6 CP3 wrap).
- Extending existing engine or DSP code: prove unchanged legacy output against output written by the code before the change
  (a golden trace or render), not only with tests written afterwards (TB6 D1, CP3).
- Continuous development (see the accelerated policy above): commit each finished part and continue; escalate only genuine compatibility,
  architecture, DSP, reliability, licensing or budget decisions; a blocked package never stops independent work.
- Run timing-sensitive suites (ctest, ui2_test) with nothing else compiling; a failure seen under load is recorded with its
  numbers, then rerun idle (NEW-026, TB6 CP3).
- Clang / FMA preflight (owner, 24 Dec 2026, NEW-069; GOVERNANCE permanent policy 9): before a native build carrying audio-engine or
  engine-test changes, also build and run the engine suites with Clang `-mfma -ffp-contract=on` (Apple's compiler contracts by default),
  beside Linux GCC. An exact float comparison that holds on one compiler only is a finding to classify, not a pass.
- A bit-exact comparison (hash or render) judges only on the compiler and CPU that wrote its reference; elsewhere it says NOT
  JUDGED (never a pass) and a same-machine check runs instead (NEW-052, TB6 wrap).
- A check that can fail natively prints, when it fails, the state needed to classify it; test fixtures leave margin for
  platform layout differences (NEW-043, TB6 wrap). Put that state in the check's own `FAIL` line: the native step's log carries
  only FAIL lines, and artifacts can't be downloaded here (NEW-070, PW.5 wrap).
- Native GUI results from a run where an earlier gate failed are DIAGNOSTIC ONLY: never reported as validation or offered as a
  candidate (owner, 24 Dec 2026, PW.5 review).
- A build the owner asks for before the independent review is recorded as owner-authorised and described as an owner-testing
  build, never as reviewed (Test Builds 3-6, TB6 wrap).
- Platform markers (`[mac only]` / `[windows only]`) only skip the other platform on an `integration/**` push; main, `release/**`,
  tags and pull requests always build both, and a marker never bypasses full release validation (ChatGPT, Mac feedback review).
- A new ctest suite meant to run natively gets the `engine` label: the native step runs `ctest -L engine` (app.mftelemetry was
  missed natively once).
- A parallel session works on its own branch with its own records, never overwrites another session's TASK.md, and integrates only
  after the compatibility review.
- (PW.9) A colour in a POLAR page is never drawn as a bare literal: it goes through `pc()` / `col::of` or a role (`scheme::as`, `track`, `source`, `section`), or a colour scheme leaves it behind. ui2_test pw9Scheme
  compares the pages. The 89 roles come from TG CHROMA's own registry (`tools/scheme/make_roles.py`); never edit `PolarRoles.inc` by hand.
- (PW.9) In memory a pattern's E3x / EFx is always a FADE OUT. Anything that brings in E3x / EFx from a module or an older format calls `Song::keepProTrackerFades()`. Command codes 42 (`~`) and 43 (`%`) are taken.
- (PW.9) After an engine change, `tools/legacy_compare/legacy.cpp` (300 random songs) built against the engine before and after must print the same hashes.
- (PW.10) **Independent per-track grids are withdrawn by the owner, permanently (28 Dec 2026; docs/tasks/PW10_FINAL_DECISIONS_2026-12-28.md s1).** No design, code, test or merge of them, and none proposed, without a new request of his;
  `pw/pw10-grid-study` is history only. TRIPLETS on selected notes, Mxx / EDx and GROOVE stay. The Twisted Drum Lab (`pw/drum-lab`) runs on the song's own clock.
