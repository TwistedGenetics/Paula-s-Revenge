// Paula's Revenge - (Test Build 6, WP10) the factory FX library (see FxLibrary.h)
#include "FxLibrary.h"
#include "DeviceMods.h"
#include "Modulation.h"
#include "Song.h"
#include <algorithm>
#include <cmath>

namespace prv
{
namespace
{
using Mods = std::vector<FxLibraryMod>;
using Rt = FxLibraryMod::Route;

const char* const kCats[] = { "DARK DNB", "REESE", "JUNGLE BREAKS", "DUB", "SAMPLER", "BASS MOD", "SPEED GARAGE", "UK GARAGE", "TECH HOUSE",
                              "DEEP HOUSE", "ATMOSPHERIC", "STEREO", "SATURATION", "RHYTHMIC", "ECHOES", "SPACES", "FILTERS", "DYNAMICS", "SPECIAL FX" };

// ---- the modulators a preset brings. Note lengths: the modulators' list (1/32 0, 1/16 1, 1/8 T 2, 1/8 3, 1/4 T 4, 1/8 D 5,
// 1/4 6, 1/4 D 7, 1/2 8, 1 BAR 9, 2 BARS 10, 4 BARS 11); shapes SINE 0, TRIANGLE 1, SAW UP 2, SAW DOWN 3, SQUARE 4, S&H 5
constexpr int D32 = 0, D16 = 1, D8T = 2, D8 = 3, D4T = 4, D8D = 5, D4 = 6, D4D = 7, D2 = 8, BAR = 9, BAR2 = 10, BAR4 = 11;
constexpr int SINE = 0, TRI = 1, SAWUP = 2, SAWDN = 3, SQUARE = 4, SH = 5;
FxLibraryMod lfo (int shape, int div, std::vector<Rt> routes)
{
    FxLibraryMod m; m.source = ModSource::Lfo;
    m.p = { { 0, shape / 5.0f }, { 1, div / 11.0f }, { 2, 1.0f } };
    m.routes = std::move (routes);
    return m;
}
FxLibraryMod lfoFree (int shape, float rate01, std::vector<Rt> routes)
{
    FxLibraryMod m; m.source = ModSource::Lfo;
    m.p = { { 0, shape / 5.0f }, { 1, rate01 }, { 2, 0.0f } };
    m.routes = std::move (routes);
    return m;
}
FxLibraryMod stepper (int div, std::vector<float> steps, std::vector<Rt> routes, float glide = 0.0f)
{
    FxLibraryMod m; m.source = ModSource::Stepper;
    m.p = { { 0, div / 11.0f }, { 1, (float) ((int) steps.size() - 1) / 15.0f }, { 2, glide } };
    m.steps = std::move (steps);
    m.routes = std::move (routes);
    return m;
}
// a FOLLOWER of track 1's level (TRACK: set it to the kick's or the bass's track)
FxLibraryMod follower (float attack, float release, float gain, std::vector<Rt> routes)
{
    FxLibraryMod m; m.source = ModSource::Follower;
    m.p = { { 0, 0.0f }, { 1, attack }, { 2, release }, { 3, gain } };
    m.routes = std::move (routes);
    return m;
}
FxLibraryMod env (float a, float d, float s, float r, std::vector<Rt> routes)
{
    FxLibraryMod m; m.source = ModSource::Env;
    m.p = { { 0, a }, { 1, d }, { 2, s }, { 3, r } };
    m.routes = std::move (routes);
    return m;
}
// a STEPPER's steps: "1 0 1 1" open / shut; anything else levels in hex digits over 12 (0 none .. 6 half .. c full)
std::vector<float> pat (const char* s)
{
    bool binary = true;
    for (const char* c = s; *c; ++c) binary &= *c == '0' || *c == '1' || *c == ' ';
    std::vector<float> v;
    for (; *s; ++s)
    {
        if (*s == ' ') continue;
        const int h = *s >= '0' && *s <= '9' ? *s - '0' : *s >= 'a' && *s <= 'f' ? 10 + *s - 'a' : 0;
        v.push_back (binary ? (float) h : std::min (1.0f, (float) h / 12.0f));
    }
    return v;
}

struct Lib
{
    std::vector<FxLibraryPreset> v;
    void add (const std::string& name, const char* cat, const std::string& desc, FxType t, std::vector<float> p, Mods mods = {})
    {
        FxLibraryPreset x; x.name = name; x.category = cat; x.description = desc; x.type = t; x.p = std::move (p); x.mods = std::move (mods);
        x.p.resize (fxParams (t).size(), 0.0f);
        v.push_back (std::move (x));
    }
};

// delay-time values: the effects' SYNC list (1/32 0 .. 1/2 8)
constexpr float S32 = 0.0f / 8, S16 = 1.0f / 8, S8T = 2.0f / 8, S16D = 3.0f / 8, S8 = 4.0f / 8, S8D = 5.0f / 8, S4 = 6.0f / 8, S4D = 7.0f / 8, S2 = 8.0f / 8;
float bits (int b) { return (float) (b - 2) / 14.0f; }        // DRIVE's BITS
float every (int n) { return (float) (n - 1) / 31.0f; }       // DRIVE's RATE: hold every n samples
float cutHz (double hz) { return (float) std::clamp (std::log (hz / 20.0) / std::log (1000.0), 0.0, 1.0); }   // FILTER CUTOFF

// ------------------------------------------------------------------------------------------------ the presets from before
std::string summary (const FxPreset& pr)
{
    // what it is set to, from its own values: the effect's first few controls as the page shows them
    const auto& ps = fxParams (pr.type);
    std::string s = std::string (fxName (pr.type)) + " (from before Test Build 6): ";
    int shown = 0;
    for (int i = 0; i < (int) ps.size() && shown < 4; ++i)
    {
        if (! ps[(size_t) i].target()) continue;
        s += (shown ? ", " : "") + ps[(size_t) i].name + " " + fxParamText (pr.type, i, pr.p.data());
        ++shown;
    }
    return s;
}
const char* legacyCategory (FxType t)
{
    switch (t)
    {
        case FxType::Vast: case FxType::Space: case FxType::Grain: return "ATMOSPHERIC";
        case FxType::Rooms: case FxType::Reverb: return "SPACES";
        case FxType::TapeEcho: case FxType::DubDelay: case FxType::Spring: return "DUB";
        case FxType::Delay: case FxType::MultiTap: case FxType::BbdDelay: return "ECHOES";
        case FxType::Chorus: case FxType::Ensemble: case FxType::Dimension: case FxType::Flanger: case FxType::Phaser: case FxType::Rotary: return "STEREO";
        case FxType::Tremolo: return "RHYTHMIC";
        case FxType::FreqShift: return "SPECIAL FX";
        case FxType::Filter: case FxType::AutoFilter: case FxType::Morph: return "FILTERS";
        case FxType::Drive: case FxType::PhatCrusher: return "SATURATION";
        case FxType::Compressor: return "DYNAMICS";
        default: return "SPECIAL FX";
    }
}
void legacy (Lib& lib)
{
    for (int t = 1; t < (int) FxType::Count; ++t)
        for (const auto& pr : fxFactoryPresets ((FxType) t))
        {
            FxLibraryPreset x; x.name = pr.name; x.type = pr.type; x.p = pr.p; x.category = legacyCategory (pr.type); x.description = summary (pr); x.legacy = true;
            lib.v.push_back (std::move (x));
        }
}

// ------------------------------------------------------------------------------------------------ FILTER (MODE, CUTOFF, RESO, MIX)
void filters (Lib& lib)
{
    auto f = [&] (const std::string& n, const char* c, const std::string& d, float mode, double hz, float reso, float mix, Mods m = {})
    { lib.add (n, c, d, FxType::Filter, { mode, cutHz (hz), reso, mix }, std::move (m)); };
    f ("LP DARK BASS", "DARK DNB", "A low-pass at 400 Hz with a little resonance: the bass with its top taken off", 0.0f, 400, 0.25f, 1.0f);
    f ("LP WARM", "DEEP HOUSE", "A gentle low-pass at 2.5 kHz: softens anything", 0.0f, 2500, 0.1f, 1.0f);
    f ("LP SUB ONLY", "FILTERS", "Only what's under 150 Hz: a sub from any bass", 0.0f, 150, 0.0f, 1.0f);
    f ("HP THIN OUT", "FILTERS", "A high-pass at 600 Hz: thins a pad or a break out of the low end", 1.0f, 600, 0.15f, 1.0f);
    f ("HP RUMBLE CUT", "FILTERS", "A high-pass at 90 Hz: cuts the rumble, keeps the body", 1.0f, 90, 0.0f, 1.0f);
    f ("BP TELEPHONE", "SPECIAL FX", "A band-pass round 1.5 kHz: the telephone / radio sound", 0.5f, 1500, 0.4f, 1.0f);
    f ("BP NASAL", "FILTERS", "A resonant band-pass at 900 Hz: a nasal, honky tone", 0.5f, 900, 0.7f, 1.0f);
    f ("LP ACID SQUELCH", "BASS MOD", "A resonant low-pass at 800 Hz with an ENV opening it on each note", 0.0f, 800, 0.85f, 1.0f,
       { env (0.0f, 0.35f, 0.0f, 0.3f, { { 1, 0.45f } }) });
    f ("LP PLUCK ENV", "FILTERS", "The low-pass opens fast on each note and closes: any sound plucked", 0.0f, 500, 0.35f, 1.0f,
       { env (0.0f, 0.25f, 0.1f, 0.25f, { { 1, 0.55f } }) });
    f ("LP WOBBLE 1/4", "DARK DNB", "A low-pass swept by a synced sine every beat: the wobble", 0.0f, 600, 0.6f, 1.0f, { lfo (SINE, D4, { { 1, 0.35f } }) });
    f ("LP WOBBLE 1/8", "DARK DNB", "A low-pass wobbling every eighth", 0.0f, 700, 0.65f, 1.0f, { lfo (SINE, D8, { { 1, 0.33f } }) });
    f ("LP WOBBLE 1/8 T", "BASS MOD", "Triplet wobble: the low-pass swept three times a beat", 0.0f, 650, 0.6f, 1.0f, { lfo (TRI, D8T, { { 1, 0.33f } }) });
    f ("LP SAW RAMPS 1/4", "BASS MOD", "The low-pass opening in saw ramps every beat", 0.0f, 400, 0.5f, 1.0f, { lfo (SAWUP, D4, { { 1, 0.45f } }) });
    f ("LP SLOW SWEEP 4 BARS", "ATMOSPHERIC", "A low-pass opening and closing over four bars: slow movement under a pad", 0.0f, 900, 0.3f, 1.0f, { lfo (SINE, BAR4, { { 1, 0.4f } }) });
    f ("LP SEQUENCED STEPS", "BASS MOD", "A STEPPER moves the low-pass to a new place every sixteenth", 0.0f, 500, 0.55f, 1.0f,
       { stepper (D16, pat ("1 c 5 0 8 2 1 4 c 6 0 9 3 1 7 2"), { { 1, 0.5f } }) });
    f ("HP RISER 4 BARS", "TECH HOUSE", "A high-pass climbing over four bars with a saw: the build before a drop", 1.0f, 30, 0.3f, 1.0f, { lfo (SAWUP, BAR4, { { 1, 0.75f } }) });
    f ("HP PUMP", "TECH HOUSE", "A high-pass that rises on each beat: the bass makes room for the kick", 1.0f, 40, 0.2f, 1.0f, { lfo (SAWDN, D4, { { 1, 0.35f } }) });
    f ("BP TALKING STEPS", "SPECIAL FX", "A resonant band-pass hopping between vowel places every eighth", 0.5f, 800, 0.75f, 1.0f,
       { stepper (D8, pat ("3 8 5 a 2 7"), { { 1, 0.4f } }, 0.3f) });
    f ("LP AUTO-WAH", "FILTERS", "The low-pass follows the track's level: louder opens it (FOLLOWER on track 1)", 0.0f, 500, 0.6f, 1.0f,
       { follower (0.15f, 0.35f, 0.6f, { { 1, 0.5f } }) });
    f ("LP DUCKED BY KICK", "DEEP HOUSE", "The low-pass closes when track 1 (the kick) plays and opens in the gaps", 0.0f, 4000, 0.2f, 1.0f,
       { follower (0.05f, 0.45f, 0.7f, { { 1, -0.4f } }) });
    f ("LP RANDOM S&H", "SPECIAL FX", "The low-pass jumps to a random place every sixteenth", 0.0f, 900, 0.5f, 1.0f, { lfo (SH, D16, { { 1, 0.35f } }) });
    f ("BP SWEEP 2 BARS", "ATMOSPHERIC", "A band-pass sweeping up and down over two bars", 0.5f, 1000, 0.5f, 1.0f, { lfo (TRI, BAR2, { { 1, 0.45f } }) });
    f ("LP HALF MIX COLOUR", "DEEP HOUSE", "Half the sound low-passed at 1 kHz: a softer colour, not a filter", 0.0f, 1000, 0.2f, 0.5f);
    f ("HP REESE TOP", "REESE", "A resonant high-pass at 250 Hz: only the reese's growl, for layering over a sub", 1.0f, 250, 0.45f, 1.0f);
    f ("LP REESE MOVEMENT", "REESE", "A low-pass breathing over a bar on a reese: slow, dark movement", 0.0f, 700, 0.45f, 1.0f, { lfo (TRI, BAR, { { 1, 0.3f } }) });
    f ("LP GARAGE BOUNCE", "SPEED GARAGE", "A resonant low-pass bouncing every eighth: the speed-garage bass", 0.0f, 450, 0.7f, 1.0f, { lfo (SAWDN, D8, { { 1, 0.4f } }) });
    f ("BP STAB FOCUS", "UK GARAGE", "A wide band-pass at 1.2 kHz: a stab or vocal pushed to the front", 0.5f, 1200, 0.25f, 1.0f);
}

// ------------------------------------------------------------------------------------------------ AUTO-FILTER and MORPH
void autoMorph (Lib& lib)
{
    // AUTO-FILTER: MODE, CUTOFF, RESO, LFO RATE, SYNC, LFO DEPTH, ENV AMOUNT, ENV SPEED, DRIVE, MIX
    auto a = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::AutoFilter, std::move (p), std::move (m)); };
    a ("TOUCH FUNK LP", "FILTERS", "The low-pass opens with the sound's own level: funky, touch-sensitive", { 0.0f, 0.35f, 0.55f, 0.5f, 1, 0.0f, 0.85f, 0.3f, 0.1f, 1.0f });
    a ("BREAK WAH", "JUNGLE BREAKS", "A band-pass wah on the break's level: every hit opens it", { 0.5f, 0.4f, 0.65f, 0.5f, 1, 0.0f, 0.8f, 0.25f, 0.1f, 1.0f });
    a ("SYNC SWEEP 1/2", "TECH HOUSE", "A low-pass swept every half bar", { 0.0f, 0.45f, 0.45f, 8.0f / 8, 1, 0.55f, 0.5f, 0.4f, 0.1f, 1.0f });
    a ("SYNC SWEEP 1/16", "BASS MOD", "A fast sixteenth sweep on a low-pass: a buzzing movement", { 0.0f, 0.4f, 0.6f, 1.0f / 8, 1, 0.45f, 0.5f, 0.4f, 0.15f, 1.0f });
    a ("DARK ENV DOWN", "DARK DNB", "Louder closes the filter: a dark, sucking movement", { 0.0f, 0.6f, 0.5f, 0.5f, 1, 0.0f, 0.1f, 0.35f, 0.25f, 1.0f });
    a ("HP ENV RISE", "TECH HOUSE", "A high-pass pushed up by the sound's level: hits get thinner", { 1.0f, 0.25f, 0.4f, 0.5f, 1, 0.0f, 0.8f, 0.3f, 0.0f, 1.0f });
    a ("BP TRIPLET WAH", "UK GARAGE", "A band-pass swept in triplets", { 0.5f, 0.45f, 0.6f, 2.0f / 8, 1, 0.5f, 0.5f, 0.4f, 0.0f, 1.0f });
    a ("SLOW FREE SWEEP", "ATMOSPHERIC", "A slow free-running low-pass sweep under a pad", { 0.0f, 0.5f, 0.35f, 0.15f, 0, 0.6f, 0.5f, 0.4f, 0.0f, 1.0f });
    a ("DRIVEN WAH", "SATURATION", "A driven band-pass wah on level: a gritty guitar-pedal feel", { 0.5f, 0.4f, 0.7f, 0.5f, 1, 0.0f, 0.85f, 0.2f, 0.6f, 1.0f });
    a ("REESE WAH", "REESE", "A low-pass wah on the reese's level, slow", { 0.0f, 0.3f, 0.55f, 0.5f, 1, 0.0f, 0.75f, 0.6f, 0.2f, 1.0f });
    a ("BOUNCY 1/8 LP", "SPEED GARAGE", "A resonant low-pass bouncing every eighth", { 0.0f, 0.35f, 0.7f, 4.0f / 8, 1, 0.6f, 0.5f, 0.4f, 0.2f, 1.0f });
    a ("DOTTED SWEEP", "DEEP HOUSE", "A gentle low-pass sweep every dotted eighth", { 0.0f, 0.5f, 0.35f, 5.0f / 8, 1, 0.4f, 0.5f, 0.4f, 0.0f, 0.8f });
    a ("BREAK HP ENV", "JUNGLE BREAKS", "A high-pass that rides up on the snare hits: a lighter, snappier break", { 1.0f, 0.2f, 0.3f, 0.5f, 1, 0.0f, 0.75f, 0.2f, 0.0f, 1.0f });
    a ("SUBTLE MOVEMENT", "DEEP HOUSE", "A little low-pass movement over a half bar, mostly dry", { 0.0f, 0.55f, 0.25f, 8.0f / 8, 1, 0.3f, 0.5f, 0.4f, 0.0f, 0.5f });
    a ("SCREAM SWEEP", "DARK DNB", "A screaming resonant low-pass sweeping every beat", { 0.0f, 0.45f, 0.92f, 6.0f / 8, 1, 0.5f, 0.5f, 0.4f, 0.3f, 1.0f });
    // MORPH: MODEL (12), MORPH, FREQ, EMPHASIS, LFO RATE, SYNC, LFO DEPTH, ENV AMOUNT, ENV SPEED, DRIVE, MIX
    auto m = [&] (const std::string& n, const char* c, const std::string& d, int model, std::vector<float> rest, Mods mods = {})
    { std::vector<float> p { model / 11.0f }; p.insert (p.end(), rest.begin(), rest.end()); lib.add (n, c, d, FxType::Morph, std::move (p), std::move (mods)); };
    m ("VOWEL REESE", "REESE", "AH to EE moved by its LFO every half bar: a talking reese", 0, { 0.3f, 0.5f, 0.6f, 1.0f, 1, 0.6f, 0.5f, 0.4f, 0.15f, 1.0f });
    m ("OH-AH BASS", "BASS MOD", "OH to AH with each note's level: a mouthy bass", 1, { 0.2f, 0.45f, 0.65f, 0.4f, 1, 0.0f, 0.85f, 0.3f, 0.1f, 1.0f });
    m ("TALK BOX STEPS", "SPECIAL FX", "TALK moved through vowels by a STEPPER every eighth", 3, { 0.3f, 0.5f, 0.7f, 0.4f, 1, 0.0f, 0.5f, 0.4f, 0.0f, 1.0f },
      { stepper (D8, pat ("1 6 3 9 0 5"), { { 1, 0.6f } }, 0.2f) });
    m ("COMB FLANGE", "STEREO", "The COMB model swept slowly: a metallic flange", 5, { 0.4f, 0.5f, 0.6f, 0.2f, 0, 0.7f, 0.5f, 0.4f, 0.0f, 0.7f });
    m ("WAH PEDAL", "FILTERS", "WAH on the sound's level: a pedal wah", 6, { 0.2f, 0.5f, 0.65f, 0.4f, 1, 0.0f, 0.9f, 0.25f, 0.1f, 1.0f });
    m ("ACID MORPH 1/16", "BASS MOD", "ACID moved every sixteenth: a squelchy sequence", 7, { 0.3f, 0.45f, 0.8f, 1.0f / 8, 1, 0.5f, 0.5f, 0.3f, 0.2f, 1.0f });
    m ("BELL TONES", "ATMOSPHERIC", "BELLS morphing slowly: a ringing, glassy colour", 9, { 0.5f, 0.55f, 0.7f, 0.15f, 0, 0.4f, 0.5f, 0.4f, 0.0f, 0.6f });
    m ("DARK SCREAM BASS", "DARK DNB", "SCREAM on the level, driven: a dark, shouting bass", 10, { 0.3f, 0.45f, 0.8f, 0.4f, 1, 0.0f, 0.8f, 0.3f, 0.4f, 1.0f });
    m ("DARK TO BRIGHT 2 BARS", "ATMOSPHERIC", "DARK > BRIGHT over two bars: a slow opening", 11, { 0.0f, 0.5f, 0.5f, 0.5f, 1, 0.0f, 0.5f, 0.4f, 0.0f, 1.0f },
      { lfo (TRI, BAR2, { { 1, 0.5f } }) });
    m ("PHASER MORPH", "STEREO", "The PHASER model's notches sliding with an LFO", 4, { 0.5f, 0.5f, 0.6f, 0.3f, 0, 0.6f, 0.5f, 0.4f, 0.0f, 0.6f });
    m ("LOW-HIGH SWEEP", "TECH HOUSE", "LOW > HIGH swept every bar", 8, { 0.2f, 0.5f, 0.4f, 1.0f, 1, 0.6f, 0.5f, 0.4f, 0.0f, 1.0f });
    m ("OO-EE GARAGE", "UK GARAGE", "OO to EE on each hit: a vocal-like garage stab", 2, { 0.2f, 0.5f, 0.6f, 0.4f, 1, 0.0f, 0.8f, 0.3f, 0.0f, 1.0f });
    m ("VOWEL BREAK", "JUNGLE BREAKS", "AH to EE on the break's hits: a talking break", 0, { 0.1f, 0.5f, 0.5f, 0.4f, 1, 0.0f, 0.75f, 0.25f, 0.1f, 0.8f });
    m ("FOLLOWED TALK", "BASS MOD", "TALK moved by track 1's level (FOLLOWER): another part makes the bass speak", 3, { 0.2f, 0.5f, 0.7f, 0.4f, 1, 0.0f, 0.5f, 0.4f, 0.1f, 1.0f },
      { follower (0.1f, 0.4f, 0.6f, { { 1, 0.6f } }) });
}

