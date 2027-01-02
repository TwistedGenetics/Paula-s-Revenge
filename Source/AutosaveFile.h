// Paula's Revenge - writing an autosave safely, and finding one to recover (PR-SW-004, NEW-011, NEW-012, NEW-013)
// Used by Autosave.h (the app) and tested by Tests/FileTest.cpp. Nothing here runs on the audio thread: writes happen on
// the autosave's worker thread, recovery on the message thread.
#pragma once

#include <JuceHeader.h>
#include "SongFile.h"
#include "engine/StretchSync.h"
#include <filesystem>
#include <functional>
#include <vector>

namespace prv
{
// The files in the autosave folder:
//   autosave.prv / autosave.txt                    the newest autosave and what it is (its song's file, its session)
//   autosave-previous.prv / autosave-previous.txt  the one before it (the spare)
//   *.tmp                                          being written; never read, cleared by the next write
// Each .txt holds "from=<the song's own file>" and "session=<when the app session that wrote it started>". (Before
// NEW-013 autosave.txt held the file name alone; that still reads, as a session we can't name.)

// the steps of a write, in order - a failure names the step (and tests make each one fail on purpose)
// (ReplaceLabel / ReplaceSpareLabel, Private Beta 2: the label that goes with the newest / the spare - NEW-023)
enum class AutosaveStep { None = 0, Folder, Pack, WriteTemp, VerifyTemp, FinishSpare, CopySpare, ReplaceNewest, ReplaceSpare, ReplaceLabel, ReplaceSpareLabel, Count };
inline const char* autosaveStepText (AutosaveStep s)
{
    switch (s)
    {
        case AutosaveStep::Folder:        return "COULDN'T MAKE THE AUTOSAVE FOLDER";
        case AutosaveStep::Pack:          return "COULDN'T PACK THE SONG";
        case AutosaveStep::WriteTemp:     return "COULDN'T WRITE THE FILE (DISK FULL?)";
        case AutosaveStep::VerifyTemp:    return "THE FILE WRITTEN DIDN'T READ BACK";
        case AutosaveStep::FinishSpare:   return "COULDN'T FINISH UPDATING THE SPARE";
        case AutosaveStep::CopySpare:     return "COULDN'T COPY THE LAST AUTOSAVE TO THE SPARE";
        case AutosaveStep::ReplaceSpare:  return "COULDN'T REPLACE THE SPARE";
        case AutosaveStep::ReplaceNewest: return "COULDN'T PUT THE NEW AUTOSAVE IN PLACE";
        case AutosaveStep::ReplaceLabel:      return "COULDN'T LABEL THE NEW AUTOSAVE";
        case AutosaveStep::ReplaceSpareLabel: return "COULDN'T LABEL THE SPARE";
        default:                          return "";
    }
}
// (tests only) return true to make that step fail as if the disk had refused; empty in the app
inline std::function<bool (AutosaveStep)>& autosaveFaultHook() { static std::function<bool (AutosaveStep)> f; return f; }

namespace autosave_detail
{
    inline bool injected (AutosaveStep s) { auto& f = autosaveFaultHook(); return f && f (s); }
    inline std::filesystem::path fsPath (const juce::File& f)
    {
       #if JUCE_WINDOWS
        return std::filesystem::path (f.getFullPathName().toWideCharPointer());
       #else
        return std::filesystem::path (f.getFullPathName().toStdString());
       #endif
    }
    // one rename that replaces the target in a single step (POSIX rename; MoveFileEx with REPLACE_EXISTING on Windows):
    // the target is the old file or the new one, never missing. (juce::File::moveFileTo deletes the target first.)
    inline bool replaceAtomically (const juce::File& from, const juce::File& to)
    {
        std::error_code ec;
        std::filesystem::rename (fsPath (from), fsPath (to), ec);
        return ! ec;
    }
    // written and flushed to the disk (FileOutputStream::flush syncs it), then its size checked
    inline bool writeWhole (const juce::File& f, const void* data, size_t n)
    {
        f.deleteFile();
        {
            juce::FileOutputStream os (f);
            if (! os.openedOk() || ! os.write (data, n)) return false;
            os.flush();
            if (os.getStatus().failed()) return false;
        }
        return f.getSize() == (juce::int64) n;
    }
    // (NEW-021) the shape of what was written, checked on what reads back: every block's length, the song list, every sample's
    // length (both sides). Cheap (no second packing); a writer / reader disagreement - a length the reader caps, a section it
    // skips - fails the save before it replaces anything, instead of making a file that reads back as something else
    inline bool sameShape (const Song& wrote, const Song& read, juce::String& why)
    {
        if (read.incompleteFile) { why = "IT ENDS EARLY"; return false; }
        if (read.blocks.size() != wrote.blocks.size() || read.sequence.size() != wrote.sequence.size()) { why = "BLOCKS OR SONG LIST DIFFER"; return false; }
        for (size_t b = 0; b < wrote.blocks.size(); ++b)
            if (read.blocks[b].lines != wrote.blocks[b].lines) { why = "BLOCK " + juce::String ((int) b) + "'S LENGTH DIFFERS"; return false; }
        for (size_t i = 0; i < wrote.instruments.size(); ++i)
        {
            // (NEW-128) of a stretched sample the file holds the original, not what plays: compared with that, such a song could never be saved
            const auto& w = wrote.instruments[i]; const bool src = stretch::savesSource (w); const auto& l = src ? w.stretchSrc.data : w.data; const auto& r = src ? w.stretchSrc.dataR : w.dataR;
            if (read.instruments[i].data.size() != l.size() || read.instruments[i].dataR.size() != r.size())
            { why = "INSTRUMENT " + juce::String ((int) i + 1) + "'S SAMPLE LENGTH DIFFERS"; return false; }
        }
        return true;
    }
    inline bool readsAsSong (const juce::File& f, juce::String* error = nullptr, const Song* wrote = nullptr)
    {
        juce::MemoryBlock mb;
        if (! f.loadFileAsData (mb) || mb.getSize() == 0) { if (error) *error = "EMPTY OR UNREADABLE FILE"; return false; }
        auto sHeld = std::make_unique<Song>(); auto& s = *sHeld; juce::String e;
        if (! readSong (mb.getData(), mb.getSize(), s, e)) { if (error) *error = e.isEmpty() ? juce::String ("NOT A SONG") : e; return false; }
        if (wrote != nullptr && ! sameShape (*wrote, s, e)) { if (error) *error = "IT READS BACK DIFFERENTLY (" + e + ")"; return false; }
        return true;
    }
    inline juce::String infoText (const juce::String& from, const juce::String& session)
    {
        return "from=" + from + "\nsession=" + session + "\n";
    }
    // (NEW-023) a song file and its label (the .txt: which song file it came from - what SAVE writes over once it is
    // recovered) put in place together, so that the label never names another song than the one beside it. The old label
    // goes first (kept here, and put back if the song can't go in), then the song (one rename), then its label (one rename).
    // Stopped anywhere - the app ends, a rename is refused - the song has its own label or none, and one with none is
    // recovered as an unsaved song (SAVE asks where). It used to be the song and then the label: a refused label rename (a
    // locked or synced file) or a stop between the two left the new song labelled as the song before it.
    // Returns false (nothing changed but, at worst, the old label's loss) when the song couldn't go in.
    inline bool replaceLabelled (const juce::File& song, const juce::File& songTo, const juce::File& label, const juce::File& labelTo,
                                 AutosaveStep songStep, AutosaveStep labelStep)
    {
        const bool hadLabel = labelTo.existsAsFile();
        const juce::String oldLabel = hadLabel ? labelTo.loadFileAsString() : juce::String();
        if (hadLabel && ! labelTo.deleteFile()) return false;
        if (injected (songStep) || ! replaceAtomically (song, songTo))
        {
            if (hadLabel)   // (the old song is still there: its label back, written beside it and renamed in)
            {
                const auto back = labelTo.getSiblingFile (labelTo.getFileName() + ".back.tmp");
                const auto t = oldLabel.toStdString();
                if (! writeWhole (back, t.data(), t.size()) || ! replaceAtomically (back, labelTo)) back.deleteFile();
            }
            return false;
        }
        if (label.existsAsFile() && (injected (labelStep) || ! replaceAtomically (label, labelTo))) label.deleteFile();
        return true;
    }
}

struct AutosaveInfo { juce::String from, session; };
inline AutosaveInfo readAutosaveInfo (const juce::File& txt)
{
    AutosaveInfo i;
    const auto text = txt.loadFileAsString();
    if (! text.startsWith ("from="))   // (an autosave.txt from before NEW-013: the song's file name alone)
    {
        i.from = text.trim();
        return i;
    }
    juce::StringArray lines; lines.addLines (text);
    for (const auto& l : lines)
    {
        if (l.startsWith ("from=")) i.from = l.substring (5);
        else if (l.startsWith ("session=")) i.session = l.substring (8).trim();
    }
    return i;
}

// The write, step by step, each step checked. No write - failed or not - ever loses the newest good autosave, and a
// failed write loses nothing at all:
//  1. the new song goes to autosave.tmp, is flushed, and is read back as a song before anything else is touched;
//  2. (a spare left half-rotated by an earlier write, autosave-previous.tmp, is put in place first - or this write stops)
//  3. the newest autosave, if it still reads as a song, is copied to autosave-previous.tmp (a damaged newest never
//     becomes the spare);
//  4. the new song replaces the newest in one rename (the newest is the old one or the new one, never missing);
//  5. only then does the copy replace the spare in one rename - the old spare is retired only once the new song is in.
// If 5 fails, the new song is saved (true is returned, *failedAt says ReplaceSpare) and the copy stays as
// autosave-previous.tmp: recovery offers it, and the next write finishes the job (step 2).
// (NEW-023) In 2, 4 and 5 each song goes in with its label (replaceLabelled): a label never names another song's file.
inline bool writeAutosave (const Song& song, const juce::String& from, const juce::File& dir,
                           const juce::String& session = {}, AutosaveStep* failedAt = nullptr)
{
    using namespace autosave_detail;
    const auto tmp = dir.getChildFile ("autosave.tmp"), cur = dir.getChildFile ("autosave.prv"), curTxt = dir.getChildFile ("autosave.txt");
    const auto spareTmp = dir.getChildFile ("autosave-previous.tmp"), spare = dir.getChildFile ("autosave-previous.prv"), spareTxt = dir.getChildFile ("autosave-previous.txt");
    const auto txtTmp = dir.getChildFile ("autosave.txt.tmp"), spareTxtTmp = dir.getChildFile ("autosave-previous.txt.tmp");
    auto fail = [&] (AutosaveStep s, bool dropSpareCopy)
    {
        tmp.deleteFile(); txtTmp.deleteFile();
        if (dropSpareCopy) { spareTmp.deleteFile(); spareTxtTmp.deleteFile(); }
        if (failedAt != nullptr) *failedAt = s;
        return false;
    };
    if (failedAt != nullptr) *failedAt = AutosaveStep::None;
    if (injected (AutosaveStep::Folder) || ! dir.createDirectory()) return fail (AutosaveStep::Folder, false);
    const auto data = writeSong (song);
    if (injected (AutosaveStep::Pack) || data.getSize() == 0) return fail (AutosaveStep::Pack, false);
    if (injected (AutosaveStep::WriteTemp) || ! writeWhole (tmp, data.getData(), data.getSize())) return fail (AutosaveStep::WriteTemp, false);
    if (injected (AutosaveStep::VerifyTemp) || ! readsAsSong (tmp, nullptr, &song)) return fail (AutosaveStep::VerifyTemp, false);
    const auto info = infoText (from, session).toStdString();
    if (! writeWhole (txtTmp, info.data(), info.size())) return fail (AutosaveStep::WriteTemp, false);
    // 2. a spare copy an earlier write couldn't put in place: finish that first (a half-written one is just removed)
    if (spareTmp.existsAsFile())
    {
        if (! readsAsSong (spareTmp)) { spareTmp.deleteFile(); spareTxtTmp.deleteFile(); }
        else
        {
            if (! replaceLabelled (spareTmp, spare, spareTxtTmp, spareTxt, AutosaveStep::FinishSpare, AutosaveStep::ReplaceSpareLabel))
                return fail (AutosaveStep::FinishSpare, false);
        }
    }
    // 3. the newest, if good, copied for the spare
    const bool rotate = cur.existsAsFile() && readsAsSong (cur);
    if (rotate)
    {
        if (injected (AutosaveStep::CopySpare) || ! cur.copyFileTo (spareTmp) || spareTmp.getSize() != cur.getSize())
            return fail (AutosaveStep::CopySpare, true);
        spareTxtTmp.deleteFile();
        if (curTxt.existsAsFile() && ! curTxt.copyFileTo (spareTxtTmp)) return fail (AutosaveStep::CopySpare, true);
    }
    // 4. the new song in place, with its label (NEW-023: never the previous song's label beside it)
    if (! replaceLabelled (tmp, cur, txtTmp, curTxt, AutosaveStep::ReplaceNewest, AutosaveStep::ReplaceLabel)) return fail (AutosaveStep::ReplaceNewest, true);
    // 5. the old newest becomes the spare (the old spare is retired only now)
    if (rotate)
    {
        if (! replaceLabelled (spareTmp, spare, spareTxtTmp, spareTxt, AutosaveStep::ReplaceSpare, AutosaveStep::ReplaceSpareLabel))
        {
            if (failedAt != nullptr) *failedAt = AutosaveStep::ReplaceSpare;   // (saved; the spare is finished next time)
            return true;
        }
    }
    return true;
}
inline bool writeAutosave (const Song& song, const juce::String& from, const juce::File& dir, AutosaveStep* failedAt)
{
    return writeAutosave (song, from, dir, {}, failedAt);
}

// What there is to recover, newest first: the newest autosave, then the spare(s) (NEW-012). earlierSession: written by a
// session other than the one that didn't close properly (NEW-013) - unknown (false) for autosaves from before NEW-013.
struct RecoveryCandidate
{
    juce::File file;
    juce::Time when;
    juce::String from, session;
    bool spare = false, earlierSession = false;
};
// (NEW-020) which file an opened song is bound to (what SAVE writes over): none for a file that ended early - opened from
// the song itself, or recovered from an autosave that was cut short - so the part that could be read never replaces a whole file
inline juce::String fileToBindAfterOpen (const juce::File& opened, const Song& s)
{
    return opened.hasFileExtension ("prv") && ! s.incompleteFile ? opened.getFullPathName() : juce::String();
}
inline juce::String fileToBindAfterRecovery (const juce::String& autosavedFrom, const Song& s)
{
    return s.incompleteFile ? juce::String() : autosavedFrom;
}
inline std::vector<RecoveryCandidate> recoveryCandidates (const juce::File& dir, const juce::String& crashedSession)
{
    std::vector<RecoveryCandidate> v;
    // (the newest; a spare copy an interrupted write left, autosave-previous.tmp, if it's a whole song; the spare)
    const std::pair<const char*, const char*> files[] = { { "autosave.prv", "autosave.txt" }, { "autosave-previous.tmp", "autosave-previous.txt.tmp" },
                                                          { "autosave-previous.prv", "autosave-previous.txt" } };
    for (int k = 0; k < 3; ++k)
    {
        const auto f = dir.getChildFile (files[k].first);
        if (! f.existsAsFile() || (k == 1 && ! autosave_detail::readsAsSong (f))) continue;
        RecoveryCandidate c;
        c.file = f; c.when = f.getLastModificationTime(); c.spare = k > 0;
        const auto info = readAutosaveInfo (dir.getChildFile (files[k].second));
        c.from = info.from; c.session = info.session;
        c.earlierSession = c.session.isNotEmpty() && crashedSession.isNotEmpty() && c.session != crashedSession;
        v.push_back (c);
    }
    return v;
}
// the label the recovery question shows for one
inline juce::String recoveryLabel (const RecoveryCandidate& c)
{
    const juce::String name = c.from.isNotEmpty() ? juce::File (c.from).getFileNameWithoutExtension().toUpperCase() : juce::String ("AN UNSAVED SONG");
    return juce::String (c.spare ? "RECOVER THE AUTOSAVE BEFORE IT: " : "RECOVER ") + name
         + " (AUTOSAVED " + c.when.formatted ("%H:%M").toUpperCase() + ", " + c.when.formatted ("%d %b").toUpperCase() + ")"
         + (c.earlierSession ? " - FROM AN EARLIER SESSION" : "");
}
// ---------------------------------------------------------------------------- SAVE / SAVE AS (NEW-019)
// The user's own save. It used to write "<name>.saving" and then juce::File::moveFileTo it over the song: moveFileTo
// deletes the target first, so a failed move (a locked file on Windows, a synced folder, a full or removed disk) left the
// song deleted, and the code then deleted the .saving file too - both copies gone. Now:
//  1. the song is packed and written to ".<name>.saving" next to it, flushed, and read back as a song;
//  2. it replaces the song in one rename (the song file is the old one or the new one, never missing);
//  3. if anything fails, the song file is untouched; the .saving copy is kept when it holds a good song (recoverable by
//     hand: it is the work just saved), removed only when it is itself bad.
enum class SaveStep { None = 0, Pack, WriteTemp, VerifyTemp, Replace };
inline std::function<bool (SaveStep)>& saveFaultHook() { static std::function<bool (SaveStep)> f; return f; }
inline juce::File saveTempFor (const juce::File& file) { return file.getSiblingFile ("." + file.getFileNameWithoutExtension() + ".saving"); }
// lastLook (PW-WP3, R01): asked just before the file is put in place; anything but "" and nothing is - the reason it gives is the error
inline bool saveSongFile (const Song& song, const juce::File& file, juce::String& error, SaveStep* failedAt = nullptr, const std::function<juce::String()>& lastLook = {})
{
    auto fail = [&] (SaveStep s, const juce::String& why) { if (failedAt) *failedAt = s; error = why; return false; };
    auto injected = [] (SaveStep s) { auto& f = saveFaultHook(); return f && f (s); };
    if (failedAt) *failedAt = SaveStep::None;
    const auto data = writeSong (song);
    if (data.getSize() == 0 || injected (SaveStep::Pack)) return fail (SaveStep::Pack, "COULDN'T PACK THE SONG");
    const auto tmp = saveTempFor (file);
    if (injected (SaveStep::WriteTemp) || ! autosave_detail::writeWhole (tmp, data.getData(), data.getSize()))
    {
        tmp.deleteFile();
        return fail (SaveStep::WriteTemp, "COULDN'T WRITE " + tmp.getFileName() + " (DISK FULL OR READ-ONLY?)");
    }
    juce::String why;
    if (injected (SaveStep::VerifyTemp) || ! autosave_detail::readsAsSong (tmp, &why, &song))
    {
        tmp.deleteFile();
        return fail (SaveStep::VerifyTemp, "THE FILE WRITTEN DIDN'T READ BACK" + (why.isNotEmpty() ? ": " + why : juce::String()));
    }
    if (lastLook)
        if (const auto no = lastLook(); no.isNotEmpty()) { tmp.deleteFile(); return fail (SaveStep::Replace, no); }
    if (injected (SaveStep::Replace) || ! autosave_detail::replaceAtomically (tmp, file))
        return fail (SaveStep::Replace, "COULDN'T PUT THE NEW FILE IN PLACE: " + file.getFileName() + " IS AS IT WAS; THIS SAVE IS IN " + tmp.getFileName());
    return true;
}
} // namespace prv
