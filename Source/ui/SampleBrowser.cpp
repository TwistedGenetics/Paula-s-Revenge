// Paula's Revenge - sample browser that auditions files as you move through them
#include "SampleBrowser.h"
#include "modern/PolarPage.h"
#include "../engine/BuiltinSynths.h"
#include "../engine/PadSynth.h"
#include "../engine/SongOps.h"   // (PW item 17: loadSampleInto)
#include "../SongFile.h"
#include "../Prefs.h"
#include "LoadAsk.h"
#include "ChoiceBox.h"

namespace prv::ui
{
bool SampleBrowser::isAudioFile (const juce::File& f)
{
    return f.hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;8svx;iff;svx");
}

SampleBrowser::SampleBrowser (PaulaProcessor& p) : proc (p)
{
    setWantsKeyboardFocus (true);
    setOpaque (true);

    list.getNumRows = [this] { return (int) entries.size(); };
    list.getRowText = [this] (int r) { return entries[(size_t) r].label; };
    list.isRowDim   = [] (int) { return false; };
    list.onClick = [this] (int r, const juce::MouseEvent&) { grabKeyboardFocus(); selectRow (r, true); };
    list.onDoubleClick = [this] (int r)
    {
        selected = r;
        if (entries[(size_t) r].isDir) setDirectory (entries[(size_t) r].file);
        else loadSelected();
    };
    addAndMakeVisible (list);
    addChildComponent (search);
    search.onTextChange = [this] { setFilter (search.getText()); };
    search.onReturnKey = [this] { grabKeyboardFocus(); };
    search.onEscapeKey = [this] { if (search.isEmpty()) cancelBtn.triggerClick(); else search.clear(); grabKeyboardFocus(); };
    {
        volSlider.rangeLook = true;
        list.paintPolarRow = [this] (juce::Graphics& g, int r, juce::Rectangle<float> rr)
        {
            namespace P = modern::polar; const auto& T = modern::live(); if (r < 0 || r >= (int) entries.size()) return;
            const auto& e = entries[(size_t) r]; const auto ink = r == list.selected ? P::col::of (0xdff7ff) : T.text;
            P::cell (g, rr, T, e.isDir ? (e.label.startsWith ("/..") ? juce::String (".. (UP)") : e.file.getFileName().toUpperCase()) : e.file.getFileName(), 0.0f, 0.40f, ink);
            P::cell (g, rr, T, e.isDir ? juce::String ("folder") : e.file.getFileExtension().substring (1).toUpperCase(), 0.40f, 0.60f, ink);
            P::cell (g, rr, T, e.isDir ? juce::String() : sizeText (e.file) + (e.file == auditionFile && info.isNotEmpty() ? juce::String::fromUTF8 (" \xc2\xb7 ") + info : juce::String()), 0.60f, 1.0f, ink);
        };
    }

    auto go = [this] (juce::File::SpecialLocationType t) { setDirectory (juce::File::getSpecialLocation (t)); };
    upBtn.onClick        = [this] { if (dir.getParentDirectory() != dir) setDirectory (dir.getParentDirectory()); };
    homeBtn.onClick      = [go] { go (juce::File::userHomeDirectory); };
    musicBtn.onClick     = [go] { go (juce::File::userMusicDirectory); };
    desktopBtn.onClick   = [go] { go (juce::File::userDesktopDirectory); };
    docsBtn.onClick      = [go] { go (juce::File::userDocumentsDirectory); };
    downloadsBtn.onClick = [this] { setDirectory (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads")); };
    volumesBtn.onClick   = [this]
    {
       #if JUCE_MAC
        setDirectory (juce::File ("/Volumes"));
       #else
        setDirectory (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getParentDirectory());
       #endif
    };
    finderBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Choose a folder or sample", dir, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.8svx;*.iff;*.svx");
        juce::Component::SafePointer<SampleBrowser> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectDirectories,
                              [safe] (const juce::FileChooser& fc)
        {
            if (safe == nullptr) return;
            const auto f = fc.getResult();
            if (f.isDirectory()) safe->setDirectory (f);
            else if (f.existsAsFile())
            {
                safe->setDirectory (f.getParentDirectory());
                for (int i = 0; i < (int) safe->entries.size(); ++i)
                    if (safe->entries[(size_t) i].file == f) { safe->selectRow (i, true); break; }
            }
        });
    };

    favsOpen = prv::prefs().getBoolValue ("sampleFavouritesOpen", true);
    favsBtn.setClickingTogglesState (false); favsBtn.setTooltip ("YOUR FAVOURITE FOLDERS: SHOW OR HIDE THE LIST");
    favsBtn.onClick = [this] { showFavourites (! favsOpen); grabKeyboardFocus(); };
    favAdd.setTooltip ("PUT THE FOLDER SHOWN HERE (OR THE FOLDER PICKED IN THE LIST) INTO YOUR FAVOURITES");
    favAdd.onClick = [this] { const auto* e = selected < (int) entries.size() ? &entries[(size_t) selected] : nullptr; addFavourite (e != nullptr && e->isDir && ! e->label.startsWith ("/..") ? e->file : dir); grabKeyboardFocus(); };
    favList.getNumRows = [this] { return (int) favs.size(); };
    favList.getRowText = [this] (int i) { return favs[(size_t) i].name; };
    favList.isRowDim = [] (int) { return false; };
    favList.onClick = [this] (int i, const juce::MouseEvent& e) { favList.selected = i; favList.repaint(); if (e.mods.isPopupMenu()) favouriteMenu (i); };
    favList.onRelease = [this] { if (! favList.dragged() && favList.selected < (int) favs.size() && ! juce::ModifierKeys::currentModifiers.isPopupMenu() && ! inlineEditOpen (favName)) { goToFavourite (favList.selected); grabKeyboardFocus(); } };
    favList.onDoubleClick = [] (int) {};
    favList.onMove = [this] (int from, int to) { moveFavourite (from, to); };
    favList.getRowTooltip = [this] (int i) { return i >= 0 && i < (int) favs.size() ? favs[(size_t) i].folder.getFullPathName() + "  (RIGHT-CLICK: RENAME, MOVE, REMOVE. DRAG: MOVE)" : juce::String(); };
    favList.paintPolarRow = [this] (juce::Graphics& g, int i, juce::Rectangle<float> rr)
    {
        namespace P = modern::polar; if (i < 0 || i >= (int) favs.size()) return;
        P::cell (g, rr, modern::live(), favs[(size_t) i].name, 0.0f, 1.0f, i == favList.selected && favs[(size_t) i].folder == dir ? P::col::of (0xdff7ff) : modern::live().text);
    };
    addAndMakeVisible (favsBtn); addAndMakeVisible (favAdd); addAndMakeVisible (favList);
    updateFavourites();

