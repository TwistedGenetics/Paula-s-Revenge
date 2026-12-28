// Test plug-ins for the native editor tests (Test Build 4 owner feedback: FX editor corrections, instrument editors).
// An in-process plug-in "format" (PRVTEST) holding an effect and an instrument, each with a plain JUCE editor of a set
// size, and an effect that loads only in the background as an AUv3 does. They exercise the page logic - when an editor
// appears, where it lives, how long it lives - and the processor's continuity (state, notes, audio) on any platform.
// They have no native view: the hosted AU / VST3 checks use real plug-ins (ui2_test's native section). Test tools only.
#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <cmath>

namespace prv_test
{
struct TestPluginCounters
{
    static inline std::atomic<int> editorsAlive { 0 }, editorsMade { 0 }, instancesAlive { 0 }, instancesMade { 0 };
};

class TestPlugin;

class TestPluginEditor : public juce::AudioProcessorEditor
{
public:
    TestPluginEditor (juce::AudioProcessor& p, int w, int h, bool resizable, juce::Colour c)
        : juce::AudioProcessorEditor (p), colour (c)
    {
        ++TestPluginCounters::editorsAlive; ++TestPluginCounters::editorsMade;
        setResizable (resizable, false);
        if (resizable) setResizeLimits (w / 4, h / 4, w * 2, h * 2);
        setSize (w, h);
    }
    ~TestPluginEditor() override { --TestPluginCounters::editorsAlive; }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (colour);
        g.setColour (juce::Colours::white);
        g.drawRect (getLocalBounds(), 3);
        g.drawText (getAudioProcessor()->getName() + " (TEST EDITOR)", getLocalBounds(), juce::Justification::centred);
    }
    juce::Colour colour;
};

// a plain parameter (a hosted plug-in's parameters are HostedParameters)
struct TestParam : juce::AudioPluginInstance::HostedParameter
{
    TestParam (juce::String i, juce::String n, float d) : id (i), name (n), value (d), def (d) {}
    // (PW.9, PB-034) how often values are read, and - an Audio Unit's are read from the plug-in each time - how long one takes
    static inline std::atomic<int> reads { 0 }, readMicros { 0 };
    float getValue() const override
    {
        ++reads;
        if (const int us = readMicros.load(); us > 0) { const auto end = juce::Time::getHighResolutionTicks() + juce::Time::getHighResolutionTicksPerSecond() * us / 1000000; while (juce::Time::getHighResolutionTicks() < end) {} }
        return value.load();
    }
    void setValue (float v) override { value.store (v); }
    float getDefaultValue() const override { return def; }
    juce::String getName (int len) const override { return name.substring (0, len); }
    juce::String getLabel() const override { return {}; }
    float getValueForText (const juce::String& t) const override { return t.getFloatValue(); }
    juce::String getParameterID() const override { return id; }
    float get() const { return value.load(); }
    TestParam& operator= (float v) { setValueNotifyingHost (v); return *this; }
    juce::String id, name;
    std::atomic<float> value;
    float def;
};

class TestPlugin : public juce::AudioPluginInstance
{
public:
    struct Kind { juce::String name; bool instrument = false; int w = 640, h = 360; bool resizable = false; juce::Colour colour { 0xff305070 };
                  int latency = 0;
                  int extra = 0; };   // (PB-034: this many more parameters)   // (Production Workflow item 55: an effect that reports this latency and delays its audio by it)

