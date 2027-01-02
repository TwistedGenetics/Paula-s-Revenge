// Paula's Revenge - native song format, sample import and WAV rendering
#include <memory>
#include "engine/Bounce.h"
#include "SongFile.h"
#include "engine/FxIdentity.h"
#include "engine/MixRouting.h"
#include "engine/DuckRules.h"
#include "engine/MuteSolo.h"   // (CP17 review s9: the groups a range's tracks reach)
#include <set>
#include <array>
#include "AutosaveFile.h"
#include "engine/StretchSync.h"
#include "engine/ModuleIO.h"
#include "engine/SongOps.h"
#include "engine/DrumLab.h"
#include "engine/DrumLayers.h"
#include "engine/BreakLab.h"
#include "engine/DrumLabOps.h"
#include "engine/CvOut.h"
#include "engine/Groove.h"
#include "engine/GearMaps.h"
#include "engine/BuiltinSynths.h"
#include "engine/RomBank.h"
#include "engine/MegaFilter.h"

namespace prv
{
namespace
{
    constexpr uint32_t kMagic = 0x50525631; // "PRV1"
    constexpr int kMaxSampleFrames = 1 << 27;   // (NEW-021) a sample's length as read: 134 M frames (11.6 minutes at 192 kHz)
    constexpr int kVersion = 43;   // (v43, Production Workflow item 30 (owner, 21 Dec 2026): tagged chunks - the first, SRCP, where instruments' samples came from - written only by a song that has such a path)
    constexpr size_t kMaxSourcePath = 4096;   // (v42, Mac feedback MF-001 (ChatGPT's review, 14 Dec 2026: older builds must not silently play it wrong): a song that has switched its MORPH FILTERs' LFO SHAPEs on and plays one other than SINE - written only by such a song; every earlier build, Test Build 6 included, refuses it ("saved by a newer version"). v41, Beta 3.1 Test Build 6 (D1 / D2, TB6 Checkpoint 1 review): NEW TABLE COMMANDS on in a song whose tables use them, the ModEngine extension, a TREMOLO GATE (D7) or modulators 17-32 / their MACROs (D8, 32 modulators) - written only by such a song; an earlier build refuses it ("saved by a newer version"). v40, Beta 3.1 Test Build 4: the TABLE BANK, the & command and the AUTOMATION lanes' BYPASS - written only by a song that uses one (owner, 11 Dec 2026; BETA_3_1_TB4_PLAN.md s3.1). v39, Beta 3.1: SONG NOTES - written only by a song that has some. v38, Beta 3: TRACK NAMES - written only by a song that has some: one without is still written as v37, and opens in Beta 1 / 2. v37: TABLES; v36: PLAY THRU; v35: SXX PARTS; v34: the Mega Synth filters - MODEL, SLOPE, DRIVE, MIX, CHARACTER, NOTCH / PEAK / ALL PASS; v33: 16 tracks - tracks 9-16 in their own section at the end, and LAYERs; v28: STRETCH; v29: the ?xy CONDITION command; v30: many PHRASES, @xx; v31: MIDI GEAR; v32: ROM samples)
                                  // v2: stereo samples, v3: shaping + track pans, v4: 2nd effect column + sample rates,
                                  // v5: ping-pong loops + slices, v6: song sections, v7: mixer, v8: plug-in effects,
                                  // v9: automation + plug-in instruments, v10: instruments switched off,
                                  // v11: CHORD, MIDI out, sample instruments switched off, v12: the song's chord table,
                                  // v13: chords are #xy (older songs' chord 0xy converted on loading),
                                  // v14: notes on chord slots, v15: chord slot colours, v16: instruments' own inserts,
                                  // v17: block names, v18: START / END, cents, BEAT SYNC, v19: CV out,
                                  // v20: EQ points (up to 8, typed), the instruments' UTILITY, v21: CV DELAY, v22: GROOVE,
                                  // v23: the instruments' own EQ, v24: effect parameters 7-12 (the studio effects),
                                  // v25: MODULATION, v26: AUTOMATION envelopes in the blocks, v27: PHRASEs, instrument MACROs

    void writeLong (juce::OutputStream& o, const void* data, size_t size)
    {
        o.writeIntBigEndian ((int) size);
        if (size > 0) o.write (data, size);
    }

    bool readLong (juce::InputStream& in, std::vector<uint8_t>& out, int maxSize)
    {
        const int n = in.readIntBigEndian();
        if (n < 0 || n > maxSize || n > in.getNumBytesRemaining()) return false;
        out.resize ((size_t) n);
        return n == 0 || in.read (out.data(), n) == n;
    }

    void writeSlot (juce::OutputStream& o, const FxSlot& s)
    {
        o.writeByte ((char) s.type);
        o.writeByte (s.bypass ? 1 : 0);
        for (int i = 0; i < kFxSavedParams; ++i) o.writeFloatBigEndian (s.p[i]);   // (the rest: v24, at the end)
        if (s.type == FxType::Plugin)   // v8: which plug-in, and its own settings
        {
            writeLong (o, s.pluginKey.data(), s.pluginKey.size());
            writeLong (o, s.pluginName.data(), s.pluginName.size());
            writeLong (o, s.pluginState.data(), s.pluginState.size());
        }
    }

    void writeTarget (juce::OutputStream& o, const AutoTarget& t)
    {
        o.writeIntBigEndian (t.target);
        o.writeIntBigEndian (t.param);
        writeLong (o, t.name.data(), t.name.size());
    }

    bool readTarget (juce::InputStream& in, AutoTarget& t)
    {
        t.target = in.readIntBigEndian();
        t.param = in.readIntBigEndian();
        std::vector<uint8_t> nm;
        if (! readLong (in, nm, 1 << 12)) return false;
        t.name.assign (nm.begin(), nm.end());
        const bool macro = (t.target >= kModMacroBase && t.target < kModMacroBase + kMods)
                        || (t.target >= kInstMacroBase && t.target < kInstMacroBase + kMixInstruments * kInstMacros)
                        || (isModModTarget (t.target) && t.param >= 0 && t.param < kModModParams);   // (D8: only with MODM - checked after reading)
        if (! macro && (t.target < -1 || t.target >= kAutoInstrumentBase + kMaxInstruments || (t.target >= kTotalSlots && t.target < kAutoInstrumentBase) || t.param < -1))
            t = AutoTarget {};
        return true;
    }

    void readSlot (juce::InputStream& in, FxSlot& s, int version)
    {
        const int t = (uint8_t) in.readByte();
        s.type = t < (int) FxType::Count ? (FxType) t : FxType::None;
        if (version < 8 && s.type == FxType::Plugin) s.type = FxType::None;
        s.bypass = in.readByte() != 0;
        for (int i = 0; i < kFxSavedParams; ++i) { const float f = in.readFloatBigEndian(); s.p[i] = std::isfinite (f) ? juce::jlimit (0.0f, 1.0f, f) : 0.0f; }
        if (s.type == FxType::Plugin)
        {
            std::vector<uint8_t> key, name;
            if (! readLong (in, key, 1 << 16) || ! readLong (in, name, 1 << 12) || ! readLong (in, s.pluginState, 64 << 20))
            {
                s = FxSlot {};   // damaged: leave the slot empty
                return;
            }
            s.pluginKey.assign (key.begin(), key.end());
            s.pluginName.assign (name.begin(), name.end());
        }
    }

    // (PR-SW-003) a float from a file: finite and in range, or the default (std::clamp passes NaN through)
    inline float finiteIn (float f, float lo, float hi, float def) { return std::isfinite (f) ? juce::jlimit (lo, hi, f) : def; }
    // (PR-SW-001) the most a song can unpack to: 63 instruments x 16 M stereo 16-bit samples is ~4 GiB, plus the rest
    constexpr uint64_t kMaxUnpacked = (uint64_t) 5 << 30;
    float readFloat (juce::InputStream& in, float lo, float hi, float def)
    {
        const float f = in.readFloatBigEndian();
        return std::isfinite (f) ? juce::jlimit (lo, hi, f) : def;
    }

    void writeStr (juce::OutputStream& o, const std::string& s)
    {
        const auto n = (uint16_t) std::min<size_t> (s.size(), 255);
        o.writeShortBigEndian ((short) n);
        o.write (s.data(), n);
    }

