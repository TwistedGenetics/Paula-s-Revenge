// Paula's Revenge (Twisted Tracker) - TABLE BANK files (see TableBankFile.h)
#include "TableBankFile.h"

namespace prv::tablefile
{
namespace
{
    constexpr const char* kTableFormat = "TwistedTrackerTable";
    constexpr const char* kBankFormat = "TwistedTrackerTableBank";
    constexpr int kFileVersion = 1;

    juce::String hex2 (int v) { return juce::String::toHexString (v & 0xFF).toUpperCase().paddedLeft ('0', 2); }
    int hexDigit (juce::juce_wchar c)
    {
        c = juce::CharacterFunctions::toUpperCase (c);
        return c >= '0' && c <= '9' ? (int) (c - '0') : c >= 'A' && c <= 'F' ? (int) (c - 'A' + 10) : -1;
    }
}

juce::String rowCommandText (uint8_t cmd, uint8_t param)
{
    if (cmd == 0 && param == 0) return {};
    return juce::String::charToString ((juce::juce_wchar) commandChar (cmd)) + hex2 (param);
}

bool parseRowCommand (const juce::String& textIn, uint8_t& cmd, uint8_t& param)
{
    const auto text = textIn.trim();
    if (text.isEmpty()) { cmd = 0; param = 0; return true; }
    if (text.length() != 3) return false;
    const int c = commandFromChar ((char) text[0]);
    const int hi = hexDigit (text[1]), lo = hexDigit (text[2]);
    if (! commandKnown (c) || hi < 0 || lo < 0) return false;
    cmd = (uint8_t) c; param = (uint8_t) ((hi << 4) | lo);
    return true;
}

juce::var tableToVar (const BankTable& t, int slot)
{
    auto* o = new juce::DynamicObject();
    if (slot >= 0) o->setProperty ("slot", hex2 (slot + 1));
    o->setProperty ("name", juce::String (t.name));
    o->setProperty ("category", juce::String (t.category));
    o->setProperty ("speed", t.table.speed);
    juce::Array<juce::var> rows;
    for (const auto& r : t.table.rows)
    {
        auto* ro = new juce::DynamicObject();
        if (r.note != kTableNoNote) ro->setProperty ("note", r.note);
        if (r.vol != kTableNoVol) ro->setProperty ("vol", hex2 (r.vol));
        const auto f1 = rowCommandText (r.cmd, r.param), f2 = rowCommandText (r.cmd2, r.param2);
        if (f1.isNotEmpty()) ro->setProperty ("fx1", f1);
        if (f2.isNotEmpty()) ro->setProperty ("fx2", f2);
        rows.add (juce::var (ro));
    }
    o->setProperty ("rows", rows);
    return juce::var (o);
}

bool tableFromVar (const juce::var& v, BankTable& out, int* slot)
{
    if (! v.isObject()) return false;
    BankTable t;
    t.name = v["name"].toString().substring (0, kBankNameMax).toStdString();
    t.category = v["category"].toString().substring (0, kBankCategoryMax).toStdString();
    t.table.on = false;   // (a bank table's ON is never used: & is its switch)
    t.table.speed = v.hasProperty ("speed") ? juce::jlimit (0, 64, (int) v["speed"]) : 1;
    if (const auto* rows = v["rows"].getArray())
        for (int i = 0; i < rows->size() && i < kTableRows; ++i)
        {
            const auto& rv = rows->getReference (i);
            auto& r = t.table.rows[i];
            if (rv.hasProperty ("note")) r.note = juce::jlimit (-48, 48, (int) rv["note"]);
            if (rv.hasProperty ("vol")) { const auto s = rv["vol"].toString(); r.vol = juce::jlimit (0, 64, s.getHexValue32()); }
            uint8_t c = 0, p = 0;
            if (parseRowCommand (rv["fx1"].toString(), c, p)) { r.cmd = c; r.param = p; }
            if (parseRowCommand (rv["fx2"].toString(), c, p)) { r.cmd2 = c; r.param2 = p; }
        }
    if (slot != nullptr)
    {
        const auto s = v["slot"].toString();
        const int n = s.isEmpty() ? 0 : s.getHexValue32();
        *slot = n >= 1 && n <= kBankSlots ? n - 1 : -1;
    }
    out = std::move (t);
    return true;
}

bool writeTable (const juce::File& f, const BankTable& t)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("format", kTableFormat);
    o->setProperty ("version", kFileVersion);
    o->setProperty ("table", tableToVar (t));
    return f.replaceWithText (juce::JSON::toString (juce::var (o)));
}

bool readTable (const juce::File& f, BankTable& out, juce::String& error)
{
    const auto v = juce::JSON::parse (f.loadFileAsString());
    if (! v.isObject()) { error = "NOT A TABLE FILE"; return false; }
    // a bank file's first table will do too
    if (v["format"].toString() == kBankFormat)
    {
        const auto* tables = v["tables"].getArray();
        if (tables == nullptr || tables->isEmpty() || ! tableFromVar (tables->getReference (0), out)) { error = "THE BANK FILE HAS NO TABLES"; return false; }
        return true;
    }
    if (v["format"].toString() != kTableFormat) { error = "NOT A TABLE FILE"; return false; }
    if ((int) v["version"] > kFileVersion) { error = "MADE BY A NEWER VERSION"; return false; }
    if (! tableFromVar (v["table"], out)) { error = "THE FILE'S TABLE IS DAMAGED"; return false; }
    return true;
}

bool writeBank (const juce::File& f, const std::array<BankTable, kBankSlots>& bank)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("format", kBankFormat);
    o->setProperty ("version", kFileVersion);
    juce::Array<juce::var> tables;
    for (int i = 0; i < kBankSlots; ++i)
        if (bank[(size_t) i].present()) tables.add (tableToVar (bank[(size_t) i], i));
    o->setProperty ("tables", tables);
    return f.replaceWithText (juce::JSON::toString (juce::var (o)));
}

bool readBank (const juce::File& f, std::vector<std::pair<int, BankTable>>& out, juce::String& error)
{
    out.clear();
    const auto v = juce::JSON::parse (f.loadFileAsString());
    if (! v.isObject()) { error = "NOT A TABLE BANK FILE"; return false; }
    if (v["format"].toString() == kTableFormat)
    {
        // a single table file: one table, no slot of its own
        BankTable t;
        if (! tableFromVar (v["table"], t)) { error = "THE FILE'S TABLE IS DAMAGED"; return false; }
        out.emplace_back (-1, std::move (t));
        return true;
    }
    if (v["format"].toString() != kBankFormat) { error = "NOT A TABLE BANK FILE"; return false; }
    if ((int) v["version"] > kFileVersion) { error = "MADE BY A NEWER VERSION"; return false; }
    const auto* tables = v["tables"].getArray();
    if (tables == nullptr) { error = "THE BANK FILE IS DAMAGED"; return false; }
    for (const auto& tv : *tables)
    {
        BankTable t; int slot = -1;
        if (tableFromVar (tv, t, &slot)) out.emplace_back (slot, std::move (t));
        if ((int) out.size() >= kBankSlots) break;
    }
    return true;
}
} // namespace prv::tablefile
