# Production Workflow Programme - Checkpoint 15 (22 Dec 2026): owner testing corrections

Branch `pw/programme` (code 1f8198d, 3d1068c, d324121, 2dd0fe3; docs after). Instruction: **PW.1 OWNER TESTING CORRECTIONS**
(docs/tasks/PW_OWNER_TESTING_CORRECTIONS_2026-12-22.md, recorded word for word). Claude implements; this checkpoint is for independent
review and the owner's review of the layouts - nothing here is accepted by its author, and no owner-reported item is called resolved.
No GitHub build was started (the instruction: none without the owner's explicit authorisation); everything below is Linux.

## Summary

| Priority | State |
|---|---|
| 1 - item 13: G1-G8 under PAN on every track | **implemented, provisional pending review** - all 16 tracks, 1-8 / 9-16 / ALL 16, one destination, toggle back to the master, tooltip with the group's name, undo / redo, saved - s1 |
| 2 - GROUPS mixer like the main mixer | **implemented, provisional pending review** - the main mixer's own strips for GROUP 1-8, SEND A, SEND B, MASTER; GROUPS beside DUCK; group name, 8 inserts, sends (PRE / POST), balance, destination, fader, meter, mute, solo; **group EQ not yet** (shows EQ: PROPOSED) - s2 |
| 3 - group EQ, return routing, group ducking | **architecture proposal for independent review** (PW_SUBGROUP_COMPLETION_PROPOSAL.md) - not implemented, as the instruction asks for the engine / format review first - s3 |
| 4 - item 12: EQ-only channel page | **implemented, provisional pending review** (POLAR; track pages; group pages follow group EQ) - s4 |
| 5 - item 33: contextual modulation | **clarity added, nothing moved**; navigation changes proposed for review - s5 |
| POLAR proofs (s7 of the instruction) | application-generated before / after at 1440 x 940, 1280 x 800, 2560 x 1440 - s6 |
| Register and roadmap | items 12 / 13 / 33 corrected, 39 found partial, audit of every implemented item, progress recalculated - s7 |
| Linux regression | ctest **41 / 41** (heritage **152 / 152, 0 changed**), ui2_test **1817 / 1817** (126 / 126 in productionWorkflow); native **NOT RUN** - s8 |

## 1. Priority 1 - item 13's subgroup keys

Every track strip has **G1 G2 G3 G4 / G5 G6 G7 G8** in two rows directly under PAN, above the fader (the PDF's order: PAN, the
keys, fader, meter). The lit key is the track's group; none lit = the master.

* One destination: a key calls the same `mixroute::setTrackDest` as the GROUPS page did (trackDest is one value, so a track can't go
  to two places; the signal is moved, not copied). Another key replaces it; the lit key sends it back to the master.
* Under playback: the change goes through the mixer's routing transitions with delay compensation (mixer stages 11-13, CP11
  correction A) - no new path. SOLO is re-applied (what a group SOLO reaches changes).
* Tooltip: `GROUP 3: PADS` (the custom name when set), then `TRACK 2 GOES HERE - its only output (not a copy). Click: back to the MASTER`
  on the lit key, or `Click: TRACK 2 goes here instead of GROUP 3 / the MASTER (its only output - not a copy)` on the others.
* Undo / redo: one step, `TRACK 2 GOES TO GROUP 3: PADS` / `... GOES TO MASTER`. Saved in the song (existing routing chunk).
* Sizes: the keys read `G1` when the strip is at least 9 units wide, otherwise `1`-`8` (ALL 16 at 1280 x 800). Every strip keeps
  the two rows (returns: `TO MASTER`, master: blank) so faders, meters and PAN stay level across the mixer.
* Cost: the strip loses two insert rows - 1440 x 940 shows 3 insert slots and `+5` (was 5 and `+3`). The 8 inserts are unchanged
  and open from `+n`; **for the owner's review** with the layout.

Tests (ui2 productionWorkflow, item 13): placement under PAN at three sizes in all three views; a fresh-Player render proves a
group at unity sounds identical to the master path (max difference 0.0000000; control at -6 dB 0.0868); replace; back to master;
tooltip; undo / redo; save / read; track 16's G8 in ALL 16.

## 2. Priority 2 - the GROUPS mixer

**GROUPS** sits beside **DUCK** (header: 1-8, 9-16, ALL 16, DUCK, GROUPS, LOW-END CHECK). Under POLAR it toggles a fourth strip view
of the main mixer: GROUP 1-8, then SEND A, SEND B, MASTER - built from the **same MixStrip component** as the tracks (new
`Kind::Group`), so proportions, fader, meter, slots, buttons, typography, colour and adaptive sizing are the main mixer's by
construction (the test asserts identical fader bounds). Per group strip:

