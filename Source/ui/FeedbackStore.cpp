// Twisted Tracker - (Production Workflow item 45) BUGS & REQUESTS: entries, images, export (FeedbackStore.h)
#include "FeedbackStore.h"

namespace prv::ui::feedback
{
namespace
{
    const char* const kKinds[] = { "BUG", "FEATURE", "GUI" };
    const juce::String kSessionStart = "=== SESSION ";
    const juce::String kDash = juce::String::fromUTF8 (" \xe2\x80\x94 ");   // " — "

    bool isSession (const juce::String& l) { return l.startsWith (kSessionStart); }

    // "BUG 012 — Mixer" (or with " - "): kind, number and title; false for anything else
    bool heading (const juce::String& l, juce::String& kind, int& number, juce::String& title)
    {
        for (const char* k : kKinds)
        {
            const juce::String pre = juce::String (k) + " ";
            if (! l.startsWith (pre)) continue;
            auto rest = l.substring (pre.length());
            int digits = 0;
            while (digits < rest.length() && juce::CharacterFunctions::isDigit (rest[digits])) ++digits;
            if (digits == 0 || digits > 6) return false;
            const auto after = rest.substring (digits);
            juce::String t;
            if (after.startsWith (kDash)) t = after.substring (kDash.length());
            else if (after.startsWith (" - ")) t = after.substring (3);
            else if (after.trimEnd() == kDash.trimEnd() || after.trimEnd() == " -" || after.isEmpty()) t = {};
            else return false;
            kind = k; number = rest.substring (0, digits).getIntValue(); title = t.trim();
            return true;
        }
        return false;
    }

    juce::String sessionKeyOf (const juce::String& line)
    {
        // (the line without its date: what decides whether a new entry needs a new one)
        const auto body = line.fromFirstOccurrenceOf (kSessionStart, false, false);
        return body.fromFirstOccurrenceOf ("  -  ", false, false).upToLastOccurrenceOf (" ===", false, false);
    }

    juce::String titleWords (const juce::String& title)
    {
        juce::String out;
        bool gap = false;
        for (auto c : title)
        {
            if (juce::CharacterFunctions::isLetterOrDigit (c) && c < 128) { if (gap && out.isNotEmpty()) out << "_"; out << juce::String::charToString (c); gap = false; }
            else gap = true;
            if (out.length() >= 28) break;
        }
        return out;
    }

    // the image's size from its header, before anything is decoded (a small file can claim an enormous picture)
    bool headerSize (const juce::MemoryBlock& d, juce::String& kind, int& w, int& h)
    {
        const auto* b = static_cast<const uint8_t*> (d.getData());
        const size_t n = d.getSize();
        auto be32 = [b] (size_t i) { return (int) (((uint32_t) b[i] << 24) | ((uint32_t) b[i + 1] << 16) | ((uint32_t) b[i + 2] << 8) | b[i + 3]); };
        if (n >= 24 && b[0] == 0x89 && b[1] == 'P' && b[2] == 'N' && b[3] == 'G' && std::memcmp (b + 12, "IHDR", 4) == 0)
        { kind = "png"; w = be32 (16); h = be32 (20); return true; }
        if (n >= 12 && std::memcmp (b, "RIFF", 4) == 0 && std::memcmp (b + 8, "WEBP", 4) == 0) { kind = "webp"; return false; }
        if (n >= 4 && b[0] == 0xFF && b[1] == 0xD8)
        {
            kind = "jpg";
            size_t i = 2;
            while (i + 9 < n)
            {
                if (b[i] != 0xFF) { ++i; continue; }
                const uint8_t m = b[i + 1];
                if (m == 0xFF) { ++i; continue; }
                if (m == 0xD8 || m == 0x01 || (m >= 0xD0 && m <= 0xD7)) { i += 2; continue; }
                const size_t len = ((size_t) b[i + 2] << 8) | b[i + 3];
                if ((m >= 0xC0 && m <= 0xCF) && m != 0xC4 && m != 0xC8 && m != 0xCC)
                { h = (b[i + 5] << 8) | b[i + 6]; w = (b[i + 7] << 8) | b[i + 8]; return true; }
                if (len < 2) return false;
                i += 2 + len;
            }
            return false;
        }
        return false;
    }