    playBtn.onClick   = [this] { if (selected < (int) entries.size() && ! entries[(size_t) selected].isDir) { if (auditionFile == entries[(size_t) selected].file && proc.hasPreview()) playFrom (0); else audition (entries[(size_t) selected].file, true); } };
    stopBtn.onClick   = [this] { stopAudition(); };
    loadBtn.onClick   = [this] { loadSelected(); };
    cancelBtn.onClick = [this] { stopAudition(); if (onClose) onClose(); };
    autoBtn.setToggleState (true, juce::dontSendNotification);
    volSlider.labelChars = 4;
    volSlider.setValue (proc.previewGain.load());
    volSlider.defaultValue = 0.8f;
    volSlider.onChange = [this] (float v) { proc.previewGain = v; };

    for (auto* c : std::initializer_list<juce::Component*> { &upBtn, &homeBtn, &musicBtn, &desktopBtn, &downloadsBtn, &docsBtn, &volumesBtn, &finderBtn,
                                                             &playBtn, &stopBtn, &autoBtn, &loadBtn, &cancelBtn, &volSlider })
        addAndMakeVisible (c);
}

SampleBrowser::~SampleBrowser() { proc.midiToPreview = false; auto old = proc.stopPreview(); }

void SampleBrowser::visibilityChanged()
{
    proc.midiToPreview = isVisible();
    if (! isVisible()) { auto old = proc.stopPreview(); auditioning = false; auditionFile = juce::File(); }
}

void SampleBrowser::opened()
{
    updateFavourites();
    const auto& st = proc.editorState;
    juce::File start = st.sampleFolder.isNotEmpty() ? juce::File (st.sampleFolder) : juce::File();
    if (! start.isDirectory()) start = juce::File (prv::prefs().getValue ("sampleFolder"));
    if (! start.isDirectory()) start = juce::File::getSpecialLocation (juce::File::userMusicDirectory);
    if (! start.isDirectory()) start = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
    // (Production Workflow item 30, PG-036) replacing a sample: open where it came from, on its file - when that is known (loaded in this
    // session) and still there. A folder that has gone (a drive not connected, moved, a cloud folder not on this computer): say so and
    // open the last folder, as before. A sample kept only in the song (no folder known): the last folder, as before
    const int idx = st.instrument;
    const auto origin = proc.sampleSourceOf (idx);
    const auto hex = juce::String::toHexString (idx + 1).toUpperCase().paddedLeft ('0', 2);
    bool fromOrigin = false;
    if (origin != juce::File())
    {
        if (origin.getParentDirectory().isDirectory()) { start = origin.getParentDirectory(); fromOrigin = true; }
        else if (onStatus) onStatus (hex + "'S SAMPLE CAME FROM " + origin.getParentDirectory().getFullPathName().toUpperCase()
                                     + " - NOT THERE NOW (A DRIVE NOT CONNECTED, OR MOVED): THE LAST SAMPLE FOLDER INSTEAD");
    }
    if (start != dir || entries.empty()) setDirectory (start);
    if (fromOrigin)
    {
        for (int i = 0; i < (int) entries.size(); ++i)
            if (! entries[(size_t) i].isDir && entries[(size_t) i].file == origin) { selected = i; list.selected = i; list.ensureVisible (i); repaint(); break; }
        if (onStatus) onStatus ("REPLACE " + hex + "'S SAMPLE: THE FOLDER IT CAME FROM" + (origin.existsAsFile() ? juce::String (", ON ITS FILE") : juce::String (" (THE FILE ITSELF IS GONE)")));
    }
    updateLoadLabel();
    grabKeyboardFocus();
}

void SampleBrowser::updateLoadLabel()
{
    loadBtn.setButtonText ("LOAD INTO " + juce::String::toHexString (proc.editorState.instrument + 1).toUpperCase().paddedLeft ('0', 2)
                           + (proc.song.instruments[(size_t) proc.editorState.instrument].pluginKey == kGrainKey ? " (GRANULAR)"
                              : drumLane >= 0 && proc.song.instruments[(size_t) proc.editorState.instrument].isDrumLab() ? " (DRUM LAB LANE " + juce::String (drumLane + 1) + ")"
                              : padLayer >= 0 && proc.song.instruments[(size_t) proc.editorState.instrument].pluginKey == kPadKey
                                  ? " (PAD LAYER " + juce::String::charToString ((juce::juce_wchar) ('A' + padLayer)) + ")" : ""));
}

