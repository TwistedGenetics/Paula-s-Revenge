# Paula's Revenge 1.01.0-beta.2 — Private Beta 2, Completed GUI Edition: release notes, evidence and known issues

**Candidate. Not accepted.** It waits for ChatGPT's independent review and the owner's approval. It does not replace Private Beta 1
(`release/private-beta-1` at `a9ab385`) or the Beta 1.1 GUI Preview (`release/beta-1.1-gui-preview` at `6fe0f3c`); both stay as they
are. Not a public release.

## Exact source

_Filled in with the release commit._

## What is new, against the Beta 1.1 GUI Preview

1. **The modern interface carried through the rest of the app** (MUTATOR and POLAR): the mixer (strips, faders, meters, channel,
   effect and plug-in pages), the sample editor, automation, modulation, the effect editor, the instrument pages, and every dialog
   and right-click menu.
2. **Tooltips** on every synth control, every mixer strip control, every effect parameter and every sample-editor control: what it
   is, its range and default, and what the mouse does. Large dark text on a light card. Modern and Heritage skins only.
3. **Dialogs and menus by keyboard** (every skin): UP / DOWN or TAB move a highlight, RETURN or SPACE choose it, ESC cancels. Digits
   and note keys never choose anything.
4. **Two more skins — provisional: MUTATOR HERITAGE (23) and POLAR HERITAGE (24).** The MUTATOR or POLAR window around synth pages
   that keep each instrument's own hardware identity (25 skins in all). **Built from the written brief: the owner's approved mockup
   images have not reached engineering, so their look is not final** and they are offered for comment, not for acceptance. Everything
   else in this build stands without them.
5. **Reliability corrections:**
   - **WAV export (NEW-025 / PB-001):** a render, stem, CV file or sample export that fails (full disk, removed drive) now says so, and
     the earlier file of that name is kept. Before, it could report success and leave a cut-short file.
   - **Undo and plug-ins (NEW-022):** UNDO of BACK TO A SAMPLE, CLEAR or LOAD INSTRUMENT brings a plug-in back with the settings it had.
   - **Recovery (NEW-023):** after a refused or interrupted autosave rename, SAVE after a recovery could overwrite the previous
     song's file. It can't now.
   - **Audio lock (PR-AUD-001, still open):** RENDER WAV / BOUNCE / RESAMPLE no longer hold the audio lock while copying the song
     (measured natively: up to 59.7 ms of audio wait on macOS and 26.1 ms on Windows before; none after), and opening a song no
     longer makes the audio wait while old effects are cleared.

Unchanged: the project file format (v37 — Beta 1 and Beta 1.1 open what this build saves), presets, parameters and automation ids, the
21 retro skins (pixel-identical), CHOPPAGE (pixel-identical under all 25 skins), workflows and shortcuts, and all audio: the Amiga
(A500 / A1200 / A4000), CLEAN and Akai (S950 / S1000) playback and the character DSP — 152 reference renders unchanged. The held DSP
changes (`PRV_DSP_BLEP_OSC`, `PRV_DSP_CRAFTY_SRC`, `PRV_DSP_DRIVE_OS4`) are off.

## Evidence

_Filled in from the candidate's checks._

## Packages

_Filled in from the CI run of the release branch._

## Keeping it beside the earlier betas

As [BETA_COEXISTENCE.md](BETA_COEXISTENCE.md): unpack into its own folder (e.g. `/Applications/Paula Beta 2/`, `Documents\Paula Beta 2\`),
never over Beta 1 or Beta 1.1. Autosaves and the crash flag are kept in `Autosave/beta.2`, apart from the others'. Settings, instruments
and projects are shared safely (same formats). Run one at a time. **One effect to know:** if you leave the skin on MUTATOR HERITAGE or
POLAR HERITAGE and then start Beta 1 or Beta 1.1, that build doesn't know skins 23 / 24 and shows its last skin (POLAR) instead; nothing
is lost, and Beta 2 shows the Heritage skin again.

## Known issues and limitations

Everything in [PRIVATE_BETA_KNOWN_ISSUES.md](PRIVATE_BETA_KNOWN_ISSUES.md) still applies unless listed as corrected above. In addition:

1. **Heritage skins are provisional** (above). If the owner prefers, they can be held back to a separate follow-up build.
2. **PR-AUD-001 is not resolved.** One lock is still shared by the audio and the interface. Keep to **128 samples or more** for long
   editing sessions. See *Soak* in the evidence.
3. **NEW-024, not changed (owner decision pending):** a loop of exactly 4 frames that ends at the sample's end plays once instead of
   looping. On an Amiga it would loop. Research and a tested one-line proposal: NEW024_LOOP_RESEARCH.md.
4. **Keyboard:** dialogs and menus are keyboard-operable; moving the keyboard *focus* around the main window's controls is not added,
   because note, hex and TAB keys belong to the pattern editor (owner decision).
5. **GUI checks are headless on Linux** (virtual display; 1.0, 1.5 and 2.0 scale). Real Retina and Windows high-DPI rendering, fonts
   and feel need the owner's look on both machines.
6. macOS ad-hoc signed, not notarised; Windows unsigned — as before.

## Tag (for the owner — tag pushes are refused from engineering's environment)

_The command is given with the release commit once CI is green._
