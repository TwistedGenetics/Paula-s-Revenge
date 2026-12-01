# Paula's Revenge — Private Beta 1: owner testing guide

For: Jamie (product owner). Purpose: the checks only real hardware can do, before you approve private-beta use (gate PB-7).
Everything here is what the automated tests **could not** do: real audio interfaces, real AU / VST3 plug-ins, real macOS / Windows
security prompts, and your ears. About 2–3 hours for the essentials (sections 1–6), more if you go through the optional ones.

Write down the build you are testing first: the package name, its SHA-256 (from `SHA256SUMS.txt` next to it), and the commit and CI
run it came from (both in `PRIVATE_BETA_RELEASE_NOTES.md`). The app writes the same identity — `1.01.0-beta.1 (commit …)` — at the
top of every DIAGNOSTICS report (`Help > Save Diagnostics Report...`) and log; check it matches the notes.

---

## 1. Install and launch (journey 1)

### macOS (Apple Silicon or Intel)

The beta is **ad-hoc signed and not notarised** (the repository has no Developer ID). macOS will refuse to open it the first time.
Use Apple's own per-app route — you do **not** need to change any system-wide security setting, and you should not.

1. Unzip `PaulasRevenge-macOS.zip`. Drag `Paula's Revenge.app` into `/Applications`.
2. Double-click it. macOS says it can't be opened (or can't check it for malicious software). Click **Done** / **Cancel**.
3. Open **System Settings > Privacy & Security**, scroll to the Security section: it names Paula's Revenge with an **Open Anyway** button.
   Click it, confirm with your password or Touch ID, then **Open**. macOS remembers the choice for this app only.
4. (Alternative, the one in INSTALL.txt: `xattr -dr com.apple.quarantine "/Applications/Paula's Revenge.app"` in Terminal. This also
   affects only this one app. Use one or the other.)
5. When you first use SAMPLE (record), macOS asks for microphone / audio-input permission: allow it.

Record: macOS version, Mac model (Apple Silicon / Intel), and whether the app opened.

### Windows 10 / 11 (x64)

The beta is **not code-signed**.

1. Unzip `PaulasRevenge-Windows.zip` somewhere you keep programs (e.g. `Documents\Paula's Revenge`).
2. Double-click `Paula's Revenge.exe`. SmartScreen says "Windows protected your PC": click **More info > Run anyway** (once, for this app).
   Do not turn SmartScreen or Defender off.
3. Runtime: nothing to install — the Visual C++ runtime is linked into the program (CI builds with `MultiThreaded`), and the one DLL it
   needs (`onnxruntime.dll`, for STEMS) is in the folder: keep the folder together. ASIO is in the build when CI could download
   Steinberg's SDK (the release notes say whether this build has it); ASIO drivers come from your interface's maker.

---

## 2. Audio interface, sample rate, buffer size (journeys 2–3)

`Paula's Revenge > Audio/MIDI Settings…` (Cmd+,) / `File > Audio/MIDI Settings…` (Ctrl+,).

For each interface you own, open `Tests/data/beta_fixtures/JUNGLE 170.prv` (it is in the beta folder too) and play it through once at each
setting below. Tick what you actually heard. **Only what you tick counts as hardware evidence** — the CI and cloud tests ran with no sound card.

| Interface / driver | 44.1 k | 48 k | 88.2 k | 96 k | 64 | 128 | 256 | 512 | 1024 | Notes (crackles? CPU %?) |
|---|---|---|---|---|---|---|---|---|---|---|
| (e.g. built-in output, Core Audio) | | | | | | | | | | |
| (your interface, Core Audio / ASIO) | | | | | | | | | | |
| (Windows Audio / Exclusive) | | | | | | | | | | |

Also: change the rate **while a song plays**, unplug and replug a USB interface, and switch outputs. Expected: the sound may stop briefly,
then carries on; no crash, no lasting noise.

---

## 3. The production journeys (4–16), with your own material

Make one short track of your own from an empty project: import a break and a vocal, write patterns on several tracks, use a built-in synth
(REESE, SUB, CRAFTY, HELIX), use CHOPPAGE, add mixer effects (DRIVE, DELAY, REVERB), draw automation, arrange blocks in the song list.
Then:

1. **Save** (Cmd/Ctrl+S). **Save As** to a new name. Save again twice more after edits.
2. **Quit** Paula. **Reopen** the saved file. Play from the top: it must sound the same as before you quit.
3. **Render** (`File > Render WAV...`) — once whole, once as stems. Play the WAV in another app: it should match what you heard.
4. Undo / redo across several kinds of edit (notes, instrument settings, mixer).

