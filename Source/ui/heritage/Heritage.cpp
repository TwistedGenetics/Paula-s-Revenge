// Paula's Revenge - HERITAGE instrument presentation (see Heritage.h)
#include "Heritage.h"
#include "../Widgets.h"
#include "PrvFonts.h"
#include "../../engine/BuiltinSynths.h"
#include "../../engine/HelixSynth.h"
#include "../../engine/CraftySynth.h"
#include "../../engine/Tg101Synth.h"
#include "../../engine/RomSynth.h"
#include "../../engine/ReeseSynth.h"
#include "../../engine/RaveSynth.h"
#include "../../engine/DrumSynth.h"
#include "../../engine/MorphSynth.h"
#include "../../engine/AcidSynth.h"
#include "../../engine/PadSynth.h"
#include <cmath>
#include <map>

namespace prv::ui::heritage
{
namespace
{
    juce::Colour C (juce::uint32 v) { return juce::Colour (v); }
    juce::Typeface::Ptr tf (const void* d, size_t n) { return juce::Typeface::createSystemTypefaceFor (d, n); }
    juce::Typeface::Ptr barlowT()  { static auto t = tf (PrvFonts::BarlowCondensedSemiBold_ttf, PrvFonts::BarlowCondensedSemiBold_ttfSize); return t; }
    juce::Typeface::Ptr monoT()    { static auto t = tf (PrvFonts::JetBrainsMonoBold_ttf, PrvFonts::JetBrainsMonoBold_ttfSize); return t; }
    juce::Typeface::Ptr spaceT()   { static auto t = tf (PrvFonts::SpaceGroteskBold_ttf, PrvFonts::SpaceGroteskBold_ttfSize); return t; }
    juce::Font fontOf (juce::Typeface::Ptr t, float h) { return juce::Font (juce::FontOptions (t).withHeight (h)); }
    constexpr float kA0 = juce::MathConstants<float>::pi * 0.75f, kA1 = juce::MathConstants<float>::pi * 2.25f;   // 7:30 to 4:30

    void sections (Material& m, std::initializer_list<juce::uint32> v) { int i = 0; for (auto x : v) if (i < 5) m.section[i++] = C (x); }

