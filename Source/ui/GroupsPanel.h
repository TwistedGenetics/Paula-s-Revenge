// Paula's Revenge - (Production Workflow items 10 / 13; CP7 review decisions 2 and 4; mixer stage 5) the GROUPS page (POLAR): the 8
// subgroups as strips - name (double-click renames), destination (the master or another group; a loop is refused with the reason),
// MUTE, 8 inserts (mixer stage 6: all 8 where they fit with a useful fader, else as many as fit and "+n" to show the rest), fader, balance,
// sends A / B with PRE, meter, how many tracks reach it - and every track's destination underneath. Each change is one undo step. Opened
// from the mixer (GROUPS key) and the command list. MUTE | SOLO (mixer stage 9: DAW-style through the groups, MuteSolo.h).
#pragma once
#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "../engine/MixRouting.h"
#include "modern/ModernTheme.h"
#include "ChoiceBox.h"
#include "Widgets.h"
#include "FxSlotMenu.h"

namespace prv::ui
{
class GroupsPanel : public juce::Component, private juce::Timer
{
public:
    explicit GroupsPanel (PaulaProcessor& p) : proc (p)
    {
        closeBtn.onClick = [this] { close(); };
        addAndMakeVisible (closeBtn);
        nameEd.setVisible (false);
        nameEd.onReturnKey = [this] { commitName(); };
        nameEd.onEscapeKey = [this] { nameEd.setVisible (false); grabKeyboardFocus(); };
        nameEd.onFocusLost = [this] { commitName(); };
        addChildComponent (nameEd);
        setWantsKeyboardFocus (true);
    }
    std::function<void()> onClosed;
    std::function<void (const juce::String&)> onStatus;
    std::function<void()> onChanged;   // (the mixer shows the song again)
    std::function<void (int slot)> onOpenEffect, onSlotMenu;   // (mixer stage 6) an insert's effect page / its right-click menu (the mixer's)

    void open() { setVisible (true); toFront (true); startTimerHz (30); grabKeyboardFocus(); repaint(); }
    void close() { stopTimer(); nameEd.setVisible (false); setVisible (false); if (onClosed) onClosed(); }
    bool isOpen() const { return isVisible(); }
    const juce::String& lastSaid() const { return said; }

