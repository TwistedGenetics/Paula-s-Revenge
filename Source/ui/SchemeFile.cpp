// Paula's Revenge - POLAR's colour schemes as files: see SchemeFile.h
#include "SchemeFile.h"
#include "../Prefs.h"

namespace prv::ui::schemefile
{
using namespace scheme;
namespace
{
    constexpr const char* kFormat = "Paula POLAR palette";
    constexpr int kVersion = 1;
    juce::String tidy (const juce::String& n) { return n.removeCharacters ("\r\n\t").trim().substring (0, 60).trim(); }
    juce::File fileOf (const juce::String& name) { return folder().getChildFile (juce::File::createLegalFileName (tidy (name)) + ".json"); }
    bool hex (const juce::var& v, juce::uint32& out)
    {
        if (! v.isString()) return false;
        const auto t = v.toString().trim(); if (t.length() != 7 || t[0] != '#' || ! t.substring (1).containsOnly ("0123456789abcdefABCDEF")) return false;
        out = 0xff000000u | (juce::uint32) t.substring (1).getHexValue32(); return true;
    }
}

juce::File folder() { return prv::prefs().getFile().getParentDirectory().getChildFile ("Colour Schemes"); }

juce::String write (const Scheme& s)
{
    auto* roles = new juce::DynamicObject();
    for (int r = 0; r < Roles; ++r) roles->setProperty (info (r).key, "#" + juce::String::toHexString ((int) (s.rgb[(size_t) r] & 0xffffffu)).paddedLeft ('0', 6));
    auto* o = new juce::DynamicObject();
    o->setProperty ("format", kFormat); o->setProperty ("version", kVersion); o->setProperty ("name", s.original() ? "POLAR original" : s.name); o->setProperty ("colours", juce::var (roles));
    return juce::JSON::toString (juce::var (o)) + "\n";
}

bool read (const juce::String& text, Scheme& out, juce::String& error)
{
    auto no = [&] (const juce::String& w) { error = w; return false; };
    if (text.length() > 100000) return no ("IT IS TOO BIG TO BE A PALETTE");
    juce::var v; if (juce::JSON::parse (text, v).failed() || v.getDynamicObject() == nullptr) return no ("IT ISN'T A PALETTE (NOT READABLE AS JSON)");
    if (v["format"].toString() != kFormat) return no ("IT ISN'T A PAULA POLAR PALETTE");
    if (! (v["version"].isInt() || v["version"].isInt64() || v["version"].isDouble()) || (double) v["version"] != (double) kVersion) return no ("IT IS VERSION " + v["version"].toString() + " - THIS APP READS VERSION " + juce::String (kVersion));
    const auto name = tidy (v["name"].toString()); if (! v["name"].isString() || name.isEmpty()) return no ("IT HAS NO NAME");
    const auto* roles = v["colours"].getDynamicObject(); if (roles == nullptr) return no ("IT HAS NO COLOURS");
    Scheme s; s.name = name; juce::StringArray missing, wrong;
    for (int r = 0; r < Roles; ++r)
    {
        const juce::Identifier k (info (r).key);
        if (! roles->hasProperty (k)) missing.add (juce::String (info (r).name).toUpperCase());
        else if (! hex (roles->getProperty (k), s.rgb[(size_t) r])) wrong.add (juce::String (info (r).name).toUpperCase());
    }
    if (! missing.isEmpty()) return no (juce::String (missing.size()) + (missing.size() == 1 ? " COLOUR IS" : " COLOURS ARE") + " MISSING: " + missing.joinIntoString (", ").substring (0, 90));
    if (! wrong.isEmpty()) return no ("NOT A COLOUR (#RRGGBB): " + wrong.joinIntoString (", ").substring (0, 90));
    if (roles->getProperties().size() != Roles) return no ("IT HAS " + juce::String (roles->getProperties().size()) + " COLOURS - A PALETTE HAS " + juce::String ((int) Roles));
    out = s; return true;
}

juce::StringArray saved()
{
    juce::StringArray names;
    for (const auto& f : folder().findChildFiles (juce::File::findFiles, false, "*.json")) { Scheme s; juce::String e; if (read (f.loadFileAsString(), s, e) && fileOf (s.name) == f) names.add (s.name); }
    names.sortNatural(); return names;
}
bool load (const juce::String& name, Scheme& out, juce::String& error)
{
    const auto f = fileOf (name); if (! f.existsAsFile()) { error = "IT ISN'T THERE ANY MORE"; return false; }
    return read (f.loadFileAsString(), out, error);
}
bool save (const Scheme& s, juce::String& error)
{
    if (tidy (s.name).isEmpty()) { error = "A SCHEME NEEDS A NAME"; return false; }
    if (! folder().createDirectory().wasOk()) { error = "COULDN'T MAKE ITS FOLDER"; return false; }
    auto t = s; t.name = tidy (s.name);
    juce::TemporaryFile tmp (fileOf (t.name));   // (the old one stays until the new one is all there)
    if (! tmp.getFile().replaceWithText (write (t)) || ! tmp.overwriteTargetFileWithTemporary()) { error = "COULDN'T WRITE IT"; return false; }
    return true;
}
bool rename (const juce::String& from, const juce::String& to, juce::String& error)
{
    Scheme s; if (! load (from, s, error)) return false;
    const auto n = tidy (to); if (n.isEmpty()) { error = "A SCHEME NEEDS A NAME"; return false; }
    if (n == from) return true;
    if (fileOf (n) != fileOf (from) && fileOf (n).existsAsFile()) { error = "THERE IS ALREADY ONE CALLED " + n.toUpperCase(); return false; }
    s.name = n; if (! save (s, error)) return false;
    if (fileOf (n) != fileOf (from) && fileOf (n).getFullPathName().compareIgnoreCase (fileOf (from).getFullPathName()) != 0) fileOf (from).deleteFile();
    if (chosen() == from) choose (n);
    return true;
}
bool remove (const juce::String& name) { const bool ok = fileOf (name).moveToTrash() || fileOf (name).deleteFile(); if (ok && chosen() == name) choose ({}); return ok; }
juce::String freeName (const juce::String& wanted)
{
    const auto w = tidy (wanted).isEmpty() ? juce::String ("MY COLOURS") : tidy (wanted); auto n = w;
    for (int k = 2; fileOf (n).existsAsFile() || n.equalsIgnoreCase ("Original POLAR") || n.equalsIgnoreCase ("POLAR original"); ++k) n = w.substring (0, 36).trim() + " " + juce::String (k);
    return n;
}
juce::String chosen() { return prv::prefs().getValue ("polarScheme"); }
void choose (const juce::String& name) { if (name.isEmpty()) prv::prefs().removeValue ("polarScheme"); else prv::prefs().setValue ("polarScheme", name); prv::prefs().saveIfNeeded(); }
Scheme atStart (juce::String& said)
{
    const auto n = chosen(); if (n.isEmpty()) return originalPolar();
    Scheme s; juce::String e; if (load (n, s, e)) return s;
    said = "COLOUR SCHEME " + n.toUpperCase() + " COULDN'T BE READ (" + e + ") - ORIGINAL POLAR"; return originalPolar();
}
} // namespace prv::ui::schemefile
