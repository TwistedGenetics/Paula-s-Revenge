// Paula's Revenge - hosting VST3 / AU effects in the mixer's insert slots
#include "PluginHost.h"
#include "project/ProjectAssets.h"
#include "Diagnostics.h"
#include "Prefs.h"
#include "engine/Numeric.h"
#include "engine/EventQueue.h"
#include "ChoppageProcessor.h"
#include "PluginWindowFront.h"

namespace prv
{
namespace
{
// (PR-AUD-020) only the main buses: stereo where the plug-in takes it, else mono. enableAllBuses() used to switch on
// every sidechain and extra output too - a compressor then keyed off a sidechain we only ever fed silence, and a
// multi-output instrument rendered outputs nobody reads. Asks for each layout in turn and keeps the first it accepts
void mainBusesOnly (juce::AudioProcessor& p, bool effect)
{
    p.disableNonMainBuses();
    const auto st = juce::AudioChannelSet::stereo(), mo = juce::AudioChannelSet::mono();
    const bool hasIn = p.getBusCount (true) > 0, hasOut = p.getBusCount (false) > 0;
    auto tryLayout = [&] (juce::AudioChannelSet in, juce::AudioChannelSet out)
    {
        auto l = p.getBusesLayout();
        // (an instrument's input, if it has one, is left off: we have nothing to feed it)
        if (hasIn) l.inputBuses.getReference (0) = effect ? in : juce::AudioChannelSet::disabled();
        if (hasOut) l.outputBuses.getReference (0) = out;
        return p.checkBusesLayoutSupported (l) && p.setBusesLayout (l);
    };
    if (tryLayout (st, st) || tryLayout (mo, st) || tryLayout (mo, mo)) return;
    if (! effect && hasIn && (tryLayout (st, st) || tryLayout (st, mo))) return;
    // (none of those: an instrument that insists on its input, or an odd layout - keep what it chose, main buses on)
    for (bool input : { true, false })
        if (auto* bus = p.getBus (input, 0)) if (! bus->isEnabled() && (effect || ! input)) bus->enable();
}
}

// =========================================================================== PluginEffect
PluginEffect::PluginEffect (PluginHost& h, std::unique_ptr<juce::AudioPluginInstance> p, HostPlayHead* ph)
    : host (h), plugin (std::move (p)), playHead (ph)
{
    // stereo in and out where the plug-in allows it, main buses only (PR-AUD-020)
    mainBusesOnly (*plugin, true);
    plugin->setPlayHead (playHead);
    plugin->addListener (&host.paramWatch);   // (Test Build 4, issue #4: its controls moved in its window)
}

PluginEffect::~PluginEffect()
{
    plugin->removeListener (&host.paramWatch);
    host.closeEditor (*plugin);   // the window goes before the plug-in
    plugin->releaseResources();
}

void PluginEffect::prepare (double sampleRate)
{
    rate = sampleRate;
    blockSize = host.maxBlock;
    plugin->setRateAndBufferSizeDetails (sampleRate, blockSize);
    plugin->prepareToPlay (sampleRate, blockSize);
    const int ch = std::max ({ 2, plugin->getTotalNumInputChannels(), plugin->getTotalNumOutputChannels() });
    buffer.setSize (ch, blockSize, false, true, false);
    midi.ensureSize (256);
}

void PluginEffect::reset() { plugin->reset(); }

void PluginEffect::process (float* left, float* right, int numSamples, const float*, double bpm)
{
    if (playHead != nullptr) playHead->bpm = bpm;
    const int ins = plugin->getTotalNumInputChannels(), outs = plugin->getTotalNumOutputChannels();
    for (int done = 0; done < numSamples;)
    {
        const int n = std::min (numSamples - done, buffer.getNumSamples());
        buffer.clear();
        if (ins >= 2) { buffer.copyFrom (0, 0, left + done, n); buffer.copyFrom (1, 0, right + done, n); }
        else if (ins == 1)
        {
            auto* d = buffer.getWritePointer (0);
            for (int i = 0; i < n; ++i) d[i] = 0.5f * (left[done + i] + right[done + i]);
        }
        juce::AudioBuffer<float> view (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), n);
        midi.clear();
        plugin->processBlock (view, midi);
        if (outs >= 2) { std::copy_n (view.getReadPointer (0), n, left + done); std::copy_n (view.getReadPointer (1), n, right + done); }
        else if (outs == 1) { std::copy_n (view.getReadPointer (0), n, left + done); std::copy_n (view.getReadPointer (0), n, right + done); }
        done += n;
    }
}

void PluginEffect::setParameter (int index, float v)
{
    const auto& ps = plugin->getParameters();
    if (index >= 0 && index < ps.size()) ps[index]->setValue (v);
}

// =========================================================================== PluginSynthImpl
PluginSynthImpl::PluginSynthImpl (PluginHost& h, std::unique_ptr<juce::AudioPluginInstance> p, HostPlayHead* ph)
    : host (h), plugin (std::move (p)), playHead (ph)
{
    mainBusesOnly (*plugin, false);   // (PR-AUD-020) its main output, stereo where it allows; no extra outputs
    plugin->setPlayHead (playHead);
    midi.ensureSize ((size_t) RawQueue::kCapacity * 16);   // (a full queue fits: 4 + 2 + 3 bytes an event)
    plugin->addListener (&host.paramWatch);   // (Test Build 4, issue #4)
}

