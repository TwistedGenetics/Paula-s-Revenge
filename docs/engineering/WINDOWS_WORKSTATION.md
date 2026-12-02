# Testing Paula's Revenge on the Windows i9 workstation (optional, owner-run)

For additional local testing on the owner's Windows desktop (Intel i9, 64 GB). Nothing here is required for a beta, nothing is
assumed to be installed yet, and **nothing here connects the machine to GitHub as a runner** — GitHub-hosted runners stay the
build infrastructure. Results go back as feedback through ChatGPT ("Paula Performance: …" with the summary lines asked for below).

## 1. One-time setup

| Tool | Where | Notes |
|---|---|---|
| Visual Studio 2022 (Community is fine) | visualstudio.microsoft.com | workload **Desktop development with C++** (MSVC, Windows SDK, CMake) |
| Git for Windows | git-scm.com | also gives Git Bash |
| CMake 3.22+ | included with VS, or cmake.org | |
| Python 3 (optional) | python.org | only for the helper scripts in `docs/engineering` and `tools` |

Open **x64 Native Tools Command Prompt for VS 2022** for everything below.

```
git clone https://github.com/TwistedGenetics/Paula-s-Revenge.git
cd Paula-s-Revenge
git checkout integration/beta-2          (or the release branch being tested, e.g. release/private-beta-2)
git log -1 --format=%H                    (note the commit: every result is reported against it)
```

## 2. Build the application and the tests

```
cmake -B build -S . -G "Visual Studio 17 2022" -A x64 -DPRV_STEMS=OFF
cmake --build build --config Release --parallel 16
```

JUCE is downloaded on the first configure. The app is `build\PaulasRevenge_artefacts\Release\Standalone\Paula's Revenge.exe`.
`-DPRV_STEMS=OFF` leaves out STEMS (it needs ONNX Runtime); add `-DPRV_STEMS=ON` to include it. Release settings are the default —
don't add `-DPRV_DEV_FAST=ON` for anything you report as a performance result (it turns off link-time optimisation).

## 3. Full regression (ctest)

```
ctest --test-dir build -C Release --output-on-failure -E profile
```

Expect every test to pass (15 at Beta 2 checkpoint 2). Report: the last 20 lines, and the full output of any failure.

## 4. Heritage audio validation

```
ctest --test-dir build -C Release -R heritage.baseline -V
```

Expect `heritage baseline: 152 cases, 0 changed, 0 missing; largest difference 0` and `HERITAGE BASELINE UNCHANGED`. Any other result
is a finding — report it verbatim; never regenerate the reference (`prv_heritage_test write`) to make it pass.

## 5. Extended stability (soak)

```
build\Release\prv_soak_test.exe 120 C:\PaulaSoak\run1
```

Two hours in real time (128-sample blocks at 48 kHz, ~20 edits a second, autosave every 30 s). Close other heavy programs; leave the
machine awake (Power settings: never sleep). Output: one line per minute, `soak_minutes.csv`, `soak_slow_blocks.txt`,
`soak_lock_holders.txt` in the folder. Report the final summary block (blocks, deadline misses wall clock and CPU time, longest lock
wait, autosaves written / failed, non-finite, memory growth) and attach `soak_minutes.csv`. Variants: `set PRV_SOAK_MIDI=8` (a
controller hammering the input), `set PRV_SOAK_NOEDIT=1` (playback only, the baseline).

## 6. Audio-lock measurements (PR-AUD-001 / PR-AUD-018)

```
ctest --test-dir build -C Release -L profile -V > lock-profile.txt
```

The lock's longest holds on a 184 MB song (each section in its old form and its narrowed one) and the PR-AUD-018 wait study.
Measurements, not pass / fail: attach `lock-profile.txt`. CI records the same on GitHub's runners; the i9 adds a fast desktop.

## 7. CPU profiling

- **Windows Performance Recorder** (built in): `wpr -start CPU`, run the soak for 5 minutes or play a heavy project in the app, then
  `wpr -stop paula.etl`. Open `paula.etl` in Windows Performance Analyzer (Microsoft Store) → CPU Usage (Sampled) → filter the process.
  Send the top 20 functions of the audio thread (the thread with the most samples in `processBlock`).
- Or **Visual Studio**: Debug → Performance Profiler → CPU Usage, target the app or `prv_soak_test.exe`.
- In the app: **Help ▸ Save Diagnostics Report…** writes a text file to the desktop with the audio load, deadline misses and lock
  waits as measured inside the app, the audio device and the log; attach it.

## 8. Offline rendering consistency

- Automated: `ctest -C Release -R "beta.journeys|engine.all"` — every beta fixture rendered twice must be byte-identical, and renders
  through different block sizes bit-identical.
- A project of yours: RENDER WAV twice to two names, then in PowerShell `Get-FileHash a.wav, b.wav` — the hashes must match (plug-ins
  that are themselves random excepted: note which plug-ins the project uses).
- A failing disk: render to a nearly full USB stick — the app must say the render failed and leave the previous file of that name as
  it was (NEW-025).

## 9. Memory monitoring

- During a soak or a long session: PowerShell
  `while ($true) { Get-Process "Paula's Revenge","prv_soak_test" -ErrorAction SilentlyContinue | Select Name,@{n='MB';e={[int]($_.PrivateMemorySize64/1MB)}}; Start-Sleep 60 }`
  — a steady climb over an hour of ordinary use is a finding.
- Or Performance Monitor (`perfmon`): Process ▸ Private Bytes and Handle Count for the app, logged every 60 s.
- The soak itself fails on growth over 64 MB after its first minute.

## 10. What to send back

The commit hash; Windows version; the CPU / RAM; for each section run, the summary lines named above and the files named. Use
"Paula Performance:" for timing or memory findings and "Paula Bug:" for failures — they go into the beta feedback register as written.
