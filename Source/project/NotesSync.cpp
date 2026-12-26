// Paula's Revenge - (PW-WP3) see NotesSync.h
#include "NotesSync.h"
#include <unordered_map>

namespace prv::notes
{
juce::String norm (const juce::String& in)
{
    auto t = in;
    if (t.isNotEmpty() && t[0] == 0xFEFF) t = t.substring (1);
    return t.replace ("\r\n", "\n").replaceCharacter ('\r', '\n').trimCharactersAtEnd ("\n");
}
juce::String hashOf (const juce::String& t) { return sha256Of (norm (t)); }

juce::String cut (const juce::String& t, int bytes)
{
    if (t.getNumBytesAsUTF8() <= (size_t) bytes) return t;
    int lo = 0, hi = t.length();
    while (lo < hi) { const int m = (lo + hi + 1) / 2; if (t.substring (0, m).getNumBytesAsUTF8() <= (size_t) bytes) lo = m; else hi = m - 1; }
    return t.substring (0, lo);
}

File read (const juce::File& f)
{
    File r;
    r.seen = filesafe::look (f);
    if (r.seen != filesafe::Seen::File) { r.why = filesafe::seenText (r.seen); return r; }
    const auto size = f.getSize();
    if (size > kMaxFile) { r.tooLong = true; r.why = "IT IS LONGER THAN A SONG'S NOTES CAN BE"; return r; }
    juce::MemoryBlock mb;
    if (! f.loadFileAsData (mb) || (juce::int64) mb.getSize() != size) { r.seen = filesafe::Seen::Unreadable; r.why = "IT CAN'T BE READ THROUGH"; return r; }
    const auto* b = static_cast<const char*> (mb.getData());
    const int n = (int) mb.getSize();
    if (n > 0 && (std::memchr (b, 0, (size_t) n) != nullptr || ! juce::CharPointer_UTF8::isValidString (b, n)))
    { r.seen = filesafe::Seen::Unreadable; r.why = "IT ISN'T WHOLE PLAIN TEXT (STILL SYNCING?)"; return r; }
    r.text = norm (juce::String::fromUTF8 (b, n));
    r.hash = sha256Of (r.text);
    if (! fits (r.text)) { r.tooLong = true; r.why = "IT IS LONGER THAN A SONG'S NOTES CAN BE (" + juce::String (kMaxBytes) + " BYTES)"; }
    return r;
}

State decide (const juce::String& base, const juce::String& app, const File& f, const juce::StringArray& older, bool madeBefore)
{
    using filesafe::Seen;
    if (f.seen == Seen::Absent) return madeBefore ? State::Gone : State::Create;
    if (! f.readable()) return State::Wait;
    const auto b = norm (base), a = norm (app);
    if (f.text == a) return State::InStep;
    if (f.text == b) return State::WriteOurs;
    if (f.text.isEmpty()) return State::Emptied;
    if (older.contains (f.hash)) return State::Stale;
    return a == b ? State::TakeTheirs : State::Ask;
}

namespace
{
    constexpr size_t kMostCells = 4000000;   // (a comparison's memory: at most 8 MB, and a few ms)
    using Lines = std::vector<int>;          // (each different line has a number)
    // which line of b goes with each line of a (-1: none); false when it would be too large
    bool match (const Lines& a, const Lines& b, std::vector<int>& to)
    {
        to.assign (a.size(), -1);
        size_t s = 0, ea = a.size(), eb = b.size();
        while (s < ea && s < eb && a[s] == b[s]) { to[s] = (int) s; ++s; }
        while (ea > s && eb > s && a[ea - 1] == b[eb - 1]) { --ea; --eb; to[ea] = (int) eb; }
        const size_t n = ea - s, m = eb - s;
        if (n == 0 || m == 0) return true;
        if ((n + 1) * (m + 1) > kMostCells) return false;
        std::vector<uint16_t> t ((n + 1) * (m + 1), 0);
        const size_t w = m + 1;
        for (size_t i = n; i-- > 0;)
            for (size_t j = m; j-- > 0;)
                t[i * w + j] = a[s + i] == b[s + j] ? (uint16_t) (t[(i + 1) * w + j + 1] + 1) : std::max (t[(i + 1) * w + j], t[i * w + j + 1]);
        for (size_t i = 0, j = 0; i < n && j < m;)
        {
            if (a[s + i] == b[s + j]) { to[s + i] = (int) (s + j); ++i; ++j; }
            else if (t[(i + 1) * w + j] >= t[i * w + j + 1]) ++i; else ++j;
        }
        return true;
    }
}

Merged merge (const juce::String& base, const juce::String& mine, const juce::String& theirs)
{
    Merged r;
    const auto bo = norm (base), ba = norm (mine), bb = norm (theirs);
    if (ba == bb || bb == bo) { r.text = ba; return r; }
    if (ba == bo) { r.text = bb; return r; }
    juce::StringArray so, sa, sb;
    so.addLines (bo); sa.addLines (ba); sb.addLines (bb);
    std::unordered_map<std::string, int> ids;
    auto number = [&ids] (const juce::StringArray& s) { Lines v; v.reserve ((size_t) s.size()); for (const auto& l : s) v.push_back (ids.emplace (l.toStdString(), (int) ids.size()).first->second); return v; };
    const auto o = number (so), a = number (sa), b = number (sb);
    std::vector<int> ma, mb;
    if (! match (o, a, ma) || ! match (o, b, mb))   // (too long to compare: both, one after the other - nothing lost)
    { r.text = ba + "\n\n--- THE OTHER COPY ---\n\n" + bb; r.both = 1; r.coarse = true; return r; }
    juce::StringArray out;
    size_t i = 0, j = 0, k = 0;
    auto same = [] (const Lines& x, size_t x0, size_t x1, const Lines& y, size_t y0, size_t y1) { return x1 - x0 == y1 - y0 && std::equal (x.begin() + (long) x0, x.begin() + (long) x1, y.begin() + (long) y0); };
    auto put = [&out] (const juce::StringArray& s, size_t x0, size_t x1) { for (size_t q = x0; q < x1; ++q) out.add (s[(int) q]); };
    auto upTo = [&] (size_t i2, size_t j2, size_t k2)
    {
        const bool aSame = same (a, j, j2, o, i, i2), bSame = same (b, k, k2, o, i, i2);
        if (bSame || same (a, j, j2, b, k, k2)) put (sa, j, j2);
        else if (aSame) put (sb, k, k2);
        else { put (sa, j, j2); put (sb, k, k2); if (i2 > i) ++r.both; }
    };
    for (size_t p = 0; p < o.size(); ++p)
        if (ma[p] >= 0 && mb[p] >= 0)
        {
            upTo (p, (size_t) ma[p], (size_t) mb[p]);
            out.add (so[(int) p]);
            i = p + 1; j = (size_t) ma[p] + 1; k = (size_t) mb[p] + 1;
        }
    upTo (o.size(), a.size(), b.size());
    r.text = norm (out.joinIntoString ("\n"));
    return r;
}

juce::String common (const juce::String& x, const juce::String& y)
{
    juce::StringArray sa, sb, out;
    sa.addLines (norm (x)); sb.addLines (norm (y));
    std::unordered_map<std::string, int> ids;
    auto number = [&ids] (const juce::StringArray& s) { Lines v; for (const auto& l : s) v.push_back (ids.emplace (l.toStdString(), (int) ids.size()).first->second); return v; };
    const auto a = number (sa), b = number (sb);
    std::vector<int> to;
    if (! match (a, b, to)) return {};
    for (size_t i = 0; i < a.size(); ++i) if (to[i] >= 0) out.add (sa[(int) i]);
    return out.joinIntoString ("\n");
}

// ---------------------------------------------------------------------------- the journal
juce::File& journalFolder()
{
    static juce::File f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Paula's Revenge").getChildFile ("Unfinished Saves");
    return f;
}
static juce::File journalOf (const juce::String& id) { return journalFolder().getChildFile (juce::File::createLegalFileName (id) + ".json"); }
bool writeJournal (const Journal& j)
{
    if (! j.valid()) return false;
    journalFolder().createDirectory();
    auto* o = new juce::DynamicObject();
    const juce::var v (o);
    o->setProperty ("project", j.project); o->setProperty ("before", j.before); o->setProperty ("now", j.now);
    juce::String why;
    return filesafe::writeText (journalOf (j.project), juce::JSON::toString (v), why);
}
Journal readJournal (const juce::String& id)
{
    juce::var v;
    if (journalOf (id).getSize() > 65536 || ! filesafe::parseJson (journalOf (id).loadFileAsString(), v)) return {};
    Journal j;
    if (v["project"].toString() == id) { j.project = id; j.before = v["before"].toString(); j.now = v["now"].toString(); }
    return j;
}
void clearJournal (const juce::String& id) { journalOf (id).deleteFile(); }

// ---------------------------------------------------------------------------- the file
Commit commit (const juce::File& f, const juce::String& text, const juce::String& expected, juce::String& why)
{
    const auto t = norm (text) + "\n";
    const auto want = hashOf (t);
    if (! fits (norm (text))) { why = "THE NOTES ARE LONGER THAN A SONG CAN HOLD"; return Commit::Failed; }
    const auto tmp = filesafe::staging (f, ".saving");
    if (! filesafe::writeTemp (tmp, t.toRawUTF8(), t.getNumBytesAsUTF8(), why)) return Commit::Failed;
    const auto now = read (f);   // (looked at again, as late as can be)
    if (expected.isEmpty())
    {
        if (now.seen == filesafe::Seen::Absent && filesafe::putNew (tmp, f)) return Commit::Written;
        tmp.deleteFile();
        why = now.seen == filesafe::Seen::Absent ? juce::String ("COULDN'T MAKE " + f.getFileName()) : juce::String ("A NOTES FILE HAS COME MEANWHILE");
        return now.seen == filesafe::Seen::Absent ? Commit::Failed : Commit::Changed;
    }
    if (! now.readable() || now.hash != expected) { tmp.deleteFile(); why = now.readable() ? juce::String ("IT WAS CHANGED OUTSIDE") : now.why; return Commit::Changed; }
    bool swapped = false;
    if (filesafe::exchange (tmp, f, swapped))
    {
        if (! swapped) return read (f).hash == want ? Commit::Written : Commit::Failed;
        const auto was = read (tmp);
        if (was.readable() && was.hash == expected) { tmp.deleteFile(); return Commit::Written; }
        // an edit came in the last moment: it goes back where it was, and ours is taken out again
        bool back = false;
        const bool restored = filesafe::exchange (tmp, f, back) && back;
        if (restored && read (tmp).hash == want) tmp.deleteFile();
        else tmp.moveFileTo (filesafe::unusedName (f.getSiblingFile ("Song Notes (kept).md")));   // (never thrown away unseen)
        why = "IT WAS CHANGED OUTSIDE JUST THEN";
        return Commit::Changed;
    }
    if (filesafe::faultHook() && filesafe::faultHook() ("exchange", f)) { tmp.deleteFile(); why = "COULDN'T PUT THE NOTES IN PLACE"; return Commit::Failed; }
    if (filesafe::replace (tmp, f)) return Commit::Written;   // (a file system without the exchange: checked just above)
    tmp.deleteFile();
    why = "COULDN'T PUT THE NOTES IN PLACE";
    return Commit::Failed;
}

bool keepCopy (const juce::File& folder, const juce::String& what, const juce::String& text)
{
    if (norm (text).isEmpty()) return true;
    const auto dir = folder.getChildFile ("Versions");
    if (! dir.createDirectory()) return false;
    const auto h = hashOf (text);
    for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "Song Notes *.md")) if (read (f).hash == h) return true;   // (kept already)
    juce::String why;
    const auto f = filesafe::unusedName (dir.getChildFile ("Song Notes " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S") + " " + what + ".md"));
    const auto t = norm (text) + "\n";
    return filesafe::writeFile (f, t.toRawUTF8(), t.getNumBytesAsUTF8(), why);
}

juce::Array<juce::File> conflictCopies (const juce::File& folder)
{
    juce::Array<juce::File> out;
    for (const auto& f : folder.findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, false, "Song Notes*.md"))
        if (! f.getFileName().equalsIgnoreCase (kFileName)) out.add (f);
    out.sort();
    return out;
}
} // namespace prv::notes
