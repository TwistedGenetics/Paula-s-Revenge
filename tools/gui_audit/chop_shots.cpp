// CHOPPAGE evidence: CHOPPAGE's own panel, under every skin, at one window size - it must look the same under all of them
// (it is not reskinned) and the same before and after a change.
//   chop_shots <out-folder> [width height] [first-skin last-skin]
// Writes chop_<skin>.png (CHOPPAGE's panel alone) and win_<skin>.png (the whole window), and prints one line per skin with
// the panel's bounds. Compare the panel shots across skins and builds with compare_chop.py.
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

static juce::Component* findPanel (juce::Component& root, juce::Component* self)
{
    // CHOPPAGE's editor: the hosted plug-in editor docked in the page (an AudioProcessorEditor that isn't Paula's own)
    for (auto* c : root.getChildren())
    {
        if (c != self && dynamic_cast<juce::AudioProcessorEditor*> (c) != nullptr && c->isVisible()) return c;
        if (auto* f = findPanel (*c, self)) return f;
    }
    return nullptr;
}

int main (int argc, char** argv)
{
    // (NEW-091, 26 Dec 2026) the app looks at plug-ins in helper copies of the program it runs in (--prv-scan). In a test program that copy ran the whole test again,
    // which scanned again...: on a Mac, which always has plug-ins to look at, they piled up until the machine stopped answering. A helper finds nothing and ends
    for (int i = 1; i < argc; ++i) if (juce::String (argv[i]) == "--prv-scan") return 0;
    if (argc < 2) { std::printf ("usage: chop_shots <out> [w h] [first last]\n"); return 2; }
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File out (argv[1]); out.createDirectory();
    const int W = argc > 3 ? std::atoi (argv[2]) : 1440, H = argc > 3 ? std::atoi (argv[3]) : 940;
    const int first = argc > 5 ? std::atoi (argv[4]) : 0, last = argc > 5 ? std::atoi (argv[5]) : 22;
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 480);
    prv::Song s; s.name = "CHOP"; s.tempo = 125; s.speed = 6; s.numTracks = 8; s.blocks.assign (1, prv::Block {}); s.sequence = { 0 };
    proc->replaceSong (std::move (s));
    auto ed = std::unique_ptr<PaulaEditor> (dynamic_cast<PaulaEditor*> (proc->createEditor()));
    ed->setSize (W, H);
    proc->editorState.instrument = 0;
    ed->makeChoppage();
    pump (600);
    int bad = 0;
    for (int skin = first; skin <= last; ++skin)
    {
        prv::ui::Theme::retiredSkins = skin != 22; ed->setSkin (skin);   // (POLAR only: the others for the archive and their own checks)
        pump (400);
        auto* panel = findPanel (*ed, ed.get());
        if (panel == nullptr) { std::printf ("skin %d: CHOPPAGE panel not found\n", skin); ++bad; continue; }
        auto shot = [&] (juce::Component& c, const juce::String& name)
        {
            auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
            auto f = out.getChildFile (name); f.deleteFile();
            juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        };
        shot (*panel, "chop_" + juce::String (skin) + ".png");
        shot (*ed, "win_" + juce::String (skin) + ".png");
        std::printf ("skin %d: panel %s in window %s\n", skin, ed->getLocalArea (panel->getParentComponent(), panel->getBounds()).toString().toRawUTF8(),
                     ed->getLocalBounds().toString().toRawUTF8());
    }
    ed.reset();
    return bad == 0 ? 0 : 1;
}
