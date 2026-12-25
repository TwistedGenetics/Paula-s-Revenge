// Paula's Revenge - (PW-WP3) see Installer.h
#include "Installer.h"
#include "ZipStream.h"
#ifndef PRV_PROJECT_TEST
 #include "../Diagnostics.h"
#else
 namespace prv { static juce::String buildLabel() { return "test"; } }
#endif
#include <map>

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
    o->setProperty ("file", name); o->setProperty ("sha256", sha256); o->setProperty ("bytes", bytes); o->setProperty ("version", version); o->setProperty ("commit", commit);
    o->setProperty ("platform", platform); o->setProperty ("architecture", architecture); o->setProperty ("signing", signing); o->setProperty ("verified", verified); o->setProperty ("how", how);
    return juce::var (o);
}
Installer storedInstaller (bool checkFile)
{
    const auto dir = storeFor();
    const auto v = juce::JSON::parse (dir.getChildFile ("installer.json"));
    Installer i;
    if (! v.isObject()) return i;
    i.name = v["file"].toString(); i.sha256 = v["sha256"].toString(); i.bytes = (juce::int64) v["bytes"]; i.version = v["version"].toString(); i.commit = v["commit"].toString();
    i.platform = v["platform"].toString(); i.architecture = v["architecture"].toString(); i.signing = v["signing"].toString(); i.verified = (bool) v["verified"]; i.how = v["how"].toString();
    if (filesafe::unsafeName (i.name).isNotEmpty()) return {};
    i.file = dir.getChildFile (i.name);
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

static juce::String run (const juce::StringArray& cmd, int ms)
{
    juce::ChildProcess p;
    if (! p.start (cmd)) return {};
    if (! p.waitForProcessToFinish (ms)) { p.kill(); return {}; }
    return p.readAllProcessOutput().trim();
}

bool addInstaller (const juce::File& f, bool evenUnverified, Installer& out, juce::String& why, const StopFn& stop)
{
    if (! f.existsAsFile()) { why = "THAT FILE ISN'T THERE"; return false; }
    Installer i;
    i.name = juce::File::createLegalFileName (f.getFileName()); i.version = appVersion(); i.commit = appCommit(); i.platform = appPlatform(); i.architecture = appArchitecture(); i.bytes = f.getSize();
    const auto app = runningApp();
    auto tmp = juce::File::createTempFile ("installer");   // (a place of its own; the file name is only a unique name)
    tmp.deleteFile(); tmp.createDirectory();
    struct Clear { juce::File d; juce::String mount; ~Clear() { if (mount.isNotEmpty()) run ({ "/usr/bin/hdiutil", "detach", mount, "-force" }, 30000); d.deleteRecursively(); } } clear { tmp, {} };
    juce::Array<juce::File> apps;
    if (f.hasFileExtension ("dmg"))
    {
       #if JUCE_MAC
        const auto m = tmp.getChildFile ("image");
        m.createDirectory();
        clear.mount = m.getFullPathName();
        run ({ "/usr/bin/hdiutil", "attach", f.getFullPathName(), "-readonly", "-nobrowse", "-noautoopen", "-mountpoint", m.getFullPathName() }, 120000);
        apps = m.findChildFiles (juce::File::findDirectories, false, "*.app");
        if (apps.isEmpty()) i.how = "the disk image couldn't be opened, or holds no app";
       #else
        i.how = "a Mac disk image can't be looked into on this computer";
       #endif
    }
    else if (f.hasFileExtension ("zip"))
    {
        ZipReader z;
        juce::String w;
        if (! z.open (f, w)) i.how = "the ZIP couldn't be read: " + w.toLowerCase();
        else
        {
            const auto d = tmp.getChildFile ("app");
            bool ok = d.createDirectory();
            juce::int64 total = 0;
            for (const auto& e : z.entries()) total += e.size;
            ok = ok && total < ((juce::int64) 4 << 30) && total + (64 << 20) < tmp.getBytesFreeOnVolume();
            for (const auto& e : z.entries())
            {
                if (! ok) break;
                const auto to = d.getChildFile (e.path);
                if (e.folder) { ok = to.createDirectory(); continue; }
                ok = to.getParentDirectory().createDirectory();
                juce::FileOutputStream o (to);
                ok = ok && o.openedOk() && z.read (e, [&o] (const void* p, size_t n) { return o.write (p, n); }, w, stop);
            }
            if (! ok) i.how = "the ZIP couldn't be unpacked to compare it";
            else if (app.hasFileExtension ("app")) apps = d.findChildFiles (juce::File::findDirectories, false, "*.app");
            else { apps.add (d); if (const auto in = d.findChildFiles (juce::File::findFilesAndDirectories, false); in.size() == 1 && in[0].isDirectory()) apps.set (0, in[0]); }
        }
    }
    else i.how = "this kind of installer can't be looked into, so it couldn't be compared";
    for (const auto& a : apps)
    {
        i.verified = sameTree (app, a, i.how, stop);
       #if JUCE_MAC
        const auto check = run ({ "/usr/bin/codesign", "--verify", "--deep", "--strict", a.getFullPathName() }, 60000);
        const auto who = run ({ "/usr/bin/codesign", "-dv", "--verbose=2", a.getFullPathName() }, 60000);
        juce::StringArray keep;
        for (const auto& l : juce::StringArray::fromLines (who)) if (l.startsWith ("Identifier=") || l.startsWith ("Signature=") || l.startsWith ("Authority=") || l.startsWith ("TeamIdentifier=") || l.startsWith ("CDHash=")) keep.add (l);
        i.signing = (check.isEmpty() ? juce::String ("signature valid") : "signature not valid: " + check.upToFirstOccurrenceOf ("\n", false, false).substring (0, 200)) + (keep.isEmpty() ? juce::String() : "; " + keep.joinIntoString (", "));
        if (check.isNotEmpty()) i.verified = false;
       #endif
        if (i.verified) break;
    }
    if (stop && stop()) { why = "STOPPED"; return false; }
    if (! i.verified && i.how.isEmpty()) i.how = "it isn't the app that is running";
    if (! i.verified && ! evenUnverified) { out = i; why = "NOT VERIFIED: " + i.how.toUpperCase(); return false; }
    const auto dir = storeFor();
    if (! dir.createDirectory()) { why = "COULDN'T MAKE " + dir.getFullPathName(); return false; }
    const auto to = dir.getChildFile (i.name);
    if (to != f) { to.deleteFile(); if (! filesafe::copyNew (f, to, why, stop, &i.sha256)) return false; }
    else i.sha256 = sha256Of (f, stop);
    i.file = to;
    if (! filesafe::writeText (dir.getChildFile ("installer.json"), juce::JSON::toString (i.toJson()), why)) return false;
    out = i;
    return true;
}
} // namespace prv
