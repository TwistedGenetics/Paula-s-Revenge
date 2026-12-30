// Paula's Revenge - (PF-020) EXPORT MP3: see Mp3Export.h
#include "Mp3Export.h"
#include "project/FileSafe.h"
#include "../third_party/minimp3/minimp3.h"   // (the radio's decoder, built in engine/Radio.cpp: here only its frame reader)
#if ! JUCE_WINDOWS
 #include <cerrno>
 #include <csignal>
 #include <cstring>
 #include <fcntl.h>
 #include <poll.h>
 #include <spawn.h>
 #include <sys/wait.h>
 #include <unistd.h>
 extern char** environ;
#endif

namespace prv::mp3
{
std::function<juce::File()>& programHook() { static std::function<juce::File()> f; return f; }
juce::File program()
{
    if (programHook()) return programHook()();
   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::currentApplicationFile).getChildFile ("Contents/Helpers/lame");
   #elif JUCE_WINDOWS
    return {};
   #else
    return juce::File::getSpecialLocation (juce::File::currentExecutableFile).getSiblingFile ("lame");
   #endif
}
double rateFor (double r)
{
    if (r <= 0) return 48000.0;
    while (r > 48000.5) r /= 2;
    return std::abs (r - 44100.0) < 1 ? 44100.0 : 48000.0;
}

Info read (const juce::MemoryBlock& b)
{
    Info i; const auto* d = static_cast<const uint8_t*> (b.getData()); size_t n = b.getSize(), at = 0;
    if (n > 10 && memcmp (d, "ID3", 3) == 0) at = 10 + (((size_t) d[6] & 127) << 21 | ((size_t) d[7] & 127) << 14 | ((size_t) d[8] & 127) << 7 | ((size_t) d[9] & 127));
    auto dec = std::make_unique<mp3dec_t>(); mp3dec_init (dec.get()); i.ok = at < n;
    while (at < n)
    {
        mp3dec_frame_info_t f {}; const int s = mp3dec_decode_frame (dec.get(), d + at, (int) std::min (n - at, (size_t) 16384), nullptr, &f);   // (no sound wanted: the frame's own words)
        if (s <= 0 || f.frame_bytes <= 0 || f.layer != 3) { i.ok = false; break; }
        if (i.frames > 0 && (f.hz != i.hz || f.channels != i.channels)) { i.ok = false; break; }
        i.hz = f.hz; i.channels = f.channels; if (i.frames > 0) { i.minKbps = i.minKbps == 0 ? f.bitrate_kbps : std::min (i.minKbps, f.bitrate_kbps); i.maxKbps = std::max (i.maxKbps, f.bitrate_kbps); }   // (the first frame is LAME's own note about the file)
        ++i.frames; i.samples += s; at += (size_t) f.frame_bytes;
    }
    return i;
}