    int nextImageIndex (const juce::File& folder, const juce::String& id)
    {
        int best = 0;
        for (const auto& dir : { folder, folder.getChildFile ("Removed") })
            for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, id + "_*"))
                best = std::max (best, f.getFileNameWithoutExtension().fromLastOccurrenceOf ("_", false, false).getIntValue());
        return best + 1;
    }

    struct Thumb { juce::String key; juce::Image img; };
    std::vector<Thumb>& thumbs() { static std::vector<Thumb> t; return t; }
} // namespace

std::vector<Entry> parse (const juce::String& text)
{
    std::vector<Entry> out;
    const auto lines = juce::StringArray::fromLines (text);
    juce::String session;
    for (int i = 0; i < lines.size(); ++i)
    {
        const auto& l = lines[i];
        if (isSession (l)) { session = l; if (! out.empty() && out.back().lastLine >= i) out.back().lastLine = i - 1; continue; }
        Entry e;
        if (heading (l, e.kind, e.number, e.title))
        {
            if (! out.empty() && out.back().lastLine >= i) out.back().lastLine = i - 1;
            e.session = session; e.firstLine = e.lastLine = i;
            for (int k = i + 1; k < lines.size(); ++k)
            {
                juce::String kk, tt; int nn = 0;
                if (isSession (lines[k]) || heading (lines[k], kk, nn, tt)) break;
                e.lastLine = k;
                const auto t = lines[k].trim();
                if (t.startsWith ("SEVERITY:")) e.severity = t.fromFirstOccurrenceOf (":", false, false).trim();
                if (t.startsWith ("IMAGE:")) { const auto f = t.fromFirstOccurrenceOf (":", false, false).trim(); if (f.isNotEmpty()) e.images.add (f.upToFirstOccurrenceOf (" ", false, false)); }
            }
            out.push_back (e);
        }
    }
    return out;
}

int nextNumber (const juce::String& text)
{
    int n = 0;
    for (const auto& e : parse (text)) n = std::max (n, e.number);
    return n + 1;
}

const Entry* entryAtLine (const std::vector<Entry>& es, int line)
{
    for (const auto& e : es) if (line >= e.firstLine && line <= e.lastLine) return &e;
    return nullptr;
}

juce::String sessionLine (const Session& s)
{
    return kSessionStart + s.when + "  -  " + s.build + "  -  " + s.platform + "  -  skin " + s.skin + "  -  song \"" + s.song + "\" ===";
}

juce::String newEntryText (const juce::String& existing, const juce::String& kind, int number, const Session& s)
{
    juce::String lastSession;
    for (const auto& l : juce::StringArray::fromLines (existing)) if (isSession (l)) lastSession = l;
    const auto line = sessionLine (s);
    juce::String t;
    if (existing.isNotEmpty()) t << (existing.endsWithChar ('\n') ? "\n" : "\n\n");
    if (lastSession.isEmpty() || sessionKeyOf (lastSession) != sessionKeyOf (line)) t << line << "\n\n";
    t << kind << " " << juce::String (number).paddedLeft ('0', 3) << kDash << "\n";
    t << "SEVERITY: \n";
    if (kind == "BUG") t << "WHAT HAPPENED: \nSTEPS TO MAKE IT HAPPEN: \nEXPECTED: \nACTUAL: \n";
    else t << "DESCRIPTION: \n";
    return t;
}

juce::File imagesFolder (const juce::File& notebook) { return notebook.getParentDirectory().getChildFile ("Feedback Images"); }

Added addImageData (const juce::File& notebook, const juce::MemoryBlock& data, const juce::String& extHint, const Entry& e)
{
    Added a;
    juce::ignoreUnused (extHint);
    if ((int64_t) data.getSize() > kMaxBytes) { a.why = "THE IMAGE IS OVER " + juce::String (kMaxBytes / (1024 * 1024)) + " MB"; return a; }
    juce::String kind; int w = 0, h = 0;
    if (! headerSize (data, kind, w, h))
    {
        a.why = kind == "webp" ? "WEBP CAN'T BE READ ON THIS COMPUTER: SAVE IT AS PNG OR JPEG" : kind == "jpg" ? "THE JPEG IS DAMAGED (ITS SIZE CAN'T BE READ)" : "NOT A PNG OR JPEG IMAGE";
        return a;
    }
    if (w <= 0 || h <= 0 || w > kMaxSide || h > kMaxSide) { a.why = "THE IMAGE IS " + juce::String (w) + " x " + juce::String (h) + " - AT MOST " + juce::String (kMaxSide) + " A SIDE"; return a; }
    juce::MemoryInputStream in (data, false);
    const auto img = juce::ImageFileFormat::loadFrom (in);
    if (! img.isValid() || img.getWidth() != w || img.getHeight() != h) { a.why = "THE IMAGE IS DAMAGED (IT DOESN'T DECODE)"; return a; }
    const auto folder = imagesFolder (notebook);
    if (! folder.createDirectory()) { a.why = "COULDN'T MAKE " + folder.getFullPathName(); return a; }
    const auto name = e.id() + "_" + juce::String (nextImageIndex (folder, e.id())) + "." + kind;
    const auto f = folder.getChildFile (name);
    if (! f.replaceWithData (data.getData(), data.getSize())) { a.why = "COULDN'T WRITE " + f.getFullPathName(); return a; }
    a.ok = true; a.stored = name; a.width = w; a.height = h;
    return a;
}

