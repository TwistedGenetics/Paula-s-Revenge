// Paula's Revenge - (PW-WP3) see Installer.h
#include "Installer.h"
#include "ZipStream.h"
#ifndef PRV_PROJECT_TEST
 #include "../Diagnostics.h"
#else
 namespace prv { static juce::String buildLabel() { return "test"; } }
#endif
#include <map>
#if ! JUCE_WINDOWS
 #include <cerrno>
 #include <csignal>
 #include <fcntl.h>
 #include <spawn.h>
 #include <sys/wait.h>
 #include <unistd.h>
 #if JUCE_MAC
  #include <crt_externs.h>
  #define environ (*_NSGetEnviron())
 #else
  extern char** environ;
 #endif
#endif

namespace prv
{
#ifndef PRV_GIT_COMMIT
 #define PRV_GIT_COMMIT "unknown"
#endif
#ifndef JucePlugin_VersionString
 #define JucePlugin_VersionString "0"
#endif
juce::String appVersion() { return juce::String (JucePlugin_VersionString) + (buildLabel().isEmpty() ? juce::String() : "-" + buildLabel()); }
juce::String appCommit() { return PRV_GIT_COMMIT; }
juce::String appPlatform()
{
   #if JUCE_MAC
    return "macOS";
   #elif JUCE_WINDOWS
    return "Windows";
   #else
    return "Linux";
   #endif
}
juce::String appArchitecture()
{
   #if JUCE_ARM
    return "Apple Silicon / ARM";
   #else
    return "Intel / x86-64";
   #endif
}
juce::File& installerStore()
{
    static juce::File f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Paula's Revenge").getChildFile ("Installers");
    return f;
}
juce::File runningApp()
{
    const auto app = juce::File::getSpecialLocation (juce::File::currentApplicationFile);
    return app.isDirectory() ? app : app.getParentDirectory();
}
static juce::File storeFor() { return installerStore().getChildFile (juce::File::createLegalFileName (appVersion() + " " + appCommit() + " " + appPlatform())); }

juce::var Installer::toJson() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("file", name); if (folder.isNotEmpty()) o->setProperty ("folder", folder); o->setProperty ("sha256", sha256); o->setProperty ("bytes", bytes); o->setProperty ("version", version); o->setProperty ("commit", commit);
    o->setProperty ("platform", platform); o->setProperty ("architecture", architecture); o->setProperty ("signing", signing); o->setProperty ("verified", verified); o->setProperty ("how", how);
    return juce::var (o);
}
Installer storedInstaller (bool checkFile)
{
    const auto dir = storeFor();
    juce::var v;
    Installer i;
    const auto list = dir.getChildFile ("installer.json");
    if (! list.existsAsFile() || list.getSize() > 65536 || ! filesafe::parseJson (list.loadFileAsString(), v) || ! v.isObject()) return i;
    i.name = v["file"].toString(); i.folder = v["folder"].toString(); i.sha256 = v["sha256"].toString(); if (! filesafe::wholeNumber (v["bytes"], i.bytes)) return {}; i.version = v["version"].toString(); i.commit = v["commit"].toString();
    i.platform = v["platform"].toString(); i.architecture = v["architecture"].toString(); i.signing = v["signing"].toString(); i.verified = (bool) v["verified"]; i.how = v["how"].toString();
    if (filesafe::unsafeName (i.name).isNotEmpty() || i.name.containsChar ('/') || i.folder.containsChar ('/') || (i.folder.isNotEmpty() && filesafe::unsafeName (i.folder).isNotEmpty())) return {};
    i.file = (i.folder.isEmpty() ? dir : dir.getChildFile (i.folder)).getChildFile (i.name);   // (no folder: kept by WP3's first version)
    if (i.file.getSize() != i.bytes || i.sha256.length() != 64 || (checkFile && sha256Of (i.file) != i.sha256)) return {};
    return i;
}

