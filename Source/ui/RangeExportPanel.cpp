// Paula's Revenge - (CP17 review s9) RENDER WAV's THE HIGHLIGHTED RANGE - see RangeExportPanel.h
#include "RangeExportPanel.h"
#include "RenderPlugins.h"
#include "RenderJob.h"
#include "ChoiceBox.h"
#include "Tooltips.h"
#include "modern/ModernTheme.h"
#include "../PluginProcessor.h"
#include "../SongFile.h"
#include "../engine/MuteSolo.h"

namespace prv::ui
{
// (CP19 review s2) the export's thread and everything it touches: never killed, never freed under it - RenderJob
struct RangeExportPanel::Job : RenderJob
{
    Job() : RenderJob ("RANGE EXPORT") {}
    std::unique_ptr<Song> song;
    PaulaOptions opts;
    double rate = 48000.0;
    RangeExport ex;
    juce::File base;
    bool folderExisted = true;   // (its folder was there before it started: a late CANCEL never removes what it didn't make)
    std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)> synths;
    std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> plugins;
    bool ok = false;
    juce::String error = "CANCELLED";
    void render() override { ok = renderSongToWav (*song, opts, rate, base, error, plugins, synths, true, nullptr, nullptr, &ex); }
};

RangeExportPanel::RangeExportPanel (PaulaProcessor& p) : proc (p)
{
    setWantsKeyboardFocus (true);
    getProperties().set ("prvModern", true);
    for (int k = 0; k < 4; ++k) { rateBtn[k].setClickingTogglesState (false); rateBtn[k].onClick = [this, k] { setRate (k); }; addAndMakeVisible (rateBtn[k]); }
    for (int k = 0; k < 3; ++k) { bitsBtn[k].setClickingTogglesState (false); bitsBtn[k].onClick = [this, k] { setBits (k); }; addAndMakeVisible (bitsBtn[k]); }
    whereBtn.onClick = [this]
    {
        juce::Component::SafePointer<RangeExportPanel> safe (this);
        if (onChooseWhere) onChooseWhere ([safe] (juce::File f) { if (safe != nullptr && f != juce::File()) safe->setBase (f); });
    };
    exportBtn.onClick = [this] { exportNow(); };
    cancelBtn.onClick = [this] { cancel(); };
    for (auto* b : { &whereBtn, &exportBtn, &cancelBtn }) addAndMakeVisible (*b);
    anywayBtn.onClick = [this] { exportAnyway(); };
    addChildComponent (anywayBtn);
    setTip (&anywayBtn, "EXPORT ANYWAY - INCOMPLETE\nWrite the files without the plug-ins named: they won't be the song's sound. The guide and the report say so");
    setTip (&exportBtn, "EXPORT\nRender the highlighted range into a new folder - a WAV per lane, all lined up and the same length; nothing in the song changes");
    setTip (&cancelBtn, "CANCEL\nWhile rendering: stop at its next block, nothing left written (again while it stops: close - it is cleared up by itself). Otherwise: close");
    setTip (&whereBtn, "CHOOSE WHERE...\nA name: the folder \"<name> LANES\" is made beside it (a new one if that exists - never over anything)");
}

// (CP19 review s2) the window closing while it exports: asked to stop; destroyed here once its thread has ended (within a block), else
// kept by RenderJob until it does - never killed, never freed under it. What it had written goes as on any CANCEL
RangeExportPanel::~RangeExportPanel()
{
    stopTimer();
    if (job == nullptr) return;
    const auto dir = job->ex.folder; const bool existed = job->folderExisted;
    // (ended: what it wrote goes, as on CANCEL. Still in a plug-in: its own CANCEL path clears its files when it gets to its next block)
    if (RenderJob::release (std::move (job)) && ! existed && dir.isDirectory()) dir.deleteRecursively();
}

void RangeExportPanel::open (int block, int line0, int line1, int track0, int track1, const juce::File& b)
{
    // (CP19 review s2) opened again while an export runs or is stopping: kept as it is - never a second job, never this one dropped
    if (job != nullptr) { refresh(); grabKeyboardFocus(); return; }
    scope = {};
    scope.block = proc.song.safeBlock (block);
    const auto& bl = proc.song.blocks[(size_t) scope.block];
    scope.line0 = juce::jlimit (0, bl.lines - 1, line0); scope.line1 = juce::jlimit (scope.line0, bl.lines - 1, line1);
    scope.track0 = juce::jlimit (0, kMaxTracks - 1, track0); scope.track1 = juce::jlimit (scope.track0, kMaxTracks - 1, track1);
    scope.withFx = true;
    base = b;
    refresh();
    grabKeyboardFocus();
}

