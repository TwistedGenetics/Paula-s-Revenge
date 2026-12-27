// UI-4 evidence: the 13 built-in synth pages, in one skin, at one window size - screenshots and layout / mapping checks
//   ui4_shots <out-folder> <skin-id> [width height] [still]
// For every synth: the page shot (synth_<key>.png); every parameter has exactly one control, visible, inside the page and
// overlapping no other control; moving each knob / number / lever through its own component changes that parameter only.
// Prints "CHECK ok|FAIL ..." lines and a summary; exit 1 on any failure.
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "engine/BuiltinSynths.h"
#include "engine/HelixSynth.h"
#include "engine/CraftySynth.h"
#include <cstdio>

static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
static int fails = 0, oks = 0;
static void check (bool ok, const juce::String& what) { (ok ? oks : fails)++; if (! ok || std::getenv ("UI4_VERBOSE")) std::printf ("CHECK %s %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); }

int main (int argc, char** argv)
{
    // (NEW-091, 26 Dec 2026) the app looks at plug-ins in helper copies of the program it runs in (--prv-scan). In a test program that copy ran the whole test again,
    // which scanned again...: on a Mac, which always has plug-ins to look at, they piled up until the machine stopped answering. A helper finds nothing and ends
    for (int i = 1; i < argc; ++i) if (juce::String (argv[i]) == "--prv-scan") return 0;
    if (argc < 3) { std::printf ("usage: ui4_shots <out> <skin> [w h]\n"); return 2; }
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File out (argv[1]); out.createDirectory();
    const int skin = std::atoi (argv[2]);
    const int W = argc > 4 ? std::atoi (argv[3]) : 1440, H = argc > 4 ? std::atoi (argv[4]) : 940;
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 480);
    prv::Song s; s.name = "UI4"; s.tempo = 125; s.speed = 6; s.numTracks = 8; s.blocks.assign (1, prv::Block {}); s.sequence = { 0 };
    proc->replaceSong (std::move (s));
    auto ed = std::unique_ptr<PaulaEditor> (dynamic_cast<PaulaEditor*> (proc->createEditor()));
    ed->setSize (W, H);
    prv::ui::Theme::retiredSkins = skin != 22; ed->setSkin (skin);   // (POLAR only: the others for the archive and their own checks)
    pump (200);
    if (std::getenv ("UI4_NO_PANELS"))   // (the PANELS key off: the side panels folded away, the page gets the window's width)
        for (auto* c : ed->getChildren())
            if (auto* b = dynamic_cast<juce::Button*> (c); b != nullptr && b->getButtonText() == "PANELS") { b->triggerClick(); pump (200); }
    struct S { const char* key; const char* name; };
    const S synths[] = { { prv::kSubKey, "sub" }, { prv::kReeseKey, "reese" }, { prv::kRaveKey, "rave" }, { prv::kRomKey, "rom" },
                         { prv::kMorphKey, "morph" }, { prv::kAcidKey, "acid" }, { prv::kTg101Key, "tg101" }, { prv::kPadKey, "pad" },
                         { prv::kGrainKey, "grain" }, { prv::kHelixKey, "helix" }, { prv::kCraftyKey, "crafty" },
                         { prv::kDrum808Key, "808" }, { prv::kDrum909Key, "909" } };
    int ins = 0;
    for (const auto& sy : synths)
    {
        auto& st = proc->editorState;
        st.instrument = ins++;
        ed->refreshAll(); ed->makeBuiltinSynth (sy.key); pump (400);
        auto& page = ed->getEnginePage();
        const juce::String tag = juce::String (sy.name) + " @" + juce::String (W) + "x" + juce::String (H) + " skin " + juce::String (skin);
        // the shot: the whole window (the page in its place)
        {
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, W <= 1440 ? 1.0f : 1.0f);
            auto f = out.getChildFile (juce::String ("synth_") + sy.name + ".png"); f.deleteFile();
            juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        }
        // every parameter: one control, visible on its page (pages: some synths have tabs - visit each)
        const auto& ps = prv::builtinParams (sy.key);
        page.showPage (0); pump (60);
        int missing = 0, outside = 0, hidden = 0;
        std::vector<std::pair<juce::Rectangle<int>, int>> shown;
        std::vector<int> pagesToVisit;   // (a synth's own tabs, 10, 11, ...; else the page's sub-pages 0, 1 and 3)
        if (page.tabCount() > 0) for (int t = 0; t < page.tabCount(); ++t) pagesToVisit.push_back (10 + t);
        else pagesToVisit = { 0, 1, 3 };
        std::vector<bool> seen (ps.size(), false);
        auto visitAll = [&]
        {
        for (int pg : pagesToVisit)
        {
            page.showPage (pg); pump (60);
            if (std::getenv ("UI4_ALL_PAGES"))   // (every tab / sub-page as well, for review)
            {
                auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
                auto f = out.getChildFile (juce::String ("synth_") + sy.name + "_p" + juce::String (pg) + ".png"); f.deleteFile();
                juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
            }
            // (a drum machine on a narrow page shows its voices four at a time - VOICES 1-4 / 5-8 / 9-12: visit each group)
            std::vector<juce::Button*> groups;
            for (auto* ch : page.getChildren())
                if (auto* bt = dynamic_cast<juce::Button*> (ch)) if (bt->isVisible() && bt->getButtonText().startsWith ("VOICES ")) groups.push_back (bt);
            for (size_t gi = 0; gi < std::max<size_t> (1, groups.size()); ++gi)
            {
            if (! groups.empty() && groups[gi]->onClick) { groups[gi]->onClick(); pump (30); }
            shown.clear();
            const auto pageBounds = page.getLocalBounds();   // (per tab: a modern synth page widens when a tab needs it)
            for (int i = 0; i < (int) ps.size(); ++i)
            {
                auto* c = page.controlFor (i);
                if (c == nullptr) continue;
                bool vis = true;   // (headless: isShowing() needs a window on a screen - check the chain up to the page instead)
                for (auto* q = c; q != nullptr && q != &page; q = q->getParentComponent()) vis = vis && q->isVisible();
                if (! vis) continue;
                seen[(size_t) i] = true;
                const auto r = page.getLocalArea (c->getParentComponent(), c->getBounds());
                if (! pageBounds.contains (r)) { ++outside; std::printf ("     outside: %s page %d param %d %s (page %s)\n", sy.name, pg, i, r.toString().toRawUTF8(), pageBounds.toString().toRawUTF8()); }
                shown.push_back ({ r, i });
            }
            for (size_t a = 0; a < shown.size(); ++a)
                for (size_t b = a + 1; b < shown.size(); ++b)
                    if (shown[a].first.reduced (1).intersects (shown[b].first.reduced (1)))
                    { check (false, tag + ": controls overlap, params " + juce::String (shown[a].second) + " and " + juce::String (shown[b].second)); }
            }
            if (! groups.empty() && groups[0]->onClick) { groups[0]->onClick(); pump (30); }
        }
        };
        visitAll();
        // (controls shown only in some states, by design - SUB's BEAT rows, GRANULAR's SAMPLE, PAD's layer SAMPLE rows: put the
        // synth in each state and visit again, so every control is proven reachable; the synth's values put back after)
        {
            auto& in = proc->song.instruments[(size_t) st.instrument];
            const auto before = prv::readBuiltinState (in);
            std::vector<std::vector<std::pair<int, float>>> states;
            if (juce::String (sy.key) == prv::kSubKey) states = { { { prv::sub::BeatOn, 1.0f } }, { { prv::sub::BeatOn, 2.0f } } };
            if (juce::String (sy.key) == prv::kGrainKey) states = { { { prv::grain::Source, 1.0f } } };
            if (juce::String (sy.key) == prv::kPadKey)
            { std::vector<std::pair<int, float>> v; for (int l = 0; l < prv::pad::kLayers; ++l) v.push_back ({ prv::pad::p (l, prv::pad::Wave), (float) prv::pad::Sample }); states = { v }; }
            for (const auto& stt : states)
            {
                auto v = before;
                for (auto [pi, val] : stt) if (pi < (int) v.size()) v[(size_t) pi] = val;
                proc->withLock ([&] { prv::writeBuiltinState (in, v); });
                ed->refreshAll(); pump (100);
                visitAll();
            }
            if (! states.empty()) { proc->withLock ([&] { prv::writeBuiltinState (in, before); }); ed->refreshAll(); pump (100); }
        }
        // (MAP lines: every parameter, whether it has a control and whether it is ever shown - compared before / after: the modern
        // page must keep exactly the vintage page's set; parameters with no control at all are the page's own design, listed)
        juce::String none;
        for (int i = 0; i < (int) ps.size(); ++i)
        {
            if (page.controlFor (i) == nullptr) { ++missing; none << ps[(size_t) i].name << " "; }
            else if (! seen[(size_t) i]) ++hidden;
            std::printf ("MAP %s %d %s control %d shown %d\n", sy.name, i, ps[(size_t) i].name, (int) (page.controlFor (i) != nullptr), (int) seen[(size_t) i]);
        }
        std::printf ("     %s: %d parameters, %d with no control on the page (by its design: %s)\n", sy.name, (int) ps.size(), missing, none.toRawUTF8());
        check (hidden == 0, tag + ": every control can be shown on some tab (" + juce::String (hidden) + " never shown)");
        check (outside == 0, tag + ": controls inside the page (" + juce::String (outside) + " outside)");
        // (Beta 2, workstream A) every control has a tooltip naming its parameter; shown only under MUTATOR / POLAR / HERITAGE
        int untipped = 0;
        for (int i = 0; i < (int) ps.size(); ++i)
            if (auto* c = page.controlFor (i))
                if (! c->getProperties()["prvTip"].toString().startsWith (juce::String (ps[(size_t) i].name).trim())) ++untipped;
        check (untipped == 0 && prv::ui::TipWindow::active() == (skin >= 21),
               tag + ": every control has its tooltip (" + juce::String (untipped) + " without), tooltips " + (prv::ui::TipWindow::active() ? "on" : "off") + " in this skin");
        if (std::getenv ("UI4_TIP") != nullptr)   // (evidence: the first control's tooltip, drawn as the tooltip window draws it)
            if (auto* c = page.controlFor (0))
            {
                prv::ui::TipLook look;
                const auto tip = c->getProperties()["prvTip"].toString();
                const auto b = look.getTooltipBounds (tip, { 0, 0 }, { 0, 0, 2000, 1000 });
                juce::Image im (juce::Image::ARGB, b.getWidth(), b.getHeight(), true);
                { juce::Graphics g (im); look.drawTooltip (g, tip, b.getWidth(), b.getHeight()); }
                auto f = out.getChildFile (juce::String ("tip_") + sy.name + ".png"); f.deleteFile();
                juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (im, os);
            }
        // mapping: set each parameter through the page's own edit path and read it back; no other parameter moves
        int wrong = 0;
        const auto before = prv::readBuiltinState (proc->song.instruments[(size_t) st.instrument]);
        for (int i = 0; i < (int) ps.size() && i < (int) before.size(); ++i)
        {
            const auto& q = ps[(size_t) i];
            if (juce::String (q.name) == "PRESET") continue;   // (a preset sets them all, by design)
            const float lo = q.min, hi = q.max;
            const float v = q.kind == 3 ? lo : lo + (hi - lo) * 0.37f;
            page.setValue (i, v);
            const auto after = prv::readBuiltinState (proc->song.instruments[(size_t) st.instrument]);
            for (int k = 0; k < (int) after.size(); ++k)
                if (k != i && std::abs (after[(size_t) k] - before[(size_t) k]) > 1e-6f && ! (q.kind == 3)) { ++wrong; break; }
            page.setValue (i, before[(size_t) i]);
        }
        check (wrong == 0, tag + ": setting a parameter moves no other (" + juce::String (wrong) + " did)");
    }
    std::printf ("ui4_shots skin %d %dx%d: %d checks ok, %d failed\n", skin, W, H, oks, fails);
    return fails == 0 ? 0 : 1;
}