Added addImageFile (const juce::File& notebook, const juce::File& source, const Entry& e)
{
    Added a;
    if (! source.existsAsFile()) { a.why = "NO SUCH FILE"; return a; }
    if (source.getSize() > kMaxBytes) { a.why = "THE IMAGE IS OVER " + juce::String (kMaxBytes / (1024 * 1024)) + " MB"; return a; }
    juce::MemoryBlock d;
    if (! source.loadFileAsData (d)) { a.why = "COULDN'T READ " + source.getFileName(); return a; }
    return addImageData (notebook, d, source.getFileExtension(), e);
}

bool retireImage (const juce::File& notebook, const juce::String& stored)
{
    const auto folder = imagesFolder (notebook);
    const auto f = folder.getChildFile (stored);
    for (auto& t : thumbs()) if (t.key.startsWith (stored + "|")) t.img = {};
    if (! f.existsAsFile()) return true;   // (already gone: the reference alone was left)
    const auto removed = folder.getChildFile ("Removed");
    removed.createDirectory();
    return f.moveFileTo (removed.getNonexistentChildFile (f.getFileNameWithoutExtension(), f.getFileExtension(), false));
}

juce::Image thumbnail (const juce::File& notebook, const juce::String& stored, int maxSide)
{
    const juce::String key = stored + "|" + juce::String (maxSide);
    auto& c = thumbs();
    for (size_t i = 0; i < c.size(); ++i)
        if (c[i].key == key && c[i].img.isValid()) { auto t = c[i]; c.erase (c.begin() + (std::ptrdiff_t) i); c.push_back (t); return t.img; }   // (most recent last)
    const auto f = imagesFolder (notebook).getChildFile (stored);
    if (! f.existsAsFile() || f.getSize() > kMaxBytes) return {};
    juce::MemoryBlock d;
    if (! f.loadFileAsData (d)) return {};
    juce::String kind; int w = 0, h = 0;
    if (! headerSize (d, kind, w, h) || w <= 0 || h <= 0 || w > kMaxSide || h > kMaxSide) return {};
    juce::MemoryInputStream in (d, false);
    auto img = juce::ImageFileFormat::loadFrom (in);
    if (! img.isValid()) return {};
    const float k = std::min (1.0f, (float) maxSide / (float) std::max (img.getWidth(), img.getHeight()));
    auto small = img.rescaled (std::max (1, juce::roundToInt (img.getWidth() * k)), std::max (1, juce::roundToInt (img.getHeight() * k)), juce::Graphics::mediumResamplingQuality);
    c.push_back ({ key, small });
    while ((int) c.size() > kThumbCache) c.erase (c.begin());   // (bounded: the oldest goes)
    return small;
}

void clearThumbnails() { thumbs().clear(); }
int thumbnailsCached() { int n = 0; for (const auto& t : thumbs()) n += t.img.isValid(); return n; }

juce::String zipImageName (const Entry& e, int index, const juce::String& ext)
{
    const auto words = titleWords (e.title);
    return "Images/" + e.id() + (words.isNotEmpty() ? "_" + words : juce::String()) + (index > 0 ? "_" + juce::String (index + 1) : juce::String()) + "." + ext;
}