void RangeExportPanel::setRate (int r) { if (rendering()) return; rate = juce::jlimit (0, 3, r); refresh(); }
void RangeExportPanel::setBits (int b) { if (rendering()) return; bits = juce::jlimit (0, 2, b); refresh(); }
void RangeExportPanel::setBase (const juce::File& f) { if (rendering()) return; base = f.hasFileExtension ("wav") ? f : f.withFileExtension ("wav"); refresh(); }

double RangeExportPanel::sampleRate() const
{
    return rate == 1 ? 44100.0 : rate == 2 ? 48000.0 : rate == 3 ? 96000.0 : (proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0);
}

juce::File RangeExportPanel::folder() const { return newLaneFolder (base); }

std::vector<RangeExportPanel::Row> RangeExportPanel::rows() const
{
    // the same files renderSongToWav writes for a range: its tracks with notes, the returns, the groups they reach, the master - each
    // with what it holds, and where a file's sound is also inside a group's file (imported together, it would double)
    std::vector<Row> out;
    auto rs = rangeSong (proc.song, scope);
    const bool routed = mixroute::valid (rs->mixer);
    const auto used = usedTracks (*rs);
    auto alsoIn = [&] (int dest, const juce::String& what) -> Row
    {
        if (! routed || dest <= 0) return { {}, what, 0 };
        return { {}, what + " - ALSO INSIDE " + stemFileName (Player::kGroupStem0 + dest - 1, rs.get()).upToLastOccurrenceOf (".", false, false)
                       + ": IMPORT ONE OR THE OTHER", 2 };
    };
    auto add = [&] (int stem, Row r) { r.file = stemFileName (stem, rs.get()); out.push_back (r); };
    for (int t = scope.track0; t <= scope.track1; ++t)
        if (used[(size_t) t]) add (t, alsoIn (rs->mixer.trackDest[t], "THE TRACK AFTER ITS FADER"));
    for (int r = 0; r < kReturns; ++r)
        add (kMaxTracks + r, alsoIn (rs->mixer.ret[r].dest, "SEND " + juce::String::charToString ((juce::juce_wchar) ('A' + r)) + "'S RETURN (WHAT THESE TRACKS SEND TO IT)"));
    if (routed)
        for (int g = 0; g < kGroups; ++g)
        {
            bool fed = false;
            for (int t = scope.track0; t <= scope.track1; ++t) fed = fed || MuteSolo::reaches (rs->mixer, t, g);
            if (fed) add (Player::kGroupStem0 + g, alsoIn (rs->mixer.group[g].dest, "THE GROUP, WITH ITS TRACKS IN IT"));
        }
    add (Player::kStems - 1, { {}, "THE WHOLE MIX OF THE RANGE", 1 });
    std::sort (out.begin(), out.end(), [] (const Row& a, const Row& b) { return a.file < b.file; });   // (by number, as a folder lists them)
    out.insert (out.begin(), Row { "00 LANES GUIDE.txt", "WHICH FILES MAKE THE MIX, AND THE RATE, BIT DEPTH AND RANGE", 1 });
    return out;
}

juce::StringArray RangeExportPanel::filesToWrite() const
{
    juce::StringArray out;
    for (const auto& r : rows()) out.add (r.file);
    return out;
}

bool RangeExportPanel::rendering() const { return job != nullptr && ! job->finished(); }
double RangeExportPanel::progress() const { return job != nullptr ? job->prog.load() : 0.0; }

void RangeExportPanel::exportNow() { startExport (false); }
bool RangeExportPanel::exportAnyway() { return ! missing.isEmpty() && startExport (true); }