The three genre projects in `beta_fixtures` (JUNGLE 170, SPEED GARAGE 134, DEEP HOUSE 122, and TECH HOUSE 126 if present) were made by the
test program from synthetic sounds only. Open each, listen, save, reopen. They are for checking the app, not for musical judgement.

---

## 4. Autosave and recovery (journey 17)

1. Play a project, make an edit, wait 60 s (autosave runs in the background).
2. Force-quit Paula (Activity Monitor > Force Quit / Task Manager > End task) — simulating a crash.
3. Reopen Paula: it offers the recovery list. Open the newest entry. Your last edit (older than about a minute) should be there.

**If anything goes wrong with a save:** Paula now never deletes the existing file when a save fails (NEW-019). The status line says which
step failed. Your previous version is still at its usual name; a half-written copy may be next to it as `.<name>.saving` — keep it, and
send it with the bug report. Autosaves are in `~/Library/Application Support/Paula's Revenge/Autosave` (macOS) or
`%APPDATA%\Paula's Revenge\Autosave` (Windows): `autosave.prv` (newest) and `autosave-previous.prv` (the one before), each with a `.txt`
saying which song and session it came from. The recovery list offers both. Copy that folder somewhere safe before experimenting.

**Please also** open two or three of your own older `.prv` projects from earlier builds (any version), play them, save under a **new** name,
reopen. This is the main evidence for older-file compatibility (NEW-014) — keep the originals untouched.

---

## 5. Plug-ins (the supported test matrix)

The automated tests could not load any third-party AU or VST3 plug-in (the test machine has none). Please try at least these, if you own
them, and note the exact plug-in version:

| Plug-in | Format | Scan | Load as instrument / effect | Edit window | Automation | Preset change | Save + reopen keeps settings | Undo | Remove safely |
|---|---|---|---|---|---|---|---|---|---|
| Apple AUSampler / AUDelay (built in to macOS) | AU | | | | | | | | |
| A free VST3 synth (e.g. Surge XT, Vital) | VST3 | | | | | | | | |
| A VST3 / AU effect with latency (e.g. a lookahead limiter) | | | | | | | | | |
| One plug-in you use every day | | | | | | | | | |

For the effect with latency, Paula should keep the tracks in time; if a plug-in reports more delay than Paula can make up, DIAGNOSTICS
now says so (PR-AUD-008).

Also: open a project whose plug-in you have **removed** (or test the bundled `MISSING PLUGINS` case): it opens, the rest plays, the slot
says NOT INSTALLED ON THIS COMPUTER, and saving keeps the plug-in's settings for when it comes back.

---

## 6. Listening: the owner audition (see OWNER_AUDITION_REQUIREMENTS.md)

The beta contains newer CRAFTY (0.25), CHOPPAGE (0.17.5) and HELIX (0.5.5) than the current main build, and one timing correction (NEW-018:
CRAFTY's arpeggiator / sequencer no longer depends on the audio buffer size). Listen to a CRAFTY arp patch at buffer 64 and at 1024: they
should now be the same. Compare against the main build if you have it. Your verdict goes in the audition sheet.

---

## 7. Optional: a long session

Leave a real project playing (looped) for an hour while you work on it; use `Help > Save Diagnostics Report...` afterwards (deadline misses, lock
waits, plug-in delay warnings): it puts a text file on the desktop. Attach it.

---

## Bug report template

Copy this, fill it in, and send it with any files it mentions.

```
TITLE: (one line: what went wrong)

BUILD: package name ............ SHA-256 (first 12) ............ commit ............
COMPUTER: macOS / Windows version ............ machine ............
AUDIO: interface + driver ............ sample rate ............ buffer size ............
PLUG-INS involved (name, format, version): ............

WHAT I DID (numbered steps from opening Paula):
1.
2.
3.

WHAT I EXPECTED:

WHAT HAPPENED:

HOW OFTEN: every time / sometimes (n of m tries) / once

PROJECT FILE attached: yes / no  (please attach; say if it holds samples that must stay private)
DIAGNOSTICS report attached (Help > Save Diagnostics Report..., a file on the desktop): yes / no
.saving file or autosave attached (save / recovery problems): yes / no
SCREENSHOT or recording: yes / no

SEVERITY (your view): lost work / crash / wrong sound / annoying / cosmetic
```