namespace
{
// the song's name and tempo as a player shows them (ID3v2.3, the name in UTF-16: any alphabet)
void writeTags (juce::OutputStream& o, const Tags& t)
{
    juce::MemoryOutputStream f;
    auto text = [&f] (const char* id, const juce::String& s, bool wide)
    {
        if (s.isEmpty()) return; juce::MemoryOutputStream b; b.writeByte (wide ? 1 : 0);
        if (wide) { b.writeByte ((char) 0xff); b.writeByte ((char) 0xfe); const auto u = s.toUTF16(); for (auto* p = u.getAddress(); *p != 0; ++p) b.writeShort ((short) *p); } else b.write (s.toRawUTF8(), s.getNumBytesAsUTF8());
        f.write (id, 4); f.writeIntBigEndian ((int) b.getDataSize()); f.writeShort (0); f.write (b.getData(), b.getDataSize());
    };
    text ("TIT2", t.title, true); if (t.bpm > 0) text ("TBPM", juce::String (t.bpm), false); text ("TSSE", t.madeWith, false);
    const auto n = (juce::uint32) f.getDataSize(); o.write ("ID3\3\0\0", 6); for (int s = 21; s >= 0; s -= 7) o.writeByte ((char) ((n >> s) & 127)); o.write (f.getData(), f.getDataSize());
}
#if ! JUCE_WINDOWS
// the program with its arguments (no shell); what it says comes back in `said`; `step` hears its percent and says false to stop it
bool run (const juce::StringArray& args, const std::function<bool (double)>& step, juce::String& said, juce::String& error)
{
    int fd[2]; if (pipe (fd) != 0) { error = "THE SYSTEM GAVE NO WAY TO HEAR THE ENCODER"; return false; }
    for (int k : fd) fcntl (k, F_SETFD, FD_CLOEXEC); fcntl (fd[0], F_SETFL, O_NONBLOCK);
    posix_spawn_file_actions_t fa; posix_spawn_file_actions_init (&fa); posix_spawn_file_actions_addopen (&fa, 0, "/dev/null", O_RDONLY, 0); posix_spawn_file_actions_adddup2 (&fa, fd[1], 1); posix_spawn_file_actions_adddup2 (&fa, fd[1], 2);
    posix_spawnattr_t at; posix_spawnattr_init (&at); sigset_t none; sigemptyset (&none); posix_spawnattr_setsigmask (&at, &none); short flags = POSIX_SPAWN_SETSIGMASK;
   #ifdef POSIX_SPAWN_CLOEXEC_DEFAULT
    flags |= POSIX_SPAWN_CLOEXEC_DEFAULT;   // (macOS: none of the app's open files go with it)
   #endif
    posix_spawnattr_setflags (&at, flags);
    std::vector<char*> av; for (auto& a : args) av.push_back (const_cast<char*> (a.toRawUTF8())); av.push_back (nullptr);
    pid_t pid = 0; const int bad = posix_spawn (&pid, av[0], &fa, &at, av.data(), environ); posix_spawn_file_actions_destroy (&fa); posix_spawnattr_destroy (&at); close (fd[1]);
    if (bad != 0) { close (fd[0]); error = "THE MP3 ENCODER IN THE APP DIDN'T START (" + juce::String (strerror (bad)).toUpperCase() + ")"; return false; }
    bool stopped = false; int status = 0; juce::String tail; double part = 0; auto quietSince = juce::Time::getMillisecondCounter();
    for (;;)
    {
        pollfd p { fd[0], POLLIN, 0 }; poll (&p, 1, 100); char b[2048]; const auto n = ::read (fd[0], b, sizeof b);
        if (n > 0)
        {
            quietSince = juce::Time::getMillisecondCounter(); tail = (tail + juce::String::fromUTF8 (b, (int) n)); if (tail.length() > 4000) tail = tail.substring (tail.length() - 2000);
            if (const int e = tail.lastIndexOf ("%)"); e > 3) part = juce::jlimit (part, 1.0, tail.substring (e - 3, e).retainCharacters ("0123456789").getIntValue() / 100.0);
        }
        else if (n == 0 || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) break;   // (it has closed its end: it is done)
        if (! stopped && ! step (part)) { stopped = true; kill (pid, SIGKILL); }
        if (! stopped && juce::Time::getMillisecondCounter() - quietSince > 60000) { stopped = true; error = "THE MP3 ENCODER STOPPED ANSWERING"; kill (pid, SIGKILL); }
    }
    close (fd[0]); while (waitpid (pid, &status, 0) < 0 && errno == EINTR) {}
    said = tail.replaceCharacter ('\r', '\n').trim();
    if (stopped) { if (error.isEmpty()) error = "STOPPED"; return false; }
    if (WIFSIGNALED (status))   // (macOS ends a program it doesn't trust as it starts: a downloaded app that was opened once by hand, its helpers not)
    {
       #if JUCE_MAC
        error = "MACOS STOPPED THE MP3 ENCODER (SIGNAL " + juce::String (WTERMSIG (status)) + "): INSTALL.TXT, \"EXPORT MP3\", SAYS HOW TO ALLOW IT";
       #else
        error = "THE MP3 ENCODER STOPPED HALFWAY (SIGNAL " + juce::String (WTERMSIG (status)) + ")";
       #endif
        return false;
    }
    if (! WIFEXITED (status) || WEXITSTATUS (status) != 0) { error = "THE MP3 ENCODER GAVE UP: " + said.fromLastOccurrenceOf ("\n", false, false).toUpperCase(); return false; }
    return true;
}
#endif
}