// ------------------------------------------------------------------------------------------------ DRIVE and PHAT CRUSHER
void drives (Lib& lib)
{
    // DRIVE: DRIVE, BITS, RATE, TONE, MIX (the bitcrusher exactly as it is: these only set it)
    auto d = [&] (const std::string& n, const char* c, const std::string& ds, float drive, int b, int ev, float tone, float mix, Mods m = {})
    { lib.add (n, c, ds, FxType::Drive, { drive, bits (b), every (ev), tone, mix }, std::move (m)); };
    d ("12-BIT 26K SAMPLER", "SAMPLER", "12 bits, every second sample at 48 kHz: the crunch of the classic 12-bit drum machines", 0.1f, 12, 2, 0.7f, 1.0f);
    d ("12-BIT 40K MPC", "SAMPLER", "12 bits at full rate with a gentle tone: the warm grit of the old 12-bit MPC", 0.12f, 12, 1, 0.8f, 1.0f);
    d ("8-BIT 28K AMIGA", "SAMPLER", "8 bits, a held sample every two: the Amiga's sound", 0.05f, 8, 2, 0.75f, 1.0f);
    d ("8-BIT 16K DUSTY", "SAMPLER", "8 bits, every third sample: dusty, aliased, lo-fi", 0.1f, 8, 3, 0.6f, 1.0f);
    d ("S950 GRIT", "SAMPLER", "12 bits, every second sample, darker tone: the S950's filtered grit", 0.15f, 12, 2, 0.55f, 1.0f);
    d ("4-BIT DESTROY", "SAMPLER", "4 bits and a held sample every four: destroyed", 0.2f, 4, 4, 0.7f, 1.0f);
    d ("6-BIT CRUNCH HALF", "SAMPLER", "6 bits at half mix: crunch under the clean sound", 0.1f, 6, 1, 1.0f, 0.5f);
    d ("RATE CRUSH ONLY", "SAMPLER", "No bit loss, a sample held every six: metallic aliasing", 0.0f, 16, 6, 1.0f, 1.0f);
    d ("TELEPHONE CRUSH", "SPECIAL FX", "Every eighth sample held, 8 bits, dark: a broken phone", 0.3f, 8, 8, 0.35f, 1.0f);
    d ("WARM DRIVE", "SATURATION", "A little drive, full bits: warmth without crushing", 0.25f, 16, 1, 0.85f, 1.0f);
    d ("HOT DRIVE", "SATURATION", "Driven hard, full bits, tone a little darker", 0.55f, 16, 1, 0.7f, 1.0f);
    d ("FUZZ", "SATURATION", "Maximum drive: a square-ish fuzz", 0.9f, 16, 1, 0.65f, 1.0f);
    d ("PARALLEL DRIVE", "SATURATION", "Hard drive at 40% mix: weight without losing the original", 0.7f, 16, 1, 0.75f, 0.4f);
    d ("BASS GRIT", "DARK DNB", "Medium drive, 10 bits: grit on a reese or sub", 0.45f, 10, 1, 0.8f, 0.8f);
    d ("BREAK CRUNCH", "JUNGLE BREAKS", "Drive and 12 bits on a break: hits with teeth", 0.35f, 12, 1, 0.75f, 1.0f);
    d ("BREAK DUST 26K", "JUNGLE BREAKS", "12 bits at half rate, a touch of drive: an old-sampler break", 0.2f, 12, 2, 0.65f, 1.0f);
    d ("CRUSH SWEEP 1 BAR", "SAMPLER", "The RATE crush swept over a bar by an LFO: the aliasing opens and closes", 0.1f, 12, 1, 0.8f, 1.0f, { lfo (TRI, BAR, { { 2, 0.2f } }) });
    d ("BITS STEPPED 1/8", "SAMPLER", "A STEPPER changes the bit depth every eighth: a stepped lo-fi", 0.1f, 10, 1, 0.8f, 1.0f, { stepper (D8, pat ("0 5 2 8 1 6 3 9"), { { 1, -0.5f } }) });
    d ("DRIVE ON THE BEAT", "TECH HOUSE", "Drive rising with each beat: an LFO saw on DRIVE", 0.2f, 16, 1, 0.8f, 1.0f, { lfo (SAWDN, D4, { { 0, 0.4f } }) });
    d ("DRIVE FOLLOWS KICK", "DARK DNB", "Track 1's level pushes the drive up: harder when the kick hits", 0.25f, 16, 1, 0.75f, 1.0f, { follower (0.05f, 0.3f, 0.6f, { { 0, 0.45f } }) });
    d ("CASSETTE GRIME", "SAMPLER", "A little drive, 14 bits, dark tone: a worn tape copy", 0.2f, 14, 1, 0.5f, 1.0f);
    d ("DEEP WARMTH", "DEEP HOUSE", "Very light drive, slightly dark: an analogue warmth on chords", 0.15f, 16, 1, 0.7f, 0.7f);
    d ("SQUASHED 1-BIT LOOK", "SPECIAL FX", "2 bits: every sound turned to a buzzing pulse", 0.3f, 2, 1, 0.6f, 0.6f);
    d ("SPEED GARAGE GRIT", "SPEED GARAGE", "Drive at 10 bits on a bass: the hard-edged garage bass", 0.5f, 10, 1, 0.85f, 1.0f);
    d ("LO-FI HATS", "UK GARAGE", "8 bits, every second sample, bright tone: crunchy hats", 0.05f, 8, 2, 1.0f, 0.8f);
    d ("DIRTY REESE", "REESE", "Heavy drive with a darker tone on a reese", 0.65f, 16, 1, 0.6f, 0.9f);
    // PHAT CRUSHER: TUBE, MECH, CUTOFF, RES, COMPRESS, PHAT, VOLUME, MIX
    auto p = [&] (const std::string& n, const char* c, const std::string& ds, std::vector<float> v, Mods m = {}) { lib.add (n, c, ds, FxType::PhatCrusher, std::move (v), std::move (m)); };
    p ("REESE FATTENER", "REESE", "Tube and a little mech, a dark low-pass, squashed: a fat reese", { 0.5f, 0.2f, 0.7f, 0.25f, 0.5f, 1, 0.7f, 1.0f });
    p ("BREAK SMASHER", "JUNGLE BREAKS", "Mech drive and heavy compression: a smashed break", { 0.2f, 0.6f, 1.0f, 0.2f, 0.75f, 0, 0.68f, 1.0f });
    p ("SUB WARMER", "BASS MOD", "Tube only, PHAT on, gentle: a warmer sub", { 0.35f, 0.0f, 0.85f, 0.1f, 0.3f, 1, 0.72f, 1.0f });
    p ("DARK SQUASH 2", "DARK DNB", "Both drives, a low cutoff with resonance: a dark, squashed growl", { 0.6f, 0.5f, 0.55f, 0.45f, 0.6f, 1, 0.66f, 1.0f });
    p ("PARALLEL GRIT", "SATURATION", "Hard mech at 35% mix: grit underneath", { 0.1f, 0.85f, 1.0f, 0.2f, 0.5f, 0, 0.7f, 0.35f });
    p ("CHORD SATURATION", "DEEP HOUSE", "Gentle tube, open filter: warm chords", { 0.3f, 0.0f, 1.0f, 0.1f, 0.2f, 0, 0.74f, 0.8f });
    p ("SPEED GARAGE BASS BOX", "SPEED GARAGE", "Tube and mech with a resonant low-pass: the punchy garage bass", { 0.45f, 0.35f, 0.65f, 0.55f, 0.45f, 1, 0.7f, 1.0f });
    p ("KICK THUMP", "TECH HOUSE", "Tube, PHAT, compression: a thicker kick", { 0.4f, 0.1f, 0.8f, 0.2f, 0.55f, 1, 0.7f, 1.0f });
    p ("FILTER BREATH 1 BAR", "BASS MOD", "The low-pass breathing over a bar on a fattened bass", { 0.45f, 0.2f, 0.6f, 0.4f, 0.45f, 1, 0.7f, 1.0f }, { lfo (SINE, BAR, { { 2, 0.25f } }) });
    p ("TAPE SATURATE", "SATURATION", "Light tube, slight low-pass, compressed: a tape-like glue", { 0.25f, 0.05f, 0.85f, 0.1f, 0.35f, 0, 0.73f, 1.0f });
    p ("NEURO GRIND", "DARK DNB", "Mech at full with a resonant cutoff moved every eighth by a STEPPER", { 0.3f, 0.9f, 0.6f, 0.6f, 0.6f, 0, 0.64f, 1.0f },
      { stepper (D8, pat ("4 9 2 7 5 a 1 6"), { { 2, 0.3f } }) });
}

