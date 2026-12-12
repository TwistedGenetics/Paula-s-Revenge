// (TB4 owner feedback, native validation) two minimal VST3 test plug-ins - an effect and an instrument - built with the
// GUI tests so that ui2_test can host real VST3s through the app's own PluginHost on every platform: their editors are
// embedded as native views (an NSView on the Mac, an HWND on Windows, an X11 window on Linux) exactly as any other VST3's.
// Built from this one file twice (PRV_TEST_SYNTH 0 / 1). Never installed, never shipped: ui2_test loads them from the build.
#include <JuceHeader.h>

namespace
{
class TestEditor : public juce::AudioProcessorEditor
{
public:
    explicit TestEditor (juce::AudioProcessor& p) : juce::AudioProcessorEditor (p)
    {
        setResizable (PRV_TEST_SYNTH != 0, false);
        if (PRV_TEST_SYNTH != 0) setResizeLimits (300, 160, 1400, 800);
        setSize (PRV_TEST_SYNTH ? 620 : 460, PRV_TEST_SYNTH ? 300 : 200);
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (PRV_TEST_SYNTH ? 0xff2a3f6a : 0xff5a2f50));
        g.setColour (juce::Colours::white);
        g.drawRect (getLocalBounds(), 4);
        g.setFont (juce::FontOptions (22.0f));
        g.drawText (juce::String (PRV_TEST_SYNTH ? "PRV TEST SYNTH" : "PRV TEST FX") + " - NATIVE VST3 EDITOR " + juce::String (getWidth()) + " x " + juce::String (getHeight()),
                    getLocalBounds(), juce::Justification::centred);
    }
};

class TestProcessor : public juce::AudioProcessor
{
public:
    TestProcessor()
        : juce::AudioProcessor (PRV_TEST_SYNTH ? BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo(), true)
                                               : BusesProperties().withInput ("In", juce::AudioChannelSet::stereo(), true)
                                                                  .withOutput ("Out", juce::AudioChannelSet::stereo(), true))
    {
        addParameter (gain = new juce::AudioParameterFloat (juce::ParameterID { "gain", 1 }, "Gain", 0.0f, 1.0f, 0.5f));
    }
    const juce::String getName() const override { return PRV_TEST_SYNTH ? "PRV Test Synth" : "PRV Test FX"; }
    void prepareToPlay (double sr, int) override { rate = sr; }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            && (PRV_TEST_SYNTH || l.getMainInputChannelSet() == juce::AudioChannelSet::stereo());
    }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override
    {
        if (! PRV_TEST_SYNTH) { b.applyGain (2.0f * gain->get()); return; }
        for (const auto meta : m)
        {
            const auto msg = meta.getMessage();
            if (msg.isNoteOn()) held = msg.getNoteNumber();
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
    bool acceptsMidi() const override { return PRV_TEST_SYNTH != 0; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return new TestEditor (*this); }
    bool hasEditor() const override { return true; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& d) override { juce::MemoryOutputStream (d, false).writeFloat (gain->get()); }
    void setStateInformation (const void* data, int size) override { if (size >= 4) *gain = juce::MemoryInputStream (data, (size_t) size, false).readFloat(); }
private:
    juce::AudioParameterFloat* gain = nullptr;
    int held = -1;
    double phase = 0, rate = 48000;
};
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TestProcessor(); }
