// Paula's Revenge - one undo/redo history for every page
//
// Before a change, a page records the part of the song it is about to touch
// (one block, the block list + sequence, one instrument, or the song settings).
// Undo swaps that saved copy back in and keeps the current one for redo.
#pragma once
#include <array>

#include <JuceHeader.h>
#include "engine/Song.h"

class PaulaProcessor;

class History
{
public:
    explicit History (PaulaProcessor& p) : proc (p) {}

    // Record the current state before changing it. `merge` folds repeated
    // changes with the same label made within a second (dragging a slider,
    // typing in a number box) into one step.
    void block (int blockIndex, const juce::String& label, bool merge = false);
    void structure (const juce::String& label);
    void instrument (int index, const juce::String& label, bool merge = false);
    void settings (const juce::String& label, bool merge = false);
    void mixer (const juce::String& label, bool merge = false);
    // (Test Build 4, PF-027) the TABLE BANK: one slot (0-254) before an edit to it, or the whole bank (-1: IMPORT BANK)
    void bank (int slot, const juce::String& label, bool merge = false);
    // (PF-015) the whole song as it is now (a copy, the plug-ins' own settings taken first): for an edit that renumbers
    // instruments, which touches every block, the mixer and the plug-ins at once. Undo puts the whole song back.
    void wholeSong (const juce::String& label);
    // (Production Workflow item 9) TRACK ORDER: tracks moved (perm[t] = where track t went). The step keeps only the order: undo moves
    // them back through the same path (the effects' instances, plug-ins included, go with their tracks), redo moves them again
    void trackOrder (const std::array<int, prv::kMaxTracks>& perm, const juce::String& label);
    // a VST / AU's own settings changed in its window: `before` is how they were (PluginUndoWatch)
    void pluginState (bool fx, int index, std::vector<uint8_t> before, const juce::String& label);

    void relabelLast (const juce::String& label);   // after an edit whose name is only known later
    void dropLast();                                  // the change didn't happen after all

    bool undo();
    bool redo();
    bool canUndo() const { return ! undoStack.empty(); }
    int  undoCount() const { return (int) undoStack.size(); }   // (tests)
    bool canRedo() const { return ! redoStack.empty(); }
    juce::String nextUndoLabel() const { return undoStack.empty() ? juce::String() : undoStack.back().label; }
    juce::String nextRedoLabel() const { return redoStack.empty() ? juce::String() : redoStack.back().label; }
    int  size() const { return (int) undoStack.size(); }

    void clear();                       // new or loaded song
    bool isDirty() const { return current != saved; }
    void markSaved() { saved = current; }
    void markSavedAt (uint64_t id) { saved = id; }   // (a save made in the background: the song as it was then)
    void markChanged() { current = nextId++; }   // a change that isn't undoable
    uint64_t changeId() const { return current; }  // moves on with every change (autosave)

    // called after undo/redo with "UNDO: <what>" / "REDO: <what>"
    std::function<void (const juce::String&)> onRestored;

    static constexpr int kMaxSteps = 200;
    static constexpr size_t kMaxBytes = (size_t) 384 << 20;

private:
    enum class Kind { Block, Structure, Instrument, Settings, Mixer, Plugin, WholeSong, Bank, TrackOrder };
    struct Settings
    {
        std::string name;
        int numTracks = 8, tempo = 125, speed = 6;
        bool led = false;
        int trackPan[prv::kMaxTracks] {};
        int8_t trackChannel[prv::kMaxTracks] {};                // (Production Workflow item 9: the Paula channel a moved track kept)
        std::array<std::string, prv::kMaxTracks> trackNames;   // (Beta 3)
        std::string notes;                                      // (Beta 3.1)
        bool tableCommands2 = true;                             // (Test Build 6, D1: NEW TABLE COMMANDS)
        bool noteTimingLegacy = false, lateLevelLegacy = false, gritShut = false, noteRelease = false; uint8_t antiClick = 0;
        bool automationLegacy = false;                          // (NEW-062 Option B: the lanes' timing)
        prv::ChordTable chords; bool chordsLegacy = false;   // (the song's chord table)
        prv::CvSource cvSources[prv::kCvSources]; float cvFullScale = 10.0f; int cvDelayMs = 0;   // (the CV SOURCES page)
        uint8_t grooveKind = 0; int grooveAmount = 50; bool drumLabGroove = false;
    };
    struct Structure { std::vector<prv::Block> blocks; std::vector<int> sequence; std::vector<prv::SongSection> sections; prv::ChordTable chords; bool chordsLegacy = false;
                       // (Beta 3) each instrument's PHRASES: they point at blocks by number, so an edit that renumbers blocks (DELETE BLOCK,
                       // PURGE UNUSED BLOCKS) changes them too - undo used to bring the blocks back and leave the phrases renumbered
                       std::vector<std::vector<prv::Phrase>> phrases; };
    struct Entry
    {
        Kind kind = Kind::Block;
        int index = 0;
        juce::String label;
        double time = 0;
        uint64_t state = 0;
        int seqPos = 0, blockSel = 0, instrument = 0;   // where the user was
        std::shared_ptr<prv::Block> block;
        std::shared_ptr<Structure> structure;
        std::shared_ptr<prv::Instrument> inst;
        std::shared_ptr<std::array<prv::FxSlot, prv::kInstInserts>> instFx;   // (the instrument's own inserts go with it)
        std::shared_ptr<std::array<prv::InstMacro, prv::kInstMacros>> instMacro;   // (and its MACRO knobs: v0.74)
        std::shared_ptr<Settings> settings;
        std::shared_ptr<prv::MixerSettings> mix;
        std::shared_ptr<prv::Song> whole;             // WholeSong
        std::shared_ptr<std::vector<prv::BankTable>> bankTables;   // Bank: one slot (index) or all 255 (index -1)
        std::shared_ptr<std::vector<uint8_t>> plug;   // Plugin: the plug-in's own settings (index: instrument, or 100000 + insert slot)
        std::array<int, prv::kMaxTracks> perm {};      // TrackOrder: applying it gives the state the step goes back (or on) to
        size_t bytes = 0;
    };

    PaulaProcessor& proc;
    std::vector<Entry> undoStack, redoStack;
    uint64_t current = 0, saved = 0, nextId = 1;

    Entry capture (Kind, int index) const;
    void apply (Entry&);
    void record (Kind, int index, const juce::String& label, bool merge);
    void trim();
    bool step (std::vector<Entry>& from, std::vector<Entry>& to, const char* verb);
};