// ------------------------------------------------------------------------------------------------ COMPRESSOR
void dynamics (Lib& lib)
{
    // THRESH, RATIO, ATTACK, RELEASE, MAKEUP, MIX, DETECT (0 PEAK / 1 RMS), KNEE, SC FILTER
    auto c = [&] (const std::string& n, const char* cat, const std::string& d, std::vector<float> v, Mods m = {}) { lib.add (n, cat, d, FxType::Compressor, std::move (v), std::move (m)); };
    c ("BUS GLUE RMS", "DYNAMICS", "RMS detection, 2:1, slow attack, soft knee: holds a mix together", { 0.7f, 0.05f, 0.55f, 0.45f, 0.1f, 1.0f, 1, 0.4f, 0.0f });
    c ("DRUM PUNCH", "JUNGLE BREAKS", "A 4:1 with a slow attack: the hits get through, the tails come up", { 0.55f, 0.16f, 0.6f, 0.35f, 0.2f, 1.0f, 0, 0.0f, 0.0f });
    c ("BREAK SQUASH", "JUNGLE BREAKS", "Fast and hard on a break: the ghost notes come up", { 0.4f, 0.5f, 0.15f, 0.3f, 0.4f, 1.0f, 0, 0.0f, 0.0f });
    c ("BREAK PARALLEL CRUSH", "JUNGLE BREAKS", "Very hard compression at 40%: the break thick and loud underneath", { 0.3f, 0.9f, 0.1f, 0.25f, 0.5f, 0.4f, 0, 0.0f, 0.0f });
    c ("BASS SC FILTER", "DARK DNB", "Hears only above 120 Hz: the sub doesn't pump the reese's top", { 0.5f, 0.25f, 0.3f, 0.4f, 0.15f, 1.0f, 0, 0.25f, 0.5f });
    c ("REESE LEVELLER", "REESE", "RMS, 3:1, soft: evens a reese out", { 0.55f, 0.1f, 0.4f, 0.5f, 0.15f, 1.0f, 1, 0.5f, 0.3f });
    c ("VOCAL LEVELLER", "UK GARAGE", "RMS, soft knee, medium release: a vocal kept in place", { 0.6f, 0.12f, 0.35f, 0.45f, 0.15f, 1.0f, 1, 0.6f, 0.4f });
    c ("SNAPPY TRANSIENTS", "TECH HOUSE", "A slow attack, fast release: the snap of each hit stays", { 0.5f, 0.2f, 0.7f, 0.15f, 0.2f, 1.0f, 0, 0.1f, 0.2f });
    c ("LIMIT-ISH PEAK", "DYNAMICS", "A fast 20:1 peak catcher near the top (not a limiter)", { 0.85f, 1.0f, 0.0f, 0.3f, 0.05f, 1.0f, 0, 0.0f, 0.0f });
    c ("SOFT KNEE SMOOTH", "DYNAMICS", "A wide 24 dB soft knee at 3:1: barely there, always working", { 0.6f, 0.1f, 0.4f, 0.4f, 0.1f, 1.0f, 1, 1.0f, 0.0f });
    c ("PUMPING HOUSE", "DEEP HOUSE", "Hard and slow-releasing: the whole sound breathes with the beat", { 0.35f, 0.5f, 0.2f, 0.65f, 0.35f, 1.0f, 0, 0.0f, 0.0f });
    c ("KICK-DUCKED PAD", "DEEP HOUSE", "The THRESH dropped by track 1's level: the pad ducks under the kick", { 0.8f, 0.6f, 0.2f, 0.5f, 0.0f, 1.0f, 0, 0.0f, 0.0f },
      { follower (0.05f, 0.45f, 0.8f, { { 0, -0.5f } }) });
    c ("GARAGE SHUFFLE PUMP", "UK GARAGE", "A STEPPER drops the THRESH on a shuffled pattern: a rhythmic pump", { 0.75f, 0.5f, 0.2f, 0.4f, 0.0f, 1.0f, 0, 0.0f, 0.0f },
      { stepper (D16, pat ("1 0 0 1 0 0 1 0 1 0 0 1 0 0 1 0"), { { 0, -0.35f } }) });
    c ("SUB CONTROL", "BASS MOD", "Slow RMS control of a sub: steady low end", { 0.5f, 0.15f, 0.6f, 0.6f, 0.12f, 1.0f, 1, 0.3f, 0.0f });
    c ("HAT TAMER", "UK GARAGE", "Hears above 500 Hz: the hats evened out, the low end untouched", { 0.5f, 0.25f, 0.2f, 0.3f, 0.1f, 1.0f, 0, 0.2f, 1.0f });
    c ("DARK DNB BUS", "DARK DNB", "RMS 4:1 with the detector high-passed: drums and bass glued without pumping", { 0.55f, 0.16f, 0.45f, 0.4f, 0.15f, 1.0f, 1, 0.3f, 0.45f });
    c ("SPEED GARAGE SMACK", "SPEED GARAGE", "Fast, hard and made up: a loud, smacking groove", { 0.4f, 0.6f, 0.1f, 0.3f, 0.45f, 1.0f, 0, 0.0f, 0.2f });
    c ("TECH PARALLEL", "TECH HOUSE", "Hard compression at half mix: weight under the drums", { 0.35f, 0.7f, 0.2f, 0.35f, 0.4f, 0.5f, 0, 0.0f, 0.3f });
    c ("BREAK GLUE SOFT", "DYNAMICS", "RMS, 2:1, soft knee, the detector high-passed: a break held together without its kick pumping it", { 0.6f, 0.05f, 0.5f, 0.4f, 0.1f, 1.0f, 1, 0.5f, 0.4f });
    c ("SLOW SWELL", "ATMOSPHERIC", "A long release on a slow attack: the tails swell up behind the hits", { 0.45f, 0.4f, 0.8f, 0.85f, 0.3f, 1.0f, 1, 0.3f, 0.0f });
}

