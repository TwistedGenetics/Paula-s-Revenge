// Paula's Revenge - (PW-WP3) see ZipStream.h
#include "ZipStream.h"
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#include "miniz.h"
#include <set>

namespace prv
{
struct ZipWriter::Impl
{
    mz_zip_archive zip {};
    juce::File file;
    std::unique_ptr<juce::FileOutputStream> out;
    juce::int64 at = 0;
    bool open = false;
    static size_t write (void* o, mz_uint64 ofs, const void* p, size_t n)
    {
        auto& d = *static_cast<Impl*> (o);
        if (d.out == nullptr) return 0;
        if ((juce::int64) ofs != d.at && ! d.out->setPosition ((juce::int64) ofs)) return 0;
        if (n > 0 && ! d.out->write (p, n)) return 0;
        d.at = (juce::int64) ofs + (juce::int64) n;
        return d.out->getStatus().failed() ? 0 : n;
    }
};

ZipWriter::ZipWriter() : d (std::make_unique<Impl>()) {}
ZipWriter::~ZipWriter() { abandon(); }

bool ZipWriter::open (const juce::File& f, juce::String& why)
{
    d->file = f;
    f.deleteFile();
    d->out = std::make_unique<juce::FileOutputStream> (f, 1 << 17);
    d->at = 0;
    d->zip = {};
    d->zip.m_pWrite = Impl::write;
    d->zip.m_pIO_opaque = d.get();
    if (d->out->openedOk() && mz_zip_writer_init_v2 (&d->zip, 0, 0)) { d->open = true; return true; }
    d->out.reset();
    why = "COULDN'T WRITE IN " + f.getParentDirectory().getFullPathName();
    return false;
}

bool ZipWriter::add (const juce::String& path, juce::InputStream& in, juce::int64 size, bool compress, juce::String& sha, juce::String& why, const StopFn& stop, const std::function<void (juce::int64)>& done)
{
    if (! d->open) { why = "THE ARCHIVE ISN'T OPEN"; return false; }
    if (const auto u = filesafe::unsafeName (path); u.isNotEmpty()) { why = "IT HAS " + u.toUpperCase() + ": " + path; return false; }
    struct Reading { juce::InputStream& in; const StopFn& stop; const std::function<void (juce::int64)>& done; Sha256 sha; juce::int64 got = 0; bool stopped = false, failed = false; } r { in, stop, done, {}, 0, false, false };
    auto read = [] (void* o, mz_uint64, void* buf, size_t n) -> size_t
    {
        auto& q = *static_cast<Reading*> (o);
        if (q.stop && q.stop()) { q.stopped = true; return 0; }
        size_t k = 0;
        while (k < n)
        {
            const int g = q.in.read (static_cast<char*> (buf) + k, (int) std::min<size_t> (n - k, 1 << 16));
            if (g < 0) { q.failed = true; break; }
            if (g == 0) break;
            k += (size_t) g;
        }
        q.sha.add (buf, k); q.got += (juce::int64) k;
        if (q.done) q.done ((juce::int64) k);
        return k;
    };
    const auto now = (MZ_TIME_T) (juce::Time::currentTimeMillis() / 1000);
    const bool ok = mz_zip_writer_add_read_buf_callback (&d->zip, path.toRawUTF8(), read, &r, (mz_uint64) size, &now, nullptr, 0,
                                                         (mz_uint) (compress ? 6 : 0) | MZ_ZIP_FLAG_WRITE_HEADER_SET_SIZE, nullptr, 0, nullptr, 0) != 0;
    if (r.stopped) { why = "STOPPED"; return false; }
    if (r.failed || r.got != size) { why = "COULDN'T READ ALL OF " + path + " (DID IT CHANGE MEANWHILE?)"; return false; }
    if (! ok) { why = "COULDN'T WRITE THE ARCHIVE (IS THE DRIVE FULL OR GONE?)"; return false; }
    sha = r.sha.hex();
    return true;
}
bool ZipWriter::add (const juce::String& path, const void* data, size_t n, bool compress, juce::String& sha, juce::String& why)
{
    juce::MemoryInputStream in (data, n, false);
    return add (path, in, (juce::int64) n, compress, sha, why);
}

bool ZipWriter::finish (juce::String& why)
{
    if (! d->open) { why = "THE ARCHIVE ISN'T OPEN"; return false; }
    bool ok = mz_zip_writer_finalize_archive (&d->zip) != 0;
    d->out->flush();
    ok = ok && ! d->out->getStatus().failed();
    mz_zip_writer_end (&d->zip);
    d->out.reset();
    d->open = false;
    if (! ok) { d->file.deleteFile(); why = "COULDN'T FINISH THE ARCHIVE (IS THE DRIVE FULL OR GONE?)"; }
    return ok;
}
void ZipWriter::abandon()
{
    if (! d->open) return;
    mz_zip_writer_end (&d->zip);
    d->out.reset();
    d->open = false;
    d->file.deleteFile();
}

struct ZipReader::Impl
{
    mutable mz_zip_archive zip {};
    mutable std::unique_ptr<juce::FileInputStream> in;
    bool open = false;
    std::vector<Entry> list;
    static size_t read (void* o, mz_uint64 ofs, void* p, size_t n)
    {
        auto& d = *static_cast<const Impl*> (o);
        if (d.in == nullptr || ! d.in->setPosition ((juce::int64) ofs)) return 0;
        size_t k = 0;
        while (k < n) { const int g = d.in->read (static_cast<char*> (p) + k, (int) std::min<size_t> (n - k, 1 << 20)); if (g <= 0) break; k += (size_t) g; }
        return k;
    }
    ~Impl() { if (open) mz_zip_reader_end (&zip); }
};
ZipReader::ZipReader() : d (std::make_unique<Impl>()) {}
ZipReader::~ZipReader() = default;
const std::vector<ZipReader::Entry>& ZipReader::entries() const { return d->list; }
const ZipReader::Entry* ZipReader::find (const juce::String& p) const { for (const auto& e : d->list) if (e.path == p) return &e; return nullptr; }

bool ZipReader::open (const juce::File& f, juce::String& why)
{
    d = std::make_unique<Impl>();
    d->in = std::make_unique<juce::FileInputStream> (f);
    if (! d->in->openedOk()) { why = "COULDN'T READ " + f.getFileName(); return false; }
    d->zip.m_pRead = Impl::read;
    d->zip.m_pIO_opaque = d.get();
    if (! mz_zip_reader_init (&d->zip, (mz_uint64) f.getSize(), 0)) { why = "IT ISN'T A WHOLE ZIP FILE (CUT SHORT, DAMAGED, OR STILL BEING COPIED)"; return false; }
    d->open = true;
    const auto n = mz_zip_reader_get_num_files (&d->zip);
    auto refuse = [&] (const juce::String& w) { why = w; d->list.clear(); return false; };
    if (n > (mz_uint) kMaxEntries) return refuse ("IT HOLDS TOO MANY FILES");
    std::set<juce::String> names;
    juce::int64 packed = 0, all = 0;
    for (mz_uint i = 0; i < n; ++i)
    {
        mz_zip_archive_file_stat st {};
        if (! mz_zip_reader_file_stat (&d->zip, i, &st)) return refuse ("ITS LIST OF FILES IS DAMAGED");
        Entry e;
        e.index = (int) i; e.folder = st.m_is_directory != 0; e.size = (juce::int64) st.m_uncomp_size; e.packed = (juce::int64) st.m_comp_size;
        if (! juce::CharPointer_UTF8::isValidString (st.m_filename, (int) std::strlen (st.m_filename))) return refuse ("IT HOLDS A NAME THAT CAN'T BE READ");
        e.path = juce::String::fromUTF8 (st.m_filename);
        if (std::strlen (st.m_filename) + 1 >= MZ_ZIP_MAX_ARCHIVE_FILENAME_SIZE) return refuse ("IT HOLDS A NAME THAT IS TOO LONG");
        if (e.folder) e.path = e.path.trimCharactersAtEnd ("/");
        if (const auto u = filesafe::unsafeName (e.path); u.isNotEmpty()) return refuse ("IT HOLDS " + u.toUpperCase() + " (" + e.path.substring (0, 80) + ")");
        // (a link, a device ...: a Unix kind other than a plain file or a folder)
        const auto mode = (st.m_external_attr >> 16) & 0xF000u, host = (mz_uint) (st.m_version_made_by >> 8);
        if ((host == 3 || host == 19) && mode != 0 && mode != 0x8000u && mode != 0x4000u) return refuse ("IT HOLDS A LINK, NOT A FILE (" + e.path.substring (0, 80) + ")");
        if (st.m_is_encrypted || ! st.m_is_supported) return refuse ("IT IS LOCKED OR PACKED IN A WAY THE APP CAN'T READ");
        if (! names.insert (filesafe::nameKey (e.path)).second) return refuse ("IT HOLDS THE SAME NAME TWICE (" + e.path.substring (0, 80) + ")");
        if (! e.folder && (e.size < 0 || e.packed < 0 || e.packed > f.getSize() || e.size > e.packed * 1040 + 4096)) return refuse ("IT CLAIMS TO UNPACK TO AN IMPOSSIBLE SIZE (" + e.path.substring (0, 80) + ")");
        // (files that share their packed bytes would unpack to far more than the file holds)
        if (! e.folder && (! filesafe::addTo (packed, e.packed) || packed > f.getSize() || ! filesafe::addTo (all, e.size))) return refuse ("IT CLAIMS TO UNPACK TO AN IMPOSSIBLE SIZE");
        d->list.push_back (e);
    }
    // (a name used both as a file and as a folder holding others)
    std::set<juce::String> files;
    for (const auto& e : d->list) if (! e.folder) files.insert (filesafe::nameKey (e.path));
    for (const auto& e : d->list)
        for (auto p = filesafe::nameKey (e.path); p.containsChar ('/');)
            if (p = p.upToLastOccurrenceOf ("/", false, false); files.count (p) != 0) return refuse ("A FILE AND A FOLDER IN IT HAVE THE SAME NAME");
    return true;
}

bool ZipReader::read (const Entry& e, const std::function<bool (const void*, size_t)>& sink, juce::String& why, const StopFn& stop) const
{
    auto* it = mz_zip_reader_extract_iter_new (&d->zip, (mz_uint) e.index, 0);
    if (it == nullptr) { why = e.path + " IS DAMAGED"; return false; }
    juce::HeapBlock<char> b (1 << 17);
    juce::int64 got = 0;
    bool ok = true;
    for (;;)
    {
        if (stop && stop()) { why = "STOPPED"; ok = false; break; }
        const auto n = mz_zip_reader_extract_iter_read (it, b.get(), 1 << 17);
        if (n == 0) break;
        got += (juce::int64) n;
        if (got > e.size) { why = e.path + " IS LARGER THAN IT SAYS"; ok = false; break; }
        if (! sink (b.get(), n)) { if (why.isEmpty()) why = "COULDN'T WRITE " + e.path; ok = false; break; }
    }
    const bool whole = mz_zip_reader_extract_iter_free (it) != 0;   // (its CRC and length)
    if (ok && (! whole || got != e.size)) { why = e.path + " IS DAMAGED"; ok = false; }
    return ok;
}
bool ZipReader::readAll (const Entry& e, juce::MemoryBlock& mb, size_t most, juce::String& why) const
{
    if (e.size > (juce::int64) most) { why = e.path + " IS TOO LARGE"; return false; }
    mb.reset();
    return read (e, [&] (const void* p, size_t n) { mb.append (p, n); return true; }, why);
}
} // namespace prv