    // ---- what the page does (also for the tests)
    bool setGroupDest (int g, int dest)
    {
        std::string why;
        MixerSettings probe = proc.song.mixer;
        if (! mixroute::setGroupDest (probe, g, dest, &why)) { say ("GROUP " + juce::String (g + 1) + " TO " + mixroute::destName (proc.song.mixer, dest) + ": REFUSED - " + juce::String (why)); return false; }
        change ("GROUP " + juce::String (g + 1) + " GOES TO " + mixroute::destName (proc.song.mixer, dest), [g, dest] (MixerSettings& m) { mixroute::setGroupDest (m, g, dest); });
        return true;
    }
    bool setTrackDest (int t, int dest)
    {
        std::string why;
        MixerSettings probe = proc.song.mixer;
        if (! mixroute::setTrackDest (probe, t, dest, &why)) { say ("TRACK " + juce::String (t + 1) + ": REFUSED - " + juce::String (why)); return false; }
        change ("TRACK " + juce::String (t + 1) + " (" + trackName (t) + ") GOES TO " + mixroute::destName (proc.song.mixer, dest), [t, dest] (MixerSettings& m) { mixroute::setTrackDest (m, t, dest); });
        return true;
    }
    void toggleMute (int g)
    {
        const bool on = ! proc.song.mixer.group[g].mute;
        change ("GROUP " + juce::String (g + 1) + (on ? " MUTED" : " UNMUTED"), [g, on] (MixerSettings& m) { m.group[g].mute = on; });
    }
    // (mixer stage 9) a group's SOLO: the tracks reaching it heard (straight in or through groups), the rest silent; its path on to the
    // master and the returns stay heard. A click: that group alone (again: no solo); CMD / CTRL adds or removes it. Not saved, as track SOLO
    void toggleSolo (int g, bool additive)
    {
        proc.muteSolo.toggleGroupSolo (g, additive);
        proc.applyMuteSolo();
        say ("GROUP " + juce::String (g + 1) + (proc.muteSolo.groupSolo[g] ? " SOLO - THE TRACKS REACHING IT ARE HEARD" : " SOLO OFF"));
        if (onChanged) onChanged();
    }
    void togglePre (int g, int r)
    {
        const bool on = ! proc.song.mixer.group[g].sendPre[r];
        change ("GROUP " + juce::String (g + 1) + " SEND " + juce::String::charToString ((juce::juce_wchar) ('A' + r)) + (on ? " PRE-FADER" : " POST-FADER"),
                [g, r, on] (MixerSettings& m) { m.group[g].sendPre[r] = on; });
    }
    void rename (int g, const juce::String& name)
    {
        const auto nm = name.trim().toUpperCase().substring (0, 24).toStdString();
        change ("GROUP " + juce::String (g + 1) + (nm.empty() ? juce::String (" NAME CLEARED") : " NAMED " + juce::String (nm)), [g, nm] (MixerSettings& m) { m.group[g].name = nm; });
    }
    void toggleInsertBypass (int g, int k)
    {
        if (proc.song.mixer.group[g].inserts[k].type == FxType::None) return;
        const bool off = ! proc.song.mixer.group[g].inserts[k].bypass;
        change ("GROUP " + juce::String (g + 1) + " INSERT " + juce::String (k + 1) + (off ? " BYPASSED" : " ON"), [g, k, off] (MixerSettings& m) { m.group[g].inserts[k].bypass = off; });
    }
    void showAllInserts (bool open) { insOpen = open; repaint(); }   // (+n / LESS; tests)
    bool allInsertsShown() const { return insOpen; }
    static juce::String insertText (const FxSlot& sl, int k)
    {
        const juce::String t = sl.type == FxType::None ? juce::String ("---") : sl.type == FxType::Plugin ? juce::String (sl.pluginName).toUpperCase().substring (0, 10) : juce::String (fxShortName (sl.type));
        return juce::String (k + 1) + " " + t;
    }
    // the destinations a group may take, each with why not when it can't (shown in the menu; picking one says the reason)
    std::vector<std::pair<int, juce::String>> destChoices (int g) const
    {
        std::vector<std::pair<int, juce::String>> out;
        out.push_back ({ 0, "MASTER" });
        for (int h = 0; h < kGroups; ++h)
        {
            juce::String nm = mixroute::destName (proc.song.mixer, h + 1);
            if (g >= 0 && h == g) nm << " (THIS GROUP - NOT POSSIBLE)";
            else if (g >= 0 && mixroute::wouldLoop (proc.song.mixer, g, h + 1)) nm << " (WOULD LOOP BACK - REFUSED)";
            out.push_back ({ h + 1, nm });
        }
        return out;
    }