bool encode (const juce::File& wav, const juce::File& to, const Quality& q, const Tags& tags, const std::function<bool (double)>& progress, juce::String& error)
{
   #if JUCE_WINDOWS
    juce::ignoreUnused (wav, to, q, tags, progress); error = "THIS VERSION HAS NO MP3 ENCODER: RENDER WAV STILL WORKS"; return false;
   #else
    const auto lame = program(); if (! lame.existsAsFile()) { error = "THE MP3 ENCODER ISN'T IN THIS COPY OF THE APP: RENDER WAV STILL WORKS"; return false; }
    juce::int64 length = 0; int hz = 0;
    { juce::FileInputStream in (wav); if (in.openedOk()) { juce::MemoryBlock h; in.readIntoMemoryBlock (h, 4096); const auto* d = static_cast<const uint8_t*> (h.getData()); auto u32 = [d] (size_t a) { return (juce::uint32) d[a] | (juce::uint32) d[a + 1] << 8 | (juce::uint32) d[a + 2] << 16 | (juce::uint32) d[a + 3] << 24; }; int align = 0;
        for (size_t a = 12; a + 24 < h.getSize(); a += 8 + (size_t) u32 (a + 4) + (u32 (a + 4) & 1)) { if (memcmp (d + a, "fmt ", 4) == 0) { hz = (int) u32 (a + 12); align = d[a + 20] | d[a + 21] << 8; } if (memcmp (d + a, "data", 4) == 0) { if (align > 0) length = (juce::int64) u32 (a + 4) / align; break; } } } }
    if (hz <= 0 || length <= 0) { error = "THE SONG'S WAV DOESN'T READ"; return false; }
    const juce::TemporaryFile held ("tt.mp3"); const auto raw = held.getFile(); const auto next = to.getSiblingFile ("." + to.getFileNameWithoutExtension() + ".rendering.mp3");
    juce::StringArray a { lame.getFullPathName() }; if (q.kbps > 0) a.addArray ({ "--cbr", "-b", juce::String (q.kbps), "-q", "2" }); else a.addArray ({ "-V", "0" });
    a.addArray ({ "--noreplaygain", "--nohist", "--disptime", "0.2", wav.getFullPathName(), raw.getFullPathName() });
    juce::String said; if (! run (a, progress, said, error)) return false;
    juce::MemoryBlock b; if (! raw.loadFileAsData (b)) { error = "THE MP3 ENCODER LEFT NOTHING"; return false; }
    const auto i = read (b);   // (whole, as asked, and as long as the song: LAME adds its own frame, and up to a few for its delay)
    if (! i.ok || i.hz != hz || i.channels != 2 || i.samples < length || i.samples > length + 1152 * 5 || (q.kbps > 0 && (i.minKbps != q.kbps || i.maxKbps != q.kbps)))
    { error = "THE MP3 CAME OUT WRONG (" + juce::String (i.hz) + " HZ, " + juce::String (i.frames) + " FRAMES): IT ISN'T KEPT"; return false; }
    if (! progress (1.0)) { error = "STOPPED"; return false; }
    bool ok = false; next.deleteFile(); { juce::FileOutputStream o (next); if (o.openedOk()) { writeTags (o, tags); ok = o.write (b.getData(), b.getSize()); o.flush(); ok = ok && o.getStatus().wasOk(); } }
    if (! ok || next.getSize() <= (juce::int64) b.getSize()) { next.deleteFile(); error = "COULDN'T WRITE IN " + to.getParentDirectory().getFullPathName() + " (IS THE FOLDER THERE, AND ROOM ON THE DISK?)"; return false; }
    if (! filesafe::replace (next, to)) { next.deleteFile(); error = "COULDN'T PUT " + to.getFileName() + " IN PLACE: WHAT WAS THERE IS AS IT WAS"; return false; }
    return true;
   #endif
}
}
