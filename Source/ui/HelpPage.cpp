// Paula's Revenge - HELP: the illustrated manual, built into the app
#include "HelpPage.h"
#include "ChoiceBox.h"
#include "modern/ModernTheme.h"
#include "../Prefs.h"
#include <PrvFonts.h>
#include <BinaryData.h>

namespace prv::ui
{
namespace
{
    constexpr float kBody = 20.0f;       // the text's size at 100 %, before the window's own scale
    struct PageLook { juce::Colour page, ink, soft, head, rule, box, code, table, mark, markNow; };
    PageLook look (bool light)
    {
        // a light page is a printed page, black on cream whatever the colour scheme; its headings and boxes take the scheme's own accent, dark enough
        // to read (about 9 : 1). The other page is the scheme's
        if (light)
        {
            const juce::Colour page (0xfffdfbf5); auto head = modern::live().accent; head = juce::Colour::fromHSV (head.getHue(), std::min (0.9f, head.getSaturation() * 1.2f), 0.40f, 1.0f);
            return { page, juce::Colour (0xff1a1a1a), juce::Colour (0xff4a4a4a), head, juce::Colour (0xffc9c4b6), page.interpolatedWith (modern::live().accent, 0.10f), juce::Colour (0xfff0f0f0),
                     juce::Colour (0xffe6e9ec), juce::Colour (0xffffe58a), juce::Colour (0xffffb000) };
        }
        return { Theme::paper, Theme::ink, Theme::ink.withAlpha (0.8f), Theme::ink, Theme::band, Theme::panel, Theme::panel, Theme::panel, juce::Colour (0xff6a5a10), juce::Colour (0xffa06a00) };
    }
}

HelpPage::HelpPage()
{
    setWantsKeyboardFocus (true);
    setOpaque (true);
    faces[0] = juce::Typeface::createSystemTypefaceFor (PrvFonts::AtkinsonHyperlegibleRegular_ttf, (size_t) PrvFonts::AtkinsonHyperlegibleRegular_ttfSize);
    faces[1] = juce::Typeface::createSystemTypefaceFor (PrvFonts::AtkinsonHyperlegibleBold_ttf, (size_t) PrvFonts::AtkinsonHyperlegibleBold_ttfSize);
    faces[2] = juce::Typeface::createSystemTypefaceFor (PrvFonts::JetBrainsMonoBold_ttf, (size_t) PrvFonts::JetBrainsMonoBold_ttfSize);
    zoom = juce::jlimit (0.8f, 1.8f, (float) prefs().getDoubleValue ("helpTextSize", 1.0));
    light = prefs().getBoolValue ("helpLightPage", true);
    read();
    for (int i = 0; i < (int) chapters.size(); ++i) listChapters.push_back (i);
    list.getNumRows = [this] { return (int) listChapters.size(); };
    list.getRowText = [this] (int lr) { return chapters[(size_t) listChapters[(size_t) lr]].name.toUpperCase(); };
    list.onClick = [this] (int lr, const juce::MouseEvent&)
    {
        const int r = listChapters[(size_t) lr];
        // searching: the chapter's first match, else its start
        for (int m = 0; m < (int) matchRows.size(); ++m)
            if (rows[(size_t) matchRows[(size_t) m]].chapter == r) { matchIndex = m; scrollToRow (matchRows[(size_t) m]); searchStatus(); grabKeyboardFocus(); return; }
        showChapter (r);
        grabKeyboardFocus();
    };
    pdfBtn.onClick = [this]
    {
        juce::Component::SafePointer<HelpPage> safe (this);
        auto open = [safe] (Pdf p) { return [safe, p] { if (safe != nullptr) safe->openPdf (p); }; };
        showMenu ("OPEN A PDF", { { "THE ILLUSTRATED MANUAL", open (Pdf::Manual) }, { "KEYBOARD GUIDE", open (Pdf::Keys) }, { "FX COMMAND REFERENCE", open (Pdf::Commands) } });
    };
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    smaller.onClick = [this] { setTextSize (zoom - 0.1f); grabKeyboardFocus(); };
    larger.onClick = [this] { setTextSize (zoom + 0.1f); grabKeyboardFocus(); };
    pageBtn.onClick = [this] { setLightPage (! light); grabKeyboardFocus(); };
    pageBtn.setToggleState (light, juce::dontSendNotification);
    for (auto* c : std::initializer_list<juce::Component*> { &list, &pdfBtn, &closeBtn, &smaller, &larger, &pageBtn }) addAndMakeVisible (c);
}

HelpPage::~HelpPage() = default;

void HelpPage::read()
{
    zipData = std::make_unique<juce::MemoryInputStream> (PrvDocs::help_zip, (size_t) PrvDocs::help_zipSize, false);
    zip = std::make_unique<juce::ZipFile> (*zipData);
    const int at = zip->getIndexOfFileName ("help.txt");
    std::unique_ptr<juce::InputStream> in (at >= 0 ? zip->createStreamForEntry (at) : nullptr);
    if (in == nullptr) return;
    for (const auto& l : juce::StringArray::fromLines (in->readEntireStreamAsString()))
    {
        if (l.length() < 1) continue;
        Item it; it.kind = (char) l[0]; it.cols.addTokens (l.substring (2), "\t", "");
        if (it.kind == 'C') chapters.push_back ({ it.cols[0], 0 });
        items.push_back (std::move (it));
    }
}

juce::Image HelpPage::picture (const juce::String& name)
{
    for (size_t i = 0; i < pictures.size(); ++i) if (pictures[i].name == name) return pictures[i].image;
    const int at = zip != nullptr ? zip->getIndexOfFileName ("img/" + name) : -1;
    juce::Image img;
    if (std::unique_ptr<juce::InputStream> in (at >= 0 ? zip->createStreamForEntry (at) : nullptr); in != nullptr) img = juce::ImageFileFormat::loadFrom (*in);
    if (pictures.size() >= 8) pictures.erase (pictures.begin());
    pictures.push_back ({ name, img });
    return img;
}

juce::Font HelpPage::font (Style s, float size) const { return juce::Font (juce::FontOptions (faces[(int) s]).withHeight (s == Style::Code ? size * 0.94f : size)); }

float HelpPage::widthOf (Style s, const juce::String& t, float size)
{
    auto& w = widths[(int) s]; const auto key = t.toStdString();
    auto it = w.find (key);
    if (it == w.end()) it = w.emplace (key, juce::GlyphArrangement::getStringWidth (font (s, 100.0f), t)).first;
    return it->second * size / 100.0f;
}

void HelpPage::opened()
{
    laidOutW = -1;
    layout();
    grabKeyboardFocus();
    repaint();
}

float HelpPage::textW() const { const float s = modern::live().s (1); return std::min ((float) textArea.getWidth() - s * 56, s * 900 * std::max (1.0f, zoom)); }
float HelpPage::maxScroll() const { return std::max (0.0f, total - (float) textArea.getHeight()); }

void HelpPage::layout()
{
    const float width = textW();
    if (width < 60 || std::abs (width - laidOutW) < 0.5f) return;
    const int keep = rows.empty() ? -1 : topRow(); const float share = maxScroll() > 0 ? scroll / maxScroll() : 0;
    laidOutW = width; rows.clear();
    const float s = modern::live().s (1), body = s * kBody * zoom;
    float y = s * 18; int chapter = -1;

    // words with **bold** and `code` in them, wrapped; every line but the first starts at `hang`
    auto words = [&] (const juce::String& text, char kind, float x, float hang, float right, float size, float lead, Style base, int back)
    {
        struct Word { juce::String t; Style st; bool space; };
        std::vector<Word> ws; Style st = base; juce::String cur; bool space = false;
        auto push = [&] { if (cur.isNotEmpty()) { ws.push_back ({ cur, st, space }); cur.clear(); space = false; } };
        for (int i = 0; i < text.length(); ++i)
        {
            const auto c = text[i];
            if (c == '*' && text[i + 1] == '*' && st != Style::Code) { push(); st = st == Style::Bold ? base : Style::Bold; ++i; continue; }
            if (c == '`') { push(); st = st == Style::Code ? base : Style::Code; continue; }
            if (c == ' ') { push(); space = true; continue; }
            cur << juce::String::charToString (c);
        }
        push();
        Row r; float at = x; bool first = true;
        auto line = [&] { r.y = y; r.h = size * lead; r.size = size; r.chapter = chapter; r.kind = kind; r.back = back; r.first = first; rows.push_back (std::move (r)); r = {}; y += size * lead; first = false; at = hang; };
        for (size_t i = 0; i < ws.size(); ++i)
        {
            // (what stands together without a space wraps together: "**SONG**,")
            float w = 0; size_t end = i; do { w += widthOf (ws[end].st, ws[end].t, size); ++end; } while (end < ws.size() && ! ws[end].space);
            const float gap = ws[i].space && ! r.runs.empty() ? widthOf (Style::Body, "n n", size) - 2 * widthOf (Style::Body, "n", size) : 0;
            if (! r.runs.empty() && at + gap + w > right) line(); else { at += gap; if (gap > 0) r.text << " "; }
            for (; i < end; ++i)
            {
                const float ww = widthOf (ws[i].st, ws[i].t, size);
                r.runs.push_back ({ ws[i].t, ws[i].st, at, r.text.length() }); r.text << ws[i].t; at += ww;
            }
            --i;
        }
        if (! r.runs.empty() || first) line();
        if (! rows.empty()) rows.back().last = true;
    };
    auto gap = [&] (float h) { y += h; };
    std::vector<float> cols; int boxes = 0;   // (a table's columns, from its widest cells; box numbers tell neighbours apart)
    for (size_t i = 0; i < items.size(); ++i)
    {
        const auto& it = items[i]; const auto& t = it.cols[0];
        switch (it.kind)
        {
            case 'C': ++chapter; if (! rows.empty()) gap (body * 3.2f); chapters[(size_t) chapter].row = (int) rows.size(); words (t, 'C', 0, 0, width, body * 1.75f, 1.35f, Style::Bold, 0); gap (body * 0.7f); break;
            case 'H': gap (body * 0.9f); words (t, 'H', 0, 0, width, body * 1.3f, 1.4f, Style::Bold, 0); gap (body * 0.35f); break;
            case 'S': gap (body * 0.5f); words (t, 'S', 0, 0, width, body * 1.08f, 1.4f, Style::Bold, 0); gap (body * 0.2f); break;
            case 'T': words (t, 'T', 0, 0, width, body, 1.5f, Style::Body, 0); gap (body * 0.6f); break;
            case 'B':
            {
                const float in = body * (1.3f + 1.3f * (float) t.getIntValue()); const int row = (int) rows.size();
                words (it.cols[1], 'B', in, in, width, body, 1.5f, Style::Body, 0); rows[(size_t) row].boxX = in - body * 0.75f; gap (body * 0.32f); break;
            }
            case 'N': { const float in = body * 1.9f; const int row = (int) rows.size(); words (it.cols[1], 'N', in, in, width, body, 1.5f, Style::Body, 0); rows[(size_t) row].runs.insert (rows[(size_t) row].runs.begin(), { t + ".", Style::Bold, 0.0f, -1 }); gap (body * 0.45f); break; }
            case 'P':   // lines as they stand in the pattern
            {
                if (i == 0 || items[i - 1].kind != 'P') { ++boxes; gap (body * 0.5f); }
                Row r; r.kind = 'P'; r.chapter = chapter; r.y = y; r.h = body * 1.42f; r.size = body * 0.92f; r.back = boxes; r.text = it.cols.joinIntoString ("\t"); r.runs.push_back ({ r.text, Style::Code, body * 0.8f, 0 });
                r.first = i == 0 || items[i - 1].kind != 'P'; r.last = i + 1 >= items.size() || items[i + 1].kind != 'P'; y += r.h; rows.push_back (std::move (r)); if (rows.back().last) gap (body * 0.9f);
                break;
            }
            case 'X':   // a box: its first line its title
            {
                const bool head = i == 0 || items[i - 1].kind != 'X'; if (head) { ++boxes; gap (body * 0.6f); y += body * 0.5f; }
                words (it.cols[1], 'X', body, body, width - body, head ? body * 1.02f : body, 1.5f, head ? Style::Bold : Style::Body, boxes); gap (body * 0.25f);
                if (i + 1 >= items.size() || items[i + 1].kind != 'X') { y += body * 0.4f; gap (body * 0.8f); }
                break;
            }
            case 'R': case 'r':   // a table: its heading row, then its rows
            {
                if (it.kind == 'R')
                {
                    gap (body * 0.3f); ++boxes; const int n = it.cols.size(); std::vector<float> want ((size_t) n, 0.0f);
                    for (size_t k = i; k < items.size() && (k == i || items[k].kind == 'r'); ++k) for (int c = 0; c < n; ++c) want[(size_t) c] = std::max (want[(size_t) c], widthOf (Style::Bold, items[k].cols[c].replace ("**", "").replace ("`", ""), body) * 1.04f + body);
                    float sum = 0; for (auto v : want) sum += v; cols.assign (1, 0.0f);
                    if (sum > width) { // the narrow columns keep what they need (up to a third); the wide ones share the rest
                        float fixed = 0, wide = 0; for (auto& v : want) { if (v <= width * 0.26f) fixed += v; else wide += std::min (v, width * 1.6f); } const float room = std::max (width * 0.3f, width - fixed);
                        for (auto& v : want) if (v > width * 0.26f) v = room * std::min (v, width * 1.6f) / std::max (1.0f, wide); }
                    for (auto v : want) cols.push_back (cols.back() + v);
                }
                const float y0 = y; float bottom = y; const int firstRow = (int) rows.size(); y += body * 0.25f; const float top = y;
                for (int c = 0; c < it.cols.size() && c + 1 < (int) cols.size(); ++c)
                { y = top; words (it.cols[c], it.kind, cols[(size_t) c] + body * 0.4f, cols[(size_t) c] + body * 0.4f, cols[(size_t) c + 1] - body * 0.4f, body, 1.42f, it.kind == 'R' ? Style::Bold : Style::Body, boxes); bottom = std::max (bottom, y); }
                y = bottom + body * 0.25f; { Row r; r.kind = '-'; r.chapter = chapter; r.y = y0; r.h = y - y0; r.back = it.kind == 'R' ? 1 : 0; r.w = std::min (width, cols.back()); rows.insert (rows.begin() + firstRow, std::move (r)); }
                if (i + 1 >= items.size() || items[i + 1].kind != 'r') gap (body * 0.9f);
                break;
            }
            case 'F':   // a picture: name, width, height, how much of the page's width, its caption
            {
                gap (body * 0.5f); Row r; r.kind = 'F'; r.chapter = chapter; r.image = t; r.y = y; const float iw = (float) it.cols[1].getIntValue(), ih = (float) it.cols[2].getIntValue();
                r.w = width * juce::jlimit (0.2f, 1.0f, it.cols[3].getFloatValue()); r.h = r.w * ih / std::max (1.0f, iw); y += r.h; rows.push_back (std::move (r)); gap (body * 0.4f);
                words (it.cols[4], 'c', 0, 0, width, body * 0.94f, 1.45f, Style::Bold, 0); gap (body * 0.4f); break;
            }
            case 'K': { const float in = body * 1.9f; const int row = (int) rows.size(); words (it.cols[1], 'K', in, in, width, body, 1.45f, Style::Body, 0); rows[(size_t) row].runs.insert (rows[(size_t) row].runs.begin(), { t, Style::Bold, 0.0f, -1 }); gap (body * 0.25f);
                        if (i + 1 >= items.size() || items[i + 1].kind != 'K') gap (body * 0.6f); break; }
            default: break;
        }
    }
    total = y + s * 30;
    float reach = 0; for (auto& r : rows) r.reach = reach = std::max (reach, r.y + r.h);   // (a table's cells stand side by side)
    if (keep >= 0 && keep < (int) rows.size()) scroll = juce::jlimit (0.0f, maxScroll(), share * maxScroll());
    if (query.length() >= 2) findMatches();
}

int HelpPage::rowAt (float y) const
{
    auto it = std::lower_bound (rows.begin(), rows.end(), y, [] (const Row& r, float v) { return r.reach <= v; });
    return juce::jlimit (0, std::max (0, (int) rows.size() - 1), (int) (it - rows.begin()));
}

int HelpPage::topRow() const { return rowAt (scroll); }

void HelpPage::scrollTo (float y)
{
    scroll = juce::jlimit (0.0f, maxScroll(), y);
    list.selected = 0;
    for (int i = 0; i < (int) listChapters.size(); ++i) if (listChapters[(size_t) i] <= currentChapter()) list.selected = i;
    list.ensureVisible (list.selected);
    list.repaint();
    repaint();
}

void HelpPage::scrollToRow (int row) { if (row >= 0 && row < (int) rows.size()) scrollTo (rows[(size_t) row].y - (float) textArea.getHeight() * 0.18f); }

void HelpPage::showChapter (int i)
{
    if (i < 0 || i >= (int) chapters.size()) return;
    layout(); bigPicture.clear();
    if (chapters[(size_t) i].row < (int) rows.size()) scrollTo (rows[(size_t) chapters[(size_t) i].row].y - modern::live().s (14));
}

bool HelpPage::showChapterNamed (const juce::String& n)
{
    if (query.isNotEmpty()) setSearch ({});
    for (int i = 0; i < (int) chapters.size(); ++i) if (chapters[(size_t) i].name.fromFirstOccurrenceOf (" ", false, false).startsWithIgnoreCase (n)) { showChapter (i); return true; }
    return false;
}

int HelpPage::currentChapter() const
{
    int c = 0; const float y = scroll + modern::live().s (20);
    for (int i = 0; i < (int) chapters.size(); ++i) if (chapters[(size_t) i].row < (int) rows.size() && rows[(size_t) chapters[(size_t) i].row].y <= y) c = i;
    return c;
}

int HelpPage::pictureCount() const { int n = 0; for (const auto& r : rows) if (r.kind == 'F') ++n; return n; }
juce::StringArray HelpPage::picturesMissing() const { juce::StringArray out; for (const auto& r : rows) if (r.kind == 'F' && zip->getIndexOfFileName ("img/" + r.image) < 0) out.add (r.image); return out; }

juce::File HelpPage::openPdf (Pdf which)
{
    struct Doc { const char* name; const void* data; int size; };
    const Doc d = which == Pdf::Keys ? Doc { "Twisted Tracker Keyboard Guide.pdf", PrvDocs::TwistedTrackerKeys_pdf, PrvDocs::TwistedTrackerKeys_pdfSize }
                : which == Pdf::Commands ? Doc { "Twisted Tracker FX Commands.pdf", PrvDocs::TwistedTrackerFXCommands_pdf, PrvDocs::TwistedTrackerFXCommands_pdfSize }
                : Doc { "Twisted Tracker Manual.pdf", PrvDocs::TwistedTrackerManual_pdf, PrvDocs::TwistedTrackerManual_pdfSize };
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (d.name);
    const bool ok = f.replaceWithData (d.data, (size_t) d.size);
    if (ok && launchPdf) f.startAsProcess();
    if (onStatus) onStatus (ok ? "OPENING " + juce::String (d.name).toUpperCase() : juce::String ("THE PDF COULDN'T BE WRITTEN: IS THE DISK FULL?"));
    return f;
}

juce::String HelpPage::copyText (int chapter)
{
    layout();
    juce::StringArray out; juce::String para; char kind = 0;
    auto flush = [&] { if (para.isNotEmpty()) out.add (para); para.clear(); };
    for (const auto& r : rows)
    {
        if ((chapter >= 0 && r.chapter != chapter) || r.kind == '-' || r.kind == 'F') continue;
        // (a paragraph as one line again, whatever the window's width)
        if (r.first || r.kind != kind || r.kind == 'P') flush();
        juce::String mark; if (! r.runs.empty() && r.runs.front().at < 0) mark = r.runs.front().text + " "; if (r.first && r.kind == 'B') mark = "* ";
        para << (para.isEmpty() ? mark : juce::String (" ")) << r.text; kind = r.kind;
    }
    flush();
    const auto text = out.joinIntoString ("\n");
    juce::SystemClipboard::copyTextToClipboard (text);
    if (onStatus) onStatus (chapter >= 0 ? "CHAPTER COPIED - PASTE IT ANYWHERE" : "THE WHOLE MANUAL COPIED - PASTE IT ANYWHERE");
    return text;
}

void HelpPage::setTextSize (float z)
{
    zoom = juce::jlimit (0.8f, 1.8f, std::round (z * 10.0f) / 10.0f); prefs().setValue ("helpTextSize", (double) zoom);
    const int c = currentChapter(); const float into = rows.empty() ? 0 : (scroll - rows[(size_t) chapters[(size_t) c].row].y);
    const float was = total; laidOutW = -1; layout();
    if (! rows.empty()) scrollTo (rows[(size_t) chapters[(size_t) c].row].y + (into > 0 && was > 0 ? into * total / was : into));
    if (onStatus) onStatus ("HELP TEXT " + juce::String (juce::roundToInt (zoom * 100)) + "%");
}

void HelpPage::setLightPage (bool on)
{
    light = on; prefs().setValue ("helpLightPage", on); pageBtn.setToggleState (on, juce::dontSendNotification); repaint();
    if (onStatus) onStatus (on ? "HELP: DARK TEXT ON A LIGHT PAGE" : "HELP: IN YOUR COLOUR SCHEME");
}

void HelpPage::findMatches()
{
    matchRows.clear();
    listChapters.clear();
    if (query.length() >= 2)
    {
        for (int i = 0; i < (int) rows.size(); ++i)
            if (rows[(size_t) i].text.containsIgnoreCase (query))
            {
                matchRows.push_back (i);
                const int c = rows[(size_t) i].chapter;
                if (c >= 0 && (listChapters.empty() || listChapters.back() != c)) listChapters.push_back (c);
            }
    }
    else for (int i = 0; i < (int) chapters.size(); ++i) listChapters.push_back (i);
    list.repaint();
}

void HelpPage::setSearch (const juce::String& q)
{
    query = q; bigPicture.clear();
    layout();
    findMatches();
    matchIndex = -1;
    if (! matchRows.empty())
    {
        // the first match from where the page is; a chapter named that comes first
        matchIndex = 0; const int from = topRow();
        for (int m = 0; m < (int) matchRows.size(); ++m) if (matchRows[(size_t) m] >= from) { matchIndex = m; break; }
        for (int m = 0; m < (int) matchRows.size(); ++m) if (rows[(size_t) matchRows[(size_t) m]].kind == 'C') { matchIndex = m; break; }
        scrollToRow (matchRows[(size_t) matchIndex]);
    }
    else scrollTo (scroll);
    searchStatus();
    repaint();
}

void HelpPage::nextMatch (int dir)
{
    if (matchRows.empty()) return;
    const int n = (int) matchRows.size();
    matchIndex = ((matchIndex < 0 ? 0 : matchIndex + dir) % n + n) % n;
    scrollToRow (matchRows[(size_t) matchIndex]);
    searchStatus();
}

void HelpPage::searchStatus()
{
    if (! onStatus) return;
    if (query.length() < 2) onStatus (query.isEmpty() ? juce::String ("HELP: TYPE TO SEARCH THE MANUAL") : juce::String ("KEEP TYPING..."));
    else if (matchRows.empty()) onStatus ("NOT FOUND: " + query.toUpperCase());
    else onStatus (juce::String (matchIndex + 1) + " OF " + juce::String ((int) matchRows.size()) + " - ENTER: NEXT, SHIFT+ENTER: BACK, ESC: CLEAR");
}

void HelpPage::resized()
{
    const float px = Theme::px;
    const int rowHt = (int) (px * 11), gap = (int) std::max (2.0f, px * 1.5f);
    auto charsW = [px] (int c) { return (int) (px * 6 * c + px * 4); };
    auto r = getLocalBounds().reduced (gap);
    auto head = r.removeFromTop (rowHt);
    auto key = [&] (juce::Component& c, int chars) { c.setBounds (head.removeFromRight (charsW (chars))); head.removeFromRight (gap); };
    key (closeBtn, 5); key (pdfBtn, 6); key (pageBtn, 10); key (larger, 2); key (smaller, 2); head.removeFromRight (gap);
    // the search box: after the title when there's room, else the whole of the rest
    const int titleW = charsW (22) + gap * 2;
    searchArea = head.getWidth() - titleW >= charsW (24) ? head.withTrimmedLeft (titleW) : head;
    r.removeFromTop (gap);
    list.setBounds (r.removeFromLeft (std::min (charsW (26), r.getWidth() * 2 / 5)));
    r.removeFromLeft (gap * 2);
    scrollBar = r.removeFromRight ((int) (px * 6));
    r.removeFromRight (gap);
    textArea = r;
    if (! isVisible()) return;   // (RC1's preflight, NEW-119) the whole manual was laid out at every size the window took, with HELP shut. opened() lays it out
    layout();
    scrollTo (scroll);
}

void HelpPage::paint (juce::Graphics& g)
{
    const float px = Theme::px, s = modern::live().s (1); const auto L = look (light);
    g.fillAll (Theme::panel);
    const auto headRow = getLocalBounds().reduced ((int) std::max (2.0f, px * 1.5f)).removeFromTop ((int) (px * 11)).toFloat();
    if (searchArea.getX() > (int) headRow.getX() + 2) PixelFont::drawLeft (g, "HELP - TWISTED TRACKER", headRow, px, Theme::ink);
    {
        g.setColour (Theme::paper);
        g.fillRect (searchArea);
        Theme::bevel (g, searchArea.toFloat(), false, std::max (1.0f, px * 0.5f));
        juce::String t = query.isEmpty() ? juce::String ("TYPE TO SEARCH")
                                         : "SEARCH: " + query.toUpperCase() + "_" + (query.length() >= 2 ? "  " + (matchRows.empty() ? juce::String ("NONE") : juce::String (matchIndex + 1) + "/" + juce::String ((int) matchRows.size())) : juce::String());
        const int fit = (int) ((searchArea.getWidth() - px * 6) / (px * PixelFont::kCellW));
        if (t.length() > fit) t = t.substring (0, std::max (0, fit));
        PixelFont::drawLeft (g, t, searchArea.toFloat().reduced (px * 3, 0), px, query.isEmpty() ? Theme::faint : Theme::ink);
    }
    g.setColour (L.page);
    g.fillRect (textArea);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (textArea);
        const float x0 = (float) textArea.getX() + s * 28, y0 = (float) textArea.getY() - scroll, w = textW();
        const float top = scroll, bottom = scroll + (float) textArea.getHeight();
        auto place = [&] (const Row& r) { return juce::Rectangle<float> (x0, y0 + r.y, w, r.h); };
        // the boxes and the tables' lines first, whole
        const int from = std::max (0, rowAt (top) - 40);
        for (int i = from; i < (int) rows.size() && rows[(size_t) i].y < bottom + s * 600; ++i)
        {
            const auto& r = rows[(size_t) i];
            if (r.kind == '-') { const auto b = place (r).withWidth (r.w); if (r.back != 0) { g.setColour (L.table); g.fillRect (b); } g.setColour (L.rule); g.fillRect (b.withTop (b.getBottom() - 1.0f)); }
            else if (r.kind == 'P' || r.kind == 'X')
            {
                if (i > from && rows[(size_t) i - 1].back == r.back && rows[(size_t) i - 1].kind == r.kind) continue;
                int e = i; while (e + 1 < (int) rows.size() && rows[(size_t) e + 1].back == r.back && rows[(size_t) e + 1].kind == r.kind) ++e;
                int b0 = i; while (b0 > 0 && rows[(size_t) b0 - 1].back == r.back && rows[(size_t) b0 - 1].kind == r.kind) --b0;
                const float pad = r.size * 0.5f; const auto& f = rows[(size_t) b0]; const auto& z = rows[(size_t) e];
                const auto box = juce::Rectangle<float> (x0, y0 + f.y - pad, w, z.y + z.h - f.y + pad * 2);
                g.setColour (r.kind == 'P' ? L.code : L.box); g.fillRoundedRectangle (box, s * 5); g.setColour (r.kind == 'P' ? L.rule : L.head); if (r.kind == 'P') g.drawRoundedRectangle (box.reduced (0.5f), s * 5, 1.0f); else g.fillRect (box.withWidth (s * 5));
            }
        }
        for (int i = rowAt (top); i < (int) rows.size() && rows[(size_t) i].y < bottom + s * 600; ++i)
        {
            const auto& r = rows[(size_t) i]; const auto at = place (r);
            if (r.kind == '-' || r.y >= bottom || r.y + r.h <= top) continue;
            if (r.kind == 'F')
            {
                const auto b = at.withWidth (r.w); const auto img = picture (r.image);
                g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
                if (img.isValid()) g.drawImage (img, b); else { g.setColour (L.table); g.fillRect (b); }
                g.setColour (L.rule); g.drawRect (b, 1.0f);
                continue;
            }
            const float base = at.getY() + r.h * 0.5f + r.size * 0.32f;
            if (query.length() >= 2) for (int m = r.text.indexOfIgnoreCase (query); m >= 0; m = r.text.indexOfIgnoreCase (m + query.length(), query))
            {
                g.setColour (i == currentMatchRow() ? L.markNow : L.mark);
                for (const auto& u : r.runs) if (u.at >= 0) if (const int a = std::max (m, u.at) - u.at, b = std::min (m + query.length(), u.at + u.text.length()) - u.at; b > a)
                    { const float xa = widthOf (u.style, u.text.substring (0, a), r.size), xb = widthOf (u.style, u.text.substring (0, b), r.size); g.fillRect (x0 + u.x + xa, at.getY() + r.h * 0.08f, xb - xa + 1, r.h * 0.84f); }
            }
            if (r.first && r.kind == 'B') { g.setColour (L.head); g.fillEllipse (x0 + r.boxX, at.getCentreY() - r.size * 0.14f, r.size * 0.28f, r.size * 0.28f); }
            const bool head = r.kind == 'C' || r.kind == 'H' || r.kind == 'S';
            for (const auto& u : r.runs)
            {
                if (u.at < 0 && r.kind == 'K') { const auto b = juce::Rectangle<float> (r.size * 1.45f, r.size * 1.45f).withPosition (x0, at.getCentreY() - r.size * 0.72f); g.setColour (L.head); g.fillEllipse (b); g.setColour (L.page); g.setFont (font (Style::Bold, r.size * 0.92f)); g.drawText (u.text, b, juce::Justification::centred, false); continue; }
                g.setColour (head || u.at < 0 ? L.head : r.kind == 'c' ? L.soft : L.ink); g.setFont (font (u.style, r.size)); g.drawSingleLineText (u.text, juce::roundToInt (x0 + u.x), juce::roundToInt (base));
            }
            if (r.kind == 'C' && r.last) { g.setColour (L.head); g.fillRect (x0, at.getBottom() + s * 3, w, s * 3); }
        }
        if (bigPicture.isNotEmpty())
        {
            const auto img = picture (bigPicture); g.setColour (L.page); g.fillRect (textArea);
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); if (img.isValid()) g.drawImage (img, textArea.toFloat().reduced (s * 6), juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
        }
    }

