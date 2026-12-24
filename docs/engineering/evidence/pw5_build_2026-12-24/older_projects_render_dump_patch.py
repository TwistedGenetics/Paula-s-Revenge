import sys
p = sys.argv[1]
s = open(p).read()
marker = "static int fileTests()\n{\n"
dump = r'''// (local, not committed: PW.5's PW.3-against-PW.5 older-projects comparison) renders each older project as the app plays it
static void dumpOlderProjectRenders (const char* dir)
{
    auto files = juce::File (__FILE__).getParentDirectory().getChildFile ("data/beta_fixtures").findChildFiles (juce::File::findFiles, false, "*.prv");
    files.sort();
    files.add (juce::File (__FILE__).getParentDirectory().getChildFile ("data/golden_v37.prv"));
    for (auto& f : files)
    {
        juce::MemoryBlock data; f.loadFileAsData (data);
        Song s; juce::String err;
        if (! readSong (data.getData(), data.getSize(), s, err)) { std::printf ("%s: not read (%s)\n", f.getFileName().toRawUTF8(), err.toRawUTF8()); continue; }
        Player p; p.setSampleRate (48000); p.setSong (&s);
        p.synths().factory = [] (int, const Instrument& in, double sr) -> std::unique_ptr<PluginSynth> { return in.isBuiltin() ? createBuiltinSynth (in, sr) : nullptr; };
        p.synths().syncNow (s, 48000); p.mixer().syncEffectsNow (s.mixer);
        p.playSong();
        std::vector<float> out; float L[512], R[512];
        for (int b = 0; b < 800; ++b) { p.render (L, R, 512); for (int i = 0; i < 512; ++i) { out.push_back (L[i]); out.push_back (R[i]); } }
        juce::File (dir).getChildFile (f.getFileNameWithoutExtension() + ".f32").replaceWithData (out.data(), out.size() * sizeof (float));
        float peak = 0; for (float x : out) peak = std::max (peak, std::abs (x));
        std::printf ("%s: %zu samples, peak %.4f\n", f.getFileName().toRawUTF8(), out.size(), (double) peak);
    }
}

'''
assert marker in s
s = s.replace(marker, dump + marker + '    if (const char* d = std::getenv ("PRV_RENDER_DUMP")) { dumpOlderProjectRenders (d); return 0; }\n', 1)
open(p, 'w').write(s)
print("patched", p)
