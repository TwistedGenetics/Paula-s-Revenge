// Paula's Revenge - HELP: the illustrated manual, built into the app (PF-024). One source, docs/manual-src: tools/make_manual.py makes
// the pages read here (docs/manual/help.zip: help.txt and its pictures) and the three PDFs from the same chapters. Nothing is fetched
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "Panels.h"
#include <unordered_map>

namespace prv::ui
{
class HelpPage : public juce::Component
{
public:
    HelpPage();
    ~HelpPage() override;

    std::function<void()> onClose;
    std::function<void (const juce::String&)> onStatus;
    bool launchPdf = true;              // (tests: write the PDF out, but don't open it)

    void opened();
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

    int  chapterCount() const { return (int) chapters.size(); }
    juce::String chapterName (int i) const { return i >= 0 && i < (int) chapters.size() ? chapters[(size_t) i].name : juce::String(); }
    void showChapter (int i);
    bool showChapterNamed (const juce::String& startsWith);   // (the menu's FX Command Reference...)
    int  currentChapter() const;
    int  topRow() const;                 // the first line in sight
    int  rowCount() const { return (int) rows.size(); }
    juce::String rowText (int i) const { return i >= 0 && i < (int) rows.size() ? rows[(size_t) i].text : juce::String(); }
    int  pictureCount() const;           // (figures laid out; pictureMissing: any whose picture isn't in the app)
    juce::StringArray picturesMissing() const;

    enum class Pdf { Manual, Keys, Commands };
    juce::File openPdf (Pdf = Pdf::Manual);   // the built-in PDF, written out and opened

    // how it is read, kept on this computer: the text's size, and a light page (as printed) or the scheme's own colours
    void setTextSize (float);
    float textSize() const { return zoom; }
    void setLightPage (bool);
    bool lightPage() const { return light; }

    // SEARCH: typing searches the manual (2 characters or more); Enter / Cmd+G the next match, Shift+Enter the one before; Esc clears it
    // (Esc again closes HELP)
    void setSearch (const juce::String&);
    juce::String search() const { return query; }
    int  matchCount() const { return (int) matchRows.size(); }
    int  currentMatch() const { return matchIndex; }   // -1 = none
    int  currentMatchRow() const { return matchIndex >= 0 ? matchRows[(size_t) matchIndex] : -1; }
    void nextMatch (int dir);
    int  listedChapters() const { return (int) listChapters.size(); }   // (chapters with a match while searching)
    juce::String copyText (int chapter);   // right-click: a chapter (-1 = all) to the clipboard

private:
    enum class Style { Body, Bold, Code };
    // one line of docs/manual/help.txt
    struct Item { char kind = 'T'; juce::StringArray cols; };
    std::vector<Item> items;
    struct Chapter { juce::String name; int row = 0; };
    std::vector<Chapter> chapters;
    struct Run { juce::String text; Style style = Style::Body; float x = 0; int at = 0; };   // (at: its first letter in the line's text)
    // a line as laid out at this width: words, or a picture; `back`: the box it stands in
    struct Row { juce::String text; std::vector<Run> runs; float y = 0, h = 0, size = 0; int chapter = -1; char kind = 'T'; int back = 0; juce::String image; float w = 0, reach = 0; float boxX = 0; bool first = false, last = false; };
    std::vector<Row> rows;
    float scroll = 0, total = 0, laidOutW = -1, zoom = 1.0f;
    bool light = true;
    PixList list;
    PixButton pdfBtn { "PDF..." }, closeBtn { "CLOSE" }, smaller { "A-" }, larger { "A+" }, pageBtn { "LIGHT PAGE", true };
    juce::Rectangle<int> textArea, scrollBar, searchArea;
    float dragFrom = -1, dragTop = 0;
    juce::String query, bigPicture;
    std::vector<int> matchRows, listChapters;
    int matchIndex = -1;

    // the pictures: read from the app's own copy when they come into sight, the last few kept
    std::unique_ptr<juce::MemoryInputStream> zipData;
    std::unique_ptr<juce::ZipFile> zip;
    struct Picture { juce::String name; juce::Image image; };
    std::vector<Picture> pictures;
    juce::Image picture (const juce::String& name);

    juce::Typeface::Ptr faces[3];
    std::unordered_map<std::string, float> widths[3];
    juce::Font font (Style, float size) const;
    float widthOf (Style, const juce::String&, float size);

    void read();
    void layout();
    void findMatches();
    void searchStatus();
    float textW() const;
    float maxScroll() const;
    void scrollTo (float y);
    void scrollToRow (int row);
    int rowAt (float y) const;
};
} // namespace prv::ui
