// Paula's Revenge - (PW-WP3) see ProjectAssets.h
#include "ProjectAssets.h"
#include "../engine/BuiltinSynths.h"
#include "../engine/HelixSynth.h"
#include <mutex>
#include <set>

namespace prv
{
static const char* prefixOf (AssetNeed::Kind k) { return k == AssetNeed::Kind::Wavetable ? "path:" : k == AssetNeed::Kind::Cycles ? "dir:" : "break:"; }
juce::File AssetNeed::path() const { const auto p = id.fromFirstOccurrenceOf (":", false, false); return juce::File::isAbsolutePath (p) ? juce::File (p) : juce::File(); }
juce::String AssetNeed::name() const { return id.replaceCharacter ('\\', '/').fromLastOccurrenceOf ("/", false, false); }
AssetNeed::Kind AssetNeed::kindOf (const juce::String& id) { return id.startsWith ("dir:") ? Kind::Cycles : id.startsWith ("break:") ? Kind::Break : Kind::Wavetable; }
juce::String kindFolder (AssetNeed::Kind k) { return k == AssetNeed::Kind::Break ? "Assets/Breaks" : "Assets/Wavetables"; }

// ---------------------------------------------------------------------------- CHOPPAGE's settings
// (JUCE's XML-in-a-block: a magic number, a length, the XML as UTF-8, a zero; the session is the "text" of its SESSION: "path <file>" lines)
namespace
{
    constexpr uint32_t kXmlMagic = 0x21324356;
    std::unique_ptr<juce::XmlElement> openChoppage (const std::vector<uint8_t>& st, juce::XmlElement*& session)
    {
        session = nullptr;
        if (st.size() < 9 || juce::ByteOrder::littleEndianInt (st.data()) != kXmlMagic) return nullptr;
        const auto n = (int) std::min<size_t> (juce::ByteOrder::littleEndianInt (st.data() + 4), st.size() - 8);
        auto xml = juce::parseXML (juce::String::fromUTF8 (reinterpret_cast<const char*> (st.data()) + 8, n));
        if (xml == nullptr || ! xml->hasTagName ("CHOPPAGE")) return nullptr;
        session = xml->getChildByName ("SESSION");
        return session != nullptr ? std::move (xml) : nullptr;
    }
    // each slot's "path" line, unless the slot is CHOPPAGE's own demo break; fn: the new path
    bool eachPath (juce::String& text, const std::function<juce::String (const juce::String&)>& fn)
    {
        auto lines = juce::StringArray::fromLines (text);
        bool demo = false, inSlot = false, changed = false;
        for (auto& l : lines)
        {
            if (l.startsWith ("[slot ")) { inSlot = true; demo = false; }
            else if (inSlot && l.startsWith ("demo ")) demo = l.substring (5).trim() == "1";
            else if (inSlot && ! demo && l.startsWith ("path ") && l.length() > 5) { const auto p = l.substring (5), q = fn (p); if (q != p) { l = "path " + q; changed = true; } }
        }
        if (changed) text = lines.joinIntoString ("\n");
        return changed;
    }
}
std::vector<juce::String> choppageBreaks (const std::vector<uint8_t>& st)
{
    std::vector<juce::String> out;
    juce::XmlElement* s = nullptr;
    if (auto xml = openChoppage (st, s)) { auto t = s->getStringAttribute ("text"); eachPath (t, [&] (const juce::String& p) { out.push_back (p); return p; }); }
    return out;
}
std::vector<uint8_t> choppagePaths (const std::vector<uint8_t>& st, bool toPlay)
{
    juce::XmlElement* s = nullptr;
    auto xml = openChoppage (st, s);
    if (xml == nullptr) return st;
    auto t = s->getStringAttribute ("text");
    if (! eachPath (t, [toPlay] (const juce::String& p) { return toPlay ? assetPathFor ("break:" + p, p) : assetPathInSong ("break:", p); })) return st;
    s->setAttribute ("text", t);
    juce::MemoryOutputStream o;
    o.writeInt ((int) kXmlMagic); o.writeInt (0);
    xml->writeTo (o, juce::XmlElement::TextFormat().singleLine());
    o.writeByte (0);
    std::vector<uint8_t> r (static_cast<const uint8_t*> (o.getData()), static_cast<const uint8_t*> (o.getData()) + o.getDataSize());
    const auto len = juce::ByteOrder::swapIfBigEndian ((uint32_t) (r.size() - 9));
    std::memcpy (r.data() + 4, &len, 4);
    return r;
}

// ---------------------------------------------------------------------------- what a song needs
std::vector<AssetNeed> assetsNeeded (const Song& song)
{
    std::vector<AssetNeed> out;
    auto add = [&out] (AssetNeed::Kind k, const juce::String& id, const juce::String& who)
    {
        for (auto& n : out) if (n.id == id) { if (! n.usedBy.contains (who)) n.usedBy << " + " << who; return; }
        out.push_back ({ k, id, who });
    };
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        const auto& in = song.instruments[(size_t) i];
        if (! in.isPlugin()) continue;
        const juce::String who = juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " " + juce::String (in.name).toUpperCase();
        if (in.pluginKey == kHelixKey)
            for (int o = 0; o < 2; ++o)
            {
                const juce::String id = juce::String::fromUTF8 (builtinText (in, o == 0 ? kHelixTableA : kHelixTableB).c_str());
                if (id.startsWith ("path:") || id.startsWith ("dir:")) add (AssetNeed::kindOf (id), id, who + (o == 0 ? ", OSC A" : ", OSC B"));
            }
        else if (in.pluginKey == kChoppageInstrument)
            for (const auto& p : choppageBreaks (in.pluginState)) add (AssetNeed::Kind::Break, "break:" + p, who);
    }
    return out;
}