    std::string readStr (juce::InputStream& in)
    {
        const int n = (uint16_t) in.readShortBigEndian();
        std::string s ((size_t) std::clamp (n, 0, 255), ' ');
        in.read (s.data(), (int) s.size());
        return s;
    }
}

bool Song::fxIdsLegacy() const { return fxid::legacyOnly (*this); }   // (mixer stage 1)

// ---- v43 tagged chunks (Production Workflow; CP7 review s2A)
uint32_t songChunkCrc (const void* data, size_t size)
{
    static const auto table = []
    {
        std::array<uint32_t, 256> t {};
        for (uint32_t i = 0; i < 256; ++i) { uint32_t c = i; for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[i] = c; }
        return t;
    }();
    uint32_t c = 0xFFFFFFFFu;
    const auto* p = static_cast<const uint8_t*> (data);
    for (size_t i = 0; i < size; ++i) c = table[(c ^ p[i]) & 0xFFu] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

void writeSongChunks (juce::OutputStream& raw, const std::vector<SongChunk>& chunks)
{
    int required = 0;
    for (const auto& c : chunks) required += c.required ? 1 : 0;
    raw.writeShortBigEndian ((short) chunks.size());
    raw.writeShortBigEndian ((short) required);
    for (int pass = 0; pass < 2; ++pass)   // (REQUIRED first: a file cut off after them has lost only optional data)
        for (const auto& c : chunks)
        {
            if (c.required != (pass == 0)) continue;
            raw.write (c.tag.data(), 4);
            raw.writeByte ((char) (c.required ? 1 : 0));
            raw.writeIntBigEndian ((int) c.data.getSize());
            raw.writeIntBigEndian ((int) songChunkCrc (c.data.getData(), c.data.getSize()));
            raw.write (c.data.getData(), c.data.getSize());
        }
}

static bool validChunkTag (const char* t)
{
    for (int i = 0; i < 4; ++i) if (! ((t[i] >= 'A' && t[i] <= 'Z') || (t[i] >= '0' && t[i] <= '9'))) return false;
    return true;
}

ChunkReadResult readSongChunks (juce::InputStream& in, const std::set<std::string>& known)
{
    // every way it can go wrong ends with a named outcome - never a quiet stop:
    //  * the section, a header or a chunk's data cut off: Truncated - with every REQUIRED chunk read whole first, only optional data is
    //    lost (the song opens marked incomplete - unsaved, SAVE AS); a REQUIRED one cut off or missing: Refused
    //  * a count, length, tag or flag that can't be right, a duplicate REQUIRED chunk, a CRC that doesn't match a REQUIRED chunk: Refused
    //  * an unknown REQUIRED chunk, or flag bits this build doesn't know: Refused ("saved by a newer version")
    //  * an optional chunk that is unknown: passed over; one that is damaged (CRC) or a second copy of one: left out, said in `note`
    ChunkReadResult r;
    auto refuse = [&r] (const juce::String& why, bool newer = false) { r.status = newer ? ChunkReadResult::Newer : ChunkReadResult::Refused; r.error = why; return r; };
    if (in.getNumBytesRemaining() < 4) return refuse ("its newer section is missing - the file is cut off or damaged");
    const int count = (int) (uint16_t) in.readShortBigEndian();
    const int required = (int) (uint16_t) in.readShortBigEndian();
    if (count > kMaxSongChunks || required > count) return refuse ("its newer section's counts are damaged");
    std::set<std::string> seen;
    for (int c = 0; c < count; ++c)
    {
        const bool mustBeRequired = c < required;
        if (in.getNumBytesRemaining() < 13)
        {
            if (mustBeRequired) return refuse ("it is cut off inside its required data");
            r.status = ChunkReadResult::Truncated; r.note = "THE FILE ENDS EARLY: SOME OPTIONAL DATA IS MISSING"; return r;
        }
        char tag[4];
        in.read (tag, 4);
        const int flags = (int) (uint8_t) in.readByte();
        const int64_t len = (int64_t) (uint32_t) in.readIntBigEndian();
        const uint32_t crc = (uint32_t) in.readIntBigEndian();
        if (! validChunkTag (tag)) return refuse ("a chunk's name is damaged");
        if ((flags & ~1) != 0) return refuse ("it uses a feature this version doesn't know", true);
        const bool isRequired = (flags & 1) != 0;
        if (isRequired != mustBeRequired) return refuse ("its required and optional data are out of order");
        if (len > kMaxSongChunkBytes) return refuse ("a chunk claims more data than any song holds");
        const std::string t (tag, 4);
        if (len > in.getNumBytesRemaining())
        {
            if (isRequired) return refuse ("it is cut off inside its required data");
            r.status = ChunkReadResult::Truncated; r.note = "THE FILE ENDS EARLY: SOME OPTIONAL DATA IS MISSING"; return r;
        }
        SongChunk ch { t, isRequired, {} };
        if (len > 0 && in.readIntoMemoryBlock (ch.data, (ssize_t) len) != (size_t) len) return refuse ("a chunk couldn't be read");
        if (songChunkCrc (ch.data.getData(), ch.data.getSize()) != crc)
        {
            if (isRequired) return refuse ("its required data is damaged (checksum)");
            r.note = "SOME OPTIONAL DATA WAS DAMAGED AND IS LEFT OUT (" + juce::String (t) + ")";
            continue;
        }
        if (seen.count (t) != 0)
        {
            if (isRequired) return refuse ("a required chunk appears twice");
            r.note = "A SECOND COPY OF OPTIONAL DATA IS LEFT OUT (" + juce::String (t) + ")";
            continue;
        }
        seen.insert (t);
        if (known.count (t) == 0)
        {
            if (isRequired) return refuse ("it needs a newer version (" + juce::String (t) + ")", true);
            continue;   // (unknown and optional: passed over)
        }
        r.chunks.push_back (std::move (ch));
    }
    return r;
}

namespace
{
    // (v43) ROUT: the tracks' destinations and the groups; anything out of range, cut short or looping: false (the song is refused -
    // damaged routing is never changed silently)
    bool applyRouting (const juce::MemoryBlock& body, Song& s, std::string& why)
    {
        juce::MemoryInputStream r (body, false);
        auto need = [&r] (int64_t n) { return r.getNumBytesRemaining() >= n; };
        why = "its routing can't be read";
        if (! need (2) || r.readByte() != 1) { why = "its routing is in a layout this version doesn't know"; return false; }
        const int nt = (int) (uint8_t) r.readByte();
        if (nt != kMixTracks || ! need (nt + 1)) return false;
        auto& m = s.mixer;
        for (int t = 0; t < kMixTracks; ++t) { m.trackDest[t] = (int) (uint8_t) r.readByte(); if (! mixroute::validDest (m.trackDest[t])) { why = "a track's destination is out of range"; return false; } }
        if ((int) (uint8_t) r.readByte() != kGroups) return false;
        for (auto& g : m.group)
        {
            if (! need (1)) return false;
            const int len = (int) (uint8_t) r.readByte();
            if (len > 64 || ! need (len + 4 + 3 + 8)) return false;
            std::string nm ((size_t) len, ' ');
            if (len > 0) r.read (nm.data(), len);
            g.name = nm;
            g.volumeDb = r.readFloatBigEndian();
            g.pan = (int) (uint8_t) r.readByte();
            const int flags = (int) (uint8_t) r.readByte();
            g.dest = (int) (uint8_t) r.readByte();
            g.send[0] = r.readFloatBigEndian(); g.send[1] = r.readFloatBigEndian();
            if ((flags & ~7) != 0) { why = "its routing uses a setting this version doesn't know"; return false; }
            g.mute = (flags & 1) != 0; g.sendPre[0] = (flags & 2) != 0; g.sendPre[1] = (flags & 4) != 0;
            if (! std::isfinite (g.volumeDb) || g.volumeDb < -60.0f || g.volumeDb > 12.0f || ! std::isfinite (g.send[0]) || ! std::isfinite (g.send[1])
                || g.send[0] < 0.0f || g.send[0] > 1.0f || g.send[1] < 0.0f || g.send[1] > 1.0f) { why = "a group's level is out of range"; return false; }
        }
        if (r.getNumBytesRemaining() != 0) return false;
        return mixroute::valid (m, &why);
    }

    // (CP15 review s4 / s8) an EQ's 8 bands as a track's are written (flags used 1 / on 2, type, freq, gain, Q); read strictly: anything a
    // writer never writes - an unknown flag, on without used, an unknown type, a value out of range or not a number - is damaged. A band
    // not in use reads as new; a switched-off one keeps all its settings
    bool readBandsStrict (juce::MemoryInputStream& r, EqBand (&bands)[kEqBands])
    {
        for (auto& b : bands)
        {
            if (r.getNumBytesRemaining() < 14) return false;
            const int f = (int) (uint8_t) r.readByte();
            const int type = (int) (uint8_t) r.readByte();
            const float fr = r.readFloatBigEndian(), ga = r.readFloatBigEndian(), qq = r.readFloatBigEndian();
            if ((f & ~3) != 0 || ((f & 2) != 0 && (f & 1) == 0) || type >= (int) EqType::Count) return false;
            if (! std::isfinite (fr) || ! std::isfinite (ga) || ! std::isfinite (qq) || fr < 10.0f || fr > 22000.0f || ga < -24.0f || ga > 24.0f || qq < 0.1f || qq > 10.0f) return false;
            b = {};
            if ((f & 1) == 0) continue;
            b.used = true; b.on = (f & 2) != 0; b.type = (EqType) type; b.freq = fr; b.gain = ga; b.q = qq;
        }
        return true;
    }
    bool readEqBandsStrict (juce::MemoryInputStream& r, ChannelEq& q) { return readBandsStrict (r, q.band); }
    // (item 40) EQAB: layout 1, how many EQs, then each - whose (0 an instrument, 1 a track, 2 a group, 3 a return, 4 the master), which,
    // its BYPASS (1) and which of A / B is heard (2: B), the other set's 8 bands. Each once, each one that uses BYPASS or A / B (a writer
    // writes no other), in range, nothing after: anything else is damaged
    ChannelEq* eqOwnerOf (Song& s, int kind, int idx)
    {
        switch (kind)
        {
            case 0: return idx >= 0 && idx < (int) s.instruments.size() ? &s.instruments[(size_t) idx].eq : nullptr;
            case 1: return idx >= 0 && idx < kMixTracks ? &s.mixer.ch[idx].eq : nullptr;
            case 2: return idx >= 0 && idx < kGroups ? &s.mixer.group[idx].eq : nullptr;
            case 3: return idx >= 0 && idx < kReturns ? &s.mixer.ret[idx].eq : nullptr;
            case 4: return idx == 0 ? &s.mixer.master.eq : nullptr;
            default: return nullptr;
        }
    }
    bool applyEqAB (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream r (body, false);
        if (r.getNumBytesRemaining() < 3 || r.readByte() != 1) return false;
        const int count = (int) (uint16_t) r.readShortBigEndian();
        if (count < 1) return false;
        std::vector<ChannelEq*> seen;
        for (int e = 0; e < count; ++e)
        {
            if (r.getNumBytesRemaining() < 4) return false;
            const int kind = (int) (uint8_t) r.readByte();
            const int idx = (int) (uint16_t) r.readShortBigEndian();
            const int flags = (int) (uint8_t) r.readByte();
            auto* q = eqOwnerOf (s, kind, idx);
            if (q == nullptr || (flags & ~3) != 0 || std::find (seen.begin(), seen.end(), q) != seen.end()) return false;
            seen.push_back (q);
            if (! readBandsStrict (r, q->alt)) return false;
            q->bypass = (flags & 1) != 0; q->onB = (flags & 2) != 0;
            if (! q->abUsed()) return false;
        }
        return r.getNumBytesRemaining() == 0;
    }
    // GREQ: layout 1, the 8 groups' EQs - all there, nothing after, at least one set (a writer never writes it otherwise)
    bool applyGroupEq (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream r (body, false);
        if (r.getNumBytesRemaining() < 2 || r.readByte() != 1 || (int) (uint8_t) r.readByte() != kGroups) return false;
        bool any = false;
        for (auto& g : s.mixer.group) { if (! readEqBandsStrict (r, g.eq)) return false; any = any || g.eq.bandsUsed(); }
        return any && r.getNumBytesRemaining() == 0;
    }
    // RDST (CP15 review s5): layout 1, the 2 returns' destinations (0 = the master, g + 1 = group g) - at least one into a group (a writer
    // never writes it otherwise), each in range, and the whole routing without a circle (groups, sends, returns): anything else is damaged
    bool applyReturnDest (const juce::MemoryBlock& body, Song& s, std::string& why)
    {
        why = "its returns' routing doesn't read";
        if (body.getSize() != 2 + (size_t) kReturns) return false;
        const auto* b = static_cast<const uint8_t*> (body.getData());
        if (b[0] != 1 || b[1] != kReturns) return false;
        bool any = false;
        for (int r = 0; r < kReturns; ++r)
        {
            const int d = b[2 + r];
            if (! mixroute::validDest (d)) { why = "a return's destination is out of range"; return false; }
            s.mixer.ret[r].dest = d;
            any = any || d != 0;
        }
        if (! any) return false;
        return mixroute::valid (s.mixer, &why);
    }
    // RMEQ: layout 1, the 2 returns' EQs then the master's - the same rules
    bool applyBusEq (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream r (body, false);
        if (r.getNumBytesRemaining() < 2 || r.readByte() != 1 || (int) (uint8_t) r.readByte() != kReturns) return false;
        bool any = false;
        for (auto& rt : s.mixer.ret) { if (! readEqBandsStrict (r, rt.eq)) return false; any = any || rt.eq.bandsUsed(); }
        if (! readEqBandsStrict (r, s.mixer.master.eq)) return false;
        any = any || s.mixer.master.eq.bandsUsed();
        return any && r.getNumBytesRemaining() == 0;
    }

    // (Production Workflow item 9) TCHN: layout 1, then the 16 tracks' Paula channels (-1 its place's, else 0 .. 7) - all 17 bytes there,
    // each in range, at least one set (a writer never writes it otherwise): anything else is damaged
    bool applyTrackChannels (const juce::MemoryBlock& body, Song& s)
    {
        if (body.getSize() != 1 + (size_t) kMaxTracks) return false;
        const auto* b = static_cast<const int8_t*> (body.getData());
        if (b[0] != 1) return false;
        bool any = false;
        for (int t = 0; t < kMaxTracks; ++t)
        {
            const int v = b[1 + t];
            if (v < -1 || v >= Song::kPaulaChannels) return false;
            s.trackChannel[t] = (int8_t) v;
            any = any || v >= 0;
        }
        return any;
    }

    // (Production Workflow PW08) IREC: layout 1, how many, then the AS RECORDED instruments' numbers (0 .. 62), rising, each once, at least
    // one (a writer never writes it otherwise), each with a sample: anything else is damaged
    bool applyAsRecorded (const juce::MemoryBlock& body, Song& s)
    {
        if (body.getSize() < 2) return false;
        const auto* b = static_cast<const uint8_t*> (body.getData());
        const int n = b[1];
        if (b[0] != 1 || n < 1 || body.getSize() != 2 + (size_t) n) return false;
        int prev = -1;
        for (int k = 0; k < n; ++k)
        {
            const int i = b[2 + k];
            if (i <= prev || i >= kMaxInstruments || ! s.instruments[(size_t) i].hasData()) return false;
            s.instruments[(size_t) i].asRecorded = true;
            prev = i;
        }
        return true;
    }

    // ---- (PW.19) BREAK LAB's state: every value is held to what it can be when it is read, so nothing in a file can lead outside the sample or the preview
    // (PW.20) BLYR: layout 1; the samples, each once however many slots use it (rate, how many frames, one side or two, its name and where it came from, the frames); then each instrument
    // with layers: its number, the sample length its hits were found in, the levels of the break and of both, the hits, the four slots. A value out of range, a slot without its sample or anything left over: damaged
    void writeLayers (juce::OutputStream& o, const Song& s)
    {
        std::vector<const Instrument*> smp; int n = 0;
        for (const auto& in : s.instruments) if (in.layers != nullptr && in.hasData()) { ++n; for (const auto& l : in.layers->slot) if (l.sample != nullptr && std::find (smp.begin(), smp.end(), l.sample.get()) == smp.end()) smp.push_back (l.sample.get()); }
        auto text = [&o] (const std::string& t) { const int k = (int) std::min<size_t> (t.size(), kMaxSourcePath); o.writeShort ((short) k); o.write (t.data(), (size_t) k); };
        o.writeByte (1); o.writeShort ((short) smp.size());
        for (const auto* x : smp) { o.writeDouble (x->rate); o.writeInt ((int) x->data.size()); o.writeBool (x->isStereo()); text (x->name); text (x->sourcePath); for (const auto* d : { &x->data, &x->dataR }) for (auto v : *d) o.writeShort (v); }
        o.writeByte ((char) n);
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& in = s.instruments[(size_t) i]; if (in.layers == nullptr || ! in.hasData()) continue; const auto& l = *in.layers;
            o.writeByte ((char) i); o.writeInt (l.frames); o.writeFloat (l.breakDb); o.writeFloat (l.trimDb); o.writeShort ((short) std::min<size_t> (l.hits.size(), 4096)); for (size_t k = 0; k < std::min<size_t> (l.hits.size(), 4096); ++k) { o.writeDouble (l.hits[k].at); o.writeByte ((char) l.hits[k].kind); }
            for (const auto& t : l.slot)
            {
                o.writeShort (t.sample == nullptr ? (short) -1 : (short) (std::find (smp.begin(), smp.end(), t.sample.get()) - smp.begin())); o.writeByte ((char) ((t.on ? 1 : 0) | (t.invert ? 2 : 0) | (t.gated ? 4 : 0) | (t.follow ? 8 : 0))); o.writeByte ((char) t.coarse); o.writeByte ((char) t.filter);
                for (float v : { t.volume, t.pan, t.fine, t.start, t.end, t.attack, t.decay, t.sustain, t.release, t.cutoff, t.resonance, t.align }) o.writeFloat (v);
            }
        }
    }
    bool applyLayers (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream r (body, false); auto left = [&r] { return r.getNumBytesRemaining(); }; if (left() < 4 || r.readByte() != 1) return false; const int ns = (uint16_t) r.readShort(); if (ns < 1 || ns > kMaxInstruments * kLayerSlots) return false;
        auto text = [&] (std::string& v) { if (left() < 2) return false; const int n = (uint16_t) r.readShort(); if (n > (int) kMaxSourcePath || n > left()) return false; v.assign ((size_t) n, ' '); return n == 0 || r.read (v.data(), n) == n; };
        std::vector<std::shared_ptr<const Instrument>> smp; std::vector<bool> used ((size_t) ns);
        for (int k = 0; k < ns; ++k)
        {
            auto x = std::make_shared<Instrument>(); if (left() < 13) return false; const double rate = r.readDouble(); const int n = r.readInt(); const int sides = r.readByte(); if (! std::isfinite (rate) || rate < 100.0 || rate > 1.0e6 || n < 1 || sides < 0 || sides > 1) return false;
            if (! text (x->name) || ! text (x->sourcePath) || left() < (juce::int64) n * 2 * (1 + sides)) return false; x->rate = x->natRate = rate;
            for (int c = 0; c <= sides; ++c) { auto& d = c == 0 ? x->data : x->dataR; d.resize ((size_t) n); for (auto& v : d) v = r.readShort(); } smp.push_back (std::move (x));
        }
        if (left() < 1) return false; const int n = (uint8_t) r.readByte(); int prev = -1; if (n < 1 || n > kMaxInstruments) return false;
        for (int q = 0; q < n; ++q)
        {
            if (left() < 15) return false; const int i = (uint8_t) r.readByte(); auto l = std::make_shared<BreakLayers>(); l->frames = r.readInt(); l->breakDb = r.readFloat(); l->trimDb = r.readFloat(); if (! (l->breakDb >= kLayerSilent && l->breakDb <= 6.0f && l->trimDb >= -24.0f && l->trimDb <= 6.0f)) return false; const int nh = (uint16_t) r.readShort(); if (i <= prev || i >= kMaxInstruments || ! s.instruments[(size_t) i].hasData() || l->frames < 1 || nh > 4096 || left() < nh * 9 + kLayerSlots * 53) return false; prev = i; double was = 0.0;
            for (int k = 0; k < nh; ++k) { BreakLayers::Hit h; h.at = r.readDouble(); const int kind = (uint8_t) r.readByte(); if (! (h.at >= was && h.at <= 1.0) || kind > (int) HitKind::Other) return false; h.kind = (HitKind) kind; was = h.at; l->hits.push_back (h); }
            for (auto& t : l->slot)
            {
                const int at = r.readShort(), f = (uint8_t) r.readByte(); if (at < -1 || at >= ns || f > 15) return false; if (at >= 0) { t.sample = smp[(size_t) at]; used[(size_t) at] = true; } t.on = (f & 1) != 0; t.invert = (f & 2) != 0; t.gated = (f & 4) != 0; t.follow = (f & 8) != 0;
                t.coarse = (int8_t) r.readByte(); t.filter = (FilterType) (uint8_t) r.readByte(); for (float* v : { &t.volume, &t.pan, &t.fine, &t.start, &t.end, &t.attack, &t.decay, &t.sustain, &t.release, &t.cutoff, &t.resonance, &t.align }) *v = r.readFloat();
                auto held = t; held.keepInRange(); if (! (held == t)) return false;
            }
            if (! l->any()) return false; s.instruments[(size_t) i].layers = std::move (l);
        }
        return r.isExhausted() && std::find (used.begin(), used.end(), false) == used.end();
    }
    void writeLab (juce::OutputStream& o, const BreakLabState& s)
    {
        o.writeInt (s.length); o.writeByte ((char) s.cut); o.writeByte ((char) s.sens); o.writeByte ((char) s.bars); o.writeDouble (s.bpm); o.writeByte ((char) ((s.fit ? 1 : 0) | (s.keepPitch ? 2 : 0))); o.writeBool (s.keepTime); o.writeFloat (s.crossfade);
        o.writeByte ((char) s.slices.size()); for (const auto& h : s.slices) { o.writeInt (h.at); o.writeFloat (h.gain); o.writeByte ((char) h.pitch); o.writeFloat (h.stretch); o.writeByte ((char) h.filter); o.writeByte ((char) h.bits); o.writeFloat (h.attack); o.writeFloat (h.decay); o.writeFloat (h.cycle); o.writeByte ((char) h.length); o.writeByte ((char) ((h.reverse ? 1 : 0) | (h.lock ? 2 : 0))); o.writeByte ((char) h.kind); }
        o.writeShort ((short) s.kept.size()); for (int p : s.kept) o.writeInt (p);
        for (auto v : s.groove.late) o.writeByte ((char) v); for (auto v : s.groove.accent) o.writeByte ((char) v); o.writeShort ((short) s.groove.heard); o.writeByte ((char) ((s.grooveTaken ? 1 : 0) | (s.grooveTiming ? 2 : 0) | (s.grooveVolume ? 4 : 0) | (s.grooveAll ? 8 : 0))); o.writeByte ((char) s.grooveAmount);
        o.writeByte ((char) s.layer); o.writeFloat (s.layerLevel); for (bool k : s.layerKinds) o.writeBool (k);
        o.writeByte ((char) s.patternBars); o.writeByte ((char) s.style); o.writeByte ((char) s.wild); o.writeByte ((char) ((s.exact ? 1 : 0) | (s.patternMade ? 2 : 0) | (s.canRevert ? 4 : 0)));
        for (const auto* p : { &s.pattern, &s.before }) for (const auto& c : *p) { o.writeByte ((char) c.note); o.writeByte ((char) c.instr); o.writeByte ((char) c.cmd); o.writeByte ((char) c.param); o.writeByte ((char) c.cmd2); o.writeByte ((char) c.param2); }
        o.writeByte ((char) s.tool); o.writeByte ((char) kLabTools); for (const auto& t : s.ask) for (int v : t) o.writeShort ((short) v);
    }
    bool readLab (juce::InputStream& i, BreakLabState& s)
    {
        auto b = [&] { return (int) (uint8_t) i.readByte(); }; auto sb = [&] { return (int) (int8_t) i.readByte(); }; auto f = [&] (float lo, float hi, float other) { const float v = i.readFloat(); return std::isfinite (v) ? std::clamp (v, lo, hi) : other; };
        s.length = i.readInt(); s.cut = std::clamp (b(), 0, kLabSlices); s.sens = std::clamp (b(), 1, 100); s.bars = std::clamp (b(), 1, 4); if (s.bars == 3) s.bars = 2; const double bpm = i.readDouble(); s.bpm = std::isfinite (bpm) && bpm >= 20 && bpm <= 400 ? bpm : 0; { const int w = b(); s.fit = (w & 1) != 0; s.keepPitch = (w & 2) != 0; } s.keepTime = i.readBool(); s.crossfade = f (0, 20, 1);
        const int n = b(); if (n < 1 || n > kLabSlices || s.length < 1) return false; int last = -1;
        for (int k = 0; k < n; ++k)
        {
            LabSlice h; h.at = i.readInt(); if (h.at <= last || h.at >= s.length || (k == 0 && h.at != 0)) return false; last = h.at;
            h.gain = f (-24, 12, 0); h.pitch = std::clamp (sb(), -24, 24); h.stretch = f (25, 2000, 100); h.filter = std::clamp (sb(), -100, 100); h.bits = std::clamp (b(), 4, 16); h.attack = f (0, 20, 0); h.decay = f (0, 100, 100); h.cycle = f (1, 100, 35); h.length = std::clamp (b(), 0, kLabLengths - 1); const int w = b(); h.reverse = (w & 1) != 0; h.lock = (w & 2) != 0; h.kind = std::clamp (sb(), -1, 3); s.slices.push_back (h);
        }
        const int kept = i.readShort(); if (kept < 0 || kept > 4096 || i.getNumBytesRemaining() < (juce::int64) kept * 4) return false; for (int k = 0; k < kept; ++k) s.kept.push_back (i.readInt());
        for (auto& v : s.groove.late) v = (uint8_t) std::min (b(), 99); for (auto& v : s.groove.accent) v = (uint8_t) std::clamp (b(), 1, 200); s.groove.heard = (uint16_t) i.readShort(); const int g = b(); s.grooveTaken = (g & 1) != 0; s.grooveTiming = (g & 2) != 0; s.grooveVolume = (g & 4) != 0; s.grooveAll = (g & 8) != 0; s.grooveAmount = std::min (b(), 100);
        s.layer = sb(); if (s.layer < -1 || s.layer >= kMaxInstruments) s.layer = -1; s.layerLevel = f (-24, 12, -8); for (auto& k : s.layerKinds) k = i.readBool();
        s.patternBars = b(); if (s.patternBars != 1 && s.patternBars != 2 && s.patternBars != 4) return false; s.style = std::min (b(), kBeatStyles - 1); s.wild = std::min (b(), 100); const int w = b(); s.exact = (w & 1) != 0; s.patternMade = (w & 2) != 0; s.canRevert = (w & 4) != 0;
        for (auto* p : { &s.pattern, &s.before }) for (auto& c : *p) { c.note = (uint8_t) b(); c.instr = (uint8_t) std::min (b(), 1); c.cmd = (uint8_t) b(); c.param = (uint8_t) b(); c.cmd2 = (uint8_t) b(); c.param2 = (uint8_t) b(); if (c.note > kNoteMax && c.note != kNoteOff) c.note = 0; if (! commandKnown (c.cmd)) c.cmd = c.param = 0; if (! commandKnown (c.cmd2)) c.cmd2 = c.param2 = 0; }
        s.tool = std::min (b(), kLabTools - 1); const int tools = b(); if (tools != kLabTools || i.getNumBytesRemaining() != kLabTools * 8) return false;
        for (int t = 0; t < kLabTools; ++t) for (int k = 0; k < 4; ++k) { const auto& a = labToolAsk (t); const int v = i.readShort(); s.ask[(size_t) t][(size_t) k] = k < 2 ? std::clamp (v, a.lo[k], a.hi[k]) : std::clamp (v, 0, std::max (0, (int) a.choice[k - 2].size() - 1)); }
        return true;
    }
    bool applyLabs (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream i (body, false); if (i.readByte() != 1) return false; const int n = (uint8_t) i.readByte(); bool all = true;
        for (int k = 0; k < n; ++k)
        {
            const int at = (uint8_t) i.readByte(), size = i.readInt(); if (at >= kMaxInstruments || size < 1 || size > i.getNumBytesRemaining()) return false;
            juce::MemoryBlock one; i.readIntoMemoryBlock (one, size); juce::MemoryInputStream r (one, false); auto lab = std::make_shared<BreakLabState>(); auto& in = s.instruments[(size_t) at];
            if (readLab (r, *lab) && lab->length == (int) in.data.size()) in.lab = lab; else all = false;
        }
        return all && i.isExhausted();
    }

    // (PW.21) SYST: layout 1, how many, then the number (0 .. 62, rising) of each instrument whose ENV START or OSC PHASE is set, or automated (a lane, a knob). To what is among the synth's own settings, in the lane or in the pattern
    bool synthStartReads (const juce::MemoryBlock& body)
    {
        const auto* b = static_cast<const uint8_t*> (body.getData()); if (body.getSize() < 3 || b[0] != 1 || b[1] < 1 || body.getSize() != 2 + (size_t) b[1]) return false;
        for (int k = 0, prev = -1; k < b[1]; ++k) { if (b[2 + k] >= kMaxInstruments || (int) b[2 + k] <= prev) return false; prev = b[2 + k]; } return true;
    }

    // (one instrument's ANTI-CLICK) IACK: layout 1, how many, then for each its number (0 .. 62, rising) and its choice: 1 OFF, 2 1 ms, 3 2 ms. Anything else is damaged
    bool applyInstrumentAntiClick (const juce::MemoryBlock& body, Song& s)
    {
        if (body.getSize() < 2) return false;
        const auto* b = static_cast<const uint8_t*> (body.getData()); const int n = b[1];
        if (b[0] != 1 || n < 1 || body.getSize() != 2 + 2 * (size_t) n) return false;
        int prev = -1;
        for (int k = 0; k < n; ++k)
        {
            const int i = b[2 + 2 * k], v = b[3 + 2 * k];
            if (i <= prev || i >= kMaxInstruments || v < 1 || v > 3) return false;
            s.instruments[(size_t) i].antiClick = (uint8_t) v; prev = i;
        }
        return true;
    }

    // (Production Workflow item 28) IMNO: layout 1, how many, then the MONO instruments' numbers (0 .. 62), rising, each once, at least one
    // (a writer never writes it otherwise): anything else is damaged
    bool applyMonoInstruments (const juce::MemoryBlock& body, Song& s)
    {
        if (body.getSize() < 2) return false;
        const auto* b = static_cast<const uint8_t*> (body.getData());
        const int n = b[1];
        if (b[0] != 1 || n < 1 || body.getSize() != 2 + (size_t) n) return false;
        int prev = -1;
        for (int k = 0; k < n; ++k)
        {
            const int i = b[2 + k];
            if (i <= prev || i >= kMaxInstruments) return false;
            s.instruments[(size_t) i].mono = true;
            prev = i;
        }
        return true;
    }

    // (Modulation V4, MOD-V4 A) a bank's modulator, whole: source; its 6 controls, 16 steps; the v41 settings (offset, delay, fade, flags,
    // steps, swing, steps 17-32, the drawn points, the sustain point); its AUTO instrument (-1); then its routes - how many, and for each its
    // place (0 .. 7: a link moves a route's AMOUNT by its place), target, control, amount, base, the effect it was set to (fxId) and its name
    // layout 3 (PW.6): + TRIGGER, the drawn line's and RATE's switches, an ENV's DELAY and HOLD, after its notes' instrument; up to 64 points
    void writeBankModulator (juce::OutputStream& o, const Modulator& md, int layout, const std::function<int (int)>& placeOf)
    {
        o.writeByte ((char) md.source);
        for (float v : md.p) o.writeFloatBigEndian (v);
        for (float v : md.steps) o.writeFloatBigEndian (v);
        const auto& x = md.x;
        o.writeFloatBigEndian (x.offset); o.writeFloatBigEndian (x.delay); o.writeFloatBigEndian (x.fade);
        o.writeByte ((char) ((x.unipolar ? 1 : 0) | (x.oneShot ? 2 : 0) | (x.drawn ? 4 : 0) | (x.bypass ? 8 : 0)));
        o.writeByte ((char) std::clamp (x.stepCount, 0, kModStepsMax));
        o.writeFloatBigEndian (x.swing);
        for (float v : x.steps2) o.writeFloatBigEndian (v);
        const int n = std::clamp (x.numPts, 0, layout >= 3 ? kModPoints : kModPointsPool);
        o.writeByte ((char) n);
        o.writeByte ((char) (x.sustainPt >= 0 && x.sustainPt < n ? x.sustainPt + 1 : 0));
        for (int k = 0; k < n; ++k) { o.writeFloatBigEndian (x.pts[k].t); o.writeFloatBigEndian (x.pts[k].v); o.writeFloatBigEndian (x.pts[k].curve); }
        o.writeByte ((char) (x.notesInstr >= 0 && x.notesInstr < kMaxInstruments ? x.notesInstr + 1 : 0));
        if (layout >= 3)
        {
            o.writeByte ((char) x.trig); o.writeByte ((char) ((x.smooth ? 1 : 0) | (x.fullDivs ? 2 : 0)));
            o.writeFloatBigEndian (x.envDelay); o.writeFloatBigEndian (x.envHold);
            for (float c : x.envCurve) o.writeFloatBigEndian (c);
        }
        int routes = 0;
        for (const auto& r : md.route) routes += r.valid();
        o.writeByte ((char) routes);
        for (int k = 0; k < kModRoutes; ++k)
        {
            const auto& r = md.route[k];
            if (! r.valid()) continue;
            o.writeByte ((char) k); o.writeIntBigEndian (isModModTarget (r.target) ? kModModBase + placeOf (r.target - kModModBase) : r.target); o.writeIntBigEndian (r.param);
            o.writeFloatBigEndian (r.amount); o.writeFloatBigEndian (r.base); o.writeIntBigEndian ((int) r.fxId);
            writeLong (o, r.name.data(), r.name.size());
            if (layout >= 3) o.writeByte (r.off ? 1 : 0);
            writeLong (o, r.paramId.data(), r.paramId.size());   // (layout 2, MOD-V4 C: a hosted parameter's ID - empty for anything else)
        }
    }
    bool readBankModulator (juce::InputStream& in, Modulator& md, int layout)
    {
        md = Modulator {};
        const int src = (uint8_t) in.readByte();
        if (src < 0 || src >= (int) ModSource::Count) return false;
        md.source = (ModSource) src;
        auto finite = [] (float v) { return std::isfinite (v); };
        for (auto& v : md.p) { v = in.readFloatBigEndian(); if (! finite (v)) return false; }
        for (auto& v : md.steps) { v = in.readFloatBigEndian(); if (! finite (v)) return false; }
        auto& x = md.x;
        x.offset = in.readFloatBigEndian(); x.delay = in.readFloatBigEndian(); x.fade = in.readFloatBigEndian();
        const int flags = (uint8_t) in.readByte();
        x.unipolar = (flags & 1) != 0; x.oneShot = (flags & 2) != 0; x.drawn = (flags & 4) != 0; x.bypass = (flags & 8) != 0;
        x.stepCount = (uint8_t) in.readByte();
        x.swing = in.readFloatBigEndian();
        for (auto& v : x.steps2) v = in.readFloatBigEndian();
        x.numPts = (uint8_t) in.readByte();
        const int sus = (uint8_t) in.readByte();
        if ((flags & ~15) != 0 || x.stepCount > kModStepsMax || x.numPts > (layout >= 3 ? kModPoints : kModPointsPool) || sus > x.numPts || ! finite (x.offset) || ! finite (x.delay) || ! finite (x.fade) || ! finite (x.swing)) return false;
        x.sustainPt = sus - 1;
        for (int k = 0; k < x.numPts; ++k) { x.pts[k].t = in.readFloatBigEndian(); x.pts[k].v = in.readFloatBigEndian(); x.pts[k].curve = in.readFloatBigEndian(); }
        const int ni = (uint8_t) in.readByte();
        if (ni > kMaxInstruments) return false;
        x.notesInstr = ni - 1;
        if (layout >= 3)
        {
            const int tr = (uint8_t) in.readByte(), sw = (uint8_t) in.readByte();
            x.envDelay = in.readFloatBigEndian(); x.envHold = in.readFloatBigEndian();
            for (auto& c : x.envCurve) { c = in.readFloatBigEndian(); if (! finite (c) || std::abs (c) > 1.0f) return false; }
            if (tr >= (int) ModTrig::Count || (sw & ~3) != 0 || ! finite (x.envDelay) || ! finite (x.envHold)) return false;
            x.trig = (ModTrig) tr; x.smooth = (sw & 1) != 0; x.fullDivs = (sw & 2) != 0;
        }
        const int routes = (uint8_t) in.readByte();
        if (routes > kModRoutes) return false;
        int prev = -1;
        for (int i = 0; i < routes; ++i)
        {
            const int k = (uint8_t) in.readByte();
            if (k <= prev || k >= kModRoutes) return false;
            auto& r = md.route[k];
            r.target = in.readIntBigEndian(); r.param = in.readIntBigEndian();
            r.amount = in.readFloatBigEndian(); r.base = in.readFloatBigEndian(); r.fxId = (uint32_t) in.readIntBigEndian();
            std::vector<uint8_t> nm;
            if (! readLong (in, nm, 1 << 12) || ! r.valid() || ! finite (r.amount) || ! finite (r.base)) return false;
            r.name.assign (nm.begin(), nm.end());
            if (layout >= 3) { const int off = (uint8_t) in.readByte(); if (off > 1) return false; r.off = off != 0; }
            if (layout >= 2)
            {
                std::vector<uint8_t> id;
                if (! readLong (in, id, 1 << 10)) return false;
                r.paramId.assign (id.begin(), id.end());
            }
            // a link inside the bank only (its own sources)
            if (isModModTarget (r.target) && (r.target - kModModBase >= (layout >= 3 ? kBankSources : kPw5BankSources) || r.param >= kModModParams)) return false;
            if (layout < 3 && isModModTarget (r.target)) r.target = kModModBase + bankSourceFromPw5 (r.target - kModModBase);   // (the same source, where it is now)
            prev = k;
        }
        return true;   // (the caller checks that the record ends here)
    }
    // IBNK: layout 2 (1: before MOD-V4 C - no parameter IDs; still read), how many banks, then for each its instrument (0 .. 62, rising, each once) and its 9 modulators, each after its length
    // (uint16). MBNK: the layout and PW.5's mixer bank the same way. Layout 3 (PW.6): 20 modulators each - written only when a bank uses
    // something PW.5 didn't have (bankNeedsPw6), so every other song still opens in PW.5. MCBK (PW.6): layout 3, how many, then each mixer
    // channel's number (rising) and bank. Anything else - a short or long record, an unknown value, a
    // link outside the bank or in a circle, more than 64 routes - is damaged
    bool bankNeedsPw6 (const ModBank& b)
    {
        static const ModBank fresh = makeModBank();
        bool old[kBankSources] {};
        for (int k = 0; k < kPw5BankSources; ++k) old[bankSourceFromPw5 (k)] = true;
        if (b.routes() > kPw5BankRouteCap) return true;
        for (int k = 0; k < kBankSources; ++k)
        {
            if (old[k] ? b.src[k].x.usesPw6() : ! (b.src[k] == fresh.src[k])) return true;
            for (const auto& r : b.src[k].route) if (r.valid() && r.off) return true;
            for (const auto& r : b.src[k].route) if (r.valid() && isInstStripTarget (r.target) && r.param >= kModInstStripGains) return true;   // (its filter, envelopes, WIDTH: PW.6 corrections, R01)
            for (const auto& r : b.src[k].route) if (r.valid() && isModModTarget (r.target) && ! (r.target - kModModBase < kBankSources && old[r.target - kModModBase])) return true;
        }
        return false;
    }
    void writeBank (juce::OutputStream& o, const ModBank& b, int layout)
    {
        auto placeOf = [layout] (int k) { if (layout < 3) for (int p = 0; p < kPw5BankSources; ++p) if (bankSourceFromPw5 (p) == k) return p; return k; };
        for (int k = 0; k < (layout >= 3 ? kBankSources : kPw5BankSources); ++k)
        {
            const auto& md = b.src[layout >= 3 ? k : bankSourceFromPw5 (k)];
            juce::MemoryOutputStream rec;
            writeBankModulator (rec, md, layout, placeOf);
            o.writeShortBigEndian ((short) rec.getDataSize());
            o.write (rec.getData(), rec.getDataSize());
        }
    }
    bool readBank (juce::InputStream& in, ModBank& b, int layout)
    {
        if (layout < 3) b = makeModBank();   // (a PW.5 bank: its nine sources in their places now, the others as a new bank has them)
        for (int k = 0; k < (layout >= 3 ? kBankSources : kPw5BankSources); ++k)
        {
            auto& md = b.src[layout >= 3 ? k : bankSourceFromPw5 (k)];
            const int len = (uint16_t) in.readShortBigEndian();
            if (len <= 0 || len > in.getNumBytesRemaining()) return false;
            juce::MemoryBlock rec ((size_t) len);
            if (in.read (rec.getData(), len) != len) return false;
            juce::MemoryInputStream r (rec, false);
            if (! readBankModulator (r, md, layout) || r.getNumBytesRemaining() != 0) return false;
        }
        if (b.routes() > (layout >= 3 ? kBankRouteCap : kPw5BankRouteCap)) return false;
        for (int m = 0; m < kBankSources; ++m)
            for (const auto& r : b.src[m].route)
                if (r.valid() && isModModTarget (r.target))
                {
                    ModBank without = b;   // (would this link close a circle with the others)
                    for (auto& rr : without.src[m].route) if (&rr - without.src[m].route == &r - b.src[m].route) rr = ModRoute {};
                    if (without.linkWouldCycle (m, r.target - kModModBase)) return false;
                }
        return true;
    }
    bool applyDrumLabs (const juce::MemoryBlock& body, Song& s, juce::String& why)
    {
        juce::MemoryInputStream r (body, false); if (r.getNumBytesRemaining() < 2) return false; const int layout = r.readByte(); if (layout < 1 || layout > 3) return false;
        const int n = (uint8_t) r.readByte(); if (n < 1) return false; int prev = -1;
        for (int k = 0; k < n; ++k)
        {
            if (r.getNumBytesRemaining() < 1) return false;
            const int i = (uint8_t) r.readByte(); if (i <= prev || i >= kMaxInstruments || ! s.instruments[(size_t) i].plugin || s.instruments[(size_t) i].pluginKey != kDrumLabKey) return false; prev = i;
            auto kit = std::make_unique<DrumKit>(); if (! readKit (r, *kit, why, layout)) return false;
            s.instruments[(size_t) i].kit.reset (kit.release());
        }
        for (const auto& in : s.instruments) if (in.plugin && in.pluginKey == kDrumLabKey && ! in.kit) return false;
        return r.getNumBytesRemaining() == 0;
    }
    bool applyInstrumentBanks (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream in (body, false);
        const int layout = (uint8_t) in.readByte();
        if (layout < 1 || layout > 3) return false;
        const int n = (uint8_t) in.readByte();
        if (n < 1) return false;
        int prev = -1;
        for (int k = 0; k < n; ++k)
        {
            const int i = (uint8_t) in.readByte();
            if (i <= prev || i >= kMaxInstruments) return false;
            auto bank = std::make_unique<ModBank>();
            if (! readBank (in, *bank, layout)) return false;
            s.instruments[(size_t) i].bank.p = std::move (bank);
            prev = i;
        }
        return in.getNumBytesRemaining() == 0;
    }
    bool applyHostDials (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream in (body, false);
        if (in.readByte() != 1) return false;
        const int n = (uint16_t) in.readShortBigEndian();
        std::vector<std::pair<int, std::vector<HostDial>>> got;
        for (int k = 0; k < n; ++k)
        {
            const int o = (uint16_t) in.readShortBigEndian();
            if (! (o < kMaxInstruments || (o >= 1000 && o < 1000 + kTotalSlots))) return false;
            std::vector<HostDial> d ((size_t) kHostDials);
            for (auto& x : d)
            {
                x.index = in.readIntBigEndian();
                std::vector<uint8_t> id;
                if (x.index < -1 || ! readLong (in, id, 1 << 10)) return false;
                x.id.assign (id.begin(), id.end());
            }
            got.push_back ({ o, std::move (d) });
        }
        if (in.getNumBytesRemaining() != 0) return false;
        for (auto& [o, d] : got) (o < 1000 ? s.instruments[(size_t) o].dials : s.mixer.slot (o - 1000).dials) = std::move (d);
        return true;
    }
    bool applyChannelBanks (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream in (body, false);
        if ((uint8_t) in.readByte() != 3) return false;
        const int n = (uint8_t) in.readByte();
        if (n < 1) return false;
        int prev = -1;
        for (int k = 0; k < n; ++k)
        {
            const int c = (uint8_t) in.readByte();
            if (c <= prev || c >= kChanBanks) return false;
            auto bank = std::make_unique<ModBank>();
            if (! readBank (in, *bank, 3)) return false;
            s.mixer.chanBank[c].p = std::move (bank);
            prev = c;
        }
        return in.getNumBytesRemaining() == 0;
    }
    bool applyMixerBank (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream in (body, false);
        const int layout = (uint8_t) in.readByte();
        if (layout < 1 || layout > 3) return false;
        auto bank = std::make_unique<ModBank>();
        if (! readBank (in, *bank, layout) || in.getNumBytesRemaining() != 0) return false;
        s.mixer.bank.p = std::move (bank);
        return true;
    }

    // (Production Workflow item 32) MNIN: layout 1, how many, then for each modulator triggered by an instrument's notes (AUTO) its number
    // (0 .. 31, rising, each once, one in use) and the instrument's (0 .. 62): anything else is damaged
    bool applyModNotesByInstrument (const juce::MemoryBlock& body, Song& s)
    {
        if (body.getSize() < 2) return false;
        const auto* b = static_cast<const uint8_t*> (body.getData());
        const int n = b[1];
        if (b[0] != 1 || n < 1 || body.getSize() != 2 + (size_t) n * 2) return false;
        int prev = -1;
        for (int k = 0; k < n; ++k)
        {
            const int m = b[2 + k * 2], i = b[3 + k * 2];
            if (m <= prev || m >= kMods || i >= kMaxInstruments || ! s.mixer.mods.mod[m].on()) return false;
            s.mixer.mods.mod[m].x.notesInstr = i;
            prev = m;
        }
        return true;
    }

    // (Production Workflow item 29) IOUT: layout 1, how many, then for each instrument whose OUT isn't 0 dB its number (0 .. 62, rising, each
    // once) and its OUT in hundredths of a dB (int16, big-endian, -6000 .. 1200, never 0): anything else is damaged
    bool applyInstrumentOut (const juce::MemoryBlock& body, Song& s)
    {
        if (body.getSize() < 2) return false;
        const auto* b = static_cast<const uint8_t*> (body.getData());
        const int n = b[1];
        if (b[0] != 1 || n < 1 || body.getSize() != 2 + (size_t) n * 3) return false;
        int prev = -1;
        for (int k = 0; k < n; ++k)
        {
            const uint8_t* e = b + 2 + k * 3;
            const int i = e[0];
            const int cdb = (int16_t) (uint16_t) ((e[1] << 8) | e[2]);
            if (i <= prev || i >= kMaxInstruments || cdb == 0 || cdb < (int) (Instrument::kOutMinDb * 100) || cdb > (int) (Instrument::kOutMaxDb * 100)) return false;
            s.instruments[(size_t) i].outDb = (float) cdb / 100.0f;
            prev = i;
        }
        return true;
    }

    // (NEW-062 Option B) ATIM: layout 1, then the lanes' timing - 1 corrected (the only value a writer writes: legacy is the absence)
    bool applyAutomationTiming (const juce::MemoryBlock& body, Song& s)
    {
        if (body.getSize() != 2) return false;
        const auto* b = static_cast<const uint8_t*> (body.getData());
        if (b[0] != 1 || b[1] != 1) return false;
        s.automationLegacy = false;
        return true;
    }

    // (NEW-102, NEW-103) NTIM: layout 1, then 1: corrected (legacy is the absence)
    bool applyNoteTiming (const juce::MemoryBlock& body, Song& s)
    {
        const auto* b = static_cast<const uint8_t*> (body.getData());
        if (body.getSize() != 2 || b[0] != 1 || b[1] != 1) return false;
        s.noteTimingLegacy = false; return true;
    }

    // (v43, mixer stage 6) INS8: the effects in the new slots. Every record whole and in range, each slot once, a known effect in each -
    // else false (the song is refused: its sound would be missing an effect)
    // (D8) MODM: every record whole and in range, each modulator once and in use, its routes' places matching what the mixer section
    // gave it, each link to another modulator's control
    bool applyModLinks (const juce::MemoryBlock& body, Song& s, std::string& why)
    {
        juce::MemoryInputStream r (body, false);
        auto need = [&r] (int64_t n) { return r.getNumBytesRemaining() >= n; };
        why = "its modulator links can't be read";
        if (! need (2)) return false;
        if (r.readByte() != 1) { why = "its modulator links are in a layout this version doesn't know"; return false; }
        const int count = (int) (uint8_t) r.readByte();
        if (count > kMods) return false;
        bool seen[kMods] {};
        for (int n = 0; n < count; ++n)
        {
            if (! need (3)) return false;
            const int m = (int) (uint8_t) r.readByte(), pos = (int) (uint8_t) r.readByte(), links = (int) (uint8_t) r.readByte();
            if (m >= kMods || seen[m]) { why = "a modulator's links are in it twice, or for none"; return false; }
            seen[m] = true;
            auto& md = s.mixer.mods.mod[m];
            if (! md.on() || (links & ~pos) != 0) { why = "a modulator's links don't fit it"; return false; }
            int plain = 0;
            for (int k = 0; k < kModRoutes; ++k) plain += ((pos >> k) & 1) && ! ((links >> k) & 1);
            for (int k = 0; k < kModRoutes; ++k) if (md.route[k].valid() != (k < plain)) { why = "a modulator's routes don't match its links"; return false; }
            ModRoute placed[kModRoutes];
            for (int k = 0, j = 0; k < kModRoutes; ++k) if (((pos >> k) & 1) && ! ((links >> k) & 1)) placed[k] = md.route[j++];
            for (int k = 0; k < kModRoutes; ++k)
            {
                if (! ((links >> k) & 1)) continue;
                if (! need (16)) return false;
                ModRoute lr;
                lr.target = r.readIntBigEndian(); lr.param = r.readIntBigEndian();
                lr.amount = readFloat (r, -1.0f, 1.0f, 0.0f); lr.base = readFloat (r, 0.0f, 1.0f, 0.5f);
                std::vector<uint8_t> nm;
                if (! readLong (r, nm, 1 << 12)) return false;
                lr.name.assign (nm.begin(), nm.end());
                if (! isModModTarget (lr.target) || lr.target - kModModBase == m || lr.param < 0 || lr.param >= kModModParams)
                { why = "a modulator link aims at no modulator's control"; return false; }
                placed[k] = lr;
            }
            for (int k = 0; k < kModRoutes; ++k) md.route[k] = placed[k];
        }
        if (r.getNumBytesRemaining() != 0) { why = "its modulator links have something after them"; return false; }
        return true;
    }

    bool applyInserts (const juce::MemoryBlock& body, Song& s, std::string& why)
    {
        juce::MemoryInputStream r (body, false);
        auto need = [&r] (int64_t n) { return r.getNumBytesRemaining() >= n; };
        why = "its extra inserts can't be read";
        if (! need (3)) return false;
        if (r.readByte() != 1) { why = "its extra inserts are in a layout this version doesn't know"; return false; }
        const int n = (int) (uint16_t) r.readShortBigEndian();
        if (n > kTotalSlots - kLegacySlots) return false;
        std::set<int> seen;
        for (int k = 0; k < n; ++k)
        {
            if (! need (2 + 2 + kFxSavedParams * 4 + (kFxParams - kFxSavedParams) * 4)) return false;
            const int slot = (int) (uint16_t) r.readShortBigEndian();
            if (slot < kLegacySlots || slot >= kTotalSlots || ! seen.insert (slot).second) { why = "an extra insert's slot is out of range or given twice"; return false; }
            const int typeByte = (int) (uint8_t) r.readByte();
            r.setPosition (r.getPosition() - 1);
            FxSlot sl;
            readSlot (r, sl, 43);
            if (typeByte == 0 || typeByte >= (int) FxType::Count) { why = "an extra insert holds an effect this version doesn't know"; return false; }
            if (sl.type == FxType::None) return false;   // (a plug-in record cut short)
            if (! need ((kFxParams - kFxSavedParams) * 4)) return false;
            for (int q = kFxSavedParams; q < kFxParams; ++q)
            {
                const float f = r.readFloatBigEndian();
                if (! std::isfinite (f) || f < 0.0f || f > 1.0f) { why = "an extra insert's setting is out of range"; return false; }
                sl.p[q] = f;
            }
            sl.fxId = 0;
            s.mixer.slot (slot) = sl;
        }
        return r.getNumBytesRemaining() == 0;
    }

    // (PW.10, NEW-101) reading a saved instrument: its targets are put right afterwards (adoptInstrument), so one that names the place it was saved from is no damage
    thread_local bool readingInstrument = false;
    thread_local bool readingKit = false;   // (item 34: the song inside a DRUM LAB's kit is being read: no lab in it)
    // (v43) FXID: every effect's id (each effect once, in a slot that has one) and every target's; anything that doesn't fit: false
    bool applyFxIds (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream r (body, false);
        auto need = [&r] (int64_t n) { return r.getNumBytesRemaining() >= n; };
        if (! need (2)) return false;
        const int nfx = (int) (uint16_t) r.readShortBigEndian();
        if (nfx > kTotalSlots || ! need ((int64_t) nfx * 6 + 4)) return false;
        std::set<uint32_t> ids; std::set<int> slots;
        for (int k = 0; k < nfx; ++k)
        {
            const int slot = (int) (uint16_t) r.readShortBigEndian();
            const uint32_t id = (uint32_t) r.readIntBigEndian();
            if (slot >= kTotalSlots || id == 0 || id > fxid::kMaxFxId || s.mixer.slot (slot).type == FxType::None || ! ids.insert (id).second || ! slots.insert (slot).second) return false;
            s.mixer.slot (slot).fxId = id;
        }
        for (int i = 0; i < kTotalSlots; ++i) if (s.mixer.slot (i).type != FxType::None && slots.count (i) == 0) return false;   // (an effect without its id)
        const int lanes = r.readIntBigEndian();
        int have = 0; for (const auto& b : s.blocks) have += (int) b.lanes.size();
        if (lanes != have || ! need ((int64_t) lanes * 10)) return false;
        std::set<std::pair<int, int>> laneSeen;   // (CP8 review B: each lane once - a second record for one lane means another is missing)
        for (int k = 0; k < lanes; ++k)
        {
            const int bi = r.readIntBigEndian(), li = (int) (uint16_t) r.readShortBigEndian();
            const uint32_t id = (uint32_t) r.readIntBigEndian();
            if (bi < 0 || bi >= (int) s.blocks.size() || li >= (int) s.blocks[(size_t) bi].lanes.size() || id > fxid::kMaxFxId || ! laneSeen.insert ({ bi, li }).second) return false;
            s.blocks[(size_t) bi].lanes[(size_t) li].fxId = id;
        }
        const int64_t rest = ((int64_t) kMixTracks * kTrackKnobs + (int64_t) kMods * kModRoutes + (int64_t) kMixInstruments * kInstMacros * kInstMacroRoutes) * 4;
        if (r.getNumBytesRemaining() != rest) return false;
        for (auto& t : s.mixer.trackAuto) for (auto& k : t) k.fxId = (uint32_t) r.readIntBigEndian();
        for (auto& m : s.mixer.mods.mod) for (auto& rt : m.route) rt.fxId = (uint32_t) r.readIntBigEndian();
        for (auto& in : s.mixer.instMacro) for (auto& k : in) for (auto& rt : k.route) rt.fxId = (uint32_t) r.readIntBigEndian();
        // (CP8 review B) no mapping that could redirect: a target holding an effect's id must be on that effect's slot (a target whose id
        // names an effect in another slot would follow it there on a later move - damaged, not a kept orphan); no id past the allocator's
        std::map<uint32_t, int> slotOf;
        for (int i = 0; i < kTotalSlots; ++i) if (s.mixer.slot (i).fxId != 0) slotOf[s.mixer.slot (i).fxId] = i;
        bool ok = true;
        fxid::eachTarget (s, [&] (int& tslot, uint32_t& id)
        {
            if (id > fxid::kMaxFxId) ok = false;
            else if (id != 0) if (auto it = slotOf.find (id); it != slotOf.end() && it->second != tslot && ! readingInstrument) ok = false;
        });
        return ok;
    }

    // (MOD-V4 C) LPID: the lanes' hosted parameter IDs. Optional: anything that doesn't read whole is left out (the lanes play by index, as
    // before), never half-applied; an entry naming no lane of the song is passed over
    bool applyLaneParamIds (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream r (body, false);
        if (r.getNumBytesRemaining() < 5 || r.readByte() != 1) return false;
        const int64_t n = (int64_t) (uint32_t) r.readIntBigEndian();
        if (n > r.getNumBytesRemaining() / 11) return false;   // (each at least 11 bytes)
        std::vector<std::tuple<int, int, int, std::string>> got;
        got.reserve ((size_t) n);
        for (int64_t k = 0; k < n; ++k)
        {
            if (r.getNumBytesRemaining() < 11) return false;
            const int b = (int) (uint16_t) r.readShortBigEndian();
            const int t = r.readIntBigEndian(), pr = r.readIntBigEndian();
            const int len = (int) (uint8_t) r.readByte();
            if (len == 0 || len > r.getNumBytesRemaining()) return false;
            std::string id ((size_t) len, ' ');
            if (r.read (id.data(), len) != len) return false;
            got.emplace_back (b, t, pr, std::move (id));
        }
        if (r.getNumBytesRemaining() != 0) return false;
        for (auto& [b, t, pr, id] : got)
            if (b < (int) s.blocks.size())
                for (auto& l : s.blocks[(size_t) b].lanes)
                    if (l.target == t && l.param == pr && (t < kTotalSlots || (t >= kAutoInstrumentBase && t < kAutoInstrumentBase + kMaxInstruments))) { l.paramId = id; break; }
        return true;
    }

    // (v43) SRCP: where samples came from. A chunk that doesn't read whole is left out (it is optional), never half-applied
    bool applySourcePaths (const juce::MemoryBlock& body, Song& s)
    {
        juce::MemoryInputStream r (body, false);
        std::array<std::pair<std::string, std::string>, kMaxInstruments> got {};
        std::array<bool, kMaxInstruments> has {};
        auto longStr = [&r] (std::string& v)
        {
            if (r.getNumBytesRemaining() < 2) return false;
            const int n = (int) (uint16_t) r.readShortBigEndian();
            if (n > (int) kMaxSourcePath || n > r.getNumBytesRemaining()) return false;
            v.assign ((size_t) n, ' ');
            return n == 0 || r.read (v.data(), n) == n;
        };
        if (r.getNumBytesRemaining() < 2) return false;
        const int n = (int) (uint16_t) r.readShortBigEndian();
        if (n > kMaxInstruments) return false;
        for (int k = 0; k < n; ++k)
        {
            if (r.getNumBytesRemaining() < 1) return false;
            const int i = (int) (uint8_t) r.readByte();
            std::string a, b;
            if (i >= kMaxInstruments || has[(size_t) i] || ! longStr (a) || ! longStr (b)) return false;
            has[(size_t) i] = true; got[(size_t) i] = { a, b };
        }
        if (r.getNumBytesRemaining() != 0) return false;
        for (int i = 0; i < kMaxInstruments; ++i)
            if (has[(size_t) i] && s.instruments[(size_t) i].hasData()) { s.instruments[(size_t) i].sourcePath = got[(size_t) i].first; s.instruments[(size_t) i].sourceRel = got[(size_t) i].second; }
        return true;
    }
}

static void writeEqBands (juce::MemoryOutputStream& raw, const ChannelEq& q)   // (v20's 8 points; CP15 review s4: the groups', returns' and master's too)
{
    for (const auto& band : q.band)
    {
        const EqBand b = band.used ? band : EqBand {};   // (a band not in use: as new)
        raw.writeByte ((char) ((b.used ? 1 : 0) | (b.used && b.on ? 2 : 0))); raw.writeByte ((char) b.type);
        raw.writeFloatBigEndian (b.freq); raw.writeFloatBigEndian (b.gain); raw.writeFloatBigEndian (b.q);
    }
}

static void writeBands (juce::MemoryOutputStream& raw, const EqBand (&bands)[kEqBands])   // (item 40: A / B's other set)
{
    for (const auto& band : bands)
    {
        const EqBand b = band.used ? band : EqBand {};
        raw.writeByte ((char) ((b.used ? 1 : 0) | (b.used && b.on ? 2 : 0))); raw.writeByte ((char) b.type);
        raw.writeFloatBigEndian (b.freq); raw.writeFloatBigEndian (b.gain); raw.writeFloatBigEndian (b.q);
    }
}

static void writeStrip (juce::MemoryOutputStream& raw, const ChannelStrip& c)
{
    raw.writeFloatBigEndian (c.volumeDb);
    for (const auto& b : c.eq.band)   // (v20: 8 points, each used / on / its type)
    {
        raw.writeByte ((char) ((b.used ? 1 : 0) | (b.on ? 2 : 0))); raw.writeByte ((char) b.type);
        raw.writeFloatBigEndian (b.freq); raw.writeFloatBigEndian (b.gain); raw.writeFloatBigEndian (b.q);
    }
    for (int k = 0; k < kLegacyInserts; ++k) writeSlot (raw, c.inserts[k]);   // (mixer stage 6: inserts 4-8 are in INS8)
    for (int k = 0; k < kSends; ++k) { raw.writeFloatBigEndian (c.send[k]); raw.writeByte (c.sendPre[k] ? 1 : 0); }
}

juce::MemoryBlock writeSong (const Song& songIn)
{
    // STRETCH: the original samples are saved (the stretch is made again when it loads)
    std::unique_ptr<Song> unstretched;
    for (const auto& in : songIn.instruments)
        if (! in.stretchSrc.empty())
        {
            unstretched = std::make_unique<Song> (songIn);
            for (auto& i : unstretched->instruments) if (! i.stretchSrc.empty()) i = stretch::saved (i);
            break;
        }
    const Song& song = unstretched != nullptr ? *unstretched : songIn;
    juce::MemoryOutputStream raw;
    raw.writeIntBigEndian ((int) kMagic);
    // (the lowest version that holds what this song has: a song with no notes and no track names is still v37; only a song
    // with a TABLE BANK, an & command or a bypassed AUTOMATION lane is v40 - Test Build 4, owner, 11 Dec 2026)
    const int fileVersion = song.needsV43() ? 43 : song.needsV42() ? 42 : song.needsV41() ? 41 : song.needsV40() ? 40 : song.hasNotes() ? 39 : song.hasTrackNames() ? 38 : 37;
    raw.writeIntBigEndian (fileVersion);
    writeStr (raw, song.name);
    raw.writeByte ((char) song.numTracks);
    raw.writeShortBigEndian ((short) song.tempo);
    raw.writeByte ((char) song.speed);
    raw.writeByte (song.ledFilterAtStart ? 1 : 0);

    // (PF-007) a MOD's E3x / EFx are kept as ~: in a song without a fade they are written as they came, so its file is what it always was
    const auto fadeCount = song.fades();
    auto asFile = [&] (uint8_t cm, uint8_t pa) -> uint8_t { return cm == kCmdPtLegacy && fadeCount.first == 0 && isFadeCommand (0xE, pa) ? (uint8_t) 0xE : cm; };
    raw.writeShortBigEndian ((short) song.blocks.size());
    for (const auto& b : song.blocks)
    {
        raw.writeShortBigEndian ((short) b.lines);
        for (int l = 0; l < b.lines; ++l)
            for (int t = 0; t < kLegacyTracks; ++t)   // (tracks 9-16: v33's section at the end)
            {
                const auto& c = b.at (l, t);
                raw.writeByte ((char) c.note); raw.writeByte ((char) c.instr);
                raw.writeByte ((char) asFile (c.cmd, c.param));  raw.writeByte ((char) c.param);
                raw.writeByte ((char) asFile (c.cmd2, c.param2)); raw.writeByte ((char) c.param2);
            }
    }
    raw.writeShortBigEndian ((short) song.sequence.size());
    for (int s : song.sequence) raw.writeShortBigEndian ((short) s);

    for (const auto& in : song.instruments)
    {
        writeStr (raw, in.name);
        raw.writeByte ((char) in.volume);
        raw.writeByte ((char) in.finetune);
        raw.writeByte ((char) in.transpose);
        raw.writeIntBigEndian (in.loopStart);
        raw.writeIntBigEndian (in.loopLength);
        raw.writeIntBigEndian ((int) in.data.size());
        for (auto s : in.data) raw.writeShortBigEndian (s);
        raw.writeByte (in.isStereo() ? 1 : 0);
        if (in.isStereo()) for (auto s : in.dataR) raw.writeShortBigEndian (s);
    }

    // v3 extras, appended so older sections keep their layout
    for (int t = 0; t < kLegacyTracks; ++t) raw.writeShortBigEndian ((short) song.trackPan[t]);
    auto writeEnv = [&raw] (const Envelope& e)
    {
        raw.writeByte (e.on ? 1 : 0);
        raw.writeFloatBigEndian (e.attack); raw.writeFloatBigEndian (e.decay);
        raw.writeFloatBigEndian (e.sustain); raw.writeFloatBigEndian (e.release);
    };
    for (const auto& in : song.instruments)
    {
        writeEnv (in.volEnv);
        raw.writeByte ((char) in.filter);
        raw.writeFloatBigEndian (in.cutoff);
        raw.writeFloatBigEndian (in.resonance);
        writeEnv (in.filterEnv);
        raw.writeFloatBigEndian (in.filterEnvAmount);
        raw.writeFloatBigEndian (in.keyTrack);
        raw.writeByte (in.amigaPan ? 1 : 0);
        raw.writeShortBigEndian ((short) in.pan);
    }
    // v4: per-instrument C-3 rate
    for (const auto& in : song.instruments) raw.writeDoubleBigEndian (in.rate);
    // v5: loop mode and slices
    for (const auto& in : song.instruments)
    {
        raw.writeByte ((in.pingPong ? 1 : 0) | (in.sliceKeys ? 2 : 0));
        raw.writeDoubleBigEndian (in.natRate);
        raw.writeShortBigEndian ((short) std::min (in.numSlices(), 1024));
        for (int i = 0; i < std::min (in.numSlices(), 1024); ++i) raw.writeIntBigEndian (in.slices[(size_t) i]);
    }
    // v6: song sections
    raw.writeShortBigEndian ((short) std::min<size_t> (song.sections.size(), 256));
    for (size_t i = 0; i < std::min<size_t> (song.sections.size(), 256); ++i)
    {
        raw.writeShortBigEndian ((short) song.sections[i].pos);
        writeStr (raw, song.sections[i].name);
    }
    // v7: mixer
    {
        const auto& m = song.mixer;
        for (int t = 0; t < kOldMixTracks; ++t) writeStrip (raw, m.ch[t]);
        for (const auto& r : m.ret)
        {
            raw.writeFloatBigEndian (r.volumeDb);
            raw.writeShortBigEndian ((short) r.pan);
            raw.writeByte (r.mute ? 1 : 0);
            for (int k = 0; k < kLegacyInserts; ++k) writeSlot (raw, r.inserts[k]);
        }
        raw.writeFloatBigEndian (m.master.volumeDb);
        for (int k = 0; k < kLegacyInserts; ++k) writeSlot (raw, m.master.inserts[k]);
    }
    // v9: automation knobs and plug-in instruments
    for (int t = 0; t < kOldMixTracks; ++t) for (const auto& k : song.mixer.trackAuto[t]) writeTarget (raw, k);
    for (const auto& in : song.instruments)
    {
        raw.writeByte (in.plugin ? 1 : 0);
        if (! in.plugin) continue;
        writeLong (raw, in.pluginKey.data(), in.pluginKey.size());
        writeLong (raw, in.pluginName.data(), in.pluginName.size());
        writeLong (raw, in.pluginState.data(), in.pluginState.size());
        raw.writeIntBigEndian (in.pluginOutput);
        raw.writeIntBigEndian (in.bendRange);
        for (const auto& k : in.knobs) writeTarget (raw, k);
    }
    // v10: plug-in instruments switched off
    for (const auto& in : song.instruments) if (in.plugin) raw.writeByte (in.switchedOff ? 1 : 0);
    // v11: CHORD, MIDI out, any instrument switched off
    for (const auto& in : song.instruments)
    {
        raw.writeByte ((in.chord ? 1 : 0) | (in.midiOut ? 2 : 0) | (in.switchedOff ? 4 : 0) | (in.midiClock ? 8 : 0));
        if (! in.midiOut) continue;
        writeLong (raw, in.midiDevice.data(), in.midiDevice.size());
        raw.writeIntBigEndian (in.midiChannel);
        raw.writeIntBigEndian (in.midiDelayMs);
        for (int c : in.midiCC) raw.writeIntBigEndian (c);
    }
    // v12: the song's own chord table (so it plays the same whatever the global set becomes)
    raw.writeByte (song.chordsLegacy ? 1 : 0);
    int used = 0;
    for (int i = 1; i < kChordSlots; ++i) if (! song.chords[(size_t) i].empty()) ++used;
    raw.writeShortBigEndian ((short) used);
    for (int i = 1; i < kChordSlots; ++i)
    {
        const auto& d = song.chords[(size_t) i];
        if (d.empty()) continue;
        raw.writeByte ((char) i);
        writeLong (raw, d.name.data(), d.name.size());
        raw.writeByte ((char) d.count);
        for (int k = 0; k < d.count; ++k) raw.writeByte ((char) d.notes[(size_t) k]);
    }
    // v14: the slots' notes
    int noted = 0;
    for (int i = 1; i < kChordSlots; ++i) if (! song.chords[(size_t) i].note.empty()) ++noted;
    raw.writeShortBigEndian ((short) noted);
    for (int i = 1; i < kChordSlots; ++i)
    {
        const auto& d = song.chords[(size_t) i];
        if (d.note.empty()) continue;
        raw.writeByte ((char) i);
        writeLong (raw, d.note.data(), d.note.size());
    }
    // v15: the slots' group colours
    int coloured = 0;
    for (int i = 1; i < kChordSlots; ++i) if (song.chords[(size_t) i].colour != 0) ++coloured;
    raw.writeShortBigEndian ((short) coloured);
    for (int i = 1; i < kChordSlots; ++i)
        if (song.chords[(size_t) i].colour != 0) { raw.writeByte ((char) i); raw.writeByte ((char) song.chords[(size_t) i].colour); }
    // v16: each instrument's own inserts (only the ones in use)
    {
        int used = 0;
        for (int i = 0; i < kMixInstruments; ++i) for (int k = 0; k < kLegacyInserts; ++k) if (song.mixer.inst[i][k].type != FxType::None) ++used;   // (the 4th: INS8)
        raw.writeShortBigEndian ((short) used);
        for (int i = 0; i < kMixInstruments; ++i)
            for (int k = 0; k < kLegacyInserts; ++k)
                if (song.mixer.inst[i][k].type != FxType::None) { raw.writeByte ((char) i); raw.writeByte ((char) k); writeSlot (raw, song.mixer.inst[i][k]); }
    }
    // v17: the blocks' names
    raw.writeShortBigEndian ((short) song.blocks.size());
    for (const auto& b : song.blocks) writeStr (raw, b.name);
    // v18: the instruments' START / END, FINE in cents and BEAT SYNC (only the ones that use them)
    {
        int used = 0;
        for (const auto& in : song.instruments) if (in.playStart || in.playEnd || in.cents || in.syncLines) ++used;
        raw.writeShortBigEndian ((short) used);
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& in = song.instruments[(size_t) i];
            if (! (in.playStart || in.playEnd || in.cents || in.syncLines)) continue;
            raw.writeByte ((char) i);
            raw.writeInt (in.playStart); raw.writeInt (in.playEnd);
            raw.writeShort ((short) in.cents); raw.writeShort ((short) in.syncLines);
        }
    }
    // v19: CV OUT instruments and the CV SOURCES
    {
        int used = 0;
        for (const auto& in : song.instruments) if (in.cvOut) ++used;
        raw.writeShortBigEndian ((short) used);
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& in = song.instruments[(size_t) i];
            if (! in.cvOut) continue;
            raw.writeByte ((char) i);
            for (int o : { in.cvPitchOut, in.cvGateOut, in.cvVelOut, in.cvModOut, in.cvOctave }) raw.writeByte ((char) o);
            raw.writeFloat (in.cvFullScale); raw.writeFloat (in.cvGateVolts);
            writeStr (raw, in.cvMapName);
            raw.writeShortBigEndian ((short) in.cvMapNotes.size());
            for (size_t k = 0; k < in.cvMapNotes.size(); ++k) { raw.writeFloat (in.cvMapNotes[k]); raw.writeFloat (k < in.cvMapVolts.size() ? in.cvMapVolts[k] : 0.0f); }
        }
        raw.writeFloat (song.cvFullScale);
        for (const auto& c : song.cvSources)
        {
            raw.writeByte ((char) c.kind); raw.writeByte ((char) c.out); raw.writeByte ((char) c.ppqn); raw.writeByte ((char) c.shape);
            raw.writeByte ((char) c.track); raw.writeByte ((char) c.knob);
            for (float f : { c.volts, c.low, c.beats, c.attack, c.decay, c.sustain, c.release }) raw.writeFloat (f);
        }
    }
    // v20: the instruments' UTILITY (the EQ's points are in the mixer, above)
    {
        int used = 0;
        for (const auto& in : song.instruments) if (in.utilWidth != 1.0f || in.utilMonoHz != 0) ++used;
        raw.writeShortBigEndian ((short) used);
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& in = song.instruments[(size_t) i];
            if (in.utilWidth == 1.0f && in.utilMonoHz == 0) continue;
            raw.writeByte ((char) i); raw.writeFloat (in.utilWidth); raw.writeShort ((short) in.utilMonoHz);
        }
    }
    // v21: CV DELAY, the UTILITY's steep MONO
    raw.writeShort ((short) song.cvDelayMs);
    {
        int used = 0;
        for (const auto& in : song.instruments) if (in.utilSteep) ++used;
        raw.writeShortBigEndian ((short) used);
        for (int i = 0; i < kMaxInstruments; ++i) if (song.instruments[(size_t) i].utilSteep) raw.writeByte ((char) i);
    }
    // v22: GROOVE
    raw.writeByte ((char) song.grooveKind); raw.writeByte ((char) song.grooveAmount);
    // v23: the instruments' own EQ (only those with points)
    {
        int used = 0;
        for (const auto& in : song.instruments) if (in.eq.points() > 0) ++used;
        raw.writeShortBigEndian ((short) used);
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& eq = song.instruments[(size_t) i].eq;
            if (eq.points() == 0) continue;
            raw.writeByte ((char) i);
            for (const auto& b : eq.band)
            {
                raw.writeByte ((char) ((b.used ? 1 : 0) | (b.on ? 2 : 0))); raw.writeByte ((char) b.type);
                raw.writeFloatBigEndian (b.freq); raw.writeFloatBigEndian (b.gain); raw.writeFloatBigEndian (b.q);
            }
        }
    }

    // v24: effect parameters 7-12 of the slots that use them
    {
        const auto extra = [] (const FxSlot& sl) { for (int i = kFxSavedParams; i < kFxParams; ++i) if (sl.p[i] != 0.0f) return true; return false; };
        int used = 0;
        for (int i = 0; i < kLegacySlots; ++i) if (extra (song.mixer.slot (i))) ++used;   // (mixer stage 6: the new slots keep all 12 in INS8)
        raw.writeShortBigEndian ((short) used);
        for (int i = 0; i < kLegacySlots; ++i)
        {
            const auto& sl = song.mixer.slot (i);
            if (! extra (sl)) continue;
            raw.writeShortBigEndian ((short) i);
            for (int k = kFxSavedParams; k < kFxParams; ++k) raw.writeFloatBigEndian (sl.p[k]);
        }
    }

    // v25: MODULATION (the modulators that are on)
    {
        const auto& mods = song.mixer.mods;
        int used = 0;
        for (const auto& md : mods.mod) if (md.on()) ++used;
        raw.writeByte ((char) used);
        for (int i = 0; i < kMods; ++i)
        {
            const auto& md = mods.mod[i];
            if (! md.on()) continue;
            raw.writeByte ((char) i); raw.writeByte ((char) md.source);
            for (float v : md.p) raw.writeFloatBigEndian (v);
            for (float v : md.steps) raw.writeFloatBigEndian (v);
            // (D8) a modulator link isn't written here - MODM holds it, with every route's place
            int plain = 0;
            for (const auto& r : md.route) plain += r.valid() && ! isModModTarget (r.target);
            raw.writeByte ((char) plain);
            for (const auto& r : md.route)
            {
                if (! r.valid() || isModModTarget (r.target)) continue;
                raw.writeIntBigEndian (r.target); raw.writeIntBigEndian (r.param);
                raw.writeFloatBigEndian (r.amount); raw.writeFloatBigEndian (r.base);
                writeLong (raw, r.name.data(), r.name.size());
            }
        }
    }

    // v26: AUTOMATION envelopes (blocks that have any)
    {
        int used = 0;
        for (const auto& b : song.blocks) if (! b.lanes.empty()) ++used;
        raw.writeShortBigEndian ((short) used);
        for (int i = 0; i < (int) song.blocks.size(); ++i)
        {
            const auto& b = song.blocks[(size_t) i];
            if (b.lanes.empty()) continue;
            raw.writeShortBigEndian ((short) i);
            raw.writeShortBigEndian ((short) b.lanes.size());
            for (const auto& l : b.lanes)
            {
                raw.writeIntBigEndian (l.target); raw.writeIntBigEndian (l.param); raw.writeByte ((char) l.shape);
                writeLong (raw, l.name.data(), l.name.size());
                raw.writeIntBigEndian ((int) l.points.size());
                for (const auto& p : l.points) { raw.writeFloatBigEndian (p.pos); raw.writeFloatBigEndian (p.value); raw.writeFloatBigEndian (p.curve); }
            }
        }
    }

    // v27: PHRASEs
    {
        int used = 0;
        for (const auto& in : song.instruments) if (in.hasPhrase()) ++used;
        raw.writeByte ((char) used);
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& in = song.instruments[(size_t) i];
            if (! in.hasPhrase()) continue;
            const Phrase& p = in.phrases.front();   // (the first; v30 below has them all)
            raw.writeByte ((char) i); raw.writeShortBigEndian ((short) p.block); raw.writeByte ((char) p.track);
            raw.writeByte ((char) (p.loop ? 1 : 0)); raw.writeByte ((char) (p.lpb <= 2 ? 0 : p.lpb >= 8 ? 2 : 1));
        }
    }
    // v27: the instruments' MACRO knobs (those set or used)
    {
        int used = 0;
        for (const auto& in : song.mixer.instMacro) for (const auto& m : in) if (m.routes() > 0 || m.value != 0.0f) ++used;
        raw.writeShortBigEndian ((short) used);
        for (int i = 0; i < kMixInstruments; ++i)
            for (int k = 0; k < kInstMacros; ++k)
            {
                const auto& m = song.mixer.instMacro[i][k];
                if (m.routes() == 0 && m.value == 0.0f) continue;
                raw.writeByte ((char) i); raw.writeByte ((char) k); raw.writeFloatBigEndian (m.value);
                raw.writeByte ((char) m.routes());
                for (const auto& r : m.route)
                {
                    if (! r.valid()) continue;
                    raw.writeIntBigEndian (r.target); raw.writeIntBigEndian (r.param);
                    raw.writeFloatBigEndian (r.amount); raw.writeFloatBigEndian (r.base);
                    writeLong (raw, r.name.data(), r.name.size());
                }
            }
    }
    // v28: STRETCH
    {
        int used = 0;
        for (const auto& in : song.instruments) if (in.stretchMode != 0 || in.stretchSemis != 0) ++used;
        raw.writeByte ((char) used);
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& in = song.instruments[(size_t) i];
            if (in.stretchMode == 0 && in.stretchSemis == 0) continue;
            raw.writeByte ((char) i); raw.writeByte ((char) in.stretchMode); raw.writeByte ((char) (int8_t) in.stretchSemis);
        }
    }
    // v30: PHRASES (all of each instrument's, with their keys, speed, loop and TRANSPOSE)
    {
        int used = 0;
        for (const auto& in : song.instruments) if (in.hasPhrase()) ++used;
        raw.writeByte ((char) used);
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& in = song.instruments[(size_t) i];
            if (! in.hasPhrase()) continue;
            raw.writeByte ((char) i); raw.writeByte ((char) in.phrases.size());
            for (const auto& p : in.phrases)
            {
                raw.writeShortBigEndian ((short) p.block); raw.writeByte ((char) p.track);
                raw.writeByte ((char) p.keyLo); raw.writeByte ((char) p.keyHi); raw.writeByte ((char) p.lpb);
                raw.writeByte ((char) ((p.loop ? 1 : 0) | (p.transpose ? 2 : 0)));
                raw.writeShortBigEndian ((short) p.loopStart); raw.writeShortBigEndian ((short) p.loopEnd);
            }
        }
    }
    // v31: MIDI out GEAR (the knobs' CCs above can then be 128 + its parameter)
    {
        int used = 0;
        for (const auto& in : song.instruments) if (in.midiGear != 0) ++used;
        raw.writeByte ((char) used);
        for (int i = 0; i < kMaxInstruments; ++i)
            if (song.instruments[(size_t) i].midiGear != 0) { raw.writeByte ((char) i); raw.writeByte ((char) song.instruments[(size_t) i].midiGear); }
    }
    // v32: ROM's samples (its tones' multisamples)
    {
        int used = 0;
        for (const auto& in : song.instruments) if (in.rom != nullptr && ! in.rom->zones.empty()) ++used;
        raw.writeByte ((char) used);
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& rb = song.instruments[(size_t) i].rom;
            if (rb == nullptr || rb->zones.empty()) continue;
            raw.writeByte ((char) i);
            for (const auto& nm : rb->toneName) writeStr (raw, nm);
            raw.writeIntBigEndian ((int) rb->zones.size());
            for (const auto& z : rb->zones)
            {
                writeStr (raw, z.name);
                raw.writeByte ((char) z.tone); raw.writeByte ((char) z.root); raw.writeFloatBigEndian (z.rootCents);
                raw.writeByte ((char) z.lo); raw.writeByte ((char) z.hi);
                raw.writeDoubleBigEndian (z.rate);
                raw.writeIntBigEndian (z.loopStart); raw.writeIntBigEndian (z.loopEnd);
                raw.writeIntBigEndian ((int) z.data.size());
                for (auto x : z.data) raw.writeShortBigEndian (x);
            }
        }
    }

    // v33: 16 tracks - how many the song has, and tracks 9-16's notes, pans, mixer strips and AUTO knobs
    {
        raw.writeByte ((char) std::clamp (song.numTracks, 1, kMaxTracks));
        for (const auto& b : song.blocks)
            for (int l = 0; l < b.lines; ++l)
                for (int t = kLegacyTracks; t < kMaxTracks; ++t)
                {
                    const auto& c = b.at (l, t);
                    raw.writeByte ((char) c.note); raw.writeByte ((char) c.instr);
                    raw.writeByte ((char) asFile (c.cmd, c.param));  raw.writeByte ((char) c.param);
                    raw.writeByte ((char) asFile (c.cmd2, c.param2)); raw.writeByte ((char) c.param2);
                }
        for (int t = kLegacyTracks; t < kMaxTracks; ++t) raw.writeShortBigEndian ((short) song.trackPan[t]);
        for (int t = kOldMixTracks; t < kMixTracks; ++t) writeStrip (raw, song.mixer.ch[t]);
        for (int t = kOldMixTracks; t < kMixTracks; ++t) for (const auto& k : song.mixer.trackAuto[t]) writeTarget (raw, k);
        // LAYER: each instrument's track it follows and the track it plays on (0 = off)
        for (const auto& in : song.instruments) { raw.writeByte ((char) (in.layerFrom + 1)); raw.writeByte ((char) (in.layerTrack + 1)); }
    }
    // v34: each instrument's filter: its type (NOTCH, PEAK, ALL PASS too), MODEL, SLOPE, DRIVE, MIX, CHARACTER
    for (const auto& in : song.instruments)
    {
        raw.writeByte ((char) in.filter); raw.writeByte ((char) in.filterModel); raw.writeByte ((char) in.filterSlope);
        raw.writeFloatBigEndian (in.filterDrive); raw.writeFloatBigEndian (in.filterMix); raw.writeFloatBigEndian (in.filterChar);
    }
    // v34: the SIDECHAIN DUCK
    raw.writeIntBigEndian ((int) song.mixer.duck.from); raw.writeIntBigEndian ((int) song.mixer.duck.to);
    raw.writeFloatBigEndian (song.mixer.duck.depth); raw.writeFloatBigEndian (song.mixer.duck.releaseMs);
    // v35: each instrument's SXX PARTS
    for (const auto& in : song.instruments) raw.writeByte ((char) in.sxxPartCount());
    // v36: each instrument's PLAY THRU
    for (const auto& in : song.instruments) raw.writeByte ((char) ((in.sliceThru ? 1 : 0) | (in.sxxSnap ? 2 : 0)));   // (+ v1.01 SNAP TO HITS)
    // v37: each instrument's TABLE (a flag, then - when it has one - ON, SPEED and its 16 rows)
    for (const auto& in : song.instruments)
    {
        const auto& t = in.table;
        const bool has = t.on || t.used() || t.speed != 1;
        raw.writeByte ((char) (has ? 1 : 0));
        if (! has) continue;
        raw.writeByte ((char) (t.on ? 1 : 0));
        raw.writeByte ((char) std::clamp (t.speed, 0, 64));
        for (const auto& r : t.rows)
        {
            raw.writeByte ((char) (r.note == kTableNoNote ? -128 : std::clamp (r.note, -48, 48)));
            raw.writeByte ((char) (r.vol == kTableNoVol ? 255 : std::clamp (r.vol, 0, 64)));
            raw.writeByte ((char) r.cmd); raw.writeByte ((char) r.param);
            raw.writeByte ((char) r.cmd2); raw.writeByte ((char) r.param2);
        }
    }
    // v38: the tracks' names (only in a song that has any - see kVersion - or a later section)
    if (fileVersion >= 38)
        for (const auto& n : song.trackNames) writeStr (raw, n.substr (0, 16));
    // v39: the song's notes (only in a song that has any, or a later section: then it may be none)
    if (fileVersion >= 39)
    {
        const auto n = (int) std::min<size_t> (song.notes.size(), 20000);
        raw.writeIntBigEndian (n);
        if (n > 0) raw.write (song.notes.data(), (size_t) n);
    }
    // v40 (Test Build 4): the TABLE BANK - how many slots are filled, then each one's slot (0-254), name, category, SPEED
    // and 16 rows as a TABLE's - then the bypassed AUTOMATION lanes - how many, then each one's block, target and parameter
    if (fileVersion >= 40)
    {
        int filled = 0;
        for (const auto& b : song.tableBank) if (b.present()) ++filled;
        raw.writeShortBigEndian ((short) filled);
        for (int i = 0; i < kBankSlots; ++i)
        {
            const auto& b = song.tableBank[(size_t) i];
            if (! b.present()) continue;
            raw.writeByte ((char) i);
            writeStr (raw, b.name.substr (0, kBankNameMax));
            writeStr (raw, b.category.substr (0, kBankCategoryMax));
            raw.writeByte ((char) std::clamp (b.table.speed, 0, 64));
            for (const auto& r : b.table.rows)
            {
                raw.writeByte ((char) (r.note == kTableNoNote ? -128 : std::clamp (r.note, -48, 48)));
                raw.writeByte ((char) (r.vol == kTableNoVol ? 255 : std::clamp (r.vol, 0, 64)));
                raw.writeByte ((char) r.cmd); raw.writeByte ((char) r.param);
                raw.writeByte ((char) r.cmd2); raw.writeByte ((char) r.param2);
            }
        }
        int bypassed = 0;
        for (const auto& b : song.blocks) for (const auto& l : b.lanes) if (l.bypass) ++bypassed;
        raw.writeIntBigEndian (bypassed);
        for (int i = 0; i < (int) song.blocks.size(); ++i)
            for (const auto& l : song.blocks[(size_t) i].lanes)
                if (l.bypass) { raw.writeIntBigEndian (i); raw.writeIntBigEndian (l.target); raw.writeIntBigEndian (l.param); }
    }
    // v41 (Test Build 6): a byte of switches - bit 0 NEW TABLE COMMANDS, bit 1 the ModEngine extension's section follows:
    // how many modulators, then each one's number, its record's length (so a reader can step over what it doesn't know)
    // and the record - OFFSET, DELAY, FADE, flags (UNIPOLAR, ONE-SHOT, DRAWN, BYPASS), the STEPPER's count, SWING, steps 17-32,
    // the drawn points (how many, the SUSTAIN point + 1, then each one's position, level and bend)
    if (fileVersion >= 41)
    {
        const auto& mods = song.mixer.mods;
        int withExt = 0;
        for (const auto& md : mods.mod) if (md.on() && md.x.any()) ++withExt;
        raw.writeByte ((char) ((song.tableCommands2 ? 1 : 0) | (withExt > 0 ? 2 : 0) | (song.usesTremoloGate() ? 4 : 0)   // (bit 2, D7: its TREMOLO GATEs work)
                               | (song.mixer.fxSmooth ? 8 : 0)   // (bit 3, WP7 / D3: SMOOTH FX MOVES)
                               | (fileVersion >= 42 && song.usesMorphShape() ? 16 : 0)));   // (bit 4, v42 only - Mac feedback MF-001: its MORPH FILTERs' LFO SHAPEs play)
        if (withExt > 0)
        {
            raw.writeByte ((char) withExt);
            for (int i = 0; i < kMods; ++i)
            {
                const auto& md = mods.mod[i];
                if (! (md.on() && md.x.any())) continue;
                const auto& x = md.x;
                juce::MemoryOutputStream rec;
                rec.writeFloatBigEndian (x.offset); rec.writeFloatBigEndian (x.delay); rec.writeFloatBigEndian (x.fade);
                rec.writeByte ((char) ((x.unipolar ? 1 : 0) | (x.oneShot ? 2 : 0) | (x.drawn ? 4 : 0) | (x.bypass ? 8 : 0)));   // (bit 3, WP8: BYPASS)
                rec.writeByte ((char) std::clamp (x.stepCount, 0, kModStepsMax));
                rec.writeFloatBigEndian (x.swing);
                for (float v : x.steps2) rec.writeFloatBigEndian (v);
                const int n = std::clamp (x.numPts, 0, kModPointsPool);
                rec.writeByte ((char) n);
                rec.writeByte ((char) (x.sustainPt >= 0 && x.sustainPt < n ? x.sustainPt + 1 : 0));
                for (int k = 0; k < n; ++k) { rec.writeFloatBigEndian (x.pts[k].t); rec.writeFloatBigEndian (x.pts[k].v); rec.writeFloatBigEndian (x.pts[k].curve); }
                raw.writeByte ((char) i);
                raw.writeShortBigEndian ((short) rec.getDataSize());
                raw.write (rec.getData(), rec.getDataSize());
            }
        }
    }
    // v43 (Production Workflow; hardened after the CP7 review): tagged chunks - how many in all and how many of them REQUIRED (written
    // first), then each one's tag (4 letters or digits), flags (bit 0: REQUIRED - a reader that doesn't know the tag refuses the song;
    // the other bits 0), length, CRC-32 of its data, and the data. A reader refuses the song when a REQUIRED chunk is unknown, damaged
    // or missing; an optional one it can't read is left out and said. "SRCP" (optional; item 30): where instruments' samples were
    // loaded from - how many, then each one's number, its full path and its path from the song's folder ("" when not inside it), as
    // long strings (length, then UTF-8)
    if (fileVersion >= 43)
    {
        auto longStr = [] (juce::OutputStream& o, const std::string& s)
        {
            const auto n = (int) std::min<size_t> (s.size(), kMaxSourcePath);
            o.writeShortBigEndian ((short) n);
            o.write (s.data(), (size_t) n);
        };
        juce::MemoryOutputStream srcp;
        int n = 0;
        for (const auto& in : song.instruments) if (! in.sourcePath.empty()) ++n;
        srcp.writeShortBigEndian ((short) n);
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& in = song.instruments[(size_t) i];
            if (in.sourcePath.empty()) continue;
            srcp.writeByte ((char) i);
            longStr (srcp, in.sourcePath);
            longStr (srcp, in.sourceRel);
        }
        std::vector<SongChunk> chunks;   // (REQUIRED ones first)
        // "INS8" (REQUIRED; mixer stage 6): the effects in the slots numbered after the old ones - a channel's inserts 4-8, a group's, an
        // instrument's 4th: layout 1, how many, then each one's slot number, its record (as in the mixer section) and its controls 7-12.
        // Written before FXID (whose ids cover them); a reader that doesn't know it would play the song without them, so it refuses it
        if (song.mixer.usesNewInserts())
        {
            juce::MemoryOutputStream c;
            c.writeByte (1);
            std::vector<int> used;
            for (int i = kLegacySlots; i < kTotalSlots; ++i) if (song.mixer.slot (i).type != FxType::None) used.push_back (i);
            c.writeShortBigEndian ((short) used.size());
            for (int i : used)
            {
                const auto& sl = song.mixer.slot (i);
                c.writeShortBigEndian ((short) i);
                writeSlot (c, sl);
                for (int k = kFxSavedParams; k < kFxParams; ++k) c.writeFloatBigEndian (sl.p[k]);
            }
            chunks.push_back ({ "INS8", true, c.getMemoryBlock() });
        }
        // "MODM" (REQUIRED; Production Workflow D8): modulators moving each other - layout 1, how many modulators, then for each one in use
        // with routes: its number, where its routes are (a bit each), which of them are links, and each link (target, control, amount,
        // base, name). Also the mark that the song has a V / J knob or AUTOMATION lane on a modulator's control: without it, a reader
        // would play the song with none of that, so one that doesn't know it refuses it
        if (song.usesModLinkTargets())
        {
            juce::MemoryOutputStream c;
            c.writeByte (1);
            std::vector<int> mods;
            for (int i = 0; i < kMods; ++i) if (song.mixer.mods.mod[i].on() && song.mixer.mods.mod[i].routes() > 0) mods.push_back (i);
            c.writeByte ((char) mods.size());
            for (int i : mods)
            {
                const auto& md = song.mixer.mods.mod[i];
                int pos = 0, links = 0;
                for (int k = 0; k < kModRoutes; ++k)
                {
                    if (! md.route[k].valid()) continue;
                    pos |= 1 << k;
                    if (isModModTarget (md.route[k].target)) links |= 1 << k;
                }
                c.writeByte ((char) i); c.writeByte ((char) pos); c.writeByte ((char) links);
                for (int k = 0; k < kModRoutes; ++k)
                {
                    if (! ((links >> k) & 1)) continue;
                    const auto& r = md.route[k];
                    c.writeIntBigEndian (r.target); c.writeIntBigEndian (r.param);
                    c.writeFloatBigEndian (r.amount); c.writeFloatBigEndian (r.base);
                    writeLong (c, r.name.data(), r.name.size());
                }
            }
            chunks.push_back ({ "MODM", true, c.getMemoryBlock() });
        }
        // "TCHN" (REQUIRED; Production Workflow item 9): the Paula channel each track plays on, when a moved track kept its own - only then.
        // An earlier build would play such a track on its place's channel (its automatic side, its 8CH GRIT partner): it refuses the song
        if (song.usesTrackChannels())
        {
            juce::MemoryOutputStream c;
            c.writeByte (1);
            for (int t = 0; t < kMaxTracks; ++t) c.writeByte ((char) song.trackChannel[t]);
            chunks.push_back ({ "TCHN", true, c.getMemoryBlock() });
        }
        // "ATIM" (REQUIRED; NEW-062 Option B): the lanes read at the heard tick - a corrected song with lanes only. An earlier build would
        // play them a tick early: it refuses the song
        if (! song.automationLegacy && song.usesLanes())
        {
            juce::MemoryOutputStream c;
            c.writeByte (1); c.writeByte (1);
            chunks.push_back ({ "ATIM", true, c.getMemoryBlock() });
        }
        // "NTIM" (REQUIRED; NEW-102, NEW-103): late, early and delayed notes as written - a corrected song that has some only. An earlier build would
        // lose notes and their volumes: it refuses the song
        if (! song.noteTimingLegacy && song.usesNoteTiming())
        {
            juce::MemoryOutputStream c; c.writeByte (1); c.writeByte (1);
            chunks.push_back ({ "NTIM", true, c.getMemoryBlock() });
        }
        // "NVOL" (REQUIRED; NEW-105): late notes at the level written - a corrected song that has some only. An earlier build would play them at full: it refuses the song
        if (! song.lateLevelLegacy && song.usesLateLevel()) { juce::MemoryOutputStream c; c.writeByte (1); c.writeByte (1); chunks.push_back ({ "NVOL", true, c.getMemoryBlock() }); }
        // "PLAY" (PB-008, NEW-065): how it is played: 1 ANTI-CLICK (with 4: 2 ms under a new note, else 1), 2 8CH GRIT's shut tracks corrected. REQUIRED where an earlier build would play it another
        // way: it refuses the song. A song with only the second, in which no track can be shut as it is, sounds the same there: optional, passed over by it, so new songs still open in it
        if (song.antiClick != 0 || song.gritShut) { juce::MemoryOutputStream c; c.writeByte (1); c.writeByte ((char) ((song.antiClick == 0 ? 0 : song.antiClick >= 2 ? 5 : 1) | (song.gritShut ? 2 : 0))); chunks.push_back ({ "PLAY", song.usesPlayChoices(), c.getMemoryBlock() }); }
        // "RELS" (PW.15): NOTE RELEASE on. REQUIRED where it is heard (a sample instrument with a VOL ENVELOPE, or MONO): PW.14 and earlier would cut its notes, so they refuse the song. Else optional
        if (song.noteRelease) { juce::MemoryOutputStream c; c.writeByte (1); c.writeByte (1); chunks.push_back ({ "RELS", song.usesNoteRelease(), c.getMemoryBlock() }); }
        // "IREC" (REQUIRED; Production Workflow PW08): the instruments a bounce mode made, played AS RECORDED - only when there are any.
        // An earlier build would play them through the Amiga sides and the voice model again (twice): it refuses the song
        if (song.usesAsRecorded())
        {
            juce::MemoryOutputStream c;
            std::vector<int> list;
            for (int i = 0; i < kMaxInstruments; ++i) if (song.instruments[(size_t) i].asRecorded && song.instruments[(size_t) i].hasData()) list.push_back (i);
            if (! list.empty())
            {
                c.writeByte (1); c.writeByte ((char) list.size());
                for (int i : list) c.writeByte ((char) i);
                chunks.push_back ({ "IREC", true, c.getMemoryBlock() });
            }
        }
        // "IACK" (REQUIRED): the instruments with an ANTI-CLICK of their own - only when there are any. RC1 and earlier would play them by the song's: they refuse the song
        if (song.usesInstrumentAntiClick())
        {
            juce::MemoryOutputStream c; int n = 0; for (const auto& in : song.instruments) n += in.antiClick != 0 ? 1 : 0;
            c.writeByte (1); c.writeByte ((char) n);
            for (int i = 0; i < kMaxInstruments; ++i) if (const int v = song.instruments[(size_t) i].antiClick; v != 0) { c.writeByte ((char) i); c.writeByte ((char) std::min (v, 3)); }
            chunks.push_back ({ "IACK", true, c.getMemoryBlock() });
        }
        // "SYST" (REQUIRED; PW.21): the built-in synths whose ENV START or OSC PHASE is set - only when there are any. PW.20 and earlier would play them as they always did: they refuse the song
        if (song.usesSynthStart())
        {
            juce::MemoryOutputStream c; juce::MemoryOutputStream list; int n = 0; for (int i = 0; i < kMaxInstruments; ++i) if (song.setsSynthStart (i)) { ++n; list.writeByte ((char) i); }
            c.writeByte (1); c.writeByte ((char) n); c.write (list.getData(), list.getDataSize()); chunks.push_back ({ "SYST", true, c.getMemoryBlock() });
        }
        // "BLYR" (REQUIRED; PW.20): the instruments' live drum layers, their samples with them - only when there are any
        if (song.usesLayers()) { juce::MemoryOutputStream c; writeLayers (c, song); chunks.push_back ({ "BLYR", true, c.getMemoryBlock() }); }
        // "BLAB" (optional; PW.19): what BREAK LAB keeps beside each instrument's sample. Nothing in it is heard until it is made into notes or a new instrument, so an earlier build passes it over
        {
            juce::MemoryOutputStream c; int n = 0; for (const auto& in : song.instruments) n += in.lab != nullptr && in.hasData() ? 1 : 0;
            if (n > 0)
            {
                c.writeByte (1); c.writeByte ((char) n);
                for (int i = 0; i < kMaxInstruments; ++i) if (const auto& in = song.instruments[(size_t) i]; in.lab != nullptr && in.hasData()) { juce::MemoryOutputStream b; writeLab (b, *in.lab); c.writeByte ((char) i); c.writeInt ((int) b.getDataSize()); c.write (b.getData(), b.getDataSize()); }
                chunks.push_back ({ "BLAB", false, c.getMemoryBlock() });
            }
        }
        // "IMNO" (REQUIRED; Production Workflow item 28): the MONO instruments - only when there are any. An earlier build would play
        // their notes overlapping (POLY): it refuses the song
        if (song.usesMonoInstruments())
        {
            juce::MemoryOutputStream c;
            std::vector<int> list;
            for (int i = 0; i < kMaxInstruments; ++i) if (song.instruments[(size_t) i].mono) list.push_back (i);
            c.writeByte (1); c.writeByte ((char) list.size());
            for (int i : list) c.writeByte ((char) i);
            chunks.push_back ({ "IMNO", true, c.getMemoryBlock() });
        }
        // "MNIN" (REQUIRED; Production Workflow item 32): the modulators an instrument's notes trigger (AUTO). An earlier build would trigger
        // them from their NOTES FROM instead: it refuses the song
        if (song.usesModNotesByInstrument())
        {
            juce::MemoryOutputStream c;
            std::vector<std::pair<int, int>> list;
            for (int m = 0; m < kMods; ++m)
                if (const auto& md = song.mixer.mods.mod[m]; md.on() && md.x.notesInstr >= 0 && md.x.notesInstr < kMaxInstruments) list.push_back ({ m, md.x.notesInstr });
            c.writeByte (1); c.writeByte ((char) list.size());
            for (auto [m, i] : list) { c.writeByte ((char) m); c.writeByte ((char) i); }
            chunks.push_back ({ "MNIN", true, c.getMemoryBlock() });
        }
        // "DLAB" (REQUIRED; item 34): the DRUM LABs - layout 1 (2: PW.12, only when a kit has a one-bar pattern, a roll over several steps or a lane's role; 3: PW.13, only with a roll of more than 6 hits, over other lengths than 1, 2 or 4 steps, or that fades), how many; for each, in order: its instrument, when patterns change, MUTE and SOLO, its eight patterns (bars, and
        // the steps that are on), and its lanes as a song of their own. An earlier build would have an instrument without sound there: it refuses the song
        if (song.usesDrumLab())
        {
            juce::MemoryOutputStream c; int n = 0; for (const auto& in : song.instruments) n += in.isDrumLab(); const int layout = song.usesDrumLabPw13() ? 3 : song.usesDrumLabPw12() ? 2 : 1; c.writeByte ((char) layout); c.writeByte ((char) n);
            for (int i = 0; i < kMaxInstruments; ++i) if (const auto* k = song.instruments[(size_t) i].kit.get(); song.instruments[(size_t) i].isDrumLab()) { c.writeByte ((char) i); writeKit (c, *k, layout); }
            if (layout >= 2) { juce::MemoryOutputStream m; m.writeByte ((char) layout); chunks.push_back ({ layout == 3 ? "DLB3" : "DLB2", true, m.getMemoryBlock() }); }   // (so PW.11 says it needs a newer version, not that the file is damaged)
            chunks.push_back ({ "DLAB", true, c.getMemoryBlock() });
            if (song.drumLabGroove) { juce::MemoryOutputStream g; g.writeByte (1); chunks.push_back ({ "DLGR", true, g.getMemoryBlock() }); }   // (REQUIRED; PW.13: FOLLOW SONG GROOVE - an earlier build would play its steps straight)
        }
        // "IBNK" / "MBNK" (REQUIRED; Modulation V4): the instruments' banks and the mixer's. An earlier build would play the song without their
        // modulation: it refuses the song
        if (song.usesInstrumentBanks())
        {
            juce::MemoryOutputStream c;
            int n = 0;
            for (const auto& in : song.instruments) n += (bool) in.bank;
            int layout = 2;   // (routes carry a hosted parameter's ID; 3: PW.6)
            for (const auto& in : song.instruments) if (in.bank && bankNeedsPw6 (*in.bank.get())) layout = 3;
            c.writeByte ((char) layout); c.writeByte ((char) n);
            for (int i = 0; i < kMaxInstruments; ++i)
                if (const auto* b = song.instruments[(size_t) i].bank.get()) { c.writeByte ((char) i); writeBank (c, *b, layout); }
            chunks.push_back ({ "IBNK", true, c.getMemoryBlock() });
        }
        if (const auto* b = song.mixer.bank.get())
        {
            juce::MemoryOutputStream c;
            const int layout = bankNeedsPw6 (*b) ? 3 : 2;
            c.writeByte ((char) layout); writeBank (c, *b, layout);
            chunks.push_back ({ "MBNK", true, c.getMemoryBlock() });
        }
        // "HDIA" (optional; PW.6): the hosted plug-ins' five dials - which parameter each turns. Nothing of the sound: an earlier build passes it over
        if (song.usesHostDials())
        {
            juce::MemoryOutputStream c;
            std::vector<std::pair<int, const std::vector<HostDial>*>> owners;   // (an instrument 0 .. 62, or 1000 + an FX slot)
            auto add = [&] (int o, const std::vector<HostDial>& d) { for (const auto& x : d) if (x.used()) { owners.push_back ({ o, &d }); return; } };
            for (int i = 0; i < kMaxInstruments; ++i) add (i, song.instruments[(size_t) i].dials);
            for (int i = 0; i < kTotalSlots; ++i) add (1000 + i, song.mixer.slot (i).dials);
            c.writeByte (1); c.writeShortBigEndian ((short) owners.size());
            for (const auto& [o, d] : owners)
            {
                c.writeShortBigEndian ((short) o);
                for (int k = 0; k < kHostDials; ++k)
                {
                    const HostDial x = k < (int) d->size() ? (*d)[(size_t) k] : HostDial {};
                    c.writeIntBigEndian (x.index); writeLong (c, x.id.data(), x.id.size());
                }
            }
            chunks.push_back ({ "HDIA", false, c.getMemoryBlock() });
        }
        // "MCBK" (REQUIRED; PW.6): the mixer channels' own banks. An earlier build would play the mixer still: it refuses the song
        if (song.usesChannelBanks())
        {
            juce::MemoryOutputStream c;
            int n = 0;
            for (const auto& b : song.mixer.chanBank) n += (bool) b;
            c.writeByte (3); c.writeByte ((char) n);
            for (int k = 0; k < kChanBanks; ++k) if (const auto* b = song.mixer.chanBank[k].get()) { c.writeByte ((char) k); writeBank (c, *b, 3); }
            chunks.push_back ({ "MCBK", true, c.getMemoryBlock() });
        }
        // "IOUT" (REQUIRED; Production Workflow item 29): the instruments' OUT, where it isn't 0 dB. An earlier build would play them at the
        // wrong level (OUT left out): it refuses the song
        if (song.usesInstrumentOut())
        {
            juce::MemoryOutputStream c;
            std::vector<std::pair<int, int>> list;
            for (int i = 0; i < kMaxInstruments; ++i)
            {
                const int cdb = juce::jlimit ((int) (Instrument::kOutMinDb * 100), (int) (Instrument::kOutMaxDb * 100), juce::roundToInt (song.instruments[(size_t) i].outDb * 100.0f));
                if (cdb != 0) list.push_back ({ i, cdb });
            }
            if (! list.empty())
            {
                c.writeByte (1); c.writeByte ((char) list.size());
                for (auto [i, cdb] : list) { c.writeByte ((char) i); c.writeShortBigEndian ((short) cdb); }
                chunks.push_back ({ "IOUT", true, c.getMemoryBlock() });
            }
        }
        // "FXID" (REQUIRED; mixer stage 1): the effects' ids and their targets' - only when they aren't the legacy mapping (a moved
        // effect, a removed one's automation kept beside a new effect): read without it, automation could reach the wrong effect
        if (! fxid::legacyOnly (song))
        {
            // (a song whose ids weren't settled yet - an effect just put in, a copy: settled on a copy here, so no id 0 or twice is ever written)
            std::unique_ptr<Song> settled;
            if (! fxid::consistent (song)) { settled = std::make_unique<Song> (song); fxid::ensure (*settled); }
            const Song& ids = settled ? *settled : song;
            juce::MemoryOutputStream f;
            std::vector<std::pair<int, uint32_t>> fx;
            for (int i = 0; i < kTotalSlots; ++i) if (ids.mixer.slot (i).type != FxType::None) fx.push_back ({ i, ids.mixer.slot (i).fxId });
            f.writeShortBigEndian ((short) fx.size());
            for (auto& [slot, id] : fx) { f.writeShortBigEndian ((short) slot); f.writeIntBigEndian ((int) id); }
            int lanes = 0; for (const auto& b : ids.blocks) lanes += (int) b.lanes.size();
            f.writeIntBigEndian (lanes);
            for (int bi = 0; bi < (int) ids.blocks.size(); ++bi)
                for (int li = 0; li < (int) ids.blocks[(size_t) bi].lanes.size(); ++li)
                { f.writeIntBigEndian (bi); f.writeShortBigEndian ((short) li); f.writeIntBigEndian ((int) ids.blocks[(size_t) bi].lanes[(size_t) li].fxId); }
            for (const auto& t : ids.mixer.trackAuto) for (const auto& k : t) f.writeIntBigEndian ((int) k.fxId);
            for (const auto& m : ids.mixer.mods.mod) for (const auto& r : m.route) f.writeIntBigEndian ((int) r.fxId);
            for (const auto& in : ids.mixer.instMacro) for (const auto& k : in) for (const auto& r : k.route) f.writeIntBigEndian ((int) r.fxId);
            chunks.push_back ({ "FXID", true, f.getMemoryBlock() });
        }
        // "ROUT" (REQUIRED; mixer stages 3-5): the tracks' destinations and the groups - a reader that doesn't know it would play the
        // routed tracks straight to the master, so it must refuse the song instead
        if (song.mixer.routingUsed())
        {
            juce::MemoryOutputStream r;
            r.writeByte (1);                                   // (this chunk's own layout)
            r.writeByte ((char) kMixTracks);
            for (int t = 0; t < kMixTracks; ++t) r.writeByte ((char) song.mixer.trackDest[t]);
            r.writeByte ((char) kGroups);
            for (const auto& g : song.mixer.group)
            {
                const auto nm = g.name.substr (0, 64);
                r.writeByte ((char) nm.size()); r.write (nm.data(), nm.size());
                r.writeFloatBigEndian (g.volumeDb);
                r.writeByte ((char) std::clamp (g.pan, 0, 255));
                r.writeByte ((char) ((g.mute ? 1 : 0) | (g.sendPre[0] ? 2 : 0) | (g.sendPre[1] ? 4 : 0)));
                r.writeByte ((char) g.dest);
                r.writeFloatBigEndian (g.send[0]); r.writeFloatBigEndian (g.send[1]);
            }
            chunks.push_back ({ "ROUT", true, r.getMemoryBlock() });
        }
        // "GREQ" (REQUIRED; CP15 review s4, proposal A): the groups' EQs - only when one is set (a switched-off point counts: its settings are
        // kept). An earlier build would play the groups without them, so it must refuse the song instead
        if (song.mixer.usesGroupEq())
        {
            juce::MemoryOutputStream q;
            q.writeByte (1); q.writeByte ((char) kGroups);
            for (const auto& g : song.mixer.group) writeEqBands (q, g.eq);
            chunks.push_back ({ "GREQ", true, q.getMemoryBlock() });
        }
        // "RDST" (REQUIRED; CP15 review s5, proposal B): a return going into a group - an earlier build would play it straight to the master
        if (song.mixer.returnsRouted())
        {
            juce::MemoryOutputStream q;
            q.writeByte (1); q.writeByte ((char) kReturns);
            for (const auto& rt : song.mixer.ret) q.writeByte ((char) rt.dest);
            chunks.push_back ({ "RDST", true, q.getMemoryBlock() });
        }
        // "EQAB" (REQUIRED; item 40, CP15 review s8): an EQ's BYPASS and A / B (which is heard, and the other set) - only for the EQs using
        // them. An earlier build would play a bypassed EQ, so it must refuse the song instead
        if (song.usesEqAB())
        {
            juce::MemoryOutputStream q;
            std::vector<std::tuple<int, int, const ChannelEq*>> list;
            for (int i = 0; i < (int) song.instruments.size(); ++i) list.push_back ({ 0, i, &song.instruments[(size_t) i].eq });
            for (int t = 0; t < kMixTracks; ++t) list.push_back ({ 1, t, &song.mixer.ch[t].eq });
            for (int g = 0; g < kGroups; ++g) list.push_back ({ 2, g, &song.mixer.group[g].eq });
            for (int r = 0; r < kReturns; ++r) list.push_back ({ 3, r, &song.mixer.ret[r].eq });
            list.push_back ({ 4, 0, &song.mixer.master.eq });
            list.erase (std::remove_if (list.begin(), list.end(), [] (const auto& e) { return ! std::get<2> (e)->abUsed(); }), list.end());
            q.writeByte (1); q.writeShortBigEndian ((short) list.size());
            for (const auto& [kind, idx, eq] : list)
            {
                q.writeByte ((char) kind); q.writeShortBigEndian ((short) idx); q.writeByte ((char) ((eq->bypass ? 1 : 0) | (eq->onB ? 2 : 0)));
                writeBands (q, eq->alt);
            }
            chunks.push_back ({ "EQAB", true, q.getMemoryBlock() });
        }
        // "GSTR" (REQUIRED; CP16 review s7): an automation lane or a modulator's route moves a group's VOLUME, SENDS or BALANCE - the lanes
        // and routes are where they always are; this says they may aim at a group, so an earlier build refuses the song rather than leave
        // the group still. Layout 1, nothing else
        if (song.usesGroupStripTargets())
        {
            juce::MemoryOutputStream q;
            q.writeByte (1);
            chunks.push_back ({ "GSTR", true, q.getMemoryBlock() });
        }
        // "DKGR" (REQUIRED; CP18 review s3, owner decisions D1 / D2 = A): the groups that dip under the duck, and whether its track dip lines
        // up - layout 1, the groups (bit g), flags (bit 0: LINE UP). Only when groups dip, or a song with a track duck lines up (a new song,
        // or one turned to LINE UP): an earlier build would leave the groups still or play the dip early, so it refuses the song. Suspended
        // group ducks are written as they are (kept, never dropped)
        if (song.usesDuckGroupsData())
        {
            juce::MemoryOutputStream q;
            q.writeByte (1);
            q.writeByte ((char) song.mixer.duck.toGroups);
            q.writeByte ((char) (song.mixer.duck.aligned ? 1 : 0));
            chunks.push_back ({ "DKGR", true, q.getMemoryBlock() });
        }
        // "RMEQ" (REQUIRED; item 40, CP15 review s8): the returns' and the master's EQs - the same rules
        if (song.mixer.usesBusEq())
        {
            juce::MemoryOutputStream q;
            q.writeByte (1); q.writeByte ((char) kReturns);
            for (const auto& rt : song.mixer.ret) writeEqBands (q, rt.eq);
            writeEqBands (q, song.mixer.master.eq);
            chunks.push_back ({ "RMEQ", true, q.getMemoryBlock() });
        }
        // "FADE" (REQUIRED; PF-007): the song holds FADE OUT commands (E3x / EFx in its pattern) - layout 1, how many, and how many E3x / EFx of a MOD
        // it keeps as marks (command 42). Without it E3x / EFx are a MOD's and play nothing. An earlier build would play the notes hard over each other: it refuses the song
        if (fadeCount.first > 0)
        {
            juce::MemoryOutputStream c;
            c.writeByte (1); c.writeIntBigEndian (fadeCount.first); c.writeIntBigEndian (fadeCount.second);
            chunks.push_back ({ "FADE", true, c.getMemoryBlock() });
        }
        // "RTHR" (REQUIRED; PF-013): the song holds REVERB THROWs (% in its pattern) - layout 1, how many. An earlier build would drop them: it refuses the song
        if (const int rt = song.reverbThrows(); rt > 0)
        {
            juce::MemoryOutputStream c;
            c.writeByte (1); c.writeIntBigEndian (rt);
            chunks.push_back ({ "RTHR", true, c.getMemoryBlock() });
        }
        // "NMUT" (REQUIRED; Production Workflow item 24): the song holds muted notes (a note with its top bit set) - layout 1, how many. An
        // earlier build would read them as nothing and the notes would be gone when it saved: it refuses the song
        if (const int nm = song.mutedNotes(); nm > 0)
        {
            juce::MemoryOutputStream c;
            c.writeByte (1); c.writeIntBigEndian (nm);
            chunks.push_back ({ "NMUT", true, c.getMemoryBlock() });
        }
        // "LPID" (optional; Modulation V4, MOD-V4 C): the lanes on hosted plug-in parameters that know their parameter's ID - layout 1, how
        // many, then each one's block, target, parameter index and ID (a short string). An earlier build passes it over and plays those lanes
        // by their index, as it always did; this one finds the parameter again by its ID when the plug-in's list has moved
        if (song.usesLaneParamIds())
        {
            juce::MemoryOutputStream c;
            std::vector<std::tuple<int, const AutoLane*>> with;
            for (int b = 0; b < (int) song.blocks.size() && b < 65536; ++b)
                for (const auto& l : song.blocks[(size_t) b].lanes)
                    if (! l.paramId.empty() && l.paramId.size() <= 255 && l.valid()) with.emplace_back (b, &l);
            c.writeByte (1); c.writeIntBigEndian ((int) with.size());
            for (const auto& [b, l] : with)
            {
                c.writeShortBigEndian ((short) b); c.writeIntBigEndian (l->target); c.writeIntBigEndian (l->param);
                c.writeByte ((char) l->paramId.size()); c.write (l->paramId.data(), l->paramId.size());
            }
            chunks.push_back ({ "LPID", false, c.getMemoryBlock() });
        }
        if (srcp.getDataSize() > 2) chunks.push_back ({ "SRCP", false, srcp.getMemoryBlock() });
        writeSongChunks (raw, chunks);
    }

    juce::MemoryOutputStream packed;
    {
        juce::GZIPCompressorOutputStream gz (packed, 6);
        gz.write (raw.getData(), raw.getDataSize());
        gz.flush();
    }
    return packed.getMemoryBlock();
}