PluginSynthImpl::~PluginSynthImpl()
{
    plugin->removeListener (&host.paramWatch);
    host.closeEditor (*plugin);
    plugin->releaseResources();
}

void PluginSynthImpl::prepare (double sampleRate, int maxBlock)
{
    blockSize = maxBlock;
    plugin->setRateAndBufferSizeDetails (sampleRate, blockSize);
    plugin->prepareToPlay (sampleRate, blockSize);
    const int ch = std::max ({ 2, plugin->getTotalNumInputChannels(), plugin->getTotalNumOutputChannels() });
    buffer.setSize (ch, blockSize, false, true, false);
}

// (PR-AUD-009) events go into a fixed queue (EventQueue.h: no allocation, releases kept when full - an older note-on
// gives way) and are copied into the MidiBuffer, made big enough for a full queue in the constructor, at render
void PluginSynthImpl::add (int offset, uint8_t a, uint8_t b, uint8_t c, int len)
{
    RawMidi m; m.offset = std::max (0, offset); m.data[0] = a; m.data[1] = b; m.data[2] = c; m.len = (uint8_t) len;
    queue.push_back (m);
}
void PluginSynthImpl::noteOn (int note, int vel, int o)    { add (o, 0x90, (uint8_t) (note & 0x7F), (uint8_t) (vel & 0x7F), 3); }
void PluginSynthImpl::noteOff (int note, int o)            { add (o, 0x80, (uint8_t) (note & 0x7F), 0, 3); }
void PluginSynthImpl::allNotesOff (int o)                  { add (o, 0xB0, 123, 0, 3); add (o, 0xE0, 0, 64, 3); }   // (+ the bend back to centre)
void PluginSynthImpl::pitchBend (int v, int o)             { add (o, 0xE0, (uint8_t) (v & 0x7F), (uint8_t) ((v >> 7) & 0x7F), 3); }
void PluginSynthImpl::controller (int cc, int v, int o)    { add (o, 0xB0, (uint8_t) (cc & 0x7F), (uint8_t) (v & 0x7F), 3); }

void PluginSynthImpl::setParameter (int index, float v)
{
    const auto& ps = plugin->getParameters();
    if (index >= 0 && index < ps.size()) ps[index]->setValue (v);
}

// (PR-AUD-021) a call longer than prepared is rendered in prepared-size pieces, each with its MIDI (later events move
// on to the next piece), instead of only its first piece (the rest of the output was left as it was). No caller does
// this today (the player renders in 512s); it keeps the contract if one does
void PluginSynthImpl::render (float* left, float* right, int n)
{
    const int cap = buffer.getNumSamples();
    if (cap <= 0) return;
    for (int at = 0; at < n; at += cap) renderPiece (left + at, right + at, std::min (cap, n - at));
}

void PluginSynthImpl::renderPiece (float* left, float* right, int n)
{
    buffer.clear();
    juce::AudioBuffer<float> view (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), n);
    midi.clear();
    queue.sortByOffset();
    size_t used = 0;
    while (used < queue.size() && queue[used].offset < n) { const auto& e = queue[used++]; midi.addEvent (e.data, e.len, e.offset); }
    queue.erase (queue.begin(), queue.begin() + used);
    for (auto& e : queue) e.offset -= n;   // (later ones: the next block's)
    plugin->processBlock (view, midi);
    const int outs = plugin->getTotalNumOutputChannels();
    std::copy_n (view.getReadPointer (0), n, left);
    std::copy_n (view.getReadPointer (outs >= 2 ? 1 : 0), n, right);
    containNonFinite (left, right, n);   // (PR-AUD-015: a plug-in's NaN stops here)
}

int PluginSynthImpl::breakWaitMs = 30000;
void PluginSynthImpl::waitLoaded (int ms)
{
    auto* c = dynamic_cast<ChoppageProcessor*> (plugin.get()); if (c == nullptr || ms <= 0) return;   // (0, the tests: not waited for at all, however quick the disk)
    auto loading = [&] { for (int i = 0; i < bc::kSlots; ++i) if (c->session().slot (i).status == bc::Session::Status::loading) return true; return false; };
    for (const auto end = juce::Time::getMillisecondCounterHiRes() + ms;;) { c->session().poll(); if (! loading() || juce::Time::getMillisecondCounterHiRes() >= end) return; juce::Thread::sleep (3); }
}
std::string PluginSynthImpl::incomplete()
{
    auto* c = dynamic_cast<ChoppageProcessor*> (plugin.get()); if (c == nullptr) return {};
    using St = bc::Session::Status; juce::StringArray out;
    for (int i = 0; i < bc::kSlots; ++i)
    {
        const auto& s = c->session().slot (i); const bool other = s.status == St::ready && ! s.standsFor.empty();
        const char* why = s.status == St::missing ? "NOT FOUND" : s.status == St::unreadable ? "CAN'T BE READ" : s.status == St::loading ? "STILL LOADING" : other ? "ANOTHER FILE PLAYS IN ITS PLACE" : nullptr;
        if (why != nullptr) out.add ("BREAK " + juce::String (i + 1) + " " + juce::File::createFileWithoutCheckingPath (assetPathInSong ("break:", juce::String::fromUTF8 ((other ? s.standsFor : s.file).c_str()))).getFileName() + " (" + why + ")");
    }
    return out.isEmpty() ? std::string() : ("CHOPPAGE'S " + out.joinIntoString (", ")).toStdString();
}