    // ---- the thirteen materials (the owner's brief, Beta 2 section 7)
    std::map<std::string, Material> makeMaterials()
    {
        std::map<std::string, Material> m;
        using T = Material::Texture; using R = Material::Trim;
        {   // CRAFTY: a cream sampler faceplate, blue section markings, a navy VFD
            Material k; k.name = "CRAFTY";
            k.face = C (0xfff1ebdc); k.face2 = C (0xffe1d9c5); k.rim = C (0xffb9b09a); k.texture = T::Grain; k.trim = R::RackEars;
            k.ink = C (0xff171a20); k.print = C (0xff2a3140); k.quiet = C (0xff5d6270);
            sections (k, { 0xff2457a6, 0xff2457a6, 0xff2457a6, 0xff2457a6, 0xff2457a6 }); k.outlined = true; k.barInk = C (0xff2457a6);
            k.cap = C (0xff2a2d33); k.capHi = C (0xff767c87); k.skirt = C (0xff121417); k.pointer = C (0xfff6f2e8);
            k.faderCap = C (0xff2a2d33); k.faderLine = C (0xfff6f2e8);
            k.lcd = C (0xff081628); k.lcdInk = C (0xff86e6ff); k.lcdGlow = C (0xff3fb8ff); k.led = C (0xff2f86ff);
            m[prv::kCraftyKey] = k;
        }
        {   // HELIX: brushed aluminium in a rack, black legends, silver knobs, amber indicators
            Material k; k.name = "HELIX";
            k.face = C (0xffd7dade); k.face2 = C (0xffb9bdc3); k.rim = C (0xff8e9298); k.texture = T::Brushed; k.trim = R::RackEars;
            k.ink = C (0xff111214); k.print = C (0xff1f2125); k.quiet = C (0xff4a4e55);
            sections (k, { 0xff16171a, 0xff16171a, 0xff16171a, 0xff16171a, 0xff16171a }); k.outlined = true; k.barInk = C (0xff111214);
            k.cap = C (0xffa6aab0); k.capHi = C (0xfffbfcfd); k.skirt = C (0xff2a2c30); k.pointer = C (0xffff9f1a);
            k.faderCap = C (0xffb7bbc1); k.faderLine = C (0xffff9f1a);
            k.lcd = C (0xff140c03); k.lcdInk = C (0xffffb43c); k.lcdGlow = C (0xffff9a1a); k.led = C (0xffffa526);
            m[prv::kHelixKey] = k;
        }
        {   // ACID: a cream faceplate between black cheeks, its coloured sections, red filter knobs (the page's own caps)
            Material k; k.name = "ACID";
            k.face = C (0xfff4eee0); k.face2 = C (0xffe3dac6); k.rim = C (0xffb5ab95); k.texture = T::Grain; k.trim = R::BlackCheeks;
            k.ink = C (0xff16140f); k.print = C (0xff2a2620); k.quiet = C (0xff5c564b);
            sections (k, { 0xff1f5f9e, 0xffc8401c, 0xff2b7a45, 0xff5a5246, 0xff1f5f9e }); k.barInk = C (0xffffffff);
            k.cap = C (0xff1c1c1f); k.capHi = C (0xff62626a); k.skirt = C (0xff0c0c0d); k.pointer = C (0xffff7a2a);
            k.faderCap = C (0xff1c1c1f); k.faderLine = C (0xffff7a2a);
            k.lcd = C (0xff150c04); k.lcdInk = C (0xffffb23f); k.lcdGlow = C (0xffff8a1a); k.led = C (0xffe8401f);
            m[prv::kAcidKey] = k;
        }
        {   // TG-101: a charcoal panel in walnut, cream legends, vintage sliders with cream caps
            Material k; k.name = "TG-101";
            k.face = C (0xff2e2f33); k.face2 = C (0xff1c1d20); k.rim = C (0xff0c0c0d); k.texture = T::Matte; k.trim = R::Wood;
            k.ink = C (0xfff4efe3); k.print = C (0xffd9d3c5); k.quiet = C (0xffa9a395);
            sections (k, { 0xff9a4a3a, 0xff3d7a8c, 0xffc07a3a, 0xff8a5a9c, 0xff6a8c3a }); k.barInk = C (0xffffffff);
            k.cap = C (0xff1c1c1f); k.capHi = C (0xff62626a); k.skirt = C (0xff0b0b0c); k.pointer = C (0xfff6f1e4);
            k.faderCap = C (0xffebe5d6); k.faderLine = C (0xff1a1a1a);
            k.lcd = C (0xff05130a); k.lcdInk = C (0xff8cf58c); k.lcdGlow = C (0xff3fe060); k.led = C (0xffff4a3a);
            m[prv::kTg101Key] = k;
        }
        {   // REESE: dark analogue hardware - a matte black unit, black cheeks, amber legends on the bars
            Material k; k.name = "REESE";
            k.face = C (0xff26272b); k.face2 = C (0xff17181b); k.rim = C (0xff080809); k.texture = T::Matte; k.trim = R::BlackCheeks;
            k.ink = C (0xfff2ede2); k.print = C (0xffcfc8b8); k.quiet = C (0xff9c9686);
            sections (k, { 0xffc0641f, 0xff3d7a8c, 0xffb8902a, 0xff8a5a9c, 0xff6a8c3a }); k.barInk = C (0xffffffff);
            k.cap = C (0xff17171a); k.capHi = C (0xff5a5a60); k.skirt = C (0xff080809); k.pointer = C (0xffe8b23a);
            k.faderCap = C (0xff3a3b40); k.faderLine = C (0xffe8b23a);
            k.lcd = C (0xff120a02); k.lcdInk = C (0xffffb03a); k.lcdGlow = C (0xffff8c1a); k.led = C (0xffff9a2a);
            m[prv::kReeseKey] = k;
        }
        {   // SUB: warm cream analogue, black cheeks, black knobs with orange pointers
            Material k; k.name = "SUB";
            k.face = C (0xfff5efe2); k.face2 = C (0xffe4dcc9); k.rim = C (0xffb7ad97); k.texture = T::Grain; k.trim = R::BlackCheeks;
            k.ink = C (0xff16140f); k.print = C (0xff2a2620); k.quiet = C (0xff5c564b);
            sections (k, { 0xff1f5f9e, 0xffc8401c, 0xff2b7a45, 0xff5a5246, 0xffb8862a }); k.barInk = C (0xffffffff);
            k.cap = C (0xff1c1c1f); k.capHi = C (0xff62626a); k.skirt = C (0xff0c0c0d); k.pointer = C (0xffff7a2a);
            k.faderCap = C (0xff1c1c1f); k.faderLine = C (0xffff7a2a);
            k.lcd = C (0xff150c04); k.lcdInk = C (0xffffb23f); k.lcdGlow = C (0xffff8a1a); k.led = C (0xffe8401f);
            m[prv::kSubKey] = k;
        }
        {   // RAVE: a membrane panel - warm beige print, flat coloured sections, a green LCD
            Material k; k.name = "RAVE";
            k.face = C (0xffded5c3); k.face2 = C (0xffcac0ab); k.rim = C (0xff9e9480); k.texture = T::Matte; k.trim = R::None;
            k.ink = C (0xff221d15); k.print = C (0xff2c261c); k.quiet = C (0xff5a5040);
            sections (k, { 0xff2f7d6d, 0xffc4432f, 0xff3d5a9e, 0xffb87a12, 0xff7a3f7a }); k.barInk = C (0xffffffff);
            k.cap = C (0xff221e18); k.capHi = C (0xff5d5447); k.skirt = C (0xff100e0b); k.pointer = C (0xfff2ead8);
            k.faderCap = C (0xff221e18); k.faderLine = C (0xfff2ead8);
            k.lcd = C (0xffa6c286); k.lcdInk = C (0xff17240e); k.lcdGlow = C (0x00000000); k.led = C (0xffd8402c);
            m[prv::kRaveKey] = k;
        }
        {   // ROM: a vintage digital sampler - light grey, blue printed outlines, a green LCD, rack ears
            Material k; k.name = "ROM";
            k.face = C (0xffe0e0d8); k.face2 = C (0xffcdcdc4); k.rim = C (0xff9d9d94); k.texture = T::Grain; k.trim = R::RackEars;
            k.ink = C (0xff14171b); k.print = C (0xff2e3238); k.quiet = C (0xff5a6068);
            sections (k, { 0xff2b5fbf, 0xff2b5fbf, 0xffc23a2b, 0xff2b5fbf, 0xff2b5fbf }); k.outlined = true; k.barInk = C (0xff2b5fbf);
            k.cap = C (0xffbabec4); k.capHi = C (0xffffffff); k.skirt = C (0xff2e3238); k.pointer = C (0xff1c3f8c);
            k.faderCap = C (0xffbabec4); k.faderLine = C (0xff1c3f8c);
            k.lcd = C (0xff94ba8a); k.lcdInk = C (0xff102010); k.lcdGlow = C (0x00000000); k.led = C (0xff2bd45a);
            m[prv::kRomKey] = k;
        }
        {   // MORPH: a digital synth - cool grey, slate outlines, a blue-green VFD
            Material k; k.name = "MORPH";
            k.face = C (0xffd9dce0); k.face2 = C (0xffc3c7cc); k.rim = C (0xff8b9097); k.texture = T::Paint; k.trim = R::RackEars;
            k.ink = C (0xff121519); k.print = C (0xff262b33); k.quiet = C (0xff58606b);
            sections (k, { 0xff2f4e7a, 0xff2f4e7a, 0xff2f4e7a, 0xff2f4e7a, 0xff2f4e7a }); k.outlined = true; k.barInk = C (0xff2f4e7a);
            k.cap = C (0xff24282e); k.capHi = C (0xff707884); k.skirt = C (0xff101215); k.pointer = C (0xff5ef0d4);
            k.faderCap = C (0xff24282e); k.faderLine = C (0xff5ef0d4);
            k.lcd = C (0xff031518); k.lcdInk = C (0xff58f2d6); k.lcdGlow = C (0xff1fd8c0); k.led = C (0xff2fe0c8);
            m[prv::kMorphKey] = k;
        }
        {   // PAD: walnut and analogue - a dark brown-black unit in wood, warm legends
            Material k; k.name = "PAD";
            k.face = C (0xff302b27); k.face2 = C (0xff1f1c19); k.rim = C (0xff0c0b0a); k.texture = T::Matte; k.trim = R::Wood;
            k.ink = C (0xfff5eee0); k.print = C (0xffdcd3c2); k.quiet = C (0xffaaa190);
            sections (k, { 0xffb0603a, 0xff4f8a7c, 0xffc89a3a, 0xff8a6a9c, 0xff7a8c4a }); k.barInk = C (0xffffffff);
            k.cap = C (0xff1e1b18); k.capHi = C (0xff665d54); k.skirt = C (0xff0b0a09); k.pointer = C (0xfff2e4c8);
            k.faderCap = C (0xffebe2cf); k.faderLine = C (0xff1a1a1a);
            k.lcd = C (0xff120a03); k.lcdInk = C (0xffffc060); k.lcdGlow = C (0xffff9a2a); k.led = C (0xffffa03a);
            m[prv::kPadKey] = k;
        }
        {   // GRAIN: a hardware panel built round its waveform display - blue-grey, blue outlines, a green scope
            Material k; k.name = "GRAIN";
            k.face = C (0xffd6dbe0); k.face2 = C (0xffc0c6cd); k.rim = C (0xff878e97); k.texture = T::Paint; k.trim = R::RackEars;
            k.ink = C (0xff12161b); k.print = C (0xff283039); k.quiet = C (0xff56606c);
            sections (k, { 0xff1f6fb2, 0xff1f6fb2, 0xff1f6fb2, 0xff1f6fb2, 0xff1f6fb2 }); k.outlined = true; k.barInk = C (0xff1f6fb2);
            k.cap = C (0xff22262c); k.capHi = C (0xff6e7681); k.skirt = C (0xff0f1114); k.pointer = C (0xfff2f4f6);
            k.faderCap = C (0xff22262c); k.faderLine = C (0xfff2f4f6);
            k.lcd = C (0xff04140a); k.lcdInk = C (0xff5cff8a); k.lcdGlow = C (0xff2fe060); k.led = C (0xff2fe060);
            m[prv::kGrainKey] = k;
        }
        {   // 808: the dark drum machine - charcoal, cream caps, red / orange / yellow / ivory voices, black cheeks
            Material k; k.name = "808";
            k.face = C (0xff2c2927); k.face2 = C (0xff1b1918); k.rim = C (0xff090808); k.texture = T::Matte; k.trim = R::BlackCheeks;
            k.ink = C (0xfff3ede0); k.print = C (0xffd6cfbf); k.quiet = C (0xffa49d8d);
            sections (k, { 0xffd8401c, 0xffef8a1a, 0xffe8c22a, 0xfff1ead6, 0xffd8401c }); k.barInk = C (0xff1a1712);
            k.cap = C (0xffe2d9c3); k.capHi = C (0xfffffbf2); k.skirt = C (0xff3a3632); k.pointer = C (0xff1a1712);
            k.faderCap = C (0xffe2d9c3); k.faderLine = C (0xff1a1712);
            k.lcd = C (0xff160a03); k.lcdInk = C (0xffff6a2a); k.lcdGlow = C (0xffff4a1a); k.led = C (0xffff3a1a);
            m[prv::kDrum808Key] = k;
        }
        {   // 909: the light drum machine - pale grey-cream, silver caps, blue plates, orange accents
            Material k; k.name = "909";
            k.face = C (0xffeceae4); k.face2 = C (0xffd9d7d0); k.rim = C (0xffa9a69e); k.texture = T::Grain; k.trim = R::None;
            k.ink = C (0xff141414); k.print = C (0xff2a2a2a); k.quiet = C (0xff5c5c5c);
            sections (k, { 0xff2a74c4, 0xff2a74c4, 0xff2a74c4, 0xff2a74c4, 0xffe8641c }); k.barInk = C (0xffffffff);
            k.cap = C (0xffbcc0c6); k.capHi = C (0xffffffff); k.skirt = C (0xff3a3d42); k.pointer = C (0xff111111);
            k.faderCap = C (0xffbcc0c6); k.faderLine = C (0xffe8641c);
            k.lcd = C (0xff9cbc84); k.lcdInk = C (0xff13200c); k.lcdGlow = C (0x00000000); k.led = C (0xffff6a1a);
            m[prv::kDrum909Key] = k;
        }
        return m;
    }