// ---- instrument files
namespace
{
    juce::File& instrumentFolderOverride() { static juce::File f; return f; }
    // (GRANULAR playing its own sample: SAMPLE is its own number, which changes with the slot)
    void moveOwnSampleSlot (Instrument& in, int from, int to)
    {
        if (in.pluginKey != kGrainKey) return;
        auto v = readBuiltinState (in);
        if ((int) v.size() > grain::SampleSlot && (int) std::lround (v[(size_t) grain::SampleSlot]) == from + 1)
        { v[(size_t) grain::SampleSlot] = (float) (to + 1); writeBuiltinState (in, v); }
    }
}

juce::File instrumentFolder()
{
    if (instrumentFolderOverride() != juce::File()) return instrumentFolderOverride();
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Paula's Revenge").getChildFile ("Instruments");
}
void setInstrumentFolder (const juce::File& f) { instrumentFolderOverride() = f; }

static void knownOrNone (uint8_t& cmd, uint8_t& param, int version);   // (below)
// ---- (item 34) a DRUM LAB's kit: in its song's DLAB chunk, and as a kit file of its own
// layout 1: PW.11's. 2 (PW.12): each step's OVER after its parameter; one bar allowed; a kit's roles after MUTE and SOLO. Written only when something needs it
void writePattern (juce::OutputStream& o, const DrumPattern& p, int layout)
{
    int on = 0; for (const auto& s : p.steps) on += s.on();
    o.writeByte ((char) p.bars); o.writeShortBigEndian ((short) on);
    for (size_t i = 0; i < p.steps.size(); ++i) if (const auto& s = p.steps[i]; s.on()) { o.writeShortBigEndian ((short) i); for (int v : { (int) s.vel, (int) s.pitch, (int) s.hits, (int) s.late, (int) s.cmd, (int) s.param }) o.writeByte ((char) v); if (layout >= 2) o.writeByte ((char) s.over); if (layout >= 3) { const bool f = s.shaped(); o.writeByte ((char) (f ? s.from : 0)); o.writeByte ((char) (f ? s.to : 0)); } }
}
bool readPattern (juce::InputStream& r, DrumPattern& p, int layout)
{
    if (r.getNumBytesRemaining() < 3) return false;
    const int bars = r.readByte(), on = (uint16_t) r.readShortBigEndian(); if (bars != 2 && bars != 4 && bars != 8 && ! (bars == 1 && layout >= 2)) return false;
    DrumPattern got; got.setBars (bars); if (on > (int) got.steps.size() || r.getNumBytesRemaining() < on * (layout >= 3 ? 11 : layout >= 2 ? 9 : 8)) return false;
    int prev = -1;
    for (int k = 0; k < on; ++k)
    {
        const int at = (uint16_t) r.readShortBigEndian(); if (at <= prev || at >= (int) got.steps.size()) return false; prev = at;
        DrumStep s; s.vel = (uint8_t) r.readByte(); s.pitch = (int8_t) r.readByte(); s.hits = (uint8_t) r.readByte(); s.late = (uint8_t) r.readByte(); s.cmd = (uint8_t) r.readByte(); s.param = (uint8_t) r.readByte(); if (layout >= 2) s.over = (uint8_t) r.readByte(); if (layout >= 3) { s.from = (uint8_t) r.readByte(); s.to = (uint8_t) r.readByte(); }
        if (layout >= 3 ? s.over < 1 || s.over > kDrumMaxOver || s.from > 127 || s.to > 127 || (s.from == 0) != (s.to == 0) || (s.from > 0 && s.vel != std::max (s.from, s.to)) : s.over != 1 && s.over != 2 && s.over != 4) return false;
        if (s.vel < 1 || s.vel > 127 || s.pitch < -24 || s.pitch > 24 || s.hits < 1 || s.hits > (layout >= 3 ? kDrumMaxHits : 6) || s.late > kDrumMaxLate) return false;
        knownOrNone (s.cmd, s.param, 43); got.steps[(size_t) at] = s;
    }
    p = std::move (got); return true;
}
void setDrumInstrumentTwin()
{
    drumInstrumentTwin() = [] (const Song& s, int slot, const Song& as)
    {
        auto alone = [slot] (const Song& from)
        {
            auto t = std::make_unique<Song>(); auto& in = t->instruments[(size_t) slot]; in = from.instruments[(size_t) slot]; in.data.assign (8, 0); in.dataR.clear();   // (the sample was compared already)
            if (slot < kMixInstruments) { for (int k = 0; k < kInstInserts; ++k) t->mixer.inst[slot][k] = from.mixer.inst[slot][k]; for (int k = 0; k < kInstMacros; ++k) t->mixer.instMacro[slot][k] = from.mixer.instMacro[slot][k]; }
            fxid::ensure (*t); return writeSong (*t);
        };
        return alone (s) == alone (as);
    };
}
void writeKit (juce::OutputStream& o, const DrumKit& k, int layout)
{
    o.writeByte ((char) (int) k.change); o.writeShortBigEndian ((short) k.mute); o.writeShortBigEndian ((short) k.solo); if (layout >= 2) for (auto x : k.role) o.writeByte ((char) x); for (const auto& p : k.pattern) writePattern (o, p, layout);
    auto t = std::make_unique<Song> (k.song); t->blocks.assign (1, Block {}); t->sequence = { 0 }; fxid::ensure (*t);   // (its blocks are made from the patterns)
    const auto mb = writeSong (*t); o.writeIntBigEndian ((int) mb.getSize()); o.write (mb.getData(), mb.getSize());
}
bool readKit (juce::InputStream& r, DrumKit& k, juce::String& why, int layout)
{
    if (r.getNumBytesRemaining() < 5) return false;
    const int change = r.readByte(); if (change < 0 || change > 2) return false;
    k.change = (DrumChange) change; k.mute = (uint16_t) r.readShortBigEndian(); k.solo = (uint16_t) r.readShortBigEndian();
    if (layout >= 2) for (auto& x : k.role) { const int v = r.readByte(); if (v < 0 || v > 3) return false; x = (DrumRole) v; }
    for (auto& p : k.pattern) if (! readPattern (r, p, layout)) return false;
    if (r.getNumBytesRemaining() < 4) return false;
    const int size = r.readIntBigEndian(); if (size < 1 || size > r.getNumBytesRemaining()) return false;
    juce::MemoryBlock mb; r.readIntoMemoryBlock (mb, size); auto t = std::make_unique<Song>(); { const juce::ScopedValueSetter<bool> in (readingKit, true); if (! readSong (mb.getData(), mb.getSize(), *t, why)) return false; }
    if (t->usesDrumLab() || t->numTracks != kDrumLanes) return false;   // (a lab in a lab: not something this writes)
    k.song = std::move (*t); k.song.blocks.assign (kDrumPatterns, Block {}); k.song.sequence = { 0 }; k.compileAll(); return true;
}
bool saveKitFile (const DrumKit& k, const juce::File& file, juce::String& error)
{
    juce::MemoryOutputStream o; { const int layout = k.needsPw13() ? 3 : k.needsPw12() ? 2 : 1; o.write (layout == 3 ? "PRVKIT3" : layout == 2 ? "PRVKIT2" : "PRVKIT1", 8); writeKit (o, k, layout); } file.getParentDirectory().createDirectory();
    if (! file.replaceWithData (o.getData(), o.getDataSize())) { error = "COULDN'T WRITE " + file.getFileName().toUpperCase(); return false; } return true;
}
bool loadKitFile (const juce::File& file, DrumKit& k, juce::String& error)
{
    juce::MemoryBlock mb; if (! file.loadFileAsData (mb)) { error = "COULDN'T READ " + file.getFileName().toUpperCase(); return false; }
    juce::MemoryInputStream r (mb, false); char head[8] {}; if (r.read (head, 8) != 8 || (std::memcmp (head, "PRVKIT1", 8) != 0 && std::memcmp (head, "PRVKIT2", 8) != 0 && std::memcmp (head, "PRVKIT3", 8) != 0)) { error = "NOT A DRUM LAB KIT: " + file.getFileName().toUpperCase(); return false; }
    auto got = std::make_unique<DrumKit>(); juce::String why; if (! readKit (r, *got, why, head[6] - '0') || r.getNumBytesRemaining() != 0) { error = "THE KIT IS DAMAGED" + (why.isNotEmpty() ? " (" + why + ")" : juce::String()); return false; }
    k = std::move (*got); return true;
}
bool savePatternFile (const DrumPattern& p, const juce::File& file, juce::String& error)
{
    juce::MemoryOutputStream o; { bool two = p.bars == 1; for (const auto& s : p.steps) two = two || (s.on() && s.over > 1); const int layout = p.needsPw13() ? 3 : two ? 2 : 1; o.write (layout == 3 ? "PRVPAT3" : two ? "PRVPAT2" : "PRVPAT1", 8); writePattern (o, p, layout); } file.getParentDirectory().createDirectory();
    if (! file.replaceWithData (o.getData(), o.getDataSize())) { error = "COULDN'T WRITE " + file.getFileName().toUpperCase(); return false; } return true;
}
bool loadPatternFile (const juce::File& file, DrumPattern& p, juce::String& error)
{
    juce::MemoryBlock mb; if (! file.loadFileAsData (mb)) { error = "COULDN'T READ " + file.getFileName().toUpperCase(); return false; }
    juce::MemoryInputStream r (mb, false); char head[8] {}; if (r.read (head, 8) != 8 || (std::memcmp (head, "PRVPAT1", 8) != 0 && std::memcmp (head, "PRVPAT2", 8) != 0 && std::memcmp (head, "PRVPAT3", 8) != 0) || ! readPattern (r, p, head[6] - '0') || r.getNumBytesRemaining() != 0) { error = "NOT A DRUM LAB PATTERN: " + file.getFileName().toUpperCase(); return false; } return true;
}