void SampleBrowser::setDirectory (const juce::File& d)
{
    if (! d.isDirectory()) { if (onStatus) onStatus ("CAN'T OPEN " + d.getFullPathName()); return; }
    const auto previous = dir;
    if (d != dir && filter.isNotEmpty()) { filter.clear(); search.setText ({}, false); }   // (the search is for one folder)
    dir = d; for (int i = 0; i < (int) favs.size(); ++i) if (favs[(size_t) i].folder == d) { favList.selected = i; favList.ensureVisible (i); }
    favList.repaint();
    prv::rememberFolder (proc.editorState.sampleFolder, "sampleFolder", d);
    entries.clear();

    juce::Array<juce::File> dirs, files;
    for (const auto& e : juce::RangedDirectoryIterator (d, false, "*", juce::File::findFilesAndDirectories | juce::File::ignoreHiddenFiles))
    {
        const auto f = e.getFile();
        if (f.getFileName().startsWithChar ('.')) continue;
        if (filter.isNotEmpty() && ! f.getFileName().containsIgnoreCase (filter)) continue;   // (PW.7: SEARCH SAMPLES)
        if (e.isDirectory()) { if (! f.hasFileExtension ("app;vst3;component;bundle")) dirs.add (f); }
        else if (isAudioFile (f)) files.add (f);
    }
    auto byName = [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; };
    std::sort (dirs.begin(), dirs.end(), byName);
    std::sort (files.begin(), files.end(), byName);

    if (d.getParentDirectory() != d) entries.push_back ({ d.getParentDirectory(), true, "/.. (UP)" });
    for (auto& f : dirs) entries.push_back ({ f, true, "/" + f.getFileName() });
    for (auto& f : files)
    {
        const auto kb = f.getSize() / 1024;
        const juce::String size = kb >= 1024 ? juce::String (kb / 1024.0, 1) + "MB" : juce::String (kb) + "KB";
        entries.push_back ({ f, false, f.getFileName() + "  " + size });
    }

    selected = 0;
    // when going up, land on the folder we came from
    for (int i = 0; i < (int) entries.size(); ++i)
        if (entries[(size_t) i].isDir && entries[(size_t) i].file == previous) { selected = i; break; }
    list.selected = selected;
    list.ensureVisible (selected);
    repaint();
}

void SampleBrowser::selectRow (int row, bool doAudition)
{
    if (entries.empty()) return;
    selected = juce::jlimit (0, (int) entries.size() - 1, row);
    list.selected = selected;
    list.ensureVisible (selected);
    const auto& e = entries[(size_t) selected];
    // always load the file so its waveform shows and keys/clicks can play it
    if (! e.isDir) { if (e.file != auditionFile || ! proc.hasPreview()) audition (e.file, doAudition && autoBtn.getToggleState());
                     else if (doAudition && autoBtn.getToggleState()) playFrom (0); }
    else { info = "FOLDER"; peaks.clear(); stopAudition(); auditionFile = juce::File(); }
    repaint();
}

void SampleBrowser::audition (const juce::File& f, bool playNow)
{
    std::vector<float> L, R;
    double rate = 0;
    Instrument meta;
    juce::String err;
    if (! decodeAudioFile (f, L, R, rate, meta, err)) { info = "CAN'T READ THIS FILE"; peaks.clear(); stopAudition(); repaint(); return; }

    info = juce::String (juce::roundToInt (rate)) + " HZ  " + (R.empty() ? "MONO" : "STEREO") + "  "
         + juce::String (L.size() / rate, 2) + " SEC";
    // peaks for the little waveform
    const int cols = std::max (64, (int) waveArea.getWidth());
    peaks.assign ((size_t) cols, { 0.0f, 0.0f });
    for (int x = 0; x < cols; ++x)
    {
        const size_t s0 = (size_t) ((int64_t) x * (int64_t) L.size() / cols);
        const size_t s1 = std::max (s0 + 1, (size_t) ((int64_t) (x + 1) * (int64_t) L.size() / cols));
        float lo = 0, hi = 0;
        for (size_t i = s0; i < s1 && i < L.size(); ++i)
        {
            const float v = R.empty() ? L[i] : 0.5f * (L[i] + R[i]);
            lo = std::min (lo, v); hi = std::max (hi, v);
        }
        peaks[(size_t) x] = { lo, hi };
    }
    auditionLength = (int) L.size();
    auditionRate = rate;

    auto audio = std::make_unique<PaulaProcessor::PreviewAudio>();
    audio->left = std::move (L);
    audio->right = std::move (R);
    audio->rate = rate;
    auto old = proc.startPreview (std::move (audio), 0, -1, false, 1.0, playNow);
    old.reset();
    auditioning = playNow;
    auditionFile = f;
    repaint();
}

void SampleBrowser::stopAudition()
{
    proc.pausePreview();   // keep it loaded so clicks and keys still play it
    auditioning = false;
    repaint();
}

void SampleBrowser::playFrom (int sample)
{
    if (! proc.hasPreview()) return;
    proc.restartPreview (juce::jlimit (0, std::max (0, auditionLength - 1), sample), 1.0);
    auditioning = true;
    repaint();
}

void SampleBrowser::playNote (int note)
{
    if (! proc.hasPreview()) return;
    proc.restartPreview (0, std::pow (2.0, (note - 37) / 12.0));   // C-3 = as recorded
    auditioning = true;
    if (onStatus) onStatus ("PLAYING " + juce::String (noteName ((uint8_t) juce::jlimit (1, (int) kNoteMax, note))) + " (C-3 = ORIGINAL PITCH)");
    repaint();
}

int SampleBrowser::noteForKey (const juce::KeyPress& k) const
{
    static const char* lower = "zsxdcvgbhnjm,l.;/";
    static const char* upper = "q2w3er5t6y7ui9o0p";
    const auto ch = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    const int oct = proc.editorState.octave;
    for (int i = 0; lower[i]; ++i) if (ch == (juce::juce_wchar) lower[i]) return oct * 12 + i + 1;
    for (int i = 0; upper[i]; ++i) if (ch == (juce::juce_wchar) upper[i]) return (oct + 1) * 12 + i + 1;
    return -1;
}