juce::File exportZip (const juce::String& text, const juce::File& notebook, const juce::File& folder, const Session& now, juce::String& why)
{
    if (text.trim().isEmpty()) { why = "NOTHING TO EXPORT YET"; return {}; }
    const auto entries = parse (text);
    struct Item { juce::String path; juce::MemoryBlock data; };
    std::vector<Item> items;
    auto lines = juce::StringArray::fromLines (text);
    auto* meta = new juce::DynamicObject();
    juce::var metaVar (meta);
    meta->setProperty ("app", "Twisted Tracker");
    meta->setProperty ("build", now.build);
    meta->setProperty ("platform", now.platform);
    meta->setProperty ("skin", now.skin);
    meta->setProperty ("song", now.song);
    meta->setProperty ("exported", now.when);
    juce::Array<juce::var> list;
    for (const auto& e : entries)
    {
        auto* o = new juce::DynamicObject();
        juce::var ov (o);
        o->setProperty ("id", e.id()); o->setProperty ("kind", e.kind); o->setProperty ("number", e.number);
        o->setProperty ("title", e.title); o->setProperty ("severity", e.severity); o->setProperty ("session", e.session.fromFirstOccurrenceOf (kSessionStart, false, false).upToLastOccurrenceOf (" ===", false, false));
        juce::Array<juce::var> imgs;
        for (int k = 0; k < e.images.size(); ++k)
        {
            const auto stored = e.images[k];
            const auto f = imagesFolder (notebook).getChildFile (stored);
            auto* io = new juce::DynamicObject();
            juce::var iv (io);
            io->setProperty ("stored", stored);
            juce::MemoryBlock d;
            const bool have = f.existsAsFile() && f.getSize() <= kMaxBytes && f.loadFileAsData (d);
            const auto path = zipImageName (e, k, f.getFileExtension().trimCharactersAtStart (".").toLowerCase());
            io->setProperty ("file", have ? path : juce::String());
            io->setProperty ("bytes", (juce::int64) d.getSize());
            io->setProperty ("missing", ! have);
            imgs.add (iv);
            // (Feedback.txt names each image where the ZIP has it)
            for (int li = e.firstLine; li <= e.lastLine && li < lines.size(); ++li)
                if (lines[li].trim().startsWith ("IMAGE:") && lines[li].contains (stored))
                    lines.set (li, "IMAGE: " + (have ? path + " (" + stored + ")" : stored + " (MISSING)"));
            if (have) items.push_back ({ path, std::move (d) });
        }
        o->setProperty ("images", imgs);
        list.add (ov);
    }
    meta->setProperty ("entries", list);
    {
        const auto txt = lines.joinIntoString ("\r\n");
        juce::MemoryBlock d (txt.toRawUTF8(), txt.getNumBytesAsUTF8());
        items.insert (items.begin(), { "Feedback.txt", std::move (d) });
        const auto js = juce::JSON::toString (metaVar);
        items.insert (items.begin() + 1, { "Report_Metadata.json", juce::MemoryBlock (js.toRawUTF8(), js.getNumBytesAsUTF8()) });
    }
    if (! folder.createDirectory()) { why = "COULDN'T MAKE " + folder.getFullPathName(); return {}; }
    const auto zip = folder.getNonexistentChildFile ("Twisted_Tracker_Feedback", ".zip", false);
    {
        juce::ZipFile::Builder b;
        for (const auto& it : items) b.addEntry (new juce::MemoryInputStream (it.data, true), 9, it.path, juce::Time::getCurrentTime());
        juce::FileOutputStream out (zip);
        if (! out.openedOk() || ! b.writeToStream (out, nullptr)) { why = "COULDN'T WRITE " + zip.getFullPathName(); out.flush(); zip.deleteFile(); return {}; }
        out.flush();
        if (out.getStatus().failed()) { why = "COULDN'T WRITE " + zip.getFullPathName(); zip.deleteFile(); return {}; }
    }
    // read it back: every file there, whole and the same, before saying it's done
    {
        juce::ZipFile z (zip);
        bool same = z.getNumEntries() == (int) items.size();
        for (const auto& it : items)
        {
            if (! same) break;
            const int idx = z.getIndexOfFileName (it.path);
            std::unique_ptr<juce::InputStream> s (idx >= 0 ? z.createStreamForEntry (idx) : nullptr);
            juce::MemoryBlock back;
            if (s != nullptr) s->readIntoMemoryBlock (back);
            same = s != nullptr && back == it.data;
        }
        if (! same) { why = "THE ZIP DIDN'T READ BACK WHOLE - NOT KEPT"; zip.deleteFile(); return {}; }
    }
    return zip;
}
} // namespace prv::ui::feedback
