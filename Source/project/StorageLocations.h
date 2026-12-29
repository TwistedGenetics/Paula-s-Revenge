// Paula's Revenge - (PW-WP3 item 6) where new files go. Each place is only where a file window starts, or where the app writes a new file
// of that kind; not set = as it was before this page. Changing one never moves, copies or deletes anything. A place that isn't there (a
// drive unplugged) is said, and the user asked: nothing is ever written somewhere else instead. The crash-recovery autosave is not here:
// it stays on this computer's own disk, whatever is set.
#pragma once

#include "FileSafe.h"
#include <vector>

namespace prv::storage
{
enum class Place { Songs, Samples, Instruments, Presets, Exports, Bounces, Backups, Archives, Feedback, HelixTables, RomSounds, DrumKits, DrumPatterns, Tables, Schemes, Default, Count };
struct Info { Place place; const char* key; const char* name; const char* unset; bool library; const char* sub = nullptr; };   // unset: what happens when it isn't set; sub: its folder inside the DEFAULT FOLDER (none: it doesn't follow it)
const std::vector<Info>& all();
const Info& info (Place);

juce::File ownChoice (Place);                     // what the user set for this kind alone ("" file: not set)
juce::File chosen (Place);                        // that, else its folder inside the DEFAULT FOLDER when one is set ("" file: neither). (PW.12, brief s6)
bool fromDefault (Place);                         // it follows the DEFAULT FOLDER now
juce::File ready (Place);                         // folder (p), made when it is one of the app's own (inside the DEFAULT FOLDER, or a usual place) and isn't there yet: never a folder on a drive that isn't connected
// where a file window starts: the place, when it can be used; else `usual`, and `said` tells why the place couldn't (left alone when all is well)
juce::File startAt (Place, const juce::File& usual, juce::String& said);
juce::File standard (Place);                      // the usual folder when not set ("" file: asks each time, or off)
juce::File folder (Place);                        // chosen, else standard
bool isSet (Place);
juce::String shown (Place);                       // as the page writes it: "STUDIO SSD / Exports", "~/Documents/..."
juce::String pretty (const juce::File&);

enum class State { Ready, Standard, AsBefore, NotConnected, Gone, CantWrite, Checking };
struct Status { State state = State::Checking; juce::String drive; };
Status check (Place);                             // (may wait for a drive: on a worker)
Status checkFolder (const juce::File&);
juce::String stateText (State);

// a folder the user picks: it must be there and a small file must be written, read and removed in it. "" = fine, else why not
juce::String whyNot (const juce::File&);
bool set (Place, const juce::File&, juce::String& why);
void reset (Place);
void resetAll();

// the volume a path is on when it is an external one: its name, and an identity that stays when it is mounted under another name
struct Drive { juce::String name, id; bool external = false, mounted = true; };
Drive driveOf (const juce::File&);
juce::File findAgain (const juce::File& f, const juce::String& driveId);   // the same drive under another mount point ("" file: not there)

// the presets' copies (WP3-D3): written when a preset is saved, renamed or removed, and once when the app starts if they differ. One file for
// each kind, replaced whole - only the file this app wrote itself, never another one (that stays, and the copy goes beside it); the app's own list is what counts and is never changed by them
bool copyPresets (juce::String& why);
std::vector<std::pair<juce::String, juce::String>> presetFiles();   // name, text
} // namespace prv::storage