bool SampleBrowser::loadSelected()
{
    if (selected >= (int) entries.size()) return false;
    const auto& e = entries[(size_t) selected];
    if (e.isDir) { setDirectory (e.file); return false; }
    Instrument in;
    juce::String err;
    if (! importSample (e.file, in, err)) { if (onStatus) onStatus ("ERROR: " + err); return false; }
    stopAudition();
    const int idx = proc.editorState.instrument;
    if (drumLane >= 0 && proc.song.instruments[(size_t) idx].isDrumLab() && onDrumLane)
    {
        const int l = std::exchange (drumLane, -1);
        const bool ok = onDrumLane (l, in, e.file);
        if (ok && onLoaded) onLoaded();
        return ok;
    }
    if (proc.song.instruments[(size_t) idx].pluginKey == kGrainKey)
    {
        // GRANULAR: the sample goes into it (it stays GRANULAR) and it takes its grains from it
        proc.history.instrument (idx, "LOAD SAMPLE INTO GRANULAR");
        proc.withLock ([&]
        {
            proc.player.jamAllOff();
            auto& g = proc.song.instruments[(size_t) idx];
            std::swap (g.data, in.data); std::swap (g.dataR, in.dataR);   // (PR-AUD-001: the old sample is freed with `in`, after the lock)
            g.rate = in.rate; g.natRate = in.natRate; g.playStart = 0; g.playEnd = 0;
            g.loopStart = 0; g.loopLength = 0; g.slices.clear(); g.name = in.name;
            auto v = readBuiltinState (g);
            v[grain::Source] = 1; v[grain::SampleSlot] = (float) (idx + 1);
            writeBuiltinState (g, v);
        });
        proc.noteSampleSource (idx, e.file);   // (item 30)
        if (onStatus) onStatus ("LOADED " + e.file.getFileName().toUpperCase() + " INTO GRANULAR "
                                + juce::String::toHexString (idx + 1).toUpperCase().paddedLeft ('0', 2) + " - ITS GRAINS COME FROM IT NOW");
        if (onLoaded) onLoaded();
        return true;
    }
    if (padLayer >= 0 && proc.song.instruments[(size_t) idx].pluginKey == kPadKey)
    {
        // PAD (v0.85): the layer plays the sample - its WAVE becomes SAMPLE. The sample goes into the PAD itself (it stays
        // PAD; SAMPLE: OWN) - unless another layer already plays the PAD's own: then into the next free instrument, so
        // that one keeps its sound (SAMPLE: that instrument's number)
        const int l = juce::jlimit (0, pad::kLayers - 1, padLayer);
        const auto layerName = juce::String::charToString ((juce::juce_wchar) ('A' + l));
        const auto hex = [] (int i) { return juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2); };
        const auto now = readBuiltinState (proc.song.instruments[(size_t) idx]);
        bool ownTaken = false;
        for (int o = 0; o < pad::kLayers; ++o)
            if (o != l && std::lround (now[(size_t) pad::p (o, pad::Wave)]) == pad::Sample && std::lround (now[(size_t) pad::s (o, pad::SmpSlot)]) == 0
                && ! proc.song.instruments[(size_t) idx].data.empty()) ownTaken = true;
        int target = idx;
        if (ownTaken)
        {
            target = -1;
            for (int i = 0; i < kMaxInstruments && target < 0; ++i)
            {
                const auto& f = proc.song.instruments[(size_t) i];
                if (i != idx && ! f.hasData() && ! f.isPlugin() && f.name.empty()) target = i;
            }
            if (target < 0) { if (onStatus) onStatus ("NO FREE INSTRUMENT SLOT FOR IT - ANOTHER LAYER PLAYS THE PAD'S OWN SAMPLE"); return false; }
            proc.history.instrument (target, "LOAD SAMPLE FOR PAD LAYER " + layerName);
            proc.withLock ([&] { proc.player.jamAllOff(); std::swap (proc.song.instruments[(size_t) target], in); });
        }
        proc.history.instrument (idx, "LOAD SAMPLE INTO PAD LAYER " + layerName);
        proc.withLock ([&]
        {
            proc.player.jamAllOff();
            auto& g = proc.song.instruments[(size_t) idx];
            if (target == idx)
            {
                std::swap (g.data, in.data); std::swap (g.dataR, in.dataR);   // (PR-AUD-001: the old sample is freed with `in`, after the lock)
                g.rate = in.rate; g.natRate = in.natRate; g.playStart = 0; g.playEnd = 0;
                g.loopStart = in.loopStart; g.loopLength = in.loopLength; g.slices.clear(); g.name = in.name;
            }
            auto v = readBuiltinState (g);
            v[(size_t) pad::p (l, pad::On)] = 1; v[(size_t) pad::p (l, pad::Wave)] = (float) pad::Sample;
            v[(size_t) pad::s (l, pad::SmpSlot)] = target == idx ? 0.0f : (float) (target + 1);
            writeBuiltinState (g, v);
        });
        padLayer = -1;
        proc.noteSampleSource (target, e.file);   // (item 30)
        if (onStatus) onStatus ("LOADED " + e.file.getFileName().toUpperCase() + (target == idx ? " INTO PAD " + hex (idx) : " INTO " + hex (target) + " FOR PAD " + hex (idx))
                                + " - LAYER " + layerName + " PLAYS IT");
        if (onLoaded) onLoaded();
        return true;
    }
    // (PW.4 C06) into an instrument that has a sound: KEEP SETTINGS & LOAD / CLEAR SETTINGS & LOAD / CANCEL; an empty one as always
    auto made = std::make_shared<Instrument> (std::move (in));
    const auto file = e.file;
    const auto hex = juce::String::toHexString (idx + 1).toUpperCase().paddedLeft ('0', 2);
    juce::Component::SafePointer<SampleBrowser> safe (this);
    askLoadInto (proc.song.instruments[(size_t) idx], idx, "THE SAMPLE " + file.getFileName(),
        [safe, made, idx, file]
        {
            if (safe == nullptr) return;
            juce::String said; safe->proc.replaceKeepingSettings (idx, *made, said); safe->proc.noteSampleSource (idx, file);
            if (safe->onStatus) safe->onStatus (said);
            if (safe->onLoaded) safe->onLoaded();
        },
        [safe, made, idx, file, hex]
        {
            if (safe == nullptr) return;
            safe->proc.loadClearingSettings (idx, *made, "LOAD SAMPLE (SETTINGS CLEARED)"); safe->proc.noteSampleSource (idx, file);
            if (safe->onStatus) safe->onStatus ("LOADED " + file.getFileName().toUpperCase() + " INTO " + hex + " - A NEW INSTRUMENT, ITS SETTINGS AND EFFECTS CLEARED (UNDO BRINGS THEM BACK)");
            if (safe->onLoaded) safe->onLoaded();
        },
        [safe, hex] { if (safe != nullptr && safe->onStatus) safe->onStatus ("NOTHING LOADED - INSTRUMENT " + hex + " AS IT WAS"); },
        [safe, made, idx, file, hex]
        {
            if (safe == nullptr) return;
            auto& p = safe->proc;
            p.history.instrument (idx, "LOAD SAMPLE");
            // (Production Workflow item 17, PB-011: a sample replaced keeps the instrument's settings; what it clears is worked out first,
            // outside the lock - only moves and swaps happen under it)
            const std::string gone = prv::sampleLoadClears (p.song.instruments[(size_t) idx]);
            p.withLock ([&] { p.player.jamAllOff(); prv::loadSampleInto (p.song.instruments[(size_t) idx], *made); });
            p.noteSampleSource (idx, file);   // (item 30)
            if (safe->onStatus) safe->onStatus ("LOADED " + file.getFileName().toUpperCase() + " INTO " + hex + (p.song.instruments[(size_t) idx].isStereo() ? " (STEREO)" : "")
                                                + (gone.empty() ? juce::String() : " - SETTINGS KEPT; THE OLD SAMPLE'S " + juce::String (gone) + " CLEARED (UNDO BRINGS THEM BACK)"));
            if (safe->onLoaded) safe->onLoaded();
        });
    return true;
}

