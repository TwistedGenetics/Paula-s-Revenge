// Twisted Tracker - (Production Workflow item 45, PW12; extends PF-022) BUGS & REQUESTS: the app-wide feedback notebook's entries, images and
// export, apart from its page (NotesPanel). The notebook stays one text file on this computer (whatever was written before is kept as it
// is); new entries are numbered across kinds - BUG 001, FEATURE 002, GUI 003 - under a session line that says when, the build, the
// computer, the skin and the song (written again only when one of those changes). An entry's images are files beside the notebook, named
// by the entry and never reused (BUG_001_1.png), referenced in the entry by an IMAGE: line - nothing goes into a song. EXPORT FEEDBACK ZIP
// packs the notebook, a metadata file and the images (named by their entries), and reads the ZIP back before saying it is done. Nothing
// is ever uploaded or sent: the owner decides where it goes.
#pragma once

#include <JuceHeader.h>

namespace prv::ui::feedback
{
struct Entry
{
    juce::String kind;          // "BUG", "FEATURE", "GUI"
    int number = 0;             // 1, 2, 3 ... across kinds
    juce::String title;         // the heading after the dash
    juce::String severity;      // its SEVERITY: line ("" when not given)
    juce::String session;       // the session line above it
    int firstLine = 0, lastLine = 0;    // its lines in the notebook (heading .. the line before the next heading or session)
    juce::StringArray images;   // its IMAGE: lines' file names, in order
    juce::String id() const { return kind + "_" + juce::String (number).paddedLeft ('0', 3); }   // "BUG_001"
};

std::vector<Entry> parse (const juce::String& text);
int nextNumber (const juce::String& text);                       // one more than the highest numbered entry (1 for none)
const Entry* entryAtLine (const std::vector<Entry>&, int line);  // the entry a line is in (null: none - before the first, an old note)

// what a session line says (and the key that decides whether a new one is needed)
struct Session { juce::String when, build, platform, skin, song; juce::String key() const { return build + "|" + platform + "|" + skin + "|" + song; } };
juce::String sessionLine (const Session&);
// the text a new entry adds at the end: its session line when needed (none written yet, or the build / computer / skin / song changed), then
// its heading and its fields (a BUG asks for steps, expected and actual; a FEATURE or GUI for its description)
juce::String newEntryText (const juce::String& existing, const juce::String& kind, int number, const Session&);

// images: the notebook's folder's "Feedback Images"; checked before they are kept - PNG or JPEG (WebP where this computer can read it; JUCE
// can't, so it says so), at most kMaxBytes and kMaxSide pixels a side, and it must decode
constexpr int64_t kMaxBytes = 25 * 1024 * 1024;
constexpr int kMaxSide = 12000;
juce::File imagesFolder (const juce::File& notebook);
struct Added { bool ok = false; juce::String stored, why; int width = 0, height = 0; };
Added addImageFile (const juce::File& notebook, const juce::File& source, const Entry&);
Added addImageData (const juce::File& notebook, const juce::MemoryBlock& data, const juce::String& ext, const Entry&);   // (a capture, a paste)
// the image taken out of the entry's text by the caller; its file moved into Feedback Images/Removed (never deleted: it was the owner's)
bool retireImage (const juce::File& notebook, const juce::String& stored);
// a small copy for the page, made on demand and kept in a bounded cache (kThumbCache); a missing or unreadable file: an invalid image
constexpr int kThumbCache = 24;
juce::Image thumbnail (const juce::File& notebook, const juce::String& stored, int maxSide);
void clearThumbnails();
int thumbnailsCached();   // (tests)

// EXPORT FEEDBACK ZIP: Feedback.txt, Report_Metadata.json, Images/<ID>_<Title>[_n].<ext>; read back and compared before it reports success
// (a ZIP that doesn't read back whole is deleted). Returns the ZIP, or an invalid file with why
juce::File exportZip (const juce::String& text, const juce::File& notebook, const juce::File& folder, const Session& now, juce::String& why);
juce::String zipImageName (const Entry&, int index, const juce::String& ext);   // "Images/BUG_001_Mixer.png" (index 0), "..._2.png"
} // namespace prv::ui::feedback