std::vector<uint8_t> PluginSynthImpl::state()
{
    juce::MemoryBlock mb;
    plugin->getStateInformation (mb);
    const auto* p = static_cast<const uint8_t*> (mb.getData());
    std::vector<uint8_t> st (p, p + mb.getSize());
    return dynamic_cast<ChoppageProcessor*> (plugin.get()) != nullptr ? choppagePaths (st, false) : st;
}

std::vector<uint8_t> PluginEffect::state()
{
    juce::MemoryBlock mb;
    plugin->getStateInformation (mb);
    const auto* p = static_cast<const uint8_t*> (mb.getData());
    return std::vector<uint8_t> (p, p + mb.getSize());
}

// =========================================================================== scanning
// Plug-ins are looked at in a separate copy of the app ("--prv-scan"), one file at a
// time, so a plug-in that crashes or hangs while being looked at can't take the app
// down; it's just listed as failed. (Some plug-ins also aren't safe to load and
// unload on a background thread, which is what an in-app scan would do.)
namespace
{
    void addFormats (juce::AudioPluginFormatManager& fm)
    {
       #if JUCE_PLUGINHOST_VST3
        fm.addFormat (new juce::VST3PluginFormat());
       #endif
       #if JUCE_PLUGINHOST_AU && JUCE_MAC
        fm.addFormat (new juce::AudioUnitPluginFormat());
       #endif
    }
}

bool PluginHost::isScanChild (const juce::StringArray& args) { return args.contains ("--prv-scan"); }

void PluginHost::runScanChild (const juce::StringArray& args)
{
    const int i = args.indexOf ("--prv-scan");
    if (i < 0 || args.size() < i + 4) return;
   #if JUCE_MAC
    juce::Process::setDockIconVisible (false);
   #endif
    juce::AudioPluginFormatManager fm;
    addFormats (fm);
    juce::XmlElement root ("PRVSCAN");
    for (auto* f : fm.getFormats())
    {
        if (f->getName() != args[i + 1]) continue;
        juce::OwnedArray<juce::PluginDescription> found;
        f->findAllTypesForFile (found, args[i + 2]);
        for (auto* d : found) root.addChildElement (d->createXml().release());
    }
    root.writeTo (juce::File (args[i + 3]));
}

class ScanThread : public juce::Thread
{
public:
    explicit ScanThread (PluginHost& h) : juce::Thread ("Plug-in scan"), host (h) {}

    void setStatus (const juce::String& s) { const juce::ScopedLock sl (host.statusLock); host.status = s; }

    // looks at one plug-in file in a child copy of the app; false = it crashed, hung or failed
    bool scanInChild (juce::AudioPluginFormat& format, const juce::String& file)
    {
        const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        const auto out = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("prv-scan", ".xml");
        juce::ChildProcess child;
        if (! child.start (juce::StringArray { exe.getFullPathName(), "--prv-scan", format.getName(), file, out.getFullPathName() }, 0))
        {
            DBG ("plug-in scan: couldn't start " << exe.getFullPathName());
            return false;
        }
        // most plug-ins take well under a second; give slow ones (big libraries) a minute
        for (int waited = 0; child.isRunning() && waited < 60000; waited += 50)
        {
            if (threadShouldExit()) { child.kill(); out.deleteFile(); return true; }
            juce::Thread::sleep (50);
        }
        if (child.isRunning()) { DBG ("plug-in scan: timed out on " << file); child.kill(); out.deleteFile(); return false; }
        auto xml = juce::parseXML (out);
        out.deleteFile();
        if (xml == nullptr) { DBG ("plug-in scan: no result for " << file << " (exit code " << (int) child.getExitCode() << ")"); return false; }
        for (auto* e : xml->getChildIterator())
        {
            juce::PluginDescription d;
            if (d.loadFromXml (*e)) host.known.addType (d);
        }
        return true;
    }

    void run() override
    {
        for (auto* format : host.formats.getFormats())
        {
            if (threadShouldExit()) break;
            if (format->isTrivialToScan())
            {
                // nothing to load (e.g. built-in formats): scan here
                juce::PluginDirectoryScanner scanner (host.known, *format, format->getDefaultLocationsToSearch(), true, juce::File(), false);
                juce::String name;
                while (! threadShouldExit() && scanner.scanNextFile (true, name)) {}
                continue;
            }
            const auto files = format->searchPathsForPlugins (format->getDefaultLocationsToSearch(), true, true);
            const auto blacklisted = host.known.getBlacklistedFiles();
            int n = 0;
            for (const auto& file : files)
            {
                ++n;
                if (threadShouldExit()) break;
                if (blacklisted.contains (file) || host.known.isListingUpToDate (file, *format)) continue;
                setStatus ("SCANNING " + format->getName().toUpperCase() + " " + juce::String (n) + " OF " + juce::String (files.size()) + ": "
                           + juce::File::createFileWithoutCheckingPath (file).getFileNameWithoutExtension().toUpperCase());
                if (! scanInChild (*format, file))
                {
                    host.known.addToBlacklist (file);   // skipped from now on (RESCAN tries again)
                    const juce::ScopedLock sl (host.statusLock);
                    host.failed.add (file);
                }
            }
        }
        host.scanning = false;
        juce::MessageManager::callAsync ([h = &host, a = host.alive]
        {
            if (! a->load()) return;   // (PR-AUD-023: the host went while this waited)
            h->saveList();
            const int bad = h->failedFiles().size();
            { const juce::ScopedLock sl (h->statusLock);
              h->status = juce::String ((int) h->effects().size()) + " EFFECT PLUG-INS FOUND"
                        + (bad > 0 ? ", " + juce::String (bad) + " SKIPPED (CRASHED OR DIDN'T LOAD)" : juce::String()); }
            if (h->onScanFinished) h->onScanFinished();
        });
    }
private:
    PluginHost& host;
};