juce::MemoryBlock writeInstrument (const Song& song, int index)
{
    auto tHeld = std::make_unique<Song>(); auto& t = *tHeld;   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
    index = juce::jlimit (0, kMaxInstruments - 1, index);
    t.name = "INSTRUMENT";
    t.instruments[0] = song.instruments[(size_t) index];
    moveOwnSampleSlot (t.instruments[0], index, 0);
    if (const auto& l = t.instruments[0].lab; l != nullptr && l->layer >= 0) { auto own = std::make_shared<BreakLabState> (*l); own->layer = -1; t.instruments[0].lab = own; }   // (its layer is another instrument of this song)
    if (index < kMixInstruments)
    {
        for (int k = 0; k < kInstInserts; ++k) t.mixer.inst[0][k] = song.mixer.inst[index][k];
        for (int k = 0; k < kInstMacros; ++k) t.mixer.instMacro[0][k] = song.mixer.instMacro[index][k];
    }
    if (index != 0) adoptInstrument (t, 0, index, true);   // (NEW-101: in the file it is the first instrument, and what it moves is itself there)
    return writeSong (t);
}

bool readInstrument (const void* data, size_t size, InstrumentFile& out, juce::String& error)
{
    auto tHeld = std::make_unique<Song>(); auto& t = *tHeld;   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
    readingInstrument = true; const bool read = readSong (data, size, t, error); readingInstrument = false;
    if (! read) return false;
    const auto& in = t.instruments[0];
    if (! in.hasData() && ! in.isPlugin() && in.name.empty()) { error = "THERE'S NO INSTRUMENT IN IT"; return false; }
    out.instrument = in;
    for (int k = 0; k < kInstInserts; ++k) out.fx[k] = t.mixer.inst[0][k];
    for (int k = 0; k < kInstMacros; ++k) out.macros[k] = t.mixer.instMacro[0][k];
    return true;
}