void SampleBrowser::tick()
{
    if (auditioning)
    {
        if (proc.previewPos.load() < 0) auditioning = false;
        repaint (waveArea.toNearestInt().expanded (2));
    }
    updateLoadLabel();
}

// ------------------------------------------------------------------ layout & paint
// ---------------------------------------------------------------- favourites
std::vector<SampleBrowser::Favourite> SampleBrowser::favourites()
{
    auto& p = prv::prefs(); std::vector<Favourite> v;
    if (! p.containsKey ("sampleFavourites"))
    {
        // (the four keys of PW.11 and earlier: their folders, once; their own settings stay for an earlier build)
        for (int i = 1; i <= 4; ++i) if (const auto path = p.getValue ("favouriteFolder" + juce::String (i)); path.isNotEmpty() && juce::File::isAbsolutePath (path)) { const juce::File f (path); if (std::none_of (v.begin(), v.end(), [&] (const Favourite& x) { return x.folder == f; })) v.push_back ({ f.getFileName().isEmpty() ? f.getFullPathName() : f.getFileName(), f }); }
        setFavourites (v); return v;
    }
    for (const auto& l : juce::StringArray::fromLines (p.getValue ("sampleFavourites")))
        if (const auto path = l.fromFirstOccurrenceOf ("\t", false, false); juce::File::isAbsolutePath (path)) v.push_back ({ l.upToFirstOccurrenceOf ("\t", false, false), juce::File (path) });
    return v;
}
void SampleBrowser::setFavourites (const std::vector<Favourite>& v)
{
    juce::StringArray l; for (const auto& f : v) l.add (f.name.removeCharacters ("\t\r\n") + "\t" + f.folder.getFullPathName());
    prv::prefs().setValue ("sampleFavourites", l.joinIntoString ("\n")); prv::prefs().saveIfNeeded();
}
void SampleBrowser::updateFavourites()
{
    favs = favourites(); favsBtn.setButtonText (favs.empty() ? juce::String ("FAVOURITES") : "FAVOURITES (" + juce::String ((int) favs.size()) + ")"); favsBtn.setToggleState (favsOpen, juce::dontSendNotification);
    favList.selected = juce::jlimit (0, std::max (0, (int) favs.size() - 1), favList.selected); for (int i = 0; i < (int) favs.size(); ++i) if (favs[(size_t) i].folder == dir) favList.selected = i;
    if (getWidth() > 0) resized(); repaint();
}
void SampleBrowser::showFavourites (bool on) { favsOpen = on; favName.reset(); prv::prefs().setValue ("sampleFavouritesOpen", on); updateFavourites(); }
bool SampleBrowser::addFavourite (const juce::File& f)
{
    if (! f.isDirectory()) return false; auto v = favourites();
    for (const auto& x : v) if (x.folder == f) { if (onStatus) onStatus (f.getFileName().toUpperCase() + " IS IN YOUR FAVOURITES ALREADY"); return false; }
    v.push_back ({ f.getFileName().isEmpty() ? f.getFullPathName() : f.getFileName(), f }); setFavourites (v); favsOpen = true; prv::prefs().setValue ("sampleFavouritesOpen", true); updateFavourites(); favList.selected = (int) v.size() - 1; favList.ensureVisible (favList.selected);
    if (onStatus) onStatus (v.back().name.toUpperCase() + " IS A FAVOURITE NOW - RIGHT-CLICK IT TO RENAME OR REMOVE IT"); return true;
}
void SampleBrowser::renameFavourite (int i, const juce::String& n) { auto v = favourites(); if (i < 0 || i >= (int) v.size() || n.trim().isEmpty()) return; v[(size_t) i].name = n.trim(); setFavourites (v); updateFavourites(); }
void SampleBrowser::moveFavourite (int from, int to)
{
    auto v = favourites(); if (from < 0 || from >= (int) v.size() || to < 0 || to >= (int) v.size() || from == to) return;
    const auto x = v[(size_t) from]; v.erase (v.begin() + from); v.insert (v.begin() + to, x); setFavourites (v); updateFavourites(); favList.selected = to; favList.repaint();
}
void SampleBrowser::removeFavourite (int i)
{
    auto v = favourites(); if (i < 0 || i >= (int) v.size()) return; const auto x = v[(size_t) i]; v.erase (v.begin() + i); setFavourites (v); updateFavourites();
    if (onStatus) onStatus (x.name.toUpperCase() + " ISN'T A FAVOURITE ANY MORE - THE FOLDER ITSELF IS UNTOUCHED");
}
void SampleBrowser::goToFavourite (int i)
{
    if (i < 0 || i >= (int) favs.size()) return; const auto f = favs[(size_t) i];
    if (! f.folder.isDirectory()) { if (onStatus) onStatus (f.name.toUpperCase() + ": " + f.folder.getFullPathName().toUpperCase() + " ISN'T THERE NOW (A DRIVE NOT CONNECTED?) - THE FAVOURITE IS KEPT"); return; }
    if (f.folder != dir) setDirectory (f.folder); favList.selected = i; favList.repaint();
}
void SampleBrowser::startRename (int i)
{
    if (i < 0 || i >= (int) favs.size()) return; favList.ensureVisible (i); juce::Component::SafePointer<SampleBrowser> s (this);
    openInlineEdit (favName, *this, juce::Rectangle<int> (favList.getX(), favList.getY() + (int) favList.rowY (i), favList.getWidth(), (int) favList.rowHeight()), favs[(size_t) i].name, 40, [s, i] (const juce::String& n) { if (s != nullptr) s->renameFavourite (i, n); });
}
void SampleBrowser::favouriteMenu (int i)
{
    if (i < 0 || i >= (int) favs.size()) return; juce::Component::SafePointer<SampleBrowser> s (this); std::vector<MenuItem> m;
    m.push_back ({ "OPEN IT", [s, i] { if (s) s->goToFavourite (i); } }); m.push_back ({ "RENAME...", [s, i] { if (s) s->startRename (i); } });
    if (i > 0) m.push_back ({ "MOVE UP", [s, i] { if (s) s->moveFavourite (i, i - 1); } }); if (i + 1 < (int) favs.size()) m.push_back ({ "MOVE DOWN", [s, i] { if (s) s->moveFavourite (i, i + 1); } });
    m.push_back ({ "REMOVE IT FROM THE FAVOURITES (THE FOLDER STAYS)", [s, i] { if (s) s->removeFavourite (i); } });
    showMenu (favs[(size_t) i].name.toUpperCase(), std::move (m));
}

