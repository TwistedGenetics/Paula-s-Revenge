// Paula's Revenge - (Test Build 6, the delivery list) matrices and inventories written from the code itself, so that they
// say what the build does: the TABLE command compatibility matrix (the command registry), the built-in FX capability matrix
// (fxParams, the TB6 controls, and SMOOTH FX MOVES measured per control), the modulation destination matrix, and the two
// factory preset inventories. Not a test; built on request:
//
//   cmake --build . --target prv_tb6_inventory && ./prv_tb6_inventory <dir>     (writes <dir>/*.md)
//
// "D3" per control is measured, not declared: the effect alone renders 1 s of decaying hits (a delay at a short TIME) with only
// that control stepping between 0.3 and 0.7 every 256 samples, SMOOTH FX MOVES off and on; "smoothed" if the outputs differ,
// "steps as before" if bit-identical.

#include <JuceHeader.h>
#include "../Source/engine/Effects.h"
#include "../Source/engine/MixerTypes.h"
#include "../Source/engine/Modulation.h"
#include "../Source/engine/Commands.h"
#include "../Source/engine/Song.h"
#include "../Source/engine/FxLibrary.h"
#include "../Source/engine/FactoryTables.h"
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace prv;

namespace
{
std::string esc (std::string s) { for (auto& c : s) if (c == '|') c = '/'; return s; }

// 0: unchanged by D3 (bit-identical on / off), 1: smoothed, 2: not judged (stepping it changes nothing in this configuration)
int d3Smooths (FxType t, int i)
{
    std::vector<float> out[3];
    for (int e = 0; e < 3; ++e)   // (0 off, 1 on, 2 off with the control held: does stepping it change anything at all?)
    {
        auto fx = makeEffect (t);
        fx->prepare (48000.0);
        fx->setEnhanced (e == 1);
        FxSlot slot; initFxSlot (slot, t);
        float p[kFxParams]; std::copy (slot.p, slot.p + kFxParams, p);
        const bool delay = t == FxType::Delay || t == FxType::DubDelay || t == FxType::BbdDelay || t == FxType::MultiTap || t == FxType::TapeEcho || t == FxType::Grain;
        if (delay && i != 0) p[0] = 0.08f;   // (a short TIME, so the echoes - where FEEDBACK / TONE act - come inside the render)
        std::vector<float> L (128), R (128);
        double ph = 0.0;
        uint32_t rng = 99u;
        for (int b = 0; b < 375; ++b)   // (1 s: hits every 3000 samples - a decaying tone with noise - so dynamics and tails move too)
        {
            p[i] = e == 2 ? 0.5f : (b / 2) % 2 ? 0.7f : 0.3f;
            for (int k = 0; k < 128; ++k)
            {
                const int n = (b * 128 + k) % 3000;
                rng = rng * 1664525u + 1013904223u;
                const float env = (float) std::exp (-n / 600.0);
                L[(size_t) k] = env * (0.5f * (float) std::sin (ph) + 0.15f * ((float) (rng >> 9) / 4194304.0f - 1.0f));
                R[(size_t) k] = 0.8f * L[(size_t) k];
                ph += 2.0 * 3.141592653589793 * 220.0 / 48000.0;
            }
            fx->process (L.data(), R.data(), 128, p, 120.0);
            out[e].insert (out[e].end(), L.begin(), L.end());
            out[e].insert (out[e].end(), R.begin(), R.end());
        }
    }
    if (out[0] == out[2]) return 2;
    return out[0] != out[1] ? 1 : 0;
}

// why a control of a D3 effect is left as it was (by its name; see the notes)
std::string reason (FxType t, const std::string& nm)
{
    auto has = [&] (const char* w) { return nm.find (w) != std::string::npos; };
    if (nm == "TIME" || has ("DELAY") || nm == "SIZE") return "a delay length: moving it bends pitch (character)";
    if (t == FxType::Drive && (nm == "BITS" || nm == "RATE")) return "vintage quantisation / aliasing (character)";
    if (has ("WOW") || has ("FLUTTER") || has ("WEAR") || has ("AGE") || has ("WOBBLE") || nm == "MOD DEPTH") return "tape / BBD movement (character)";
    if (has ("RATE")) return "a rate: its phase runs on, a step only changes the speed";
    if (has ("MODE") || has ("MODEL") || has ("STAGES") || has ("SPRINGS") || has ("PATTERN") || has ("TAPS") || has ("HEADS") || has ("CARRIER") || has ("DETECT") || has ("CHARACTER"))
        return "a choice: no in-between";
    if (has ("ATTACK") || has ("RELEASE") || has ("SPEED")) return "a time constant: no step in the sound";
    if (has ("SC FILTER")) return "the detector's filter: its attack / release follow it";
    return "its own 30 ms smoothing, as before";
}

void write (const std::string& path, const std::string& text)
{
    std::ofstream f (path);
    f << text;
    std::printf ("wrote %s (%d bytes)\n", path.c_str(), (int) text.size());
}
}