// ------------------------------------------------------------------------------------------------ DELAYS
void delays (Lib& lib)
{
    // DELAY: TIME, SYNC, FEEDBACK, TONE, PING, MIX
    auto dl = [&] (const std::string& n, const char* c, const std::string& d, float time, float fb, float tone, bool ping, float mix, Mods m = {})
    { lib.add (n, c, d, FxType::Delay, { time, 1, fb, tone, ping ? 1.0f : 0.0f, mix }, std::move (m)); };
    struct T { const char* tn; float t; };
    const T times[] = { { "1/8 D", S8D }, { "1/4", S4 }, { "1/8", S8 }, { "1/16 D", S16D }, { "1/4 D", S4D } };
    for (const auto& t : times)
    {
        const std::string n (t.tn);
        dl ("ECHO " + n + " CLEAN", "ECHOES", "A clean " + n + " echo, a few repeats", t.t, 0.35f, 0.8f, false, 0.25f);
        dl ("ECHO " + n + " PING-PONG", "STEREO", "A " + n + " echo bouncing left and right", t.t, 0.45f, 0.65f, true, 0.3f);
        dl ("ECHO " + n + " DARK", "DUB", "A dark " + n + " echo with long feedback: each repeat duller", t.t, 0.6f, 0.3f, false, 0.3f);
    }
    dl ("SLAPBACK", "ECHOES", "A single short slap (1/32), no feedback", S32, 0.0f, 0.8f, false, 0.3f);
    dl ("DOUBLER 1/32", "STEREO", "A very short ping-pong: a widened double", S32, 0.1f, 0.9f, true, 0.35f);
    dl ("TRIPLET BOUNCE", "UK GARAGE", "A 1/8 T ping-pong: swung echoes for garage", S8T, 0.4f, 0.7f, true, 0.3f);
    dl ("HALF BAR WASH", "ATMOSPHERIC", "1/2-note echoes, long and dark: a wash behind everything", S2, 0.75f, 0.35f, true, 0.3f);
    dl ("THROW DELAY 1/4", "DUB", "MIX at 0 with a STEPPER throwing the last beat into the 1/4 echo every bar", S4, 0.55f, 0.5f, true, 0.0f,
        { stepper (D4, pat ("0 0 0 1"), { { 5, 0.5f } }) });
    dl ("DUCKED ECHO", "TECH HOUSE", "A 1/8 D echo that ducks while track 1 plays and blooms in the gaps", S8D, 0.45f, 0.65f, true, 0.35f,
        { follower (0.05f, 0.5f, 0.8f, { { 5, -0.35f } }) });
    dl ("FILTERED ECHO SWEEP", "DUB", "A 1/4 echo whose TONE sweeps over two bars", S4, 0.55f, 0.5f, false, 0.3f, { lfo (TRI, BAR2, { { 3, 0.35f } }) });
    // DUB DELAY: TIME, SYNC, FEEDBACK, FILTER, RESO, DRIVE, HOLD, PING, WOBBLE, MIX
    auto dub = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> v, Mods m = {}) { lib.add (n, c, d, FxType::DubDelay, std::move (v), std::move (m)); };
    dub ("KING TUBBY 1/4 D", "DUB", "A dark 1/4 D dub echo, a little resonance and drive", { S4D, 1, 0.7f, 0.35f, 0.35f, 0.35f, 0, 1, 0.15f, 0.35f });
    dub ("STEPPERS ECHO", "DUB", "A 1/8 D ping-pong dub echo for steppers", { S8D, 1, 0.65f, 0.45f, 0.3f, 0.3f, 0, 1, 0.1f, 0.3f });
    dub ("SNARE THROW SPACE", "DUB", "A long, bright 1/4 echo for thrown snares (use with !xy)", { S4, 1, 0.8f, 0.6f, 0.25f, 0.2f, 0, 1, 0.1f, 0.0f });
    dub ("RUNAWAY FEEDBACK", "DUB", "Feedback past 100%: it builds on itself until you pull it back (watch the level)", { S4D, 1, 0.95f, 0.4f, 0.4f, 0.4f, 0, 1, 0.2f, 0.3f });
    dub ("WOBBLY TAPE DUB", "DUB", "A 1/4 dub echo with lots of WOBBLE: a worn tape machine", { S4, 1, 0.65f, 0.4f, 0.3f, 0.3f, 0, 0, 0.6f, 0.3f });
    dub ("DARK DNB TAIL", "DARK DNB", "A low, dark 1/8 D echo behind a snare or stab", { S8D, 1, 0.55f, 0.2f, 0.4f, 0.4f, 0, 1, 0.1f, 0.25f });
    dub ("BRISTOL SPACE ECHO", "DARK DNB", "A 1/4 D echo, dark and driven, resonance up: the deep, cavernous Bristol sound", { S4D, 1, 0.75f, 0.25f, 0.55f, 0.5f, 0, 1, 0.2f, 0.3f });
    dub ("FILTER SWEEP DUB", "DUB", "The echo's FILTER swept by a slow LFO: the dub sound moving", { S4D, 1, 0.75f, 0.4f, 0.5f, 0.3f, 0, 1, 0.1f, 0.3f }, { lfo (SINE, BAR2, { { 3, 0.4f } }) });
    dub ("HOLD THROWS", "DUB", "A STEPPER holds the echo for the last beat of every two bars: a frozen repeat", { S8, 1, 0.6f, 0.45f, 0.3f, 0.3f, 0, 1, 0.1f, 0.3f },
         { stepper (D2, pat ("0 0 0 1"), { { 6, 1.0f } }) });
    dub ("JUNGLE DUB STAB", "JUNGLE BREAKS", "A short 1/16 D dub echo for stabs over breaks", { S16D, 1, 0.5f, 0.5f, 0.3f, 0.25f, 0, 1, 0.1f, 0.25f });
    dub ("UK GARAGE DUB", "UK GARAGE", "A 1/8 T ping-pong dub echo for vocals", { S8T, 1, 0.55f, 0.55f, 0.25f, 0.2f, 0, 1, 0.1f, 0.25f });
    dub ("DEEP HOUSE DUB CHORD", "DEEP HOUSE", "A soft 1/8 D echo for dub chords, filtered and warm", { S8D, 1, 0.6f, 0.4f, 0.2f, 0.15f, 0, 1, 0.1f, 0.3f });
    dub ("TECH DUB 1/16", "TECH HOUSE", "A tight 1/16 dub echo, driven", { S16, 1, 0.55f, 0.55f, 0.3f, 0.45f, 0, 1, 0.05f, 0.25f });
    dub ("RESONANT DUB", "DUB", "Resonance high on the echo's filter: each repeat whistles", { S4, 1, 0.65f, 0.45f, 0.8f, 0.25f, 0, 1, 0.1f, 0.3f });
    dub ("DUCKED DUB", "DUB", "The dub echo ducks under track 1 (the kick or the vocal)", { S4D, 1, 0.7f, 0.4f, 0.35f, 0.3f, 0, 1, 0.15f, 0.4f },
         { follower (0.05f, 0.5f, 0.8f, { { 9, -0.4f } }) });
    dub ("SIREN SPACE", "DUB", "A short, bright, high-feedback echo for sirens", { S16D, 1, 0.8f, 0.7f, 0.3f, 0.2f, 0, 1, 0.1f, 0.3f });
    dub ("ROCKERS ECHO", "DUB", "A warm 1/8 echo, mono, for rockers", { S8, 1, 0.6f, 0.4f, 0.25f, 0.3f, 0, 0, 0.1f, 0.3f });
    dub ("DIRTY DUB", "SATURATION", "The echo driven hard: each repeat gets dirtier", { S4D, 1, 0.65f, 0.4f, 0.35f, 0.85f, 0, 1, 0.1f, 0.3f });
    dub ("SPEED GARAGE DUB", "SPEED GARAGE", "A 1/8 D ping-pong dub echo for organ stabs", { S8D, 1, 0.5f, 0.5f, 0.3f, 0.3f, 0, 1, 0.05f, 0.25f });
    dub ("SHORT DUB SLAP", "DUB", "A 1/16 dub slap: a rough doubling", { S16, 1, 0.2f, 0.5f, 0.2f, 0.4f, 0, 0, 0.1f, 0.3f });
    dub ("ENDLESS DUB", "ATMOSPHERIC", "1/2-note dub echoes nearly forever: a decaying wash", { S2, 1, 0.88f, 0.35f, 0.3f, 0.2f, 0, 1, 0.25f, 0.3f });
    dub ("DUB WOBBLE STEPS", "DUB", "The WOBBLE moved in steps every bar: the echo drifts out of shape and back", { S4D, 1, 0.65f, 0.4f, 0.3f, 0.3f, 0, 1, 0.2f, 0.3f },
         { stepper (BAR, pat ("1 5 0 8"), { { 8, 0.5f } }) });
    dub ("SNARE DUB TAIL", "DUB", "A 1/4 D dub echo, bright and resonant, on a snare send", { S4D, 1, 0.7f, 0.55f, 0.5f, 0.2f, 0, 1, 0.1f, 0.0f });
    dub ("VOCAL DUB 1/4", "UK GARAGE", "A clean, filtered 1/4 echo for vocal throws", { S4, 1, 0.55f, 0.6f, 0.2f, 0.1f, 0, 1, 0.05f, 0.0f });
    dub ("JUNGLE STEPPER ECHO", "JUNGLE BREAKS", "A 1/8 ping-pong dub echo with its MIX stepped: echoes on some sixteenths", { S8, 1, 0.55f, 0.45f, 0.3f, 0.3f, 0, 1, 0.1f, 0.0f },
         { stepper (D16, pat ("0 0 1 0 0 0 0 1 0 0 1 0 0 1 0 0"), { { 9, 0.4f } }) });
    // BBD DELAY: TIME, SYNC, FEEDBACK, MOD RATE, MOD DEPTH, AGE, DRIVE, WIDTH, MIX
    auto bbd = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> v, Mods m = {}) { lib.add (n, c, d, FxType::BbdDelay, std::move (v), std::move (m)); };
    bbd ("BBD CHORUS ECHO", "STEREO", "A short BBD echo with modulation: a chorused doubling", { 0.35f, 0, 0.2f, 0.4f, 0.4f, 0.3f, 0.2f, 0.8f, 0.35f });
    bbd ("BBD DARK 1/4", "DUB", "A synced 1/4 BBD echo, aged and dark", { S4, 1, 0.55f, 0.25f, 0.2f, 0.7f, 0.3f, 0.6f, 0.3f });
    bbd ("BBD SPACE 1/8 D", "ECHOES", "A 1/8 D BBD echo, wide", { S8D, 1, 0.5f, 0.3f, 0.25f, 0.4f, 0.25f, 0.9f, 0.3f });
    bbd ("BBD WARBLE", "ATMOSPHERIC", "Lots of modulation on long repeats: a seasick echo", { 0.7f, 0, 0.6f, 0.2f, 0.75f, 0.5f, 0.2f, 0.7f, 0.3f });
    bbd ("BBD SELF-OSC", "SPECIAL FX", "Feedback near the edge: the echo sings on its own (pull MIX down to stop)", { 0.45f, 0, 0.92f, 0.3f, 0.3f, 0.4f, 0.4f, 0.5f, 0.3f });
    bbd ("BBD DRIVEN SLAP", "SATURATION", "A short slap, driven: a gritty doubling", { 0.25f, 0, 0.1f, 0.3f, 0.15f, 0.4f, 0.75f, 0.5f, 0.35f });
    bbd ("BBD DEEP HOUSE", "DEEP HOUSE", "A soft 1/8 D BBD echo for chords", { S8D, 1, 0.45f, 0.3f, 0.3f, 0.5f, 0.1f, 0.8f, 0.25f });
    bbd ("BBD REESE THICKENER", "REESE", "A very short modulated BBD on a reese: wider, thicker", { 0.15f, 0, 0.15f, 0.35f, 0.5f, 0.3f, 0.2f, 1.0f, 0.4f });
    bbd ("BBD JUNGLE PAD", "JUNGLE BREAKS", "A long, aged BBD echo for pads over breaks", { S4D, 1, 0.65f, 0.25f, 0.35f, 0.6f, 0.2f, 0.8f, 0.3f });
    bbd ("BBD GARAGE TRIPLET", "UK GARAGE", "A 1/8 T BBD echo", { S8T, 1, 0.45f, 0.3f, 0.2f, 0.4f, 0.15f, 0.8f, 0.25f });
    bbd ("BBD AGE SWEEP", "SAMPLER", "The AGE swept over two bars: the echo gets older and newer", { S4, 1, 0.55f, 0.3f, 0.25f, 0.4f, 0.2f, 0.7f, 0.3f }, { lfo (TRI, BAR2, { { 5, 0.4f } }) });
    bbd ("BBD SHORT WIDE", "STEREO", "A 20 ms BBD, wide and mixed in: a stereo spread", { 0.3f, 0, 0.0f, 0.3f, 0.2f, 0.2f, 0.1f, 1.0f, 0.4f });
    bbd ("BBD DARK DNB", "DARK DNB", "A dark, aged 1/8 D BBD echo with a little drive", { S8D, 1, 0.55f, 0.2f, 0.2f, 0.8f, 0.35f, 0.6f, 0.25f });
    bbd ("BBD TECH TICK", "TECH HOUSE", "A clean 1/16 BBD echo", { S16, 1, 0.4f, 0.25f, 0.1f, 0.2f, 0.1f, 0.7f, 0.2f });
}

void tapes (Lib& lib)
{
    // TAPE ECHO: TIME, SYNC, FEEDBACK, HEADS (7), WOW, FLUTTER, SATURATE, TONE, WEAR, SPREAD, MIX
    auto t = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> v, Mods m = {}) { lib.add (n, c, d, FxType::TapeEcho, std::move (v), std::move (m)); };
    t ("SPACE ECHO 1/4 D", "DUB", "A synced tape echo, two heads, warm and worn", { S4D, 1, 0.55f, 2.0f / 6, 0.3f, 0.3f, 0.35f, 0.5f, 0.3f, 0.5f, 0.3f });
    t ("SPACE ECHO SHORT", "ECHOES", "A short tape slap with one head", { 0.3f, 0, 0.2f, 0.0f, 0.2f, 0.2f, 0.3f, 0.6f, 0.2f, 0.4f, 0.3f });
    t ("WORN CASSETTE ECHO", "SAMPLER", "A 1/8 echo with lots of wow, flutter and wear", { S8, 1, 0.45f, 0.0f, 0.6f, 0.55f, 0.3f, 0.4f, 0.7f, 0.5f, 0.3f });
    t ("TAPE DUB THROW", "DUB", "A long dark tape echo for throws (MIX 0: use the dub send)", { S4D, 1, 0.75f, 3.0f / 6, 0.3f, 0.3f, 0.45f, 0.4f, 0.4f, 0.6f, 0.0f });
    t ("TAPE SATURATED 1/8 D", "SATURATION", "A 1/8 D tape echo driven into saturation", { S8D, 1, 0.5f, 1.0f / 6, 0.25f, 0.25f, 0.8f, 0.5f, 0.3f, 0.5f, 0.3f });
    t ("TAPE WIDE MULTIHEAD", "STEREO", "All heads, spread wide: a rhythmic tape cloud", { S4, 1, 0.5f, 6.0f / 6, 0.25f, 0.25f, 0.35f, 0.55f, 0.25f, 1.0f, 0.3f });
    t ("TAPE DEEP HOUSE", "DEEP HOUSE", "A gentle 1/8 D tape echo for chords and keys", { S8D, 1, 0.45f, 1.0f / 6, 0.2f, 0.2f, 0.25f, 0.5f, 0.2f, 0.7f, 0.25f });
    t ("TAPE JUNGLE PAD", "JUNGLE BREAKS", "A long, warm tape echo for pads and vocals over breaks", { S4D, 1, 0.65f, 2.0f / 6, 0.35f, 0.3f, 0.35f, 0.45f, 0.35f, 0.6f, 0.3f });
    t ("TAPE RUNAWAY", "DUB", "Tape feedback past 100%: it grows and saturates (pull it back)", { S4, 1, 0.92f, 2.0f / 6, 0.3f, 0.3f, 0.6f, 0.45f, 0.3f, 0.5f, 0.3f });
    t ("TAPE WOBBLE SWEEP", "ATMOSPHERIC", "The WOW swept slowly by an LFO: a drifting, seasick tape", { S4D, 1, 0.55f, 2.0f / 6, 0.3f, 0.3f, 0.3f, 0.5f, 0.3f, 0.5f, 0.3f }, { lfo (SINE, BAR4, { { 4, 0.4f } }) });
    t ("TAPE GARAGE VOCAL", "UK GARAGE", "A clean-ish 1/8 T tape echo for vocals", { S8T, 1, 0.45f, 1.0f / 6, 0.15f, 0.15f, 0.2f, 0.6f, 0.15f, 0.6f, 0.25f });
    t ("TAPE DARK DNB", "DARK DNB", "A dark, saturated 1/8 D tape echo", { S8D, 1, 0.55f, 2.0f / 6, 0.25f, 0.25f, 0.55f, 0.3f, 0.4f, 0.5f, 0.25f });
    t ("TAPE TECH SLAP", "TECH HOUSE", "A short synced tape slap", { S16, 1, 0.3f, 0.0f, 0.15f, 0.15f, 0.3f, 0.6f, 0.15f, 0.4f, 0.25f });
    t ("TAPE SPEED GARAGE", "SPEED GARAGE", "A 1/8 D tape echo for organ stabs", { S8D, 1, 0.45f, 1.0f / 6, 0.2f, 0.2f, 0.35f, 0.55f, 0.2f, 0.6f, 0.25f });
    t ("TAPE DUCKED", "DUB", "A tape echo that ducks under track 1 and swells after", { S4D, 1, 0.6f, 2.0f / 6, 0.25f, 0.25f, 0.35f, 0.5f, 0.3f, 0.5f, 0.4f },
       { follower (0.05f, 0.5f, 0.8f, { { 10, -0.4f } }) });
    t ("TAPE OLD AND BROKEN", "SAMPLER", "Maximum wear and flutter: a machine about to fail", { S4, 1, 0.5f, 1.0f / 6, 0.5f, 0.8f, 0.4f, 0.35f, 0.95f, 0.5f, 0.3f });
    t ("TAPE HALF BAR", "ATMOSPHERIC", "1/2-note tape repeats, dark and long", { S2, 1, 0.7f, 2.0f / 6, 0.3f, 0.3f, 0.35f, 0.35f, 0.35f, 0.7f, 0.3f });
    // MULTI-TAP: TIME, SYNC, PATTERN (7), TAPS (8), DECAY, FEEDBACK, SPREAD, TONE, MIX
    auto m = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> v, Mods mo = {}) { lib.add (n, c, d, FxType::MultiTap, std::move (v), std::move (mo)); };
    m ("TAPS 1/16 RHYTHM", "RHYTHMIC", "Four taps in sixteenths: a rhythmic stutter of each hit", { S16, 1, 0.0f, 3.0f / 7, 0.4f, 0.1f, 0.7f, 0.7f, 0.3f });
    m ("TAPS DOTTED SPREAD", "STEREO", "Six taps in dotted eighths spread across the stereo", { S8D, 1, 2.0f / 6, 5.0f / 7, 0.45f, 0.2f, 1.0f, 0.6f, 0.3f });
    m ("TAPS BOUNCING BALL", "SPECIAL FX", "Taps closing in like a bouncing ball", { S8, 1, 4.0f / 6, 7.0f / 7, 0.5f, 0.0f, 0.6f, 0.7f, 0.3f });
    m ("TAPS GARAGE SKIP", "UK GARAGE", "Three taps in a swung pattern", { S8T, 1, 1.0f / 6, 2.0f / 7, 0.4f, 0.15f, 0.8f, 0.65f, 0.25f });
    m ("TAPS JUNGLE ROLL", "JUNGLE BREAKS", "Eight taps in 1/32: a snare turned into a roll", { S32, 1, 0.0f, 7.0f / 7, 0.55f, 0.0f, 0.5f, 0.6f, 0.35f });
    m ("TAPS DARK CASCADE", "DARK DNB", "Many dark taps with feedback: a falling cascade", { S16D, 1, 3.0f / 6, 6.0f / 7, 0.6f, 0.35f, 0.7f, 0.35f, 0.3f });
    m ("TAPS DEEP HOUSE", "DEEP HOUSE", "Three soft taps on a chord", { S8D, 1, 1.0f / 6, 2.0f / 7, 0.35f, 0.1f, 0.8f, 0.55f, 0.25f });
    m ("TAPS TECH STUTTER", "TECH HOUSE", "Five taps in 1/16 with a little feedback", { S16, 1, 0.0f, 4.0f / 7, 0.35f, 0.25f, 0.6f, 0.75f, 0.25f });
    m ("TAPS PATTERN STEPS", "RHYTHMIC", "A STEPPER changes the tap pattern every bar", { S16, 1, 0.0f, 3.0f / 7, 0.4f, 0.1f, 0.7f, 0.65f, 0.3f },
       { stepper (BAR, pat ("0 3 5 1"), { { 2, 0.6f } }) });
    m ("TAPS WIDE CLOUD", "ATMOSPHERIC", "Eight taps, slow decay, high feedback: a rhythmic cloud", { S8, 1, 5.0f / 6, 7.0f / 7, 0.7f, 0.45f, 1.0f, 0.45f, 0.3f });
    m ("TAPS SPEED GARAGE", "SPEED GARAGE", "Four taps in eighths, bright", { S8, 1, 0.0f, 3.0f / 7, 0.4f, 0.1f, 0.7f, 0.8f, 0.25f });
    m ("TAPS REVERSE BUILD", "SPECIAL FX", "Taps getting louder: a reverse-echo feel", { S16, 1, 6.0f / 6, 5.0f / 7, 0.2f, 0.0f, 0.6f, 0.65f, 0.3f });
    m ("TAPS DUB SPREAD", "DUB", "Dark taps spread wide with feedback", { S8D, 1, 2.0f / 6, 4.0f / 7, 0.5f, 0.4f, 1.0f, 0.4f, 0.3f });
}