    const std::map<std::string, Material>& materials() { static const auto m = makeMaterials(); return m; }

    // a soft drop shadow under a rounded shape (rings fading out: no image blur)
    void shadow (juce::Graphics& g, juce::Rectangle<float> r, float radius, float size, float alpha)
    {
        const int n = 6;
        for (int i = n; i >= 1; --i)
        {
            const float t = (float) i / (float) n;
            g.setColour (juce::Colours::black.withAlpha (alpha * (1.0f - t) * 0.5f));
            g.fillRoundedRectangle (r.expanded (size * t).translated (0, size * t * 0.5f), radius + size * t);
        }
    }

    // the faceplate's texture, made once per size and material
    juce::Image texture (const Material& m, int w, int h)
    {
        struct Key { const Material* m; int w, h; };
        static std::vector<std::pair<Key, juce::Image>> cache;
        for (auto& [k, img] : cache) if (k.m == &m && k.w == w && k.h == h) return img;
        if (cache.size() > 16) cache.erase (cache.begin());
        juce::Image img (juce::Image::ARGB, std::max (1, w), std::max (1, h), true);
        {
            juce::Graphics g (img);
            juce::Random rnd (1987);
            if (m.texture == Material::Texture::Brushed)
            {
                // brushed aluminium: long fine streaks of light and dark, a soft sheen down the middle
                for (int y = 0; y < h; ++y)
                {
                    const float v = rnd.nextFloat();
                    g.setColour ((v > 0.5f ? juce::Colours::white : juce::Colours::black).withAlpha (0.025f + 0.05f * std::abs (v - 0.5f)));
                    const float x0 = rnd.nextFloat() * (float) w * 0.3f;
                    g.fillRect (x0, (float) y, (float) w * (0.5f + rnd.nextFloat() * 0.5f), 1.0f);
                }
                juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.0f), 0, 0, juce::Colours::white.withAlpha (0.0f), (float) w, 0, false);
                sheen.addColour (0.42, juce::Colours::white.withAlpha (0.14f));
                sheen.addColour (0.58, juce::Colours::white.withAlpha (0.10f));
                g.setGradientFill (sheen);
                g.fillAll();
            }
            else if (m.texture == Material::Texture::Grain || m.texture == Material::Texture::Matte)
            {
                // fine speckle: a painted (cream) or powder-coated (matte) finish
                const float a = m.texture == Material::Texture::Grain ? 0.035f : 0.05f;
                const int dots = w * h / 9;
                for (int i = 0; i < dots; ++i)
                {
                    const bool lightDot = rnd.nextBool();
                    g.setColour ((lightDot ? juce::Colours::white : juce::Colours::black).withAlpha (a * (0.4f + rnd.nextFloat())));
                    g.fillRect ((float) rnd.nextInt (std::max (1, w)), (float) rnd.nextInt (std::max (1, h)), 1.0f, 1.0f);
                }
            }
        }
        cache.push_back ({ { &m, w, h }, img });
        return img;
    }

    juce::Path arcPath (juce::Point<float> c, float r, float a0, float a1)
    {
        juce::Path p;
        p.addCentredArc (c.x, c.y, r, r, 0.0f, a0 + juce::MathConstants<float>::halfPi, a1 + juce::MathConstants<float>::halfPi, true);
        return p;
    }
}

