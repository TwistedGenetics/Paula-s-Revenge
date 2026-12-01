// Paula's Revenge - the modern component gallery (see ModernGallery.h)
#include "ModernGallery.h"
#include <cmath>

namespace prv::ui::modern
{
namespace
{
    // the palette as the component sheet lists it, per skin
    std::vector<std::pair<juce::String, juce::Colour>> paletteOf (const Tokens& t)
    {
        if (! t.polar())
            return { { "Window", t.window }, { "Plate", t.plate }, { "Button", t.keyMid }, { "Edge", t.edge },
                     { "Text", t.text }, { "Muted", t.muted }, { "Screen", t.screen }, { "Screen top", t.screenTop },
                     { "Grid", t.grid }, { "Track", t.track }, { "Colour A", t.accent }, { "Colour B", t.second },
                     { "Hot / rec", t.hot }, { "Amber", t.amber }, { "Dim", t.dim }, { "Bezel", t.bezel } };
        return { { "Window", t.window }, { "Plate", t.plate }, { "Plate top", t.plateTop }, { "Edge", t.edge },
                 { "Text", t.text }, { "Muted", t.muted }, { "Screen", t.screen }, { "Key top", t.keyTop },
                 { "Key bottom", t.keyFoot }, { "Grid", t.grid }, { "Cyan", t.accent }, { "Lit blue", t.second },
                 { "Hot / rec", t.hot }, { "Amber", t.amber }, { "Dim", t.dim }, { "Rim light", t.rim } };
    }
    juce::String hex (juce::Colour c) { return "#" + c.toDisplayString (false).toLowerCase(); }
}

// ------------------------------------------------------------------ the sheet
struct GallerySheet::Half : public juce::Component
{
    Look look; Tokens t;
    Plate knobsPlate, keysPlate, palettePlate, tracksPlate;
    Knob knobs[5];
    HSlider sep;
    Key keys[5];
    NumberBox bpm;
    Dropdown model;
    Led ledOn, ledOff;
    explicit Half (Look l) : look (l), t (Tokens::make (l, 1.0f))
    {
        knobsPlate.title = "Knobs & sliders"; keysPlate.title = "Keys, boxes, LEDs"; palettePlate.title = "Palette"; tracksPlate.title = "Track colours 1-8";
        for (auto* p : { &knobsPlate, &keysPlate, &palettePlate, &tracksPlate }) addAndMakeVisible (*p);
        const char* names[] = { "Volume", "Pan", "Cutoff", "Reso", "Drive" };
        const float vals[] = { 0.78f, 0.52f, 0.70f, 0.30f, 0.10f };
        for (int i = 0; i < 5; ++i) { knobs[i].name = names[i]; knobs[i].value = vals[i]; addAndMakeVisible (knobs[i]); }
        knobs[2].modFrom = 0.70f; knobs[2].modTo = 0.95f; knobs[2].modLive = 0.92f;
        sep.value = 0.35f; addAndMakeVisible (sep);
        const char* kt[] = { "OFF", "ON", "ON \xc2\xb7 B", "\xe2\x97\x8f REC", "DISABLED" };
        for (int i = 0; i < 5; ++i) { keys[i].text = juce::String::fromUTF8 (kt[i]); addAndMakeVisible (keys[i]); }
        keys[1].on = true; keys[2].on = true; keys[2].kind = KeyKind::Secondary; keys[3].on = true; keys[3].kind = KeyKind::Record;
        keys[4].setEnabled (false);
        bpm.label = "BPM"; bpm.value = "174"; addAndMakeVisible (bpm);
        model.text = "Paula A1200"; addAndMakeVisible (model);
        ledOn.on = true; ledOn.text = "ON"; ledOff.text = "OFF"; addAndMakeVisible (ledOn); addAndMakeVisible (ledOff);
        applyLook (*this, look, 1.0f);
    }
    void resized() override
    {
        // geometry measured from the component sheet (2880 x 1880 = 1440 x 940 at 2x; each half 720 wide)
        const int ox = look == Look::Polar ? 25 : 25, pw = 670;
        knobsPlate.setBounds (ox, 79, pw, 214);
        keysPlate.setBounds (ox, 307, pw, 141);
        palettePlate.setBounds (ox, 461, pw, 206);
        tracksPlate.setBounds (ox, 681, pw, 104);
        const int cx[] = { 93, 226, 359, 492, 626 };
        for (int i = 0; i < 5; ++i) knobs[i].setBounds (cx[i] - 50, 118, 100, 116);
        sep.setBounds (84, 248, 528, 24);
        const int kx[] = { 39, 139, 239, 347, 455 }, kw[] = { 91, 91, 100, 100, 140 };
        for (int i = 0; i < 5; ++i) keys[i].setBounds (kx[i], 348, kw[i], 38);
        bpm.labelWidth = 46; bpm.setBounds (42, 396, 184, 38);
        model.setBounds (235, 396, 169, 38);
        ledOn.setBounds (418, 396, 70, 38); ledOff.setBounds (478, 396, 80, 38);
    }
    void paint (juce::Graphics& g) override
    {
        paint::window (g, getLocalBounds().toFloat(), t);
        // the title: the skin's name in its own type, then its description
        const juce::String name = look == Look::Polar ? "POLAR" : "MUTATOR";
        const auto f = t.polar() ? t.label (46).withExtraKerningFactor (0.06f) : t.label (44);
        juce::GlyphArrangement ga; ga.addLineOfText (f, name, 25, 58);
        juce::Path p; ga.createPath (p);
        paint::glowFill (g, p, t.accent, 4, 0.3f);
        juce::ColourGradient gr = t.polar() ? juce::ColourGradient (juce::Colour (0xff7fe2ff), 0, p.getBounds().getY(), juce::Colour (0xff1d9be0), 0, p.getBounds().getBottom(), false)
                                            : juce::ColourGradient (t.accent, p.getBounds().getX(), 0, t.second, p.getBounds().getRight(), 0, false);
        g.setGradientFill (gr); g.fillPath (p);
        const juce::String sub = t.polar() ? juce::String::fromUTF8 ("Gunmetal slate \xc2\xb7 embossed keys \xc2\xb7 cyan glow \xc2\xb7 Barlow Condensed")
                                           : juce::String::fromUTF8 ("Matte black \xc2\xb7 navy screens \xc2\xb7 Montserrat \xc2\xb7 colour A \xe2\x96\xb8 B");
        paint::text (g, sub, { p.getBounds().getRight() + 14, 36, 540, 30 }, t.labelLight (t.polar() ? 21 : 17), t.muted, juce::Justification::centredLeft);
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        // SEP and its value; the palette swatches; the track colour tiles (drawn by the painters from the tokens)
        paint::text (g, t.caps ("SEP"), { 40, 248, 44, 24 }, t.label (t.polar() ? 21 : 15), t.fieldLabel, juce::Justification::centredLeft);
        paint::text (g, "35%", { 602, 246, 80, 28 }, t.mono (22), t.text, juce::Justification::centredRight);
        auto pal = paletteOf (t);
        for (int i = 0; i < (int) pal.size(); ++i)
        {
            const float x = 39.0f + 163.0f * (float) (i % 4), y = 513.0f + 41.0f * (float) (i / 4);
            juce::Rectangle<float> sw (x, y - 11, 30, 22);
            g.setColour (pal[(size_t) i].second); g.fillRoundedRectangle (sw, t.polar() ? 2.0f : 4.0f);
            g.setColour (juce::Colours::white.withAlpha (0.18f)); g.drawRoundedRectangle (sw, t.polar() ? 2.0f : 4.0f, 1.0f);
            paint::text (g, pal[(size_t) i].first, { x + 38, y - 18, 124, 20 }, t.polar() ? t.label (19.5f) : t.label (15.5f), t.text, juce::Justification::centredLeft);
            paint::text (g, hex (pal[(size_t) i].second), { x + 38, y + 1, 124, 17 }, t.mono (13.5f), t.muted, juce::Justification::centredLeft);
        }
        for (int i = 0; i < 8; ++i)
        {
            juce::Rectangle<float> tile (39.0f + 80.5f * (float) i, 718, 73, 52);
            paint::well (g, tile, t, true);
            auto bar = tile.withY (tile.getBottom() - 3).withHeight (3).reduced (2, 0);
            juce::Path bp; bp.addRectangle (bar);
            paint::glowFill (g, bp, t.trackColour[i], 3, 0.6f);
            g.setColour (t.trackColour[i]); g.fillRect (bar);
            paint::text (g, juce::String (i + 1), tile.withHeight (30).translated (0, 2), t.polar() ? t.label (25) : t.label (20), t.trackColour[i], juce::Justification::centred);
            paint::text (g, hex (t.trackColour[i]).substring (1), tile.withTrimmedTop (28).withTrimmedBottom (6), t.mono (13), juce::Colours::white, juce::Justification::centred);   // (brighter: item 4)
        }
    }
};

GallerySheet::GallerySheet()
{
    for (auto l : { Look::Mutator, Look::Polar }) { halves.push_back (std::make_unique<Half> (l)); addAndMakeVisible (*halves.back()); }
}
GallerySheet::~GallerySheet() = default;
void GallerySheet::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff0d0d0d)); }
void GallerySheet::resized()
{
    halves[0]->setBounds (0, 0, getWidth() / 2, getHeight());
    halves[1]->setBounds (getWidth() / 2, 0, getWidth() - getWidth() / 2, getHeight());
}