void grains (Lib& lib)
{
    // GRAIN: MODE (2), SIZE, SYNC, FEEDBACK, PITCH, SPRAY, DENSITY, WIDTH, MIX
    auto g = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> v, Mods m = {}) { lib.add (n, c, d, FxType::Grain, std::move (v), std::move (m)); };
    g ("GRAIN OCTAVE SHIMMER", "ATMOSPHERIC", "Grains an octave up, fed back: a shimmering cloud", { 0.0f, S8, 1, 0.5f, 1.0f, 0.3f, 0.7f, 0.9f, 0.35f });
    g ("GRAIN OCTAVE DOWN", "DARK DNB", "Grains an octave down: a dark shadow under the sound", { 0.0f, S8, 1, 0.3f, 0.0f, 0.2f, 0.6f, 0.7f, 0.35f });
    g ("GRAIN STUTTER 1/16", "RHYTHMIC", "Short synced grains: a stuttering repeat", { 1.0f, S16, 1, 0.2f, 0.5f, 0.05f, 0.5f, 0.6f, 0.4f });
    g ("GRAIN SPRAY CLOUD", "ATMOSPHERIC", "Lots of spray and density: a diffuse texture", { 0.0f, S4, 1, 0.4f, 0.5f, 0.8f, 0.9f, 1.0f, 0.4f });
    g ("GRAIN FIFTH UP", "SPECIAL FX", "Grains a fifth up: a harmonised ghost", { 0.0f, S8, 1, 0.3f, 0.79f, 0.2f, 0.6f, 0.8f, 0.3f });
    g ("GRAIN GLITCH", "SPECIAL FX", "Short grains with spray, mixed high: glitchy", { 1.0f, S32, 1, 0.3f, 0.5f, 0.6f, 0.4f, 0.8f, 0.5f });
    g ("GRAIN JUNGLE VOX", "JUNGLE BREAKS", "Grains on a vocal: a smeared, stretched voice", { 0.0f, S8, 1, 0.35f, 0.5f, 0.4f, 0.7f, 0.8f, 0.35f });
    g ("GRAIN DEEP PAD", "DEEP HOUSE", "Long grains, gentle: a pad's soft halo", { 0.0f, S4, 1, 0.25f, 0.5f, 0.3f, 0.6f, 0.9f, 0.25f });
    g ("GRAIN PITCH STEPS", "SPECIAL FX", "A STEPPER moves the grains' pitch every eighth", { 0.0f, S8, 1, 0.3f, 0.5f, 0.2f, 0.6f, 0.8f, 0.35f },
      { stepper (D8, pat ("5 a 5 8 5 0 5 c"), { { 4, 0.4f } }) });
    g ("GRAIN REESE SMEAR", "REESE", "Short, dense grains on a reese: a thicker, smeared growl", { 1.0f, S32, 1, 0.25f, 0.5f, 0.3f, 0.8f, 1.0f, 0.3f });
    g ("GRAIN DENSITY SWELL", "ATMOSPHERIC", "The density swells over four bars", { 0.0f, S4, 1, 0.4f, 0.5f, 0.5f, 0.5f, 0.9f, 0.35f }, { lfo (SINE, BAR4, { { 6, 0.4f } }) });
}