PluginHost::PluginHost()
{
    addFormats (formats);
    if (auto xml = juce::parseXML (prefs().getValue ("knownPlugins")))
        known.recreateFromXml (*xml);
}

PluginHost::~PluginHost()
{
    alive->store (false);   // (PR-AUD-023: background completions still queued now do nothing)
    if (scanThread != nullptr) scanThread->stopThread (4000);
    closeAllEditors();
}

void PluginHost::saveList()
{
    if (auto xml = known.createXml())
    {
        prefs().setValue ("knownPlugins", xml->toString (juce::XmlElement::TextFormat().singleLine()));
        prefs().saveIfNeeded();
    }
}

void PluginHost::startScan()
{
    if (scanning) return;
    if (scanThread != nullptr) scanThread->stopThread (4000);
    { const juce::ScopedLock sl (statusLock); status = "SCANNING..."; failed.clear(); }
    known.clearBlacklistedFiles();
    scanning = true;
    scanThread = std::make_unique<ScanThread> (*this);
    scanThread->startThread();
}

juce::String PluginHost::scanStatus() const { const juce::ScopedLock sl (statusLock); return status; }
juce::StringArray PluginHost::failedFiles() const { const juce::ScopedLock sl (statusLock); return failed; }

std::vector<juce::PluginDescription> PluginHost::effects() const
{
    std::vector<juce::PluginDescription> out;
    for (const auto& d : known.getTypes())
        if (! d.isInstrument) out.push_back (d);
    std::sort (out.begin(), out.end(), [] (const auto& a, const auto& b)
    {
        const int c = a.name.compareIgnoreCase (b.name);
        return c != 0 ? c < 0 : a.pluginFormatName < b.pluginFormatName;
    });
    return out;
}

std::vector<juce::PluginDescription> PluginHost::instruments() const
{
    std::vector<juce::PluginDescription> out;
    for (const auto& d : known.getTypes())
        if (d.isInstrument) out.push_back (d);
    std::sort (out.begin(), out.end(), [] (const auto& a, const auto& b)
    {
        const int c = a.name.compareIgnoreCase (b.name);
        return c != 0 ? c < 0 : a.pluginFormatName < b.pluginFormatName;
    });
    return out;
}

std::unique_ptr<PluginSynth> PluginHost::createSynth (int instrument, const Instrument& in, double sampleRate)
{
    const auto& key = in.pluginKey;
    juce::PluginDescription desc;
    bool same = true;
    if (! findDescription (key, desc, &same)) { fail (key, "NOT INSTALLED ON THIS COMPUTER"); return nullptr; }
    juce::String err;
    std::unique_ptr<juce::AudioPluginInstance> inst;
    bool loading = false;
    if (key == kChoppageKey) inst = std::make_unique<ChoppageProcessor>();   // (built in)
    // (NEW-039) the same path as the effects': one that loads only in the background (an AUv3) is started there and the
    // instrument is reloaded when it is in (`instrument` < 0: a render's own copy - made now or not at all)
    else inst = instanceFor (instrument >= 0 ? kSynthAsyncBase + instrument : -1, key, desc, sampleRate, err, loading);
    if (inst == nullptr) { if (! loading) fail (key, err.isNotEmpty() ? err.toUpperCase() : juce::String ("COULDN'T LOAD")); return nullptr; }
    errors.erase (key);
    auto synth = std::make_unique<PluginSynthImpl> (*this, std::move (inst), &playHead);
    synth->prepare (sampleRate, maxBlock);
    // (another format of it - an AU's settings don't fit a VST3: it starts from its own)
    if (! same) Diagnostics::get().log ("PLUG-IN " + desc.name + ": USING THE " + desc.pluginFormatName + " - THE SONG'S SETTINGS FOR IT ARE FOR ANOTHER FORMAT");
    if (same && ! in.pluginState.empty())
    {
        // (PW-WP3, R02) CHOPPAGE's breaks are files: a project's own copies are looked up here (and put back as the song names them in state())
        const auto st = key == kChoppageKey ? choppagePaths (in.pluginState, true) : in.pluginState;
        synth->instance().setStateInformation (st.data(), (int) st.size());
    }
    return synth;
}

juce::String PluginHost::parameterName (juce::AudioPluginInstance& p, int index)
{
    const auto& ps = p.getParameters();
    if (index < 0 || index >= ps.size()) return {};
    return ps[index]->getName (40).toUpperCase();
}

