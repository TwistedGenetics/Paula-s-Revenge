// Paula's Revenge - (Production Workflow D16 DIAGNOSTIC, PW CP5/CP6 review s4B) the timing and latency page: the scheduling and the
// audible positions, the device (its reported latency and its buffer, shown apart so a double count can be seen), the visual calibration,
// the delay compensation of every track, instrument, effect, return and the master, and the processing (load, missed deadlines).
// Read only: it changes nothing and never touches the sound. Linux shows the figures; the native ones are what CoreAudio / ASIO say.
#pragma once
#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "../Diagnostics.h"
#include "modern/ModernTheme.h"
#include "Widgets.h"
#include "MixerPage.h"

namespace prv::ui
{
struct TimingLine { juce::String section, label, value; };

inline std::vector<TimingLine> timingReport (PaulaProcessor& proc)
{
    std::vector<TimingLine> out;
    const double rate = proc.getSampleRate();   // (0 before the audio has started: samples only)
    auto ms = [rate] (int64_t smp) { return juce::String ((double) smp * 1000.0 / rate, 1) + " MS"; };
    auto both = [&] (int64_t smp) { return juce::String (smp) + " SAMPLES" + (rate > 0 ? " (" + ms (smp) + ")" : juce::String()); };
    auto pos = [] (int seq, int blk, int line) { return "POSITION " + juce::String (seq).paddedLeft ('0', 3) + "  BLOCK " + juce::String (blk).paddedLeft ('0', 3) + "  LINE " + juce::String (line).paddedLeft ('0', 3); };
    auto& pl = proc.player;
    // positions: what the engine is scheduling now, and what you hear (the screen follows the latter - VDC)
    const auto heard = proc.shownPosition();
    out.push_back ({ "POSITIONS", "SCHEDULING (THE ENGINE)", pos (pl.uiSeqPos.load(), pl.uiBlock.load(), pl.uiLine.load()) });
    out.push_back ({ "POSITIONS", "AUDIBLE (THE SCREEN)", pos (heard.seqPos, heard.block, heard.line) + (heard.playing ? juce::String() : juce::String ("  (STOPPED)")) });
    const int pdc = pl.latencySamples(), dev = proc.deviceOutLatency.load(), cal = proc.visualOffsetMs.load();
    const int64_t behind = (int64_t) pdc + dev + (rate > 0 ? (int64_t) std::llround (cal * rate / 1000.0) : 0);
    out.push_back ({ "POSITIONS", "AUDIBLE BEHIND SCHEDULING", both (behind) + " = COMPENSATION + DEVICE + CALIBRATION" });
    // the device: what it reports and its buffer, apart (the play line adds both - if the device's own figure already holds a buffer,
    // the native check shows it as one buffer too late)
    const int rep = proc.deviceReportedLatency.load(), buf = proc.deviceBuffer.load();
    out.push_back ({ "DEVICE", "SAMPLE RATE", rate > 0 ? juce::String ((int) std::lround (rate)) + " HZ" : juce::String ("NOT RUNNING YET (THE CALIBRATION IS LEFT OUT BELOW)") });
    out.push_back ({ "DEVICE", "BUFFER", buf > 0 ? both (buf) : juce::String ("NOT KNOWN (NO DEVICE OPEN - A TEST OR A HOST)") });
    out.push_back ({ "DEVICE", "OUTPUT LATENCY IT REPORTS", buf > 0 || rep > 0 ? both (rep) : juce::String ("NOT KNOWN") });
    out.push_back ({ "DEVICE", "USED FOR THE PLAY LINE", both (dev) + (buf > 0 ? " (REPORTED + ONE BUFFER - NATIVE CHECK: NOT COUNTED TWICE)" : juce::String()) });
    out.push_back ({ "DEVICE", "INPUT LATENCY IT REPORTS", proc.deviceInLatency.load() > 0 || buf > 0 ? both (proc.deviceInLatency.load()) : juce::String ("NOT KNOWN") });
    out.push_back ({ "DEVICE", "VISUAL CALIBRATION", juce::String (cal) + " MS (RIGHT-CLICK SONG)" });
    // (D16) the mode, what a key played now waits for, a buffer for playing
    out.push_back ({ "MODE", "MODE", proc.performing() ? juce::String ("PERFORMANCE (KEYS DIRECT; THE TRACKS STAY LINED UP)") : juce::String ("STUDIO (FULL DELAY COMPENSATION)") });
    out.push_back ({ "MODE", "PLAYING LATENCY (A KEY NOW)", both (proc.playingLatencySamples()) + (pl.directAudition.load() ? " - DIRECT: A SAMPLE ONLY THE DEVICE, A PLUG-IN INSTRUMENT THE SLOWEST INSTRUMENT TOO" : " - THROUGH A TRACK: THE COMPENSATION + THE DEVICE") });
    out.push_back ({ "MODE", "BUFFER FOR PLAYING", proc.bufferAdvice() });
    // (NEW-062 Option B) the song's automation lane timing
    out.push_back ({ "MODE", "AUTOMATION LANE TIMING", proc.song.automationLegacy ? juce::String ("LEGACY - A TICK EARLY, AS THIS SONG WAS SAVED (RIGHT-CLICK SONG TO CORRECT)")
                                                                             : juce::String ("CORRECTED - AT THE TICK YOU HEAR") });
    out.push_back ({ "MODE", "NOTE TIMING", proc.song.noteTimingLegacy || proc.song.lateLevelLegacy ? juce::String ("LEGACY - AS THIS SONG WAS SAVED (RIGHT-CLICK SONG TO CORRECT)") : juce::String ("CORRECTED - AS WRITTEN") });
    if (proc.performing()) out.push_back ({ "MODE", "EFFECTS OUT WHILE PERFORMING", proc.perfSkippedIds.empty() ? juce::String ("NONE") : juce::String ((int) proc.perfSkippedIds.size()) + " (BACK WHEN YOU LEAVE PERFORMANCE)" });
    // (CP12 review A) changes made while playing that had to wait for the mixer's transition capacity (never forced, never dropped)
    {
        const auto ts = pl.mixer().transitionStats();
        const double rate = std::max (1.0, proc.getSampleRate());
        out.push_back ({ "TRANSITIONS", "CHANGES THAT WAITED (LINES / EFFECT SLOTS)", juce::String (ts.lineDeferrals) + " / " + juce::String (ts.slotDeferrals)
                         + (ts.waitingNow > 0 ? " - " + juce::String (ts.waitingNow) + " WAITING NOW" : juce::String()) });
        out.push_back ({ "TRANSITIONS", "LONGEST WAIT", juce::String (1000.0 * (double) ts.longestWait / rate, 1) + " MS" });
        out.push_back ({ "TRANSITIONS", "MODULATOR LINKS IGNORED (A CIRCLE IN THE FILE)", juce::String (ts.linksIgnored) });
        out.push_back ({ "TRANSITIONS", "GROUP DELIVERIES CARRIED A BLOCK", juce::String (ts.carries) });
        // (PW.4 C01) a plug-in's delay that came or changed while playing (one loading, one changing its latency): the compensation PAUSES the
        // sound (a gap) or SKIPS some - a dropout heard at such a moment shows here
        out.push_back ({ "TRANSITIONS", "DELAY CHANGES WHILE PLAYING: PAUSES / SKIPS (LINES, THE LONGEST)", juce::String (ts.pauses) + " (" + juce::String (1000.0 * (double) ts.pausedSamples / rate, 1) + " MS) / "
                         + juce::String (ts.skips) + " (" + juce::String (1000.0 * (double) ts.skippedSamples / rate, 1) + " MS)" });
    }
    // processing
    const auto c = Diagnostics::get().counts();
    out.push_back ({ "PROCESSING", "LOAD", juce::String (juce::roundToInt (c.avgLoad * 100.0)) + "% AVERAGE, " + juce::String (juce::roundToInt (c.maxLoad * 100.0)) + "% AT MOST" });
    out.push_back ({ "PROCESSING", "AUDIO BLOCKS", juce::String (c.blocks) });
    out.push_back ({ "PROCESSING", "MISSED DEADLINES", juce::String (c.overruns) + (c.close > 0 ? " (" + juce::String (c.close) + " CLOSE)" : juce::String()) + (c.xruns > 0 ? ", DEVICE XRUNS " + juce::String (c.xruns) + " (" + juce::String (c.xrunsNear) + " ROUND A DEVICE CHANGE)" : juce::String()) });
    out.push_back ({ "PROCESSING", "DEVICE CHANGES", juce::String (c.deviceChanges) + (c.deviceChanges > 0 ? " (THE AUDIO STOPPED AND STARTED IN " + juce::String (c.deviceRestarts) + ")" : juce::String()) });
    // delay compensation: in total, each track and instrument that has some, each effect that reports some, the returns and the master
    auto& mx = pl.mixer();
    out.push_back ({ "DELAY COMPENSATION", "IN TOTAL", both (pdc) });
    const auto& m = proc.song.mixer;
    for (int t = 0; t < std::min (proc.song.numTracks, kMixTracks); ++t)
        if (const int l = mx.trackLatency (t); l > 0) out.push_back ({ "DELAY COMPENSATION", "TRACK " + juce::String (t + 1), both (l) });
    for (int i = 0; i < kMixInstruments; ++i)
        if (const int l = mx.instrumentLatency (m, i); l > 0)
            out.push_back ({ "DELAY COMPENSATION", "INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " (ITS OWN EFFECTS)", both (l) });
    // (mixer stages 6 / 11) each group with its own latency and when its output is ready; where the master and the returns line up
    for (int g = 0; g < kGroups; ++g)
        if (const int l = mx.groupLatency (g); l > 0 || mx.groupArrival (g) > 0)
            out.push_back ({ "DELAY COMPENSATION", "GROUP " + juce::String (g + 1) + (m.group[g].name.empty() ? juce::String() : " " + juce::String (m.group[g].name)),
                             both (l) + " ITS OWN, READY AT " + both (mx.groupArrival (g)) });
    if (mx.routeMasterLatency() > 0) out.push_back ({ "DELAY COMPENSATION", "GROUPS INTO THE MASTER LINED UP AT", both (mx.routeMasterLatency()) });
    if (mx.routeSendLatency() > 0) out.push_back ({ "DELAY COMPENSATION", "SENDS INTO THE RETURNS LINED UP AT", both (mx.routeSendLatency()) });
    if (const int r = mx.trackStemOffset() - mx.returnStemOffset(); r > 0) out.push_back ({ "DELAY COMPENSATION", "SEND RETURNS (AND GROUPS)", both (r) });
    if (const int ma = mx.returnStemOffset(); ma > 0) out.push_back ({ "DELAY COMPENSATION", "MASTER", both (ma) });
    // uncompensated: effects later than compensation can follow (counted by the mixer), and effects taken out while performing
    {
        const int over = mx.latencyOverLimit();
        out.push_back ({ "DELAY COMPENSATION", "UNCOMPENSATED", over > 0 ? juce::String (over) + " - THE LATEST " + both (mx.latencyOverLimitWorst()) + " (OVER THE LIMIT: OUT OF TIME BY THE DIFFERENCE)"
                                                                       : juce::String ("NONE") });
    }
    int effects = 0;
    for (int slot = 0; slot < kTotalSlots; ++slot)
    {
        const int reported = mx.slotLatencyReported (slot);
        if (reported <= 0) continue;
        ++effects;
        const auto& s = m.slot (slot);
        const juce::String name = s.type == FxType::Plugin ? juce::String (s.pluginName).toUpperCase() : juce::String (fxName (s.type));
        const int used = mx.slotLatency (slot);
        out.push_back ({ "DELAY COMPENSATION", "EFFECT " + name + " (" + MixerPage::slotOwner (slot) + " INSERT " + juce::String (insertOfSlot (slot) + 1) + ")",
                         both (reported) + " REPORTED, " + (used < reported ? "OVER THE LIMIT: " + both (used) : both (used)) + " COMPENSATED" });
    }
    if (effects == 0) out.push_back ({ "DELAY COMPENSATION", "EFFECTS", "NONE REPORTS A DELAY" });
    return out;
}

// the page: the report, refreshed four times a second, in big high-contrast lines; CLOSE (or Esc) goes back
class TimingPanel : public juce::Component, private juce::Timer
{
public:
    explicit TimingPanel (PaulaProcessor& p) : proc (p)
    {
        closeBtn.onClick = [this] { close(); };
        addAndMakeVisible (closeBtn);
        setWantsKeyboardFocus (true);
    }
    std::function<void()> onClosed;
    void open() { lines = timingReport (proc); setVisible (true); toFront (true); startTimerHz (4); grabKeyboardFocus(); repaint(); }
    void close() { stopTimer(); setVisible (false); if (onClosed) onClosed(); }
    bool isOpen() const { return isVisible(); }
    const std::vector<TimingLine>& shownLines() const { return lines; }   // (tests)
    void resized() override
    {
        const auto& t = modern::live();
        closeBtn.setBounds (getWidth() - (int) t.s (130), (int) t.s (10), (int) t.s (118), (int) t.s (40));
    }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { close(); return true; }
        if (k == juce::KeyPress::downKey || k == juce::KeyPress::pageDownKey) { scrollBy (k == juce::KeyPress::downKey ? 1 : 8); return true; }
        if (k == juce::KeyPress::upKey || k == juce::KeyPress::pageUpKey) { scrollBy (k == juce::KeyPress::upKey ? -1 : -8); return true; }
        return false;
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { scrollBy (w.deltaY < 0 ? 2 : -2); }
    void scrollBy (int linesDown) { firstLine = juce::jlimit (0, std::max (0, (int) lines.size() - 4), firstLine + linesDown); repaint(); }
    int scrolledTo() const { return firstLine; }
    void paint (juce::Graphics& g) override
    {
        const auto& t = modern::live();
        g.fillAll (t.window);
        g.setColour (t.screen); g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (t.s (6)), t.s (8));
        g.setColour (t.text);
        g.setFont (t.label (26));
        g.drawText ("TIMING AND LATENCY (DIAGNOSTIC)", juce::Rectangle<float> (t.s (16), t.s (10), (float) getWidth() - t.s (160), t.s (40)), juce::Justification::centredLeft);
        float y = t.s (62);
        const float lineH = t.s (30), labelW = std::min ((float) getWidth() * 0.42f, t.s (420));
        juce::String section;
        for (int n = firstLine; n < (int) lines.size(); ++n)
        {
            const auto& l = lines[(size_t) n];
            if (y > (float) getHeight() - lineH * 2 - t.s (6))   // (Jamie, 1 Jan 2027: nothing said that LOAD and MISSED DEADLINES were further down)
            {
                g.setColour (t.accent); g.setFont (t.label (19)); g.drawText ("SCROLL DOWN: " + juce::String ((int) lines.size() - n) + " MORE LINES (PROCESSING, DELAY COMPENSATION)", juce::Rectangle<float> (t.s (16), (float) getHeight() - lineH - t.s (6), (float) getWidth() - t.s (32), lineH), juce::Justification::centredLeft); break;
            }
            if (l.section != section)
            {
                section = l.section;
                y += t.s (6);
                g.setColour (t.accent); g.setFont (t.label (20));
                g.drawText (section, juce::Rectangle<float> (t.s (16), y, (float) getWidth() - t.s (32), lineH), juce::Justification::centredLeft);
                y += lineH;
            }
            g.setFont (t.label (19));
            g.setColour (t.muted);
            g.drawText (l.label, juce::Rectangle<float> (t.s (32), y, labelW, lineH), juce::Justification::centredLeft, true);
            g.setColour (t.text);
            g.drawText (l.value, juce::Rectangle<float> (t.s (32) + labelW, y, (float) getWidth() - labelW - t.s (48), lineH), juce::Justification::centredLeft, true);
            y += lineH;
        }
    }
private:
    void timerCallback() override { lines = timingReport (proc); repaint(); }
    PaulaProcessor& proc;
    std::vector<TimingLine> lines;
    int firstLine = 0;   // (the wheel or the arrow keys scroll a long list)
    PixButton closeBtn { "CLOSE" };
};
} // namespace prv::ui