// ------------------------------------------------------------------------------------------------ REVERBS
void reverbs (Lib& lib)
{
    // REVERB: SIZE, DAMP, WIDTH, PREDELAY, MIX
    auto r = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> v, Mods m = {}) { lib.add (n, c, d, FxType::Reverb, std::move (v), std::move (m)); };
    r ("SMALL ROOM", "SPACES", "A small, bright room", { 0.2f, 0.3f, 0.8f, 0.0f, 0.2f });
    r ("DARK HALL", "SPACES", "A big, dark hall", { 0.9f, 0.8f, 1.0f, 0.15f, 0.25f });
    r ("BRIGHT PLATE-ISH", "SPACES", "A medium, bright, wide space for snares", { 0.6f, 0.15f, 1.0f, 0.05f, 0.25f });
    r ("VOCAL SPACE", "UK GARAGE", "A medium space with pre-delay for vocals", { 0.55f, 0.45f, 0.9f, 0.3f, 0.2f });
    r ("JUNGLE SNARE VERB", "JUNGLE BREAKS", "A short, bright verb for breaks", { 0.4f, 0.25f, 1.0f, 0.05f, 0.18f });
    r ("DEEP CHORD VERB", "DEEP HOUSE", "A long, soft verb on chords", { 0.8f, 0.6f, 1.0f, 0.2f, 0.3f });
    r ("NARROW AMBIENCE", "SPACES", "A small, narrow ambience: depth without width", { 0.3f, 0.5f, 0.3f, 0.0f, 0.2f });
    r ("DUCKED HALL", "TECH HOUSE", "A hall that ducks while track 1 plays (FOLLOWER on MIX)", { 0.8f, 0.5f, 1.0f, 0.1f, 0.35f }, { follower (0.05f, 0.5f, 0.8f, { { 4, -0.35f } }) });
    r ("GATED VERB 1/16", "RHYTHMIC", "A STEPPER opens the verb on a 16th pattern: a rhythmic room", { 0.6f, 0.3f, 1.0f, 0.0f, 0.0f },
      { stepper (D16, pat ("1 0 1 1 0 1 0 1 1 0 1 0 1 1 0 1"), { { 4, 0.35f } }) });
    r ("DARK DNB VERB", "DARK DNB", "A dark, long verb behind a stab", { 0.85f, 0.85f, 1.0f, 0.1f, 0.22f });
    r ("SPEED GARAGE ROOM", "SPEED GARAGE", "A short, punchy room for drums", { 0.35f, 0.35f, 0.9f, 0.0f, 0.15f });
    r ("BREATHING SIZE", "ATMOSPHERIC", "The SIZE swells over two bars: the space breathes", { 0.6f, 0.5f, 1.0f, 0.1f, 0.3f }, { lfo (SINE, BAR2, { { 0, 0.3f } }) });
    // VAST: MIX, DELAY, SYNC, FEEDBACK, WARP, DENSITY, MOD RATE, MOD DEPTH, LOW CUT, HIGH CUT, MODE (4), WIDTH
    auto v = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::Vast, std::move (p), std::move (m)); };
    v ("DARK DNB VOID", "DARK DNB", "An ABYSS cloud, dark and huge: the void behind a Bristol stab", { 0.35f, 0.7f, 1, 0.88f, 0.75f, 1.0f, 0.15f, 0.35f, 0.3f, 0.45f, 1.0f / 3, 1.0f });
    v ("BRISTOL CAVE", "DARK DNB", "A long, dark NEBULA: cavernous", { 0.4f, 0.62f, 1, 0.85f, 0.7f, 0.9f, 0.2f, 0.3f, 0.25f, 0.5f, 0.0f, 1.0f });
    v ("REESE HALO", "REESE", "A short BLOOM high-passed: space round a reese without mud", { 0.2f, 0.45f, 1, 0.6f, 0.6f, 0.7f, 0.25f, 0.3f, 0.55f, 0.7f, 2.0f / 3, 1.0f });
    v ("JUNGLE PAD CLOUD", "JUNGLE BREAKS", "A DRIFT cloud for pads over breaks", { 0.4f, 0.62f, 1, 0.8f, 0.6f, 0.8f, 0.3f, 0.45f, 0.3f, 0.65f, 1.0f, 1.0f });
    v ("DEEP CHORD BLOOM", "DEEP HOUSE", "A BLOOM that swells in behind chords", { 0.3f, 0.5f, 1, 0.75f, 0.85f, 0.75f, 0.2f, 0.25f, 0.3f, 0.7f, 2.0f / 3, 1.0f });
    v ("DUCKED NEBULA", "TECH HOUSE", "A NEBULA that ducks under track 1 and blooms in the gaps", { 0.45f, 0.6f, 1, 0.8f, 0.7f, 0.85f, 0.25f, 0.35f, 0.25f, 0.7f, 0.0f, 1.0f },
      { follower (0.05f, 0.55f, 0.8f, { { 0, -0.4f } }) });
    v ("GATED NEBULA 1/8", "RHYTHMIC", "A STEPPER gates the cloud's MIX every eighth", { 0.0f, 0.6f, 1, 0.8f, 0.7f, 0.85f, 0.25f, 0.35f, 0.25f, 0.7f, 0.0f, 1.0f },
      { stepper (D8, pat ("1 0 1 1 0 1 0 1"), { { 0, 0.5f } }) });
    v ("ENDLESS DRONE", "ATMOSPHERIC", "Full feedback ABYSS: a near-endless drone (keep MIX low)", { 0.3f, 0.75f, 1, 1.0f, 1.0f, 1.0f, 0.12f, 0.45f, 0.35f, 0.5f, 1.0f / 3, 1.0f });
    v ("SHORT VAST ROOM", "SPACES", "A short, dense NEBULA: a big room", { 0.25f, 0.35f, 1, 0.5f, 0.9f, 0.9f, 0.3f, 0.2f, 0.2f, 0.75f, 0.0f, 0.9f });
    v ("WIDE DRIFT", "STEREO", "A DRIFT with wandering lines: wide and unsteady", { 0.3f, 0.55f, 1, 0.65f, 0.4f, 0.5f, 0.4f, 0.65f, 0.25f, 0.7f, 1.0f, 1.0f });
    v ("WARP SWEEP 4 BARS", "ATMOSPHERIC", "The WARP swept over four bars: the cloud melts and clears", { 0.35f, 0.62f, 1, 0.8f, 0.5f, 0.8f, 0.25f, 0.35f, 0.2f, 0.7f, 0.0f, 1.0f },
      { lfo (TRI, BAR4, { { 4, 0.4f } }) });
    v ("GARAGE VOCAL CLOUD", "UK GARAGE", "A short BLOOM for vocal tails", { 0.25f, 0.45f, 1, 0.65f, 0.7f, 0.7f, 0.25f, 0.3f, 0.4f, 0.75f, 2.0f / 3, 1.0f });
    v ("SPEED GARAGE SPACE", "SPEED GARAGE", "A tight NEBULA, high-passed, for stabs", { 0.2f, 0.37f, 1, 0.55f, 0.6f, 0.7f, 0.3f, 0.25f, 0.45f, 0.75f, 0.0f, 1.0f });
    v ("SAMPLER CLOUD", "SAMPLER", "A dark, low-passed cloud: the old hardware reverb sound", { 0.3f, 0.5f, 1, 0.7f, 0.6f, 0.7f, 0.2f, 0.25f, 0.25f, 0.35f, 0.0f, 0.8f });
    v ("ABYSS FEEDBACK SWELL", "ATMOSPHERIC", "The FEEDBACK swelling over two bars: the tail grows and shrinks", { 0.35f, 0.7f, 1, 0.7f, 0.75f, 1.0f, 0.15f, 0.35f, 0.3f, 0.5f, 1.0f / 3, 1.0f },
      { lfo (SINE, BAR2, { { 3, 0.2f } }) });
    v ("TECH WASH", "TECH HOUSE", "A medium NEBULA, low cut high: a clean wash", { 0.3f, 0.55f, 1, 0.72f, 0.65f, 0.8f, 0.25f, 0.3f, 0.5f, 0.75f, 0.0f, 1.0f });
    // SPACE: MIX, SIZE, DECAY, PRE-DELAY, PRE ECHO, DAMP, LOW CUT, MOD, CHARACTER (3), SHIMMER, FREEZE, WIDTH
    auto s = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::Space, std::move (p), std::move (m)); };
    s ("DARK DNB PLATE", "DARK DNB", "A dark GROUNDED plate, long", { 0.3f, 0.7f, 0.6f, 0.1f, 0.0f, 0.75f, 0.2f, 0.2f, 0.0f, 0.0f, 0, 1.0f });
    s ("SHIMMER HEAVEN", "ATMOSPHERIC", "A COSMIC space with shimmer: an octave-up glow", { 0.35f, 0.85f, 0.75f, 0.1f, 0.0f, 0.3f, 0.25f, 0.4f, 1.0f, 0.6f, 0, 1.0f });
    s ("AIRY VOCAL PLATE", "UK GARAGE", "An AIRY plate with pre-delay for vocals", { 0.25f, 0.55f, 0.45f, 0.25f, 0.0f, 0.4f, 0.3f, 0.3f, 0.5f, 0.0f, 0, 1.0f });
    s ("PRE ECHO SNARE", "JUNGLE BREAKS", "A space whose pre-delay echoes into the tank: a slapped snare verb", { 0.25f, 0.5f, 0.4f, 0.2f, 0.5f, 0.35f, 0.3f, 0.2f, 0.0f, 0.0f, 0, 1.0f });
    s ("DEEP HOUSE PLATE", "DEEP HOUSE", "A soft, warm plate for chords", { 0.25f, 0.6f, 0.5f, 0.1f, 0.0f, 0.55f, 0.25f, 0.3f, 0.5f, 0.0f, 0, 1.0f });
    s ("DUCKED COSMIC", "TECH HOUSE", "A COSMIC space ducking under track 1", { 0.4f, 0.75f, 0.6f, 0.1f, 0.0f, 0.4f, 0.3f, 0.4f, 1.0f, 0.0f, 0, 1.0f },
      { follower (0.05f, 0.55f, 0.8f, { { 0, -0.4f } }) });
    s ("GATED PLATE 1/16", "RHYTHMIC", "A STEPPER gates the plate on a 16th pattern", { 0.0f, 0.6f, 0.55f, 0.0f, 0.0f, 0.4f, 0.3f, 0.2f, 0.0f, 0.0f, 0, 1.0f },
      { stepper (D16, pat ("1 1 0 1 1 0 1 0 1 1 0 1 1 0 1 0"), { { 0, 0.45f } }) });
    s ("REESE SPACE", "REESE", "A short GROUNDED space high-passed: room round a reese", { 0.2f, 0.4f, 0.3f, 0.05f, 0.0f, 0.5f, 0.55f, 0.2f, 0.0f, 0.0f, 0, 1.0f });
    s ("LONG COSMIC TAIL", "ATMOSPHERIC", "A huge, long COSMIC tail", { 0.3f, 1.0f, 0.85f, 0.15f, 0.0f, 0.35f, 0.25f, 0.5f, 1.0f, 0.0f, 0, 1.0f });
    s ("SPEED GARAGE PLATE", "SPEED GARAGE", "A short bright plate for snares and claps", { 0.2f, 0.4f, 0.3f, 0.0f, 0.0f, 0.2f, 0.3f, 0.2f, 0.5f, 0.0f, 0, 1.0f });
    s ("SAMPLER PLATE", "SAMPLER", "A GROUNDED, damped plate: an old digital reverb", { 0.25f, 0.5f, 0.4f, 0.05f, 0.0f, 0.7f, 0.25f, 0.1f, 0.0f, 0.0f, 0, 0.8f });
    s ("SHIMMER SWELL", "ATMOSPHERIC", "The shimmer swelling in over four bars", { 0.35f, 0.8f, 0.7f, 0.1f, 0.0f, 0.3f, 0.3f, 0.4f, 1.0f, 0.2f, 0, 1.0f }, { lfo (SINE, BAR4, { { 9, 0.4f } }) });
    s ("DECAY BREATH", "ATMOSPHERIC", "The DECAY swelling and shrinking over two bars", { 0.3f, 0.7f, 0.5f, 0.1f, 0.0f, 0.4f, 0.25f, 0.3f, 0.5f, 0.0f, 0, 1.0f }, { lfo (TRI, BAR2, { { 2, 0.25f } }) });
    s ("WIDE AIR", "STEREO", "A short AIRY space at full width: air round anything", { 0.2f, 0.45f, 0.3f, 0.05f, 0.0f, 0.3f, 0.35f, 0.4f, 0.5f, 0.0f, 0, 1.0f });
    s ("TECH PLATE", "TECH HOUSE", "A clean, medium plate with the lows cut", { 0.25f, 0.55f, 0.45f, 0.1f, 0.0f, 0.4f, 0.5f, 0.2f, 0.5f, 0.0f, 0, 1.0f });
    s ("JUNGLE AMBIENT", "JUNGLE BREAKS", "A long AIRY space for ambient jungle pads", { 0.35f, 0.8f, 0.65f, 0.15f, 0.0f, 0.45f, 0.25f, 0.35f, 0.5f, 0.1f, 0, 1.0f });
    // ROOMS: MIX, TYPE (4), SIZE, DECAY, PRE-DELAY, EARLY, DAMP, LOW CUT, HIGH CUT, MOD, WIDTH
    auto ro = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::Rooms, std::move (p), std::move (m)); };
    ro ("DRUM ROOM TIGHT", "SPACES", "A tight ROOM for drums, lots of early reflections", { 0.25f, 0.0f, 0.35f, 0.25f, 0.0f, 0.75f, 0.4f, 0.2f, 0.85f, 0.1f, 1.0f });
    ro ("CHAMBER SNARE", "JUNGLE BREAKS", "A CHAMBER for snares", { 0.2f, 1.0f / 3, 0.5f, 0.4f, 0.05f, 0.5f, 0.4f, 0.25f, 0.8f, 0.2f, 1.0f });
    ro ("BIG HALL WIDE MOD", "SPACES", "A big HALL", { 0.25f, 2.0f / 3, 0.8f, 0.65f, 0.1f, 0.35f, 0.5f, 0.15f, 0.8f, 0.3f, 1.0f });
    ro ("DENSE BRIGHT PLATE", "SPACES", "A PLATE, bright and dense", { 0.22f, 1.0f, 0.5f, 0.5f, 0.05f, 0.2f, 0.2f, 0.25f, 0.95f, 0.2f, 1.0f });
    ro ("DARK HALL TAIL", "DARK DNB", "A dark HALL with the highs cut", { 0.25f, 2.0f / 3, 0.85f, 0.7f, 0.1f, 0.3f, 0.75f, 0.2f, 0.5f, 0.3f, 1.0f });
    ro ("VOCAL CHAMBER", "UK GARAGE", "A CHAMBER with pre-delay for vocals", { 0.2f, 1.0f / 3, 0.55f, 0.45f, 0.3f, 0.4f, 0.45f, 0.3f, 0.8f, 0.2f, 1.0f });
    ro ("DEEP KEYS HALL", "DEEP HOUSE", "A warm HALL for keys and chords", { 0.25f, 2.0f / 3, 0.7f, 0.55f, 0.1f, 0.35f, 0.55f, 0.25f, 0.7f, 0.25f, 1.0f });
    ro ("SPEED GARAGE ROOM 2", "SPEED GARAGE", "A short, bright ROOM", { 0.18f, 0.0f, 0.4f, 0.25f, 0.0f, 0.6f, 0.3f, 0.3f, 0.9f, 0.1f, 1.0f });
    ro ("TECH SHORT PLATE", "TECH HOUSE", "A short PLATE with the lows cut", { 0.2f, 1.0f, 0.35f, 0.3f, 0.0f, 0.3f, 0.3f, 0.45f, 0.85f, 0.1f, 1.0f });
    ro ("BREAK ROOM", "JUNGLE BREAKS", "A small ROOM to glue a break", { 0.15f, 0.0f, 0.3f, 0.2f, 0.0f, 0.65f, 0.4f, 0.25f, 0.8f, 0.05f, 1.0f });
    ro ("DUCKED HALL ROOMS", "TECH HOUSE", "A HALL ducking under track 1", { 0.35f, 2.0f / 3, 0.7f, 0.55f, 0.1f, 0.35f, 0.5f, 0.25f, 0.8f, 0.25f, 1.0f },
       { follower (0.05f, 0.5f, 0.8f, { { 0, -0.4f } }) });
    ro ("GATED ROOM 1/8", "RHYTHMIC", "A STEPPER opens the ROOM on an eighth pattern", { 0.0f, 0.0f, 0.5f, 0.4f, 0.0f, 0.5f, 0.4f, 0.2f, 0.85f, 0.1f, 1.0f },
       { stepper (D8, pat ("1 0 1 0 1 1 0 1"), { { 0, 0.4f } }) });
    ro ("REESE CHAMBER", "REESE", "A short, high-passed CHAMBER on a reese", { 0.15f, 1.0f / 3, 0.35f, 0.3f, 0.0f, 0.4f, 0.4f, 0.55f, 0.75f, 0.2f, 1.0f });
    ro ("SAMPLER HALL", "SAMPLER", "A dark, low-fi HALL: the highs rolled off", { 0.22f, 2.0f / 3, 0.6f, 0.5f, 0.05f, 0.3f, 0.7f, 0.2f, 0.4f, 0.05f, 0.8f });
    ro ("NARROW ROOM", "SPACES", "A mono-ish ROOM: depth without width", { 0.2f, 0.0f, 0.4f, 0.3f, 0.0f, 0.55f, 0.4f, 0.2f, 0.8f, 0.0f, 0.2f });
    ro ("WIDE PLATE", "STEREO", "A wide PLATE with modulation", { 0.2f, 1.0f, 0.55f, 0.45f, 0.05f, 0.25f, 0.3f, 0.25f, 0.85f, 0.6f, 1.0f });
    // SPRING: MIX, DECAY, TONE, SPRINGS (3), DRIP, DRIVE, LOW CUT, WIDTH
    auto sp = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::Spring, std::move (p), std::move (m)); };
    sp ("DUB SPRING DRIP", "DUB", "Three springs with lots of drip: the classic dub splash", { 0.35f, 0.6f, 0.5f, 1.0f, 0.8f, 0.3f, 0.35f, 0.8f });
    sp ("SPRING SNARE CRASH", "DUB", "A driven spring for snare crashes", { 0.4f, 0.5f, 0.55f, 1.0f, 0.7f, 0.7f, 0.4f, 0.8f });
    sp ("SPRING SHORT", "SPACES", "One spring, short and bright", { 0.25f, 0.15f, 0.7f, 0.0f, 0.3f, 0.1f, 0.4f, 0.0f });
    sp ("SPRING DARK", "DARK DNB", "Two dark springs, long", { 0.3f, 0.7f, 0.2f, 0.5f, 0.4f, 0.3f, 0.35f, 0.7f });
    sp ("SPRING GUITAR AMP", "SATURATION", "A driven, short spring: the guitar amp tank", { 0.3f, 0.3f, 0.5f, 0.5f, 0.6f, 0.6f, 0.45f, 0.5f });
    sp ("SPRING JUNGLE STAB", "JUNGLE BREAKS", "Two springs on a stab, bright", { 0.3f, 0.45f, 0.6f, 0.5f, 0.6f, 0.2f, 0.45f, 0.8f });
    sp ("SPRING DUCKED", "DUB", "A spring ducking under track 1", { 0.4f, 0.55f, 0.5f, 1.0f, 0.6f, 0.3f, 0.35f, 0.8f }, { follower (0.05f, 0.5f, 0.8f, { { 0, -0.4f } }) });
    sp ("SPRING THROW STEPS", "DUB", "A STEPPER throws the last beat of each bar into the spring", { 0.0f, 0.6f, 0.5f, 1.0f, 0.7f, 0.3f, 0.35f, 0.8f },
       { stepper (D4, pat ("0 0 0 1"), { { 0, 0.5f } }) });
    sp ("SPRING DEEP HOUSE", "DEEP HOUSE", "A soft, darker spring for chords", { 0.25f, 0.5f, 0.35f, 0.5f, 0.2f, 0.1f, 0.4f, 0.8f });
    sp ("SPRING TECH", "TECH HOUSE", "A short spring with the lows cut", { 0.25f, 0.3f, 0.6f, 0.5f, 0.4f, 0.2f, 0.6f, 0.7f });
    sp ("SPRING GARAGE", "UK GARAGE", "A bright, short spring for vocals and claps", { 0.25f, 0.35f, 0.7f, 0.5f, 0.4f, 0.1f, 0.5f, 0.8f });
    sp ("SPRING SAMPLER", "SAMPLER", "A narrow, dark spring: lo-fi", { 0.25f, 0.45f, 0.3f, 0.0f, 0.5f, 0.3f, 0.4f, 0.2f });
    sp ("SPRING WIDE WASH", "ATMOSPHERIC", "Three long springs, wide", { 0.35f, 0.9f, 0.45f, 1.0f, 0.3f, 0.1f, 0.35f, 1.0f });
    sp ("SPRING DRIP SWEEP", "DUB", "The DRIP swept by an LFO over two bars", { 0.35f, 0.6f, 0.5f, 1.0f, 0.5f, 0.3f, 0.35f, 0.8f }, { lfo (TRI, BAR2, { { 4, 0.35f } }) });
}