    // ---- layout (also read by the tests)
    struct Strip
    {
        juce::Rectangle<float> name, dest, mute, solo, fader, meter, level, pan, send[kReturns], pre[kReturns];
        juce::Rectangle<float> ins[kChannelInserts], more;   // (stage 6) the inserts shown (empty rectangles: hidden) and "+n" / LESS
        int shown = kChannelInserts;                          // how many fit without "+n" (all 8: no "+n")
        bool aside = false;                                   // all 8 open where they don't fit: balance and sends stepped aside
    };
    Strip stripRect (int g) const
    {
        const auto& t = modern::live();
        const float top = t.s (60), left = t.s (12), w = ((float) getWidth() - 2 * left) / kGroups, bottom = (float) getHeight() - trackAreaHeight();
        auto c = juce::Rectangle<float> (left + w * g, top, w, bottom - top).reduced (t.s (4), 0);
        Strip s;
        const float row = t.s (40), barRow = t.s (48), gap = t.s (6);
        s.name = c.removeFromTop (row); c.removeFromTop (gap);
        s.dest = c.removeFromTop (row); c.removeFromTop (gap);
        s.mute = c.removeFromTop (row); c.removeFromTop (gap);
        s.solo = s.mute.removeFromRight ((s.mute.getWidth() - gap) / 2); s.mute.removeFromRight (gap);   // (stage 9: MUTE | SOLO)
        // (stage 6) the inserts in a column beside the fader and meter, sharing their height: all 8 where they fit, else as many as fit
        // and "+n" - which shows all 8 on every group's strip, the balance and sends stepping aside while they're open (LESS folds them)
        const float insRow = t.s (34), insGap = t.s (4);
        const float lower = kReturns * (barRow + gap) + barRow + gap + t.s (24) + gap;
        const int fitBeside = std::max (0, (int) ((c.getHeight() - lower + insGap) / (insRow + insGap)));
        const bool all = fitBeside >= kChannelInserts;
        s.shown = all ? kChannelInserts : std::max (1, fitBeside - 1);
        s.aside = ! all && insOpen;   // (the balance and sends step aside)
        if (! s.aside)
        {
            for (int r = kReturns - 1; r >= 0; --r)
            {
                auto sr = c.removeFromBottom (barRow); c.removeFromBottom (gap);
                s.pre[r] = sr.removeFromRight (t.s (58)).withTrimmedTop (barRow - row); sr.removeFromRight (gap);
                s.send[r] = sr;
            }
            s.pan = c.removeFromBottom (barRow); c.removeFromBottom (gap);
        }
        s.level = c.removeFromBottom (t.s (24));   // (the dB and the track count, under the fader)
        c.removeFromBottom (gap);
        {
            auto col = c.removeFromRight (c.getWidth() * 0.56f); c.removeFromRight (gap);
            const int showing = all || insOpen ? kChannelInserts : s.shown;
            for (int k = 0; k < showing; ++k) { s.ins[k] = col.removeFromTop (insRow); col.removeFromTop (insGap); }
            if (! all) s.more = col.removeFromTop (insRow);
        }
        s.meter = c.removeFromRight (t.s (14)); c.removeFromRight (gap);
        s.fader = c;
        return s;
    }
    float trackAreaHeight() const { const auto& t = modern::live(); return t.s (40) + 2 * t.s (46) + t.s (16); }
    juce::Rectangle<float> trackKey (int tr) const
    {
        const auto& t = modern::live();
        const float left = t.s (12), w = ((float) getWidth() - 2 * left) / 8.0f, top = (float) getHeight() - trackAreaHeight() + t.s (40);
        return juce::Rectangle<float> (left + w * (tr % 8), top + t.s (46) * (tr / 8), w, t.s (42)).reduced (t.s (4), 0);
    }

    void resized() override
    {
        const auto& t = modern::live();
        closeBtn.setBounds (getWidth() - (int) t.s (130), (int) t.s (10), (int) t.s (118), (int) t.s (40));
    }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { close(); return true; }
        return false;
    }

