# Twisted Tracker — Beta 3.1 owner-testing build 1

9 December 2026. **An owner-testing build, not a release candidate.** Built by the repository's existing GitHub Actions
workflow from checkpoint 4. Written by engineering (Claude); nothing here is independently verified, and nothing an owner
reported is resolved until the owner says so.

## 1. Identification

| | |
|---|---|
| Version and label | **1.01.0-beta.3.1-test.1** (DIAGNOSTICS, the diagnostics report and About show it) |
| Source commit | **@@COMMIT@@** on `integration/beta-3.1` = checkpoint 4 (`b20bb52`, also on `b3.1/checkpoint-4`) plus the packaging commit (build label, disk image, native GUI checks, install notes). No application code differs from checkpoint 4 |
| Build | GitHub Actions run **@@RUN@@** (workflow "Build", push to `integration/beta-3.1`) |
| Sound | Unchanged: no production DSP change. Heritage renders 152 / 152, the drum correction 3 ms, the held DSP off |

## 2. Downloads

Both packages are on the run's page, under **Artifacts**. A GitHub sign-in is needed; artifacts expire after 90 days.

@@DOWNLOADS@@

GitHub always delivers an artifact as a zip: the DMG arrives as `TwistedTracker-macOS-DMG.zip`, with the `.dmg` inside.

## 3. Installing

**Mac (Apple Silicon or Intel; macOS 11 or later):**
1. Unzip `TwistedTracker-macOS-DMG.zip` and open `TwistedTracker-macOS.dmg`. Drag **Twisted Tracker** onto the
   **Applications** folder in the same window, then eject the disk image.
2. The build is signed ad hoc, not notarised (no Developer ID is set up), so macOS refuses it the first time. Allow this
   one app, either way:
   - open it once, click Done, then System Settings > Privacy & Security > "Twisted Tracker was blocked" > **Open
     Anyway**; or
   - in Terminal: `xattr -dr com.apple.quarantine "/Applications/Twisted Tracker.app"`.
3. It replaces any earlier Twisted Tracker in Applications. Settings, songs and the Feedback Notes file are kept.

(The zip, `TwistedTracker-macOS.zip`, holds the same app; INSTALL.txt is in both.)

**Windows 10 / 11, 64-bit:** unzip `TwistedTracker-Windows.zip`, then run `Twisted Tracker\Twisted Tracker.exe`. The
first time, "Windows protected your PC" > More info > **Run anyway**.

To go back: Beta 3 is still at run 48192702517 until early March 2027.

## 4. Native results from this build

@@NATIVE@@

## 5. Testing checklist (Beta 3.1)

Mark each **OK / NOT OK / NOT TESTED**, with a note. Help > Feedback Notes (Bugs, Requests)… in the menu bar, or ☰ > HELP & SUPPORT > Feedback
Notes, keeps them with the date, the build and the skin.

**A. POLAR Design A revision 2** (skin POLAR; the main window)
- [ ] Normal view, 16 tracks: **1–8 / 9–16** in the transport row between MIXER and TRK; each shows its tracks; the one shown is lit.
- [ ] BIG VIEW, 16 tracks: **1–4 / 5–8 / 9–12 / 13–16**. With 12 tracks only three; with 8 tracks in normal view none.
- [ ] Tracks off the page still play (mute the visible ones and listen).
- [ ] Track M / S, AUTO and its slider, track names and colours, activity lights and meters, the FX columns: as before.
- [ ] MASTER dial: drag (Shift: fine), wheel, double-click to type, Alt-click 100 %; the meters beside it move with the sound.
- [ ] AUDIO dropdown: the six models; the model really changes (listen); STEPPED / 8-BIT / 8CH GRIT / LED behave per model.
- [ ] BPM / SPD / OCT / STEP / TRK without − / +: drag, wheel, double-click to type; the keyboard shortcuts for them.
- [ ] ☰ menu: every entry works; submenus open beside the menu, not off-screen; on a small screen the menu scrolls.
- [ ] Recent Projects lists what you opened and saved, and opens it.
- [ ] Export MP3 shows as planned and cannot be chosen.
- [ ] Stereo Separation (☰ > AUDIO & MIDI) changes the stereo spread.
- [ ] Bottom row: rectangular keys, nothing cut off; MORE holds GROOVE, RADIO, LIVE.
- [ ] Status messages appear in the title row (two lines) and are readable.
- [ ] Interface size: ☰ > DISPLAY & APPEARANCE > Interface Size (Smaller / Larger).
- [ ] Narrow window (drag the window narrower): still one transport row and one bottom row; nothing unreachable.
- [ ] Full screen (Cmd+Ctrl+F on the Mac, F11 on Windows).
- [ ] SPECTRUM on and off; ARRANGER open; VIEW FULL, 1/2, 1/4, 1/8.
- [ ] Text sharp on the Retina screen (and at 125 / 150 % scaling on Windows).
- [ ] MUTATOR and the original skins look as they did in Beta 3.1 checkpoint 3.

**B. Beta 3.1 corrections to confirm natively** (the reports they answer are in the feedback register)
- [ ] **PB-002 keyboard focus (mandatory on the Mac):**
  - [ ] Delete and Backspace act only on the section that has the focus outline (pattern, SEQUENCE, ARRANGER, BLOCK);
  - [ ] nothing is deleted in a section you are not working in.
- [ ] ARRANGER: drag a block to a new place; select single blocks; the destination marker.
- [ ] SEQUENCE: drag positions; select a range.
- [ ] Block and marker names: typed in place; capitals as you type, Backspace overrides.
- [ ] FX editor: double-click an FX cell opens it with the current values.
- [ ] Synth presets: < > steps through them; save and name your own; the name fits.
- [ ] Hosted AU / VST plug-in windows: a large plug-in fits the screen (if it can be resized); BACK returns to where you opened it from.
- [ ] EQ / FX page BACK returns to where you opened it from.
- [ ] Song Notes: kept in the song; saving warns about the newer format.
- [ ] Feedback Notes: kept across songs; EXPORT.
- [ ] Autosave on / off; AUTOSAVE OFF shown.
- [ ] Track banking: as in A.

**C. Sound (nothing changed — listen for regressions only)**
- [ ] Amiga 8-bit playback as in Beta 3 (PB-009 is still open: if it sounds wrong, note the model, STEPPED / 8-BIT / 8CH GRIT / LED and the audio device's sample rate).
- [ ] The clicks reported under PB-008 are **expected to be unchanged** in this build: no anti-click is in it.

## 6. Known limitations of this build

- Not notarised (no Developer ID): the first-open step above is needed. Windows: not code-signed.
- No anti-click protection (PB-008): unchanged by instruction. The PB-008 listening files were re-made at checkpoint 5
  because the earlier ones clicked at their own ends.
- POLAR revision 2 is on POLAR only; MUTATOR and the other skins are unchanged.
- Not in it: MP3 export (PF-020, pending licensing); the per-step fade commands (PF-007, specification under review);
  the edit-queue audio work (PR-AUD-001, separate prototype).
- The rare audio wait of up to about 18 ms during an edit while the computer is busy (PR-AUD-001) is still possible.
- On the Mac, the ☰ menu and other pop-ups use the dark menu style; on Windows they use the app's white, large-type
  menu style.