| Requirement | State |
|---|---|
| editable name | RENAME (strip menu) or double-click; upper case, 24 characters; undo `GROUP n NAME` |
| 8 FX inserts | the strip's insert slots + `+n`; open the group's slot (groupSlot) on the effect page |
| Send A / B, pre / post | A / B bars; right-click = PRE / POST (`P` shown); undo `GROUP 1 SEND B PRE-FADER` |
| pan / balance | BAL (the group's balance) |
| primary output | G1-G8 under BAL - own key and any that would loop greyed and refused (mixroute::wouldLoop) |
| fader, metering, mute, solo | bound to the group's own; meter from the heard meters; group SOLO (DAW-style, CP7 decision 2) |
| EQ | **not yet** - the row reads `EQ: PROPOSED` (s3 A) |

The separate track-destination panel is no longer needed under POLAR (the keys replace it). **Nothing was removed**: the old GROUPS
page stays in the code and still opens under the other skins (`openGroupsPage`); removing it is a decision after this review.

## 3. Priority 3 - proposal, not implementation

docs/engineering/PW_SUBGROUP_COMPLETION_PROPOSAL.md: **A** group EQ (the existing ChannelEq in each group, before its inserts, gated
chunk GREQ, zero latency, old songs unchanged); **B** return routing (returns get a destination; one graph of 8 groups + 2 returns;
cycles refused including through sends; one topological order with longest-path compensation; chunk RDST); **C** group ducking
(groups as DUCK destinations; the dip after inserts before the fader; a once-on-the-path rule so nothing is ducked twice; a trigger
timing audit first; chunk DKGR). Review questions are listed there (send edges by value or always; one ordering or a return pass).

## 4. Priority 4 - item 12

Under POLAR a track's channel page is its **EQ only**: the graph across the page, spectrum, hover Hz / note / cents / gain, the
point controls, EQ FLAT, SPECTRUM, `<` `>`. Gone from the page (still on the strip): insert list, sends and PRE, fader, AUTOMATION
KNOBS - their CLEAR moved to the strip name's menu (`CLEAR AUTO A (V): <control>`, undo `TRACK n AUTO A CLEARED`). Other skins keep
the combined page. Group EQ pages will use the same page once group EQ exists. Tests at three sizes: hidden / kept controls, the EQ
~99 % of the width, navigation, the CLEAR item and its undo.

## 5. Priority 5 - item 33

Kept: the engine, the 32-modulator MODULATION page (the overview), mod-to-mod, rate / depth / offset modulation, envelope modulation,
amounts, lanes, cycle prevention. Added, nothing moved: (a) an effect control's tooltip names each modulator moving it, where to edit
it and the amount (`MOVED BY MOD 1 (LFO, ITS LFO 1 TAB) +50%`); (b) its right-click menu has `EDIT MOD n (...) - ITS LFO 1 TAB HERE`
(selects the tab in the effect's own section) or `- ON THE MODULATION PAGE` (a RANDOM, a third LFO). The existing flow - right-click
a control, `A NEW LFO MOVES IT`, edit on its tab, AMOUNT - is the primary path. Already shown before CP15: a modulated knob's range arc and its live position. **Proposed for
review, not done**: a "+" tab when an effect has more modulators than its six tabs (today the section only counts them).

## 6. Proofs of concept (application-generated)

| # | Instruction s7 | Files |
|---|---|---|
| 1, 2 | main mixer with G1-G8; ALL 16 | docs/design/production-workflow/PW05_mixer_subgroups/poc/owner_testing_cp15/ `before_` / `after_mixer_{1-8,9-16,all16}_<size>.png` |
| 3 | GROUPS mixer with returns and master | same folder, `before_` / `after_groups_<size>.png` |
| 4 | full-width EQ-only page | PW04_fx_eq_workflow/poc/item12_eq_only/ `before_` / `after_channel_eq_<size>.png` |
| 5 | contextual modulation | PW09_modulation_automation/poc/item33_contextual/ (effect before, LFO assigned on its tab, MODULATION page overview) |

Sizes 1440 x 940 (the reference used throughout the programme - **the owner's typical resolution is assumed, please confirm**),
1280 x 800 (smallest supported) and 2560 x 1440. Before = the same gui_audit run on 60ba032's mixer.

## 7. Register reconciliation

PRODUCTION_WORKFLOW_REGISTER.md: item 12 recorded outstanding until 22 Dec, then provisional; item 13 **partially implemented** (what
was missing, what CP15 did, what is proposed); item 33 "implementation exists; contextual workflow requires review"; a new section
"Owner testing reconciliation" re-reads every item marked implemented against the brief's detailed text: **item 39 partial** (no
optional pre-insert / pre-fader meter view), item 10 (inserts folded at 1440 x 940), item 14 (group EQ pages follow item 13), item 40
(returns and master have no EQ - part of item 40, not added elsewhere). Progress: 27 of 52 requirements implemented on Linux (+1
provisional), 5 partial, 6 audit / concept, 13 not started; none owner-accepted. Feedback register: PG-031, PF-035, PF-045 histories.

## 8. Regression evidence (Linux; native NOT RUN)

| Check | Result |
|---|---|
| ctest (41 suites, run idle in parts) | 41 / 41 - incl. heritage.baseline 152 / 152 0 changed, engine.all, routing / PDC / legacy suites |
| ui2_test full | 1817 / 1817 (evidence/pw_2026-12-22/cp15/ui2_test_linux_full.txt) |
| single destination, replace, master, undo, save | ui2 item 13 |
| nested groups, loop refusal, mute / solo, meter | ui2 GROUPS view + existing engine routing suites |
| group EQ, return routing, group ducking | **NOT IMPLEMENTED** - proposal |
| bounce / stems, automation identity | CP14 suites unchanged and passing; no engine change in CP15 |
| clang `-Werror=c++11-narrowing` | clean on every changed file |

## 9. Limitations

Linux only; native macOS and owner acceptance outstanding. Group EQ, return routing and group ducking are not there. Two insert rows
fewer per strip. The old GROUPS page remains (other skins). Tooltips can't be shown in stills (their text is tested).

## 10. Decisions requested

1. **Independent review** of the P3 proposal (send-edge definition, ordering) before implementation.
2. **Owner / review** of the layouts: G-key rows (and the two insert rows they cost), the GROUPS view, the EQ-only page.
3. Item 33: the proposed "+" tab - wanted or not; any other navigation change the review wants.
4. Item 40's audit: should returns and the master get EQ (not in the current scope)?
5. Remove the old GROUPS page after review, or keep it for the other skins until the deferred appearance programme.
6. The owner's typical display resolution (1440 x 940 assumed).
7. A Mac build of these corrections - only on the owner's explicit authorisation.
