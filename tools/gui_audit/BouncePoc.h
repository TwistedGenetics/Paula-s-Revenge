// Paula's Revenge - (Production Workflow PW08, CP13 review priority 1) the POLAR proof of concept for the bounce modes, before their
// final GUI integration: drawn with the real POLAR painters and fed by the real engine (the scope check, the one note's place, what moves
// the instrument's effects) on a demonstration song. It lives in the audit tool only - nothing of it is in the app.
#pragma once
#include <JuceHeader.h>
#include "ui/modern/ModernTheme.h"
#include "engine/Bounce.h"
#include "engine/FxIdentity.h"
#include "engine/Modulation.h"

namespace prv::poc
{
// the demonstration song: LOW (with an EQ boost and a DRIVE insert) on track 1 (lines 0, 6, 12) and track 3 (line 3, cut by HIGH at 9);
// HIGH on track 2. variant 1: LOW also later in the block and in another block (C must ask); 2: an envelope its notes start moves its DRIVE
inline std::unique_ptr<Song> bounceDemoSong (int variant)
{
    auto s = std::make_unique<Song>();
    s->numTracks = 4;
    for (auto& b : s->blocks) b.clear();
    auto shot = [] (Instrument& in, double hz, int len, const char* name)
    {
        in.clear(); in.name = name; in.data.resize ((size_t) len);
        for (int i = 0; i < len; ++i) in.data[(size_t) i] = (int16_t) std::lround (std::sin (i * 2.0 * 3.14159265358979 * hz / 16726.0) * 16000.0 * (1.0 - (double) i / len));
    };
    shot (s->instruments[0], 220.0, 7000, "LOW"); shot (s->instruments[1], 660.0, 3000, "HIGH");
    auto& b = s->blocks[0];
    b.at (0, 0) = Cell { 25, 1, 0, 0 }; b.at (6, 0) = Cell { 27, 0, 0, 0 }; b.at (12, 0) = Cell { 22, 0, 0, 0 };
    b.at (3, 2) = Cell { 32, 1, 0, 0 }; b.at (9, 2) = Cell { 30, 2, 0, 0 };
    b.at (2, 1) = Cell { 30, 2, 0, 0 }; b.at (10, 1) = Cell { 34, 2, 0, 0 };
    s->instruments[0].eq.add (800.0f, 9.0f);
    initFxSlot (s->mixer.inst[0][0], FxType::Drive);
    auto& mm = s->mixer.mods;
    initModulator (mm.mod[0], ModSource::Lfo);
    { ModRoute rt; rt.target = instrumentSlot (0, 0); rt.param = 0; rt.amount = 0.3f; rt.name = "LOW DRIVE"; mm.mod[0].route[0] = rt; }
    if (variant == 1)
    {
        b.at (24, 0) = Cell { 25, 1, 0, 0 };
        s->blocks.resize (2); s->blocks[1].at (0, 0) = Cell { 25, 1, 0, 0 }; s->blocks[1].at (8, 0) = Cell { 27, 0, 0, 0 };
        s->sequence = { 0, 1, 0 };
    }
    if (variant == 2)
    {
        initModulator (mm.mod[1], ModSource::Env);
        ModRoute rt; rt.target = instrumentSlot (0, 0); rt.param = 1; rt.amount = 0.5f; rt.name = "LOW DRIVE"; mm.mod[1].route[0] = rt;
    }
    fxid::ensure (*s);
    return s;
}

class BouncePoc : public juce::Component
{
public:
    int mode = 2;          // 0 A, 1 B, 2 C
    int what = 1;          // 0 the highlighted notes, 1 one instrument, 2 a group
    int variant = 0;       // the demonstration song's variant
    int normalise = 1;     // 0 OFF, 1 -0.3 DB, 2 -1 DB
    double progress = -1;  // rendering: 0..1