void SampleBrowser::resized()
{
    if (pol()) { layoutPolar(); return; }
    search.setVisible (false);
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px);
    auto r = getLocalBounds().reduced (gap);

    auto layoutRow = [&] (juce::Rectangle<int> row, std::initializer_list<juce::Component*> comps)
    {
        const int n = (int) comps.size();
        const int w = (row.getWidth() - gap * (n - 1)) / n;
        for (auto* c : comps) { c->setBounds (row.removeFromLeft (w)); row.removeFromLeft (gap); }
    };
    layoutRow (r.removeFromTop (rowH), { &upBtn, &homeBtn, &musicBtn, &desktopBtn });
    r.removeFromTop (gap);
    layoutRow (r.removeFromTop (rowH), { &downloadsBtn, &docsBtn, &volumesBtn, &finderBtn });
    r.removeFromTop (gap);
    layoutRow (r.removeFromTop (rowH), { &favsBtn, &favAdd }); favList.setBounds ({});
    r.removeFromTop (gap);
    pathArea = r.removeFromTop (rowH).toFloat();
    r.removeFromTop (gap);

    auto bottom2 = r.removeFromBottom (rowH);
    r.removeFromBottom (gap);
    auto bottom1 = r.removeFromBottom (rowH);
    {
        const int w = (bottom1.getWidth() - gap * 3) / 5;
        playBtn.setBounds (bottom1.removeFromLeft (w)); bottom1.removeFromLeft (gap);
        stopBtn.setBounds (bottom1.removeFromLeft (w)); bottom1.removeFromLeft (gap);
        autoBtn.setBounds (bottom1.removeFromLeft (w)); bottom1.removeFromLeft (gap);
        volSlider.setBounds (bottom1);
    }
    cancelBtn.setBounds (bottom2.removeFromRight (bottom2.getWidth() / 4));
    bottom2.removeFromRight (gap);
    loadBtn.setBounds (bottom2);
    r.removeFromBottom (gap * 2);
    waveArea = r.removeFromBottom ((int) (px * 22)).toFloat();
    r.removeFromBottom (gap);
    infoArea = r.removeFromBottom (rowH).toFloat();
    r.removeFromBottom (gap);
    list.setBounds (r);
}

