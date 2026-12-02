// Paula's Revenge - HERITAGE instrument presentation (Beta 2: MUTATOR HERITAGE, POLAR HERITAGE)
//
// The built-in synths drawn as the pieces of hardware they are - each keeps its own identity (CRAFTY's cream sampler face
// and blue markings, HELIX's brushed aluminium rack and amber lights, ACID's cream face and red filter knobs, TG-101's
// charcoal, walnut and sliders ...) - with a modern finish: real typefaces set larger, materials lit and textured,
// displays with glass and glow, clearer focus, hover and modulation feedback.
//
// Architecture (the owner's instruction, section 6):
//   host theme ........... Theme::skin (MUTATOR or POLAR: the window, panels, pattern, mixer, editors) - unchanged here
//   presentation style ... Theme::skin.presentation == Heritage: EnginePage keeps its own layout and controls
//   instrument materials . heritage::Material, one per synth (materialFor)
//   control rendering .... heritage::paint:: - one set of painters for every synth (knob, fader, lever, key, display ...)
//   parameter binding .... EnginePage's rows, exactly as on every other skin: nothing here reads or writes a parameter
// Nothing here runs unless the skin is one of the two HERITAGE skins: the 23 other skins never reach this code.
#pragma once

#include <JuceHeader.h>
#include <string>

namespace prv::ui::heritage
{
struct Material
{
    const char* name = "";
    // the faceplate: top to bottom, its rim, and what it's made of
    juce::Colour face, face2, rim;
    enum class Texture { Paint = 0, Brushed, Grain, Matte } texture = Texture::Paint;
    enum class Trim { None = 0, Wood, RackEars, BlackCheeks } trim = Trim::None;
    // print: legends, the scale round knobs, quieter text
    juce::Colour ink, print, quiet;
    // sections: bars (or printed outlines) in the synth's own colours, and the words on them
    juce::Colour section[5];
    bool outlined = false;
    juce::Colour barInk;
    // knobs: cap, its highlight, the skirt, the pointer (a control can still give its own cap: ACID's red filter knobs)
    juce::Colour cap, capHi, skirt, pointer;
    // fader caps
    juce::Colour faderCap, faderLine;
    // the display: glass, its ink, its glow; and the indicator colour (LEDs, a lit key)
    juce::Colour lcd, lcdInk, lcdGlow, led;
    bool darkFace() const { return face.getPerceivedBrightness() < 0.45f; }
};

// the material for a built-in synth (its plug-in key); nullptr for anything else
const Material* materialFor (const std::string& key);
// the material a component sits on: the nearest parent page marked with markInstrument (nullptr if none, or not HERITAGE)
const Material* materialOn (const juce::Component&);
void markInstrument (juce::Component& page, const std::string& key);
// is the HERITAGE presentation on (MUTATOR HERITAGE or POLAR HERITAGE)
bool active();

// the type: legends (Barlow Condensed SemiBold), values (JetBrains Mono Bold), the model name (Space Grotesk)
juce::Font legend (float h);
juce::Font value (float h);
juce::Font model (float h);

namespace paint
{
    struct State { bool enabled = true, hover = false, focus = false, pressed = false; };

    // the faceplate (texture cached per size), the cheeks / ears either side, the unit's edge and shadow
    void face (juce::Graphics&, juce::Rectangle<float> faceArea, const Material&, float px);
    void trim (juce::Graphics&, juce::Rectangle<float> side, bool leftSide, const Material&, float px);
    // a section: the synth's colour bar with its name (or a printed outline with the name set in it)
    void section (juce::Graphics&, juce::Rectangle<float> box, const juce::String& title, juce::Colour, const Material&, float px);
    // the model name, its line and the instrument's display at the top of the panel
    void titleBar (juce::Graphics&, juce::Rectangle<float> area, const juce::String& modelName, const juce::String& line,
                   const juce::String& lcdText, const Material&, float px);
    // a display's glass (bezel, glass, a sheen across it): returns the inside to draw in
    juce::Rectangle<float> display (juce::Graphics&, juce::Rectangle<float> area, const Material&, float px);
    // a knob: printed scale, ridged skirt, lit cap, pointer; the modulation range and its position; hover / focus rings
    void knob (juce::Graphics&, juce::Rectangle<float> dial, float value01, int steps, juce::Colour capFace, juce::Colour capHi,
               juce::Colour pointer, float modLo, float modHi, float modNow, const State&, const Material&, float px);
    // a fader: printed scale, a sunken slot, a ridged cap with its line
    void fader (juce::Graphics&, juce::Rectangle<float> track, float value01, juce::Colour capFace, juce::Colour capHi,
                juce::Colour pointer, float modNow, const State&, const Material&, float px);
    // a lever switch's body (2 or 3 positions; `sel` the one chosen, from the top)
    void lever (juce::Graphics&, juce::Rectangle<float> body, int positions, int sel, const State&, const Material&, float px);
    // a key on the panel: a moulded cap, its LED lit when on
    void key (juce::Graphics&, juce::Rectangle<float> r, const juce::String& text, bool on, const State&, const Material&, float px);
    // words on the panel, never cut: the type shrinks to fit (down to 70 %), then wraps to `maxLines`
    void legendText (juce::Graphics&, const juce::String&, juce::Rectangle<float> area, juce::Colour, float h,
                     juce::Justification = juce::Justification::centred);
    void valueText (juce::Graphics&, const juce::String&, juce::Rectangle<float> area, juce::Colour, float h);
}
} // namespace prv::ui::heritage