bool describeAsset (const juce::File& f, AssetNeed::Kind kind, Asset& a, const StopFn& stop)
{
    a.parts.clear(); a.bytes = 0; a.sha = {};
    if (kind != AssetNeed::Kind::Cycles)
    {
        if (filesafe::look (f) != filesafe::Seen::File || f.getSize() <= 0) return false;
        a.sha = sha256Of (f, stop); a.bytes = f.getSize();
        return a.sha.isNotEmpty();
    }
    if (! f.isDirectory()) return false;
    // (the WAVs HELIX reads as its frames, in its order: by file name, letter by letter)
    juce::Array<juce::File> files;
    for (const auto& c : f.findChildFiles (juce::File::findFiles, false)) if (c.hasFileExtension ("wav") && ! c.getFileName().startsWith ("._")) files.add (c);
    if (files.isEmpty() || files.size() > 4096) return false;
    std::sort (files.begin(), files.end(), [] (const juce::File& x, const juce::File& y) { return x.getFileName().toStdString() < y.getFileName().toStdString(); });
    Sha256 all;
    for (const auto& c : files)
    {
        Asset::Part p { c.getFileName(), sha256Of (c, stop), c.getSize() };
        if (p.sha.isEmpty()) return false;
        const auto line = (p.name + "\n" + p.sha + "\n").toStdString();
        all.add (line.data(), line.size());
        a.bytes += p.bytes;
        a.parts.push_back (p);
    }
    a.sha = all.hex();
    return true;
}

std::vector<AssetReport> findAssets (const Song& song, const juce::File& folder, const std::vector<Asset>& known, const StopFn& stop)
{
    std::vector<AssetReport> out;
    for (const auto& n : assetsNeeded (song))
    {
        AssetReport r;
        r.need = n;
        const Asset* k = nullptr;
        for (const auto& a : known) if (a.id == n.id) k = &a;
        const auto original = n.path();
        Asset seen;
        const bool there = original != juce::File() && describeAsset (original, n.kind, seen, stop);
        if (k != nullptr && folder != juce::File())
        {
            r.asset = *k;
            Asset own;
            const auto local = filesafe::unsafeName (k->file).isEmpty() ? folder.getChildFile (k->file) : juce::File();
            const bool ownOk = local.isAChildOf (folder) && describeAsset (local, n.kind, own, stop) && own.sha == k->sha;
            if (ownOk)
            {
                r.local = local;
                const bool changed = there && ! k->replaced && seen.sha != k->sha;
                r.state = changed ? AssetReport::State::ChangedOutside : AssetReport::State::Ready;
                if (changed) r.note = "THE FILE IT CAME FROM HAS CHANGED SINCE: THE PROJECT PLAYS ITS OWN COPY";
            }
            else if (there && seen.sha == k->sha) { r.local = original; r.state = AssetReport::State::Ready; r.note = "THE PROJECT'S COPY IS MISSING OR DAMAGED: THE ORIGINAL IS THE SAME AND IS USED"; }
            else
            {
                r.state = local.exists() ? AssetReport::State::Damaged : AssetReport::State::Missing;
                r.note = there ? juce::String ("A FILE WITH ITS NAME IS THERE, BUT IT IS A DIFFERENT ONE") : r.state == AssetReport::State::Damaged ? juce::String ("THE PROJECT'S COPY IS DAMAGED") : "NOT FOUND";
            }
        }
        else if (there) { r.asset = seen; r.asset.id = n.id; r.local = original; r.state = AssetReport::State::Ready; }
        else { r.state = AssetReport::State::Missing; r.note = "NOT FOUND: WAS " + n.id.fromFirstOccurrenceOf (":", false, false); }
        out.push_back (std::move (r));
    }
    return out;
}