bool SampleBrowser::pol() const { return PixelFont::polar && modern::live().polar(); }
juce::String SampleBrowser::sizeText (const juce::File& f)
{ const auto kb = f.getSize() / 1024; return kb >= 1024 ? juce::String (kb / 1024.0, 1) + " MB" : juce::String (kb) + " KB"; }
void SampleBrowser::setFilter (const juce::String& t)
{
    if (t.trim() == filter) return;
    filter = t.trim();
    const auto was = selected < (int) entries.size() ? entries[(size_t) selected].file : juce::File();
    setDirectory (dir);
    for (int i = 0; i < (int) entries.size(); ++i) if (entries[(size_t) i].file == was) { selected = list.selected = i; list.ensureVisible (i); }
    list.repaint();
}
void SampleBrowser::layoutPolar()
{
    namespace P = modern::polar; const auto& T = modern::live(); const int kh = T.si (30), gap = T.si (7), pad = T.si (9);
    P::Page page (T, getLocalBounds(), false); auto r = page.r;
    cancelBtn.setBounds ({});   // (CLOSE is on LOAD INTO INSTRUMENT's line)
    search.setVisible (true); P::searchBox (search, T, "SEARCH SAMPLES"); search.setBounds (r.removeFromTop (T.si (35))); r.removeFromTop (gap);
    P::flowKeys (r, T, { &upBtn, &homeBtn, &musicBtn, &desktopBtn, &downloadsBtn, &docsBtn, &volumesBtn, &finderBtn }, kh); r.removeFromTop (gap);
    auto fav = r.removeFromTop (T.si (32)); r.removeFromTop (gap);
    for (auto* b : { &favsBtn, &favAdd }) { const int w = std::min (fav.getWidth() / 3, P::keyW (T, b->getButtonText())); b->setBounds (fav.removeFromLeft (w).withSizeKeepingCentre (w, kh)); fav.removeFromLeft (T.si (4)); }
    pathArea = fav.toFloat();
    auto load = r.removeFromBottom (kh); r.removeFromBottom (gap); loadBtn.setBounds (load.removeFromLeft (P::keyW (T, loadBtn.getButtonText())));
    auto play = r.removeFromBottom (kh); r.removeFromBottom (gap);
    for (auto* b : { &playBtn, &stopBtn, &autoBtn }) { b->setBounds (play.removeFromLeft (P::keyW (T, b->getButtonText()))); play.removeFromLeft (T.si (4)); }
    volSlider.setBounds (play.removeFromLeft (std::min (play.getWidth(), T.si (450))));
    waveArea = r.removeFromBottom (juce::jlimit (T.si (90), T.si (190), r.getHeight() * 30 / 100)).toFloat(); r.removeFromBottom (gap);
    infoArea = r.removeFromBottom (T.si (28)).toFloat(); r.removeFromBottom (gap);
    // (the favourites beside the files, as long as they are shown: their own list, scrolled when it is longer than its room)
    favsBox = {}; favList.setVisible (favsOpen); if (favsOpen) { auto l = r.removeFromLeft (std::min (T.si (270), r.getWidth() * 30 / 100)); r.removeFromLeft (gap); favsBox = l.toFloat(); auto in = l.reduced (pad, 0).withTrimmedBottom (pad); in.removeFromTop (T.si (34)); favList.setBounds (in); }
    filesBox = r.toFloat();
    auto in = r.reduced (pad, 0).withTrimmedBottom (pad); in.removeFromTop (T.si (34 + 31)); list.setBounds (in);
}
void SampleBrowser::paintPolar (juce::Graphics& g)
{
    namespace P = modern::polar; const auto& T = modern::live(); const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
    g.fillAll (T.window);
    auto path = dir.getFullPathName(); const auto f = T.label (P::css (13));
    while (path.length() > 8 && juce::GlyphArrangement::getStringWidth (f, path) > pathArea.getWidth() - T.s (16)) path = "..." + path.substring (path.startsWith ("...") ? 4 : 1);
    P::field (g, pathArea, T); modern::paint::text (g, path, pathArea.reduced (T.s (8), 0), f, P::col::of (0xb4dbe9), juce::Justification::centredLeft);
    P::module (g, filesBox, T); P::moduleHeading (g, filesBox.withHeight (T.s (34)).reduced (T.s (9), 0).translated (0, T.s (2)), T, "FILES");
    if (favsOpen) { P::module (g, favsBox, T); P::moduleHeading (g, favsBox.withHeight (T.s (34)).reduced (T.s (9), 0).translated (0, T.s (2)), T, "FAVOURITES"); if (favs.empty()) { g.setFont (T.label (P::css (14))); g.setColour (P::col::soft); g.drawFittedText ("None yet. Open a folder and press + THIS FOLDER.", favsBox.reduced (T.s (10)).withTrimmedTop (T.s (30)).toNearestInt(), juce::Justification::topLeft, 4, 0.9f); } }
    const auto lb = list.getBounds().toFloat();
    P::tableHead (g, { lb.getX(), lb.getY() - T.s (31), lb.getWidth(), T.s (31) }, T, { { "NAME", 0.0f }, { "TYPE", 0.40f }, { "DETAILS", 0.60f } });
    P::infoLine (g, infoArea, T, auditionFile.exists() && info.isNotEmpty() ? auditionFile.getFileName() + dot + info : info.isNotEmpty() ? info : "UP / DOWN BROWSE" + dot + "ENTER LOADS" + dot + "SPACE PLAYS" + dot + "THE NOTE KEYS PLAY IT AT THEIR PITCHES");
    P::graph (g, waveArea, T, 8, 1);
    if (! peaks.empty())
    {
        const auto a = waveArea.reduced (T.s (6), T.s (4)); const float mid = a.getCentreY(), half = a.getHeight() * 0.46f, w = a.getWidth() / (float) peaks.size();
        g.setColour (P::col::of (0x3dc6f2));
        for (size_t x = 0; x < peaks.size(); ++x) { const float y1 = mid - peaks[x].second * half, y2 = mid - peaks[x].first * half; g.fillRect (a.getX() + (float) x * w, y1, std::max (1.0f, w), std::max (1.0f, y2 - y1)); }
        const int pos = proc.previewPos.load();
        if (auditioning && pos >= 0 && auditionLength > 0) { g.setColour (juce::Colours::white); g.fillRect (waveArea.getX() + waveArea.getWidth() * (float) pos / (float) auditionLength - 1.0f, waveArea.getY(), 2.0f, waveArea.getHeight()); }
    }
    P::graphName (g, waveArea, T, peaks.empty() ? juce::String ("WAVEFORM") : "WAVEFORM" + dot + "CLICK TO PLAY FROM THERE");
    if (peaks.empty()) modern::paint::text (g, "SELECT A SAMPLE TO HEAR IT", waveArea, T.label (P::css (13)), P::col::soft, juce::Justification::centred);
}