juce::String PluginHost::parameterId (juce::AudioPluginInstance& p, int index)
{
    if (index < 0 || index >= p.getParameters().size()) return {};
    if (auto* hp = p.getHostedParameter (index)) return hp->getParameterID();
    return {};
}

int PluginHost::parameterIndexForId (juce::AudioPluginInstance& p, const juce::String& id)
{
    if (id.isEmpty()) return -1;
    const int n = p.getParameters().size();
    for (int i = 0; i < n; ++i)
        if (auto* hp = p.getHostedParameter (i); hp != nullptr && hp->getParameterID() == id) return i;
    return -1;
}

std::vector<float> PluginHost::parameterValues (juce::AudioPluginInstance& p)
{
    std::vector<float> v;
    for (auto* prm : p.getParameters()) v.push_back (prm->getValue());
    return v;
}

bool PluginHost::splitKey (const juce::String& key, juce::String& format, juce::String& name, juce::String& uid)
{
    // "VST3-Name-<hash of its file>-<id>": the file's place differs from computer to computer
    const int a = key.indexOfChar ('-');
    const int z = key.lastIndexOfChar ('-');
    if (a <= 0 || z <= a) return false;
    const int y = key.substring (0, z).lastIndexOfChar ('-');
    if (y <= a) return false;
    format = key.substring (0, a);
    name = key.substring (a + 1, y);
    uid = key.substring (z + 1);
    return name.isNotEmpty();
}

bool PluginHost::findDescription (const std::string& key, juce::PluginDescription& out, bool* sameFormat) const
{
    if (sameFormat != nullptr) *sameFormat = true;
    if (key == kChoppageKey)
    {
        out = {};
        out.name = out.descriptiveName = "CHOPPAGE";
        out.pluginFormatName = "Built-in";
        out.manufacturerName = "Twisted Genetics";
        out.fileOrIdentifier = "CHOPPAGE";
        out.isInstrument = true;
        out.numOutputChannels = 2;
        return true;
    }
    if (auto d = known.getTypeForIdentifierString (juce::String (key)))
    {
        out = *d;
        return true;
    }
    // a song from another computer (a shared folder): the same plug-in installed somewhere else -
    // the same format, name and id; else the same name in the other format (an AU <-> a VST3)
    juce::String fmt, name, uid;
    if (! splitKey (juce::String (key), fmt, name, uid)) return false;
    const auto types = known.getTypes();
    for (const auto& d : types)
        if (d.pluginFormatName == fmt && d.name == name && juce::String::toHexString (d.uniqueId).equalsIgnoreCase (uid)) { out = d; return true; }
    for (const auto& d : types)
        if (d.pluginFormatName == fmt && d.name.equalsIgnoreCase (name)) { out = d; return true; }
    for (const auto& d : types)
        if (d.name.equalsIgnoreCase (name))
        {
            out = d;
            if (sameFormat != nullptr) *sameFormat = d.pluginFormatName == fmt;
            return true;
        }
    return false;
}

juce::String PluginHost::lastError (const std::string& key) const
{
    auto it = errors.find (key);
    return it == errors.end() ? juce::String() : it->second;
}

void PluginHost::fail (const std::string& key, const juce::String& why)
{
    if (errors[key] != why) Diagnostics::get().log ("PLUG-IN WOULDN'T LOAD: " + juce::String (key) + ": " + why);
    errors[key] = why;
}

std::unique_ptr<Effect> PluginHost::wrap (std::unique_ptr<juce::AudioPluginInstance> inst, const FxSlot& slot, double sampleRate)
{
    auto fx = std::make_unique<PluginEffect> (*this, std::move (inst), &playHead);
    fx->prepare (sampleRate);
    juce::PluginDescription stored;
    bool same = true;
    findDescription (slot.pluginKey, stored, &same);
    if (same && ! slot.pluginState.empty())
        fx->instance().setStateInformation (slot.pluginState.data(), (int) slot.pluginState.size());
    return fx;
}

std::unique_ptr<juce::AudioPluginInstance> PluginHost::instanceFor (int id, const std::string& key, const juce::PluginDescription& desc,
                                                                    double sampleRate, juce::String& err, bool& loading)
{
    // (shared by effects and instruments - NEW-039) finished loading in the background? (only if it is still the plug-in asked for)
    loading = false;
    if (id >= 0)
    {
        auto it = asyncReady.find (id);
        if (it != asyncReady.end())
        {
            auto inst = std::move (it->second);
            asyncReady.erase (it);
            if (inst != nullptr && keyFor (inst->getPluginDescription()) == keyFor (desc)) return inst;
        }
    }
    auto inst = formats.createPluginInstance (desc, sampleRate, maxBlock, err);
    if (inst != nullptr)
    {
        if (id >= 0) { ++asyncGeneration[id]; asyncPending.erase (id); }   // (an older background load for this place is now stale)
        return inst;
    }
    // some plug-ins (e.g. AUv3) only load in the background: start that, report when ready
    if (id >= 0 && juce::MessageManager::getInstance()->isThisTheMessageThread())
    {
        loading = true;
        if (asyncPending.count (id) == 0 || asyncPending[id] != key)
        {
            asyncPending[id] = key;
            errors[key] = "LOADING...";
            const uint32_t gen = ++asyncGeneration[id];
            formats.createPluginInstanceAsync (desc, sampleRate, maxBlock,
                [this, a = alive, gen, id, key] (std::unique_ptr<juce::AudioPluginInstance> p, const juce::String& e)
                {
                    // (PR-AUD-023) the host is gone (`this` would be freed memory), or a newer request replaced this one:
                    // the plug-in is just let go
                    if (! a->load()) return;
                    if (asyncGeneration[id] != gen) { ++staleAsyncLoads; return; }
                    asyncPending.erase (id);
                    if (p == nullptr)
                    {
                        errors[key] = e.isNotEmpty() ? e.toUpperCase() : juce::String ("COULDN'T LOAD");
                        instancesChanged();   // (the pages show the failure)
                        return;
                    }
                    errors.erase (key);
                    asyncReady[id] = std::move (p);
                    if (id >= kSynthAsyncBase) { if (onAsyncSynthReady) onAsyncSynthReady (id - kSynthAsyncBase); }
                    else if (onAsyncReady) onAsyncReady (id);
                    // (NEW-039) not taken by the reload: nobody wants it any more (the slot or instrument was given something
                    // else, or emptied, while it loaded) - let go of it now rather than keep it until the host goes
                    if (auto left = asyncReady.find (id); left != asyncReady.end()) { asyncReady.erase (left); ++staleAsyncLoads; }
                });
        }
    }
    return nullptr;
}