int main (int argc, char** argv)
{
    if (argc < 2) { std::printf ("usage: prv_tb6_inventory <dir>\n"); return 2; }
    const std::string dir = argv[1];
    const char* header = "<!-- written by Tests/Tb6Inventory.cpp (prv_tb6_inventory) from the code: do not edit by hand -->\n";

    // ---- the TABLE command compatibility matrix
    {
        std::ostringstream o;
        o << header << "# Paula's Revenge - Test Build 6: TABLE command compatibility matrix\n\n"
          << "Every command in the registry (`commandList`), and HOP. **Classic**: a TABLE row runs it in every song (as Test Build 4/5). "
          << "**NEW TABLE COMMANDS**: it runs only in a song with that switch on (D1; songs from before have it off, new songs on). "
          << "**No**: kept in the row, does nothing there (NEW-044). The row help is the TABLE's own text for the example value.\n\n"
          << "| Code | Name | Example | Classic | NEW TABLE COMMANDS | In a TABLE row (example) |\n|---|---|---|---|---|---|\n";
        int classic = 0, added = 0, none = 0;
        auto row = [&] (int cmd, uint8_t prm, const std::string& code, const std::string& name)
        {
            const bool c = tableSupports (cmd, prm, false), n = tableSupports (cmd, prm, true);
            classic += c; added += (! c && n); none += ! n;
            char ex[8]; std::snprintf (ex, sizeof ex, "%02X", prm);
            o << "| " << esc (code) << " | " << esc (name) << " | " << ex << " | " << (c ? "yes" : "no") << " | " << (c ? "yes" : n ? "**yes (new)**" : "no")
              << " | " << esc (n ? describeTableCommand (cmd, prm, true) : "-") << " |\n";
        };
        row (kCmdHop, 0x01, ">", "HOP");
        for (const auto& ci : commandList()) row (ci.cmd, ci.param, ci.code, ci.name);
        // the E sub-commands NEW TABLE COMMANDS adds, by value
        for (uint8_t prm : { (uint8_t) 0x42, (uint8_t) 0x72, (uint8_t) 0xD3 })
        { const std::string e = std::string ("E") + "0123456789ABCDEF"[prm >> 4]; row (0xE, prm, e, e + " (its sub-command)"); }
        o << "\nClassic " << classic << ", added by NEW TABLE COMMANDS " << added << ", not run in a TABLE " << none << " (of the rows above).\n";
        write (dir + "/TABLE_COMMAND_MATRIX.md", o.str());
    }

    // ---- the built-in FX capability matrix
    std::map<int, int> libCount, legacyCount, libMods;
    for (const auto& p : fxLibrary()) { ++libCount[(int) p.type]; legacyCount[(int) p.type] += p.legacy; libMods[(int) p.type] += p.mods.empty() ? 0 : 1; }
    {
        std::ostringstream o, d;
        o << header << "# Paula's Revenge - Test Build 6: built-in FX capability matrix\n\n"
          << "Per effect: its controls (**M** = a modulation / automation / MACRO target; **S** = a switch; **set** = the slot's own setting, never modulated; "
          << "**hidden** = set by its own editor); **new** = added in Test Build 6 (0 = the effect as before; written only when a song uses it, v41); "
          << "**D3** = with SMOOTH FX MOVES on, a moving control is smoothed (measured: 1 s of decaying hits, the control stepping 0.3 / 0.7 every 256 samples, the output differs from off) or steps as before (bit-identical). "
          << "Factory presets: in the 512 library (the earlier ones kept exactly), and how many bring a modulator.\n\n"
          << "| Effect | Group | Controls | M targets | New in TB6 | D3 smoothed / moving controls | Library presets (earlier kept, with a modulator) |\n|---|---|---|---|---|---|---|\n";
        d << "\n## Each control\n\n| Effect | # | Control | Kind | New | D3 |\n|---|---|---|---|---|---|\n";
        for (int ti = 1; ti < (int) FxType::Count; ++ti)
        {
            const auto t = (FxType) ti;
            if (! isBuiltinFx (t)) continue;
            const auto& ps = fxParams (t);
            int targets = 0, newOnes = 0, moving = 0, smoothed = 0;
            std::string newNames;
            for (int i = 0; i < (int) ps.size() && i < kFxParams; ++i)
            {
                const auto& pi = ps[(size_t) i];
                const bool isNew = i >= fxFirstNewParam (t);
                targets += pi.target(); newOnes += isNew;
                if (isNew) newNames += (newNames.empty() ? "" : ", ") + pi.name;
                std::string kind = pi.hidden ? "hidden" : pi.setting ? "set" : pi.toggle ? "S, M" : "M";
                std::string dd = "-";
                if (pi.target() && ! pi.toggle)
                {
                    const int m = fxSmoothsMoves (t) ? d3Smooths (t, i) : 0;
                    ++moving; smoothed += m == 1;
                    dd = m == 1 ? "smoothed" : m == 2 ? "not judged (no effect here)" : ("unchanged" + std::string (fxSmoothsMoves (t) ? " - " + reason (t, pi.name) : ""));
                }
                d << "| " << fxName (t) << " | " << (i + 1) << " | " << esc (pi.name) << " | " << kind << " | " << (isNew ? "new" : "") << " | " << dd << " |\n";
            }
            o << "| " << fxName (t) << " | " << fxCategoryName (fxCategory (t)) << " | " << ps.size() << " | " << targets << " | " << (newOnes ? newNames : "-")
              << " | " << smoothed << " / " << moving << (fxSmoothsMoves (t) ? "" : " (not a D3 effect)") << " | " << libCount[ti] << " (" << legacyCount[ti] << ", " << libMods[ti] << ") |\n";
        }
        o << d.str()
          << "\nNotes: TIME on the delays, BITS / RATE on DRIVE and PHAT CRUSHER's crushing step exactly as before on purpose (tape pitch movement, vintage "
          << "quantisation and aliasing are character - TB6 D3); a control reported \"steps as before\" on a D3 effect is one of these or a choice "
          << "that has no in-between. Editable movement shapes for the modulation effects come from the modulators (a DRAWN LFO, an MSEG, a STEPPER) "
          << "routed to their RATE / DEPTH / MIX; their own LFOs are as before.\n";
        write (dir + "/FX_CAPABILITY_MATRIX.md", o.str());
    }

    // ---- the modulation destination matrix
    {
        std::ostringstream o;
        o << header << "# Paula's Revenge - Test Build 6: modulation destination matrix\n\n"
          << kMods << " modulators (D8), " << kModRoutes << " routes each (" << kMods * kModRoutes << "). Every source reaches every destination: a route is "
          << "(destination, control, amount -1 .. 1 of the control's range), whatever the source.\n\n| Destination / source | ";
        std::vector<std::string> dests = { "Built-in effect controls (M) in any slot", "Plug-in parameters in any slot", "Track VOLUME / SEND A / SEND B (x0 .. x2)" };
        for (int s = 1; s < (int) ModSource::Count; ++s) o << modSourceName ((ModSource) s) << " | ";
        o << "\n|---|"; for (int s = 1; s < (int) ModSource::Count; ++s) o << "---|";
        o << "\n";
        for (size_t k = 0; k < dests.size(); ++k)
        {
            o << "| " << dests[k] << " | ";
            for (int s = 1; s < (int) ModSource::Count; ++s) o << "yes" << " | ";
            o << "\n";
        }
        int tracks = kMixTracks, slots = kTotalSlots, targets = 0;
        for (int ti = 1; ti < (int) FxType::Count; ++ti) if (isBuiltinFx ((FxType) ti)) for (const auto& pi : fxParams ((FxType) ti)) targets += pi.target();
        o << "\n(The table's rows are destinations; read \"yes\" as: a modulator of that source can be routed there.)\n\n"
          << "- Effect slots: " << slots << " (" << kChannelInserts << " inserts on each of tracks 1-" << tracks << ", " << kReturns << " returns, " << kGroups << " groups and the master; "
          << kInstInserts << " on each of " << kMixInstruments << " instruments); built-in effect controls offered as targets: " << targets << " across the built-in effects.\n"
          << "- A MACRO is a source (its knob, moved by hand or by its automation lane), not a destination of the modulators.\n"
          << "- Instrument MACRO knobs (" << kInstMacros << " each, " << kInstMacroRoutes << " routes) route to the same effect controls.\n"
          << "- Not targets: a control marked **set** or **hidden** in FX_CAPABILITY_MATRIX.md (the GATE's mode and steps).\n"
          << "- A FOLLOWER or ENV follows a track's notes / level; a factory FX preset's modulators load only into free modulators (WP10).\n";
        write (dir + "/MODULATION_DESTINATION_MATRIX.md", o.str());
    }

    // ---- the factory inventories
    {
        std::ostringstream o;
        const auto& tl = tableFactoryPresets();
        o << header << "# Paula's Revenge - Test Build 6: factory TABLE preset inventory (" << tl.size() << ")\n\n| # | Name | Category | Suits | Rows | Speed | New commands | Description |\n|---|---|---|---|---|---|---|---|\n";
        int i = 0;
        for (const auto& p : tl)
        {
            int rows = 0; for (int r = 0; r < kTableRows; ++r) if (! (p.table.rows[r] == TableRow {})) rows = r + 1;
            o << "| " << ++i << " | " << esc (p.name) << " | " << esc (p.category) << " | " << esc (p.suits) << " | " << rows << " | " << p.table.speed << " | "
              << (p.usesNewCommands() ? "yes" : "") << " | " << esc (p.description) << " |\n";
        }
        write (dir + "/TABLE_PRESET_INVENTORY.md", o.str());
    }
    {
        std::ostringstream o;
        const auto& fl = fxLibrary();
        o << header << "# Paula's Revenge - Test Build 6: factory FX preset inventory (" << fl.size() << ")\n\n| # | Name | Effect | Style | Earlier preset | Modulators | Description |\n|---|---|---|---|---|---|---|\n";
        int i = 0;
        for (const auto& p : fl)
        {
            std::string mods;
            for (const auto& m : p.mods) mods += (mods.empty() ? "" : ", ") + modSourceName (m.source) + " (" + std::to_string (m.routes.size()) + (m.routes.size() == 1 ? " route)" : " routes)");
            o << "| " << ++i << " | " << esc (p.name) << " | " << fxName (p.type) << " | " << esc (p.category) << " | " << (p.legacy ? "yes" : "") << " | " << mods << " | " << esc (p.description) << " |\n";
        }
        write (dir + "/FX_PRESET_INVENTORY.md", o.str());
    }
    return 0;
}