bool RangeExportPanel::startExport (bool anyway)
{
    if (job != nullptr) { if (onStatus) onStatus (RenderJob::busyText()); return false; }
    if (RenderJob::live() > 0) { if (onStatus) onStatus ("NOT STARTED: " + RenderJob::busyText()); return false; }   // (CP19 review s2: one render at a time, app-wide)
    if (base == juce::File()) { if (onStatus) onStatus ("CHOOSE WHERE FIRST"); return false; }
    if (const auto why = gridRangeFault (proc.song, scope); ! why.empty()) { if (onStatus) onStatus ("NOT STARTED: " + juce::String (why)); return false; }
    proc.capturePluginStates();
    job = std::make_unique<Job>();
    job->song = rangeSong (proc.song, scope);   // (a copy of just the range: the song itself is never touched)
    proc.withLock ([&] { job->opts = proc.player.options; });
    job->rate = sampleRate();
    job->base = base;
    uint32_t mask = 0;
    for (int t = scope.track0; t <= scope.track1; ++t) mask |= 1u << t;
    job->ex.tracks = mask;
    job->ex.bits = bits == 0 ? 16 : bits == 1 ? 24 : 32;
    job->ex.folder = lastFolder = folder();
    job->folderExisted = job->ex.folder.exists();
    const double spl = std::max (1, job->song->speed) * 2.5 / std::max (32, job->song->tempo);
    job->ex.expectedSamples = spl * (scope.line1 - scope.line0 + 1) * job->rate;
    job->ex.guideHeader = "RANGE: BLOCK " + juce::String (scope.block).paddedLeft ('0', 3) + ", LINES " + juce::String (scope.line0).paddedLeft ('0', 3) + " - "
                        + juce::String (scope.line1).paddedLeft ('0', 3) + ", TRACKS " + juce::String (scope.track0 + 1) + " - " + juce::String (scope.track1 + 1)
                        + "\n" + juce::String ((int) job->rate) + " HZ, " + (bits == 2 ? juce::String ("32-BIT FLOAT") : juce::String (job->ex.bits) + "-BIT")
                        + ". Every file starts at the range's first line (the plug-ins' delay taken off alike) and has the same length, tails included.\n";
    // (CP18 review s7) only the plug-ins this range needs (its instruments, their inserts, its tracks', the groups they reach, the returns
    // and the master): one that can't be loaded stops the export until the user chooses EXPORT ANYWAY - INCOMPLETE (then the guide says so)
    std::vector<juce::String> leftOut;
    BounceRange need; need.block = 0; need.line0 = 0; need.line1 = scope.line1 - scope.line0; need.track0 = scope.track0; need.track1 = scope.track1; need.withFx = need.instrumentFx = true;
    const auto needs = renderNeeds (*job->song, need);
    holdPlugins (job->held, *job->song, job->rate, testPluginFactory ? testPluginFactory : proc.pluginFactory(), proc.synthFactory(), leftOut, job->plugins, job->synths, &needs);
    missing = juce::StringArray (leftOut.data(), (int) leftOut.size());
    if (! missing.isEmpty() && ! anyway)
    {
        job->requestStop(); job->go (true);   // (never started: ended here, at once - then its plug-ins go, on this thread)
        job.reset();
        if (onStatus) onStatus ("NOT STARTED: " + missing.joinIntoString (", ") + " COULDN'T BE LOADED - THE FILES WOULDN'T BE THE SONG'S SOUND. EXPORT ANYWAY - INCOMPLETE, OR CANCEL");
        refresh();
        return false;
    }
    job->ex.incomplete = missing;
    job->gate = holdForTest;
    job->ex.progress = job->progressFn();
    if (onStatus) onStatus ("EXPORTING THE RANGE INTO " + job->ex.folder.getFileName() + " - CANCEL STOPS IT AT ITS NEXT BLOCK" + (missing.isEmpty() ? juce::String() : " (INCOMPLETE: WITHOUT " + missing.joinIntoString (", ") + ")"));
    job->go (false);
    startTimerHz (30);
    refresh();
    return true;
}

void RangeExportPanel::cancel()
{
    // (CP19 review s2) "cancelled" is said only once the thread has really stopped (timerCallback); CANCEL again while it stops closes
    // the panel - it is cleared up by itself and nothing it wrote is left
    if (rendering())
    {
        if (job->stopAsked()) { if (onStatus) onStatus ("EXPORT STILL STOPPING - IT IS CLEARED UP BY ITSELF, NOTHING LEFT WRITTEN"); if (onClose) onClose(); return; }
        job->requestStop();
        if (onStatus) onStatus ("STOPPING THE EXPORT - NOTHING WILL BE LEFT WRITTEN");
        refresh();
        return;
    }
    if (job != nullptr) { job->requestStop(); return; }   // (ended, not yet taken in: the next tick clears it - nothing kept)
    if (onClose) onClose();
}