// ------------------------------------------------------------------ every state
struct GalleryStates::Half : public juce::Component
{
    Look look; Tokens t;
    std::vector<std::unique_ptr<juce::Component>> owned;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> captions;
    template <typename C> C& add (juce::Rectangle<int> r)
    {
        auto c = std::make_unique<C>(); auto& ref = *c;
        addAndMakeVisible (ref); ref.setBounds (r); owned.push_back (std::move (c)); return ref;
    }
    void caption (const juce::String& s, juce::Rectangle<int> r) { captions.push_back ({ s, r }); }
    explicit Half (Look l) : look (l), t (Tokens::make (l, 1.0f))
    {
        const int ox = 25, pw = 670;
        int y = 70;
        // 1. knobs: states, kinds and sizes
        auto& p1 = add<Plate> ({ ox, y, pw, 330 }); p1.title = "Knobs: states and kinds";
        const char* kn[] = { "Normal", "Hover", "Focus", "Turning", "Disabled", "Bipolar", "Stepped", "Mod" };
        for (int i = 0; i < 8; ++i)
        {
            auto& k = add<Knob> ({ ox + 12 + i * 81, y + 52, 80, 102 }); k.name = kn[i]; k.value = 0.62f;
            if (i == 1) k.forceState (1, 0, 0);
            if (i == 2) k.forceState (0, 1, 0);
            if (i == 3) k.forceState (1, 1, 1);
            if (i == 4) k.setEnabled (false);
            if (i == 5) { k.bipolar = true; k.value = 0.30f; }
            if (i == 6) { k.steps = 8; k.value = 4.0f / 7.0f; }
            if (i == 7) { k.modFrom = 0.45f; k.modTo = 0.85f; k.modLive = 0.74f; k.value = 0.45f; }
        }
        // sizes: small, medium, large, with their values shown
        const int sz[] = { 44, 64, 96 };
        int x = ox + 40;
        for (int i = 0; i < 3; ++i)
        {
            auto& k = add<Knob> ({ x, y + 168 + (96 - sz[i]) / 2, sz[i] + 20, sz[i] + 42 }); k.value = 0.55f; k.showValue = true;
            k.name = i == 0 ? "Small" : i == 1 ? "Medium" : "Large";
            x += sz[i] + 70;
        }
        caption ("Sizes: 44 / 64 / 96 px", { ox + 430, y + 210, 230, 40 });
        y += 346;
        // 2. keys: kinds x states
        auto& p2 = add<Plate> ({ ox, y, pw, 250 }); p2.title = "Keys: on, on-B, rec x states";
        const char* st[] = { "Normal", "Hover", "Focus", "Pressed" };
        for (int row = 0; row < 4; ++row)
        {
            caption (st[row], { ox + 16, y + 50 + row * 46, 80, 36 });
            const char* kt[] = { "OFF", "ON", "ON \xc2\xb7 B", "\xe2\x97\x8f REC", "DISABLED" };
            for (int col = 0; col < 5; ++col)
            {
                auto& k = add<Key> ({ ox + 100 + col * 112, y + 50 + row * 46, 104, 36 });
                k.text = juce::String::fromUTF8 (kt[col]);
                k.on = col >= 1 && col <= 3;
                k.kind = col == 2 ? KeyKind::Secondary : col == 3 ? KeyKind::Record : KeyKind::Normal;
                if (col == 4) k.setEnabled (false);
                k.forceState (row == 1 ? 1 : 0, row == 2 ? 1 : 0, row == 3 ? 1 : 0);
            }
        }
        y += 266;
        // 3. sliders and faders with meters
        auto& p3 = add<Plate> ({ ox, y, pw, 330 }); p3.title = "Sliders, faders, meters";
        const char* ss[] = { "Normal", "Hover", "Dragging", "Disabled", "Modulated" };
        for (int i = 0; i < 5; ++i)
        {
            caption (ss[i], { ox + 16, y + 48 + i * 30, 90, 26 });
            auto& s = add<HSlider> ({ ox + 100, y + 48 + i * 30, 250, 26 }); s.value = 0.35f + 0.1f * (float) i;
            if (i == 1) s.forceState (1, 0, 0);
            if (i == 2) s.forceState (1, 1, 1);
            if (i == 3) s.setEnabled (false);
            if (i == 4) { s.modFrom = 0.4f; s.modTo = 0.8f; }
        }
        const char* fs[] = { "Normal", "Hover", "Moving", "Disabled" };
        for (int i = 0; i < 4; ++i)
        {
            auto& f = add<Fader> ({ ox + 360 + i * 74 + (i > 0 ? 26 : 0), y + 46, i == 0 ? 90 : 44, 230 }); f.value = 0.55f + 0.1f * (float) i; f.showScale = i == 0;
            if (i == 1) f.forceState (1, 0, 0);
            if (i == 2) f.forceState (1, 1, 1);
            if (i == 3) f.setEnabled (false);
            auto& m = add<Meter> ({ ox + 360 + i * 74 + (i > 0 ? 26 : 0) + (i == 0 ? 86 : 42), y + 56, 8, 210 }); m.level = 0.45f + 0.15f * (float) i; m.peak = m.level + 0.12f;
            m.colour = t.trackColour[i];
            caption (fs[i], { ox + 360 + i * 74 + (i > 0 ? 22 : 30), y + 280, 70, 22 });
        }
        auto& lm = add<Meter> ({ ox + 100, y + 210, 250, 12 }); lm.level = 0.62f; lm.peak = 0.71f;
        auto& rm = add<Meter> ({ ox + 100, y + 230, 250, 12 }); rm.level = 0.85f; rm.peak = 0.93f;
        caption ("L / R (segmented, peak hold, amber and hot ends)", { ox + 16, y + 250, 340, 22 });
        y += 346;
        // 4. tabs, boxes, dropdowns, LEDs, displays
        auto& p4 = add<Plate> ({ ox, y, pw, 330 }); p4.title = "Tabs, boxes, LEDs, displays";
        const char* tabs[] = { "FOLLOW", "SPECTRUM", "PANELS", "FX2" };
        for (int i = 0; i < 4; ++i)
        {
            auto& tb = add<Tab> ({ ox + 16 + i * 130, y + 48, 124, 36 }); tb.text = tabs[i]; tb.on = i < 2;
            if (i == 2) tb.forceState (1, 0, 0);
            if (i == 3) tb.forceState (0, 1, 0);
        }
        auto& nb = add<NumberBox> ({ ox + 16, y + 96, 210, 36 }); nb.label = "BPM"; nb.value = "174"; nb.labelWidth = 46;
        auto& nbf = add<NumberBox> ({ ox + 236, y + 96, 210, 36 }); nbf.label = "SPD"; nbf.value = "6"; nbf.labelWidth = 46; nbf.forceState (0, 1, 0);
        auto& nbd = add<NumberBox> ({ ox + 456, y + 96, 200, 36 }); nbd.label = "OCT"; nbd.value = "3"; nbd.labelWidth = 46; nbd.setEnabled (false);
        auto& dd = add<Dropdown> ({ ox + 16, y + 142, 200, 36 }); dd.text = "Paula A1200";
        auto& ddf = add<Dropdown> ({ ox + 226, y + 142, 200, 36 }); ddf.text = "Akai S950"; ddf.forceState (0, 1, 0);
        auto& ddd = add<Dropdown> ({ ox + 436, y + 142, 200, 36 }); ddd.text = "Clean"; ddd.setEnabled (false);
        for (int i = 0; i < 8; ++i) { auto& l = add<Led> ({ ox + 16 + i * 40, y + 188, 30, 24 }); l.on = i % 2 == 0 || i == 7; l.colour = t.trackColour[i]; }
        auto& lon = add<Led> ({ ox + 350, y + 188, 70, 24 }); lon.on = true; lon.text = "ON";
        auto& lof = add<Led> ({ ox + 420, y + 188, 80, 24 }); lof.text = "OFF";
        auto& lrec = add<Led> ({ ox + 500, y + 188, 90, 24 }); lrec.on = true; lrec.text = "REC"; lrec.colour = t.hot;
        auto& sp = add<Spectrum> ({ ox + 16, y + 222, 320, 92 });
        auto& wf = add<Waveform> ({ ox + 346, y + 222, 308, 92 }); wf.caption = "44100 HZ";
        // (test signals for the displays, generated here: a falling spectrum with peaks, a decaying break hit)
        for (int i = 0; i < 40; ++i) { const float b = 0.85f * std::exp (-(float) i / 26.0f) * (0.75f + 0.25f * std::sin ((float) i * 1.7f)); sp.bars.push_back (b); sp.peaks.push_back (std::min (1.0f, b + 0.06f)); }
        for (int i = 0; i < 300; ++i) wf.samples.push_back (std::sin ((float) i * 0.9f) * std::exp (-(float) (i % 75) / 25.0f) * 0.9f);
        applyLook (*this, look, 1.0f);
    }
    void paint (juce::Graphics& g) override
    {
        paint::window (g, getLocalBounds().toFloat(), t);
        paint::text (g, look == Look::Polar ? "POLAR - STATES" : "MUTATOR - states", { 25, 18, 600, 40 }, t.label (28), t.accent, juce::Justification::centredLeft);
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        for (auto& [s, r] : captions)
            paint::text (g, t.caps (s), r.toFloat(), t.polar() ? t.label (17) : t.labelLight (13), t.muted, juce::Justification::centredLeft);
    }
};

GalleryStates::GalleryStates()
{
    for (auto l : { Look::Mutator, Look::Polar }) { halves.push_back (std::make_unique<Half> (l)); addAndMakeVisible (*halves.back()); }
}
GalleryStates::~GalleryStates() = default;
void GalleryStates::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff0d0d0d)); }
void GalleryStates::resized()
{
    halves[0]->setBounds (0, 0, getWidth() / 2, getHeight());
    halves[1]->setBounds (getWidth() / 2, 0, getWidth() - getWidth() / 2, getHeight());
}
} // namespace prv::ui::modern