    explicit TestPlugin (const Kind& k)
        : juce::AudioPluginInstance (k.instrument ? BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo(), true)
                                                  : BusesProperties().withInput ("In", juce::AudioChannelSet::stereo(), true)
                                                                     .withOutput ("Out", juce::AudioChannelSet::stereo(), true)),
          kind (k)
    {
        ++TestPluginCounters::instancesAlive; ++TestPluginCounters::instancesMade;
        auto g = std::make_unique<TestParam> ("gain", "Gain", 0.5f); gain = g.get(); addHostedParameter (std::move (g));
        auto t = std::make_unique<TestParam> ("tone", "Tone", 0.25f); tone = t.get(); addHostedParameter (std::move (t));
        for (int i = 0; i < k.extra; ++i) addHostedParameter (std::make_unique<TestParam> ("p" + juce::String (i), "Control " + juce::String (i), 0.0f));
        if (! k.instrument && k.latency > 0) setLatencySamples (k.latency);
    }
    ~TestPlugin() override { --TestPluginCounters::instancesAlive; }

    static juce::PluginDescription describe (const Kind& k)
    {
        juce::PluginDescription d;
        d.name = k.name; d.descriptiveName = k.name; d.pluginFormatName = "PRVTEST"; d.category = k.instrument ? "Synth" : "Fx";
        d.manufacturerName = "PRV TESTS"; d.version = "1.0"; d.fileOrIdentifier = "prvtest:" + k.name;
        d.uniqueId = d.deprecatedUid = (int) (juce::String (k.name).hashCode() & 0x7fffffff);
        d.isInstrument = k.instrument; d.numInputChannels = k.instrument ? 0 : 2; d.numOutputChannels = 2;
        return d;
    }
    void fillInPluginDescription (juce::PluginDescription& d) const override { d = describe (kind); }
    const juce::String getName() const override { return kind.name; }
    void prepareToPlay (double sr, int) override { rate = sr; if (kind.latency > 0) { delayLine.setSize (2, kind.latency); delayLine.clear(); delayPos = 0; } }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            && (kind.instrument || l.getMainInputChannelSet() == juce::AudioChannelSet::stereo());
    }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override
    {
        blocks.fetch_add (1, std::memory_order_relaxed);
        if (! kind.instrument && kind.latency > 0 && delayLine.getNumSamples() == kind.latency)
        {
            // (item 55) exactly kind.latency samples late, as the latency it reports
            b.applyGain (2.0f * gain->get());
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                for (int c = 0; c < std::min (2, b.getNumChannels()); ++c)
                {
                    const float in = b.getSample (c, i);
                    b.setSample (c, i, delayLine.getSample (c, delayPos));
                    delayLine.setSample (c, delayPos, in);
                }
                delayPos = (delayPos + 1) % kind.latency;
            }
            return;
        }
        if (! kind.instrument) { b.applyGain (2.0f * gain->get()); return; }
        for (const auto meta : m)
        {
            const auto msg = meta.getMessage();
            if (msg.isNoteOn()) { notesOn.fetch_add (1, std::memory_order_relaxed); held = msg.getNoteNumber(); }
            else if (msg.isNoteOff() && msg.getNoteNumber() == held) held = -1;
        }
        b.clear();
        if (held < 0) return;
        const double f = 440.0 * std::pow (2.0, (held - 69) / 12.0);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float v = 0.2f * gain->get() * (float) std::sin (phase);
            phase += juce::MathConstants<double>::twoPi * f / rate;
            for (int c = 0; c < b.getNumChannels(); ++c) b.setSample (c, i, v);
        }
    }
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return kind.instrument; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return new TestPluginEditor (*this, kind.w, kind.h, kind.resizable, kind.colour); }
    bool hasEditor() const override { return true; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    static inline std::atomic<int> stateReads { 0 }, stateMillis { 0 };   // (PB-034: how often the settings are asked for, and how long that takes)
    void getStateInformation (juce::MemoryBlock& d) override
    {
        ++stateReads; if (const int ms = stateMillis.load(); ms > 0) juce::Thread::sleep (ms);
        juce::MemoryOutputStream os (d, false);
        os.writeFloat (gain->get()); os.writeFloat (tone->get()); os.writeInt (marker);
    }
    void setStateInformation (const void* data, int size) override
    {
        juce::MemoryInputStream is (data, (size_t) size, false);
        if (size >= 12) { *gain = is.readFloat(); *tone = is.readFloat(); marker = is.readInt(); }
    }

    Kind kind;
    TestParam* gain = nullptr;
    TestParam* tone = nullptr;
    int marker = 0;   // (set by a test, kept in the state: the same processor, or one restored from it)
    std::atomic<int> blocks { 0 }, notesOn { 0 };
    int held = -1;
    double phase = 0, rate = 48000;
    juce::AudioBuffer<float> delayLine;   // (item 55) the latency's delay
    int delayPos = 0;
};

// The format. Plug-ins named "...ASYNC..." load only in the background (an AUv3's way): a synchronous load says so and fails;
// "...FAIL..." never loads
class TestPluginFormat : public juce::AudioPluginFormat
{
public:
    std::vector<TestPlugin::Kind> kinds;
    juce::String getName() const override { return "PRVTEST"; }
    void findAllTypesForFile (juce::OwnedArray<juce::PluginDescription>& out, const juce::String& id) override
    {
        for (auto& k : kinds) if ("prvtest:" + k.name == id) out.add (new juce::PluginDescription (TestPlugin::describe (k)));
    }
    bool fileMightContainThisPluginType (const juce::String& id) override { return id.startsWith ("prvtest:"); }
    juce::String getNameOfPluginFromIdentifier (const juce::String& id) override { return id.fromFirstOccurrenceOf (":", false, false); }
    bool pluginNeedsRescanning (const juce::PluginDescription&) override { return false; }
    bool doesPluginStillExist (const juce::PluginDescription&) override { return true; }
    bool canScanForPlugins() const override { return false; }
    bool isTrivialToScan() const override { return true; }
    juce::StringArray searchPathsForPlugins (const juce::FileSearchPath&, bool, bool) override { return {}; }
    juce::FileSearchPath getDefaultLocationsToSearch() override { return {}; }
    bool requiresUnblockedMessageThreadDuringCreation (const juce::PluginDescription& d) const override { return d.name.contains ("ASYNC"); }
protected:
    void createPluginInstance (const juce::PluginDescription& d, double, int, PluginCreationCallback cb) override
    {
        if (d.name.contains ("FAIL")) { cb (nullptr, "TEST PLUG-IN FAILED TO LOAD"); return; }   // (a load that fails)
        for (auto& k : kinds)
            if (k.name == d.name) { cb (std::make_unique<TestPlugin> (k), {}); return; }
        cb (nullptr, "NO SUCH TEST PLUG-IN");
    }
};

// the test plug-ins, added to a host's formats and its list of known plug-ins
template <typename Host> inline TestPluginFormat& addTestPlugins (Host& host, std::vector<TestPlugin::Kind> kinds)
{
    auto* f = new TestPluginFormat();
    f->kinds = kinds;
    host.formats.addFormat (f);
    for (auto& k : kinds) host.known.addType (TestPlugin::describe (k));
    return *f;
}

inline TestPlugin* asTest (juce::AudioProcessor* p) { return dynamic_cast<TestPlugin*> (p); }
} // namespace prv_test
