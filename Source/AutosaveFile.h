// Paula's Revenge - writing an autosave safely (PR-SW-004); used by Autosave.h, tested by the engine tests
#pragma once

#include <JuceHeader.h>
#include "SongFile.h"

namespace prv
{
// The write, step by step, each step checked. The last good autosave is never lost: the new one goes to a temporary
// file first; only when that's complete does the current one become the spare and the new one replace it.
// Returns false (leaving the last good autosave where it was) if any step fails.
inline bool writeAutosave (const Song& song, const juce::String& from, const juce::File& dir)
{
    if (! dir.createDirectory()) return false;
    const auto data = writeSong (song);
    if (data.getSize() == 0) return false;
    const auto tmp = dir.getChildFile ("autosave.tmp"), cur = dir.getChildFile ("autosave.prv"), old = dir.getChildFile ("autosave-previous.prv");
    if (! tmp.replaceWithData (data.getData(), data.getSize()) || tmp.getSize() != (juce::int64) data.getSize()) { tmp.deleteFile(); return false; }
    if (cur.existsAsFile() && ! cur.copyFileTo (old)) { tmp.deleteFile(); return false; }
    if (! tmp.moveFileTo (cur)) { tmp.deleteFile(); return false; }
    return dir.getChildFile ("autosave.txt").replaceWithText (from);
}
} // namespace prv