    void paint (juce::Graphics& g) override
    {
        const auto& t = modern::live();
        g.fillAll (t.window);
        g.setColour (t.screen); g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (t.s (6)), t.s (8));
        g.setColour (t.text); g.setFont (t.label (26));
        g.drawText ("GROUPS", juce::Rectangle<float> (t.s (16), t.s (10), t.s (200), t.s (40)), juce::Justification::centredLeft);
        g.setColour (t.muted); g.setFont (t.label (17));
        g.drawText ("EACH TRACK GOES TO THE MASTER OR ONE GROUP; A GROUP TO THE MASTER OR ANOTHER GROUP (NO LOOPS)",
                    juce::Rectangle<float> (t.s (130), t.s (10), (float) getWidth() - t.s (290), t.s (40)), juce::Justification::centredLeft, true);
        const auto& m = proc.song.mixer;
        for (int gi = 0; gi < kGroups; ++gi)
        {
            const auto s = stripRect (gi);
            const auto& gs = m.group[gi];
            const bool fed = mixroute::fed (m, gi);
            modern::paint::key (g, s.name, t, gs.name.empty() ? "GROUP " + juce::String (gi + 1) : juce::String (gs.name), fed, modern::KeyKind::Normal, {}, t.s (21));
            modern::paint::key (g, s.dest, t, "TO " + (gs.dest == 0 ? juce::String ("MASTER") : "G" + juce::String (gs.dest)), false, modern::KeyKind::Secondary, {}, t.s (21));
            modern::paint::key (g, s.mute, t, "MUTE", gs.mute, modern::KeyKind::Record, {}, t.s (21));
            modern::paint::key (g, s.solo, t, "SOLO", proc.muteSolo.groupSolo[gi], modern::KeyKind::Secondary, {}, t.s (21));
            int hiddenFx = 0;
            for (int k = 0; k < kChannelInserts; ++k)
            {
                const auto& sl = gs.inserts[k];
                if (s.ins[k].isEmpty()) { hiddenFx += sl.type != FxType::None; continue; }
                modern::paint::key (g, s.ins[k], t, insertText (sl, k), sl.active(), modern::KeyKind::Normal, {}, t.s (19));
                paintKeyBadge (g, s.ins[k], fxSlotBadge (proc.song, groupSlot (gi, k)), t.accent);
            }
            if (! s.more.isEmpty())
                modern::paint::key (g, s.more, t, insOpen ? juce::String ("LESS") : "+" + juce::String (kChannelInserts - s.shown) + (hiddenFx > 0 ? " (" + juce::String (hiddenFx) + ")" : juce::String()),
                                    ! insOpen && hiddenFx > 0, modern::KeyKind::Secondary, {}, t.s (19));
            modern::paint::fader (g, s.fader, t, faderDbToPos (gs.volumeDb), faderDbToPos (0.0f), {}, false);
            modern::paint::meter (g, s.meter, t, shownLevel[gi], shownLevel[gi], t.sliderTo);
            // (a label over each bar, never on its handle)
            auto labelled = [&] (juce::Rectangle<float> row, float v, const juce::String& text)
            {
                auto top = row.removeFromTop (row.getHeight() * 0.45f);
                g.setColour (t.text); g.setFont (t.label (18));
                g.drawText (text, top.reduced (t.s (4), 0), juce::Justification::centredLeft, true);
                modern::paint::hslider (g, row, t, v, {});
            };
            if (! s.aside) labelled (s.pan, (float) gs.pan / 255.0f, "BALANCE " + panText (gs.pan));
            for (int r = 0; r < kReturns && ! s.aside; ++r)
            {
                labelled (s.send[r], gs.send[r], juce::String ("SEND ") + (char) ('A' + r) + " " + juce::String ((int) std::lround (gs.send[r] * 100)) + "%");
                modern::paint::key (g, s.pre[r], t, "PRE", gs.sendPre[r], modern::KeyKind::Secondary, {}, t.s (19));
            }
            g.setColour (t.text); g.setFont (t.label (18));
            g.drawText (juce::String (std::lround (gs.volumeDb * 10) / 10.0, 1) + " DB  " + juce::String (tracksInto (gi)) + " TRK",
                        s.level, juce::Justification::centred, true);
        }
        // the tracks' destinations
        const float top = (float) getHeight() - trackAreaHeight();
        g.setColour (t.accent); g.setFont (t.label (20));
        g.drawText ("TRACK DESTINATIONS", juce::Rectangle<float> (t.s (16), top, t.s (400), t.s (36)), juce::Justification::centredLeft);
        for (int tr = 0; tr < proc.song.numTracks && tr < kMixTracks; ++tr)
        {
            const int d = m.trackDest[tr];
            modern::paint::key (g, trackKey (tr), t, juce::String (tr + 1) + " " + trackName (tr).substring (0, 8) + " > " + (d == 0 ? juce::String ("M") : "G" + juce::String (d)),
                                d != 0, modern::KeyKind::Normal, {}, t.s (19));
        }
        if (said.isNotEmpty())
        {
            g.setColour (t.text); g.setFont (t.label (17));
            g.drawText (said, juce::Rectangle<float> (t.s (16), (float) getHeight() - t.s (24), (float) getWidth() - t.s (32), t.s (20)), juce::Justification::centredLeft, true);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto p = e.position;
        drag = {};
        for (int gi = 0; gi < kGroups; ++gi)
        {
            const auto s = stripRect (gi);
            if (s.name.contains (p)) { if (e.getNumberOfClicks() >= 2) startRename (gi); return; }
            if (s.dest.contains (p)) { showDestMenu (gi); return; }
            if (s.mute.contains (p)) { toggleMute (gi); return; }
            if (s.solo.contains (p)) { toggleSolo (gi, e.mods.isCommandDown() || e.mods.isCtrlDown()); return; }
            if (s.more.contains (p)) { insOpen = ! insOpen; repaint(); return; }   // (every group together: the faders stay level)
            for (int k = 0; k < kChannelInserts; ++k)
                if (s.ins[k].contains (p))
                {
                    const int slot = groupSlot (gi, k);
                    if (e.mods.isPopupMenu()) { if (onSlotMenu) onSlotMenu (slot); }
                    else if (e.mods.isShiftDown()) toggleInsertBypass (gi, k);
                    else if (onOpenEffect) onOpenEffect (slot);
                    return;
                }
            for (int r = 0; r < kReturns; ++r)
            {
                if (s.pre[r].contains (p)) { togglePre (gi, r); return; }
                if (s.send[r].contains (p)) { begin (gi, 2 + r, "GROUP " + juce::String (gi + 1) + " SEND " + juce::String::charToString ((juce::juce_wchar) ('A' + r))); mouseDrag (e); return; }
            }
            if (s.pan.contains (p))
            {
                if (e.getNumberOfClicks() >= 2) { change ("GROUP " + juce::String (gi + 1) + " BALANCE CENTRED", [gi] (MixerSettings& m) { m.group[gi].pan = 128; }); return; }
                begin (gi, 1, "GROUP " + juce::String (gi + 1) + " BALANCE"); mouseDrag (e); return;
            }
            if (s.fader.contains (p))
            {
                if (e.getNumberOfClicks() >= 2) { change ("GROUP " + juce::String (gi + 1) + " FADER AT 0 DB", [gi] (MixerSettings& m) { m.group[gi].volumeDb = 0.0f; }); return; }
                begin (gi, 0, "GROUP " + juce::String (gi + 1) + " FADER"); mouseDrag (e); return;
            }
        }
        for (int tr = 0; tr < proc.song.numTracks && tr < kMixTracks; ++tr)
            if (trackKey (tr).contains (p)) { showTrackMenu (tr); return; }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (drag.group < 0) return;
        const auto s = stripRect (drag.group);
        const int gi = drag.group;
        if (drag.what == 0)
        {
            const float pos = juce::jlimit (0.0f, 1.0f, (s.fader.getBottom() - e.position.y) / std::max (1.0f, s.fader.getHeight()));
            const float db = faderPosToDb (pos);
            proc.withLock ([&] { proc.song.mixer.group[gi].volumeDb = db; });
        }
        else if (drag.what == 1)
        {
            const int pan = juce::jlimit (0, 255, (int) std::lround ((e.position.x - s.pan.getX()) / std::max (1.0f, s.pan.getWidth()) * 255.0f));
            proc.withLock ([&] { proc.song.mixer.group[gi].pan = pan; });
        }
        else
        {
            const int r = drag.what - 2;
            const float v = juce::jlimit (0.0f, 1.0f, (e.position.x - s.send[r].getX()) / std::max (1.0f, s.send[r].getWidth()));
            proc.withLock ([&] { proc.song.mixer.group[gi].send[r] = v; });
        }
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (drag.group >= 0) { say (drag.label + " SET"); if (onChanged) onChanged(); }
        drag = {};
    }

private:
    struct Drag { int group = -1, what = 0; juce::String label; };
    PaulaProcessor& proc;
    PixButton closeBtn { "CLOSE" };
    juce::TextEditor nameEd;
    int renaming = -1;
    juce::String said;
    Drag drag;
    float shownLevel[kGroups] {};
    bool insOpen = false;   // (stage 6) "+n" pressed: all 8 inserts shown on every group's strip
    int64_t meterClock = 0;   // (stages 10 / 11)

