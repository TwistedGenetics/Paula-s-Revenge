// Paula's Revenge - (PW-WP3) see FileSafe.h
#include "FileSafe.h"
#include <thread>
#include "../AutosaveFile.h"
#include <cstring>
#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#else
 #include <sys/stat.h>
 #include <unistd.h>
 #include <cerrno>
 #include <cstdio>
 #include <fcntl.h>
 #if JUCE_LINUX
  #include <sys/syscall.h>
  #include <linux/fs.h>
 #endif
#endif

namespace prv
{
void letGo (std::function<void()> fn) { std::thread ([fn = std::move (fn)] { JUCE_AUTORELEASEPOOL { fn(); } }).detach(); }

// ---------------------------------------------------------------------------- SHA-256 (FIPS 180-4)
void Sha256::block (const uint8_t* p)
{
    static const uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
    auto rot = [] (uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) w[i] = ((uint32_t) p[i * 4] << 24) | ((uint32_t) p[i * 4 + 1] << 16) | ((uint32_t) p[i * 4 + 2] << 8) | p[i * 4 + 3];
    for (int i = 16; i < 64; ++i)
        w[i] = w[i - 16] + (rot (w[i - 15], 7) ^ rot (w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 7] + (rot (w[i - 2], 17) ^ rot (w[i - 2], 19) ^ (w[i - 2] >> 10));
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], q = h[7];
    for (int i = 0; i < 64; ++i)
    {
        const uint32_t t1 = q + (rot (e, 6) ^ rot (e, 11) ^ rot (e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
        const uint32_t t2 = (rot (a, 2) ^ rot (a, 13) ^ rot (a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        q = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += q;
}

void Sha256::add (const void* data, size_t n)
{
    auto* p = static_cast<const uint8_t*> (data);
    total += n;
    if (have > 0)
    {
        const size_t k = std::min (n, 64 - have);
        std::memcpy (buf + have, p, k); have += k; p += k; n -= k;
        if (have < 64) return;
        block (buf); have = 0;
    }
    for (; n >= 64; p += 64, n -= 64) block (p);
    if (n > 0) { std::memcpy (buf, p, n); have = n; }
}

juce::String Sha256::hex()
{
    const uint64_t bits = total * 8;
    const uint8_t one = 0x80, zero = 0;
    add (&one, 1);
    while (have != 56) add (&zero, 1);
    uint8_t len[8];
    for (int i = 0; i < 8; ++i) len[i] = (uint8_t) (bits >> (56 - 8 * i));
    add (len, 8);
    char out[65];
    for (int i = 0; i < 8; ++i) std::snprintf (out + i * 8, 9, "%08x", h[i]);
    return juce::String (out);
}

juce::String sha256Of (const void* data, size_t n) { Sha256 s; s.add (data, n); return s.hex(); }
juce::String sha256Of (const juce::String& t) { return sha256Of (t.toRawUTF8(), t.getNumBytesAsUTF8()); }
juce::String sha256Of (const juce::File& f, const StopFn& stop)
{
    juce::FileInputStream in (f);
    if (! in.openedOk()) return {};
    juce::HeapBlock<char> b (1 << 18);
    Sha256 s;
    juce::int64 got = 0;
    for (;;)
    {
        if (stop && stop()) return {};
        const int n = in.read (b.get(), 1 << 18);
        if (n < 0 || in.getStatus().failed()) return {};
        if (n == 0) break;
        s.add (b.get(), (size_t) n); got += n;
    }
    return got == in.getTotalLength() ? s.hex() : juce::String();
}

namespace filesafe
{
std::function<bool (const juce::String&, const juce::File&)>& faultHook() { static std::function<bool (const juce::String&, const juce::File&)> f; return f; }
static bool planted (const char* what, const juce::File& f) { auto& h = faultHook(); return h && h (what, f); }

Seen look (const juce::File& f)
{
    const auto parent = f.getParentDirectory();
    if (! parent.isDirectory()) return Seen::FolderGone;
    // (iCloud Drive before macOS 14 leaves ".name.icloud" in the place of a file it has taken off this computer)
    if (parent.getChildFile ("." + f.getFileName() + ".icloud").existsAsFile()) return Seen::OnlineOnly;
   #if JUCE_WINDOWS
    const auto a = GetFileAttributesW (f.getFullPathName().toWideCharPointer());
    if (a == INVALID_FILE_ATTRIBUTES)
    {
        const auto e = GetLastError();
        return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND ? Seen::Absent : Seen::Unreadable;
    }
    if ((a & (0x00400000 | 0x00040000 | FILE_ATTRIBUTE_OFFLINE)) != 0) return Seen::OnlineOnly;   // (RECALL_ON_DATA_ACCESS, RECALL_ON_OPEN)
    if ((a & FILE_ATTRIBUTE_DIRECTORY) != 0) return Seen::Unreadable;
   #else
    struct stat st {};
    if (stat (f.getFullPathName().toRawUTF8(), &st) != 0) return errno == ENOENT || errno == ENOTDIR ? Seen::Absent : Seen::Unreadable;
    #if JUCE_MAC
    if ((st.st_flags & 0x40000000u) != 0) return Seen::OnlineOnly;   // (SF_DATALESS: a cloud file whose contents aren't here)
    #endif
    if (! S_ISREG (st.st_mode)) return Seen::Unreadable;
   #endif
    juce::FileInputStream in (f);
    return in.openedOk() ? Seen::File : Seen::Unreadable;
}

juce::String seenText (Seen s)
{
    switch (s)
    {
        case Seen::Absent:     return "IT ISN'T THERE";
        case Seen::OnlineOnly: return "IT IS IN THE CLOUD AND NOT ON THIS COMPUTER YET";
        case Seen::FolderGone: return "ITS FOLDER OR DRIVE ISN'T THERE";
        case Seen::Unreadable: return "IT CAN'T BE READ";
        case Seen::File:       break;
    }
    return {};
}

bool writeTemp (const juce::File& tmp, const void* data, size_t n, juce::String& why)
{
    if (planted ("write", tmp) || ! autosave_detail::writeWhole (tmp, data, n)) { tmp.deleteFile(); why = "COULDN'T WRITE IN " + tmp.getParentDirectory().getFullPathName() + " (FULL, READ-ONLY OR GONE?)"; return false; }
    if (sha256Of (tmp) != sha256Of (data, n)) { tmp.deleteFile(); why = "WHAT WAS WRITTEN DIDN'T READ BACK THE SAME"; return false; }
    return true;
}

bool putNew (const juce::File& from, const juce::File& to)
{
    if (planted ("publish", to)) return false;
   #if JUCE_WINDOWS
    return MoveFileExW (from.getFullPathName().toWideCharPointer(), to.getFullPathName().toWideCharPointer(), 0) != 0;   // (never over a file that is there)
   #else
    const auto a = from.getFullPathName(), b = to.getFullPathName();
    #if JUCE_MAC
    if (renamex_np (a.toRawUTF8(), b.toRawUTF8(), RENAME_EXCL) == 0) return true;
    #else
    if (syscall (SYS_renameat2, AT_FDCWD, a.toRawUTF8(), AT_FDCWD, b.toRawUTF8(), RENAME_NOREPLACE) == 0) return true;
    #endif
    if (errno != ENOTSUP && errno != EINVAL && errno != ENOSYS) return false;
    // (a file system without that step: a hard link fails if the name is taken; a folder is looked for first)
    if (from.existsAsFile()) { if (link (a.toRawUTF8(), b.toRawUTF8()) == 0) { from.deleteFile(); return true; } if (errno == EEXIST) return false; }
    if (to.exists()) return false;
    return autosave_detail::replaceAtomically (from, to);
   #endif
}

bool replace (const juce::File& tmp, const juce::File& to) { return ! planted ("publish", to) && autosave_detail::replaceAtomically (tmp, to); }

bool exchange (const juce::File& tmp, const juce::File& to, bool& swapped)
{
    swapped = false;
    if (planted ("exchange", to)) return false;
   #if JUCE_WINDOWS
    const auto was = tmp.getSiblingFile (tmp.getFileName() + ".was");
    was.deleteFile();
    if (! ReplaceFileW (to.getFullPathName().toWideCharPointer(), tmp.getFullPathName().toWideCharPointer(), was.getFullPathName().toWideCharPointer(), 0, nullptr, nullptr)) return false;
    swapped = autosave_detail::replaceAtomically (was, tmp);
    return true;
   #else
    #if JUCE_MAC
    swapped = renamex_np (tmp.getFullPathName().toRawUTF8(), to.getFullPathName().toRawUTF8(), RENAME_SWAP) == 0;
    #else
    swapped = syscall (SYS_renameat2, AT_FDCWD, tmp.getFullPathName().toRawUTF8(), AT_FDCWD, to.getFullPathName().toRawUTF8(), RENAME_EXCHANGE) == 0;
    #endif
    return swapped;
   #endif
}

bool writeFile (const juce::File& to, const void* data, size_t n, juce::String& why)
{
    const auto tmp = to.getSiblingFile ("." + to.getFileName() + ".saving");
    if (! writeTemp (tmp, data, n, why)) return false;
    if (! replace (tmp, to)) { tmp.deleteFile(); why = "COULDN'T PUT " + to.getFileName() + " IN PLACE"; return false; }
    return true;
}
bool writeText (const juce::File& to, const juce::String& t, juce::String& why) { return writeFile (to, t.toRawUTF8(), t.getNumBytesAsUTF8(), why); }

bool copyNew (const juce::File& from, const juce::File& to, juce::String& why, const StopFn& stop, juce::String* sha)
{
    const auto tmp = to.getSiblingFile ("." + to.getFileName() + ".copying");
    tmp.deleteFile();
    why = {};
    juce::String h;
    {
        juce::FileInputStream in (from);
        if (! in.openedOk()) { why = "COULDN'T READ " + from.getFileName(); return false; }
        juce::FileOutputStream out (tmp);
        if (! out.openedOk() || planted ("copy", to)) { tmp.deleteFile(); why = "COULDN'T WRITE IN " + to.getParentDirectory().getFullPathName(); return false; }
        juce::HeapBlock<char> b (1 << 18);
        Sha256 s;
        juce::int64 got = 0;
        for (;;)
        {
            if (stop && stop()) { why = "STOPPED"; break; }
            const int n = in.read (b.get(), 1 << 18);
            if (n < 0 || in.getStatus().failed()) { why = "COULDN'T READ " + from.getFileName() + " THROUGH"; break; }
            if (n == 0) break;
            if (! out.write (b.get(), (size_t) n)) { why = "COULDN'T WRITE IN " + to.getParentDirectory().getFullPathName() + " (FULL?)"; break; }
            s.add (b.get(), (size_t) n); got += n;
        }
        out.flush();
        if (why.isEmpty() && (out.getStatus().failed() || got != in.getTotalLength())) why = "THE COPY OF " + from.getFileName() + " ISN'T WHOLE";
        h = s.hex();
    }
    if (why.isEmpty() && sha256Of (tmp, stop) != h) why = stop && stop() ? juce::String ("STOPPED") : "THE COPY OF " + from.getFileName() + " DIDN'T READ BACK THE SAME";
    if (why.isEmpty() && ! putNew (tmp, to)) why = "COULDN'T PUT " + to.getFileName() + " IN PLACE";
    if (why.isNotEmpty()) { tmp.deleteFile(); return false; }
    if (sha != nullptr) *sha = h;
    return true;
}

juce::File unusedName (const juce::File& f)
{
    if (! f.exists()) return f;
    const auto base = f.getFileNameWithoutExtension(), ext = f.getFileExtension();
    for (int i = 2;; ++i) { const auto g = f.getSiblingFile (base + " " + juce::String (i) + ext); if (! g.exists()) return g; }
}

juce::String relativePath (const juce::File& f, const juce::File& folder)
{
    return f.isAChildOf (folder) ? f.getRelativePathFrom (folder).replaceCharacter ('\\', '/') : juce::String();
}

juce::String unsafeName (const juce::String& p)
{
    if (p.isEmpty()) return "an empty name";
    if (p.getNumBytesAsUTF8() > 1000) return "a name that is too long";
    if (p.startsWithChar ('/') || p.containsChar ('\\') || p.containsChar (':')) return "a name that points outside its folder";
    for (auto c : p) if (c < 32 || c == 127) return "a name with control characters";
    for (auto c : p) if (c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') return "a name some computers can't hold";
    juce::StringArray parts; parts.addTokens (p, "/", "");
    static const juce::StringArray reserved { "con", "prn", "aux", "nul", "com1", "com2", "com3", "com4", "com5", "com6", "com7", "com8", "com9", "lpt1", "lpt2", "lpt3", "lpt4", "lpt5", "lpt6", "lpt7", "lpt8", "lpt9" };
    for (const auto& s : parts)
    {
        if (s.isEmpty() || s == "." || s == "..") return "a name that points outside its folder";
        if (s.endsWithChar ('.') || s.endsWithChar (' ')) return "a name some computers can't hold";
        if (reserved.contains (s.upToFirstOccurrenceOf (".", false, false).toLowerCase())) return "a name some computers can't hold";
    }
    return {};
}

juce::String nameKey (const juce::String& p)
{
   #if JUCE_MAC
    return p.convertToPrecomposedUnicode().toLowerCase();   // (an accent as one letter or two: a Mac takes them for the same name)
   #else
    return p.toLowerCase();
   #endif
}
}
} // namespace prv
