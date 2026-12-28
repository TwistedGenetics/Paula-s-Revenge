// Paula's Revenge - effect command names and help text (plain C++)
#pragma once

#include <string>
#include <cstdint>
#include <vector>

namespace prv
{
// Short name, e.g. "LOW-PASS"
std::string commandName (int cmd);
// One line describing what this exact command + value does, e.g. "L80: LOW-PASS CUTOFF 50% (632 HZ)"
std::string describeCommand (int cmd, uint8_t param);
// The list of commands for the right-click menu: what to type, a name, a short
// overview, and a sensible value to start from.
struct CommandInfo
{
    uint8_t cmd;           // 0-F, or cmdLetter ('G'..'Z')
    uint8_t param;         // value to start with (for E commands the high digit picks the sub-command)
    bool extended;         // an Exy command: the menu writes the sub-command digit too
    const char* code;      // "C", "E9", "L"
    const char* name;      // "SET VOLUME"
    const char* overview;  // "VOLUME 00-40 (40 = FULL)"
};
const std::vector<CommandInfo>& commandList();

// (v1.01) The command builder (right-click EFFECT COMMANDS): how a command's value is made, as named buttons.
// A part is the whole value (XX), or one digit (X: the high digit, Y: the low one). Each choice is a button: the
// value it sets that part to, and its name ("2 ROLL", "3 LINES"). fine: -/+ nudges for a whole value too.
struct CommandPart
{
    std::string label;                                   // "X - WHICH PAD"
    int shift = 0, mask = 0xFF;                          // the part's bits: (value >> shift) & mask
    std::vector<std::pair<int, std::string>> choices;
    bool fine = false;
};
// choppage: the cell's instrument is CHOPPAGE; pad: the U beside a 9xx (0-7, else -1)
std::vector<CommandPart> commandParts (const CommandInfo&, bool choppage, int pad = -1);
// a few values worth trying (the how-to card's examples, the first is the one to start from)
std::vector<uint8_t> commandExamples (const CommandInfo&, bool choppage, int pad = -1);

// (v1.01) On a CHOPPAGE track the sample-only commands mean something else: Uxy holds FX pad x for y lines, 9xx is
// that hit's pad setting, Sxx plays slice xx+1 of the break playing. Empty for any other command.
std::string choppageCommandName (int cmd);
std::string choppageOverview (int cmd);
// pad: the pad the 9xx goes with (0-7, from the U beside it or held), -1 not known
std::string describeChoppageCommand (int cmd, uint8_t param, int pad = -1);
const char* choppagePadName (int pad);   // 0-7: STUTTER ... S950 DROP

// (Test Build 6, WP1 / WP2) a command in a TABLE row - one place for the TABLE page's typing, menu, cell help and ? help.
// tableSupports: the TABLE player runs it (Player::applyTableRow; the E commands by their sub-command, X by X); the others
// are kept in the row but do nothing there (NEW-044). tableCommandList: what the TABLE's command menu lists - HOP (`>`,
// TABLE only) then the registry's own entries a table runs, in registry order, with the registry's names and the TABLE's
// overview where it means something else in a row. describeTableCommand: the cell help line for a command + value in a row.
// (Test Build 6, D1) newCommands: the song's NEW TABLE COMMANDS (Song::tableCommands2) - the table also runs Song.h's
// tableCommandIsNew set (0 / 3 / 4 / 5 / 6 / 7 / A / E4 / E7 / ED / G / K / X0 / X3 / Y / !), with the TABLE meanings below
bool tableSupports (int cmd, uint8_t param, bool newCommands = false);
const std::vector<CommandInfo>& tableCommandList (bool newCommands = false);
std::string describeTableCommand (int cmd, uint8_t param, bool newCommands = false);

// (PW-WP3, item 48) RANDOM BETWEEN TWO VALUES: every value this command may take between a and b, both included. A value made of two digits
// (4xy, Axy, Rxy ...) goes digit by digit; a value the command has no meaning for is never in the list. Empty, with why: the command isn't
// one to randomise (it moves the song, or its value is a name: a chord, a table) or the two limits don't go together
std::vector<uint8_t> valuesBetween (int cmd, uint8_t a, uint8_t b, bool choppage, std::string& why);

// true if the command can be stored in a .MOD (0-F)
// (PW.9, PF-007) FADE OUT by time: the length of EFx, x = 1-F, in ms (EF0 does nothing)
constexpr double kFadeMs[16] = { 0, 1, 2, 3, 4, 5, 8, 12, 20, 30, 50, 75, 100, 150, 250, 400 };
inline bool isProTrackerCommand (int cmd) { return cmd >= 0 && cmd < 16; }
} // namespace prv