// ------------------------------------------------------------------------------------------------ MODULATION EFFECTS
void modulation (Lib& lib)
{
    // CHORUS: RATE, DEPTH, DELAY, FEEDBACK, MIX, SYNC
    auto ch = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::Chorus, std::move (p), std::move (m)); };
    ch ("CHORUS SUBTLE", "STEREO", "A slow, gentle chorus", { 0.25f, 0.3f, 0.4f, 0.0f, 0.35f, 0 });
    ch ("CHORUS DEEP", "STEREO", "A slow, deep chorus", { 0.2f, 0.8f, 0.5f, 0.1f, 0.5f, 0 });
    ch ("CHORUS FAST WARBLE", "SPECIAL FX", "A fast, deep warble", { 0.75f, 0.7f, 0.3f, 0.2f, 0.5f, 0 });
    ch ("CHORUS SYNC 1/2", "STEREO", "A chorus sweeping every half bar (SYNC)", { 1.0f, 0.5f, 0.4f, 0.1f, 0.45f, 1 });
    ch ("CHORUS SYNC 1/4", "TECH HOUSE", "A chorus sweeping every beat", { 6.0f / 8, 0.45f, 0.4f, 0.1f, 0.4f, 1 });
    ch ("CHORUS REESE WIDE", "REESE", "A deep chorus with feedback on a reese: wider, thicker", { 0.3f, 0.75f, 0.45f, 0.35f, 0.5f, 0 });
    ch ("CHORUS DEEP CHORDS", "DEEP HOUSE", "A lush chorus for chords", { 0.3f, 0.6f, 0.5f, 0.1f, 0.5f, 0 });
    ch ("CHORUS GARAGE ORGAN", "SPEED GARAGE", "A medium chorus for organ stabs", { 0.4f, 0.5f, 0.35f, 0.1f, 0.45f, 0 });
    ch ("CHORUS METAL", "SPECIAL FX", "A short delay with high feedback: a metallic ring", { 0.3f, 0.4f, 0.0f, 0.9f, 0.5f, 0 });
    ch ("CHORUS DEPTH STEPS", "RHYTHMIC", "A STEPPER moves the chorus depth every eighth", { 0.4f, 0.4f, 0.4f, 0.1f, 0.5f, 0 }, { stepper (D8, pat ("1 3 7 2 9 4"), { { 1, 0.5f } }) });
    ch ("CHORUS SAMPLER", "SAMPLER", "A narrow, slow chorus: a worn stereo", { 0.15f, 0.35f, 0.6f, 0.0f, 0.3f, 0 });
    ch ("CHORUS UK GARAGE", "UK GARAGE", "A gentle chorus for vocals and keys", { 0.3f, 0.35f, 0.45f, 0.05f, 0.35f, 0 });
    // ENSEMBLE: MODE (4), RATE, DEPTH, WIDTH, TONE, NOISE, MIX
    auto en = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::Ensemble, std::move (p), std::move (m)); };
    en ("JUNO I PADS", "DEEP HOUSE", "Mode I, gentle: the classic pad chorus", { 0.0f, 0.5f, 0.5f, 1.0f, 0.6f, 0.1f, 0.5f });
    en ("JUNO II WIDE", "STEREO", "Mode II, deep and wide", { 1.0f / 3, 0.5f, 0.7f, 1.0f, 0.6f, 0.1f, 0.55f });
    en ("I+II SHIMMER", "STEREO", "Both modes: a fast shimmer", { 2.0f / 3, 0.5f, 0.6f, 1.0f, 0.65f, 0.1f, 0.5f });
    en ("STRINGS FULL MIX", "ATMOSPHERIC", "STRINGS mode: the string-machine ensemble", { 1.0f, 0.5f, 0.7f, 1.0f, 0.5f, 0.15f, 0.7f });
    en ("REESE ENSEMBLE", "REESE", "Mode II on a reese: wider and moving", { 1.0f / 3, 0.45f, 0.65f, 1.0f, 0.55f, 0.05f, 0.5f });
    en ("DARK STRINGS", "DARK DNB", "STRINGS mode, darker, slower", { 1.0f, 0.35f, 0.6f, 1.0f, 0.3f, 0.1f, 0.6f });
    en ("NOISY VINTAGE", "SAMPLER", "Mode I with lots of hiss: a dusty old box", { 0.0f, 0.5f, 0.5f, 0.9f, 0.45f, 0.6f, 0.5f });
    en ("GARAGE KEYS", "UK GARAGE", "Mode I, bright, half mix for keys", { 0.0f, 0.55f, 0.45f, 1.0f, 0.75f, 0.05f, 0.4f });
    en ("ENSEMBLE DEPTH SWELL", "ATMOSPHERIC", "The ensemble's depth swelling over two bars", { 1.0f / 3, 0.5f, 0.4f, 1.0f, 0.6f, 0.1f, 0.5f }, { lfo (SINE, BAR2, { { 2, 0.35f } }) });
    en ("TECH STAB WIDE", "TECH HOUSE", "Mode II, fast rate, for stabs", { 1.0f / 3, 0.7f, 0.5f, 1.0f, 0.7f, 0.05f, 0.45f });
    // DIMENSION: MODE (4), WIDTH, MIX
    auto di = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::Dimension, std::move (p), std::move (m)); };
    di ("DIMENSION 1 SOFT", "STEREO", "Mode 1 at half width: a subtle spread", { 0.0f, 0.5f, 0.6f });
    di ("DIMENSION 4 HALF MIX", "STEREO", "Mode 4 at 70% width, mixed in at 60%: wide but not overwhelming", { 1.0f, 0.7f, 0.6f });
    di ("DIMENSION CHORD SPREAD", "DEEP HOUSE", "Mode 3 on chords", { 2.0f / 3, 0.9f, 0.8f });
    di ("DIMENSION REESE", "REESE", "Mode 2 on a reese", { 1.0f / 3, 0.8f, 0.7f });
    di ("DIMENSION VOCAL", "UK GARAGE", "Mode 2, gentle, for vocals", { 1.0f / 3, 0.6f, 0.5f });
    di ("DIMENSION WIDTH SWELL", "STEREO", "The width swelling over four bars", { 2.0f / 3, 0.6f, 0.8f }, { lfo (SINE, BAR4, { { 1, 0.35f } }) });
    // FLANGER: RATE, DEPTH, MANUAL, FEEDBACK, THRU-ZERO, STEREO, MIX, SYNC
    auto fl = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::Flanger, std::move (p), std::move (m)); };
    fl ("JET 1/2 SYNC", "TECH HOUSE", "A jet flange sweeping every half bar (SYNC)", { 1.0f, 0.8f, 0.45f, 0.8f, 0, 0.3f, 0.5f, 1 });
    fl ("FLANGE 1/4 SYNC", "STEREO", "A flange sweeping every beat", { 6.0f / 8, 0.7f, 0.4f, 0.7f, 0, 0.5f, 0.5f, 1 });
    fl ("BREAK FLANGE", "JUNGLE BREAKS", "A slow jet on a break: the jungle flange", { 0.15f, 0.85f, 0.45f, 0.75f, 0, 0.25f, 0.55f, 0 });
    fl ("THRU-ZERO TAPE", "SPECIAL FX", "Thru-zero, slow: the tape-flange cancel", { 0.1f, 0.9f, 0.5f, 0.5f, 1, 0.0f, 0.5f, 0 });
    fl ("NEGATIVE HOLLOW", "DARK DNB", "Negative feedback: a hollow, tubey flange", { 0.2f, 0.7f, 0.35f, 0.15f, 0, 0.4f, 0.5f, 0 });
    fl ("REESE FLANGE TWIST", "REESE", "A slow flange with feedback: the reese twisting", { 0.15f, 0.6f, 0.3f, 0.85f, 0, 0.6f, 0.5f, 0 });
    fl ("METALLIC RING", "SPECIAL FX", "Short and resonant: a metallic ring", { 0.35f, 0.3f, 0.1f, 0.95f, 0, 0.5f, 0.5f, 0 });
    fl ("FLANGE 2 BARS", "ATMOSPHERIC", "A slow sweep over two bars (an LFO on MANUAL)", { 0.0f, 0.2f, 0.4f, 0.75f, 0, 0.4f, 0.5f, 0 }, { lfo (TRI, BAR2, { { 2, 0.35f } }) });
    fl ("FLANGE ON THE KICK", "TECH HOUSE", "Track 1's level pushes the MANUAL: the flange jumps with the kick", { 0.0f, 0.3f, 0.5f, 0.7f, 0, 0.4f, 0.5f, 0 },
       { follower (0.05f, 0.35f, 0.7f, { { 2, -0.3f } }) });
    fl ("FLANGE STEPS 1/16", "RHYTHMIC", "A STEPPER moves the MANUAL every sixteenth: a stepped comb", { 0.0f, 0.2f, 0.4f, 0.8f, 0, 0.3f, 0.5f, 0 },
       { stepper (D16, pat ("1 5 9 3 7 2 8 4"), { { 2, 0.4f } }) });
    fl ("DEEP HOUSE FLANGE", "DEEP HOUSE", "A gentle, slow flange at low mix", { 0.15f, 0.5f, 0.5f, 0.4f, 0, 0.5f, 0.3f, 0 });
    fl ("SPEED GARAGE JET", "SPEED GARAGE", "A jet flange on hats or organ, every bar", { 1.0f, 0.75f, 0.4f, 0.75f, 0, 0.3f, 0.45f, 1 });
    fl ("FLANGE DUB SWEEP", "DUB", "A slow, deep flange with a little feedback", { 0.12f, 0.9f, 0.5f, 0.6f, 0, 0.2f, 0.5f, 0 });
    fl ("STEREO FLANGE WIDE", "STEREO", "The sides sweeping opposite ways", { 0.25f, 0.7f, 0.4f, 0.6f, 0, 1.0f, 0.5f, 0 });
    // PHASER: STAGES (3), RATE, DEPTH, CENTRE, FEEDBACK, STEREO, MIX, SYNC
    auto ph = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::Phaser, std::move (p), std::move (m)); };
    ph ("PHASE 1/2 SYNC", "TECH HOUSE", "An 8-stage phaser every half bar (SYNC)", { 0.5f, 1.0f, 0.7f, 0.5f, 0.7f, 0.4f, 0.5f, 1 });
    ph ("PHASE 1 BAR SYNC", "DEEP HOUSE", "A 4-stage phaser every half bar, gentle", { 0.0f, 1.0f, 0.6f, 0.5f, 0.5f, 0.5f, 0.4f, 1 });
    ph ("REESE PHASE TWIST", "REESE", "12 stages, slow, feedback up: the neuro reese twist", { 1.0f, 0.15f, 0.8f, 0.45f, 0.8f, 0.5f, 0.5f, 0 });
    ph ("DARK DNB PHASE", "DARK DNB", "Negative feedback, slow and deep", { 1.0f, 0.1f, 0.85f, 0.4f, 0.2f, 0.4f, 0.5f, 0 });
    ph ("BREAK PHASE", "JUNGLE BREAKS", "An 8-stage phaser on a break, slow", { 0.5f, 0.12f, 0.75f, 0.55f, 0.65f, 0.3f, 0.5f, 0 });
    ph ("PHASE STEPS 1/8", "RHYTHMIC", "A STEPPER moves the CENTRE every eighth", { 0.5f, 0.0f, 0.2f, 0.5f, 0.7f, 0.3f, 0.5f, 0 }, { stepper (D8, pat ("2 7 4 9 1 6"), { { 3, 0.4f } }) });
    ph ("PHASE CENTRE SWEEP", "ATMOSPHERIC", "The CENTRE swept over four bars: a slow, wide phase", { 1.0f, 0.0f, 0.3f, 0.5f, 0.6f, 0.6f, 0.5f, 0 }, { lfo (SINE, BAR4, { { 3, 0.4f } }) });
    ph ("FOLLOWED PHASE", "BASS MOD", "Track 1's level moves the CENTRE: the phaser follows the groove", { 0.5f, 0.0f, 0.3f, 0.45f, 0.6f, 0.4f, 0.5f, 0 },
       { follower (0.1f, 0.4f, 0.6f, { { 3, 0.4f } }) });
    ph ("SPEED GARAGE PHASE", "SPEED GARAGE", "A 4-stage phaser on organ, every beat", { 0.0f, 6.0f / 8, 0.6f, 0.55f, 0.5f, 0.3f, 0.45f, 1 });
    ph ("PHASE STEREO WIDE", "STEREO", "The sides opposite ways, 8 stages", { 0.5f, 0.2f, 0.7f, 0.5f, 0.5f, 1.0f, 0.5f, 0 });
    ph ("PHASE VOCAL", "UK GARAGE", "A gentle 4-stage phase on vocals", { 0.0f, 0.15f, 0.5f, 0.6f, 0.4f, 0.4f, 0.35f, 0 });
    ph ("PHASE SAMPLER", "SAMPLER", "A narrow, slow 4-stage phase: an old effects box", { 0.0f, 0.1f, 0.5f, 0.45f, 0.4f, 0.0f, 0.4f, 0 });
    ph ("PHASE TRIPLET", "UK GARAGE", "A phaser sweeping in 1/8 triplets", { 0.5f, 2.0f / 8, 0.6f, 0.5f, 0.6f, 0.3f, 0.45f, 1 });
    ph ("PHASE 12 DEEP", "SPECIAL FX", "12 stages, feedback high, slow: a whooshing jet", { 1.0f, 0.12f, 0.9f, 0.5f, 0.85f, 0.4f, 0.55f, 0 });
    // ROTARY: FAST, ACCEL, HORN, DRIVE, WIDTH, MIX
    auto rt = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::Rotary, std::move (p), std::move (m)); };
    rt ("ROTARY SLOW SPIN-UP", "STEREO", "Slow speed with a long ACCEL: switching FAST takes its time", { 0, 0.95f, 0.45f, 0.1f, 0.9f, 1.0f });
    rt ("ROTARY QUICK FAST", "STEREO", "Fast speed reached quickly, horn forward, clean", { 1, 0.1f, 0.65f, 0.05f, 0.6f, 1.0f });
    rt ("ROTARY DRIVEN ORGAN", "SPEED GARAGE", "Fast, driven: the garage organ rotor", { 1, 0.4f, 0.55f, 0.6f, 0.8f, 1.0f });
    rt ("ROTARY HORN HEAVY", "STEREO", "Horn louder than drum: bright and swirling", { 0, 0.5f, 0.85f, 0.2f, 0.9f, 1.0f });
    rt ("ROTARY DRUM HEAVY", "DEEP HOUSE", "Drum louder: a darker rotor", { 0, 0.5f, 0.15f, 0.2f, 0.8f, 1.0f });
    rt ("ROTARY RAMP STEPS", "RHYTHMIC", "A STEPPER flips FAST every two bars: the rotor ramping up and down", { 0, 0.6f, 0.5f, 0.2f, 0.8f, 1.0f },
       { stepper (BAR2, pat ("0 1"), { { 0, 1.0f } }) });
    rt ("ROTARY HALF MIX", "DEEP HOUSE", "Slow, at half mix: a touch of rotor", { 0, 0.5f, 0.5f, 0.1f, 0.7f, 0.5f });
    rt ("ROTARY DIRTY FAST", "SATURATION", "Fast with heavy drive", { 1, 0.3f, 0.5f, 0.85f, 0.8f, 1.0f });
    rt ("ROTARY NARROW", "SAMPLER", "Slow, narrow: a mono rotor", { 0, 0.5f, 0.5f, 0.2f, 0.2f, 1.0f });
}