bool saveInstrumentFile (const Song& song, int index, const juce::File& file, juce::String& error)
{
    const auto mb = writeInstrument (song, index);
    file.getParentDirectory().createDirectory();
    if (! file.replaceWithData (mb.getData(), mb.getSize())) { error = "COULDN'T WRITE " + file.getFileName().toUpperCase(); return false; }
    return true;
}

bool loadInstrumentFile (const juce::File& file, InstrumentFile& out, juce::String& error)
{
    juce::MemoryBlock mb;
    if (! file.loadFileAsData (mb)) { error = "COULDN'T READ " + file.getFileName().toUpperCase(); return false; }
    return readInstrument (mb.getData(), mb.getSize(), out, error);
}

void prepareInstrument (InstrumentFile& f, int index)
{
    if (index < 0 || index >= kMaxInstruments) return;
    moveOwnSampleSlot (f.instrument, 0, index);
}

void placeInstrument (Song& song, int index, InstrumentFile& f)
{
    // (NEW-030) swaps, never assigns: the song's old instrument and slots go into `f` and are freed by the caller after the
    // audio lock, so nothing is allocated or freed here (the song ends up exactly as an assignment would leave it)
    if (index < 0 || index >= kMaxInstruments) return;
    using std::swap;
    swap (song.instruments[(size_t) index], f.instrument);
    if (index < kMixInstruments)
    {
        for (int k = 0; k < kInstInserts; ++k) swap (song.mixer.inst[index][k], f.fx[k]);
        for (int k = 0; k < kInstMacros; ++k) swap (song.mixer.instMacro[index][k], f.macros[k]);
    }
}

// (PF-007 spec s10) a command this version doesn't know is no command: its value goes with it, or it would play as an arpeggio (& only from v40)
static void knownOrNone (uint8_t& cmd, uint8_t& param, int version) { if (! commandKnown (cmd) || (cmd == kCmdBank && version < 40) || (cmd == kCmdVerb && version < 43)) cmd = param = 0; }

static void readStrip (juce::MemoryInputStream& in, ChannelStrip& c, int version)
{
    c.volumeDb = readFloat (in, -60.0f, 6.0f, 0.0f);
    c.eq = ChannelEq {};
    if (version >= 20)
        for (auto& b : c.eq.band)
        {
            const int f = (int) (uint8_t) in.readByte();
            b.used = (f & 1) != 0; b.on = b.used && (f & 2) != 0;
            b.type = (EqType) std::clamp ((int) (uint8_t) in.readByte(), 0, (int) EqType::Count - 1);
            b.freq = readFloat (in, 10.0f, 22000.0f, 1000.0f);
            b.gain = readFloat (in, -24.0f, 24.0f, 0.0f);
            b.q = readFloat (in, 0.1f, 10.0f, 1.0f);
            if (! b.used) b = {};
        }
    else
    {
        // the old five fixed bands: the ones in use become points where they were
        for (int k = 0; k < kEqOldBands; ++k)
        {
            const bool on = in.readByte() != 0;
            const float f = readFloat (in, 10.0f, 22000.0f, 1000.0f), g = readFloat (in, -24.0f, 24.0f, 0.0f), q = readFloat (in, 0.1f, 10.0f, 0.7f);
            c.eq.band[k] = eqBandFromOld (k, on, f, g, q);
        }
    }
    for (int k = 0; k < kLegacyInserts; ++k) readSlot (in, c.inserts[k], version);   // (mixer stage 6: inserts 4-8 from INS8)
    for (int k = 0; k < kSends; ++k) { c.send[k] = readFloat (in, 0.0f, 1.0f, 0.0f); c.sendPre[k] = in.readByte() != 0; }
}

// (NEW-020) whether the packed data ran to its end. A .prv is zlib data, which ends with the Adler-32 of everything it unpacks to:
// a file cut short (an interrupted copy, a sync still under way) loses that ending, so its last four bytes don't match. JUCE's
// GZIPDecompressorInputStream can't tell a finished stream from one that ran out of input - this can, without unpacking twice.
static bool packedDataComplete (const void* data, size_t size, const juce::MemoryBlock& unpacked)
{
    const auto* d = static_cast<const uint8_t*> (data);
    const bool zlib = size > 6 && (d[0] & 0x0F) == 8 && ((d[0] << 8) | d[1]) % 31 == 0;
    if (! zlib) return true;   // (not zlib: nothing to check against)
    uint32_t a = 1, b = 0;
    const auto* u = static_cast<const uint8_t*> (unpacked.getData());
    size_t left = unpacked.getSize();
    while (left > 0)
    {
        const size_t n = std::min<size_t> (left, 5552);   // (the most bytes before the sums must be reduced: zlib's NMAX)
        for (size_t i = 0; i < n; ++i) { a += u[i]; b += a; }
        a %= 65521u; b %= 65521u; u += n; left -= n;
    }
    const uint32_t trailer = ((uint32_t) d[size - 4] << 24) | ((uint32_t) d[size - 3] << 16) | ((uint32_t) d[size - 2] << 8) | d[size - 1];
    return trailer == ((b << 16) | a);
}

int songFileVersion (const void* data, size_t size)
{
    juce::MemoryInputStream packed (data, size, false);
    juce::GZIPDecompressorInputStream gz (packed);
    char head[8] {};
    if (gz.read (head, 8) != 8 || (uint32_t) juce::ByteOrder::bigEndianInt (head) != kMagic) return 0;
    return (int) juce::ByteOrder::bigEndianInt (head + 4);
}
int songFileVersion (const juce::File& file)
{
    juce::MemoryBlock mb;
    return file.loadFileAsData (mb) ? songFileVersion (mb.getData(), mb.getSize()) : 0;
}

int songLevel (const Song& s) { return s.usesSynthStart() ? kSongLevelPw21 : s.usesLayers() ? kSongLevelPw20 : s.usesInstrumentAntiClick() ? kSongLevelPw19 : s.usesNoteRelease() ? kSongLevelPw15 : s.usesPlayChoices() ? kSongLevelPw14 : s.usesDrumLabPw13() || (! s.lateLevelLegacy && s.usesLateLevel()) ? kSongLevelPw13 : s.usesDrumLabPw12() ? kSongLevelPw12 : s.usesDrumLab() || (! s.noteTimingLegacy && s.usesNoteTiming()) ? kSongLevelDrumLab : s.fades().first > 0 || s.reverbThrows() > 0 ? kSongLevelPw9 : 43; }
int songFileLevel (const juce::File& file)
{
    juce::MemoryBlock mb;
    if (! file.loadFileAsData (mb)) return 0;
    const int version = songFileVersion (mb.getData(), mb.getSize());
    if (version != 43) return version;
    auto s = std::make_unique<Song>(); juce::String why;
    return readSong (mb.getData(), mb.getSize(), *s, why) ? songLevel (*s) : 43;
}

bool readSong (const void* data, size_t size, Song& out, juce::String& error) { return readSongLimited (data, size, out, error, kMaxUnpacked); }