std::unique_ptr<Effect> PluginHost::create (int slotIndex, const FxSlot& slot, double sampleRate)
{
    const auto& key = slot.pluginKey;
    juce::PluginDescription desc;
    if (! findDescription (key, desc)) { fail (key, "NOT INSTALLED ON THIS COMPUTER"); return nullptr; }
    juce::String err;
    bool loading = false;
    auto inst = instanceFor (slotIndex, key, desc, sampleRate, err, loading);
    if (inst != nullptr) { errors.erase (key); return wrap (std::move (inst), slot, sampleRate); }
    if (! loading) fail (key, err.isNotEmpty() ? err.toUpperCase() : juce::String ("COULDN'T LOAD"));
    return nullptr;
}

// =========================================================================== editor windows
// (Test Build 4 owner feedback, NEW-038) one window class for every plug-in window: placed over the app's window, kept in
// front of it (on the Mac, also over the app in full screen), its close handled after the click and found by itself
struct PluginHost::Window : public juce::DocumentWindow
{
    // (NEW-050, PW.8 review R02) Linux / X11 only: the window is made once it has its editor and its place. Made first, as elsewhere, it exists for
    // a moment at JUCE's starting size, 128 x 128 in the corner, and with the machine busy the window manager's late word about that one was taken
    // for a move and sent back: the plug-in's window stayed there, that small. Mac and Windows place a window at once and are as they were
   #if JUCE_LINUX
    static constexpr bool kPlacedFirst = true;
   #else
    static constexpr bool kPlacedFirst = false;
   #endif
    Window (PluginHost& h, juce::AudioPluginInstance& e, const juce::String& title, std::unique_ptr<juce::AudioProcessorEditor> ed,
            Presenter* by, int pl)
        : juce::DocumentWindow (title, juce::Colours::black, juce::DocumentWindow::closeButton | juce::DocumentWindow::minimiseButton, ! kPlacedFirst),
          host (h), fx (e), ownerId (by != nullptr ? by->presenterId : 0), place (pl)
    {
        setUsingNativeTitleBar (true);
        auto* editor = ed.release();
        setContentOwned (editor, true);
        setResizable (editor->isResizable(), false);
        // over the app's window, on its screen (else the main screen's middle)
        auto* app = host.appWindow != nullptr ? host.appWindow->getTopLevelComponent() : nullptr;
        const auto over = app != nullptr && app->isOnDesktop() ? app->getScreenBounds() : juce::Rectangle<int>();
        if (! over.isEmpty()) setBounds (getBounds().withCentre (over.getCentre()));
        else centreWithSize (getWidth(), getHeight());
        if (auto it = host.windowPos.find (&fx); it != host.windowPos.end()) setTopLeftPosition (it->second);   // (M-9: where it was; kept on the screen below)
        // (Beta 3.1, PF-018) a plug-in window larger than the screen. One the plug-in lets be resized is brought inside the
        // screen, as near its own shape as the plug-in's limits allow. One of a fixed size is left that size - scaling a
        // hosted view from outside blurs it or moves its click targets off what is drawn - and is placed with its title bar
        // on the screen, so it can be moved to reach the rest.
        if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getBounds()))
        {
            const auto area = d->userArea.reduced (8);
            if (getWidth() > area.getWidth() || getHeight() > area.getHeight())
            {
                if (editor->isResizable())
                {
                    const float sc = std::min ((float) area.getWidth() / (float) std::max (1, getWidth()), (float) area.getHeight() / (float) std::max (1, getHeight()));
                    setBounds (juce::Rectangle<int> (juce::roundToInt ((float) getWidth() * sc), juce::roundToInt ((float) getHeight() * sc)).withCentre (area.getCentre()).constrainedWithin (area));
                }
                setTopLeftPosition (std::max (area.getX(), getX()), std::max (area.getY(), getY()));
            }
            else setBounds (getBounds().constrainedWithin (area));
        }
        if (kPlacedFirst) juce::ResizableWindow::addToDesktop();
        // (the hosted VST3 view swallows every key, so listen before it gets them)
        addKeyListener (&host.keyRouter);
        editor->addKeyListener (&host.keyRouter);
        // in front of the app's window before it is first shown (the Mac: a child window of the app's, over its full-screen
        // window too; Windows: owned by the app's window)
        bringBack();
        if (auto* peer = getPeer())
            onPluginWindowMinimise (peer->getNativeHandle(), [safe = juce::Component::SafePointer<juce::Component> (this), h = &host, a = host.alive]
            { if (a->load() && safe != nullptr) if (auto* w = dynamic_cast<Window*> (safe.getComponent())) w->minimiseButtonPressed(); });
    }
    // shown, in front of the app's window (again: a window ordered out is no longer the app window's child on the Mac)
    void bringBack()
    {
        auto* app = host.appWindow != nullptr ? host.appWindow->getTopLevelComponent() : nullptr;
        if (auto* peer = getPeer())
        {
            if (peer->isMinimised()) peer->setMinimised (false);
            if (auto* appPeer = app != nullptr ? app->getPeer() : nullptr)
                keepPluginWindowInFront (peer->getNativeHandle(), appPeer->getNativeHandle());
        }
        const bool was = away;
        away = false;
        setVisible (true);
        if (was) setTopLeftPosition (awayAt);
        toFront (true);
    }
    // (PW.6, UI-01, the owner's test 20: minimising a plug-in's window left a black screen) minimised, it is put away: hidden where it is, its
    // editor and its plug-in untouched, the keyboard back with the app; its slot (or OPEN PLUG-IN WINDOW) brings it back exactly there
    void minimiseButtonPressed() override
    {
        juce::MessageManager::callAsync ([h = &host, a = host.alive, w = juce::Component::SafePointer<juce::Component> (this)]
        {
            if (! a->load() || w == nullptr) return;
            if (auto* me = dynamic_cast<Window*> (w.getComponent())) h->putAway (*me);
        });
    }
    bool away = false;
    juce::Point<int> awayAt;
    ~Window() override
    {
        if (auto* c = getContentComponent()) c->removeKeyListener (&host.keyRouter);
        removeKeyListener (&host.keyRouter);
    }
    void closeButtonPressed() override
    {
        // handled after the click (the window can't delete itself inside its own callback) - and found again by itself
        // then: if it has gone meanwhile (ATTACH, the plug-in replaced), nothing happens to whatever editor is there now
        juce::MessageManager::callAsync ([h = &host, a = host.alive, w = juce::Component::SafePointer<juce::Component> (this)]
        {
            if (! a->load()) return;
            if (w == nullptr) { ++h->staleWindowCloses; return; }
            h->windowCloseRequested (w.getComponent());
        });
    }
    PluginHost& host;
    juce::AudioPluginInstance& fx;
    uint64_t ownerId = 0;   // the presenter that opened it (0: OPEN PLUG-IN WINDOW elsewhere)
    int place = -1;
};