    void begin (int g, int what, const juce::String& label) { proc.history.mixer (label); drag.group = g; drag.what = what; drag.label = label; }
    void say (const juce::String& s) { said = s; if (onStatus) onStatus (s); repaint(); }
    void change (const juce::String& what, std::function<void (MixerSettings&)> fn)
    {
        proc.history.mixer (what);
        proc.withLock ([&] { fn (proc.song.mixer); });
        proc.applyMuteSolo();   // (stage 9: a destination changed - what a group SOLO reaches may have too)
        say (what);
        if (onChanged) onChanged();
    }
    juce::String trackName (int t) const
    {
        const auto& nm = t < (int) proc.song.trackNames.size() ? proc.song.trackNames[(size_t) t] : std::string();
        return nm.empty() ? "TRK " + juce::String (t + 1) : juce::String (nm).toUpperCase();
    }
    int tracksInto (int g) const { int n = 0; for (int t = 0; t < proc.song.numTracks && t < kMixTracks; ++t) n += proc.song.mixer.trackDest[t] == g + 1; return n; }
    static juce::String panText (int pan) { return pan == 128 ? juce::String ("C") : (pan < 128 ? "L" + juce::String ((128 - pan) * 100 / 128) : "R" + juce::String ((pan - 128) * 100 / 127)); }
    void showDestMenu (int g)
    {
        std::vector<MenuItem> items;
        for (auto& [d, nm] : destChoices (g)) items.push_back ({ nm, [this, g, d = d] { setGroupDest (g, d); } });
        showMenu ("GROUP " + juce::String (g + 1) + " GOES TO", std::move (items));
    }
    void showTrackMenu (int tr)
    {
        std::vector<MenuItem> items;
        for (auto& [d, nm] : destChoices (-1)) items.push_back ({ nm, [this, tr, d = d] { setTrackDest (tr, d); } });
        showMenu ("TRACK " + juce::String (tr + 1) + " (" + trackName (tr) + ") GOES TO", std::move (items));
    }
    void startRename (int g)
    {
        renaming = g;
        const auto& t = modern::live();
        nameEd.setFont (t.label (18));
        nameEd.setBounds (stripRect (g).name.toNearestInt());
        nameEd.setText (proc.song.mixer.group[g].name, false);
        nameEd.setVisible (true); nameEd.grabKeyboardFocus(); nameEd.selectAll();
    }
    void commitName()
    {
        if (! nameEd.isVisible() || renaming < 0) return;
        nameEd.setVisible (false);
        if (nameEd.getText().trim().toUpperCase().toStdString() != proc.song.mixer.group[renaming].name) rename (renaming, nameEd.getText());
        renaming = -1;
        grabKeyboardFocus();
    }
    void timerCallback() override
    {
        // (stages 10 / 11) the shared meters as heard now: each group after its fader
        const auto hm = proc.heardMeters (meterClock);
        for (int gi = 0; gi < kGroups; ++gi) shownLevel[gi] = std::max (hm.group[gi], shownLevel[gi] * 0.85f);
        repaint();
    }
};
} // namespace prv::ui