bool collectAsset (const AssetNeed& n, const juce::File& from, const juce::File& folder, Asset& out, juce::String& why, const StopFn& stop)
{
    Asset a;
    if (! describeAsset (from, n.kind, a, stop)) { why = stop && stop() ? juce::String ("STOPPED") : "COULDN'T READ " + from.getFileName(); return false; }
    const auto dir = folder.getChildFile (kindFolder (n.kind));
    if (! dir.createDirectory()) { why = "COULDN'T MAKE " + dir.getFullPathName(); return false; }
    auto base = juce::File::createLegalFileName (from.getFileName());
    if (filesafe::unsafeName (base).isNotEmpty()) base = n.kind == AssetNeed::Kind::Cycles ? juce::String ("Cycles") : juce::String ("Sound.wav");
    auto to = dir.getChildFile (base);
    for (int tries = 0; to.exists(); ++tries)
    {
        Asset there;
        if (describeAsset (to, n.kind, there, stop) && there.sha == a.sha) break;   // (these very contents are there already)
        const auto tag = " (" + a.sha.substring (0, 8) + (tries > 0 ? " " + juce::String (tries + 1) : juce::String()) + ")";
        to = n.kind == AssetNeed::Kind::Cycles ? dir.getChildFile (base + tag) : dir.getChildFile (juce::File (dir.getChildFile (base)).getFileNameWithoutExtension() + tag + from.getFileExtension());
    }
    if (! to.exists())
    {
        if (n.kind != AssetNeed::Kind::Cycles) { juce::String h; if (! filesafe::copyNew (from, to, why, stop, &h)) return false; if (h != a.sha) { to.deleteFile(); why = from.getFileName() + " CHANGED WHILE IT WAS COPIED"; return false; } }
        else
        {
            const auto tmp = dir.getChildFile ("." + to.getFileName() + ".copying");
            tmp.deleteRecursively();
            if (! tmp.createDirectory()) { why = "COULDN'T MAKE " + tmp.getFullPathName(); return false; }
            for (const auto& p : a.parts)
            {
                juce::String h;
                if (! filesafe::copyNew (from.getChildFile (p.name), tmp.getChildFile (p.name), why, stop, &h) || h != p.sha) { tmp.deleteRecursively(); if (why.isEmpty()) why = p.name + " CHANGED WHILE IT WAS COPIED"; return false; }
            }
            if (! filesafe::putNew (tmp, to)) { tmp.deleteRecursively(); why = "COULDN'T PUT " + to.getFileName() + " IN PLACE"; return false; }
        }
    }
    out = a;
    out.id = n.id;
    out.file = filesafe::relativePath (to, folder);
    return true;
}

// ---------------------------------------------------------------------------- the look-up
namespace
{
    struct Lookup { std::mutex m; AssetMap map; std::map<std::string, std::string> back; };
    Lookup& lookup() { static Lookup l; return l; }
    const char* const kNotFound = " (not found)";
}
void setAssetMap (const AssetMap& a)
{
    std::map<std::string, std::string> helix;
    for (const auto& [id, path] : a.use) if (id.rfind ("break:", 0) != 0) helix[id] = id.substr (0, id.find (':') + 1) + path;
    for (const auto& id : a.missing) if (id.rfind ("break:", 0) != 0) helix[id] = id + kNotFound;   // (it says it can't read it; it never plays another)
    {
        auto& l = lookup();
        std::lock_guard<std::mutex> g (l.m);
        l.map = a;
        l.back.clear();
        for (const auto& [id, path] : a.use) l.back[id.substr (0, id.find (':') + 1) + path] = id;
    }
    setHelixTableMap (std::move (helix));
}
juce::String assetPathFor (const juce::String& id, const juce::String& path)
{
    auto& l = lookup();
    std::lock_guard<std::mutex> g (l.m);
    if (const auto it = l.map.use.find (id.toStdString()); it != l.map.use.end()) return juce::String::fromUTF8 (it->second.c_str());
    for (const auto& m : l.map.missing) if (m == id.toStdString()) return path + kNotFound;   // (CHOPPAGE would look for the same name in its folder: it must not find one)
    return path;
}
juce::String assetPathInSong (const juce::String& prefix, const juce::String& path)
{
    auto& l = lookup();
    std::lock_guard<std::mutex> g (l.m);
    if (const auto it = l.back.find ((prefix + path).toStdString()); it != l.back.end()) return juce::String::fromUTF8 (it->second.c_str()).fromFirstOccurrenceOf (":", false, false);
    if (path.endsWith (kNotFound)) { const auto p = path.dropLastCharacters ((int) std::strlen (kNotFound)); for (const auto& m : l.map.missing) if (juce::String::fromUTF8 (m.c_str()) == prefix + p) return p; }
    return path;
}
} // namespace prv