void RangeExportPanel::timerCallback()
{
    repaint();
    if (job == nullptr) { stopTimer(); return; }
    if (! job->finished())
    {
        if (job->stopAsked() && ! toldStuck && job->stuckSeconds() >= RenderJob::stuckAfter)
        {
            toldStuck = true;
            if (onStatus) onStatus (job->detail ("EXPORT").joinIntoString (". "));
            refresh();
        }
        return;
    }
    stopTimer();
    toldStuck = false;
    auto j = std::move (job);
    const bool cancelledLate = j->cancelled && j->ok;   // (CANCEL after the files were written, before they were taken in)
    const bool ok = j->ok && ! j->cancelled; const auto err = j->cancelled ? juce::String ("CANCELLED") : j->error; const auto dir = j->ex.folder;
    const bool existed = j->folderExisted;
    const bool exact = j->ex.exact; const auto acts = j->ex.masterActs; const auto silent = j->ex.silentLanes; const auto incomplete = j->ex.incomplete;
    RenderJob::release (std::move (j));   // (the thread has ended: joined; its plug-ins released here, on the message thread)
    if (! ok)
    {
        // nothing half-written: the files go to temporaries and are put in place only when all are good; an empty new folder goes too.
        // (CP19 review s2) a CANCEL that came after the files were finished: the folder this export made goes with them - "nothing
        // written" is then true (a folder that was there before is never touched)
        if (cancelledLate && ! existed && dir.isDirectory()) dir.deleteRecursively();
        if (dir.isDirectory() && dir.getNumberOfChildFiles (juce::File::findFilesAndDirectories | juce::File::ignoreHiddenFiles) == 0) dir.deleteRecursively();
        if (onStatus) onStatus (err == "CANCELLED" ? juce::String ("EXPORT CANCELLED - NOTHING WRITTEN") : "CAN'T EXPORT: " + err);
        refresh();
        return;
    }
    // (CP18 review s7 / s9) the completion report: incomplete first, silent lanes, and whether the mix files make MASTER exactly
    lastReport = "EXPORTED THE RANGE INTO " + dir.getFileName()
               + (incomplete.isEmpty() ? juce::String() : " - INCOMPLETE, NOT THE SONG'S SOUND: WITHOUT " + incomplete.joinIntoString (", "))
               + (silent.isEmpty() ? juce::String() : " - CAME OUT SILENT: " + silent.joinIntoString (", "))
               + (exact ? juce::String (" - THE MIX FILES ADD UP TO MASTER EXACTLY (00 LANES GUIDE.TXT)")
                        : " - MASTER IS THE MIX (" + (acts.isEmpty() ? juce::String ("THE OUTPUT STAGE") : acts.toUpperCase()) + " ACT ON THE SUM) - SEE 00 LANES GUIDE.TXT");
    missing.clear();
    if (onStatus) onStatus (lastReport);
    if (onClose) onClose();
}

void RangeExportPanel::refresh()
{
    const bool busy = rendering();
    shownRows = rows();   // (worked out here, not on every paint: it copies the range)
    for (int k = 0; k < 4; ++k) { rateBtn[k].setToggleState (rate == k, juce::dontSendNotification); rateBtn[k].setEnabled (! busy); }
    for (int k = 0; k < 3; ++k) { bitsBtn[k].setToggleState (bits == k, juce::dontSendNotification); bitsBtn[k].setEnabled (! busy); }
    whereBtn.setEnabled (! busy);
    whereBtn.setButtonText (base == juce::File() ? juce::String ("CHOOSE WHERE...") : "WHERE: " + folder().getFileName().toUpperCase() + " (CHANGE...)");
    exportBtn.setEnabled (! busy && base != juce::File());
    anywayBtn.setVisible (! busy && ! missing.isEmpty());
    cancelBtn.setButtonText (busy ? (job != nullptr && job->stopAsked() ? "CLOSE" : "CANCEL (STOP)") : "CANCEL");
    resized();
    repaint();
}

bool RangeExportPanel::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey) { cancel(); return true; }
    return false;
}

