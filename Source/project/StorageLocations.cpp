// Paula's Revenge - (PW-WP3) see StorageLocations.h
#include "StorageLocations.h"
#include "../Prefs.h"
#include "../SongFile.h"
#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#elif JUCE_MAC
 #include <sys/attr.h>
 #include <unistd.h>
#endif

namespace prv::storage
{
const std::vector<Info>& all()
{
    static const std::vector<Info> v {
        { Place::Songs,       "placeSongs",       "SONGS & PROJECTS",         "Where you last opened or saved a song", false, "Songs" },
        { Place::Samples,     "placeSamples",     "SAMPLES",                  "The folder you last looked in", false },
        { Place::Instruments, "placeInstruments", "INSTRUMENTS",              "", false, "Instruments" },
        { Place::Presets,     "placePresets",     "PRESETS (A COPY OF YOURS)", "", false, "Presets" },
        { Place::Exports,     "placeExports",     "EXPORTS & STEMS",          "Asks each time, starting where you last saved", false, "Exports" },
        { Place::Bounces,     "placeBounces",     "SAVED SAMPLES & BOUNCES",  "Asks each time, starting where you last saved", false, "Samples" },
        { Place::Backups,     "placeBackups",     "BACKUPS",                  "Off: only the crash-recovery autosave", false },
        { Place::Archives,    "placeArchives",    "PROJECT ARCHIVES",         "", false, "Archives" },
        { Place::Feedback,    "placeFeedback",    "FEEDBACK REPORTS",         "", false, "Feedback" },
        { Place::HelixTables, "helixTableFolder", "HELIX WAVETABLES",         "Not set", true },
        { Place::RomSounds,   "romFolder",        "ROM SOUNDS",               "Not set", true },
        { Place::DrumKits,    "placeDrumKits",    "DRUM LAB KITS",            "", false, "Drum Kits" },
        { Place::DrumPatterns, "placeDrumPatterns", "DRUM LAB PATTERNS",      "", false, "Drum Patterns" },
        { Place::Tables,      "placeTables",      "TABLES & TABLE BANKS",     "Asks each time, starting in your presets' folder", false, "Tables" },
        { Place::Schemes,     "placeSchemes",     "COLOUR SCHEMES",           "", false, "Colour Schemes" },
        { Place::Default,     "placeDefault",     "DEFAULT FOLDER",           "None: each kind goes to its own usual place, below", false } };
    return v;
}
const Info& info (Place p) { return all()[(size_t) p]; }

juce::File ownChoice (Place p)
{
    const auto v = prefs().getValue (info (p).key);
    return v.isNotEmpty() && juce::File::isAbsolutePath (v) ? juce::File (v) : juce::File();
}
bool fromDefault (Place p) { return info (p).sub != nullptr && ownChoice (p) == juce::File() && ownChoice (Place::Default) != juce::File(); }
juce::File chosen (Place p) { return fromDefault (p) ? ownChoice (Place::Default).getChildFile (info (p).sub) : ownChoice (p); }
juce::File ready (Place p)
{
    const auto f = folder (p);
    if (f != juce::File() && ! f.isDirectory() && (fromDefault (p) ? ownChoice (Place::Default).isDirectory() : ! isSet (p))) f.createDirectory();
    return f;
}
juce::File startAt (Place p, const juce::File& usual, juce::String& said)
{
    if (! isSet (p)) return usual;
    const auto f = ready (p); const auto st = checkFolder (f).state;
    if (st == State::Ready) return f;
    said = juce::String (info (p).name) + ": " + pretty (f).toUpperCase() + (st == State::NotConnected ? " IS ON A DRIVE THAT ISN'T CONNECTED" : st == State::CantWrite ? " CAN'T BE SAVED INTO" : " ISN'T THERE NOW") + " - STARTING IN " + (usual == juce::File() ? juce::String ("ANOTHER FOLDER") : pretty (usual).toUpperCase()) + " INSTEAD (FILE LOCATIONS CHANGES IT)";
    return usual;
}
juce::File standard (Place p)
{
    using F = juce::File;
    const auto docs = F::getSpecialLocation (F::userDocumentsDirectory);
    switch (p)
    {
        case Place::Instruments: return docs.getChildFile ("Paula's Revenge").getChildFile ("Instruments");
        case Place::Presets:     return docs.getChildFile ("Paula's Revenge").getChildFile ("Presets");
        case Place::Archives:    return docs.getChildFile ("Twisted Tracker Archives");
        case Place::DrumKits:     return instrumentFolder().getSiblingFile ("Drum Kits");
        case Place::DrumPatterns: return instrumentFolder().getSiblingFile ("Drum Patterns");
        case Place::Schemes:     return docs;
        case Place::Feedback:    return F::getSpecialLocation (F::userDesktopDirectory);
        default: return {};
    }
}
juce::File folder (Place p) { const auto c = chosen (p); return c != juce::File() ? c : standard (p); }
bool isSet (Place p) { return chosen (p) != juce::File(); }

juce::String pretty (const juce::File& f)
{
    const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
    const auto cloud = home.getChildFile ("Library/Mobile Documents/com~apple~CloudDocs");
    if (f == cloud) return "iCloud Drive";
    if (f.isAChildOf (cloud)) return "iCloud Drive / " + f.getRelativePathFrom (cloud).replace ("/", " / ");
    if (f.isAChildOf (home)) return "~/" + f.getRelativePathFrom (home).replaceCharacter ('\\', '/');
    if (f.getFullPathName().startsWith ("/Volumes/")) return f.getFullPathName().substring (9).replace ("/", " / ");
    return f.getFullPathName();
}
juce::String shown (Place p)
{
    const auto f = folder (p);
    return f != juce::File() ? pretty (f) : juce::String (info (p).unset);
}

Drive driveOf (const juce::File& f)
{
    Drive d;
   #if JUCE_WINDOWS
    const auto root = f.getFullPathName().substring (0, 3);
    const auto type = GetDriveTypeW (root.toWideCharPointer());
    d.external = type != DRIVE_FIXED;
    d.mounted = type != DRIVE_NO_ROOT_DIR && type != DRIVE_UNKNOWN;
    wchar_t name[128] {}; DWORD serial = 0;
    if (d.mounted && GetVolumeInformationW (root.toWideCharPointer(), name, 127, &serial, nullptr, nullptr, nullptr, 0)) { d.name = juce::String (name); d.id = juce::String::toHexString ((int) serial); }
    if (d.name.isEmpty()) d.name = root.substring (0, 2);
   #else
    const auto path = f.getFullPathName();
    for (const char* base : { "/Volumes/", "/media/", "/run/media/", "/mnt/" })
        if (path.startsWith (base))
        {
            d.external = true;
            d.name = path.fromFirstOccurrenceOf (base, false, false).upToFirstOccurrenceOf ("/", false, false);
            d.mounted = juce::File (base + d.name).isDirectory();
            break;
        }
    #if JUCE_MAC
    if (d.external && d.mounted)
    {
        struct attrlist al {}; al.bitmapcount = ATTR_BIT_MAP_COUNT; al.volattr = ATTR_VOL_INFO | ATTR_VOL_UUID;
        #pragma pack(push, 4)
        struct { uint32_t len; unsigned char uuid[16]; } r {};
        #pragma pack(pop)
        if (getattrlist (("/Volumes/" + d.name).toRawUTF8(), &al, &r, sizeof (r), 0) == 0) d.id = juce::String::toHexString (r.uuid, 16, 0);
    }
    #endif
   #endif
    return d;
}
juce::File findAgain (const juce::File& f, const juce::String& id)
{
   #if JUCE_MAC
    if (id.isEmpty() || ! f.getFullPathName().startsWith ("/Volumes/")) return {};
    const auto rest = f.getFullPathName().substring (9).fromFirstOccurrenceOf ("/", false, false);
    for (const auto& v : juce::File ("/Volumes").findChildFiles (juce::File::findDirectories, false))
        if (driveOf (v.getChildFile ("x")).id == id) return rest.isEmpty() ? v : v.getChildFile (rest);
   #else
    juce::ignoreUnused (f, id);
   #endif
    return {};
}

juce::String stateText (State s)
{
    switch (s)
    {
        case State::Ready: return "READY";
        case State::Standard: return "DEFAULT";
        case State::AsBefore: return "NOT SET";
        case State::NotConnected: return "NOT CONNECTED";
        case State::Gone: return "FOLDER MISSING";
        case State::CantWrite: return "CAN'T SAVE THERE";
        case State::Checking: break;
    }
    return "CHECKING...";
}
Status checkFolder (const juce::File& f)
{
    Status s;
    const auto d = driveOf (f);
    s.drive = d.name;
    if (d.external && ! d.mounted) s.state = State::NotConnected;
    else if (! f.isDirectory()) s.state = State::Gone;
    else s.state = f.hasWriteAccess() ? State::Ready : State::CantWrite;
    return s;
}
Status check (Place p)
{
    if (! isSet (p)) return { standard (p) != juce::File() ? State::Standard : State::AsBefore, {} };
    if (fromDefault (p) && ! chosen (p).isDirectory()) return checkFolder (ownChoice (Place::Default));   // (its folder is made when something is first saved)
    auto s = checkFolder (chosen (p));
    if (s.state == State::CantWrite && info (p).library) s.state = State::Ready;   // (only read from)
    return s;
}

juce::String whyNot (const juce::File& f)
{
    if (! f.isDirectory()) return "THAT ISN'T A FOLDER, OR IT ISN'T THERE NOW";
    const auto t = f.getNonexistentChildFile (".twisted-tracker-check", ".tmp", false);
    juce::String why;
    const char text[] = "Twisted Tracker checks that it can save here.";
    const bool ok = filesafe::writeTemp (t, text, sizeof (text) - 1, why);
    const bool gone = t.deleteFile() && ! t.exists();
    return ok && gone ? juce::String() : juce::String ("THE APP ISN'T ALLOWED TO SAVE FILES THERE");
}
bool set (Place p, const juce::File& f, juce::String& why)
{
    why = info (p).library ? (f.isDirectory() ? juce::String() : juce::String ("THAT ISN'T A FOLDER, OR IT ISN'T THERE NOW")) : whyNot (f);
    if (why.isNotEmpty()) return false;
    prefs().setValue (info (p).key, f.getFullPathName());
    prefs().setValue (juce::String (info (p).key) + "Drive", driveOf (f).id);
    prefs().saveIfNeeded();
    if (p == Place::Presets || p == Place::Default) { juce::String w; copyPresets (w); }
    return true;
}
void reset (Place p)
{
    prefs().removeValue (info (p).key);
    prefs().removeValue (juce::String (info (p).key) + "Drive");
    prefs().saveIfNeeded();
}
void resetAll() { for (const auto& i : all()) if (! i.library) reset (i.place); }

std::vector<std::pair<juce::String, juce::String>> presetFiles()
{
    std::vector<std::pair<juce::String, juce::String>> out;
    for (auto [key, name] : { std::pair<const char*, const char*> { "synthPresets", "Synth Presets.txt" }, { "fxPresets", "Effect Presets.txt" }, { "eqPresets", "EQ Presets.txt" }, { "tablePresets", "TABLE Presets.txt" } })
        if (const auto t = prefs().getValue (key); t.isNotEmpty()) out.emplace_back (name, t);
    return out;
}
bool copyPresets (juce::String& why)
{
    const auto dir = ready (Place::Presets);
    const auto files = presetFiles();
    if (files.empty()) return true;
    if (isSet (Place::Presets) ? ! dir.isDirectory() : ! dir.createDirectory()) { why = "THE PRESETS' FOLDER ISN'T THERE"; return false; }
    // (PW.12, ChatGPT's review) never over a file this app didn't write there itself: which file each list's copy went into, and what was in it then, is
    // remembered. A file with the same words is taken as the copy; one with other words (another computer's in a shared folder, one the owner changed, one that
    // was there before) stays exactly as it is, and the copy goes beside it under a name of its own
    static juce::CriticalSection one; const juce::ScopedLock lock (one);
    for (const auto& [name, text] : files)
    {
        const auto usual = dir.getChildFile (name); const auto key = "presetCopy " + name, words = sha256Of (text);
        const auto was = juce::StringArray::fromLines (prefs().getValue (key));
        const juce::File last = was.size() == 2 && juce::File::isAbsolutePath (was[0]) ? juce::File (was[0]) : juce::File();
        auto f = last.getParentDirectory() == dir ? last : usual;
        if (f.exists() && sha256Of (f) != words && ! (f == last && sha256Of (f) == was[1]))
        {
            if (sha256Of (usual) == words) f = usual;   // (the usual file says the same: that one)
            else for (int n = 2; ; ++n) if (f = dir.getChildFile (usual.getFileNameWithoutExtension() + " (" + juce::String (n) + ")" + usual.getFileExtension()); ! f.exists()) break;
        }
        if (! f.exists() || sha256Of (f) != words) { if (! filesafe::writeText (f, text, why)) return false; }
        if (f != last || was[1] != words) prefs().setValue (key, f.getFullPathName() + "\n" + words);
    }
    return true;
}
} // namespace prv::storage