bool readSongLimited (const void* data, size_t size, Song& out, juce::String& error, uint64_t maxUnpacked)
{
    juce::MemoryInputStream packed (data, size, false);
    juce::GZIPDecompressorInputStream gz (packed);
    juce::MemoryBlock rawBlock;
    // (PR-SW-001) unpacked in pieces, the header checked first, and never past kMaxUnpacked: a small damaged or hostile
    // file can't make it allocate without limit (the old readIntoMemoryBlock unpacked everything first)
    {
        char head[4] {};
        if (gz.read (head, 4) != 4 || (uint32_t) juce::ByteOrder::bigEndianInt (head) != kMagic) { error = "Not a Twisted Tracker (Paula's Revenge) song file."; return false; }
        rawBlock.append (head, 4);
        juce::HeapBlock<char> piece (1 << 16);
        for (;;)
        {
            const int got = gz.read (piece.get(), 1 << 16);
            if (got <= 0) break;
            if ((uint64_t) rawBlock.getSize() + (uint64_t) got > maxUnpacked) { error = "This song file is damaged (it unpacks to more than any song can be)."; return false; }
            rawBlock.append (piece.get(), (size_t) got);
        }
    }
    juce::MemoryInputStream in (rawBlock, false);
    const bool complete = packedDataComplete (data, size, rawBlock);

    if (rawBlock.getSize() < 16 || (uint32_t) in.readIntBigEndian() != kMagic) { error = "Not a Twisted Tracker (Paula's Revenge) song file."; return false; }
    const int version = in.readIntBigEndian();
    if (version > kVersion) { error = "This song was saved by a newer version."; return false; }

    auto sHeld = std::make_unique<Song>(); auto& s = *sHeld;   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
    s.name = readStr (in);
    in.readByte();               // (the number of tracks: 8 before v33; v33's section at the end says how many)
    s.numTracks = kLegacyTracks;
    s.tempo = juce::jlimit (32, 255, (int) in.readShortBigEndian());
    s.speed = juce::jlimit (1, 31, (int) (uint8_t) in.readByte());
    s.ledFilterAtStart = in.readByte() != 0;

    const int nb = juce::jlimit (1, kMaxBlocks, (int) (uint16_t) in.readShortBigEndian());
    s.blocks.assign ((size_t) nb, Block{});
    for (auto& b : s.blocks)
    {
        b.lines = juce::jlimit (1, kMaxLines, (int) (uint16_t) in.readShortBigEndian());
        for (int l = 0; l < b.lines; ++l)
            for (int t = 0; t < kLegacyTracks; ++t)
            {
                auto& c = b.at (l, t);
                c.note = (uint8_t) in.readByte(); c.instr = (uint8_t) in.readByte();
                c.cmd = (uint8_t) in.readByte(); c.param = (uint8_t) in.readByte();
                if (version >= 4) { c.cmd2 = (uint8_t) in.readByte(); c.param2 = (uint8_t) in.readByte(); }
                knownOrNone (c.cmd, c.param, version); knownOrNone (c.cmd2, c.param2, version);
                if (c.instr > kMaxInstruments) c.instr = 0;
                if (c.note > kNoteMax && c.note != kNoteOff && ! (version >= 43 && noteMuted (c.note))) c.note = 0;   // (item 24: a muted note kept here; NMUT decides below)
            }
    }
    const int ns = juce::jlimit (0, kMaxSequence, (int) (uint16_t) in.readShortBigEndian());
    s.sequence.clear();
    for (int i = 0; i < ns; ++i) s.sequence.push_back (juce::jlimit (0, nb - 1, (int) (uint16_t) in.readShortBigEndian()));
    if (s.sequence.empty()) s.sequence.push_back (0);

    for (auto& ins : s.instruments)
    {
        if (in.isExhausted()) break;
        ins.name = readStr (in);
        ins.volume = juce::jlimit (0, 64, (int) (uint8_t) in.readByte());
        ins.finetune = juce::jlimit (-8, 7, (int) (int8_t) in.readByte());
        ins.transpose = juce::jlimit (-48, 48, (int) (int8_t) in.readByte());
        ins.loopStart = in.readIntBigEndian();
        ins.loopLength = in.readIntBigEndian();
        // (PR-SW-002) a length is only believed as far as the file still has the bytes for it: a damaged length can't
        // allocate more than the file holds (a cut-short file still loads, as before, with what's there)
        // (NEW-021) the cap was 2^24 frames - less than SAMPLE (300 s) or BOUNCE (5 min) make at 88.2 kHz and above, so a long
        // take was cut on reading and the rest of the file read from the wrong place. kMaxSampleFrames is above anything the
        // app makes (300 s + pre-roll at 192 kHz is 61 M frames); the bytes-remaining bound above still limits what's allocated
        const int claimed = juce::jlimit (0, kMaxSampleFrames, in.readIntBigEndian());   // (read first: then what's left after it)
        const int len = (int) std::min<juce::int64> (claimed, in.getNumBytesRemaining() / 2);
        ins.data.resize ((size_t) len);
        for (auto& v : ins.data) v = in.readShortBigEndian();
        if (version >= 2 && in.readByte() != 0)
        {
            ins.dataR.resize ((size_t) std::min<juce::int64> (len, in.getNumBytesRemaining() / 2));
            for (auto& v : ins.dataR) v = in.readShortBigEndian();
            ins.dataR.resize (ins.data.size());   // (the two sides always the same length, as before: a cut-short right side is padded)
        }
        if (! ins.isLooped()) { ins.loopStart = 0; ins.loopLength = 0; }
    }
    if (version >= 3 && ! in.isExhausted())
    {
        auto readF = [&in] { const float f = in.readFloatBigEndian(); return std::isfinite (f) ? f : 0.0f; };
        for (int t = 0; t < kLegacyTracks; ++t) s.trackPan[t] = juce::jlimit (-1, 255, (int) in.readShortBigEndian());
        auto readEnv = [&in, &readF] (Envelope& e)
        {
            e.on = in.readByte() != 0;
            e.attack  = juce::jlimit (0.0f, 30.0f, readF());
            e.decay   = juce::jlimit (0.0f, 30.0f, readF());
            e.sustain = juce::jlimit (0.0f, 1.0f,  readF());
            e.release = juce::jlimit (0.0f, 30.0f, readF());
        };
        for (auto& ins : s.instruments)
        {
            if (in.isExhausted()) break;
            readEnv (ins.volEnv);
            ins.filter = (FilterType) juce::jlimit (0, 3, (int) (uint8_t) in.readByte());
            ins.cutoff = juce::jlimit (20.0f, 20000.0f, readF());
            ins.resonance = juce::jlimit (0.0f, 1.0f, readF());
            readEnv (ins.filterEnv);
            ins.filterEnvAmount = juce::jlimit (-8.0f, 8.0f, readF());
            ins.keyTrack = juce::jlimit (0.0f, 1.0f, readF());
            ins.amigaPan = in.readByte() != 0;
            ins.pan = juce::jlimit (0, 255, (int) in.readShortBigEndian());
        }
    }
    if (version >= 4 && ! in.isExhausted())
        for (auto& ins : s.instruments)
        {
            const double r = in.readDoubleBigEndian();
            ins.rate = std::isfinite (r) ? juce::jlimit (500.0, 192000.0, r) : kAmigaC3Rate;
        }
    if (version >= 5 && ! in.isExhausted())
        for (auto& ins : s.instruments)
        {
            const int flags = in.readByte();
            ins.pingPong = (flags & 1) != 0;
            ins.sliceKeys = (flags & 2) != 0;
            const double nr = in.readDoubleBigEndian();
            ins.natRate = std::isfinite (nr) && nr >= 0 ? juce::jlimit (0.0, 192000.0, nr) : 0.0;
            const int n = juce::jlimit (0, 1024, (int) (unsigned short) in.readShortBigEndian());
            ins.slices.clear();
            for (int i = 0; i < n && ! in.isExhausted(); ++i)
            {
                const int pos = in.readIntBigEndian();
                if (pos >= 0 && pos < (int) ins.data.size()) ins.slices.push_back (pos);
            }
            std::sort (ins.slices.begin(), ins.slices.end());
            ins.slices.erase (std::unique (ins.slices.begin(), ins.slices.end()), ins.slices.end());
        }
    if (version >= 6 && ! in.isExhausted())
    {
        const int n = juce::jlimit (0, 256, (int) (uint16_t) in.readShortBigEndian());
        for (int i = 0; i < n && ! in.isExhausted(); ++i)
        {
            SongSection sec;
            sec.pos = (int) (uint16_t) in.readShortBigEndian();
            sec.name = readStr (in);
            s.sections.push_back (sec);
        }
        tidySections (s.sections, (int) s.sequence.size());
    }
    if (version >= 7 && ! in.isExhausted())
    {
        auto& m = s.mixer;
        for (int t = 0; t < kOldMixTracks; ++t) readStrip (in, m.ch[t], version);
        for (auto& r : m.ret)
        {
            r.volumeDb = readFloat (in, -60.0f, 6.0f, 0.0f);
            r.pan = juce::jlimit (0, 255, (int) in.readShortBigEndian());
            r.mute = in.readByte() != 0;
            for (int k = 0; k < kLegacyInserts; ++k) readSlot (in, r.inserts[k], version);
        }
        m.master.volumeDb = readFloat (in, -60.0f, 6.0f, 0.0f);
        for (int k = 0; k < kLegacyInserts; ++k) readSlot (in, m.master.inserts[k], version);
    }
    if (version >= 9 && ! in.isExhausted())
    {
        bool ok = true;
        for (int t = 0; t < kOldMixTracks; ++t) for (auto& k : s.mixer.trackAuto[t]) ok = ok && readTarget (in, k);
        for (auto& ins : s.instruments)
        {
            if (! ok) break;
            ins.plugin = in.readByte() != 0;
            if (! ins.plugin) continue;
            std::vector<uint8_t> key, name;
            ok = readLong (in, key, 1 << 16) && readLong (in, name, 1 << 12) && readLong (in, ins.pluginState, 64 << 20);
            ins.pluginKey.assign (key.begin(), key.end());
            ins.pluginName.assign (name.begin(), name.end());
            ins.pluginOutput = juce::jlimit (-1, kMaxTracks - 1, in.readIntBigEndian());
            ins.bendRange = juce::jlimit (1, 48, in.readIntBigEndian());
            for (auto& k : ins.knobs) ok = ok && readTarget (in, k);
        }
        if (! ok) { error = "The automation / plug-in instrument part of this song is damaged."; return false; }
    }
    if (version >= 10 && ! in.isExhausted())
        for (auto& ins : s.instruments) if (ins.plugin) ins.switchedOff = in.readByte() != 0;
    if (version >= 11 && ! in.isExhausted())
    {
        bool ok = true;
        for (auto& ins : s.instruments)
        {
            if (! ok || in.isExhausted()) { ok = false; break; }
            const int f = in.readByte();
            ins.chord = (f & 1) != 0; ins.midiOut = (f & 2) != 0; ins.switchedOff = (f & 4) != 0; ins.midiClock = (f & 8) != 0;
            if (! ins.midiOut) continue;
            std::vector<uint8_t> dev;
            ok = readLong (in, dev, 1 << 12);
            ins.midiDevice.assign (dev.begin(), dev.end());
            ins.midiChannel = juce::jlimit (1, 16, in.readIntBigEndian());
            ins.midiDelayMs = juce::jlimit (-50, 200, in.readIntBigEndian());
            for (int& c : ins.midiCC) c = juce::jlimit (0, 383, in.readIntBigEndian());   // (128+: a GEAR parameter, v31)
        }
        if (! ok) { error = "The instrument settings part of this song is damaged."; return false; }
    }
    s.chordsSaved = false;
    if (version >= 12 && ! in.isExhausted())
    {
        s.chordsLegacy = in.readByte() != 0;
        const int used = (int) (uint16_t) in.readShortBigEndian();
        bool ok = used < kChordSlots;
        for (auto& d : s.chords) d = ChordDef {};
        for (int n = 0; ok && n < used; ++n)
        {
            const int slot = (int) (uint8_t) in.readByte();
            std::vector<uint8_t> name;
            ok = slot > 0 && readLong (in, name, 256);
            const int count = (int) (uint8_t) in.readByte();
            ok = ok && count <= kMaxChordNotes && ! in.isExhausted();
            if (! ok) break;
            auto& d = s.chords[(size_t) slot];
            d.name.assign (name.begin(), name.end());
            d.count = count;
            for (int k = 0; k < count; ++k) d.notes[(size_t) k] = (int8_t) in.readByte();
        }
        if (! ok) { error = "The chord table part of this song is damaged."; return false; }
        s.chordsSaved = true;
        if (version >= 14 && ! in.isExhausted())
        {
            const int noted = (int) (uint16_t) in.readShortBigEndian();
            ok = noted < kChordSlots;
            for (int n = 0; ok && n < noted; ++n)
            {
                const int slot = (int) (uint8_t) in.readByte();
                std::vector<uint8_t> text;
                ok = slot > 0 && readLong (in, text, 256);
                if (ok) s.chords[(size_t) slot].note.assign (text.begin(), text.end());
            }
            if (! ok) { error = "The chord notes part of this song is damaged."; return false; }
        }
        if (version >= 15 && ! in.isExhausted())
        {
            const int coloured = (int) (uint16_t) in.readShortBigEndian();
            if (coloured >= kChordSlots || in.getNumBytesRemaining() < coloured * 2) { error = "The chord colours part of this song is damaged."; return false; }
            for (int n = 0; n < coloured; ++n)
            {
                const int slot = (int) (uint8_t) in.readByte();
                const int c = (int) (uint8_t) in.readByte();
                if (slot > 0 && slot < kChordSlots) s.chords[(size_t) slot].colour = std::clamp (c, 0, kChordColours);
            }
        }
        if (version >= 16 && ! in.isExhausted())
        {
            const int used = (int) (uint16_t) in.readShortBigEndian();
            if (used > kInstrumentSlots) { error = "The instrument effects part of this song is damaged."; return false; }
            for (int n = 0; n < used; ++n)
            {
                const int i = (int) (uint8_t) in.readByte();
                const int k = (int) (uint8_t) in.readByte();
                FxSlot sl;
                readSlot (in, sl, version);
                if (i < kMixInstruments && k < kLegacyInserts) s.mixer.inst[i][k] = sl;
            }
        }
        if (version >= 17 && ! in.isExhausted())
        {
            const int nb = (int) (uint16_t) in.readShortBigEndian();
            for (int b = 0; b < nb; ++b)
            {
                auto name = readStr (in);
                if (b < (int) s.blocks.size()) s.blocks[(size_t) b].name = name.substr (0, 40);
            }
        }
        if (version >= 18 && ! in.isExhausted())
        {
            const int used = (int) (uint16_t) in.readShortBigEndian();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint8_t) in.readByte();
                const int a = in.readInt(), b = in.readInt();
                const int c = in.readShort(), l = in.readShort();
                if (i >= kMaxInstruments) continue;
                auto& ins = s.instruments[(size_t) i];
                const int len = (int) ins.data.size();
                ins.playStart = std::clamp (a, 0, std::max (0, len - 1));
                ins.playEnd = std::clamp (b, 0, len);
                ins.cents = std::clamp (c, -100, 100);
                ins.syncLines = std::clamp (l, 0, 512);
            }
        }
        if (version >= 19 && ! in.isExhausted())
        {
            const int used = (int) (uint16_t) in.readShortBigEndian();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint8_t) in.readByte();
                int o[5];
                for (auto& x : o) x = (int) (int8_t) in.readByte();
                const float fs = finiteIn (in.readFloat(), 1.0f, 20.0f, 10.0f), gv = finiteIn (in.readFloat(), 0.5f, 12.0f, 5.0f);   // (PR-SW-003)
                auto mapName = readStr (in);
                const int pts = (int) (uint16_t) in.readShortBigEndian();
                std::vector<float> mn, mv;
                for (int k = 0; k < pts && ! in.isExhausted(); ++k)
                {
                    const float a = in.readFloat(), b = in.readFloat();
                    if (std::isfinite (a) && std::isfinite (b)) { mn.push_back (std::clamp (a, -24.0f, 151.0f)); mv.push_back (std::clamp (b, -12.0f, 12.0f)); }   // (PR-SW-003)
                }
                if (i >= kMaxInstruments) continue;
                auto& ins = s.instruments[(size_t) i];
                ins.cvOut = true; ins.plugin = true; ins.pluginKey = "CV:";
                ins.cvPitchOut = std::clamp (o[0], 0, kCvOutputs); ins.cvGateOut = std::clamp (o[1], 0, kCvOutputs);
                ins.cvVelOut = std::clamp (o[2], 0, kCvOutputs); ins.cvModOut = std::clamp (o[3], 0, kCvOutputs);
                ins.cvOctave = std::clamp (o[4], -4, 4);
                ins.cvFullScale = std::clamp (fs, 1.0f, 20.0f); ins.cvGateVolts = std::clamp (gv, 0.5f, 12.0f);
                ins.cvMapName = mapName; ins.cvMapNotes = mn; ins.cvMapVolts = mv;
            }
            s.cvFullScale = finiteIn (in.readFloat(), 1.0f, 20.0f, 10.0f);   // (PR-SW-003: clamp passes NaN through)
            for (auto& c : s.cvSources)
            {
                if (in.isExhausted()) break;
                c.kind = (CvKind) std::clamp ((int) (uint8_t) in.readByte(), 0, (int) CvKind::Count - 1);
                c.out = std::clamp ((int) (uint8_t) in.readByte(), 0, kCvOutputs);
                c.ppqn = std::clamp ((int) (uint8_t) in.readByte(), 1, 96);
                c.shape = std::clamp ((int) (uint8_t) in.readByte(), 0, 4);
                c.track = std::clamp ((int) (uint8_t) in.readByte(), 0, kMaxTracks - 1);
                c.knob = std::clamp ((int) (uint8_t) in.readByte(), 0, 1);
                // (PR-SW-003) every value finite and in its range (+/-12 V covers every interface)
                const CvSource d;
                c.volts = finiteIn (in.readFloat(), -12.0f, 12.0f, d.volts); c.low = finiteIn (in.readFloat(), -12.0f, 12.0f, d.low);
                c.beats = finiteIn (in.readFloat(), 0.25f, 64.0f, d.beats);
                c.attack = finiteIn (in.readFloat(), 0.0f, 60.0f, d.attack); c.decay = finiteIn (in.readFloat(), 0.0f, 60.0f, d.decay);
                c.sustain = finiteIn (in.readFloat(), 0.0f, 1.0f, d.sustain); c.release = finiteIn (in.readFloat(), 0.0f, 60.0f, d.release);
            }
        }
        if (version >= 20 && ! in.isExhausted())
        {
            const int used = (int) (uint16_t) in.readShortBigEndian();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint8_t) in.readByte();
                const float w = in.readFloat();
                const int hz = in.readShort();
                if (i >= kMaxInstruments) continue;
                auto& ins = s.instruments[(size_t) i];
                ins.utilWidth = std::isfinite (w) ? std::clamp (w, 0.0f, 2.0f) : 1.0f;
                ins.utilMonoHz = hz <= 0 ? 0 : std::clamp (hz, 20, 500);
            }
        }
        if (version >= 21 && ! in.isExhausted())
        {
            s.cvDelayMs = std::clamp ((int) in.readShort(), -100, 100);
            const int used = in.isExhausted() ? 0 : (int) (uint16_t) in.readShortBigEndian();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint8_t) in.readByte();
                if (i < kMaxInstruments) s.instruments[(size_t) i].utilSteep = true;
            }
        }
        if (version >= 22 && ! in.isExhausted())
        {
            s.grooveKind = (uint8_t) std::clamp ((int) (uint8_t) in.readByte(), 0, kGrooveKinds - 1);
            s.grooveAmount = std::clamp ((int) (uint8_t) in.readByte(), 0, 100);
        }
        if (version >= 23 && ! in.isExhausted())
        {
            const int used = (int) (uint16_t) in.readShortBigEndian();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint8_t) in.readByte();
                ChannelEq eq;
                for (auto& b : eq.band)
                {
                    const int f = (int) (uint8_t) in.readByte();
                    b.used = (f & 1) != 0; b.on = b.used && (f & 2) != 0;
                    b.type = (EqType) std::clamp ((int) (uint8_t) in.readByte(), 0, (int) EqType::Count - 1);
                    b.freq = readFloat (in, 10.0f, 22000.0f, 1000.0f);
                    b.gain = readFloat (in, -24.0f, 24.0f, 0.0f);
                    b.q = readFloat (in, 0.1f, 10.0f, 1.0f);
                    if (! b.used) b = {};
                }
                if (i < kMaxInstruments) s.instruments[(size_t) i].eq = eq;
            }
        }
        if (version >= 24 && ! in.isExhausted())
        {
            const int used = (int) (uint16_t) in.readShortBigEndian();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint16_t) in.readShortBigEndian();
                float v[kFxParams - kFxSavedParams];
                for (auto& f : v) f = readFloat (in, 0.0f, 1.0f, 0.0f);
                if (i < kLegacySlots) std::copy (std::begin (v), std::end (v), s.mixer.slot (i).p + kFxSavedParams);
            }
        }
        if (version >= 25 && ! in.isExhausted())
        {
            // (Test Build 6, D8) a count or a modulator's number that no build writes - more than there are, a number past
            // the 16 in a song from before v41 (whose builds hold 16), the same one twice, more than 8 routes - is a damaged
            // song: refused, never loaded with some of its modulation quietly left out
            const int used = (int) (uint8_t) in.readByte();
            const int held = version >= 41 ? kMods : kModsLegacy;
            bool seen[kMods] {};
            auto damaged = [&error] { error = "The modulation part of this song is damaged."; return false; };
            if (used > held) return damaged();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                Modulator md;
                const int i = (int) (uint8_t) in.readByte();
                if (i >= held || seen[i]) return damaged();
                seen[i] = true;
                const int src = (int) (uint8_t) in.readByte();
                md.source = src < (int) ModSource::Count ? (ModSource) src : ModSource::Off;
                for (float& v : md.p) v = readFloat (in, 0.0f, 1.0f, 0.0f);
                for (float& v : md.steps) v = readFloat (in, 0.0f, 1.0f, 0.0f);
                const int routes = (int) (uint8_t) in.readByte();
                if (routes > kModRoutes) return damaged();
                bool bad = false;
                for (int k = 0; k < routes && ! in.isExhausted(); ++k)
                {
                    ModRoute r;
                    r.target = in.readIntBigEndian(); r.param = in.readIntBigEndian();
                    r.amount = readFloat (in, -1.0f, 1.0f, 0.0f); r.base = readFloat (in, 0.0f, 1.0f, 0.5f);
                    std::vector<uint8_t> nm;
                    if (! readLong (in, nm, 1 << 12)) { bad = true; break; }
                    r.name.assign (nm.begin(), nm.end());
                    const bool ok = (r.target >= 0 && r.target < kTotalSlots && r.param >= 0)
                                 || (r.target >= kModStripBase && r.target < kModStripBase + kMixTracks && r.param >= 0 && r.param < kModStripParams)
                                 || (isGroupStripTarget (r.target) && r.param >= 0 && r.param < kModGroupStripParams);   // (CP16 review s7: only with GSTR - checked after reading)
                    if (ok && k < kModRoutes) md.route[k] = r;
                }
                if (bad) break;
                s.mixer.mods.mod[i] = md;
            }
        }
        if (version >= 26 && ! in.isExhausted())
        {
            const int used = (int) (uint16_t) in.readShortBigEndian();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int bi = (int) (uint16_t) in.readShortBigEndian();
                const int lanes = (int) (uint16_t) in.readShortBigEndian();
                std::vector<AutoLane> got;
                bool bad = false;
                for (int k = 0; k < lanes && ! in.isExhausted(); ++k)
                {
                    AutoLane l;
                    l.target = in.readIntBigEndian(); l.param = in.readIntBigEndian();
                    l.shape = (AutoShape) std::clamp ((int) (uint8_t) in.readByte(), 0, (int) AutoShape::Count - 1);
                    std::vector<uint8_t> nm;
                    if (! readLong (in, nm, 1 << 12)) { bad = true; break; }
                    l.name.assign (nm.begin(), nm.end());
                    const int np = in.readIntBigEndian();
                    if (np < 0 || np > 100000 || (int64_t) np * 12 > in.getNumBytesRemaining()) { bad = true; break; }
                    l.points.resize ((size_t) np);
                    for (auto& p : l.points) { p.pos = readFloat (in, 0.0f, (float) kMaxLines, 0.0f); p.value = readFloat (in, 0.0f, 1.0f, 0.5f); p.curve = readFloat (in, -1.0f, 1.0f, 0.0f); }
                    l.sort();
                    if (l.valid() && ! (isGroupStripTarget (l.target) && l.param >= kModGroupStripParams)) got.push_back (std::move (l));
                }
                if (bad) break;
                if (bi < (int) s.blocks.size()) s.blocks[(size_t) bi].lanes = std::move (got);
            }
        }
        if (version >= 27 && ! in.isExhausted())
        {
            const int used = (int) (uint8_t) in.readByte();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint8_t) in.readByte();
                const int b = (int) (uint16_t) in.readShortBigEndian();
                const int t = (int) (uint8_t) in.readByte();
                const bool loop = in.readByte() != 0;
                const int rate = std::clamp ((int) (uint8_t) in.readByte(), 0, 2);
                if (i >= kMaxInstruments) continue;
                auto& ins = s.instruments[(size_t) i];
                ins.phrases.clear();
                if (b < (int) s.blocks.size())
                {
                    Phrase p;
                    p.block = b; p.track = std::clamp (t, 0, kMaxTracks - 1);
                    p.loop = loop; p.lpb = rate == 0 ? 2 : rate == 2 ? 8 : 4;
                    ins.phrases.push_back (p);
                }
            }
            const int macros = in.isExhausted() ? 0 : (int) (uint16_t) in.readShortBigEndian();
            for (int n = 0; n < macros && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint8_t) in.readByte(), k = (int) (uint8_t) in.readByte();
                InstMacro m;
                m.value = readFloat (in, 0.0f, 1.0f, 0.0f);
                const int routes = (int) (uint8_t) in.readByte();
                bool bad = false;
                for (int j = 0; j < routes; ++j)
                {
                    ModRoute r;
                    r.target = in.readIntBigEndian(); r.param = in.readIntBigEndian();
                    r.amount = readFloat (in, -1.0f, 1.0f, 0.0f); r.base = readFloat (in, 0.0f, 1.0f, 0.5f);
                    std::vector<uint8_t> nm;
                    if (! readLong (in, nm, 1 << 12)) { bad = true; break; }
                    r.name.assign (nm.begin(), nm.end());
                    if (r.target >= 0 && r.target < kTotalSlots && r.param >= 0 && j < kInstMacroRoutes) m.route[j] = r;
                }
                if (bad) break;
                if (i < kMixInstruments && k < kInstMacros) s.mixer.instMacro[i][k] = m;
            }
        }
        if (version >= 28 && ! in.isExhausted())
        {
            // v28: STRETCH (BEAT SYNC that keeps the pitch); the sample saved is the original
            const int used = (int) (uint8_t) in.readByte();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint8_t) in.readByte();
                const int mode = std::clamp ((int) (uint8_t) in.readByte(), 0, 2);
                const int semis = std::clamp ((int) (int8_t) in.readByte(), -24, 24);
                if (i < kMaxInstruments) { s.instruments[(size_t) i].stretchMode = mode; s.instruments[(size_t) i].stretchSemis = semis; }
            }
        }
        if (version >= 30 && ! in.isExhausted())
        {
            // v30: PHRASES (these replace the first-phrase-only list of v27)
            const int used = (int) (uint8_t) in.readByte();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint8_t) in.readByte();
                const int count = (int) (uint8_t) in.readByte();
                std::vector<Phrase> list;
                for (int k = 0; k < count && ! in.isExhausted(); ++k)
                {
                    Phrase p;
                    p.block = (int) (uint16_t) in.readShortBigEndian();
                    p.track = std::clamp ((int) (uint8_t) in.readByte(), 0, kMaxTracks - 1);
                    p.keyLo = std::clamp ((int) (uint8_t) in.readByte(), 1, (int) kNoteMax);
                    p.keyHi = std::clamp ((int) (uint8_t) in.readByte(), p.keyLo, (int) kNoteMax);
                    p.lpb = std::clamp ((int) (uint8_t) in.readByte(), 1, 32);
                    const int flags = (int) (uint8_t) in.readByte();
                    p.loop = (flags & 1) != 0; p.transpose = (flags & 2) != 0;
                    p.loopStart = std::clamp ((int) in.readShortBigEndian(), 0, kMaxLines - 1);
                    p.loopEnd = std::clamp ((int) in.readShortBigEndian(), -1, kMaxLines - 1);
                    if (p.block < (int) s.blocks.size() && (int) list.size() < kMaxPhrases) list.push_back (p);
                }
                if (i < kMaxInstruments) s.instruments[(size_t) i].phrases = std::move (list);
            }
        }
        if (version >= 31 && ! in.isExhausted())
        {
            // v31: MIDI out GEAR
            const int used = (int) (uint8_t) in.readByte();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint8_t) in.readByte();
                const int g = (int) (uint8_t) in.readByte();
                if (i < kMaxInstruments) s.instruments[(size_t) i].midiGear = g <= gearCount() ? g : 0;
            }
        }
        if (version >= 32 && ! in.isExhausted())
        {
            // v32: ROM's samples
            const int used = (int) (uint8_t) in.readByte();
            for (int n = 0; n < used && ! in.isExhausted(); ++n)
            {
                const int i = (int) (uint8_t) in.readByte();
                auto b = std::make_shared<RomBank>();
                for (auto& nm : b->toneName) nm = readStr (in);
                const int zones = in.readIntBigEndian();
                if (zones < 0 || zones > 100000) { error = "This song's ROM samples are damaged."; return false; }
                for (int k = 0; k < zones && ! in.isExhausted(); ++k)
                {
                    RomZone z;
                    z.name = readStr (in);
                    z.tone = juce::jlimit (0, kRomTones - 1, (int) (uint8_t) in.readByte());
                    z.root = juce::jlimit (0, 127, (int) (uint8_t) in.readByte());
                    z.rootCents = finiteIn (in.readFloatBigEndian(), -1200.0f, 1200.0f, 0.0f);   // (PR-SW-003)
                    z.lo = (int) (uint8_t) in.readByte(); z.hi = (int) (uint8_t) in.readByte();
                    z.rate = in.readDoubleBigEndian();
                    z.loopStart = in.readIntBigEndian(); z.loopEnd = in.readIntBigEndian();
                    const int len = in.readIntBigEndian();
                    if (len < 0 || len > (1 << 26)) { error = "This song's ROM samples are damaged."; return false; }
                    z.data.resize ((size_t) std::min<juce::int64> (len, in.getNumBytesRemaining() / 2));   // (PR-SW-002)
                    for (auto& x : z.data) x = in.readShortBigEndian();
                    if (! (z.rate > 100 && z.rate < 1.0e6)) z.rate = 44100;
                    b->zones.push_back (std::move (z));
                }
                if (i < kMaxInstruments) s.instruments[(size_t) i].rom = b;
            }
        }
    }
    else if (version == 11)
    {
        // v0.11 chords were two intervals in 0xy: keep playing them that way
        for (const auto& ins : s.instruments) if (ins.chord) s.chordsLegacy = true;
    }
    if (version < 33) for (auto& md : s.mixer.mods.mod) migrateModTracks (md);
    const bool hasV34 = version >= 34;   // (track choices made among 8)
    // v33: 16 tracks
    if (version >= 33 && ! in.isExhausted())
    {
        s.numTracks = std::clamp ((int) (uint8_t) in.readByte(), 1, kMaxTracks);
        for (auto& b : s.blocks)
            for (int l = 0; l < b.lines; ++l)
                for (int t = kLegacyTracks; t < kMaxTracks; ++t)
                {
                    auto& c = b.at (l, t);
                    c.note = (uint8_t) in.readByte(); c.instr = (uint8_t) in.readByte();
                    c.cmd = (uint8_t) in.readByte(); c.param = (uint8_t) in.readByte();
                    c.cmd2 = (uint8_t) in.readByte(); c.param2 = (uint8_t) in.readByte();
                    knownOrNone (c.cmd, c.param, version); knownOrNone (c.cmd2, c.param2, version);
                    if (c.instr > kMaxInstruments) c.instr = 0;
                    if (c.note > kNoteMax && c.note != kNoteOff && ! (version >= 43 && noteMuted (c.note))) c.note = 0;   // (item 24: NMUT decides below)
                }
        for (int t = kLegacyTracks; t < kMaxTracks; ++t) s.trackPan[t] = juce::jlimit (-1, 255, (int) in.readShortBigEndian());
        for (int t = kOldMixTracks; t < kMixTracks; ++t) readStrip (in, s.mixer.ch[t], version);
        for (int t = kOldMixTracks; t < kMixTracks; ++t) for (auto& k : s.mixer.trackAuto[t]) readTarget (in, k);
        for (auto& ins : s.instruments)
        {
            if (in.isExhausted()) break;
            ins.layerFrom = std::clamp ((int) (uint8_t) in.readByte() - 1, -1, kMaxTracks - 1);
            ins.layerTrack = std::clamp ((int) (uint8_t) in.readByte() - 1, -1, kMaxTracks - 1);
        }
    }
    if (hasV34 && ! in.isExhausted())
        for (auto& ins : s.instruments)
        {
            if (in.isExhausted()) break;
            ins.filter = (FilterType) juce::jlimit (0, 6, (int) (uint8_t) in.readByte());
            ins.filterModel = juce::jlimit (0, kFilterModels - 1, (int) (uint8_t) in.readByte());
            ins.filterSlope = juce::jlimit (0, 3, (int) (uint8_t) in.readByte());
            ins.filterDrive = readFloat (in, 0.0f, 24.0f, 0.0f);
            ins.filterMix = readFloat (in, 0.0f, 1.0f, 1.0f);
            ins.filterChar = readFloat (in, 0.0f, 1.0f, 0.5f);
        }
    if (hasV34 && ! in.isExhausted())
    {
        auto& d = s.mixer.duck;
        d.from = (uint32_t) in.readIntBigEndian() & 0xFFFFu;
        d.to = (uint32_t) in.readIntBigEndian() & 0xFFFFu;
        d.depth = readFloat (in, 0.0f, 1.0f, 0.6f);
        d.releaseMs = readFloat (in, 5.0f, 5000.0f, 150.0f);
    }
    if (version >= 35 && ! in.isExhausted())
        for (auto& ins : s.instruments)
        {
            if (in.isExhausted()) break;
            ins.sxxParts = (int) (uint8_t) in.readByte();
            ins.sxxParts = ins.sxxPartCount();
        }
    if (version >= 36 && ! in.isExhausted())
        for (auto& ins : s.instruments)
        {
            if (in.isExhausted()) break;
            const int b = in.readByte();
            ins.sliceThru = (b & 1) != 0;
            ins.sxxSnap = (b & 2) != 0;   // (songs from before v1.01: off, so they play as they did)
        }
    if (version >= 37 && ! in.isExhausted())
        for (auto& ins : s.instruments)
        {
            if (in.isExhausted()) break;
            if (in.readByte() == 0) continue;
            auto& t = ins.table;
            t.on = (in.readByte() & 1) != 0;
            t.speed = std::clamp ((int) (uint8_t) in.readByte(), 0, 64);
            for (auto& r : t.rows)
            {
                const int n = (int) (int8_t) in.readByte();
                r.note = n == -128 ? kTableNoNote : std::clamp (n, -48, 48);
                const int vo = (int) (uint8_t) in.readByte();
                r.vol = vo == 255 ? kTableNoVol : std::clamp (vo, 0, 64);
                r.cmd = (uint8_t) in.readByte(); r.param = (uint8_t) in.readByte();
                r.cmd2 = (uint8_t) in.readByte(); r.param2 = (uint8_t) in.readByte();
                knownOrNone (r.cmd, r.param, version); if (r.cmd == kCmdPtLegacy || r.cmd == kCmdVerb) r.cmd = r.param = 0;
                knownOrNone (r.cmd2, r.param2, version); if (r.cmd2 == kCmdPtLegacy || r.cmd2 == kCmdVerb) r.cmd2 = r.param2 = 0;
            }
        }
    if (version >= 38 && ! in.isExhausted())
        for (auto& n : s.trackNames) { if (in.isExhausted()) break; n = readStr (in).substr (0, 16); }
    if (version >= 39 && ! in.isExhausted())
    {
        const int n = std::clamp (in.readIntBigEndian(), 0, 20000);
        s.notes.assign ((size_t) n, ' ');
        const int got = n > 0 ? in.read (s.notes.data(), n) : 0;
        s.notes.resize ((size_t) std::max (0, got));
    }
    if (version >= 40 && ! in.isExhausted())
    {
        // (Test Build 4) the TABLE BANK, then the bypassed AUTOMATION lanes
        const int filled = std::clamp ((int) (uint16_t) in.readShortBigEndian(), 0, kBankSlots);
        for (int k = 0; k < filled && ! in.isExhausted(); ++k)
        {
            const int slot = (int) (uint8_t) in.readByte();
            BankTable b;
            b.name = readStr (in).substr (0, kBankNameMax);
            b.category = readStr (in).substr (0, kBankCategoryMax);
            b.table.speed = std::clamp ((int) (uint8_t) in.readByte(), 0, 64);
            for (auto& r : b.table.rows)
            {
                const int n = (int) (int8_t) in.readByte();
                r.note = n == -128 ? kTableNoNote : std::clamp (n, -48, 48);
                const int vo = (int) (uint8_t) in.readByte();
                r.vol = vo == 255 ? kTableNoVol : std::clamp (vo, 0, 64);
                r.cmd = (uint8_t) in.readByte(); r.param = (uint8_t) in.readByte();
                r.cmd2 = (uint8_t) in.readByte(); r.param2 = (uint8_t) in.readByte();
                if (! commandKnown (r.cmd) || r.cmd == kCmdPtLegacy || r.cmd == kCmdVerb) { r.cmd = 0; r.param = 0; }
                if (! commandKnown (r.cmd2) || r.cmd2 == kCmdPtLegacy || r.cmd2 == kCmdVerb) { r.cmd2 = 0; r.param2 = 0; }
            }
            if (slot < kBankSlots) s.tableBank[(size_t) slot] = std::move (b);
        }
        const int bypassed = in.isExhausted() ? 0 : std::clamp (in.readIntBigEndian(), 0, 1 << 20);
        for (int k = 0; k < bypassed && ! in.isExhausted(); ++k)
        {
            const int bi = in.readIntBigEndian(), target = in.readIntBigEndian(), param = in.readIntBigEndian();
            if (bi >= 0 && bi < (int) s.blocks.size())
                if (auto* l = s.blocks[(size_t) bi].lane (target, param)) l->bypass = true;
        }
    }
    // (Test Build 6, D1) NEW TABLE COMMANDS: as saved (v41); a song from before has it only if none of its tables uses one
    // of the new commands - those it holds keep doing nothing, as they did, until its owner turns them on
    int switches41 = 0;
    if (version >= 41 && ! in.isExhausted()) { switches41 = (int) (uint8_t) in.readByte(); s.tableCommands2 = (switches41 & 1) != 0; }
    else s.tableCommands2 = ! s.usesNewTableCommands();
    s.mixer.gateOn = (switches41 & 4) != 0;   // (D7: a song from before: its TREMOLOs' unused parameters stay inert)
    s.mixer.morphShapeOn = version >= 42 && (switches41 & 16) != 0;   // (MF-001, v42: a song from before - v41 or earlier - keeps its MORPHs' twelfth place inert, as saved)
    // (WP7 / D3) SMOOTH FX MOVES: as saved (v41); a song from before has it on only if nothing moves the controls of an effect it
    // changes (the lanes and knobs are read by now) - else it plays as it did until its owner turns it on
    if (version >= 41) s.mixer.fxSmooth = (switches41 & 8) != 0;
    else s.mixer.fxSmooth = ! s.movesSmoothedFx();
    // (Test Build 6, WP7) an earlier song plays as it did: a control effects gained in Test Build 6 that its unused places would
    // turn on starts at 0 (the effect as before); anything else there is kept as it was saved
    if (version < 41)
        for (int i = 0; i < kTotalSlots; ++i)
        {
            auto& sl = s.mixer.slot (i);
            for (int k = fxFirstNewParam (sl.type); k < kFxParams; ++k) if (fxNewControlActive (sl.type, k, sl.p)) sl.p[k] = 0.0f;
        }
    // (Test Build 6, v41 bit 1) the ModEngine extension's settings (see the writer); anything out of range is brought back
    // into it, a record too short leaves the rest as before
    if ((switches41 & 2) != 0 && ! in.isExhausted())
    {
        // (D8) as the MODULATION section: a count or number past the 32 is a damaged song, never one quietly cut short
        const int count = (int) (uint8_t) in.readByte();
        if (count > kMods) { error = "The modulation part of this song is damaged."; return false; }
        for (int c = 0; c < count && ! in.isExhausted(); ++c)
        {
            const int i = (int) (uint8_t) in.readByte();
            const int len = (int) (uint16_t) in.readShortBigEndian();
            juce::MemoryBlock blk;
            if (len <= 0 || in.readIntoMemoryBlock (blk, len) != (size_t) len) break;
            if (i >= kMods) { error = "The modulation part of this song is damaged."; return false; }
            juce::MemoryInputStream r (blk, false);
            ModExt x;
            x.offset = readFloat (r, -1.0f, 1.0f, 0.0f); x.delay = readFloat (r, 0.0f, 1.0f, 0.0f); x.fade = readFloat (r, 0.0f, 1.0f, 0.0f);
            const int flags = (int) (uint8_t) r.readByte();
            x.unipolar = (flags & 1) != 0; x.oneShot = (flags & 2) != 0; x.drawn = (flags & 4) != 0; x.bypass = (flags & 8) != 0;
            x.stepCount = std::clamp ((int) (uint8_t) r.readByte(), 0, kModStepsMax);
            x.swing = readFloat (r, 0.0f, 1.0f, 0.0f);
            for (float& v : x.steps2) v = readFloat (r, 0.0f, 1.0f, 0.0f);
            const int n = std::min ((int) (uint8_t) r.readByte(), kModPointsPool);
            const int sp = (int) (uint8_t) r.readByte() - 1;
            float prevT = 0.0f;
            for (int k = 0; k < n && ! r.isExhausted(); ++k)
            {
                ModPoint pt;
                pt.t = std::max (prevT, readFloat (r, 0.0f, 1.0f, prevT)); pt.v = readFloat (r, 0.0f, 1.0f, 0.0f); pt.curve = readFloat (r, -1.0f, 1.0f, 0.0f);
                x.pts[k] = pt; prevT = pt.t; x.numPts = k + 1;
            }
            x.sustainPt = sp >= 0 && sp < x.numPts ? sp : -1;
            s.mixer.mods.mod[i].x = x;
        }
    }
    bool chunksTruncated = false, haveFxIds = false, haveModLinks = false, haveAutoTiming = false, haveNoteTiming = false, haveLateLevel = false, haveGroupStrips = false, haveDuckGroups = false;
    bool haveFades = false, haveThrows = false;   // (PF-007, PF-013)
    if (version >= 43)
    {
        // (v43, hardened - CP7 review s2A) every outcome named: refused (required data unknown, damaged, cut off or missing), cut off
        // after the required data (opened as incomplete), optional data left out (said)
        bool haveTrackChannels = false;
        bool haveKits = false, haveAsRecorded = false, haveMono = false, haveOwnClick = false, haveOut = false, haveNotesIn = false, haveIBanks = false, haveMBank = false, haveCBanks = false, haveMuted = false;
        bool haveGroupEq = false, haveBusEq = false, haveRetDest = false, haveEqAB = false;
        const auto res = readSongChunks (in, { "SYST", "BLYR", "BLAB", "IACK", "RELS", "PLAY", "NTIM", "NVOL", "DLB2", "DLB3", "DLGR", "SRCP", "FXID", "ROUT", "INS8", "MODM", "TCHN", "IREC", "ATIM", "GREQ", "RMEQ", "RDST", "EQAB", "GSTR", "DKGR", "IMNO", "IOUT", "MNIN", "IBNK", "MBNK", "MCBK", "HDIA", "LPID", "NMUT", "FADE", "RTHR", "DLAB" });
        if (res.status == ChunkReadResult::Refused) { error = "This song's file is damaged: " + res.error + "."; return false; }
        if (res.status == ChunkReadResult::Newer) { error = "This song was saved by a newer version: " + res.error + "."; return false; }
        chunksTruncated = res.status == ChunkReadResult::Truncated;
        juce::String note = res.note;
        for (const auto& ch : res.chunks)
            if ((ch.tag == "SYST" || ch.tag == "BLYR" || ch.tag == "IACK" || ch.tag == "NTIM" || ch.tag == "NVOL" || ch.tag == "DLAB" || ch.tag == "DLB2" || ch.tag == "DLB3" || ch.tag == "DLGR" || ch.tag == "FADE" || ch.tag == "RTHR" || ch.tag == "FXID" || ch.tag == "ROUT" || ch.tag == "INS8" || ch.tag == "MODM" || ch.tag == "TCHN" || ch.tag == "IREC" || ch.tag == "ATIM"
                 || ch.tag == "GREQ" || ch.tag == "RMEQ" || ch.tag == "RDST" || ch.tag == "EQAB" || ch.tag == "GSTR" || ch.tag == "DKGR" || ch.tag == "IMNO" || ch.tag == "IOUT" || ch.tag == "MNIN" || ch.tag == "IBNK" || ch.tag == "MBNK" || ch.tag == "MCBK" || ch.tag == "NMUT") && ! ch.required)   // (CP8 review B: data that changes what plays, marked optional - damaged)
            { error = juce::String ("This song's file is damaged: its ") + ch.tag + " data is marked optional, but it is required."; return false; }
        for (const auto& ch : res.chunks)   // (mixer stage 6: the extra inserts first - FXID gives their effects ids)
            if (ch.tag == "INS8")
            {
                std::string why;
                if (! applyInserts (ch.data, s, why)) { error = juce::String ("This song's file is damaged: ") + why + "."; return false; }
            }
        for (const auto& ch : res.chunks)
        {
            if (ch.tag == "SRCP" && ! applySourcePaths (ch.data, s)) note = "WHERE ITS SAMPLES CAME FROM COULDN'T BE READ (LEFT OUT - THE SAMPLES ARE IN THE SONG)";
            if (ch.tag == "BLAB" && ! applyLabs (ch.data, s)) note = "WHAT BREAK LAB KEPT FOR AN INSTRUMENT COULDN'T BE READ (LEFT OUT - THE SAMPLES, THEIR SLICES AND THE SONG ARE AS THEY WERE)";
            if (ch.tag == "LPID" && ! applyLaneParamIds (ch.data, s)) note = "ITS LANES' PLUG-IN PARAMETER IDS COULDN'T BE READ (LEFT OUT - THOSE LANES PLAY BY THEIR PARAMETER'S POSITION)";
            if (ch.tag == "MODM")
            {
                std::string why;
                if (haveModLinks || ! applyModLinks (ch.data, s, why)) { error = juce::String ("This song's file is damaged: ") + (haveModLinks ? std::string ("its modulator links are in it twice") : why) + "."; return false; }
                haveModLinks = true;
            }
            if (ch.tag == "TCHN")
            {
                if (haveTrackChannels || ! applyTrackChannels (ch.data, s)) { error = "This song's file is damaged: its tracks' channels " + juce::String (haveTrackChannels ? "are in it twice" : "don't read") + "."; return false; }
                haveTrackChannels = true;
            }
            if (ch.tag == "ATIM")
            {
                if (haveAutoTiming || ! applyAutomationTiming (ch.data, s)) { error = "This song's file is damaged: its automation timing " + juce::String (haveAutoTiming ? "is in it twice" : "doesn't read") + "."; return false; }
                haveAutoTiming = true;
            }
            if (ch.tag == "PLAY")
            {
                const auto* b = static_cast<const char*> (ch.data.getData());
                if (s.antiClick != 0 || s.gritShut || ch.data.getSize() != 2 || b[0] != 1 || b[1] < 1 || b[1] > 7 || (b[1] & 5) == 4 || (! ch.required && b[1] != 2)) { error = "This song's file is damaged: how it is played " + juce::String (s.antiClick != 0 || s.gritShut ? "is in it twice" : "doesn't read") + "."; return false; }
                s.antiClick = (b[1] & 1) == 0 ? 0 : (b[1] & 4) != 0 ? 2 : 1; s.gritShut = (b[1] & 2) != 0;
            }
            if (ch.tag == "RELS")
            {
                const auto* b = static_cast<const char*> (ch.data.getData());
                if (s.noteRelease || ch.data.getSize() != 2 || b[0] != 1 || b[1] != 1) { error = "This song's file is damaged: its NOTE RELEASE " + juce::String (s.noteRelease ? "is in it twice" : "doesn't read") + "."; return false; }
                s.noteRelease = true;
            }
            if (ch.tag == "NVOL")
            {
                const auto* b = static_cast<const char*> (ch.data.getData());
                if (haveLateLevel || ch.data.getSize() != 2 || b[0] != 1 || b[1] != 1) { error = "This song's file is damaged: its late notes' level " + juce::String (haveLateLevel ? "is in it twice" : "doesn't read") + "."; return false; }
                haveLateLevel = true;
            }
            if (ch.tag == "DLGR")
            {
                if (s.drumLabGroove || ch.data.getSize() != 1 || *static_cast<const char*> (ch.data.getData()) != 1) { error = "This song's file is damaged: its DRUM LAB's groove " + juce::String (s.drumLabGroove ? "is in it twice" : "doesn't read") + "."; return false; }
                s.drumLabGroove = true;
            }
            if (ch.tag == "NTIM")
            {
                if (haveNoteTiming || ! applyNoteTiming (ch.data, s)) { error = "This song's file is damaged: its note timing " + juce::String (haveNoteTiming ? "is in it twice" : "doesn't read") + "."; return false; }
                haveNoteTiming = true;
            }
            if (ch.tag == "DKGR")
            {
                const auto* d = static_cast<const uint8_t*> (ch.data.getData());
                const bool layoutOk = ch.data.getSize() == 3 && d[0] == 1 && (d[2] & ~1u) == 0;
                if (haveDuckGroups || ! layoutOk) { error = "This song's file is damaged: its duck groups " + juce::String (haveDuckGroups ? "are in it twice" : "don't read") + "."; return false; }
                s.mixer.duck.toGroups = d[1];
                s.mixer.duck.aligned = (d[2] & 1u) != 0;
                haveDuckGroups = true;
            }
            if (ch.tag == "GSTR")
            {
                const bool layoutOk = ch.data.getSize() >= 1 && static_cast<const uint8_t*> (ch.data.getData())[0] == 1;
                if (haveGroupStrips || ! layoutOk) { error = "This song's file is damaged: its group automation marker " + juce::String (haveGroupStrips ? "is in it twice" : "doesn't read") + "."; return false; }
                haveGroupStrips = true;
            }
            if (ch.tag == "EQAB")
            {
                if (haveEqAB || ! applyEqAB (ch.data, s)) { error = "This song's file is damaged: its EQ BYPASS / A-B settings " + juce::String (haveEqAB ? "are in it twice" : "don't read") + "."; return false; }
                haveEqAB = true;
            }
            if (ch.tag == "GREQ")
            {
                if (haveGroupEq || ! applyGroupEq (ch.data, s)) { error = "This song's file is damaged: its groups' EQ " + juce::String (haveGroupEq ? "is in it twice" : "doesn't read") + "."; return false; }
                haveGroupEq = true;
            }
            if (ch.tag == "RMEQ")
            {
                if (haveBusEq || ! applyBusEq (ch.data, s)) { error = "This song's file is damaged: its returns' and master's EQ " + juce::String (haveBusEq ? "is in it twice" : "doesn't read") + "."; return false; }
                haveBusEq = true;
            }
            if (ch.tag == "IOUT")
            {
                if (haveOut || ! applyInstrumentOut (ch.data, s)) { error = "This song's file is damaged: its instruments' OUT " + juce::String (haveOut ? "is in it twice" : "doesn't read") + "."; return false; }
                haveOut = true;
            }
            if (ch.tag == "DLAB")
            {
                if (readingKit) { error = "a DRUM LAB inside a DRUM LAB"; return false; }   // (refused before anything of it is read)
                juce::String why; if (haveKits || ! applyDrumLabs (ch.data, s, why)) { error = "This song's file is damaged: its DRUM LAB " + (haveKits ? juce::String ("is in it twice") : why.isNotEmpty() ? "doesn't read (" + why + ")" : juce::String ("doesn't read")) + "."; return false; }
                haveKits = true;
            }
            if (ch.tag == "IBNK")
            {
                if (haveIBanks || ! applyInstrumentBanks (ch.data, s)) { error = "This song's file is damaged: its instruments' modulation banks " + juce::String (haveIBanks ? "are in it twice" : "don't read") + "."; return false; }
                haveIBanks = true;
            }
            if (ch.tag == "FADE")
            {
                juce::MemoryInputStream r (ch.data, false); const auto n = s.fades();
                const bool ok = ch.data.getSize() == 9 && r.readByte() == 1 && (int64_t) (uint32_t) r.readIntBigEndian() == (int64_t) n.first && (int64_t) (uint32_t) r.readIntBigEndian() == (int64_t) n.second && n.first > 0;
                if (haveFades || ! ok) { error = "This song's file is damaged: its fades " + juce::String (haveFades ? "are in it twice" : "don't match their count") + "."; return false; }
                haveFades = true;
            }
            if (ch.tag == "RTHR")
            {
                juce::MemoryInputStream r (ch.data, false);
                const bool ok = ch.data.getSize() == 5 && r.readByte() == 1 && (int64_t) (uint32_t) r.readIntBigEndian() == (int64_t) s.reverbThrows() && s.reverbThrows() > 0;
                if (! ok) { error = "This song's file is damaged: its reverb throws don't match their count."; return false; }
                haveThrows = true;
            }
            if (ch.tag == "NMUT")
            {
                // (item 24) layout 1, then how many muted notes the song holds: it must be exactly what its blocks hold
                juce::MemoryInputStream r (ch.data, false);
                const bool ok = ch.data.getSize() == 5 && r.readByte() == 1 && (int64_t) (uint32_t) r.readIntBigEndian() == (int64_t) s.mutedNotes() && s.mutedNotes() > 0;
                if (haveMuted || ! ok) { error = "This song's file is damaged: its muted notes " + juce::String (haveMuted ? "are in it twice" : "don't match their count") + "."; return false; }
                haveMuted = true;
            }
            if (ch.tag == "MBNK")
            {
                if (haveMBank || ! applyMixerBank (ch.data, s)) { error = "This song's file is damaged: the mixer's modulation bank " + juce::String (haveMBank ? "is in it twice" : "doesn't read") + "."; return false; }
                haveMBank = true;
            }
            if (ch.tag == "HDIA") applyHostDials (ch.data, s);   // (optional: unreadable, the dials are simply not learned)
            if (ch.tag == "MCBK")
            {
                if (haveCBanks || ! applyChannelBanks (ch.data, s)) { error = "This song's file is damaged: the mixer channels' modulation banks " + juce::String (haveCBanks ? "are in it twice" : "don't read") + "."; return false; }
                haveCBanks = true;
            }
            if (ch.tag == "MNIN")
            {
                if (haveNotesIn || ! applyModNotesByInstrument (ch.data, s)) { error = "This song's file is damaged: its modulators triggered by an instrument's notes " + juce::String (haveNotesIn ? "are in it twice" : "don't read") + "."; return false; }
                haveNotesIn = true;
            }
            if (ch.tag == "BLYR")
            {
                if (s.usesLayers() || ! applyLayers (ch.data, s)) { error = "This song's file is damaged: its drum layers don't read."; return false; }
            }
            if (ch.tag == "SYST" && ! synthStartReads (ch.data)) { error = "This song's file is damaged: how its synths' notes start doesn't read."; return false; }
            if (ch.tag == "IACK")
            {
                if (haveOwnClick || ! applyInstrumentAntiClick (ch.data, s)) { error = "This song's file is damaged: its instruments' ANTI-CLICK " + juce::String (haveOwnClick ? "is in it twice" : "doesn't read") + "."; return false; }
                haveOwnClick = true;
            }
            if (ch.tag == "IMNO")
            {
                if (haveMono || ! applyMonoInstruments (ch.data, s)) { error = "This song's file is damaged: its MONO instruments " + juce::String (haveMono ? "are in it twice" : "don't read") + "."; return false; }
                haveMono = true;
            }
            if (ch.tag == "IREC")
            {
                if (haveAsRecorded || ! applyAsRecorded (ch.data, s)) { error = "This song's file is damaged: its bounced instruments " + juce::String (haveAsRecorded ? "are in it twice" : "don't read") + "."; return false; }
                haveAsRecorded = true;
            }
            if (ch.tag == "ROUT")
            {
                std::string why;
                if (! applyRouting (ch.data, s, why)) { error = juce::String ("This song's file is damaged: ") + why + "."; return false; }
            }
            if (ch.tag == "FXID")
            {
                if (! applyFxIds (ch.data, s)) { error = "This song's file is damaged: its effects' identities don't fit its mixer."; return false; }
                haveFxIds = true;
            }
        }
        for (const auto& ch : res.chunks)   // (CP15 review s5: after ROUT - the groups' sends and destinations - so the whole graph is checked)
            if (ch.tag == "RDST")
            {
                std::string why;
                if (haveRetDest || ! applyReturnDest (ch.data, s, why)) { error = juce::String ("This song's file is damaged: ") + (haveRetDest ? std::string ("its returns' routing is in it twice") : why) + "."; return false; }
                haveRetDest = true;
            }
        // (item 24) muted-note values with no NMUT: not something this version writes - they read as nothing, as any note past B-7 always did
        if (! haveMuted)
            for (auto& b : s.blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < kMaxTracks; ++t) if (b.at (l, t).muted()) b.at (l, t).note = 0;
        s.loadNote = note.toStdString();
    }
    if (! haveThrows) for (auto& b : s.blocks) for (auto& r : b.rows) for (auto& c : r) { if (c.cmd == kCmdVerb) c.cmd = c.param = 0; if (c.cmd2 == kCmdVerb) c.cmd2 = c.param2 = 0; }
    // (PF-007) a song without FADE has no fades: command 42 means nothing in it, and its E3x / EFx are what a MOD brought - kept, silent
    if (! haveFades)
    {
        for (auto& b : s.blocks) for (auto& r : b.rows) for (auto& c : r) { if (c.cmd == kCmdPtLegacy) c.cmd = c.param = 0; if (c.cmd2 == kCmdPtLegacy) c.cmd2 = c.param2 = 0; }
        s.keepProTrackerFades();
    }
    // (NEW-062 Option B) the lanes' timing: corrected when the file says so; else a song with lanes plays them as it always did (legacy),
    // and a song without any reads new lanes at the heard tick (nothing it holds can sound different)
    if (! haveAutoTiming) s.automationLegacy = s.usesLanes();
    if (! haveNoteTiming) s.noteTimingLegacy = s.usesNoteTiming();
    s.lateLevelLegacy = ! haveLateLevel && s.usesLateLevel();
    // (item 34) a DRUM LAB whose kit isn't in the file at all: damaged - never opened as an empty one
    for (int i = 0; i < kMaxInstruments; ++i)
        if (const auto& in = s.instruments[(size_t) i]; in.pluginKey == kDrumLabKey && ! in.isDrumLab()) { error = "This song's file is damaged: instrument " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " is a DRUM LAB, but its kit isn't in it."; return false; }
    // (CP18 review s3, owner decision D2 = A) the duck's timing: as the file says (DKGR); else a song with a track duck keeps its historical
    // timing (LINE UP off - it can be turned on), and one without any lines up whatever duck is added later (nothing it holds can sound different)
    if (! haveDuckGroups) s.mixer.duck.aligned = ! s.trackDuckSet();
    // (D8) a modulator's control as a target, with no MODM: not a file this version writes - damaged
    if (! haveModLinks && s.usesModLinkTargets()) { error = "This song's file is damaged: it moves a modulator's control but has no modulator links."; return false; }
    // (CP16 review s7) a group's strip as a target, with no GSTR: not a file this version writes - damaged; and a send that automation or
    // modulation can move is an edge even at zero - a file whose routing would close a circle that way is refused, never changed
    if (! haveGroupStrips && s.usesGroupStripTargets()) { error = "This song's file is damaged: it moves a group's fader, sends or balance but doesn't say so."; return false; }
    {
        std::string why;
        if (! mixroute::valid (s.mixer, &why, s.movedGroupSends())) { error = juce::String ("This song's file is damaged: ") + why + " (through a send that automation or modulation moves)."; return false; }
    }
    // (CP18 review s2, rule 1) group ducks that can't dip every path exactly once (only a hand-made file or a later version could hold them)
    // aren't called damage: the song opens with them SUSPENDED - kept, saved as they are, shown and said - and the file isn't changed
    {
        std::string notes;
        s.mixer.duck.suspended = 0;
        if (duckrules::suspendConflicts (s.mixer, s.movedTrackSends(), s.movedGroupSends(), &notes) != 0)
            s.loadNote += (s.loadNote.empty() ? "" : "\n") + notes + "\nCLICK A SUSPENDED GROUP IN THE DUCK PANEL TO TURN ITS DUCK OFF, OR CHANGE THE ROUTING AND CLICK IT AGAIN.";
    }
    if (version < 13)
    {
        // chords are #xy now (0xy is an arpeggio again): convert the old ones so they sound the same
        if (s.chordsLegacy)
        {
            if (! s.chordsSaved) s.chords = defaultChordTable();   // (the slots it gets go with the factory set)
            if (convertLegacyChords (s) >= 0) s.chordsSaved = true;
        }
        else convertChordFlags (s);
    }
    if (! haveFxIds) fxid::assignLegacy (s);   // (mixer stage 1: without ids, the legacy mapping - it plays as it always did)
    s.incompleteFile = ! complete || chunksTruncated;
    out = std::move (s);
    return true;
}

