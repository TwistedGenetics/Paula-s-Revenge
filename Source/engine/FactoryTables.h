// Paula's Revenge - (Test Build 6, WP9) the factory TABLE library: 512 tables to start from, each with a name, a category,
// a line on what it does and what it suits. The library is separate from a song's 255 TABLE BANK slots and from the
// instruments' own tables: loading one copies it into a table (an instrument's, or an empty bank slot - never one in use
// without asking), and that copy is the song's own to edit.
//
// Every row is checked against the command registry by the engine test (tableSupports with NEW TABLE COMMANDS on, the
// value ranges, HOPs inside the table, no two tables the same or all but the same). A table using one of the commands NEW
// TABLE COMMANDS adds (tableCommandIsNew) says so: in a song with that switch off those rows do nothing until it is on.
#pragma once

#include "Song.h"
#include <string>
#include <vector>

namespace prv
{
struct TableFactoryPreset
{
    std::string name;          // up to kBankNameMax characters (it can name a bank slot)
    std::string category;      // up to kBankCategoryMax characters
    std::string description;   // one line: what it does
    std::string suits;         // what it suits: "SLICED BREAK", "BASS", "ANY SOUND", ...
    InstrumentTable table;     // its SPEED and rows (ON)
    bool usesNewCommands() const;
};

const std::vector<TableFactoryPreset>& tableFactoryPresets();
// the categories in the library's order
const std::vector<std::string>& tableFactoryCategories();
// a factory table into a song's table: the copy is independent (the library is never changed)
inline void applyTableFactoryPreset (InstrumentTable& t, const TableFactoryPreset& p) { t = p.table; t.on = true; }
} // namespace prv
