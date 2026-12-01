// Paula's Revenge - the modern main-window layout policy and its rendered proposal (see ModernMainPreview.h)
#include "ModernMainPreview.h"
#include <cmath>
#include <complex>
#include <functional>
#include <tuple>

namespace prv::ui::modern
{
RowFit fitRow (const std::vector<RowItem>& items, float available, float scale, float gap, float overflowWidth)
{
    RowFit fit;
    std::vector<bool> keep (items.size(), true);
    auto width = [&]
    {
        float w = 0; int n = 0; bool over = false;
        for (size_t i = 0; i < items.size(); ++i) if (keep[i]) { w += items[i].width * scale; ++n; } else over = true;
        if (over) { w += overflowWidth * scale; ++n; }
        return w + gap * (float) std::max (0, n - 1);
    };
    while (width() > available)
    {
        int worst = -1;
        for (size_t i = 0; i < items.size(); ++i)
            if (keep[i] && (worst < 0 || items[i].priority < items[(size_t) worst].priority)) worst = (int) i;
        if (worst < 0 || items[(size_t) worst].priority >= 100) break;   // (priority 100: never moved)
        keep[(size_t) worst] = false;
    }
    for (size_t i = 0; i < items.size(); ++i) (keep[i] ? fit.shown : fit.overflow).push_back ((int) i);
    return fit;
}

// a track header: a key face, an LED in the track's colour, the name, AUTO and its bar, a colour line at its foot
struct TrackHead : public ModernComponent
{
    int index = 0; float amount = 0.4f;
    TrackHead() { setWantsKeyboardFocus (false); }
    void paint (juce::Graphics& g) override
    {
        const auto& t = tokens; auto S = [&] (float v) { return t.s (v); };
        auto h = getLocalBounds().toFloat();
        const auto col = t.trackColour[index % 8];
        paint::key (g, h, t, {}, false, KeyKind::Normal, state());
        auto foot = h.withY (h.getBottom() - S (3)).withHeight (S (3)).reduced (S (4), 0);
        juce::Path fp; fp.addRectangle (foot); paint::glowFill (g, fp, col, S (3), 0.5f);
        g.setColour (col); g.fillRect (foot);
        paint::led (g, { h.getX() + S (16), h.getY() + S (17) }, S (11), t, true, col, 0.5f);
        paint::text (g, t.caps ("Track " + juce::String (index + 1)), juce::Rectangle<float> (h.getX() + S (28), h.getY() + S (4), h.getWidth() - S (100), S (26)),
                     t.polar() ? t.label (24) : t.label (18.5f), t.text, juce::Justification::centredLeft);
        paint::text (g, "AUTO", juce::Rectangle<float> (h.getX() + S (12), h.getY() + S (32), S (50), S (16)), t.polar() ? t.label (15) : t.label (11.5f), t.muted, juce::Justification::centredLeft);
        auto bar = juce::Rectangle<float> (h.getX() + S (66), h.getY() + S (38), h.getWidth() - S (78), S (4));
        g.setColour (t.track); g.fillRoundedRectangle (bar, S (2));
        juce::Path ap; ap.addRoundedRectangle (bar.withWidth (bar.getWidth() * amount), S (2));
        paint::glowFill (g, ap, col, S (2), 0.4f); g.setColour (col); g.fillPath (ap);
    }
};

// a click-through layer that paints with a function (keeps drawing order with the components around it)
struct PaintLayer : public juce::Component
{
    std::function<void (juce::Graphics&)> fn;
    PaintLayer() { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override { if (fn) fn (g); }
};

// what the preview draws itself (lists, pattern, read-outs), placed by resized()
struct MainPreview::Regions
{
    juce::Rectangle<float> title, songBox, cpu, seqList, insList, pattern, patternHead, spectrumArea;
    juce::Rectangle<float> sepText, volText, status, blockOf;
    std::vector<juce::Rectangle<float>> trackHeads;
    int listRowsSeq = 3, listRowsIns = 2;
    std::vector<float> bars, peaks;
};

template <typename C> C& MainPreview::make()
{
    auto c = std::make_unique<C>(); auto& r = *c;
    addAndMakeVisible (r); kids.push_back (std::move (c));
    return r;
}
void MainPreview::clearKids() { kids.clear(); }

MainPreview::MainPreview (Look l) : look (l), t (Tokens::make (l, 1.0f)), reg (std::make_unique<Regions>())
{
    // the spectrum: a real analysis (a 4096-point DFT, Hann window, 40 log bands from 40 Hz to 18 kHz) of a test
    // signal made here - a decaying kick, a noise snare and a reese-like detuned saw pair at 48 kHz
    const int N = 4096; const double sr = 48000;
    std::vector<double> x ((size_t) N);
    uint32_t rng = 9;
    for (int i = 0; i < N; ++i)
    {
        const double tt = i / sr;
        double v = std::sin (2 * juce::MathConstants<double>::pi * 55 * tt * (1 + 2 * std::exp (-tt * 30))) * std::exp (-tt * 8) * 0.8;
        rng = rng * 1664525u + 1013904223u;
        v += ((double) (rng >> 8) / 8388608.0 - 1.0) * 0.25 * std::exp (-std::fmod (tt, 0.0425) * 40);
        for (double f : { 110.0, 110.6 }) v += 0.2 * (2.0 * std::fmod (f * tt, 1.0) - 1.0);
        x[(size_t) i] = v * (0.5 - 0.5 * std::cos (2 * juce::MathConstants<double>::pi * i / (N - 1)));
    }
    const int bands = 48;
    for (int b = 0; b < bands; ++b)
    {
        const double f0 = 40 * std::pow (18000.0 / 40, (double) b / bands), f1 = 40 * std::pow (18000.0 / 40, (double) (b + 1) / bands);
        double e = 0; int n = 0;
        for (int k = std::max (1, (int) (f0 * N / sr)); k <= std::max ((int) (f0 * N / sr) + 1, (int) (f1 * N / sr)); ++k)
        {
            std::complex<double> acc = 0;
            for (int i = 0; i < N; i += 1) acc += x[(size_t) i] * std::polar (1.0, -2 * juce::MathConstants<double>::pi * k * i / N);
            e += std::norm (acc); ++n;
        }
        const double db = 10 * std::log10 (e / std::max (1, n) + 1e-12);
        const float v = (float) juce::jlimit (0.04, 1.0, (db - 10) / 60.0);
        reg->bars.push_back (v); reg->peaks.push_back (std::min (1.0f, v + 0.05f));
    }
}
MainPreview::~MainPreview() = default;

void MainPreview::layoutRow (const std::vector<RowItem>& items, juce::Rectangle<float> area, float gap, bool tabs)
{
    const auto fit = fitRow (items, area.getWidth(), scale, gap, 92);
    float x = area.getX();
    for (int i : fit.shown)
    {
        const auto& it = items[(size_t) i];
        const float w = it.width * scale;
        if (it.text.isNotEmpty())
        {
            Key* k = tabs ? &make<Tab>() : &make<Key>();
            k->text = it.text; k->on = it.on; k->kind = it.kind;
            k->setBounds (juce::Rectangle<float> (x, area.getY(), w, area.getHeight()).toNearestInt());
        }
        x += w + gap;
    }
    if (! fit.overflow.empty())
    {
        auto& more = make<Key>(); more.text = juce::String::fromUTF8 ("MORE \xe2\x96\xbe"); more.toggle = false;
        more.setBounds (juce::Rectangle<float> (x, area.getY(), 92 * scale, area.getHeight()).toNearestInt());
    }
}

void MainPreview::resized()
{
    clearKids();
    const float W = (float) getWidth(), H = (float) getHeight();
    scale = juce::jlimit (0.9f, 3.0f, std::min (W / 1440.0f, H / 940.0f));
    t = Tokens::make (look, scale);
    auto S = [this] (float v) { return v * scale; };
    const float M = S (8), gap = S (7);

    // ---- vertical bands (the concept's, scaled); extra height goes to the pattern and the lists
    auto& r = *reg;
    r.title = { 0, 0, W, S (52) };
    juce::Rectangle<float> fileRow (M, S (60), W - 2 * M, S (40));
    juce::Rectangle<float> transport (M, S (109), W - 2 * M, S (38));
    juce::Rectangle<float> viewRow (M, H - S (10) - S (42), W - 2 * M, S (42));
    juce::Rectangle<float> sepRow (M, viewRow.getY() - S (14) - S (30), W - 2 * M, S (30));
    juce::Rectangle<float> outRow (M, sepRow.getY() - S (12) - S (40), W - 2 * M, S (40));
    const float mainTop = S (158), mainBottom = outRow.getY() - S (16);

    // ---- title: wordmark left, the song centred with its unsaved dot, CPU and HELP right
    r.songBox = juce::Rectangle<float> (S (300), S (34)).withCentre ({ W * 0.5f, S (26) });
    auto& help = make<Key>(); help.text = "?"; help.toggle = false;
    help.setBounds (juce::Rectangle<float> (W - M - S (38), S (8), S (38), S (36)).toNearestInt());
    r.cpu = { W - M - S (38) - S (120), S (8), S (110), S (36) };

    // ---- file row (D1: the input options join it; SAVE MOD / RENDER WAV / EXPORT SAMPLES overflow first)
    {
        auto row = fileRow;
        auto& zin = make<Key>(); zin.text = "A+"; zin.toggle = false; zin.setBounds (row.removeFromRight (S (50)).toNearestInt()); row.removeFromRight (S (8));
        auto& zout = make<Key>(); zout.text = juce::String::fromUTF8 ("A\xe2\x88\x92"); zout.toggle = false; zout.setBounds (row.removeFromRight (S (50)).toNearestInt());
        row.removeFromRight (S (24));
        layoutRow ({ { juce::String::fromUTF8 ("\xe2\x98\xb0"), 43, 100 }, { "NEW", 64, 90 }, { "LOAD", 70, 90 }, { "SAVE", 68, 90 }, { "SAVE AS", 92, 80 },
                     { "UNDO", 74, 85 }, { "REDO", 70, 85 }, { "SAVE MOD", 111, 20 }, { "RENDER WAV", 136, 30 }, { "EXPORT SAMPLES", 171, 10 },
                     { "", 14, 100 }, { "FULL VEL", 96, 40 }, { "NOTE-OFFS", 112, 50, true }, { "CAPTURE", 96, 45 } }, row, gap);
    }
    // ---- transport row: play keys, the four value boxes, MIXER, TRK (the track the cursor is on: every track reachable)
    {
        auto row = transport;
        auto& trk = make<NumberBox>(); trk.label = "TRK"; trk.value = "4"; trk.labelWidth = S (48);
        trk.setBounds (row.removeFromRight (S (196)).toNearestInt()); row.removeFromRight (gap * 2);
        auto& mix = make<Key>(); mix.text = "MIXER"; mix.setBounds (row.removeFromRight (S (92)).toNearestInt());
        const std::pair<const char*, int> play[] = { { "\xe2\x96\xb8 SONG", 86 }, { "\xe2\x96\xb8 BLOCK", 96 }, { "\xe2\x96\xaa STOP", 81 }, { "\xe2\x97\x8f EDIT", 77 }, { "LOOP", 71 } };
        for (int i = 0; i < 5; ++i)
        {
            auto& k = make<Key>(); k.text = juce::String::fromUTF8 (play[i].first);
            k.on = i == 0 || i == 3 || i == 4; k.kind = i == 3 ? KeyKind::Record : i == 4 ? KeyKind::Secondary : KeyKind::Normal;
            k.setBounds (row.removeFromLeft (S ((float) play[i].second)).toNearestInt()); row.removeFromLeft (gap);
        }
        row.removeFromLeft (S (16));
        const std::tuple<const char*, const char*, float, float> boxes[] = { { "BPM", "174", 52, 214 }, { "SPD", "6", 50, 182 }, { "OCT", "3", 50, 182 }, { "STEP", "1", 58, 190 } };
        for (auto& [l, v, lw, w] : boxes)
        {
            if (row.getWidth() < S (w)) break;
            auto& nb = make<NumberBox>(); nb.label = l; nb.value = v; nb.labelWidth = S (lw);
            nb.setBounds (row.removeFromLeft (S (w)).toNearestInt()); row.removeFromLeft (S (10));
        }
    }

    // ---- the left column: SEQUENCE, BLOCK, INSTRUMENTS
    const float leftW = std::min (S (590), W * 0.42f);
    juce::Rectangle<float> left (M, mainTop, leftW - M, mainBottom - mainTop);
    const float rowH = S (33);
    // (compact: a window shorter than the concept's first gives up the instrument waveform, then a sequence row, so
    // neither list drops below two readable rows; taller windows give the extra rows to both lists)
    const float need = S (618) + S (t.polar() ? 12 : 6);
    const float extra = left.getHeight() - need;
    const int extraRows = extra > 0 ? (int) (extra / rowH) : 0;
    showInsWave = extra > -S (20);
    r.listRowsSeq = extra >= -S (20) ? 3 + extraRows / 2 : 2;
    r.listRowsIns = 2 + extraRows - extraRows / 2;
    auto seqP = left.removeFromTop (S (238) + rowH * (float) (r.listRowsSeq - 3)); left.removeFromTop (S (10));
    auto blkP = left.removeFromTop (S (t.polar() ? 128 : 122)); left.removeFromTop (S (10));
    auto insP = left;
    auto plateOf = [&] (juce::Rectangle<float> b, const char* title) -> Plate&
    {
        auto& p = make<Plate>(); p.title = title; p.setLook (look, scale); p.setBounds (b.toNearestInt()); return p;
    };
    {
        auto& p = plateOf (seqP, "Sequence");
        auto c = p.content().toFloat().translated (seqP.getX(), seqP.getY());
        auto& all = make<Key>(); all.text = "SHOW ALL"; all.textHeight = t.polar() ? 19 : 14;
        all.setBounds (juce::Rectangle<float> (c.getRight() - S (96), seqP.getY() + S (8), S (96), S (26)).toNearestInt());
        r.seqList = c.removeFromTop (rowH * (float) r.listRowsSeq + S (4)); c.removeFromTop (S (12));
        auto r1 = c.removeFromTop (S (38)); c.removeFromTop (S (10));
        auto& bb = make<NumberBox>(); bb.label = "BLOCK"; bb.value = "001"; bb.labelWidth = S (64); bb.setBounds (r1.removeFromLeft (S (262)).toNearestInt()); r1.removeFromLeft (gap);
        for (auto* s : { "ADD", "NEW", "DEL" }) { auto& k = make<Key>(); k.text = s; k.toggle = false; k.setBounds (r1.removeFromLeft (S (84)).toNearestInt()); r1.removeFromLeft (gap); }
        auto r2 = c.removeFromTop (S (38));
        const std::pair<const char*, float> keys2[] = { { "\xe2\x96\xb2", 46 }, { "\xe2\x96\xbc", 46 }, { "CLONE IN PLACE", 150 }, { "ARRANGE", 104 }, { "LOOP SECT", 104 }, { "EDIT \xe2\x96\xbe", 82 } };
        for (auto& [s, w] : keys2) { auto& k = make<Key>(); k.text = juce::String::fromUTF8 (s); k.toggle = false; k.setBounds (r2.removeFromLeft (S (w)).toNearestInt()); r2.removeFromLeft (S (5)); }
    }
    {
        auto& p = plateOf (blkP, "Block");
        auto c = p.content().toFloat().translated (blkP.getX(), blkP.getY());
        auto& grid = make<Dropdown>(); grid.text = "GRID 4"; grid.items = { "GRID 2", "GRID 4", "GRID 8", "GRID 16" };
        grid.setBounds (juce::Rectangle<float> (c.getRight() - S (112), blkP.getY() + S (6), S (112), S (28)).toNearestInt());
        auto r1 = c.removeFromTop (S (34)); c.removeFromTop (S (7));
        auto& bb = make<NumberBox>(); bb.label = "BLOCK"; bb.value = "001"; bb.labelWidth = S (64); bb.setBounds (r1.removeFromLeft (S (290)).toNearestInt());
        r1.removeFromLeft (S (12)); r.blockOf = r1.removeFromLeft (S (120));
        auto r2 = c.removeFromTop (S (34));
        auto& lb = make<NumberBox>(); lb.label = "LINES"; lb.value = "64"; lb.labelWidth = S (64); lb.setBounds (r2.removeFromLeft (S (220)).toNearestInt()); r2.removeFromLeft (S (6));
        const std::pair<const char*, float> keys2[] = { { "\xc3\x97" "2", 48 }, { "\xc2\xbd", 48 }, { "NEW", 62 }, { "CLONE", 78 }, { "MORE \xe2\x96\xbe", 82 } };
        for (auto& [s, w] : keys2) { auto& k = make<Key>(); k.text = juce::String::fromUTF8 (s); k.toggle = false; k.setBounds (r2.removeFromLeft (S (w)).toNearestInt()); r2.removeFromLeft (S (5)); }
    }
    {
        auto& p = plateOf (insP, "Instruments");
        auto c = p.content().toFloat().translated (insP.getX(), insP.getY());
        auto wave = showInsWave ? c.removeFromBottom (S (36)) : juce::Rectangle<float> {}; if (showInsWave) c.removeFromBottom (S (6));
        auto r2 = c.removeFromBottom (S (32)); c.removeFromBottom (S (6));
        auto r1 = c.removeFromBottom (S (32)); c.removeFromBottom (S (8));
        r.insList = c;
        const std::pair<const char*, float> keys1[] = { { "LOAD", 70 }, { "EDIT", 64 }, { "PARAMS", 84 }, { "EQ/FX", 72 }, { "CLEAR", 74 }, { "NAME", 68 }, { "LOOP", 70 } };
        for (auto& [s, w] : keys1) { auto& k = make<Key>(); k.text = s; k.on = juce::String (s) == "LOOP"; k.kind = KeyKind::Secondary; k.setBounds (r1.removeFromLeft (S (w)).toNearestInt()); r1.removeFromLeft (S (5)); }
        const std::tuple<const char*, const char*, float> boxes[] = { { "VOL", "40", 44 }, { "FINE", "0", 52 }, { "TRNS", "0", 58 } };
        for (auto& [l, v, lw] : boxes)
        {
            auto& nb = make<NumberBox>(); nb.label = l; nb.value = v; nb.labelWidth = S (lw);
            nb.setBounds (r2.removeFromLeft (S (180)).toNearestInt()); r2.removeFromLeft (S (6));
        }
        auto& wf = make<Waveform>(); wf.caption = "44100 HZ";
        for (int i = 0; i < 400; ++i) wf.samples.push_back ((float) (std::sin (i * 0.73) * 0.5 + std::sin (i * 2.1) * 0.25) * (0.35f + 0.5f * (float) std::exp (-(i % 100) / 30.0)));
        wf.setBounds (wave.toNearestInt()); wf.setVisible (showInsWave);
    }

    // ---- the pattern plate (with the spectrum at its foot); as many tracks as fit at the concept's width per track
    juce::Rectangle<float> right (left.getRight() + S (11), mainTop, W - M - (left.getRight() + S (11)), mainBottom - mainTop);
    {
        auto& p = plateOf (right, "");
        (void) p;
        auto& layer = make<PaintLayer>(); layer.fn = [this] (juce::Graphics& gg) { paintPattern (gg); }; layer.setBounds (getLocalBounds());
        auto c = right.reduced (S (10), S (10));
        r.spectrumArea = c.removeFromBottom (S (96)); c.removeFromBottom (S (12));
        r.pattern = c;
        const float blkW = S (82), trackW = S (186);
        tracksShown = juce::jlimit (4, 8, (int) ((c.getWidth() - blkW - S (14)) / trackW));
        auto head = c.removeFromTop (S (60));
        r.patternHead = head;
        head.removeFromLeft (blkW);
        head.removeFromRight (S (14));
        const float tw = head.getWidth() / (float) tracksShown;
        r.trackHeads.clear();
        for (int i = 0; i < tracksShown; ++i)
        {
            auto h = juce::Rectangle<float> (head.getX() + tw * (float) i, head.getY(), tw, head.getHeight()).reduced (S (4), S (3));
            r.trackHeads.push_back (h);
            auto& th = make<TrackHead>(); th.index = i; th.amount = 0.3f + 0.15f * (float) (i % 4); th.setBounds (h.toNearestInt());
            for (int k = 0; k < 2; ++k)
            {
                auto& mk = make<Key>(); mk.text = k ? "S" : "M"; mk.textHeight = t.polar() ? 15 : 12;
                mk.setBounds (juce::Rectangle<float> (h.getRight() - S (k ? 30 : 60) - S (4), h.getY() + S (5), S (28), S (24)).toNearestInt());
            }
        }
        auto& sp = make<Spectrum>(); sp.bars = r.bars; sp.peaks = r.peaks; sp.setBounds (r.spectrumArea.toNearestInt());
    }

    // ---- output row: machines and options, then the L / R meters
    {
        auto row = outRow;
        const std::tuple<const char*, float, bool> keys[] = { { "A500", 82, false }, { "A1200", 98, true }, { "A4000", 98, false }, { "CLEAN", 98, false },
                                                             { "S950", 80, false }, { "S1000", 92, false }, { "", 14, false },
                                                             { "STEPPED", 122, false }, { "8-BIT", 92, true }, { "8CH GRIT", 118, false }, { "LED", 70, false } };
        for (auto& [s, w, on] : keys)
        {
            if (juce::String (s).isNotEmpty()) { auto& k = make<Key>(); k.text = s; k.on = on; k.kind = juce::String (s) == "8-BIT" ? KeyKind::Secondary : KeyKind::Normal; k.setBounds (row.removeFromLeft (S (w)).toNearestInt()); }
            else row.removeFromLeft (S (w));
            row.removeFromLeft (S (6));
        }
        row.removeFromLeft (S (16));
        const float half = (row.getWidth() - S (30)) / 2;
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& lbl = make<Text>(); lbl.text = ch ? "R" : "L"; lbl.height = t.polar() ? 21 : 16.5f; lbl.setBounds (row.removeFromLeft (S (26)).toNearestInt());
            auto& m = make<Meter>(); m.level = ch ? 0.52f : 0.63f; m.peak = ch ? 0.58f : 0.70f;
            m.setBounds (row.removeFromLeft (half - S (26)).withSizeKeepingCentre (half - S (26), S (14)).toNearestInt());
            row.removeFromLeft (S (30));
        }
    }
    // ---- SEP / VOL sliders (D2)
    {
        auto row = sepRow;
        const float half = row.getWidth() / 2;
        for (int k = 0; k < 2; ++k)
        {
            auto part = row.removeFromLeft (half).withTrimmedRight (k == 0 ? S (40) : 0);
            auto& lbl = make<Text>(); lbl.text = k ? "VOL" : "SEP"; lbl.height = t.polar() ? 23 : 16.5f; lbl.setBounds (part.removeFromLeft (S (54)).toNearestInt());
            auto val = part.removeFromRight (S (70));
            auto& v = make<Text>(); v.text = k ? "82%" : "20%"; v.mono = true; v.mutedInk = false; v.height = 22; v.just = juce::Justification::centredRight; v.setBounds (val.toNearestInt());
            auto& sl = make<HSlider>(); sl.value = k ? 0.82f : 0.20f; sl.setBounds (part.toNearestInt());
        }
    }
    // ---- view row: tabs (D1: the app's own view switches, FOLLOW from the concept), the status read-out right
    {
        auto row = viewRow;
        r.status = row.removeFromRight (std::min (S (360), row.getWidth() * 0.3f));
        layoutRow ({ { "FOLLOW", 100, 95, true }, { "BIG VIEW", 112, 80 }, { "PANELS", 100, 70 }, { look == Look::Polar ? "POLAR" : "MUTATOR", 120, 90, true },
                     { "SPECTRUM", 124, 85, true }, { "FX2", 68, 60 }, { "AUTOMATION", 140, 75 }, { "REC AUTO", 112, 50 }, { "GROOVE", 98, 40 },
                     { "RADIO", 86, 30 }, { "LIVE", 72, 35 } }, row, S (8), true);
    }
    applyLook (*this, look, scale);
    repaint();
}

void MainPreview::paint (juce::Graphics& g)
{
    auto& r = *reg;
    paint::window (g, getLocalBounds().toFloat(), t);
    // the title area: wordmark, a hard rule under it
    g.setColour (t.polar() ? juce::Colour (0xff1b2029) : t.plate);
    g.fillRect (r.title);
    if (t.polar())
    {
        juce::ColourGradient gr (juce::Colour (0xff232934), 0, 0, juce::Colour (0xff1b2029), 0, r.title.getBottom(), false);
        g.setGradientFill (gr); g.fillRect (r.title);
    }
    g.setColour (t.polar() ? juce::Colour (0xff0b0e13) : t.edge);
    g.fillRect (r.title.withY (r.title.getBottom() - t.s (1)).withHeight (t.s (1)));
    paint::wordmark (g, juce::Rectangle<float> (t.s (14), t.s (3), t.s (520), t.s (46)), t);
    // the song, centred in a key box, with the amber unsaved dot
    paint::key (g, r.songBox, t, {}, false, KeyKind::Normal, {});
    const auto f = t.polar() ? t.label (25) : t.label (19);
    juce::String song ("\"AMEN DREAD\"");
    const float sw = juce::GlyphArrangement::getStringWidth (f, song);
    paint::text (g, song, r.songBox.withTrimmedRight (t.s (18)), f, t.text, juce::Justification::centred);
    paint::led (g, { r.songBox.getCentreX() + sw * 0.5f + t.s (6), r.songBox.getCentreY() }, t.s (9), t, true, t.amber, 0.5f);
    // CPU: the share of the audio callback's time budget used (D2; measured off the audio thread - see the UI-1 notes)
    paint::text (g, t.caps ("CPU 4%"), r.cpu, t.polar() ? t.label (21) : t.labelLight (16), t.muted, juce::Justification::centredRight);
}

void MainPreview::paintPattern (juce::Graphics& g)
{
    auto& r = *reg;
    const auto S = [this] (float v) { return v * scale; };
    // ---- the pattern: a screen in a bezel; BLK column, track headers, rows; cursor row; a cell cursor; VU per track
    {
        auto area = r.pattern;
        g.setColour (t.bezel); g.fillRoundedRectangle (area.expanded (S (3)), S (6));
        paint::well (g, area, t, true);
        const float blkW = S (82);
        // BLK / block number
        paint::text (g, "BLK", juce::Rectangle<float> (area.getX(), area.getY() + S (6), blkW, S (22)), t.polar() ? t.label (19) : t.label (14), t.muted, juce::Justification::centred);
        paint::text (g, "001", juce::Rectangle<float> (area.getX(), area.getY() + S (28), blkW, S (26)), t.mono (21), t.text, juce::Justification::centred);
        // track page read-out (D4: the compact navigation; TRK in the transport row moves the cursor to any track)
        paint::text (g, "1-" + juce::String (tracksShown) + " / 8", juce::Rectangle<float> (area.getX(), area.getY() + S (46), blkW, S (16)), t.mono (12.5f), t.muted, juce::Justification::centred);
        // rows
        auto rows = area.withTrimmedTop (S (64)).reduced (0, S (4));
        const float rh = S (22.4f);
        const int n = (int) (rows.getHeight() / rh);
        const int cursorRow = std::min (9, n - 2);
        const float tw = (area.getWidth() - blkW - S (14)) / (float) std::max (1, tracksShown);
        g.saveState(); g.reduceClipRegion (rows.toNearestInt());
        for (int i = 0; i < n; ++i)
        {
            const float y = rows.getY() + rh * (float) i;
            const int line = 10 + i;
            if (i == cursorRow)
            {
                auto band = juce::Rectangle<float> (area.getX(), y, area.getWidth(), rh);
                g.setColour (t.accent.withAlpha (t.polar() ? 0.10f : 0.14f)); g.fillRect (band);
                g.setColour (t.accent.withAlpha (0.7f)); g.fillRect (band.withHeight (S (1))); g.fillRect (band.withY (band.getBottom() - S (1)).withHeight (S (1)));
            }
            else if (line % 4 == 0) { g.setColour (juce::Colours::white.withAlpha (0.025f)); g.fillRect (juce::Rectangle<float> (area.getX(), y, area.getWidth(), rh)); }
            paint::text (g, juce::String (line).paddedLeft ('0', 3), juce::Rectangle<float> (area.getX(), y, blkW, rh), t.mono (18),
                         i == cursorRow ? t.accent : (line % 4 == 0 ? t.muted : t.dim), juce::Justification::centred);
            for (int tr = 0; tr < tracksShown; ++tr)
            {
                const auto col = t.trackColour[tr % 8];
                const float x = area.getX() + blkW + tw * (float) tr + S (14);
                juce::String note = "---", ins = "--", fx = "---";
                const int k = (line + tr * 3) % 8;
                if (tr == 0 && line % 2 == 0) { note = "C-3"; ins = "01"; fx = "9" + juce::String::toHexString (0x08 + line).toUpperCase().paddedLeft ('0', 2); }
                if (tr == 1 && k == 0) { note = line % 3 ? "F-1" : "G#1"; ins = "02"; }
                if (tr == 2 && line % 9 == 1) { note = "D#4"; ins = "03"; fx = "E01"; }
                if (tr == 3) { note = line % 7 == 0 ? "A#5" : "F#5"; ins = "04"; fx = "C" + juce::String (10 + (line % 4) * 7); }
                if (tr >= 4 && (line + tr) % 6 == 0) { note = "E-2"; ins = "0" + juce::String (tr + 1); }
                const bool isNote = note != "---";
                const auto mf = t.mono (19.5f);
                const float cw = juce::GlyphArrangement::getStringWidth (mf, "0");
                paint::text (g, note, juce::Rectangle<float> (x, y, cw * 3.2f, rh), mf, isNote ? col : t.dim, juce::Justification::centredLeft);
                paint::text (g, ins, juce::Rectangle<float> (x + cw * 4, y, cw * 2.2f, rh), mf, isNote ? col : t.dim, juce::Justification::centredLeft);
                paint::text (g, fx, juce::Rectangle<float> (x + cw * 7, y, cw * 3.2f, rh), mf, fx != "---" ? col : t.dim, juce::Justification::centredLeft);
                if (i == cursorRow && tr == 1)
                {
                    auto cell = juce::Rectangle<float> (x - S (3), y + S (1), juce::GlyphArrangement::getStringWidth (t.mono (19.5f), "000") + S (6), rh - S (2));
                    juce::Path cp; cp.addRoundedRectangle (cell, S (3)); paint::glowStroke (g, cp, t.accent, S (1.5f), S (3), 0.4f);
                    g.setColour (t.accent); g.strokePath (cp, juce::PathStrokeType (S (1.5f)));
                }
            }
        }
        g.restoreState();
        // column dividers and the per-track VU meters (segmented, the track's colour)
        for (int tr = 0; tr < tracksShown; ++tr)
        {
            const float x = area.getX() + blkW + tw * (float) tr;
            g.setColour (t.grid); g.fillRect (juce::Rectangle<float> (x, rows.getY(), S (1), rows.getHeight()));
            const float lvl = 0.35f + 0.12f * (float) ((tr * 5) % 5);
            paint::meter (g, juce::Rectangle<float> (x + tw - S (12), rows.getY() + S (4), S (6), rows.getHeight() - S (8)), t, lvl, lvl + 0.05f, t.trackColour[tr % 8]);
        }
        // the pattern's edge glow and notches (POLAR's signature)
        if (t.polar())
        {
            auto edge = juce::Rectangle<float> (area.getX() - S (12), area.getY(), S (3), area.getHeight() + S (110));
            juce::Path ep; ep.addRectangle (edge); paint::glowFill (g, ep, t.accent, S (4), 0.7f);
            g.setColour (t.accent); g.fillRect (edge);
            for (int k = 0; k < 3; ++k)
            {
                const float ny = area.getY() + area.getHeight() * (0.15f + 0.35f * (float) k);
                juce::Path tri; tri.addTriangle (edge.getRight(), ny - S (6), edge.getRight() + S (6), ny, edge.getRight(), ny + S (6));
                g.fillPath (tri);
            }
        }
    }
}

void MainPreview::paintOverChildren (juce::Graphics& g)
{
    auto& r = *reg;
    const auto S = [this] (float v) { return v * scale; };
    // ---- lists: a screen well, tall rows, the selection with a glowing bar at its left edge, BREAK in hot
    auto list = [&] (juce::Rectangle<float> area, const std::vector<std::pair<juce::String, juce::String>>& rows, int selected, int breakRow, int nRows)
    {
        paint::well (g, area, t, true);
        auto a = area.reduced (S (3), S (2));
        const float rh = a.getHeight() / (float) nRows;
        g.saveState(); g.reduceClipRegion (area.toNearestInt());
        for (int i = 0; i < nRows && i < (int) rows.size(); ++i)
        {
            auto row = juce::Rectangle<float> (a.getX(), a.getY() + rh * (float) i, a.getWidth() - S (14), rh);
            if (i == selected)
            {
                juce::ColourGradient gr (t.accent.withAlpha (t.polar() ? 0.0f : 0.22f), row.getX(), 0, t.second.withAlpha (t.polar() ? 0.0f : 0.10f), row.getRight(), 0, false);
                if (t.polar()) paint::key (g, row.reduced (0, S (1)), t, {}, false, KeyKind::Normal, {});
                else { g.setGradientFill (gr); g.fillRect (row); }
                auto bar = row.withWidth (S (3));
                juce::Path bp; bp.addRectangle (bar); paint::glowFill (g, bp, t.accent, S (3), 0.6f);
                g.setColour (t.accent); g.fillRect (bar);
            }
            if (i == breakRow)
            {
                g.setColour (t.hot); g.fillRect (row.withHeight (S (2)));
                paint::text (g, "BREAK", row.reduced (S (12), 0), t.polar() ? t.label (19) : t.label (15), t.hot, juce::Justification::centredRight);
            }
            const auto lf = t.mono (std::min (22.0f, rh / scale * 0.66f));
            paint::text (g, rows[(size_t) i].first, row.withTrimmedLeft (S (20)), lf, t.text, juce::Justification::centredLeft);
            paint::text (g, rows[(size_t) i].second, row.withTrimmedLeft (S (100)), lf, t.text, juce::Justification::centredLeft);
        }
        g.restoreState();
        // a slim scrollbar
        auto sb = area.withLeft (area.getRight() - S (10)).reduced (S (3), S (6));
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (sb, S (2));
        g.setColour (t.dim); g.fillRoundedRectangle (sb.withHeight (sb.getHeight() * 0.35f).translated (0, sb.getHeight() * 0.2f), S (2));
    };
    std::vector<std::pair<juce::String, juce::String>> seq;
    for (int i = 0; i < 12; ++i) seq.push_back ({ juce::String (5 + i).paddedLeft ('0', 3), "BLOCK " + juce::String (i % 3).paddedLeft ('0', 3) });
    list (r.seqList, seq, 1, 0, r.listRowsSeq);
    const char* names[] = { "AMEN BREAK", "REESE BASS", "HAT", "STAB", "PAD", "SUB", "ACID", "VOX" };
    std::vector<std::pair<juce::String, juce::String>> ins;
    for (int i = 0; i < 8; ++i) ins.push_back ({ juce::String (i + 1).paddedLeft ('0', 2), "" });
    {
        // instruments: number then name, closer together
        paint::well (g, r.insList, t, true);
        auto a = r.insList.reduced (S (3), S (2));
        const float rh = a.getHeight() / (float) r.listRowsIns;
        for (int i = 0; i < r.listRowsIns && i < 8; ++i)
        {
            auto row = juce::Rectangle<float> (a.getX(), a.getY() + rh * (float) i, a.getWidth() - S (14), rh);
            if (i == 0)
            {
                if (t.polar()) paint::key (g, row.reduced (0, S (1)), t, {}, false, KeyKind::Normal, {});
                else { juce::ColourGradient gr (t.accent.withAlpha (0.22f), row.getX(), 0, t.second.withAlpha (0.10f), row.getRight(), 0, false); g.setGradientFill (gr); g.fillRect (row); }
                auto bar = row.withWidth (S (3)); juce::Path bp; bp.addRectangle (bar); paint::glowFill (g, bp, t.accent, S (3), 0.6f);
                g.setColour (t.accent); g.fillRect (bar);
            }
            const auto lf = t.mono (std::min (22.0f, rh / scale * 0.66f));
            paint::text (g, ins[(size_t) i].first, row.withTrimmedLeft (S (20)), lf, t.text, juce::Justification::centredLeft);
            paint::text (g, names[i], row.withTrimmedLeft (S (70)), lf, t.text, juce::Justification::centredLeft);
        }
        auto sb = r.insList.withLeft (r.insList.getRight() - S (10)).reduced (S (3), S (6));
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (sb, S (2));
        g.setColour (t.dim); g.fillRoundedRectangle (sb.withHeight (sb.getHeight() * 0.4f).translated (0, sb.getHeight() * 0.1f), S (2));
    }
    // BLOCK n OF m
    {
        auto a = r.blockOf;
        paint::text (g, t.caps ("OF"), a.removeFromLeft (S (34)), t.label (t.polar() ? 23 : 16.5f), t.fieldLabel, juce::Justification::centredLeft);
        paint::well (g, a, t); paint::text (g, "003", a, t.mono (26), t.text, juce::Justification::centred);
    }

    // status read-out
    paint::text (g, juce::String::fromUTF8 ("SONG PLAY \xc2\xb7 LOOP 2 \xc2\xb7 POS 006/012"), r.status, t.polar() ? t.label (21) : t.labelLight (16),
                 t.muted, juce::Justification::centredRight);
}
} // namespace prv::ui::modern