bool loadSongFile (const juce::File& file, Song& out, juce::String& error, juce::StringArray& notes)
{
    juce::MemoryBlock mb;
    if (! file.loadFileAsData (mb) || mb.getSize() == 0) { error = "Couldn't read " + file.getFileName(); return false; }

    // native format: zlib-compressed (starts 78 xx; a valid zlib header is a multiple
    // of 31). Earlier versions only looked for a gzip header (1F 8B), so a saved
    // song was misread as a module.
    const auto* b = static_cast<const uint8_t*> (mb.getData());
    const bool zlibHeader = mb.getSize() > 2 && (b[0] & 0x0F) == 8 && ((b[0] << 8) | b[1]) % 31 == 0;
    const bool gzipHeader = mb.getSize() > 2 && b[0] == 0x1F && b[1] == 0x8B;
    if (zlibHeader || gzipHeader || file.hasFileExtension ("prv"))
    {
        auto sHeld = std::make_unique<Song>(); auto& s = *sHeld;   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
        juce::String err;
        if (readSong (mb.getData(), mb.getSize(), s, err))
        {
            // (NEW-020) a cut-short file still opens with what's in it (as before), but says so - and the editor opens it as an
            // unsaved song, so a save can't replace the whole file with the part that could be read
            if (s.incompleteFile)
                notes.add ("THIS FILE ENDS EARLY (CUT OFF, OR STILL BEING COPIED OR SYNCED): WHAT COULD BE READ IS OPEN AS AN UNSAVED SONG."
                           " THE FILE ITSELF IS UNCHANGED - USE SAVE AS FOR THIS COPY, AND TRY OPENING THE FILE AGAIN LATER");
            out = std::move (s); return true;
        }
        if (file.hasFileExtension ("prv")) { error = err; return false; }
    }

    std::vector<uint8_t> bytes (b, b + mb.getSize());
    auto r = loadModule (bytes, out);
    out.chordsSaved = false;   // (a module: the global chord set)
    for (auto& w : r.warnings) notes.add (w);
    if (! r.ok) { error = r.error; return false; }
    if (out.name.empty() || out.name == "UNTITLED") out.name = file.getFileNameWithoutExtension().toStdString();
    return true;
}