void PluginHost::putAway (Window& w)
{
    if (w.away) return;
    const bool hadKeys = w.getPeer() != nullptr && w.getPeer()->isFocused();
    w.awayAt = w.getPosition();
    w.away = true;
    if (auto* peer = w.getPeer())
    {
        auto* top = appWindow != nullptr ? appWindow->getTopLevelComponent() : nullptr;
        letPluginWindowGo (peer->getNativeHandle(), top != nullptr && top->getPeer() != nullptr ? top->getPeer()->getNativeHandle() : nullptr);
    }
    w.setVisible (false);
    if (hadKeys && appWindow != nullptr)
        if (auto* top = appWindow->getTopLevelComponent(); top != nullptr && top->isShowing()) top->toFront (true);
    if (onPutAway) onPutAway (w.getName());
}

bool PluginHost::isPutAway (juce::AudioPluginInstance& fx) const
{
    auto it = windows.find (&fx);
    return it != windows.end() && it->second->away;
}

bool PluginHost::docks (juce::AudioPluginInstance& fx) { return dynamic_cast<ChoppageProcessor*> (&fx) != nullptr; }

juce::AudioProcessorEditor* PluginHost::dockedEditor (juce::AudioPluginInstance& fx)
{
    auto& slot = docked[&fx];
    if (slot == nullptr) slot.reset (fx.createEditorIfNeeded());
    return slot.get();
}

std::unique_ptr<juce::AudioProcessorEditor> PluginHost::makeEditor (juce::AudioPluginInstance& fx)
{
    if (fx.getActiveEditor() != nullptr) return {};   // (one editor at a time: another one of it is still somewhere)
    std::unique_ptr<juce::AudioProcessorEditor> ed (fx.hasEditor() ? fx.createEditorIfNeeded() : nullptr);
    if (ed == nullptr) ed = std::make_unique<juce::GenericAudioProcessorEditor> (fx);
    return ed;
}

void PluginHost::addPresenter (Presenter& p)
{
    if (std::find (presenters.begin(), presenters.end(), &p) != presenters.end()) return;
    p.presenterId = nextPresenterId++;
    presenters.push_back (&p);
}

void PluginHost::removePresenter (Presenter& p)
{
    presenters.erase (std::remove (presenters.begin(), presenters.end(), &p), presenters.end());
}

PluginHost::Presenter* PluginHost::presenterById (uint64_t id) const
{
    for (auto* p : presenters) if (id != 0 && p->presenterId == id) return p;
    return nullptr;
}