const Material* materialFor (const std::string& key)
{
    const auto& m = materials();
    const auto it = m.find (key);
    return it == m.end() ? nullptr : &it->second;
}

bool active() { return Theme::skin.heritage(); }

void markInstrument (juce::Component& page, const std::string& key) { page.getProperties().set ("prvHeritageKey", juce::String (key)); }

const Material* materialOn (const juce::Component& c)
{
    if (! active()) return nullptr;
    for (auto* p = &c; p != nullptr; p = p->getParentComponent())
        if (const auto* v = p->getProperties().getVarPointer ("prvHeritageKey"))
            return materialFor (v->toString().toStdString());
    return nullptr;
}

juce::Font legend (float h) { return fontOf (barlowT(), h); }
juce::Font value (float h)  { return fontOf (monoT(), h); }
juce::Font model (float h)  { return fontOf (spaceT(), h); }

namespace paint
{
void face (juce::Graphics& g, juce::Rectangle<float> a, const Material& m, float px)
{
    if (a.isEmpty()) return;
    const float rad = px * 1.6f;
    shadow (g, a, rad, px * 3.0f, 0.55f);
    juce::Path unit; unit.addRoundedRectangle (a, rad);
    g.saveState();
    g.reduceClipRegion (unit);
    juce::ColourGradient fg (m.face, 0, a.getY(), m.face2, 0, a.getBottom(), false);
    fg.addColour (0.08, m.face.brighter (0.04f));
    g.setGradientFill (fg);
    g.fillRect (a);
    if (m.texture != Material::Texture::Paint)
        g.drawImageAt (texture (m, (int) std::ceil (a.getWidth()), (int) std::ceil (a.getHeight())), (int) a.getX(), (int) a.getY());
    // a light catching the top edge, the bottom in shade
    g.setColour (juce::Colours::white.withAlpha (m.darkFace() ? 0.10f : 0.55f));
    g.fillRect (a.withHeight (std::max (1.0f, px * 0.5f)));
    g.setColour (juce::Colours::black.withAlpha (m.darkFace() ? 0.45f : 0.18f));
    g.fillRect (a.withTop (a.getBottom() - std::max (1.0f, px * 0.6f)));
    g.restoreState();
    g.setColour (m.rim);
    g.drawRoundedRectangle (a.reduced (0.5f), rad, std::max (1.0f, px * 0.35f));
}

void trim (juce::Graphics& g, juce::Rectangle<float> s, bool leftSide, const Material& m, float px)
{
    if (s.getWidth() < 1.0f || m.trim == Material::Trim::None) return;
    const float rad = px * 1.6f;
    juce::Path p; p.addRoundedRectangle (s.getX(), s.getY(), s.getWidth(), s.getHeight(), rad, rad, leftSide, ! leftSide, leftSide, ! leftSide);
    g.saveState();
    g.reduceClipRegion (p);
    if (m.trim == Material::Trim::Wood)
    {
        // walnut, lacquered: the grain running down, a sheen across, darker towards the faceplate
        juce::Random rnd (1979 + (leftSide ? 0 : 7));
        g.setGradientFill (juce::ColourGradient (C (0xff6b3c1e), s.getX(), 0, C (0xff4a2812), s.getRight(), 0, false));
        g.fillRect (s);
        for (float x = s.getX(); x < s.getRight(); x += 1.0f)
        {
            const float w = 0.5f + 0.5f * std::sin (x * 0.9f + rnd.nextFloat() * 2.0f);
            g.setColour ((w > 0.5f ? C (0xff8a5532) : C (0xff3a1f0d)).withAlpha (0.25f + 0.35f * std::abs (w - 0.5f)));
            g.fillRect (x, s.getY(), 1.0f, s.getHeight());
        }
        juce::ColourGradient lac (juce::Colours::white.withAlpha (0.0f), s.getX(), 0, juce::Colours::white.withAlpha (0.0f), s.getRight(), 0, false);
        lac.addColour (leftSide ? 0.35 : 0.65, juce::Colours::white.withAlpha (0.16f));
        g.setGradientFill (lac);
        g.fillRect (s);
    }
    else if (m.trim == Material::Trim::BlackCheeks)
    {
        juce::ColourGradient cg (C (0xff2a2a2d), s.getX(), 0, C (0xff121214), s.getRight(), 0, false);
        cg.addColour (leftSide ? 0.3 : 0.7, C (0xff3a3a3e));
        g.setGradientFill (cg);
        g.fillRect (s);
    }
    else
    {
        // rack ears: machined metal, two countersunk screws
        juce::ColourGradient eg (m.rim.brighter (0.5f), s.getX(), 0, m.rim, s.getRight(), 0, false);
        g.setGradientFill (eg);
        g.fillRect (s);
        for (const float yy : { s.getY() + px * 14.0f, s.getBottom() - px * 14.0f })
        {
            const float d = std::min (s.getWidth() * 0.55f, px * 6.0f);
            const juce::Rectangle<float> sc (s.getCentreX() - d * 0.5f, yy - d * 0.5f, d, d);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillEllipse (sc.expanded (px * 0.6f));
            g.setGradientFill (juce::ColourGradient (C (0xfff4f5f6), sc.getX(), sc.getY(), C (0xff6b6e73), sc.getRight(), sc.getBottom(), false));
            g.fillEllipse (sc);
            g.setColour (C (0xff3a3c40));
            g.drawLine (sc.getX() + d * 0.22f, sc.getCentreY() - d * 0.12f, sc.getRight() - d * 0.22f, sc.getCentreY() + d * 0.12f, std::max (1.0f, px * 0.6f));
        }
    }
    // the joint with the faceplate
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRect (leftSide ? s.withLeft (s.getRight() - std::max (1.0f, px * 0.6f)) : s.withWidth (std::max (1.0f, px * 0.6f)));
    g.restoreState();
}

juce::Rectangle<float> display (juce::Graphics& g, juce::Rectangle<float> a, const Material& m, float px)
{
    // a black bezel, the glass sunk in it, the display's own colour lit from within, a sheen across the top
    const float rad = px * 1.4f;
    g.setColour (C (0xff07080a));
    g.fillRoundedRectangle (a, rad);
    g.setColour (juce::Colours::white.withAlpha (m.darkFace() ? 0.08f : 0.35f));
    g.drawRoundedRectangle (a.translated (0, px * 0.4f), rad, std::max (1.0f, px * 0.3f));
    const auto glass = a.reduced (px * 1.2f);
    juce::ColourGradient gg (m.lcd.brighter (0.12f), glass.getCentreX(), glass.getCentreY(), m.lcd.darker (0.35f), glass.getX(), glass.getY(), true);
    g.setGradientFill (gg);
    g.fillRoundedRectangle (glass, rad * 0.7f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRoundedRectangle (glass.withHeight (glass.getHeight() * 0.42f), rad * 0.7f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (glass, rad * 0.7f, std::max (1.0f, px * 0.4f));
    return glass.reduced (px * 1.5f, px);
}

void titleBar (juce::Graphics& g, juce::Rectangle<float> ta, const juce::String& modelName, const juce::String& line,
               const juce::String& lcdText, const Material& m, float px)
{
    const float h = ta.getHeight();
    if (modelName.isNotEmpty())
    {
        const auto f = model (h * 1.05f);
        const float lw = juce::GlyphArrangement::getStringWidth (f, modelName);
        g.setFont (f);
        g.setColour (m.ink);
        g.drawText (modelName, ta.withWidth (lw + px * 2), juce::Justification::centredLeft, false);
        ta.removeFromLeft (lw + px * 4);
        const auto sf = legend (h * 0.62f);
        const float tw = juce::GlyphArrangement::getStringWidth (sf, line);
        if (line.isNotEmpty() && tw + px * 4 < ta.getWidth() * 0.55f)
        {
            g.setFont (sf);
            g.setColour (m.quiet);
            g.drawText (line.toUpperCase(), ta.withWidth (tw + px * 2), juce::Justification::centredLeft, false);
            ta.removeFromLeft (tw + px * 6);
        }
    }
    if (lcdText.isEmpty()) return;
    const auto vf = value (h * 0.62f);
    const float need = juce::GlyphArrangement::getStringWidth (vf, lcdText) + px * 10;
    const float lcdW = std::min (ta.getWidth(), need);
    if (lcdW < px * 30) return;
    auto in = display (g, ta.removeFromRight (lcdW).reduced (0, px * 0.4f), m, px);
    valueText (g, lcdText, in, m.lcdInk, h * 0.62f);
    if (! m.lcdGlow.isTransparent())
    {
        g.setColour (m.lcdGlow.withAlpha (0.10f));
        g.fillRoundedRectangle (in.expanded (px), px);
    }
}

void section (juce::Graphics& g, juce::Rectangle<float> b, const juce::String& title, juce::Colour col, const Material& m, float px)
{
    const float th = px * 11.0f;
    const float hText = px * 8.6f;
    if (! m.outlined)
    {
        // a printed colour bar, its name in it; a thin rule along the foot; the section's ground a touch darker
        auto bar = b.withHeight (th);
        g.setColour (m.darkFace() ? juce::Colours::black.withAlpha (0.16f) : juce::Colours::black.withAlpha (0.035f));
        g.fillRoundedRectangle (b.withTrimmedTop (th * 0.5f), px * 0.8f);
        juce::ColourGradient bg (col.brighter (0.10f), 0, bar.getY(), col.darker (0.10f), 0, bar.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (bar, px * 0.8f);
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.fillRect (bar.reduced (px * 0.8f, 0).withHeight (std::max (1.0f, px * 0.35f)));
        legendText (g, title, bar.reduced (px * 2, 0), m.barInk, hText);
        g.setColour (col);
        g.fillRoundedRectangle (b.withTop (b.getBottom() - std::max (1.5f, px * 0.8f)), px * 0.4f);
        return;
    }
    // a printed outline, rounded, the name set into its top line
    const float t = std::max (1.5f, px * 0.55f);
    auto box = b.withTrimmedTop (th * 0.5f).reduced (px * 0.8f, 0);
    const auto f = legend (hText);
    const float tw = juce::GlyphArrangement::getStringWidth (f, title) + px * 4;
    const float r = px * 1.4f;
    juce::Path p;
    p.startNewSubPath (box.getX() + px * 4, box.getY());
    p.lineTo (box.getX() + r, box.getY());
    p.quadraticTo (box.getX(), box.getY(), box.getX(), box.getY() + r);
    p.lineTo (box.getX(), box.getBottom() - r);
    p.quadraticTo (box.getX(), box.getBottom(), box.getX() + r, box.getBottom());
    p.lineTo (box.getRight() - r, box.getBottom());
    p.quadraticTo (box.getRight(), box.getBottom(), box.getRight(), box.getBottom() - r);
    p.lineTo (box.getRight(), box.getY() + r);
    p.quadraticTo (box.getRight(), box.getY(), box.getRight() - r, box.getY());
    p.lineTo (std::min (box.getRight() - r, box.getX() + px * 4 + tw), box.getY());
    g.setColour (col);
    g.strokePath (p, juce::PathStrokeType (t, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
    g.setFont (f);
    g.setColour (m.barInk);
    g.drawText (title, juce::Rectangle<float> (box.getX() + px * 6, b.getY(), tw, th), juce::Justification::centredLeft, false);
}

void knob (juce::Graphics& g, juce::Rectangle<float> dial, float v, int steps, juce::Colour capFace, juce::Colour capHi,
           juce::Colour pointer, float modLo, float modHi, float modNow, const State& st, const Material& m, float px)
{
    const auto c = dial.getCentre();
    const float d = dial.getWidth();
    const float av = kA0 + (kA1 - kA0) * juce::jlimit (0.0f, 1.0f, v);
    const float ro = d * 0.47f;                  // the scale's outer edge
    const float rs = ro - d * 0.10f;             // the skirt
    const float rc = rs * 0.74f;                 // the cap
    const auto printCol = st.enabled ? m.print : m.print.withAlpha (0.4f);
    // the printed scale: ticks (one per setting of a switch), the 0 and 10 marks longer
    const int marks = steps > 1 && steps <= 12 ? steps - 1 : 10;
    for (int k = 0; k <= marks; ++k)
    {
        const float a = kA0 + (kA1 - kA0) * (float) k / (float) marks;
        const bool major = steps > 1 || k % 5 == 0;
        const float ri = ro - (major ? d * 0.07f : d * 0.045f);
        g.setColour (printCol);
        g.drawLine (c.x + std::cos (a) * ri, c.y + std::sin (a) * ri, c.x + std::cos (a) * ro, c.y + std::sin (a) * ro,
                    std::max (1.0f, d * (major ? 0.026f : 0.018f)));
    }
    // the modulation: its range as a band just inside the scale, where it is now a dot on the scale
    if (modLo >= 0.0f && modHi >= 0.0f)
    {
        const float m0 = kA0 + (kA1 - kA0) * modLo, m1 = kA0 + (kA1 - kA0) * modHi;
        auto p = arcPath (c, ro - d * 0.02f, std::min (m0, m1), std::max (m0, m1) + 0.001f);
        g.setColour (Theme::skin.accentMod.withAlpha (0.85f));
        g.strokePath (p, juce::PathStrokeType (std::max (1.5f, d * 0.035f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    if (modNow >= 0.0f)
    {
        const float an = kA0 + (kA1 - kA0) * modNow;
        g.setColour (Theme::skin.accentMod);
        g.fillEllipse (c.x + std::cos (an) * ro - px * 1.3f, c.y + std::sin (an) * ro - px * 1.3f, px * 2.6f, px * 2.6f);
    }
    // hover / focus: a ring in the host's colour round the skirt (feedback without changing the hardware)
    if (st.focus || st.hover || st.pressed)
    {
        g.setColour (Theme::skin.accentSel.withAlpha (st.focus || st.pressed ? 0.85f : 0.45f));
        g.drawEllipse (c.x - rs - px * 1.2f, c.y - rs - px * 1.2f, (rs + px * 1.2f) * 2, (rs + px * 1.2f) * 2, std::max (1.5f, px * 0.6f));
    }
    // the shadow it casts (light from the top left)
    for (int i = 4; i >= 1; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.10f));
        g.fillEllipse (c.x - rs + d * 0.012f * (float) i, c.y - rs + d * 0.02f * (float) i, rs * 2, rs * 2);
    }
    // the skirt: knurled, lit from the top
    juce::ColourGradient sg (m.skirt.brighter (0.6f), c.x, c.y - rs, m.skirt, c.x, c.y + rs, false);
    g.setGradientFill (sg);
    g.fillEllipse (c.x - rs, c.y - rs, rs * 2, rs * 2);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    for (int k = 0; k < 40; ++k)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) k / 40.0f + av;
        g.drawLine (c.x + std::cos (a) * rc * 1.04f, c.y + std::sin (a) * rc * 1.04f, c.x + std::cos (a) * rs * 0.97f, c.y + std::sin (a) * rs * 0.97f,
                    std::max (1.0f, d * 0.01f));
    }
    // the cap: a shallow dome, lit from the top left, a crisp edge
    const auto face = capFace.isTransparent() ? m.cap : capFace;
    const auto hi = capHi.isTransparent() ? m.capHi : capHi;
    juce::ColourGradient cg (hi, c.x - rc * 0.45f, c.y - rc * 0.55f, face.darker (0.55f), c.x + rc * 0.8f, c.y + rc * 0.9f, true);
    cg.addColour (0.45, face);
    g.setGradientFill (cg);
    g.fillEllipse (c.x - rc, c.y - rc, rc * 2, rc * 2);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (c.x - rc + 0.5f, c.y - rc + 0.5f, rc * 2 - 1.0f, rc * 2 - 1.0f, std::max (1.0f, d * 0.012f));
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawEllipse (c.x - rc, c.y - rc, rc * 2, rc * 2, std::max (1.0f, d * 0.014f));
    // the pointer: a printed line from near the middle to the skirt's edge
    const auto ptr = pointer.isTransparent() ? m.pointer : pointer;
    g.setColour (st.enabled ? ptr : ptr.withAlpha (0.4f));
    g.drawLine (c.x + std::cos (av) * rc * 0.22f, c.y + std::sin (av) * rc * 0.22f, c.x + std::cos (av) * rs * 0.95f, c.y + std::sin (av) * rs * 0.95f,
                std::max (2.0f, d * 0.055f));
}

void fader (juce::Graphics& g, juce::Rectangle<float> r, float v, juce::Colour capFace, juce::Colour capHi, juce::Colour pointer,
            float modNow, const State& st, const Material& m, float px)
{
    const float capH = px * 7.0f, capW = std::min (r.getWidth() * 0.55f, px * 11.0f);
    const float top = r.getY() + capH * 0.5f + px, bot = r.getBottom() - capH * 0.5f - px * 2;
    const float cx = r.getCentreX();
    g.setColour (st.enabled ? m.print : m.print.withAlpha (0.4f));
    for (int k = 0; k <= 10; ++k)
    {
        const float y = bot - (bot - top) * (float) k / 10.0f;
        const float len = k % 5 == 0 ? px * 3.2f : px * 2.0f;
        const float th = std::max (1.0f, px * (k % 5 == 0 ? 0.6f : 0.4f));
        g.fillRect (cx - capW * 0.5f - px * 1.2f - len, y - th * 0.5f, len, th);
        g.fillRect (cx + capW * 0.5f + px * 1.2f, y - th * 0.5f, len, th);
        if (k % 5 == 0 && r.getWidth() > capW + px * 16)
        {
            g.setFont (legend (px * 5.2f));
            g.drawText (juce::String (k), juce::Rectangle<float> (cx - capW * 0.5f - px * 12.5f, y - px * 3.0f, px * 6.5f, px * 6.0f), juce::Justification::centredRight);
        }
    }
    // the slot: sunk into the panel
    const auto slot = juce::Rectangle<float> (cx - px * 1.4f, top - px, px * 2.8f, bot - top + px * 2);
    g.setColour (C (0xff050506));
    g.fillRoundedRectangle (slot, px * 1.4f);
    g.setColour (juce::Colours::white.withAlpha (m.darkFace() ? 0.08f : 0.45f));
    g.drawLine (slot.getX(), slot.getBottom() + px * 0.4f, slot.getRight(), slot.getBottom() + px * 0.4f, std::max (1.0f, px * 0.3f));
    if (modNow >= 0.0f)
    {
        g.setColour (Theme::skin.accentMod);
        g.fillEllipse (cx + capW * 0.5f + px * 5.0f, bot - (bot - top) * modNow - px, px * 2, px * 2);
    }
    // the cap: a ridged block lit from the top, its line across
    const float y = bot - (bot - top) * juce::jlimit (0.0f, 1.0f, v);
    const juce::Rectangle<float> cap (cx - capW * 0.5f, y - capH * 0.5f, capW, capH);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (cap.translated (px * 0.3f, px * 1.0f), px);
    const auto face = capFace.isTransparent() ? m.faderCap : capFace;
    const auto hi = capHi.isTransparent() ? face.brighter (0.6f) : capHi;
    g.setGradientFill (juce::ColourGradient (hi, cap.getX(), cap.getY(), face.darker (0.3f), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, px);
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    for (float yy : { cap.getY() + capH * 0.25f, cap.getBottom() - capH * 0.25f })
        g.fillRect (cap.getX() + px * 1.2f, yy, cap.getWidth() - px * 2.4f, std::max (1.0f, px * 0.3f));
    g.setColour (pointer.isTransparent() ? m.faderLine : pointer);
    g.fillRect (cap.getX() + px * 0.8f, cap.getCentreY() - px * 0.45f, cap.getWidth() - px * 1.6f, px * 0.9f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawRoundedRectangle (cap, px, std::max (1.0f, px * 0.3f));
    if (st.focus || st.hover || st.pressed)
    {
        g.setColour (Theme::skin.accentSel.withAlpha (st.focus || st.pressed ? 0.85f : 0.45f));
        g.drawRoundedRectangle (cap.expanded (px * 1.2f), px * 1.6f, std::max (1.5f, px * 0.5f));
    }
}

void lever (juce::Graphics& g, juce::Rectangle<float> body, int positions, int sel, const State& st, const Material& m, float px)
{
    // a toggle in a chromed bushing: the bat points at the setting chosen
    const auto plate = body.reduced (px * 0.2f);
    g.setColour (C (0xff0a0a0b));
    g.fillRoundedRectangle (plate, plate.getWidth() * 0.5f);
    g.setColour (juce::Colours::white.withAlpha (m.darkFace() ? 0.10f : 0.4f));
    g.drawRoundedRectangle (plate.translated (0, px * 0.4f), plate.getWidth() * 0.5f, std::max (1.0f, px * 0.3f));
    const int n = std::max (2, positions);
    const float t = n == 1 ? 0.5f : (float) juce::jlimit (0, n - 1, sel) / (float) (n - 1);
    const float knobD = plate.getWidth() * 0.9f;
    const float y = plate.getY() + knobD * 0.5f + (plate.getHeight() - knobD) * t;
    const juce::Rectangle<float> bat (plate.getCentreX() - knobD * 0.5f, y - knobD * 0.5f, knobD, knobD);
    g.setGradientFill (juce::ColourGradient (C (0xfff4f5f6), bat.getX(), bat.getY(), C (0xff6e7177), bat.getRight(), bat.getBottom(), false));
    g.fillEllipse (bat);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (bat, std::max (1.0f, px * 0.3f));
    if (st.focus || st.hover)
    {
        g.setColour (Theme::skin.accentSel.withAlpha (st.focus ? 0.85f : 0.45f));
        g.drawRoundedRectangle (plate.expanded (px), plate.getWidth() * 0.5f + px, std::max (1.5f, px * 0.5f));
    }
}

void key (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, bool on, const State& st, const Material& m, float px)
{
    // a moulded key: its face lit from above, an LED in its top left that lights when on
    const auto base = m.darkFace() ? C (0xff3a3b40) : C (0xfff6f2e8);
    const auto edge = m.darkFace() ? C (0xff0a0a0b) : m.rim;
    const float rad = px * 1.2f;
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0, px * 0.7f), rad);
    const auto top = st.pressed ? base.darker (0.15f) : st.hover ? base.brighter (0.06f) : base;
    g.setGradientFill (juce::ColourGradient (top.brighter (0.10f), 0, r.getY(), top.darker (0.12f), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setColour (on ? m.led : edge);
    g.drawRoundedRectangle (r.reduced (0.5f), rad, std::max (1.0f, px * (on ? 0.6f : 0.35f)));
    const float ld = std::min (px * 2.6f, r.getHeight() * 0.3f);
    const juce::Rectangle<float> led (r.getX() + px * 1.6f, r.getCentreY() - ld * 0.5f, ld, ld);
    if (on)
    {
        g.setColour (m.led.withAlpha (0.35f));
        g.fillEllipse (led.expanded (ld * 0.6f));
    }
    g.setColour (on ? m.led : C (0xff3a2a24));
    g.fillEllipse (led);
    const auto ink = m.darkFace() ? m.ink : C (0xff15130f);
    legendText (g, text, r.withTrimmedLeft (led.getRight() - r.getX() + px).reduced (px, 0), st.enabled ? ink : ink.withAlpha (0.4f),
                std::min (px * 8.0f, r.getHeight() * 0.62f), juce::Justification::centred);
    if (st.focus)
    {
        g.setColour (Theme::skin.accentSel);
        g.drawRoundedRectangle (r.expanded (px), rad + px, std::max (1.5f, px * 0.5f));
    }
}

void legendText (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> area, juce::Colour col, float h, juce::Justification j)
{
    if (s.isEmpty() || area.isEmpty()) return;
    auto f = legend (h);
    const float w = juce::GlyphArrangement::getStringWidth (f, s);
    if (w > area.getWidth()) f = legend (std::max (h * 0.7f, h * area.getWidth() / w));
    g.setFont (f);
    g.setColour (col);
    g.drawFittedText (s, area.toNearestInt(), j, 1, 0.75f);   // (one line: the caller has already split long names)
}

void valueText (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> area, juce::Colour col, float h)
{
    if (s.isEmpty() || area.isEmpty()) return;
    auto f = value (h);
    const float w = juce::GlyphArrangement::getStringWidth (f, s);
    if (w > area.getWidth()) f = value (std::max (h * 0.65f, h * area.getWidth() / w));
    g.setFont (f);
    g.setColour (col);
    g.drawText (s, area, juce::Justification::centred, false);
}
} // namespace paint
} // namespace prv::ui::heritage