void RangeExportPanel::resized()
{
    const bool mod = modern::appliesTo (*this);
    const float s = mod ? modern::live().scale : Theme::px / 3.0f;
    auto S = [s] (float v) { return v * s; };
    auto area = getLocalBounds().toFloat().reduced (S (16));
    titleArea = area.removeFromTop (S (52)); area.removeFromTop (S (8));
    footArea = area.removeFromBottom (S (64));
    optionsArea = area.removeFromBottom (S (200)); area.removeFromBottom (S (8));
    filesArea = area;
    auto inner = optionsArea.withTrimmedTop (S (34)).reduced (S (16), S (8));
    auto row1 = inner.removeFromTop (S (54)); row1.removeFromLeft (S (170));
    for (int k = 0; k < 4; ++k) rateBtn[k].setBounds (row1.removeFromLeft (S (210)).reduced (S (4), 0).toNearestInt());
    inner.removeFromTop (S (10));
    auto row2 = inner.removeFromTop (S (54)); row2.removeFromLeft (S (170));
    for (int k = 0; k < 3; ++k) bitsBtn[k].setBounds (row2.removeFromLeft (S (210)).reduced (S (4), 0).toNearestInt());
    auto foot = footArea.reduced (0, S (6));
    cancelBtn.setBounds (foot.removeFromRight (S (200)).toNearestInt()); foot.removeFromRight (S (12));
    exportBtn.setBounds (foot.removeFromRight (S (260)).toNearestInt()); foot.removeFromRight (S (12));
    if (anywayBtn.isVisible()) { anywayBtn.setBounds (exportBtn.getBounds().translated (0, -(int) S (60)).withWidth ((int) S (520)).withRightX (exportBtn.getRight())); }
    whereBtn.setBounds (foot.removeFromRight (S (560)).toNearestInt());
}