void PluginHost::instancesChanged (bool newSong)
{
    if (! juce::MessageManager::existsAndIsCurrentThread())
    {
        juce::MessageManager::callAsync ([this, a = alive, newSong] { if (a->load()) instancesChanged (newSong); });
        return;
    }
    const auto list = presenters;   // (a presenter's reply may add or remove one)
    for (auto* p : list) if (std::find (presenters.begin(), presenters.end(), p) != presenters.end()) p->instancesChanged (newSong);
}

void PluginHost::prepareEmbed (juce::AudioPluginInstance& fx, Presenter& by)
{
    if (auto it = windows.find (&fx); it != windows.end()) destroyWindow (it);   // (ATTACH: no close message - it's coming back)
    const auto list = presenters;
    for (auto* p : list) if (p != &by && p->holdsEditorFor (fx)) p->releaseEditorFor (fx);
}

void PluginHost::openWindow (juce::AudioPluginInstance& fx, const juce::String& title, Presenter* owner, int place)
{
    if (docks (fx)) { if (onShowDocked) onShowDocked(); return; }   // (CHOPPAGE: in its page)
    if (! showWindows) return;
    if (auto it = windows.find (&fx); it != windows.end())
    {
        if (owner != nullptr) { it->second->ownerId = owner->presenterId; it->second->place = place; }
        it->second->bringBack();
        return;
    }
    const auto list = presenters;   // (an editor of it embedded in a page goes first: one editor at a time)
    for (auto* p : list) if (p->holdsEditorFor (fx)) p->releaseEditorFor (fx);
    auto ed = makeEditor (fx);
    if (ed == nullptr) return;
    windows[&fx] = std::make_unique<Window> (*this, fx, title, std::move (ed), owner, place);
}

void PluginHost::openEditor (juce::AudioPluginInstance& fx, const juce::String& title)
{
    if (docks (fx)) { if (onShowDocked) onShowDocked(); return; }   // (CHOPPAGE: in its page)
    // its editor is in a page: that page DETACHes it (so the page knows where it is)
    for (auto* p : presenters) if (p->holdsEditorFor (fx)) { p->detachRequested (fx); return; }
    openWindow (fx, title, nullptr, -1);
}

void PluginHost::destroyWindow (std::map<juce::AudioPluginInstance*, std::unique_ptr<Window>>::iterator it)
{
    auto* fx = it->first;
    auto w = std::move (it->second);
    windows.erase (it);
    windowPos[fx] = w->away ? w->awayAt : w->getPosition();   // (M-9: it opens there again)
    // (Checkpoint 13 review: focus) the window had the keyboard: it goes back to the app's window, not to whatever the
    // system picks next
    const bool hadKeys = w->getPeer() != nullptr && w->getPeer()->isFocused();
    if (auto* c = w->getContentComponent())
    {
        c->removeKeyListener (&keyRouter);
        if (auto* e = dynamic_cast<juce::AudioProcessorEditor*> (c)) fx->editorBeingDeleted (e);
    }
    w->clearContentComponent();   // deletes the editor while the plug-in is still alive
    w.reset();
    if (hadKeys && appWindow != nullptr)
        if (auto* top = appWindow->getTopLevelComponent(); top != nullptr && top->isShowing()) top->toFront (true);
}

void PluginHost::windowCloseRequested (juce::Component* window)
{
    for (auto it = windows.begin(); it != windows.end(); ++it)
        if (it->second.get() == window)
        {
            auto& fx = *it->first;
            const uint64_t owner = it->second->ownerId;
            const int place = it->second->place;
            destroyWindow (it);
            if (auto* p = presenterById (owner)) p->windowClosed (fx, place);
            return;
        }
    ++staleWindowCloses;
}

void PluginHost::closeEditor (juce::AudioPluginInstance& fx)
{
    // the plug-in is going: every editor of it goes first, the pages letting go of theirs
    if (auto d = docked.find (&fx); d != docked.end())
    {
        if (onDockGone) onDockGone (fx);
        docked.erase (d);
    }
    const auto list = presenters;
    for (auto* p : list) if (p->holdsEditorFor (fx)) p->releaseEditorFor (fx);
    auto it = windows.find (&fx);
    if (it == windows.end()) return;
    const uint64_t owner = it->second->ownerId;
    const int place = it->second->place;
    destroyWindow (it);
    if (auto* p = presenterById (owner)) p->windowLost (place);
}

void PluginHost::closeWindowsOf (Presenter& p)
{
    for (auto it = windows.begin(); it != windows.end();)
    {
        if (it->second->ownerId == p.presenterId) { auto next = std::next (it); destroyWindow (it); it = next; }
        else ++it;
    }
}

bool PluginHost::isEditorOpen (juce::AudioPluginInstance& fx) const { return windows.count (&fx) > 0; }

juce::DocumentWindow* PluginHost::windowFor (juce::AudioPluginInstance& fx) const
{
    auto it = windows.find (&fx);
    return it != windows.end() ? it->second.get() : nullptr;
}

void PluginHost::closeAllEditors()
{
    for (auto& kv : docked) if (onDockGone) onDockGone (*kv.first);
    docked.clear();
    while (! windows.empty()) destroyWindow (windows.begin());
}
} // namespace prv