    // the scroll bar
    g.setColour (Theme::paper);
    g.fillRect (scrollBar);
    Theme::bevel (g, scrollBar.toFloat(), false, 1.0f);
    const float h = (float) scrollBar.getHeight(), thumbH = std::max (px * 8, h * juce::jlimit (0.0f, 1.0f, (float) textArea.getHeight() / std::max (1.0f, total)));
    const auto thumb = juce::Rectangle<float> ((float) scrollBar.getX() + 1, (float) scrollBar.getY() + (h - thumbH) * (maxScroll() > 0 ? scroll / maxScroll() : 0), (float) scrollBar.getWidth() - 2, thumbH);
    g.setColour (Theme::pressed);
    g.fillRect (thumb);
    Theme::bevel (g, thumb, true, 1.0f);
}

bool HelpPage::keyPressed (const juce::KeyPress& k)
{
    const int code = k.getKeyCode();
    const auto mods = k.getModifiers();
    const float line = modern::live().s (kBody) * zoom * 3.0f, pageH = (float) textArea.getHeight() * 0.9f;
    if (code == juce::KeyPress::escapeKey)
    {
        if (bigPicture.isNotEmpty()) { bigPicture.clear(); repaint(); }
        else if (query.isNotEmpty()) setSearch ({});
        else if (onClose) onClose();
        return true;
    }
    if (code == juce::KeyPress::returnKey) { nextMatch (mods.isShiftDown() ? -1 : 1); return true; }
    if (mods.isCommandDown() && (code == 'G' || code == 'g')) { nextMatch (mods.isShiftDown() ? -1 : 1); return true; }
    if (code == juce::KeyPress::backspaceKey) { if (query.isNotEmpty()) setSearch (query.dropLastCharacters (1)); return true; }
    {
        const auto ch = k.getTextCharacter();
        const bool typed = ! mods.isCommandDown() && ! mods.isCtrlDown()
                        && ((ch > ' ' && ch < 127) || (ch == ' ' && query.isNotEmpty()));
        if (typed) { setSearch (query + juce::String::charToString (ch)); return true; }
    }
    if (code == juce::KeyPress::upKey)       { scrollTo (scroll - line); return true; }
    if (code == juce::KeyPress::downKey)     { scrollTo (scroll + line); return true; }
    if (code == juce::KeyPress::pageUpKey)   { scrollTo (scroll - pageH); return true; }
    if (code == juce::KeyPress::pageDownKey || code == juce::KeyPress::spaceKey) { scrollTo (scroll + pageH); return true; }
    if (code == juce::KeyPress::homeKey)     { scrollTo (0); return true; }
    if (code == juce::KeyPress::endKey)      { scrollTo (total); return true; }
    if (code == juce::KeyPress::leftKey)     { const int c = currentChapter(); showChapter (std::max (0, scroll > rows[(size_t) chapters[(size_t) c].row].y + 4 ? c : c - 1)); return true; }
    if (code == juce::KeyPress::rightKey)    { showChapter (currentChapter() + 1); return true; }
    return false;
}

