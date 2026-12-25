// Paula's Revenge - (PW-WP3, R02) what a song needs and doesn't hold: HELIX's own wavetables (a WAV, or a folder of single cycles) and the
// breaks CHOPPAGE plays, which the song names by their path. A project keeps copies of them, each with its SHA-256, and plays those: a file
// that only has the same name is never taken for one. The song, HELIX and CHOPPAGE are not changed: the path a song names is looked up
// when an instrument is made, and put back when its settings are saved.
#pragma once

#include "FileSafe.h"
#include "../engine/Song.h"
#include <map>
#include <vector>

namespace prv
{
constexpr const char* kChoppageInstrument = "BUILTIN:CHOPPAGE";   // (PluginHost.h's kChoppageKey)

struct AssetNeed
{
    enum class Kind { Wavetable, Cycles, Break } kind = Kind::Wavetable;
    juce::String id;          // as the song names it: "path:/...wav", "dir:/...", "break:/...wav"
    juce::String usedBy;      // "08 REESE, OSC A"
    juce::File path() const;  // where the song says it is
    juce::String name() const;
    static Kind kindOf (const juce::String& id);
};
std::vector<AssetNeed> assetsNeeded (const Song&);

struct Asset
{
    juce::String id, file, sha;             // id: as the song names it; file: in the project, from its folder, with '/'
    juce::int64 bytes = 0;
    bool replaced = false;                  // the user chose another file in its place
    struct Part { juce::String name, sha; juce::int64 bytes = 0; };
    std::vector<Part> parts;                // a folder of cycles: its WAVs, in the order they play
};
// what a file or folder is (its SHA-256; a folder's is over its WAVs' names and contents). false: it can't be read, or holds nothing usable
bool describeAsset (const juce::File&, AssetNeed::Kind, Asset& out, const StopFn& stop = {});
juce::String kindFolder (AssetNeed::Kind);  // "Assets/Wavetables", "Assets/Breaks"

struct AssetReport
{
    enum class State { Ready, ChangedOutside, Missing, Damaged } state = State::Missing;
    AssetNeed need;
    Asset asset;
    juce::File local;                       // the file to play (Ready, ChangedOutside: the project's own copy)
    juce::String note;
};
// where each one the song needs is: the project's own copy when it matches its SHA-256; else the original when it is the recorded one; else
// missing - whatever else may be at that path. Without a project (or for one it doesn't know yet) the original, if it is there
std::vector<AssetReport> findAssets (const Song&, const juce::File& projectFolder, const std::vector<Asset>& known, const StopFn& stop = {});
// a copy of one into the project (a name already used by other contents gets a few letters of its hash). `from`: where to take it
bool collectAsset (const AssetNeed&, const juce::File& from, const juce::File& projectFolder, Asset& out, juce::String& why, const StopFn& stop = {});

// ---- the running song's look-up: id -> the file or folder to use instead. `known` but missing: an instrument is told so, never another file
struct AssetMap
{
    std::map<std::string, std::string> use;       // id -> the local path
    std::vector<std::string> missing;             // ids a project knows and can't find
};
void setAssetMap (const AssetMap&);               // (message thread; also tells HELIX)
juce::String assetPathFor (const juce::String& id, const juce::String& path);          // the path to play for a song's id (its own when not in the map)
juce::String assetPathInSong (const juce::String& prefix, const juce::String& path);   // the other way: what the song called it
// CHOPPAGE's settings with its breaks' paths looked up (toPlay) or put back as the song names them; unchanged when there is nothing to do
std::vector<uint8_t> choppagePaths (const std::vector<uint8_t>& state, bool toPlay);
std::vector<juce::String> choppageBreaks (const std::vector<uint8_t>& state);          // the paths it names (its own demo break left out)
} // namespace prv