void RangeExportPanel::paint (juce::Graphics& g)
{
    const juce::String scopeText = "BLOCK " + juce::String (scope.block).paddedLeft ('0', 3) + "   LINES " + juce::String (scope.line0).paddedLeft ('0', 3) + " - "
                                 + juce::String (scope.line1).paddedLeft ('0', 3) + "   TRACKS " + juce::String (scope.track0 + 1) + " - " + juce::String (scope.track1 + 1);
    const bool busy = rendering();
    const double p = progress();
    const juce::String head = "A NEW FOLDER: " + (base == juce::File() ? juce::String ("(CHOOSE WHERE)") : folder().getFileName().toUpperCase())
                            + " - NOTHING EXISTING IS OVERWRITTEN. ALL START AT THE RANGE'S FIRST LINE, LINED UP (THE PLUG-INS' DELAY TAKEN OFF ALIKE), ONE LENGTH WITH THE TAILS";
    const juce::String tail = missing.isEmpty() ? juce::String ("NOTHING IN THE SONG, ITS PATTERN OR ITS INSTRUMENTS CHANGES")
                                                : "COULDN'T BE LOADED: " + missing.joinIntoString (", ") + " - WITHOUT IT THE FILES AREN'T THE SONG'S SOUND (EXPORT ANYWAY - INCOMPLETE, OR CANCEL)";
    if (modern::appliesTo (*this))
    {
        namespace M = modern;
        const auto& t = M::live();
        M::paint::window (g, getLocalBounds().toFloat(), t);
        auto title = titleArea;
        M::paint::text (g, "RENDER THE RANGE", title.removeFromLeft (t.s (360)), t.label (34), t.text, juce::Justification::centredLeft);
        M::paint::textFit (g, scopeText, title, t, true, t.muted, juce::Justification::centredRight, t.s (22));
        auto box = M::paint::plate (g, filesArea, t, "WHAT IT WRITES").reduced (t.s (12), t.s (6));
        M::paint::well (g, box, t, true);
        box = box.reduced (t.s (14), t.s (8));
        M::paint::textFit (g, head, box.removeFromTop (t.s (34)), t, false, t.text, juce::Justification::centredLeft, t.s (20));
        M::paint::textFit (g, tail, box.removeFromBottom (t.s (34)), t, false, missing.isEmpty() ? t.muted : t.amber, juce::Justification::centredLeft, t.s (20));
        box.removeFromTop (t.s (6));
        if (job != nullptr)   // (CP19 review s2) a plug-in not responding: said first, in full, above the files
            for (const auto& d : job->detail ("EXPORT"))
                M::paint::textFit (g, d, box.removeFromTop (t.s (34)), t, false, t.amber, juce::Justification::centredLeft, t.s (21));
        // a line per file: its name, then what it holds (amber where its sound is also inside a group's file); two columns when many
        const int n = (int) shownRows.size();
        const int cols = (n > 0 && box.getHeight() / (float) n < t.s (30)) ? 2 : 1;
        const int perCol = (n + cols - 1) / std::max (1, cols);
        const float lh = std::min (t.s (38), box.getHeight() / (float) std::max (1, perCol));
        const float colW = box.getWidth() / (float) cols;
        for (int i = 0; i < n; ++i)
        {
            const auto& r = shownRows[(size_t) i];
            auto row = juce::Rectangle<float> (box.getX() + colW * (float) (i / perCol), box.getY() + lh * (float) (i % perCol), colW - t.s (12), lh);
            M::paint::textFit (g, r.file.toUpperCase(), row.removeFromLeft (std::min (t.s (420), row.getWidth() * 0.42f)), t, true, t.text, juce::Justification::centredLeft, std::min (t.s (22), lh * 0.62f));
            M::paint::textFit (g, r.note, row, t, false, r.tone == 2 ? t.amber : t.muted, juce::Justification::centredLeft, std::min (t.s (20), lh * 0.58f));
        }
        auto op = M::paint::plate (g, optionsArea, t, "OPTIONS");
        juce::ignoreUnused (op);
        auto lab = optionsArea.withTrimmedTop (t.s (34)).reduced (t.s (16), t.s (8));
        M::paint::text (g, "RATE", lab.removeFromTop (t.s (54)).removeFromLeft (t.s (160)), t.label (20), t.muted, juce::Justification::centredLeft);
        lab.removeFromTop (t.s (10));
        M::paint::text (g, "BIT DEPTH", lab.removeFromTop (t.s (54)).removeFromLeft (t.s (160)), t.label (20), t.muted, juce::Justification::centredLeft);
        auto foot = footArea.reduced (0, t.s (6));
        foot.removeFromRight (t.s (200 + 12 + 260 + 12 + 560 + 16));
        if (busy)
        {
            if (job == nullptr || ! job->stopAsked())   // (stopping: no bar - the words get the room)
            {
                auto bar = foot.removeFromLeft (foot.getWidth() * 0.55f);
                M::paint::well (g, bar.reduced (0, t.s (16)), t);
                g.setColour (t.accent); g.fillRoundedRectangle (bar.reduced (0, t.s (16)).withWidth (bar.getWidth() * (float) juce::jlimit (0.0, 1.0, p)), t.s (3));
                foot.removeFromLeft (t.s (12));
            }
            bool amber = false;
            const auto say = job != nullptr ? job->footer ("EXPORT", amber) : juce::String();
            M::paint::textFit (g, say.isNotEmpty() ? say : juce::String ((int) std::lround (p * 100.0)) + "% - CANCEL STOPS IT AT ITS NEXT BLOCK", foot, t, false, amber ? t.amber : t.text,
                               juce::Justification::centredLeft, t.s (20));
        }
        else M::paint::textFit (g, "RENDERED AWAY FROM THE PLAYING SOUND", foot, t, false, t.muted, juce::Justification::centredLeft, t.s (19));
        return;
    }
    // the pixel skins: the same words, plainly
    const float px = Theme::px;
    const auto& pal = Theme::palFor (*this);
    g.fillAll (pal.paper);
    PixelFont::drawLeft (g, "RENDER THE RANGE  " + scopeText, titleArea, px, pal.ink);
    auto box = filesArea.reduced (px * 4);
    PixelFont::drawLeft (g, head, box.removeFromTop (px * 9), px, pal.ink);
    for (const auto& r : shownRows) PixelFont::drawLeft (g, r.file.toUpperCase() + "  " + r.note, box.removeFromTop (px * 9), px, r.tone == 2 ? pal.pressedInk : pal.ink);
    PixelFont::drawLeft (g, tail, box.removeFromTop (px * 9), px, pal.faint);
    if (busy)
    {
        bool amber = false;
        const auto say = job != nullptr ? job->footer ("EXPORT", amber) : juce::String();
        PixelFont::drawLeft (g, say.isNotEmpty() ? say : juce::String ((int) std::lround (p * 100.0)) + "%", footArea, px, amber ? pal.pressedInk : pal.ink);
    }
}
} // namespace prv::ui
