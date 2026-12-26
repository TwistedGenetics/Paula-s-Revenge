// Paula's Revenge - right-click EFFECT COMMANDS (v1.01, mock-up B): a short list of commands on the left; on the
// right a how-to card for the one picked: what it does, its digits big with what each one means (click a digit and
// type, or turn the wheel over it), the values each digit can be, and examples to click into the pattern
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "Panels.h"
#include "../engine/Commands.h"

namespace prv::ui
{
class CommandPicker : public juce::Component
{
public:
    CommandPicker();
    // the command with the value built (CommandInfo::param holds it)
    std::function<void (const CommandInfo&)> onPick;
    // (Test Build 6, WP1) the commands it lists (null: the whole registry, commandList()); the TABLE page gives it
    // tableCommandList(), so a TABLE row is picked with the same window, names, digits and keys as the pattern
    const std::vector<CommandInfo>* entries = nullptr;
    const std::vector<CommandInfo>& cmds() const { return entries != nullptr ? *entries : commandList(); }
    // (Test Build 6, WP1) set: a CLEAR (DEL) key beside INSERT - the cell's command taken out (Delete / Backspace too)
    std::function<void()> onClear;
    std::function<void()> onSelectMatching;   // (PW.4 C10) SELECT ALL MATCHING - shown only where set (a pattern cell that holds a command)
    std::function<void()> onCancel;
    // (PF-012) REAL-TIME EDITING: opened on a cell that already holds a command, every change made here goes out at once
    // (the owner writes it into the pattern: it is heard on the command's next trigger, the window still open)
    std::function<void (const CommandInfo&)> onLive;
    bool live = false;
    uint8_t value() const { return param; }
    // context for the cell the list was opened on: a name and an overview to use instead of
    // the usual ones (empty = usual), and the line describing a command + value
    std::function<juce::String (const CommandInfo&)> nameFor, overviewFor;
    std::function<juce::String (uint8_t cmd, uint8_t param)> describe;
    std::function<std::vector<CommandPart> (const CommandInfo&)> partsFor;   // what each digit means (default: commandParts)
    std::function<std::vector<uint8_t> (const CommandInfo&)> examplesFor;   // (default: commandExamples)
    juce::String rowTextFor (int row) const;

    // shows the list, the current command highlighted, its value on the card
    void open (int currentCmd, uint8_t currentParam);
    int  highlighted() const { return list.selected; }
    void select (int row);                 // a command onto the card (it starts from its first example)
    void pick (int row);                   // (select + INSERT)
    void insert();                         // INSERT: the command, with the value on the card, into the pattern
    void setValue (uint8_t v) { param = v; repaint(); liveOut(); }
    void choose (int part, int choice);    // a digit set to one of its values (tests)
    void pickExample (int k);              // an example into the pattern
    int  exampleCount() const { return (int) examples.size(); }
    bool fromExample = false;              // (the last pick was an example: # CHORD puts that chord in, no list)
    juce::String readout() const;          // "U 2 3 = ROLL FOR 3 LINES"
    int partCount() const { return (int) parts.size(); }

    void paint (juce::Graphics&) override;
    void resized() override;
    bool pol() const;             // (PW.7) the approved window: over the whole app, the page behind it darkened
    void paintPolar (juce::Graphics&);
    juce::Rectangle<float> window() const;   // the window itself, in this component
    juce::String place;           // "TRK 01 / ROW 11 / FX": where it goes, at the right of its heading
    bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::function<void()> onClose;   // a click outside the window (not set: as Esc)
    void inputAttemptWhenModal() override { if (onClose) onClose(); else if (onCancel) onCancel(); }

private:
    PixList list;
    PixButton insertBtn { "INSERT (ENTER)" }, cancelBtn { "CANCEL (ESC)" }, clearBtn { "CLEAR (DEL)" }, matchBtn { "SELECT ALL MATCHING" };
    std::vector<CommandPart> parts;
    std::vector<uint8_t> examples;
    std::vector<juce::Rectangle<float>> digitBoxes, exampleRows;   // (where they were drawn: clicks)
    juce::Rectangle<float> cardArea;
    uint8_t param = 0;
    int shownRow = -1;
    int digit = -1;                        // the digit being typed into (0: X / XX, 1: Y), -1 none

    void loadCard();
    void liveOut();
    bool opening = false;
    void nudge (int part, int by);
    void typeDigit (int hex);
    static juce::StringArray wrap (const juce::String& text, int chars);
};
} // namespace prv::ui
