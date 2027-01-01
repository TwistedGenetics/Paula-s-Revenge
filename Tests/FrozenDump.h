// The song made by an old build's own code, and what that build reads back from its file, as "key=value" lines. The same dump runs in today's test (Tests/Pw16Test.cpp) on the same file. (NEW-014)
#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <cmath>
#include <type_traits>
namespace frozen
{
using Lines = std::vector<std::string>;
template <class T> std::string str (const T& v)
{
    if constexpr (std::is_same_v<T, std::string>) return v;
    else if constexpr (std::is_same_v<T, bool>) return v ? "1" : "0";
    else if constexpr (std::is_enum_v<T>) return std::to_string ((long long) v);
    else if constexpr (std::is_floating_point_v<T>) return std::to_string (std::llround ((double) v * 10000.0));
    else return std::to_string ((long long) v);
}
template <class D> std::string sum (const D& d) { unsigned long long h = 1469598103934665603ull; for (auto x : d) h = (h ^ (unsigned long long) (uint16_t) (int16_t) x) * 1099511628211ull; return std::to_string (d.size()) + ":" + std::to_string (h); }
#define F(expr, val) if constexpr (requires { expr = val; }) expr = val;
#define P(key, expr) if constexpr (requires { expr; }) out.push_back (std::string (key) + "=" + str (expr));
template <class I> void fillInstrument (I& in)
{
    F (in.volume, 50) F (in.finetune, 3) F (in.loopStart, 100) F (in.loopLength, 500) F (in.transpose, 5) F (in.pan, 90) F (in.amigaPan, false) F (in.pingPong, true) F (in.rate, 22050.0) F (in.natRate, 22050.0) F (in.cents, 12) F (in.syncLines, 16) F (in.sliceKeys, true)
    if constexpr (requires { in.slices.push_back (0); }) in.slices = { 0, 200, 400 };
    if constexpr (requires { in.volEnv.on = true; }) { in.volEnv.on = true; in.volEnv.attack = 0.25f; in.volEnv.decay = 0.5f; in.volEnv.sustain = 0.75f; in.volEnv.release = 0.125f; }
    if constexpr (requires { in.filterEnv.attack; }) { in.filterEnv.attack = 0.5f; in.filterEnv.release = 0.25f; }
    if constexpr (requires { in.filter; }) in.filter = (decltype (in.filter)) 1;
    F (in.cutoff, 1500.0f) F (in.resonance, 0.25f) F (in.filterEnvAmount, 2.0f) F (in.keyTrack, 0.5f) F (in.filterModel, 2) F (in.filterSlope, 1) F (in.utilWidth, 0.5f)
}
template <class S> void fill (S& s, int format)
{
    s.name = "FROZEN"; s.tempo = 170; s.speed = 5; F (s.numTracks, 8) F (s.stereoSeparation, 40)
    s.blocks.resize (2); if constexpr (requires { s.blocks[0].resize (32, s.numTracks); }) {} s.sequence.clear(); for (int b : { 0, 1, 0 }) s.sequence.push_back (b);
    auto& a = s.instruments[0]; a.name = "SUB"; a.data.clear(); for (int i = 0; i < 700; ++i) a.data.push_back ((int16_t) ((i * 97) % 20011 - 10005)); fillInstrument (a);
    auto& b = s.instruments[1]; b.name = "HIT"; b.data.clear(); for (int i = 0; i < 300; ++i) b.data.push_back (9000); if constexpr (requires { b.dataR.push_back (0); }) for (int i = 0; i < 300; ++i) b.dataR.push_back (-7000);
    auto cell = [&] (int bl, int l, int t, int n, int i, int c, int p) { auto& x = s.blocks[(size_t) bl].at (l, t); x.note = (uint8_t) n; x.instr = (uint8_t) i; x.cmd = (uint8_t) c; x.param = (uint8_t) p; };
    for (int l = 0; l < 32; l += 4) cell (0, l, l / 4 % 4, 30 + l % 12, 1 + l / 4 % 2, 0xC, 0x30);
    cell (1, 3, 2, 40, 1, 0xE, 0x93); cell (1, 5, 1, 41, 2, 0x4, 0x47); cell (1, 6, 0, 0, 0, 0xA, 0x02);
    if constexpr (requires { s.blocks[1].at (7, 0).cmd2; }) { auto& x = s.blocks[1].at (7, 0); x.note = 37; x.instr = 1; x.cmd = 0xC; x.param = 0x20; x.cmd2 = 0x1; x.param2 = 0x03; }
    if constexpr (requires { s.blocks[1].name = "DROP"; }) s.blocks[1].name = "DROP";
    if constexpr (requires { s.mixer.ch[2].volumeDb; }) { s.mixer.ch[2].volumeDb = -6.0f; F (s.mixer.ch[0].send[0], 0.5f) F (s.mixer.ch[1].send[1], 0.25f) F (s.mixer.master.volumeDb, -3.0f)
        if constexpr (requires { s.mixer.ch[1].inserts[0].type; }) { auto& f = s.mixer.ch[1].inserts[0]; f.type = (decltype (f.type)) 1; F (f.p[0], 0.25f) F (f.p[1], 0.75f) } }
    F (s.grooveKind, 2) F (s.grooveAmount, 70) F (s.ledFilterAtStart, true)
    if constexpr (requires { s.instruments[0].table.rows; s.instruments[0].table.on; }) s.instruments[0].table.on = true;
    // (formats 38 to 42: what each one was made for, and what came before it)
    if constexpr (requires { s.trackNames[0] = "KICK"; }) if (format >= 38) { s.trackNames[0] = "KICK"; s.trackNames[7] = "AMEN"; }
    if constexpr (requires { s.notes = "x"; }) if (format >= 39) s.notes = "MORE SUB IN THE DROP";
    if constexpr (requires { s.tableBank[4].table.rows[0].note; }) if (format >= 40) { auto& t = s.tableBank[4]; F (t.name, "WOBBLE") t.table.speed = 3; t.table.rows[0].note = 12; t.table.rows[1].vol = 32; t.table.rows[2].cmd = 0xC; t.table.rows[2].param = 0x18; auto& x = s.blocks[1].at (9, 3); x.note = 36; x.instr = 1; x.cmd = 44; x.param = 5; }
    if constexpr (requires { s.tableCommands2; }) if (format >= 41) { s.tableCommands2 = true; auto& t = s.instruments[1].table; t.on = true; t.rows[0].cmd = 0x4; t.rows[0].param = 0x48; t.rows[1].cmd = 0xE; t.rows[1].param = 0xD1; }
    if constexpr (requires { s.mixer.morphShapeOn; }) if (format >= 42) { s.mixer.morphShapeOn = true; auto& f = s.mixer.ch[3].inserts[1]; f.type = (decltype (f.type)) 25; f.p[0] = 0.4f; f.p[11] = 0.6f; }   // (25: the MORPH FILTER; its control 12 is the LFO SHAPE)
}
template <class I> void dumpInstrument (Lines& out, const std::string& k, const I& in)
{
    P (k + "name", in.name) out.push_back (k + "data=" + sum (in.data)); if constexpr (requires { in.dataR; }) out.push_back (k + "dataR=" + sum (in.dataR));
    P (k + "volume", in.volume) P (k + "finetune", in.finetune) P (k + "loopStart", in.loopStart) P (k + "loopLength", in.loopLength) P (k + "transpose", in.transpose) P (k + "pan", in.pan) P (k + "amigaPan", in.amigaPan) P (k + "pingPong", in.pingPong) P (k + "rate", in.rate) P (k + "natRate", in.natRate) P (k + "cents", in.cents) P (k + "syncLines", in.syncLines) P (k + "sliceKeys", in.sliceKeys)
    if constexpr (requires { in.slices.size(); }) out.push_back (k + "slices=" + sum (in.slices));
    if constexpr (requires { in.volEnv.on; }) { P (k + "env.on", in.volEnv.on) P (k + "env.a", in.volEnv.attack) P (k + "env.d", in.volEnv.decay) P (k + "env.s", in.volEnv.sustain) P (k + "env.r", in.volEnv.release) }
    if constexpr (requires { in.filterEnv.attack; }) { P (k + "fenv.a", in.filterEnv.attack) P (k + "fenv.r", in.filterEnv.release) }
    P (k + "filter", in.filter) P (k + "cutoff", in.cutoff) P (k + "resonance", in.resonance) P (k + "fenvAmount", in.filterEnvAmount) P (k + "keyTrack", in.keyTrack) P (k + "filterModel", in.filterModel) P (k + "filterSlope", in.filterSlope) P (k + "width", in.utilWidth)
}
template <class S> Lines dump (const S& s)
{
    Lines out; P ("name", s.name) P ("tempo", s.tempo) P ("speed", s.speed) P ("numTracks", s.numTracks) P ("separation", s.stereoSeparation) P ("groove", s.grooveKind) P ("grooveAmount", s.grooveAmount) P ("led", s.ledFilterAtStart)
    { std::string q; for (auto x : s.sequence) q += std::to_string ((int) x) + ","; out.push_back ("sequence=" + q); }
    for (int b = 0; b < 2; ++b) { const auto& bl = s.blocks[(size_t) b]; const auto k = "block" + std::to_string (b) + "."; P (k + "lines", bl.lines) P (k + "name", bl.name)
        for (int l = 0; l < 32; ++l) for (int t = 0; t < 4; ++t) { const auto& x = bl.at (l, t); std::string v = std::to_string (x.note) + "," + std::to_string (x.instr) + "," + std::to_string (x.cmd) + "," + std::to_string (x.param); bool any = x.note || x.instr || x.cmd || x.param; if constexpr (requires { x.cmd2; }) { any = any || x.cmd2; if (x.cmd2) v += "," + std::to_string (x.cmd2) + "," + std::to_string (x.param2); } if (any) out.push_back (k + std::to_string (l) + "." + std::to_string (t) + "=" + v); } }
    dumpInstrument (out, "in0.", s.instruments[0]); dumpInstrument (out, "in1.", s.instruments[1]);
    if constexpr (requires { s.mixer.ch[2].volumeDb; }) { P ("mix.ch2", s.mixer.ch[2].volumeDb) P ("mix.send0", s.mixer.ch[0].send[0]) P ("mix.send1", s.mixer.ch[1].send[1]) P ("mix.master", s.mixer.master.volumeDb)
        if constexpr (requires { s.mixer.ch[1].inserts[0].type; }) { const auto& f = s.mixer.ch[1].inserts[0]; P ("mix.fx", f.type) P ("mix.fx.p0", f.p[0]) P ("mix.fx.p1", f.p[1]) } }
    if constexpr (requires { s.trackNames[0].size(); }) if (! s.trackNames[0].empty()) { out.push_back ("track0=" + s.trackNames[0]); out.push_back ("track7=" + s.trackNames[7]); }
    if constexpr (requires { s.notes.size(); }) if (! s.notes.empty()) out.push_back ("notes=" + s.notes);
    auto table = [&] (const std::string& k, const auto& t) { std::string v = std::to_string (t.speed) + ";"; for (int i = 0; i < 4; ++i) { const auto& r = t.rows[i]; v += std::to_string (r.note) + "," + std::to_string (r.vol) + "," + std::to_string (r.cmd) + "," + std::to_string (r.param) + ";"; } out.push_back (k + "=" + v); };
    if constexpr (requires { s.tableBank[4].table.rows[0].note; }) if (s.tableBank[4].present()) { table ("bank5", s.tableBank[4].table); P ("bank5.name", s.tableBank[4].name) const auto& x = s.blocks[1].at (9, 3); out.push_back ("bank5.cell=" + std::to_string (x.cmd) + "," + std::to_string (x.param)); }
    if constexpr (requires { s.tableCommands2; }) if (s.instruments[1].table.on) { P ("tableCommands2", s.tableCommands2) table ("in1.table", s.instruments[1].table); }
    if constexpr (requires { s.mixer.morphShapeOn; }) if (s.mixer.morphShapeOn) { const auto& f = s.mixer.ch[3].inserts[1]; P ("morph.type", f.type) for (int i = 0; i < 12; ++i) { P ("morph.p" + std::to_string (i), f.p[i]) } }
    return out;
}
#undef F
#undef P
}