// ------------------------------------------------------------------------------------------------ TREMOLO (and its GATE)
void tremolos (Lib& lib)
{
    // MODE (3), RATE, SYNC, DEPTH, SHAPE, STEREO, GATE (4), STEPS (3), SWING, SMOOTH, PATTERN 1-16, PATTERN 17-32
    auto tr = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::Tremolo, std::move (p), std::move (m)); };
    auto rate = [] (int divIdx) { return divIdx / 8.0f; };   // (SYNC'd: the delays' list)
    tr ("TREM 1/8 SINE", "RHYTHMIC", "A synced eighth-note tremolo", { 0.0f, rate (4), 1, 0.6f, 0.0f, 0.0f });
    tr ("TREM 1/16 SQUARE", "RHYTHMIC", "A square sixteenth chop", { 0.0f, rate (1), 1, 0.9f, 1.0f, 0.0f });
    tr ("TREM 1/8 T CHOP", "UK GARAGE", "A triplet chop", { 0.0f, rate (2), 1, 0.85f, 0.85f, 0.0f });
    tr ("AUTO-PAN BEAT", "STEREO", "Auto-pan every beat", { 0.5f, rate (6), 1, 0.7f, 0.0f, 0.0f });
    tr ("AUTO-PAN 1/16 D", "STEREO", "A dotted auto-pan", { 0.5f, rate (3), 1, 0.6f, 0.2f, 0.0f });
    tr ("HARMONIC 1/8", "SPECIAL FX", "Lows and highs pulsing in turn every eighth", { 1.0f, rate (4), 1, 0.7f, 0.0f, 0.0f });
    tr ("STEREO TREM 1/4", "STEREO", "Sides out of step every beat", { 0.0f, rate (6), 1, 0.6f, 0.0f, 1.0f });
    tr ("SLOW FREE TREMOLO", "DEEP HOUSE", "A slow free tremolo on keys", { 0.0f, 0.3f, 0, 0.4f, 0.0f, 0.3f });
    // GATE patterns (16 steps at 1/16): open = 1
    struct G { const char* n; const char* cat; const char* d; uint32_t bits; float swing; };
    auto bitsOf = [] (const char* s) { uint32_t b = 0; for (int i = 0; i < 16 && s[i]; ++i) if (s[i] == '1') b |= 1u << i; return b; };
    const G gates[] = {
        { "GATE TRANCE CLASSIC", "RHYTHMIC", "The classic trance gate in sixteenths", bitsOf ("1101101101101101"), 0.0f },
        { "GATE OFFBEAT HOUSE", "TECH HOUSE", "Open on the offbeats: the house stab gate", bitsOf ("0011001100110011"), 0.0f },
        { "GATE 2-STEP SHUFFLE", "UK GARAGE", "A swung 2-step gate", bitsOf ("1001001000100100"), 0.35f },
        { "GATE DOTTED", "RHYTHMIC", "A dotted-eighth gate across the bar", bitsOf ("1001001001001001"), 0.0f },
        { "GATE JUNGLE PAD", "JUNGLE BREAKS", "A sparse broken gate for pads under breaks", bitsOf ("1000100010100100"), 0.0f },
        { "GATE SPEED GARAGE", "SPEED GARAGE", "A shuffled organ chop", bitsOf ("1011011010110110"), 0.25f },
        { "GATE DEEP CHORD", "DEEP HOUSE", "A soft, swung chord gate", bitsOf ("1010001010100010"), 0.3f },
        { "GATE BUILD 16THS", "TECH HOUSE", "Thins at first, then every sixteenth: a build", bitsOf ("1000100010101111"), 0.0f },
        { "GATE DARK STUTTER", "DARK DNB", "A stuttering gate on a reese or pad", bitsOf ("1110110011101100"), 0.0f },
        { "GATE GALLOP", "RHYTHMIC", "One-two-three, rest", bitsOf ("1011101110111011"), 0.0f },
        { "GATE HALF BAR", "RHYTHMIC", "Open half the bar", bitsOf ("1111111100000000"), 0.0f },
        { "GATE REESE CHOP", "REESE", "A reese chopped into a syncopated groove", bitsOf ("1001010010010100"), 0.0f },
        { "GATE SKIPPY HATS", "UK GARAGE", "A skippy, swung pattern for hats", bitsOf ("1101011011010110"), 0.4f },
        { "GATE TRIPLET FEEL", "RHYTHMIC", "Groups of three in sixteenths", bitsOf ("1101101101101100"), 0.0f },
        { "GATE SPARSE DUB", "DUB", "A sparse gate for dub chords", bitsOf ("0010000000100010"), 0.0f },
        { "GATE MACHINE", "TECH HOUSE", "Every sixteenth but the last of each beat", bitsOf ("1110111011101110"), 0.0f } };
    for (const auto& g : gates)
    {
        std::vector<float> p { 0.0f, rate (1), 1, 1.0f, 0.0f, 0.0f, 1.0f / 3, 0.5f, g.swing, 0.3f, (float) (g.bits & 0xFFFFu) / 65535.0f, (float) (g.bits & 0xFFFFu) / 65535.0f };
        tr (g.n, g.cat, std::string (g.d) + " (the TREMOLO's GATE, LOOP, 16 steps)", p);
    }
    // a GATE retriggered by notes, and a ONE-SHOT
    tr ("GATE RETRIG STAB", "TECH HOUSE", "The GATE restarts on every note (RETRIG): a stab chopped the same way each time", { 0.0f, rate (1), 1, 1.0f, 0.0f, 0.0f, 2.0f / 3, 0.5f, 0.0f, 0.3f,
        (float) (bitsOf ("1101001101010000") & 0xFFFFu) / 65535.0f, 0.0f });
    tr ("GATE ONE-SHOT ROLL", "JUNGLE BREAKS", "Once through a rolling pattern from each note, then open (ONE-SHOT)", { 0.0f, rate (0), 1, 1.0f, 0.0f, 0.0f, 1.0f, 0.5f, 0.0f, 0.3f,
        (float) (bitsOf ("1010101011011111") & 0xFFFFu) / 65535.0f, 0.0f });
    tr ("TREM DEPTH STEPS", "RHYTHMIC", "A STEPPER sets the tremolo's depth every beat", { 0.0f, rate (1), 1, 0.4f, 0.8f, 0.0f }, { stepper (D4, pat ("1 3 7 a"), { { 3, 0.5f } }) });
    tr ("TREM FOLLOWS KICK", "TECH HOUSE", "Track 1's level deepens the tremolo", { 0.0f, rate (4), 1, 0.2f, 0.3f, 0.0f }, { follower (0.05f, 0.4f, 0.7f, { { 3, 0.5f } }) });
}

// ------------------------------------------------------------------------------------------------ FREQ SHIFTER / RING
void shifters (Lib& lib)
{
    // MODE (0 SHIFT / 1 RING), FREQ, FINE, FEEDBACK, STEREO, MIX, CARRIER (0 SINE, .5 TRIANGLE, 1 SQUARE)
    auto fs = [&] (const std::string& n, const char* c, const std::string& d, std::vector<float> p, Mods m = {}) { lib.add (n, c, d, FxType::FreqShift, std::move (p), std::move (m)); };
    fs ("SHIFT DETUNE WIDE", "STEREO", "A few Hz of shift, opposite on each side: a wide detune", { 0.0f, 0.505f, 0.6f, 0.0f, 1.0f, 0.4f, 0.0f });
    fs ("SHIFT BARBERPOLE DOWN", "SPECIAL FX", "Shift down with feedback: an endless falling spiral", { 0.0f, 0.45f, 0.5f, 0.7f, 0.0f, 0.5f, 0.0f });
    fs ("SHIFT REESE GROWL", "REESE", "A small shift with feedback on a reese: a beating growl", { 0.0f, 0.52f, 0.5f, 0.45f, 0.5f, 0.35f, 0.0f });
    fs ("SHIFT DARK METAL", "DARK DNB", "A larger shift down: dark and inharmonic", { 0.0f, 0.38f, 0.5f, 0.3f, 0.3f, 0.4f, 0.0f });
    fs ("RING SQUARE ROBOT", "SPECIAL FX", "RING with a SQUARE carrier: a hard, buzzing robot", { 1.0f, 0.62f, 0.5f, 0.0f, 0.0f, 0.6f, 1.0f });
    fs ("RING TRIANGLE BELL", "SPECIAL FX", "RING with a TRIANGLE: a bell-like metal", { 1.0f, 0.78f, 0.5f, 0.1f, 0.3f, 0.5f, 0.5f });
    fs ("RING SUB TREMOLO", "BASS MOD", "RING at a few Hz: a deep amplitude wobble", { 1.0f, 0.15f, 0.5f, 0.0f, 0.5f, 0.6f, 0.0f });
    fs ("RING BREAK DESTROY", "JUNGLE BREAKS", "RING with a SQUARE on a break, half mix: industrial", { 1.0f, 0.7f, 0.5f, 0.0f, 0.2f, 0.45f, 1.0f });
    fs ("RING FREQ SWEEP", "SPECIAL FX", "The ring carrier swept by an LFO over a bar: a sci-fi sweep", { 1.0f, 0.55f, 0.5f, 0.0f, 0.3f, 0.5f, 0.0f }, { lfo (TRI, BAR, { { 1, 0.3f } }) });
    fs ("RING STEPPED NOTES", "SPECIAL FX", "A STEPPER moves the ring's carrier every eighth: a stepped melody of metal", { 1.0f, 0.6f, 0.5f, 0.0f, 0.2f, 0.5f, 0.5f },
       { stepper (D8, pat ("3 7 5 a 2 8"), { { 1, 0.25f } }) });
    fs ("SHIFT FOLLOWS LEVEL", "BASS MOD", "Track 1's level pushes the shift up: the bass bends with the groove", { 0.0f, 0.5f, 0.5f, 0.2f, 0.3f, 0.4f, 0.0f },
       { follower (0.05f, 0.4f, 0.6f, { { 1, 0.15f } }) });
    fs ("SHIFT CHORUS", "STEREO", "A tiny shift at half mix: a smooth, chorus-like movement", { 0.0f, 0.502f, 0.55f, 0.0f, 1.0f, 0.3f, 0.0f });
    fs ("RING DEEP HOUSE BELL", "DEEP HOUSE", "A gentle sine ring for bell-like chords", { 1.0f, 0.74f, 0.5f, 0.0f, 0.2f, 0.25f, 0.0f });
    fs ("RING SAMPLER GRIT", "SAMPLER", "A square ring at low mix: a broken-sampler grit", { 1.0f, 0.82f, 0.5f, 0.0f, 0.0f, 0.2f, 1.0f });
}

std::vector<FxLibraryPreset> build()
{
    Lib lib;
    legacy (lib);
    filters (lib); autoMorph (lib); drives (lib); dynamics (lib); delays (lib); tapes (lib); grains (lib); reverbs (lib); modulation (lib); tremolos (lib); shifters (lib);
    return std::move (lib.v);
}
} // namespace

const std::vector<FxLibraryPreset>& fxLibrary()
{
    static const std::vector<FxLibraryPreset> all = build();
    return all;
}

const std::vector<std::string>& fxLibraryCategories()
{
    static const std::vector<std::string> cats (std::begin (kCats), std::end (kCats));
    return cats;
}

FxLibraryLoad loadFxLibraryPreset (Song& song, int slot, const FxLibraryPreset& pr, const std::string& owner, int notesTrack)
{
    return loadFxLibraryPreset (song.mixer, slot, pr, owner, notesTrack);
}

FxLibraryLoad loadFxLibraryPreset (MixerSettings& mixer, int slot, const FxLibraryPreset& pr, const std::string& owner, int notesTrack)
{
    FxLibraryLoad res;
    if (slot < 0 || slot >= kTotalSlots || ! isBuiltinFx (pr.type)) return res;
    applyFxPreset (mixer.slot (slot), pr.controls());
    if (tremoloGateOn (mixer.slot (slot))) mixer.gateOn = true;
    if (morphShapeSet (mixer.slot (slot))) mixer.morphShapeOn = true;   // (Mac feedback MF-001)
    res.needed = (int) pr.mods.size();
    if (res.needed == 0) return res;
    int free = 0;
    for (const auto& m : mixer.mods.mod) free += ! m.on() && m.routes() == 0;
    if (free < res.needed)
    {
        res.modsSkipped = true;
        res.notice = "THE PRESET'S " + std::to_string (res.needed) + " MODULATOR" + (res.needed > 1 ? "S" : "") + " NEED" + (res.needed > 1 ? "" : "S")
                   + " A FREE ONE EACH AND " + std::to_string (free) + " " + (free == 1 ? "IS" : "ARE") + " FREE: ITS SETTINGS LOADED WITHOUT THE MOVEMENT"
                   + " (YOUR MODULATORS ARE AS THEY WERE)";
        return res;
    }
    for (const auto& lm : pr.mods)
    {
        const int m = mixer.mods.firstFree();
        if (m < 0) break;
        auto& md = mixer.mods.mod[(size_t) m];
        initModulator (md, lm.source);
        for (const auto& [i, v] : lm.p) if (i >= 0 && i < kModParams) md.p[i] = v;
        if (lm.source == ModSource::Env || lm.source == ModSource::Lfo) md.p[lm.source == ModSource::Env ? 4 : 5] = notesFromValue (notesTrack);
        for (size_t i = 0; i < lm.steps.size() && i < (size_t) kModSteps; ++i) md.steps[i] = lm.steps[i];
        int k = 0;
        for (const auto& r : lm.routes)
        {
            if (k >= kModRoutes) break;
            md.route[(size_t) k++] = { slot, r.param, r.amount, mixer.slot (slot).p[r.param], deviceRouteName (owner, pr.type, r.param) };
        }
        res.modulators.push_back (m);
        ++res.taken;
    }
    return res;
}
} // namespace prv
