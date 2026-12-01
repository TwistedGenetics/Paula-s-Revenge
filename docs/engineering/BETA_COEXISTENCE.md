# Keeping Private Beta 1 alongside Private Beta 2

Instruction *Controlled Beta Programme* §25. What each build stores, whether two betas can share it safely, and what was changed.

| What | Where (macOS · Windows) | Shared by both betas? | Safe? | Action |
|---|---|---|---|---|
| The application | wherever the zip is unpacked | no, if unpacked to different folders | **only if kept apart**: both are called `Paula's Revenge.app` / `.exe` | Unpack Beta 2 into its own folder, e.g. `/Applications/Paula Beta 2/` and `Documents\Paula Beta 2\`. Never drag Beta 2 over Beta 1. |
| Autosaves and the crash flag | `~/Library/Application Support/Paula's Revenge/Autosave` · `%APPDATA%\Paula's Revenge\Autosave` | **was yes — corrected** | Beta 1 uses the folder itself; from `ad0d040`, a labelled build uses `Autosave/<label>` (Beta 2: `Autosave/beta.2`) | Beta 2 can never rotate out Beta 1's recovery copies or answer Beta 1's crash flag. To recover a Beta 1 crash, open Beta 1. |
| Shared settings (folders, colours, scopes, plug-in scan list) | `…/Paula's Revenge/Paula's Revenge Shared.settings` | yes | yes: Beta 2 adds keys (e.g. `spectrumBars`), which Beta 1 ignores; no key changes meaning | none; a copy before installing is still advised |
| Audio device settings | `…/Application Support/Paula's Revenge.settings` · `%APPDATA%\Paula's Revenge.settings` | yes | yes (same format) | none |
| Plug-in scan list | inside the shared settings | yes | yes while the list format is unchanged (it is) | none |
| Instruments / user presets | `Documents/Paula's Revenge/Instruments` | yes | yes: same `.prvi` format | none |
| Projects | wherever you save them | yes | **Beta 1 can open what Beta 2 saves only while the file format stays at v37.** If Beta 2 changes the format, Beta 1 will refuse those files (with a reason; never misread them). | Beta 2's release notes must say whether the format changed. Keep Beta 1 copies of projects you may open in Beta 1. |
| Diagnostics log | `…/Paula's Revenge/Logs/Paula's Revenge.log` | yes, appended | yes: every session starts with its build identity (`1.01.0-beta.1 (commit …)`) | none |
| Stem models | `…/Paula's Revenge/Stem Models` | yes | yes | none |
| Running both at once | — | — | the app allows one running copy; the second start is refused (same name) | run one at a time |

**Before installing Beta 2:** copy the `Paula's Revenge` folder in Application Support / `%APPDATA%` and your project folders somewhere safe.