void HelpPage::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const float d = std::abs (w.deltaY) >= std::abs (w.deltaX) ? w.deltaY : w.deltaX;
    scrollTo (scroll - (w.isSmooth ? d * (float) textArea.getHeight() * 0.9f : (d > 0 ? 1.0f : d < 0 ? -1.0f : 0.0f) * modern::live().s (kBody) * zoom * 4.5f));
}

void HelpPage::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    if (e.mods.isPopupMenu() && textArea.contains (e.getPosition()))
    {
        // right-click on the text: copy it (to paste into notes, a message...)
        juce::Component::SafePointer<HelpPage> safe (this);
        showMenu ("HELP", {
            { "COPY THIS CHAPTER", [safe] { if (safe != nullptr) safe->copyText (safe->currentChapter()); } },
            { "COPY ALL OF IT", [safe] { if (safe != nullptr) safe->copyText (-1); } },
        });
        return;
    }
    dragFrom = -1;
    if (scrollBar.contains (e.getPosition()))
    {
        // jump the thumb there, then drag
        scrollTo ((float) (e.y - scrollBar.getY()) / (float) std::max (1, scrollBar.getHeight()) * total - (float) textArea.getHeight() * 0.5f);
        dragFrom = (float) e.y; dragTop = scroll;
        return;
    }
    // a click on a picture: as large as the page; again: back
    if (textArea.contains (e.getPosition()) && ! rows.empty())
    {
        if (bigPicture.isNotEmpty()) { bigPicture.clear(); repaint(); return; }
        const float y = (float) (e.y - textArea.getY()) + scroll; const auto& r = rows[(size_t) rowAt (y)];
        if (r.kind == 'F' && y >= r.y) { bigPicture = r.image; repaint(); if (onStatus) onStatus ("CLICK OR ESC: BACK TO THE TEXT"); }
    }
}

void HelpPage::mouseDrag (const juce::MouseEvent& e)
{
    if (dragFrom < 0) return;
    scrollTo (dragTop + ((float) e.y - dragFrom) * total / (float) std::max (1, scrollBar.getHeight()));
}
} // namespace prv::ui
