// Paula's Revenge (Twisted Tracker) - (Beta 3.1 Test Build 4, PF-027) TABLE BANK files: one table (.ttable) or a whole
// bank (.ttbank), as readable JSON. A row's commands are written as they are typed ("E90", ">00", "L80"), so a file can be
// read and checked by eye; anything a reader doesn't know is left out of the row, never guessed.
#pragma once

#include <JuceHeader.h>
#include <vector>
#include "engine/Song.h"

namespace prv::tablefile
{
constexpr const char* kTableExt = ".ttable";
constexpr const char* kBankExt = ".ttbank";

juce::String rowCommandText (uint8_t cmd, uint8_t param);                 // "" when empty
bool parseRowCommand (const juce::String& text, uint8_t& cmd, uint8_t& param);   // false: not a known command

juce::var tableToVar (const BankTable& t, int slot = -1);
bool tableFromVar (const juce::var& v, BankTable& out, int* slot = nullptr);

bool writeTable (const juce::File& f, const BankTable& t);
bool readTable (const juce::File& f, BankTable& out, juce::String& error);

// a bank file holds the filled slots with their numbers (01-FF), so &xx in a song that uses it still points at the same table
bool writeBank (const juce::File& f, const std::array<BankTable, kBankSlots>& bank);
bool readBank (const juce::File& f, std::vector<std::pair<int, BankTable>>& out, juce::String& error);
} // namespace prv::tablefile