    void paint (juce::Graphics& g) override
    {
        using namespace prv::ui::modern;
        const float sc = std::min ((float) getWidth() / 1440.0f, (float) getHeight() / 940.0f);
        setLive (Look::Polar, sc);
        const auto& t = live();
        auto song = bounceDemoSong (variant);
        BounceRange br; br.block = 0; br.line0 = 0; br.line1 = 15; br.track0 = 0; br.track1 = 2;
        const auto scope = instrumentOutsideScope (*song, 0, br);
        const auto place = oneNotePlace (*song, 0, br);
        const auto moves = instrumentProcessingMoves (*song, 0, br);
        const State st;
        // words on several lines at a size that stays readable (never squeezed onto one line)
        auto wrap = [&] (const juce::String& txt, juce::Rectangle<float> r, float h, juce::Colour c)
        {
            g.setFont (t.labelLight (h)); g.setColour (c);
            g.drawFittedText (txt, r.toNearestInt(), juce::Justification::topLeft, std::max (1, (int) (r.getHeight() / (h * 1.25f))), 1.0f);
        };
        auto area = getLocalBounds().toFloat();
        paint::window (g, area, t);
        area = area.reduced (t.s (16));
        // title
        auto title = area.removeFromTop (t.s (52));
        paint::text (g, "BOUNCE", title.removeFromLeft (t.s (220)), t.label (34), t.text, juce::Justification::centredLeft);
        paint::textFit (g, "BLOCK 000   LINES 000 - 015   TRACKS 1 - 3", title, t, true, t.muted, juce::Justification::centredRight, t.s (24));
        area.removeFromTop (t.s (8));
        // what
        auto whatPlate = paint::plate (g, area.removeFromTop (t.s (112)), t, "WHAT TO BOUNCE");
        {
            auto row = whatPlate.reduced (t.s (12), t.s (8)).withHeight (t.s (54));
            const char* names[3] = { "THE HIGHLIGHTED NOTES", "ONE INSTRUMENT", "A GROUP" };
            for (int k = 0; k < 3; ++k) paint::key (g, row.removeFromLeft (t.s (300)).reduced (t.s (4), 0), t, names[k], what == k, KeyKind::Normal, st, t.s (20));
            row.removeFromLeft (t.s (16));
            paint::dropdown (g, row, t, what == 2 ? "GROUP 2 (TRACKS 1 - 2)" : "01 LOW (TRACKS 1, 3)", st);
        }
        area.removeFromTop (t.s (8));
        // the modes
        auto modePlate = paint::plate (g, area.removeFromTop (t.s (220)), t, "MODE");
        {
            auto row = modePlate.reduced (t.s (12), t.s (8));
            const float w = (row.getWidth() - t.s (24)) / 3.0f;
            const char* keys[3] = { "A  PROCESSED - NEW INSTRUMENT", "B  RAW + ITS PROCESSING - NEW INSTRUMENT", "C  REPLACE IN PLACE" };
            const char* says[3] = { "Its EQ, effects and what moves them printed into the sample. Nothing copied, so nothing twice. Your notes stay as they are.",
                                    "Its sound before its EQ and effects; those copied to the new instrument (plug-ins with their states). Your notes stay as they are.",
                                    "The instrument becomes its bounce, keeping its EQ and effects. Its notes here become one note. Undo puts it all back." };
            for (int k = 0; k < 3; ++k)
            {
                auto col = row.removeFromLeft (w);
                if (k < 2) row.removeFromLeft (t.s (12));
                paint::key (g, col.removeFromTop (t.s (56)), t, keys[k], mode == k, KeyKind::Normal, st, t.s (19));
                col.removeFromTop (t.s (10));
                wrap (says[k], col.reduced (t.s (4), 0), t.s (20), mode == k ? t.text : t.muted);
            }
        }
        area.removeFromTop (t.s (8));
        // what happens
        auto bottom = area.removeFromBottom (t.s (64));
        auto opts = area.removeFromBottom (t.s (112));
        area.removeFromBottom (t.s (8));
        auto happens = paint::plate (g, area, t, "WHAT HAPPENS");
        {
            auto box = happens.reduced (t.s (12), t.s (6));
            paint::well (g, box, t, true);
            box = box.reduced (t.s (14), t.s (8));
            const float lh = t.s (30);
            auto line = [&] (const juce::String& s, juce::Colour c) { paint::textFit (g, s, box.removeFromTop (lh), t, false, c, juce::Justification::centredLeft, t.s (21)); };
            const juce::String at = "LINE " + juce::String (place.line).paddedLeft ('0', 3) + ", TRACK " + juce::String (place.track + 1);
            if (mode == 0)
            {
                line ("NEW INSTRUMENT 05 \"BOUNCE A 01 LOW\": PLAYS AS RECORDED (NO AMIGA SIDES OR VOICE MODEL A SECOND TIME)", t.text);
                line ("PRINTED: ITS EQ, DRIVE" + juce::String (moves.modulators.empty() ? "" : ", AND WHAT MOVES THEM: " + juce::String (moves.modulators[0])), t.text);
                line ("C-3 PLAYS IT. PUT IT WHERE YOU LIKE - NOTHING IN THE PATTERN CHANGES", t.muted);
            }
            else if (mode == 1)
            {
                line ("NEW INSTRUMENT 05 \"BOUNCE B 01 LOW\": ITS RAW SOUND, AS RECORDED", t.text);
                line ("COPIED: ITS EQ, UTILITY, DRIVE (A NEW EFFECT ID), ITS MACRO KNOBS", t.text);
                for (const auto& m : moves.modulators) line ("NOT COPIED - STAYS WITH 01 LOW: " + juce::String (m) + " (THE COPY'S DRIVE STAYS WHERE IT IS SET)", t.amber);
                line ("A HOSTED SYNTH IS RENDERED INTO THE SAMPLE - NEVER LEFT PLAYING AS A SECOND SOUND", t.muted);
            }
            else
            {
                if (place.track < 0) { line ("C CAN'T KEEP THIS PERFORMANCE: ANOTHER INSTRUMENT PLAYS ON EVERY TRACK IT USES HERE - A OR B INSTEAD", t.amber); }
                else if (scope.safe())
                {
                    int notes = 0;
                    for (int tr : place.tracks)
                    {
                        int cur = -1;
                        for (int l = br.line0; l <= br.line1; ++l)
                        {
                            const auto& c = song->blocks[0].at (l, tr);
                            if (c.instr > 0) cur = c.instr - 1;
                            notes += c.note != 0 && c.note != kNoteOff && cur == 0;
                        }
                    }
                    line ("SAFE: 01 LOW IS USED ONLY HERE (THE BLOCK IS AT " + juce::String (scope.blockPositions) + " SONG POSITION" + (scope.blockPositions == 1 ? ")" : "S)"), t.accent);
                    line ("ITS " + juce::String (notes) + " NOTES HERE BECOME ONE C-3 AT " + at + "; ON ITS OTHER TRACK ITS NOTE BECOMES AN OFF (IT CUT WHAT RANG THERE)", t.text);
                    line ("KEPT ON ITS SLOT: EQ, DRIVE AND " + juce::String (moves.modulators.empty() ? "NOTHING ELSE" : juce::String (moves.modulators[0]) + ", LIVE"), t.text);
                    line ("HIGH'S NOTES AND EVERY COMMAND STAY. UNDO PUTS IT ALL BACK IN ONE STEP", t.muted);
                }
                else
                {
                    line ("01 LOW IS ALSO USED OUTSIDE THIS RANGE - REPLACING IT WOULD CHANGE THOSE PARTS TOO:", t.amber);
                    for (const auto& o : scope.outside) line ("    " + juce::String (o), t.amber);
                    for (const auto& c : scope.changes) line ("    " + juce::String (c), t.amber);
                    if (scope.blockPositions > 1) line ("    THIS BLOCK PLAYS AT " + juce::String (scope.blockPositions) + " SONG POSITIONS: EACH WOULD PLAY THE ONE NOTE", t.amber);
                    box.removeFromTop (t.s (6));
                    auto keys = box.removeFromTop (t.s (50));
                    paint::key (g, keys.removeFromLeft (t.s (560)), t, "CLONE AND REMAP: A NEW INSTRUMENT FOR THIS RANGE ONLY", true, KeyKind::Normal, st, t.s (18));
                    keys.removeFromLeft (t.s (12));
                    paint::key (g, keys.removeFromLeft (t.s (430)), t, "REPLACE EVERYWHERE (THE PARTS ABOVE CHANGE)", false, KeyKind::Secondary, st, t.s (18));
                }
            }
        }
        // options
        auto op = paint::plate (g, opts, t, "OPTIONS");
        {
            auto row = op.reduced (t.s (12), t.s (8)).withHeight (t.s (50));
            paint::text (g, "NORMALISE", row.removeFromLeft (t.s (150)), t.label (20), t.muted, juce::Justification::centredLeft);
            const char* nm[3] = { "OFF", "-0.3 DB", "-1 DB" };
            for (int k = 0; k < 3; ++k) paint::key (g, row.removeFromLeft (t.s (120)).reduced (t.s (3), 0), t, nm[k], normalise == k, KeyKind::Normal, st, t.s (19));
            row.removeFromLeft (t.s (24));
            paint::textFit (g, "TAIL: UNTIL QUIET (-90 DB FOR 1 S, AT MOST 20 S)    48000 HZ, THE SONG'S    STEREO (MONO WHEN BOTH SIDES MATCH)    PLUG-IN DELAY TRIMMED",
                            row, t, false, t.text, juce::Justification::centredLeft, t.s (19));
        }
        // the keys / progress
        {
            auto row = bottom.reduced (0, t.s (6));
            auto cancel = row.removeFromRight (t.s (180));
            paint::key (g, cancel, t, "CANCEL", false, KeyKind::Normal, st, t.s (22));
            row.removeFromRight (t.s (12));
            if (progress >= 0)
            {
                auto bar = row.removeFromLeft (row.getWidth() * 0.7f);
                paint::hslider (g, bar.reduced (0, t.s (14)), t, (float) progress, st);
                row.removeFromLeft (t.s (16));
                paint::textFit (g, "RENDERING " + juce::String ((int) std::lround (progress * 100.0)) + "% - CANCEL STOPS AT ONCE, NOTHING MADE", row, t, false, t.text, juce::Justification::centredLeft, t.s (21));
            }
            else
            {
                paint::key (g, row.removeFromRight (t.s (260)), t, mode == 2 && ! scope.safe() ? "BOUNCE (CLONE AND REMAP)" : "BOUNCE", true, KeyKind::Normal, st, t.s (22));
                paint::textFit (g, "RENDERED AWAY FROM THE PLAYING SOUND", row, t, false, t.muted, juce::Justification::centredLeft, t.s (19));
            }
        }
    }
};
} // namespace prv::poc
