// Paula's Revenge - editing a highlighted range of song positions
#include "SeqEditor.h"
#include "../engine/SongOps.h"
#include "Panels.h"

namespace prv::ui
{
int SeqEditor::anchor() const
{
    const auto& st = proc.editorState;
    // anything else that moves the position (playback, loading, the BLOCK box ...) drops the range
    const int n = (int) proc.song.sequence.size();
    return st.seqAnchor >= 0 && st.seqSelCursor == st.seqPos && st.seqAnchor < n ? st.seqAnchor : st.seqPos;
}
int SeqEditor::selStart() const { return std::min (anchor(), proc.editorState.seqPos); }
int SeqEditor::selEnd() const   { return std::max (anchor(), proc.editorState.seqPos); }

void SeqEditor::clamp()
{
    auto& st = proc.editorState;
    const int n = (int) proc.song.sequence.size();
    const bool ranged = st.seqAnchor >= 0 && st.seqSelCursor == st.seqPos;
    st.seqPos = juce::jlimit (0, n - 1, st.seqPos);
    st.seqAnchor = juce::jlimit (0, n - 1, st.seqAnchor);
    if (ranged) st.seqSelCursor = st.seqPos;
    else st.seqAnchor = st.seqSelCursor = -1;
}

void SeqEditor::select (int anchor, int cursor)
{
    auto& st = proc.editorState;
    st.seqAnchor = anchor;
    st.seqPos = cursor;
    st.seqSelCursor = cursor;
    clamp();
    st.block = proc.song.safeBlock (proc.song.sequence[(size_t) st.seqPos]);
}

bool SeqEditor::edit (std::function<bool (std::vector<int>&, std::vector<SongSection>&)> fn, const juce::String& status)
{
    std::vector<int> seq = proc.song.sequence;
    auto secs = proc.song.sections;
    if (! fn (seq, secs)) return false;
    if (seq.empty()) seq.push_back (0);
    if (seq.size() > (size_t) kMaxSequence) seq.resize ((size_t) kMaxSequence);
    tidySections (secs, (int) seq.size());
    proc.history.structure (status.isNotEmpty() ? status : juce::String ("SONG VIEW"));
    proc.withLock ([&] { std::swap (proc.song.sequence, seq); std::swap (proc.song.sections, secs); });
    clamp();
    return true;
}

SeqClip SeqEditor::clipboard() const
{
    SeqClip c;
    c.blocks = proc.editorState.seqClip;
    c.sections = proc.editorState.seqClipSections;
    for (int& b : c.blocks) b = proc.song.safeBlock (b);   // (copied in another song: a block this one has)
    return c;
}

// (PF-001) what is copied is the run of positions and the section dividers that start inside it. The blocks are not
// copied: a pasted position plays the same block as the one it was copied from (PASTE TO BLOCK makes copies).
void SeqEditor::copy()
{
    auto& st = proc.editorState;
    const auto c = copyPositions (proc.song.sequence, proc.song.sections, selStart(), selEnd());
    st.seqClip = c.blocks; st.seqClipSections = c.sections;
    done ("COPIED " + positions ((int) st.seqClip.size()));
}

void SeqEditor::cut()
{
    const int a = selStart(), b = selEnd();
    if (b - a + 1 >= (int) proc.song.sequence.size()) { done ("A SONG NEEDS AT LEAST ONE POSITION"); return; }
    const auto c = copyPositions (proc.song.sequence, proc.song.sections, a, b);
    proc.editorState.seqClip = c.blocks; proc.editorState.seqClipSections = c.sections;
    edit ([&] (std::vector<int>& s, std::vector<SongSection>& x) { return removePositions (s, x, a, b); }, "CUT " + positions (b - a + 1));
    select (a, a);
    done ("CUT " + positions (b - a + 1) + " - PASTE PUTS THEM BACK AFTER THE HIGHLIGHT (THEIR BLOCKS ARE STILL IN THE SONG)");
}

void SeqEditor::paste()
{
    const auto clip = clipboard();
    if (clip.empty()) { done ("NOTHING TO PASTE"); return; }
    const int at = std::min (selEnd() + 1, (int) proc.song.sequence.size());
    const int count = (int) clip.blocks.size();
    if (! edit ([&] (std::vector<int>& s, std::vector<SongSection>& x) { return insertPositions (s, x, at, clip, kMaxSequence); }, "PASTED " + positions (count)))
    { done ("THE SONG IS FULL (" + juce::String (kMaxSequence) + " POSITIONS)"); return; }
    select (at, at + count - 1);
    done ("PASTED " + positions (count) + " (THE SAME BLOCKS AGAIN - PASTE TO BLOCK MAKES COPIES)");
}

void SeqEditor::pasteToBlock()
{
    auto clip = clipboard();
    if (clip.empty()) { done ("NOTHING TO PASTE"); return; }
    const int at = std::min (selEnd() + 1, (int) proc.song.sequence.size());
    const int count = (int) clip.blocks.size();
    if ((int) proc.song.sequence.size() + count > kMaxSequence) { done ("THE SONG IS FULL (" + juce::String (kMaxSequence) + " POSITIONS)"); return; }
    // (built on copies, off the audio thread, then swapped in whole: one undo step)
    Song scratch;
    scratch.blocks = proc.song.blocks;
    scratch.sequence = proc.song.sequence;
    const int made = copyClipBlocks (scratch, clip);
    if (made < 0) { done ("CAN'T PASTE TO BLOCK: NO ROOM FOR THE COPIES (THE SONG HAS " + juce::String (kMaxBlocks) + " BLOCKS)"); return; }
    auto seq = proc.song.sequence; auto secs = proc.song.sections;
    if (! insertPositions (seq, secs, at, clip, kMaxSequence)) return;
    proc.history.structure ("PASTE TO BLOCK");
    proc.withLock ([&] { std::swap (proc.song.blocks, scratch.blocks); std::swap (proc.song.sequence, seq); std::swap (proc.song.sections, secs); });
    select (at, at + count - 1);
    done ("PASTED " + positions (count) + " AS " + juce::String (made) + (made == 1 ? " NEW BLOCK" : " NEW BLOCKS") + " - COPIES OF THEIR OWN: CHANGING THEM LEAVES THE ORIGINALS ALONE");
}

void SeqEditor::duplicate()
{
    const int a = selStart(), b = selEnd(), len = b - a + 1;
    const auto clip = copyPositions (proc.song.sequence, proc.song.sections, a, b);
    if (! edit ([&] (std::vector<int>& s, std::vector<SongSection>& x) { return insertPositions (s, x, b + 1, clip, kMaxSequence); }, "DUPLICATED " + positions (len)))
    { done ("THE SONG IS FULL (" + juce::String (kMaxSequence) + " POSITIONS)"); return; }
    select (b + 1, b + len);
    done ("DUPLICATED " + positions (len));
}

// (removes the positions - the instances. Their blocks stay in the song, whether or not anything still plays them.)
void SeqEditor::remove()
{
    const int a = selStart(), b = selEnd();
    if (b - a + 1 >= (int) proc.song.sequence.size()) { done ("A SONG NEEDS AT LEAST ONE POSITION"); return; }
    edit ([&] (std::vector<int>& s, std::vector<SongSection>& x) { return removePositions (s, x, a, b); }, "REMOVED " + positions (b - a + 1));
    const int p = std::min (a, (int) proc.song.sequence.size() - 1);
    select (p, p);
    done ("REMOVED " + positions (b - a + 1) + " FROM THE SONG (THEIR BLOCKS ARE STILL THERE)");
}

void SeqEditor::moveBy (int delta)
{
    const int a = selStart(), b = selEnd(), n = (int) proc.song.sequence.size();
    if (delta == 0 || a + delta < 0 || b + delta >= n) return;
    const bool anchorFirst = anchor() <= proc.editorState.seqPos;
    const int before = delta > 0 ? b + 1 + delta : a + delta;
    int at = -1;
    if (! edit ([&] (std::vector<int>& s, std::vector<SongSection>& x) { at = movePositions (s, x, a, b, before); return at >= 0; }, "MOVED " + positions (b - a + 1))) return;
    if (anchorFirst) select (at, at + b - a); else select (at + b - a, at);
    done ({});
}

void SeqEditor::moveTo (int insertBefore)
{
    const int a = selStart(), b = selEnd(), len = b - a + 1;
    int at = -1;
    if (! edit ([&] (std::vector<int>& s, std::vector<SongSection>& x) { at = movePositions (s, x, a, b, insertBefore); return at >= 0; }, "MOVED " + positions (len))) return;
    select (at, at + len - 1);
    done ("MOVED " + positions (len));
}

void SeqEditor::selectSection (int pos)
{
    int from = 0, to = 0;
    sectionRange (proc.song, juce::jlimit (0, (int) proc.song.sequence.size() - 1, pos), from, to);
    select (from, to);
    juce::String name;
    for (const auto& s : proc.song.sections) if (s.pos == from) name = juce::String (s.name);
    done ((name.isNotEmpty() ? "SECTION \"" + name + "\"" : juce::String ("SECTION")) + " SELECTED: " + positions (to - from + 1) + " - CUT, COPY, DUPLICATE, OR DRAG IT");
}

void SeqEditor::insertNewBlock()
{
    auto& st = proc.editorState;
    const auto& song = proc.song;
    if (song.sequence.size() >= (size_t) kMaxSequence) { done ("THE SONG IS FULL (" + juce::String (kMaxSequence) + " POSITIONS)"); return; }
    if (song.blocks.size() >= (size_t) kMaxBlocks) { done ("CAN'T ADD A NEW BLOCK: THE SONG HAS " + juce::String (kMaxBlocks) + " BLOCKS"); return; }
    const int at = std::min (selEnd() + 1, (int) song.sequence.size());
    Block fresh;
    fresh.lines = song.blocks[(size_t) song.safeBlock (song.sequence[(size_t) st.seqPos])].lines;
    const int nb = (int) song.blocks.size();
    proc.history.structure ("NEW BLOCK IN THE SONG");
    proc.withLock ([&]
    {
        proc.song.blocks.push_back (fresh);
        proc.song.sequence.insert (proc.song.sequence.begin() + at, nb);
        sectionsInserted (proc.song.sections, at, 1, (int) proc.song.sequence.size());
    });
    select (at, at);
    done ("POSITION " + juce::String (at).paddedLeft ('0', 3) + " ADDED, PLAYING NEW EMPTY BLOCK " + juce::String (nb).paddedLeft ('0', 3));
}

void SeqEditor::showMenu (int pos, std::vector<MenuItem> extra)
{
    const int n = (int) proc.song.sequence.size();
    if (pos < 0 || pos >= n) return;
    if (pos < selStart() || pos > selEnd()) { select (pos, pos); done ({}); }   // (a right-click outside the highlight: this position)
    const int blk = proc.song.safeBlock (proc.song.sequence[(size_t) pos]);
    const auto b3 = juce::String (blk).paddedLeft ('0', 3);
    const auto nm = juce::String (proc.song.blocks[(size_t) blk].name).toUpperCase().trim();
    // (this editor belongs to the component showing the menu; the menu closes before that component can go)
    auto* self = this;
    auto status = [self] (const juce::String& m) { self->done (m); };
    const bool many = hasRange();
    std::vector<MenuItem> items {
        { "COPY",                                               [self] { self->copy(); } },
        { "CUT",                                                [self] { self->cut(); } },
        { "PASTE (THE SAME BLOCKS AGAIN)",                      [self] { self->paste(); } },
        { "PASTE TO BLOCK (COPIES OF THEIR OWN)",               [self] { self->pasteToBlock(); } },
        { "DUPLICATE",                                          [self] { self->duplicate(); } },
        { many ? "REMOVE THESE FROM THE SONG (THE BLOCKS STAY)" : "REMOVE FROM THE SONG (THE BLOCK STAYS)", [self] { self->remove(); } },
        { "SELECT THE WHOLE SECTION",                           [self, pos] { self->selectSection (pos); } },
        { "PLAY BLOCK " + b3 + " AGAIN AFTER THIS",             [self, blk] { self->insertBlock (blk); } },
        { "NEW EMPTY BLOCK AFTER THIS",                         [self] { self->insertNewBlock(); } },
        { "SECTION NAME...",                                    [self, pos, status] { editSectionDialog (self->proc, pos, status); } },
        { "BLOCK NAME...",                                      [self, blk, status] { editBlockNameDialog (self->proc, blk, status); } },
    };
    if (sharedMenuLines()) for (auto& x : sharedMenuLines() (pos)) items.push_back (std::move (x));
    for (auto& x : extra) items.push_back (std::move (x));
    ui::showMenu ("POSITION " + juce::String (pos).paddedLeft ('0', 3) + ": BLOCK " + b3 + (nm.isNotEmpty() ? " " + nm : juce::String())
                  + "  (" + juce::String (blockBarsText (proc.song.blocks[(size_t) blk].lines)) + ")", std::move (items));
}

void SeqEditor::insertBlock (int blk)
{
    blk = proc.song.safeBlock (blk);
    const int at = proc.editorState.seqPos + 1;
    SeqClip one; one.blocks = { blk };
    if (! edit ([&] (std::vector<int>& s, std::vector<SongSection>& x) { return insertPositions (s, x, at, one, kMaxSequence); }, "INSERTED BLOCK " + juce::String (blk).paddedLeft ('0', 3)))
    { done ("THE SONG IS FULL (" + juce::String (kMaxSequence) + " POSITIONS)"); return; }
    select (at, at);
    done ("INSERTED BLOCK " + juce::String (blk).paddedLeft ('0', 3));
}

void SeqEditor::setBlock (int blk)
{
    blk = proc.song.safeBlock (blk);
    const int a = selStart(), b = selEnd();
    edit ([&] (std::vector<int>& s, std::vector<SongSection>&) { for (int i = a; i <= b; ++i) s[(size_t) i] = blk; return true; }, "NOW PLAYS BLOCK " + juce::String (blk).paddedLeft ('0', 3));
    proc.editorState.block = blk;
    done ("NOW PLAYS BLOCK " + juce::String (blk).paddedLeft ('0', 3));
}
} // namespace prv::ui