bool sameTree (const juce::File& a, const juce::File& b, juce::String& how, const StopFn& stop)
{
    struct Item { juce::String kind; juce::int64 size = 0; juce::File file; };
    auto list = [] (const juce::File& root)
    {
        std::map<juce::String, Item> m;
        for (const auto& e : juce::RangedDirectoryIterator (root, true, "*", juce::File::findFilesAndDirectories, juce::File::FollowSymlinks::no))
        {
            const auto f = e.getFile();
            const auto rel = f.getFullPathName().substring (root.getFullPathName().length() + 1).replaceCharacter ('\\', '/');
            if (f.getFileName() == ".DS_Store") continue;
            if (f.isSymbolicLink()) m[rel] = { "link " + f.getNativeLinkedTarget(), 0, f };
            else if (f.isDirectory()) m[rel] = { "folder", 0, f };
            else m[rel] = { "file", f.getSize(), f };
        }
        return m;
    };
    const auto x = list (a), y = list (b);
    if (x.empty() || y.empty()) { how = "nothing to compare"; return false; }
    for (const auto& [n, i] : x) { const auto it = y.find (n); if (it == y.end()) { how = n + " is only in one of them"; return false; } if (i.kind != it->second.kind || i.size != it->second.size) { how = n + " differs"; return false; } }
    for (const auto& [n, i] : y) { juce::ignoreUnused (i); if (x.count (n) == 0) { how = n + " is only in one of them"; return false; } }
    int files = 0;
    for (const auto& [n, i] : x)
        if (i.kind == "file")
        {
            const auto h = sha256Of (i.file, stop);
            if (h.isEmpty() || h != sha256Of (y.at (n).file, stop)) { how = stop && stop() ? juce::String ("stopped") : n + " differs"; return false; }
            ++files;
        }
    how = "all " + juce::String (files) + " files of the app in it are the same as the app that made this archive";
    return true;
}