bool decodeAudioFile (const juce::File& file, std::vector<float>& left, std::vector<float>& right,
                      double& rate, Instrument& meta, juce::String& error)
{
    juce::MemoryBlock mb;
    if (! file.loadFileAsData (mb)) { error = "Couldn't read " + file.getFileName(); return false; }
    left.clear(); right.clear();
    meta.clear();
    std::vector<uint8_t> bytes ((const uint8_t*) mb.getData(), (const uint8_t*) mb.getData() + mb.getSize());

    Instrument svx;
    if (load8SVX (bytes, svx, rate))
    {
        left.resize (svx.data.size());
        for (size_t i = 0; i < left.size(); ++i) left[i] = svx.data[i] / 32768.0f;
        meta = svx; meta.data.clear();
        return ! left.empty();
    }

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (reader == nullptr) { error = "Unsupported audio file: " + file.getFileName(); return false; }
    rate = reader->sampleRate;
    const auto maxLen = (juce::int64) (rate * 30.0); // 30 seconds is plenty for a tracker sample
    const int len = (int) std::min (reader->lengthInSamples, maxLen);
    if (len <= 0) { error = "The sample is empty."; return false; }
    const int chans = (int) std::max (1u, reader->numChannels);
    juce::AudioBuffer<float> buf (chans, len);
    reader->read (&buf, 0, len, 0, true, true);
    left.assign (buf.getReadPointer (0), buf.getReadPointer (0) + len);
    if (chans >= 2)
    {
        right.assign (buf.getReadPointer (1), buf.getReadPointer (1) + len);
        // a "stereo" file with identical channels is really mono
        bool same = true;
        for (int i = 0; i < len && same; ++i) same = std::abs (left[(size_t) i] - right[(size_t) i]) < 1.0e-5f;
        if (same) right.clear();
    }
    meta.name = file.getFileNameWithoutExtension().toStdString();
    meta.volume = 64;
    // (v0.77) a WAV's smpl chunk: its loop - and, for a looped (melodic) sample, its root note, so C-3 plays a C
    {
        int root = 60, ls = -1, le = -1;
        if (romReadSmpl (bytes.data(), bytes.size(), root, ls, le) && ls >= 0 && le > ls && le < len)
        {
            meta.loopStart = ls; meta.loopLength = le - ls + 1;
            if (root != 60) rate *= std::pow (2.0, (60 - root) / 12.0);
        }
    }
    return true;
}

namespace
{
    std::vector<float> resampleTo (std::vector<float> in, double ratio)
    {
        if (std::abs (ratio - 1.0) <= 1e-4) return in;
        if (ratio > 1.0)
        {
            for (int pass = 0; pass < 2; ++pass)
            {
                juce::IIRFilter f;
                f.setCoefficients (juce::IIRCoefficients::makeLowPass (ratio * kSampleRateAtC3, kSampleRateAtC3 * 0.45, 0.7071));
                f.processSamples (in.data(), (int) in.size());
            }
        }
        const int outLen = std::max (1, (int) std::floor ((double) in.size() / ratio));
        std::vector<float> res ((size_t) outLen);
        in.resize (in.size() + 8, 0.0f);
        juce::LagrangeInterpolator interp;
        interp.process (ratio, in.data(), res.data(), outLen);
        return res;
    }

    std::vector<int16_t> toInt16 (const std::vector<float>& v)
    {
        std::vector<int16_t> o (v.size());
        for (size_t i = 0; i < v.size(); ++i)
            o[i] = (int16_t) juce::jlimit (-32768, 32767, (int) std::lround (v[i] * 32767.0f));
        return o;
    }
}

bool importSample (const juce::File& file, Instrument& out, juce::String& error, bool keepRate)
{
    std::vector<float> L, R;
    double rate = 0;
    Instrument meta;
    if (! decodeAudioFile (file, L, R, rate, meta, error)) return false;
    if (L.empty() || rate <= 0) { error = "The sample is empty."; return false; }

    // resample so C-3 plays the sample at its original pitch (or keep the data as it is)
    const double ratio = keepRate ? 1.0 : rate / kSampleRateAtC3;
    L = resampleTo (std::move (L), ratio);
    if (! R.empty()) { R = resampleTo (std::move (R), ratio); R.resize (L.size(), 0.0f); }

    out.clear();
    out.name = juce::String (meta.name).toUpperCase().substring (0, 22).toStdString();
    out.volume = meta.volume;
    out.data = toInt16 (L);
    if (! R.empty()) out.dataR = toInt16 (R);
    out.rate = keepRate ? juce::jlimit (500.0, 192000.0, rate) : kAmigaC3Rate;
    out.natRate = out.rate;
    out.loopStart = (int) std::lround (meta.loopStart / ratio);
    out.loopLength = (int) std::lround (meta.loopLength / ratio);
    if (out.loopLength > 0) out.loopLength = std::min (out.loopLength, (int) out.data.size() - out.loopStart);   // (a loop to the end stays inside it)
    if (! out.isLooped()) { out.loopStart = 0; out.loopLength = 0; }
    return true;
}

namespace
{
    // collects one rendered block of every stem
    struct StemCollector : Player::StemTap
    {
        explicit StemCollector (int block) { for (auto& b : bufs) { b.setSize (2, block); b.clear(); } }
        juce::AudioBuffer<float> bufs[Player::kStems];
        int fill[Player::kStems] {};
        void begin() { for (int i = 0; i < Player::kStems; ++i) { fill[i] = 0; bufs[i].clear(); } }
        void add (int stem, const float* l, const float* r, int n) override
        {
            if (stem < 0 || stem >= Player::kStems) return;
            n = std::min (n, bufs[stem].getNumSamples() - fill[stem]);
            if (n <= 0) return;
            bufs[stem].copyFrom (0, fill[stem], l, n);
            bufs[stem].copyFrom (1, fill[stem], r, n);
            fill[stem] += n;
        }
    };
}

std::vector<bool> usedTracks (const Song& song)
{
    std::vector<bool> used ((size_t) kMaxTracks, false);
    const int nt = std::clamp (song.numTracks, 1, kMaxTracks);
    for (int pos = 0; pos < (int) song.sequence.size(); ++pos)
    {
        const auto& b = song.blocks[(size_t) song.safeBlock (song.sequence[(size_t) pos])];
        for (int ln = 0; ln < b.lines; ++ln)
            for (int t = 0; t < nt; ++t)
                if (b.at (ln, t).note != 0) used[(size_t) t] = true;
    }
    for (const auto& in : song.instruments)
        if (in.isPlugin() && ! in.isMidiOut() && in.pluginOutput >= 0 && in.pluginOutput < nt) used[(size_t) in.pluginOutput] = true;
    return used;
}

std::vector<int> usedCvOutputs (const Song& song)
{
    bool used[kCvOutputs + 1] {};
    for (const auto& in : song.instruments)
        if (in.isCvOut()) for (int o : { in.cvPitchOut, in.cvGateOut, in.cvVelOut, in.cvModOut }) if (o >= 3 && o <= kCvOutputs) used[o] = true;
    for (const auto& c : song.cvSources) if (c.kind != CvKind::Off && c.out >= 3 && c.out <= kCvOutputs) used[c.out] = true;
    std::vector<int> v;
    for (int o = 3; o <= kCvOutputs; ++o) if (used[o]) v.push_back (o);
    return v;
}

juce::File stemFolderFor (const juce::File& file)
{
    return file.getParentDirectory().getChildFile (file.getFileNameWithoutExtension() + " STEMS");
}

juce::String stemFileName (int stem, const Song* song)
{
    // (PW08, CP13 review s6) a track or group whose sound is also in a group's file says so in its name: imported together, it would double
    const bool routed = song != nullptr && mixroute::valid (song->mixer);
    auto inGroup = [] (int dest) { return dest > 0 ? " - IN GROUP " + juce::String (dest) : juce::String(); };
    if (stem < kMaxTracks) return juce::String (stem + 1).paddedLeft ('0', 2) + " TRACK " + juce::String (stem + 1) + (routed ? inGroup (song->mixer.trackDest[stem]) : juce::String()) + ".wav";
    if (stem < kMaxTracks + kReturns) return juce::String (stem + 1).paddedLeft ('0', 2) + " SEND " + juce::String::charToString ((juce::juce_wchar) ('A' + stem - kMaxTracks)) + ".wav";
    // (the master keeps its number - 19 - as before groups had stems; the groups' come after it: 20 GROUP 1 ... 27 GROUP 8 - PW08)
    if (stem < Player::kGroupStem0 + kGroups)
    {
        const int g = stem - Player::kGroupStem0;
        return juce::String (kMaxTracks + kReturns + 2 + g).paddedLeft ('0', 2) + " GROUP " + juce::String (g + 1) + (routed ? inGroup (song->mixer.group[g].dest) : juce::String()) + ".wav";
    }
    return juce::String (kMaxTracks + kReturns + 1).paddedLeft ('0', 2) + " MASTER.wav";
}

juce::String stemsGuide (const Song& song, const std::vector<int>& stems)
{
    const bool routed = mixroute::valid (song.mixer);
    auto destOf = [&] (int st)
    {
        if (! routed) return 0;
        if (st < kMaxTracks) return song.mixer.trackDest[st];
        if (st < kMaxTracks + kReturns) return song.mixer.ret[st - kMaxTracks].dest;   // (CP15 review s5: a return into a group)
        return (st >= Player::kGroupStem0 && st < Player::kGroupStem0 + kGroups) ? song.mixer.group[st - Player::kGroupStem0].dest : 0;
    };
    juce::String mix, inside;
    for (int st : stems)
    {
        if (st == Player::kStems - 1) continue;
        const int d = destOf (st);
        if (d > 0) inside << "  " << stemFileName (st, &song) << "   (its sound is in " << stemFileName (Player::kGroupStem0 + d - 1, &song) << ")\n";
        else mix << "  " << stemFileName (st, &song) << "\n";
    }
    juce::String g;
    g << "TWISTED TRACKER STEMS" << (song.name.empty() ? juce::String() : " - " + juce::String (song.name)) << "\n\n"
      << "Every file starts at the song's start and has the same length: put them all at the same point.\n\n"
      << "THE MIX - these add up to the mix going into the master:\n" << mix << "\n";
    if (inside.isNotEmpty())
        g << "ALREADY IN A GROUP'S FILE - import these OR that group, not both, or their sound doubles:\n" << inside << "\n";
    g << stemFileName (Player::kStems - 1, &song) << " is the whole song after the master's EQ, inserts and fader and the output stage:\n"
      << "on its own - not with the others.\n";
    return g;
}

std::function<bool (WavStep)>& wavFaultHook() { static std::function<bool (WavStep)> f; return f; }
juce::File wavTempFor (const juce::File& file) { return file.getSiblingFile ("." + file.getFileNameWithoutExtension() + ".rendering.wav"); }

namespace
{
// (NEW-025) one WAV being written: to its temporary, every write checked, read back before it replaces the real file
struct SafeWav
{
    juce::File target, temp;
    std::unique_ptr<juce::AudioFormatWriter> w;
    int channels = 2;
    double rate = 48000;
    juce::int64 frames = 0;
    bool ok = true;
    static bool injected (WavStep s) { auto& f = wavFaultHook(); return f && f (s); }

    bool open (const juce::File& f, double sr, int ch, int bits, juce::String& error)
    {
        target = f; temp = wavTempFor (f); channels = ch; rate = sr;
        temp.deleteFile();
        std::unique_ptr<juce::FileOutputStream> os (injected (WavStep::Open) ? nullptr : temp.createOutputStream());
        if (os == nullptr || ! os->openedOk()) { error = "COULDN'T WRITE " + temp.getFullPathName() + " (READ-ONLY OR MISSING FOLDER?)"; return false; }
        w.reset (juce::WavAudioFormat().createWriterFor (os.get(), sr, (unsigned) ch, bits, {}, 0));
        if (w == nullptr) { error = "COULDN'T CREATE THE WAV WRITER"; temp.deleteFile(); return false; }
        os.release();
        return true;
    }
    void write (const juce::AudioBuffer<float>& b, int from, int n)
    {
        if (! ok || n <= 0) return;
        ok = ! injected (WavStep::Write) && w->writeFromAudioSampleBuffer (b, from, n);
        frames += n;
    }
    void write (const float* const* chans, int n)
    {
        if (! ok || n <= 0) return;
        ok = ! injected (WavStep::Write) && w->writeFromFloatArrays (chans, channels, n);
        frames += n;
    }
    // closes the file (the header is written then) and reads it back: false = it isn't what was written
    bool finish (juce::String& error)
    {
        w.reset();
        if (! ok) { error = "WRITING " + target.getFileName() + " FAILED (DISK FULL OR REMOVED?)"; return false; }
        std::unique_ptr<juce::AudioFormatReader> r;
        if (! injected (WavStep::Verify))
            if (auto in = temp.createInputStream()) r.reset (juce::WavAudioFormat().createReaderFor (in.release(), true));
        if (r == nullptr || (int) r->numChannels != channels || r->lengthInSamples != frames || std::abs (r->sampleRate - rate) > 0.5)
        { error = target.getFileName() + " DIDN'T READ BACK AS WRITTEN (DISK FULL OR REMOVED?)"; return false; }
        return true;
    }
    bool replace (juce::String& error)
    {
        if (injected (WavStep::Replace) || ! autosave_detail::replaceAtomically (temp, target))
        { error = "COULDN'T PUT " + target.getFileName() + " IN PLACE (IN USE?)"; return false; }
        return true;
    }
    ~SafeWav() { w.reset(); temp.deleteFile(); }   // (a temporary never outlives a failure; after replace() it is gone already)
};
// every file finished and read back first, then each put in place: on any failure the existing files are as they were
bool commitAll (std::vector<std::unique_ptr<SafeWav>>& files, juce::String& error)
{
    for (auto& f : files) if (! f->finish (error)) return false;
    for (auto& f : files) if (! f->replace (error)) return false;
    return true;
}
} // namespace

juce::File newLaneFolder (const juce::File& base)
{
    const auto name = base.getFileNameWithoutExtension() + " LANES";
    auto f = base.getSiblingFile (name);
    for (int k = 2; f.exists() && k < 1000; ++k) f = base.getSiblingFile (name + " " + juce::String (k));
    return f;
}

bool renderSongToWav (const Song& song, const PaulaOptions& options, double sampleRate,
                      const juce::File& file, juce::String& error,
                      std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> pluginFactory,
                      std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)> synthFactory,
                      bool stems, juce::StringArray* leftOut, juce::StringArray* cvFiles, const RangeExport* range, const std::function<bool (double)>* progress)
{
    if (range != nullptr) stems = true;
    auto heldPlayer = std::make_unique<Player>();   // (on the heap: a Player is ~470 KB)
    Player& p = *heldPlayer;
    p.options = options;
    p.setSampleRate (sampleRate);
    p.mixer().pluginFactory = std::move (pluginFactory);
    // MIDI-out instruments play hardware: they can't be in a WAV
    p.synths().factory = [f = std::move (synthFactory), leftOut] (int i, const Instrument& in, double sr) -> std::unique_ptr<PluginSynth>
    {
        if (in.isMidiOut())
        {
            if (leftOut != nullptr) leftOut->add (juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " " + juce::String (in.name).toUpperCase());
            return nullptr;
        }
        if (in.isCvOut()) return std::make_unique<CvOutSynth>();   // (its voltages go into the CV files)
        return f ? f (i, in, sr) : nullptr;
    };
    p.synths().syncNow (song, sampleRate);
    p.synths().prepare (sampleRate, MixerEngine::kMaxBlock);
    p.synths().readyForRender (song);
    p.setSong (&song);
    p.mixer().syncEffectsNow (song.mixer);   // the song's mixer is part of the render
    if (stems) p.forceMixPath = true;         // (each track through its own strip)

    const int block = options.renderBlock (sampleRate);   // (NEW-108: as it is heard)
    juce::AudioBuffer<float> buf (2, std::max (block, MixerEngine::kMaxBlock));
    // the plug-ins' delay: found by running the mixer once, then cut off the start
    p.render (buf.getWritePointer (0), buf.getWritePointer (1), MixerEngine::kMaxBlock);
    int skip = p.latencySamples();
    p.playSong();

    // the files
    std::vector<int> stemList;
    if (stems)
    {
        const auto used = usedTracks (song);
        auto wanted = [range] (int t) { return range == nullptr || ((range->tracks >> t) & 1u) != 0; };   // (the range: its selected tracks)
        for (int t = 0; t < kMaxTracks; ++t) if (used[(size_t) t] && wanted (t)) stemList.push_back (t);
        for (int r = 0; r < kReturns; ++r) stemList.push_back (kMaxTracks + r);
        // (Production Workflow PW08, CP12 review priority 2) the groups something is routed into, each after its fader (the range: the groups
        // its selected tracks go through)
        for (int g = 0; g < kGroups; ++g)
        {
            bool fed = false;
            if (range != nullptr) { for (int t = 0; t < song.numTracks && t < kMaxTracks; ++t) fed = fed || (wanted (t) && MuteSolo::reaches (song.mixer, t, g)); }
            else
            {
                for (int t = 0; t < song.numTracks && t < kMaxTracks; ++t) fed = fed || song.mixer.trackDest[t] == g + 1;
                for (int h = 0; h < kGroups; ++h) fed = fed || song.mixer.group[h].dest == g + 1;
            }
            if (fed && mixroute::valid (song.mixer)) stemList.push_back (Player::kGroupStem0 + g);
        }
        stemList.push_back (Player::kStems - 1);
    }
    else stemList.push_back (Player::kStems - 1);
    // (NEW-025) each file written to its temporary and checked; the existing files are replaced only when all of them are good
    std::vector<std::unique_ptr<SafeWav>> writers;
    juce::File folder = range != nullptr ? range->folder : stems ? stemFolderFor (file) : file.getParentDirectory();
    if (stems && ! folder.createDirectory()) { error = "Couldn't make the folder " + folder.getFullPathName(); return false; }
    const int bits = range != nullptr ? (range->bits == 16 || range->bits == 32 ? range->bits : 24) : 24;
    for (int st : stemList)
    {
        writers.push_back (std::make_unique<SafeWav>());
        if (! writers.back()->open (stems ? folder.getChildFile (stemFileName (st, &song)) : file, sampleRate, 2, bits, error)) return false;
    }

    // CV: a 32-bit float WAV per interface output the song uses (1.0 = the interface's full scale)
    const auto cvOuts = usedCvOutputs (song);
    std::vector<std::unique_ptr<SafeWav>> cvWriters;
    juce::AudioBuffer<float> cvBuf (std::max (1, (int) cvOuts.size()), block);
    for (int o : cvOuts)
    {
        const auto f = folder.getChildFile (file.getFileNameWithoutExtension() + " CV OUT " + juce::String (o) + ".wav");
        cvWriters.push_back (std::make_unique<SafeWav>());
        if (! cvWriters.back()->open (f, sampleRate, 1, 32, error)) return false;
    }

    StemCollector tap (block);
    if (stems) p.stemTap = &tap;
    // (CP18 review s9) the range's guide says which files make the mix: checked here, sample by sample - the files in THE MIX (those not
    // inside a group's file, the master left out) added up against MASTER; and audio a plug-in broke (not a number) is never written
    std::vector<int> mixList;
    if (range != nullptr)
    {
        const bool routed = mixroute::valid (song.mixer);
        for (int st : stemList)
        {
            if (st == Player::kStems - 1) continue;
            const int d = ! routed ? 0 : st < kMaxTracks ? song.mixer.trackDest[st] : st < kMaxTracks + kReturns ? song.mixer.ret[st - kMaxTracks].dest
                        : (st >= Player::kGroupStem0 && st < Player::kGroupStem0 + kGroups) ? song.mixer.group[st - Player::kGroupStem0].dest : 0;
            if (d == 0) mixList.push_back (st);
        }
    }
    float mixDiff = 0.0f, masterPeak = 0.0f;
    bool broken = false;
    std::vector<float> stemPeak (stemList.size(), 0.0f);   // (each file's loudest, after the plug-ins' delay)
    auto renderBlock = [&]
    {
        tap.begin();
        cvBuf.clear();
        for (size_t k = 0; k < cvOuts.size(); ++k) p.cv.out[cvOuts[k] - 1] = cvBuf.getWritePointer ((int) k);
        p.render (buf.getWritePointer (0), buf.getWritePointer (1), block);
        for (auto& o : p.cv.out) o = nullptr;
        // (the first `skip` samples are the plug-ins' delay)
        const int from = std::min (skip, block);
        skip -= from;
        float peak = 0;
        for (size_t k = 0; k < stemList.size(); ++k)
        {
            const auto& b = stems ? tap.bufs[stemList[k]] : buf;
            if (from < block) { writers[k]->write (b, from, block - from); stemPeak[k] = std::max (stemPeak[k], b.getMagnitude (from, block - from)); }
            peak = std::max (peak, b.getMagnitude (0, block));
        }
        for (size_t k = 0; k < cvOuts.size(); ++k)
            if (from < block) { const float* src = cvBuf.getReadPointer ((int) k) + from; cvWriters[k]->write (&src, block - from); }
        if (range != nullptr && from < block)
        {
            const auto& mb = tap.bufs[Player::kStems - 1];
            for (int c = 0; c < 2; ++c)
                for (int i = from; i < block; ++i)
                {
                    float sum = 0.0f;
                    for (int st : mixList) sum += tap.bufs[st].getSample (c, i);
                    const float mv = mb.getSample (c, i);
                    if (! std::isfinite (mv) || ! std::isfinite (sum)) { broken = true; continue; }
                    mixDiff = std::max (mixDiff, std::abs (sum - mv));
                    masterPeak = std::max (masterPeak, std::abs (mv));
                }
        }
        return peak;
    };

    const auto maxSamples = (juce::int64) (sampleRate * 60.0 * 20.0); // stop after 20 minutes
    juce::int64 done = 0;
    // (CP17 review s9) the range's progress: the lines (90 %), then the tail; false cancels - nothing is written (the temporaries go)
    // (PW-WP3) a whole song's: against one pass of it, worked out from its timing
    const double expected = range != nullptr ? range->expectedSamples : progress != nullptr ? std::max (1.0, songTimeline (song).total * sampleRate) : 1.0;
    auto goOn = [&] (double f) { return progress != nullptr ? (*progress) (std::clamp (f, 0.0, 1.0)) : range == nullptr || ! range->progress || range->progress (std::clamp (f, 0.0, 1.0)); };
    auto cancelled = [&]   // (the temporaries go, then the range's new folder if nothing else is in it - also when the app quits mid-render)
    {
        p.stemTap = nullptr;
        writers.clear();
        if (folder.isDirectory() && folder.getNumberOfChildFiles (juce::File::findFilesAndDirectories, "*") == 0) folder.deleteFile();
        error = "CANCELLED";
        return false;
    };
    while (p.songWraps.load() == 0 && p.isPlaying() && done < maxSamples)
    {
        renderBlock();
        done += block;
        if ((range != nullptr || progress != nullptr) && ! goOn (0.9 * std::min (1.0, (double) done / std::max (1.0, expected)))) return cancelled();
    }
    // the tail: until everything has been quiet (below -90 dB) for a second, at most 20 s
    p.stop();
    const float quiet = std::pow (10.0f, -90.0f / 20.0f);
    juce::int64 tail = 0, silent = 0;
    while (silent < (juce::int64) sampleRate && tail < (juce::int64) (sampleRate * 20.0))
    {
        silent = renderBlock() < quiet ? silent + block : 0;
        tail += block;
        if ((range != nullptr || progress != nullptr) && ! goOn (0.9 + 0.1 * std::max ((double) silent / sampleRate, (double) tail / (sampleRate * 20.0)))) return cancelled();
    }
    p.stemTap = nullptr;
    if (broken) { cancelled(); error = "BROKEN AUDIO (NOT A NUMBER) - A PLUG-IN FAILED WHILE IT PLAYED; NOTHING WRITTEN"; return false; }   // (CP18 review s7)
    for (auto& c : cvWriters) writers.push_back (std::move (c));
    if (! commitAll (writers, error)) return false;
    // (PW08, CP13 review s6) with a group's file among them: a guide to which files make the mix and which are already inside a group
    if (range != nullptr)
    {
        // (CP17 review s9) the range's guide, always: where the files start and which of them make the mix
        // what acts on the sum, from the settings (the check above says whether it changed anything)
        juce::StringArray acts;
        const auto& ms = song.mixer.master;
        if (ms.eq.heard()) acts.add ("the master's EQ");
        for (int k = 0; k < kChannelInserts; ++k)
            if (ms.inserts[k].type != FxType::None) acts.add ("the master's " + (ms.inserts[k].type == FxType::Plugin ? juce::String (ms.inserts[k].pluginName) : juce::String (fxName (ms.inserts[k].type))));
        if (ms.volumeDb != 0.0f) acts.add ("the master's fader (" + juce::String (ms.volumeDb, 1) + " dB)");
        if (options.model != PaulaOptions::Model::Clean || options.isAkai()) acts.add ("the output model (" + juce::String (options.isAkai() ? "AKAI" : "AMIGA") + " filters)");
        if (masterPeak > 0.9f) acts.add ("the safety limiter (the master reached " + juce::String (20.0 * std::log10 (masterPeak), 1) + " dBFS)");
        range->exact = mixDiff <= 1.0e-4f;
        range->mixDiff = mixDiff;
        range->masterActs = acts.joinIntoString (", ");
        juce::String check;
        if (range->exact)
            check << "CHECKED WHILE IT RENDERED - EXACT: the files under THE MIX, added together, are MASTER sample for sample (largest difference "
                  << juce::String (mixDiff, 7) << ", under 1/10000 of full scale).\n\n";
        else
            check << "CHECKED WHILE IT RENDERED - MASTER IS THE MIX: added together, the files under THE MIX are the mix going INTO the master; MASTER differs from their sum by up to "
                  << juce::String (20.0 * std::log10 (std::max (1.0e-9f, mixDiff)), 1) << " dBFS because "
                  << (acts.isEmpty() ? juce::String ("of the output stage's soft clipping") : acts.joinIntoString (", ")) << " act" << (acts.size() == 1 ? "s" : "")
                  << " on the sum (not a straight sum - shared or nonlinear processing). Use MASTER for the finished mix, the others as parts.\n\n";
        juce::String warn;
        if (! range->incomplete.isEmpty())
            warn << "WARNING - INCOMPLETE: " << range->incomplete.joinIntoString (", ") << " COULDN'T BE LOADED FOR THIS RENDER. THESE FILES ARE NOT THE SONG'S SOUND.\n\n";
        // (CP18 review s7) a track that has notes in the range but whose file came out silent: muted - or a plug-in or instrument that didn't play
        range->silentLanes.clear();
        for (size_t k = 0; k < stemList.size(); ++k)
            if (stemList[k] < kMaxTracks && stemPeak[k] < 1.0e-5f) range->silentLanes.add (stemFileName (stemList[k], &song).upToLastOccurrenceOf (".", false, false));
        if (! range->silentLanes.isEmpty())
            warn << "CHECK: " << range->silentLanes.joinIntoString (", ") << " HAS NOTES IN THE RANGE BUT CAME OUT SILENT - MUTED, OR A PLUG-IN OR INSTRUMENT THAT DIDN'T PLAY.\n\n";
        const auto g = warn + range->guideHeader + "\n" + check + stemsGuide (song, stemList).replace ("TWISTED TRACKER STEMS", "TWISTED TRACKER LANES").replace ("at the song's start", "at the range's first line");
        if (! folder.getChildFile ("00 LANES GUIDE.txt").replaceWithText (g)) { error = "The files were written, but their guide (00 LANES GUIDE.txt) couldn't be"; return false; }
    }
    else if (stems && std::any_of (stemList.begin(), stemList.end(), [] (int st) { return st >= Player::kGroupStem0 && st < Player::kGroupStem0 + kGroups; }))
        if (! folder.getChildFile ("00 STEMS GUIDE.txt").replaceWithText (stemsGuide (song, stemList)))
        { error = "The stems were written, but their guide (00 STEMS GUIDE.txt) couldn't be"; return false; }
    if (cvFiles != nullptr)
        for (int o : cvOuts) cvFiles->add (file.getFileNameWithoutExtension() + " CV OUT " + juce::String (o) + ".wav");
    return true;
}
bool writeBounceWavs (const std::vector<std::pair<juce::File, const BounceResult*>>& list, double rate, juce::String& error)
{
    std::vector<std::unique_ptr<SafeWav>> files;
    for (const auto& [f, r] : list)
    {
        files.push_back (std::make_unique<SafeWav>()); if (! files.back()->open (f, rate, 2, 24, error)) return false;
        const float* c[2] = { r->left.data(), r->right.data() }; files.back()->write (c, (int) std::min (r->left.size(), r->right.size()));
    }
    return commitAll (files, error);
}
bool writeInstrumentWav (const Instrument& in, const juce::File& f, juce::String& error)
{
    if (! in.hasData()) { error = "No sample"; return false; }
    const int chans = in.isStereo() ? 2 : 1;
    const double rate = juce::jlimit (1000.0, 192000.0, in.rate > 0 ? in.rate : kSampleRateAtC3);
    SafeWav out;   // (NEW-025: the existing file stays as it was if this fails)
    if (! out.open (f, rate, chans, 16, error)) return false;
    juce::AudioBuffer<float> buf (chans, (int) in.data.size());
    for (int k = 0; k < (int) in.data.size(); ++k)
    {
        buf.setSample (0, k, in.data[(size_t) k] / 32768.0f);
        if (chans == 2) buf.setSample (1, k, in.dataR[(size_t) k] / 32768.0f);
    }
    out.write (buf, 0, buf.getNumSamples());
    return out.finish (error) && out.replace (error);
}
} // namespace prv