void SampleBrowser::paint (juce::Graphics& g)
{
    if (pol()) { paintPolar (g); return; }
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    g.fillAll (Theme::panel);

    // current folder (cut from the left if it's long)
    juce::String path = dir.getFullPathName();
    const int maxChars = std::max (8, (int) (pathArea.getWidth() / (px * PixelFont::kCellW)));
    if (path.length() > maxChars) path = "..." + path.getLastCharacters (maxChars - 3);
    PixelFont::drawLeft (g, path, pathArea.withTrimmedLeft (px), px, Theme::ink);

    juce::String line = info.isEmpty() ? juce::String ("UP/DOWN BROWSE - ENTER LOADS - SPACE PLAYS - KEYS PLAY PITCHES") : info;
    if (auditioning && auditionFile.exists()) line = auditionFile.getFileName() + "   " + info;
    float ip = px;
    while (ip > 1.5f && PixelFont::textWidth (line, ip) > infoArea.getWidth()) ip -= 0.5f;
    PixelFont::drawLeft (g, line, infoArea.withTrimmedLeft (px), ip, Theme::ink);

    // waveform of the auditioned file with a playhead
    g.setColour (sk.bg);
    g.fillRect (waveArea);
    if (! peaks.empty())
    {
        const float mid = waveArea.getCentreY(), half = waveArea.getHeight() * 0.45f;
        const float colW = waveArea.getWidth() / (float) peaks.size();
        g.setColour (sk.track[0]);
        for (size_t x = 0; x < peaks.size(); ++x)
        {
            const float y1 = mid - peaks[x].second * half, y2 = mid - peaks[x].first * half;
            g.fillRect (waveArea.getX() + x * colW, y1, std::max (1.0f, colW), std::max (1.0f, y2 - y1));
        }
        const int pos = proc.previewPos.load();
        {
            // hint in a solid box at the bottom right so it doesn't sit on the waveform
            const juce::String hint = "CLICK TO PLAY FROM THERE";
            const float hw = PixelFont::textWidth (hint, px) + px * 4;
            auto box = juce::Rectangle<float> (waveArea.getRight() - hw - px, waveArea.getBottom() - px * 10, hw, px * 9);
            g.setColour (sk.bg);
            g.fillRect (box);
            PixelFont::drawCentred (g, hint, box, px, sk.dim);
        }
        if (auditioning && pos >= 0 && auditionLength > 0)
        {
            g.setColour (sk.hot);
            g.fillRect (waveArea.getX() + waveArea.getWidth() * pos / (float) auditionLength - 1.0f, waveArea.getY(), 2.0f, waveArea.getHeight());
        }
    }
    else PixelFont::drawCentred (g, "SELECT A SAMPLE TO HEAR IT", waveArea, px, sk.dim);
    Theme::bevel (g, waveArea, false, std::max (1.0f, px * 0.5f));

    if (hasKeyboardFocus (true))
    {
        g.setColour (Theme::ink);
        g.drawRect (getLocalBounds().toFloat(), std::max (2.0f, px * 0.5f));
    }
}

void SampleBrowser::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    if (waveArea.contains (e.position) && auditionLength > 0)
        playFrom ((int) ((e.position.x - waveArea.getX()) / std::max (1.0f, waveArea.getWidth()) * auditionLength));
}

void SampleBrowser::mouseDrag (const juce::MouseEvent& e)
{
    // scrub: keep restarting from the mouse position
    if (waveArea.contains (e.mouseDownPosition) && auditionLength > 0 && e.getDistanceFromDragStart() > 2)
        playFrom ((int) (juce::jlimit (0.0f, 1.0f, (e.position.x - waveArea.getX()) / std::max (1.0f, waveArea.getWidth())) * auditionLength));
}

bool SampleBrowser::keyStateChanged (bool)
{
    for (auto it = heldKeys.begin(); it != heldKeys.end();)
        it = juce::KeyPress::isKeyCurrentlyDown (it->first) ? std::next (it) : heldKeys.erase (it);
    return false;
}

bool SampleBrowser::keyPressed (const juce::KeyPress& k)
{
    const int code = k.getKeyCode();
    if (code == juce::KeyPress::upKey)       { selectRow (selected - 1, true); return true; }
    if (code == juce::KeyPress::downKey)     { selectRow (selected + 1, true); return true; }
    if (code == juce::KeyPress::pageUpKey)   { selectRow (selected - 16, true); return true; }
    if (code == juce::KeyPress::pageDownKey) { selectRow (selected + 16, true); return true; }
    if (code == juce::KeyPress::homeKey)     { selectRow (0, true); return true; }
    if (code == juce::KeyPress::endKey)      { selectRow ((int) entries.size() - 1, true); return true; }
    if (code == juce::KeyPress::rightKey)
    {
        if (selected < (int) entries.size() && entries[(size_t) selected].isDir) setDirectory (entries[(size_t) selected].file);
        return true;
    }
    if (code == juce::KeyPress::leftKey || code == juce::KeyPress::backspaceKey) { upBtn.triggerClick(); return true; }
    if (code == juce::KeyPress::returnKey)
    {
        if (selected < (int) entries.size())
        {
            if (entries[(size_t) selected].isDir) setDirectory (entries[(size_t) selected].file);
            else loadSelected();
        }
        return true;
    }
    if (code == juce::KeyPress::spaceKey)
    {
        if (auditioning) stopAudition();
        else playBtn.triggerClick();
        return true;
    }
    if (code == juce::KeyPress::escapeKey) { cancelBtn.triggerClick(); return true; }
    if (k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown()) return false;
    // octave keys as in the pattern
    const auto tc = k.getTextCharacter();
    if (tc == '[') { proc.editorState.octave = std::max (0, proc.editorState.octave - 1); if (onStatus) onStatus ("OCTAVE " + juce::String (proc.editorState.octave)); return true; }
    if (tc == ']') { proc.editorState.octave = std::min (6, proc.editorState.octave + 1); if (onStatus) onStatus ("OCTAVE " + juce::String (proc.editorState.octave)); return true; }
    // note keys play the highlighted sample at that pitch
    if (! k.getModifiers().isAltDown())
    {
        const int note = noteForKey (k);
        if (note > 0)
        {
            if (heldKeys.count (code) == 0) { heldKeys[code] = note; playNote (note); }
            return true;
        }
    }
    // option + a letter jumps to the next entry starting with it
    const auto ch = juce::CharacterFunctions::toUpperCase ((juce::juce_wchar) (code < 128 ? code : 0));
    if (k.getModifiers().isAltDown() && ch > ' ')
    {
        for (int n = 1; n <= (int) entries.size(); ++n)
        {
            const int i = (selected + n) % (int) entries.size();
            const auto name = entries[(size_t) i].file.getFileName().toUpperCase();
            if (name.isNotEmpty() && name[0] == ch) { selectRow (i, true); return true; }
        }
        return true;
    }
    return false;
}
} // namespace prv::ui
