# Twisted Tracker — Beta 3.1 owner-testing build 1

9 December 2026. **An owner-testing build, not a release candidate.** Built by the repository's existing GitHub Actions
workflow from checkpoint 4. Written by engineering (Claude); nothing here is independently verified, and nothing an owner
reported is resolved until the owner says so.

## 1. Identification

| | |
|---|---|
| Version and label | **1.01.0-beta.3.1-test.1** (DIAGNOSTICS, the diagnostics report and About show it) |
| Source commit | **`151d43450aa34e5926d79f366b9f0bad732d9d66` (151d434)** on `integration/beta-3.1` = checkpoint 4 (`b20bb52`, also on `b3.1/checkpoint-4`) plus the packaging commit (build label, disk image, native GUI checks, install notes). No application code differs from checkpoint 4 |
| Build | GitHub Actions run **[48410084649](https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48410084649) (started 21:31 UTC, finished 22:41 UTC, 9 Dec 2026; both jobs green)** (workflow "Build", push to `integration/beta-3.1`) |
| Sound | Unchanged: no production DSP change. Heritage renders 152 / 152, the drum correction 3 ms, the held DSP off |

## 2. Downloads

Both packages are on the run's page, under **Artifacts**. A GitHub sign-in is needed; artifacts expire after 90 days.

Run page: https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48410084649 (scroll to **Artifacts**). Direct links (each downloads that artifact after sign-in):

| For | Artifact | Direct link | Size (as downloaded) | GitHub's SHA-256 of the download |
|---|---|---|---|---|
| **Mac — disk image** | TwistedTracker-macOS-DMG | https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48410084649/artifacts/16339555567 | 57 137 996 bytes | `62d2dbe6c28fc6268c9866c6174168134a34fc52ba11946382616452a6084c9f` |
| Mac — zip (same app) | TwistedTracker-macOS | https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48410084649/artifacts/16339765260 | 53 885 914 bytes | `b8c4775b474f7a0b283fc87030c822e40f85ec01d387673aa02893aa95588c53` |
| **Windows** | TwistedTracker-Windows | https://github.com/TwistedGenetics/Paula-s-Revenge/actions/runs/48410084649/artifacts/16341912339 | 22 382 610 bytes | `5aca1e3961254c5f2bdd49004cff9272c80cd05f6e07f5fdd57eb5a482755ccd` |

Inside them, as hashed on the build machine: `TwistedTracker-macOS.dmg`
`a4cc2d8c28b9511295d1c6f5d816929a4cca006f4f6f42efd7603fe8bd0a6782`; `TwistedTracker-macOS.zip`
`6fd23ba960131864999350ba37e3fc46904b96a5e46fded5420e5def6ccb0383`. Check on the Mac: `shasum -a 256 <file>`; on
Windows: `Get-FileHash <file>`.

**Link check, and its limit.**
- All three artifacts are listed by GitHub as present and not expired (they expire on **9 March 2027**).
- A download request for the disk image was accepted by GitHub, which answered with a redirect to its storage.
- This environment is not allowed to reach that storage, so engineering could not download a file to open it.
- The DMG was verified on the build machine (`hdiutil verify`: every checksum valid).
- **The first download and opening is the owner's.**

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

Measured by the build machines (GitHub's macOS arm64 and Windows Server 2025 runners), not by a person at the app.

| Check | macOS | Windows |
|---|---|---|
| Engine tests (ctest, 10 suites: files, processor, PB-002, PB-004, NEW-022, instruments, journeys, drum re-hit, heritage, engine) | 10 / 10 passed | 10 / 10 passed |
| GUI acceptance tests (`ui2_test`, 760 checks, POLAR revision 2 included) - verification run 48424432447 | 760 / 760 | 760 / 760 |
| POLAR layout measurements at 1440×940 and 1280×800 (rows shown, row height, pattern height) | identical to Linux | identical to Linux |
| POLAR screenshots made on the platform | 7 (2× resolution) | 2 (1×) |
| Lock profile (measurements, not pass / fail): opening a song while the audio runs | 2.3-2.9 ms, no audio waits | **0.74-1.0 s on average, audio waits up to 110 ms** - see below |

**Open finding NEW-026 (Windows).** In the lock profile, opening a song took 0.74 s on average in this build (worst round
6.4 s) and the audio thread waited up to 110 ms for the song in 2 of 100 rounds. Beta 3 on the same Windows image: 3 ms,
no waits. macOS and Linux are unaffected. The cause is not established. The profile runs the audio thread block after
block without a pause, which a real audio device does not, so it may not happen in use - but that is not shown either.
**On Windows, please note any pause, dropout or click when you open a song while another is playing** (checklist C).

**Not checked by the build machines** (they have no screen a person looks at, and no sound): the menu's scrolling and
where its submenus open, full screen, a real Retina or high-DPI display, keyboard shortcuts typed by hand, dragging the
window narrow, and anything heard. These are in the checklist below. TRK lagged behind the bank keys in the headless
macOS screenshots (on Windows it was right); macOS most likely slowed the timers of a program with no window on screen.

The native screenshots and full results are in `docs/engineering/evidence/beta3_1_cp5_2026-12-09/native/`.

## 5. Testing checklist (Beta 3.1)

Mark each **OK / NOT OK / NOT TESTED**, with a note. Help > Feedback Notes (Bugs, Requests)… in the menu bar, or ☰ > HELP & SUPPORT > Feedback
Notes, keeps them with the date, the build and the skin.

**A. POLAR Design A revision 2** (skin POLAR; the main window)
- [ ] Normal view, 16 tracks: **1–8 / 9–16** in the transport row between MIXER and TRK; each shows its tracks; the one shown is lit.
- [ ] BIG VIEW, 16 tracks: **1–4 / 5–8 / 9–12 / 13–16**. With 12 tracks only three; with 8 tracks in normal view none.
- [ ] Tracks off the page still play (mute the visible ones and listen).
- [ ] TRK shows the track the cursor is on, straight after a bank key is clicked. (On the headless macOS build machine it
      lagged, most likely because macOS slows the timers of a program with no window on screen; it needs checking on a real Mac.)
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
- [ ] **Windows (NEW-026):** with a song playing, open another song a few times. Note any pause, dropout or click, and
      how long the new song takes to appear. (Also on the Mac, for comparison.)

## 6. Known limitations of this build

- Not notarised (no Developer ID): the first-open step above is needed. Windows: not code-signed.
- No anti-click protection (PB-008): unchanged by instruction. The PB-008 listening files were re-made at checkpoint 5
  because the earlier ones clicked at their own ends.
- POLAR revision 2 is on POLAR only; MUTATOR and the other skins are unchanged.
- Not in it: MP3 export (PF-020, pending licensing); the per-step fade commands (PF-007, specification under review);
  the edit-queue audio work (PR-AUD-001, separate prototype).
- The rare audio wait of up to about 18 ms during an edit while the computer is busy (PR-AUD-001) is still possible.
- Windows: opening a song was much slower in the build machine's lock profile than in Beta 3, with audio waits up to
  110 ms (NEW-026, open, cause not established; section 4).
- On the Mac, the ☰ menu and other pop-ups use the dark menu style; on Windows they use the app's white, large-type
  menu style.
