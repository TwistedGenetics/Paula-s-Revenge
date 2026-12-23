# Modulation V4 — package B (POLAR interface): package report

Date: 23 Dec 2026 · Branch `pw/mod-v4` (code `a880bce`) · Plan: `MODULATION_V4_PLAN.md` rev 2. Results are from Linux only; nothing has been built natively.

## 1. What was implemented

| Part | Commit | What |
|---|---|---|
| B1 | `3cbe099` | **`ui/BankEdit`**: one edit layer for every bank control. It handles the scope (an instrument's controls and inserts use its own bank; the mixer's controls use the mixer bank), map, remove, invert and depth. Each edit is one undo step, made on a copy of the bank that is swapped in under the lock. Right-click **MAP MODULATION** (opens LFO 1-5 / ENV 1-4) on the strips' VOLUME / SENDS / PAN-BALANCE, every effect knob and every built-in synth control. Rings from the bank's routes on effect and synth knobs |
| B2 | `3b98172` | **The dock (`ui/BankDock`)**: a bank's LFO 1-5 / ENV 1-4 along the bottom of the instrument's EDIT / EQ / FX page, which is focused (the panels give it their room and come back on leaving). It shows a tab per source (lit when the source has routes), the source's graph (edited in place), its knobs, and the controls it moves with bipolar amounts (right-click: INVERT / REMOVE) |
| B3 | `41bc4a0` | **MIXER MODULATION**: the mixer bank's dock under the whole mixer, with a mixer ENV's trigger (ANY / TRACK n / an instrument's notes) |
| B4 | `fdad58e` | **The ring**: a press on a POLAR knob's ring (not its dial) drags the depth of the source picked in the dock. If that source is not yet on the control, it is mapped starting from 0. The whole drag is one undo step and the depth is shown while dragging. The dial's centre turns the value as before |
| B5 | `72f817a` | **The overview** on the MODULATION page: every bank that moves something, with its sources, targets and amounts. It sits beside the list, which is the SONG MODULATORS (the 32-modulator pool, M-8). OPEN goes to that bank's page with its dock |
| B6 | `6b47f61` | MAP MODULATION on EQ points (FREQ / GAIN / Q), the instrument list's OUT, and PARAMS' VOL / OUT / PAN. A track's VOLUME / SENDS offer an automation lane. The dock gains keys for LFO SHAPE and SYNC / RETRIG / ONE-SHOT |
| B7 | `a880bce` | **The fader handle**: a strip's VOLUME reach is drawn beside its fader. While the dock shows the mixer bank, an M handle on the fader's edge drags the dock source's depth (the fader itself does not move) |

## 2. Tests (Linux, idle)

- **ui2_test 1960 / 1960.** The new `modv4Map` section has 9 checks:
  - mapping, scope, undo and the ON IT / INVERT / REMOVE items;
  - an effect knob in instrument scope, with its ring reach shown;
  - SUB's SHAPE; a choice never offered; a ninth route refused;
  - MIXER MODULATION and the ENV trigger;
  - the overview and OPEN;
  - the ring drag, against the dial's centre;
  - the dock: focus, its tabs, keys and amounts, panels restored on leaving, hiding it;
  - EQ points / the fader's lane / the list's OUT / PARAMS' VOL;
  - the fader handle.
- **Screenshots** (before / after) are in `docs/engineering/evidence/modv4_b_2026-12-23/`.
- **The engine is unchanged by B.** A's ctest result (42 / 42, heritage 152 / 152) still holds for the engine.

## 3. Decisions (engineering, within the plan) — for the review

- **M-5: the dock is opt-in for now.** It opens from any control's right-click ("SHOW THE MODULATION DOCK") and is remembered as an app preference.
  - Making it the default would replace the approved PG-021 layout (EQ/FX in PARAMS' place beside the panels). It would also shrink the TB6 device-tab section's page. Doing that now made 36 layout checks fail.
  - M-5 says the device tabs leave POLAR only once the dock is proven equivalent. So the default switch and the retirement of the device tabs are left for D, behind the owner gate. They are not slipped in here.
  - **Owner decision for D:** make the focused page with the dock the default, and retire the device tabs in POLAR.
- **Choices are never mapped.** This applies to a built-in synth's modes and switches; the edit itself refuses them, not only the menu.
- **A new mapping starts at +50%**; a ring drag starts from 0.

## 4. Outstanding (carried into C / D)

- **The pan / send bars (MiniBar)** have MAP MODULATION but no ring or handle yet.
- **M-10 PREVIEW** (the bank's sources running while stopped, for the rings' markers only) is not implemented. While stopped, the rings show the reach without a live marker.
- **Hosted plug-in parameters by ID, with the exposed-parameter list:** C.
- **Owner decision for D:** the M-5 default switch and the device tabs' retirement (s3).

## 5. Build readiness

No build was made. The owner asked for one consolidated candidate after D. ChatGPT's review covers the layering (BankEdit), undo and locking, and the M-5 approach; it does not hold up C.