std::function<ToolRun (const juce::StringArray&, int)>& installerTools() { static std::function<ToolRun (const juce::StringArray&, int)> f; return f; }
static bool haveMacTools()
{
   #if JUCE_MAC
    return true;
   #else
    return (bool) installerTools();   // (tests: the Mac's tools, played by the test)
   #endif
}
// (not juce::ChildProcess: that answers 0 for a tool that was killed by a signal, which would read as "valid")
static ToolRun run (const juce::StringArray& cmd, int ms)
{
    if (auto& t = installerTools()) return t (cmd, ms);
    return runTool (cmd, ms);
}
ToolRun runTool (const juce::StringArray& cmd, int ms)
{
    ToolRun r;
   #if JUCE_WINDOWS
    juce::ignoreUnused (cmd, ms);   // (none is needed there)
   #else
    int fd[2];
    if (cmd.isEmpty() || pipe (fd) != 0) return r;
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init (&fa);
    posix_spawn_file_actions_addopen (&fa, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_adddup2 (&fa, fd[1], 1);
    posix_spawn_file_actions_adddup2 (&fa, fd[1], 2);
    posix_spawn_file_actions_addclose (&fa, fd[0]);
    posix_spawn_file_actions_addclose (&fa, fd[1]);
    std::vector<std::string> words;
    for (const auto& c : cmd) words.push_back (c.toStdString());
    std::vector<char*> argv;
    for (auto& w : words) argv.push_back (w.data());
    argv.push_back (nullptr);
    pid_t pid = 0;
    r.started = posix_spawn (&pid, argv[0], &fa, nullptr, argv.data(), environ) == 0;
    posix_spawn_file_actions_destroy (&fa);
    close (fd[1]);
    fcntl (fd[0], F_SETFL, O_NONBLOCK);
    std::string said;
    auto take = [&] { char b[4096]; for (ssize_t n; (n = ::read (fd[0], b, sizeof b)) > 0;) if (said.size() < 200000) said.append (b, (size_t) n); };
    const auto from = juce::Time::getMillisecondCounter();
    for (int state = 0; r.started;)
    {
        take();   // (as it runs: a full pipe would hold the tool up)
        const auto w = waitpid (pid, &state, WNOHANG);
        if (w == pid) { take(); if (WIFEXITED (state)) { r.finished = true; r.exitCode = WEXITSTATUS (state); } break; }   // (killed by a signal: never "finished")
        if (w < 0 && errno != EINTR) break;
        if (juce::Time::getMillisecondCounter() - from > (juce::uint32) ms) { ::kill (pid, SIGKILL); while (waitpid (pid, &state, 0) < 0 && errno == EINTR) {} break; }
        juce::Thread::sleep (5);
    }
    close (fd[0]);
    r.output = juce::String::fromUTF8 (said.data(), (int) said.size()).trim();
   #endif
    return r;
}

// a disk image, looked into at a place of our own; only what we mounted there is ever let go
struct Mounted
{
    juce::File at;
    bool ours = false;
    bool open (const juce::File& image, const juce::File& where, juce::String& how)
    {
        at = where;
        if (! at.createDirectory()) { how = "there was no room to look into the disk image"; return false; }
        const auto r = run ({ "/usr/bin/hdiutil", "attach", image.getFullPathName(), "-readonly", "-nobrowse", "-noautoopen", "-mountpoint", at.getFullPathName() }, 120000);
        if (r.good()) { ours = true; return true; }
        ours = r.started && ! r.finished && at.getNumberOfChildFiles (juce::File::findFilesAndDirectories) > 0;   // (stopped waiting, but it did mount: ours to let go)
        how = ! r.started ? "the Mac's disk image tool couldn't be started" : ! r.finished ? "opening the disk image took too long" : "the disk image couldn't be opened";
        return false;
    }
    ~Mounted() { if (ours) run ({ "/usr/bin/hdiutil", "detach", at.getFullPathName(), "-force" }, 30000); }
};

static bool unpack (const juce::File& zip, const juce::File& d, juce::String& how, const StopFn& stop)
{
    ZipReader z;
    juce::String w;
    if (! z.open (zip, w)) { how = "the ZIP couldn't be read: " + w.toLowerCase(); return false; }
    juce::int64 total = 0;
    bool ok = d.createDirectory();
    for (const auto& e : z.entries()) ok = ok && filesafe::addTo (total, e.size);
    ok = ok && total < ((juce::int64) 4 << 30) && total + (64 << 20) < d.getBytesFreeOnVolume();
    for (const auto& e : z.entries())
    {
        if (! ok) break;
        const auto to = d.getChildFile (e.path);
        if (e.folder) { ok = to.createDirectory(); continue; }
        ok = to.isAChildOf (d) && to.getParentDirectory().createDirectory();
        juce::FileOutputStream o (to);
        ok = ok && o.openedOk() && z.read (e, [&o] (const void* p, size_t n) { return o.write (p, n); }, w, stop);
        o.flush();
        ok = ok && ! o.getStatus().failed();
    }
    if (! ok) how = "the ZIP couldn't be unpacked to compare it";
    return ok;
}

// what the system says about an app's signature: "valid" only when its own check ran to the end and said so. Silence proves nothing
static bool signatureOf (const juce::File& app, juce::String& said)
{
    const auto check = run ({ "/usr/bin/codesign", "--verify", "--deep", "--strict", app.getFullPathName() }, 60000);
    const auto who = run ({ "/usr/bin/codesign", "-dv", "--verbose=2", app.getFullPathName() }, 60000);
    juce::StringArray keep;
    if (who.good()) for (const auto& l : juce::StringArray::fromLines (who.output)) if (l.startsWith ("Identifier=") || l.startsWith ("Signature=") || l.startsWith ("Authority=") || l.startsWith ("TeamIdentifier=") || l.startsWith ("CDHash=")) keep.add (l);
    said = check.good() ? juce::String ("signature valid")
         : ! check.started ? juce::String ("signature not checked: the Mac's tool couldn't be started")
         : ! check.finished ? juce::String ("signature not checked: it took too long")
         : "signature not valid: " + (check.output.isEmpty() ? "code " + juce::String (check.exitCode) : check.output.upToFirstOccurrenceOf ("\n", false, false).substring (0, 200));
    if (! keep.isEmpty()) said << "; " << keep.joinIntoString (", ");
    return check.good();
}

bool addInstaller (const juce::File& f, bool evenUnverified, Installer& out, juce::String& why, const StopFn& stop)
{
    if (! f.existsAsFile()) { why = "THAT FILE ISN'T THERE"; return false; }
    const auto dir = storeFor();
    if (! dir.createDirectory()) { why = "COULDN'T MAKE " + dir.getFullPathName(); return false; }
    Installer i;
    i.name = juce::File::createLegalFileName (f.getFileName()); i.version = appVersion(); i.commit = appCommit(); i.platform = appPlatform(); i.architecture = appArchitecture();
    if (filesafe::unsafeName (i.name).isNotEmpty()) i.name = "Installer" + f.getFileExtension();
    // our own copy first, in a new folder of its own: what is looked into below, what is hashed and what goes in an archive are the same
    // bytes, whatever becomes of the file that was picked. The one kept until now stays in use until this one is in place
    i.folder = juce::Uuid().toString().substring (0, 16);
    const auto mine = dir.getChildFile (i.folder);
    struct Clear { juce::File d; ~Clear() { if (d != juce::File()) d.deleteRecursively(); } };
    if (! mine.createDirectory()) { why = "COULDN'T MAKE " + mine.getFullPathName(); return false; }
    Clear unlessKept { mine };
    i.file = mine.getChildFile (i.name);
    if (! filesafe::copyNew (f, i.file, why, stop, &i.sha256)) return false;
    i.bytes = i.file.getSize();
    const auto app = runningApp();
    const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Twisted Tracker " + juce::Uuid().toString());
    if (! tmp.createDirectory()) { why = "COULDN'T MAKE A WORKING FOLDER"; return false; }
    Clear work { tmp };
    {
        Mounted image;   // (let go before the working folder is cleared)
        juce::Array<juce::File> apps;
        const bool dmg = i.file.hasFileExtension ("dmg");
        if (dmg && ! haveMacTools()) i.how = "a Mac disk image can't be looked into on this computer";
        else if (dmg) { if (image.open (i.file, tmp.getChildFile ("image"), i.how)) { apps = image.at.findChildFiles (juce::File::findDirectories, false, "*.app"); if (apps.isEmpty()) i.how = "the disk image holds no app"; } }
        else if (i.file.hasFileExtension ("zip"))
        {
            const auto d = tmp.getChildFile ("app");
            if (unpack (i.file, d, i.how, stop))
            {
                if (app.hasFileExtension ("app")) apps = d.findChildFiles (juce::File::findDirectories, false, "*.app");
                else { apps.add (d); if (const auto in = d.findChildFiles (juce::File::findFilesAndDirectories, false); in.size() == 1 && in[0].isDirectory()) apps.set (0, in[0]); }
            }
        }
        else i.how = "this kind of installer can't be looked into, so it couldn't be compared";
        for (const auto& a : apps)
        {
            i.verified = sameTree (app, a, i.how, stop);
            if (haveMacTools() && ! signatureOf (a, i.signing)) { if (i.verified) i.how << ", but its signature wasn't confirmed (" << i.signing.upToFirstOccurrenceOf (";", false, false) << ")"; i.verified = false; }
            if (i.verified) break;
        }
    }
    if (stop && stop()) { why = "STOPPED"; return false; }
    if (! i.verified && i.how.isEmpty()) i.how = "it isn't the app that is running";
    if (! i.verified && ! evenUnverified) { out = i; out.file = juce::File(); why = "NOT VERIFIED: " + i.how.toUpperCase(); return false; }
    if (sha256Of (i.file) != i.sha256) { why = "THE COPY CHANGED WHILE IT WAS LOOKED INTO"; return false; }
    const auto before = storedInstaller();
    if (! filesafe::writeText (dir.getChildFile ("installer.json"), juce::JSON::toString (i.toJson()), why)) return false;   // (one step: from here on the new one is the one kept)
    unlessKept.d = juce::File();
    if (before.file.isAChildOf (dir) && before.file != i.file) { if (before.folder.isEmpty()) before.file.deleteFile(); else before.file.getParentDirectory().deleteRecursively(); }
    out = i;
    return true;
}
} // namespace prv
