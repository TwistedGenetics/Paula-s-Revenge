// Paula's Revenge - BREAK LAB's page: laid out and drawn as the approved design (docs/design/approved-polar-break-lab-2027-01-01). Every colour goes through the scheme
#include "BreakPage.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"

namespace prv::ui
{
namespace
{
    namespace P = modern::polar;
    juce::String two (int v) { return juce::String (v).paddedLeft ('0', 2); }
    juce::String dot() { return juce::String::fromUTF8 (" \xc2\xb7 "); }
    juce::Colour muted() { return P::col::of (0xa7b6c5); }
    juce::Colour bright() { return P::col::of (0xe8edf1); }
}

juce::Colour BreakPage::kindColour (HitKind k) const { return k == HitKind::Kick ? P::col::of (0xe6a46d) : k == HitKind::Snare ? P::col::of (0xc5a1f8) : k == HitKind::Hat ? P::col::of (0x72d8bd) : P::col::of (0x97b5e6); }

std::vector<juce::Component*> BreakPage::controlsOf (int t)
{
    std::vector<juce::Component*> c;
    if (t == Slice) { c = { &prevBtn, &nextBtn, &kindBtn, &reverseBtn, &lockBtn, &hearBtn, &lengthBtn, &keepTimeBtn, &toAllBtn, &resetBtn, &resetAllBtn, &keepSlicesBtn, &saveNewBtn }; for (auto& d : dial) c.push_back (d.get()); }
    else if (t == GrooveTab) c = { &takeBtn, &grooveResetBtn, &grooveFromBtn, &grooveAmount, &targetBtn, &grooveTimeBtn, &grooveVolBtn, &grooveApplyBtn, &grooveSaveBtn };
    else if (t == Layer) { c = { &oneShotsBtn, &matchedBtn, &layerBtn, &layerLevel, &hearLayerBtn, &layerSaveBtn, &soloHitBtn, &slotResetBtn, &shotBtn, &slotFilterBtn, &velocityBtn, &polarityBtn, &hearAllBtn, &liveSaveBtn, &clearSolosBtn, &slotStart, &slotEnd }; for (auto& b : layerKind) c.push_back (&b); for (int k = 0; k < kLayerSlots; ++k) for (auto* b : { &slotMute[k], &slotSolo[k], &slotBrowse[k], &slotClear[k] }) c.push_back (b); for (auto& k : slotKnob) c.push_back (k.get()); }
    else { for (auto& b : toolBtn) c.push_back (&b); for (int k = 0; k < 2; ++k) { c.push_back (&askAmount[k]); c.push_back (&askChoice[k]); } c.push_back (&wild); c.push_back (&applyBtn); c.push_back (&revertBtn); }
    return c;
}

// the controls as the state has them
void BreakPage::refresh()
{
    take(); const auto& T = modern::live(); const auto& s = cur; const bool some = ! s.slices.empty(), edits = s.edited(); const auto accent = T.accent, line = P::col::of (0x45c9e9);
    auto on = [] (PixButton& b, bool v) { b.setToggleState (v, juce::dontSendNotification); }; auto say = [] (PixButton& b, const juce::String& t) { if (b.getButtonText() != t) b.setButtonText (t); }; auto able = [] (juce::Component& c, bool v) { if (c.isEnabled() != v) c.setEnabled (v); }; auto at = [] (PixSlider& x, float v) { if (! x.isMouseButtonDown()) x.setValue (v); };
    auto matched = [this] (juce::Component* c) { if (c == &layerBtn || c == &layerLevel || c == &hearLayerBtn || c == &layerSaveBtn) return true; for (auto& b : layerKind) if (c == &b) return true; return false; };
    for (int t = 0; t < 4; ++t) { on (tabs[t], t == tab); for (auto* c : controlsOf (t)) { const bool show = t == tab && (t != Layer || c == &oneShotsBtn || c == &matchedBtn || matched (c) != oneShots); if (c->isVisible() != show) c->setVisible (show); if (t != Layer || matched (c)) able (*c, some); } }
    for (auto* c : std::initializer_list<juce::Component*> { &playBreakBtn, &cutBtn, &detectBtn, &barsBtn, &bpm, &fitBtn, &keepBtn, &addBtn, &previewBtn, &patBarsBtn, &styleBtn, &writeBtn, &mutateBtn, &rerollBtn, &copyBtn, &timingBtn, &chopBtn, &makeBtn, &phraseBtn, &variationsBtn, &againBtn }) able (*c, some);
    for (auto* x : { &sens, &grooveAmount, &askAmount[0], &askAmount[1], &wild }) x->arcColour = line; for (auto& d : dial) d->arcColour = line; layerLevel.arcColour = line; juce::ignoreUnused (accent);
    say (playBreakBtn, hearing == Hearing::Break ? "STOP BREAK" : "PLAY BREAK"); on (playBreakBtn, hearing == Hearing::Break); say (cutBtn, s.cut == 0 ? juce::String ("AUTO") : juce::String (s.cut) + " EQUAL"); at (sens, (float) (s.sens - 1) / 99); able (sens, some && s.cut == 0); say (barsBtn, juce::String (s.bars));
    if (some && ! bpm.isMouseButtonDown()) bpm.setValue (juce::roundToInt (labBpm (source(), s))); on (fitBtn, s.fit); on (keepBtn, s.fit && s.keepPitch); able (zoomOut, some && zoom > 1); able (zoomIn, some && zoom < 32); able (deleteBtn, some && selectedMarker > 0 && ! s.slices[(size_t) selectedMarker].lock);
    on (previewBtn, hearing == Hearing::Pattern); able (stopBtn, hearing != Hearing::None || working()); say (patBarsBtn, juce::String (s.patternBars)); say (styleBtn, beatStyleName (s.style)); able (pasteBtn, some && haveBar); say (timingBtn, s.exact ? "EXACT" : "1/16 GRID"); say (trackBtn, juce::String (proc.editorState.track + 1)); on (writeBtn, some); on (chopBtn, some);
    if (some)
    {
        const auto& h = s.slices[(size_t) selectedMarker]; say (kindBtn, hitName (curKinds[(size_t) selectedMarker])); on (reverseBtn, h.reverse); on (lockBtn, h.lock); say (lockBtn, h.lock ? "LOCKED" : "LOCK"); for (int k = 0; k < kDials; ++k) at (*dial[k], dialValue (k)); say (lengthBtn, labLength (h.length).name); say (keepTimeBtn, s.keepTime ? "ON" : "OFF"); on (keepTimeBtn, s.keepTime);
        able (resetBtn, ! h.plain()); able (resetAllBtn, edits || s.crossfade != 1.0f || ! s.keepTime); on (keepSlicesBtn, ! (source().slices == s.points() && source().sliceKeys)); on (saveNewBtn, edits); on (layerSaveBtn, layerIn() != nullptr); able (*dial[7], h.stretch != 100.0f || h.length != 0 || h.pitch != 0);
    }
    juce::String from = "NONE YET"; if (s.grooveTaken) { from = "THIS BREAK'S OWN"; for (const auto& [n, g] : savedGrooves()) if (g == s.groove) from = n; for (int k = 0; k < kReadyGrooves; ++k) if (readyGroove (k) == s.groove) from = readyGrooveName (k); } say (grooveFromBtn, from);
    on (takeBtn, s.grooveTaken); able (grooveResetBtn, s.grooveTaken); at (grooveAmount, (float) s.grooveAmount / 100); say (targetBtn, s.grooveAll ? "ALL TRACKS" : "SELECTED TRACK"); say (grooveTimeBtn, s.grooveTiming ? "ON" : "OFF"); on (grooveTimeBtn, s.grooveTiming); say (grooveVolBtn, s.grooveVolume ? "ON" : "OFF"); on (grooveVolBtn, s.grooveVolume);
    say (grooveApplyBtn, s.grooveAll ? "APPLY TO ALL TRACKS" : "APPLY TO PREVIEW"); able (grooveApplyBtn, some && s.grooveTaken); on (grooveApplyBtn, some && s.grooveTaken); able (grooveSaveBtn, some && s.grooveTaken);
    const bool lay = layerIn() != nullptr; say (layerBtn, lay ? insName (s.layer) : juce::String ("OFF")); at (layerLevel, (s.layerLevel + 24) / 36); able (layerLevel, lay); able (hearLayerBtn, lay); for (int k = 0; k < 4; ++k) { say (layerKind[k], s.layerKinds[(size_t) k] ? "ON" : "OFF"); on (layerKind[k], s.layerKinds[(size_t) k]); able (layerKind[k], lay); }
    const auto& a = labToolAsk (s.tool); for (int k = 0; k < kLabTools; ++k) on (toolBtn[k], k == s.tool);
    for (int k = 0; k < 2; ++k)
    {
        const bool has = a.hi[k] > a.lo[k] && a.name[k][0] != 0, pick = ! a.choice[k].empty() && a.name[2 + k][0] != 0; if (tab == Pattern) { askAmount[k].setVisible (has); askChoice[k].setVisible (pick); }
        if (has) { askAmount[k].setLabel (a.name[k]); at (askAmount[k], (float) (s.ask[(size_t) s.tool][(size_t) k] - a.lo[k]) / (float) (a.hi[k] - a.lo[k])); } if (pick) say (askChoice[k], a.choice[k][(size_t) juce::jlimit (0, (int) a.choice[k].size() - 1, s.ask[(size_t) s.tool][(size_t) (2 + k)])]);
    }
    at (wild, (float) s.wild / 100); able (revertBtn, s.canRevert); on (applyBtn, some); refreshLayers();
}

juce::Rectangle<float> BreakPage::stepRect (int l) const
{
    const auto& T = modern::live(); const float g = T.s (3), rg = T.s (5), left = barW + g; const int bars = std::max (1, cur.patternBars); const float h = std::min (T.s (46), (steps.getHeight() - rg * (float) (bars - 1)) / (float) bars), top = steps.getY() + std::max (0.0f, (steps.getHeight() - h * (float) bars - rg * (float) (bars - 1)) * 0.5f), w = (steps.getWidth() - left - g * 15) / 16;
    return { steps.getX() + left + (float) (l % 16) * (w + g), top + (float) (l / 16) * (h + rg), w, h };
}

void BreakPage::resized()
{
    if (getWidth() < 50 || getHeight() < 50) return; const auto& T = modern::live(); auto S = [&T] (float v) { return T.s (v); }; words.clear(); tiles.clear(); rules.clear(); auto whole = getLocalBounds().toFloat().reduced (S (9), S (6));
    const float H = S (31), gap = S (5), m = S (9); auto put = [] (juce::Component& c, juce::Rectangle<float> r) { c.setBounds (r.toNearestInt()); }; auto keyW = [&T] (const PixButton& b) { return (float) P::keyW (T, b.getButtonText(), 13.5f) + T.s (2); }; auto wW = [&T] (const juce::String& t, float px) { return P::wordsW (T, t, px) + T.s (2); };
    auto word = [&] (const juce::String& t, juce::Rectangle<float> r, juce::Colour c, float px, juce::Justification j = juce::Justification::centredLeft) { words.push_back ({ t, r, c, px, j }); };
    // the title line
    auto top = whole.removeFromTop (S (34)); auto right = [&] (juce::Rectangle<float>& row, PixButton& b, float w = 0) { put (b, row.removeFromRight (w > 0 ? w : keyW (b)).withSizeKeepingCentre (w > 0 ? w : keyW (b), std::min (H, row.getHeight()))); row.removeFromRight (gap); }; right (top, closeBtn); right (top, againBtn); title = top; whole.removeFromTop (S (5));
    // SOURCE over PATTERN PREVIEW on the left, the tabs on the right
    const float rw = liveTab() ? std::max (S (400), (whole.getWidth() - S (8)) / (whole.getWidth() < S (1150) ? 2.5f : 2.32f)) : std::max (S (322), (whole.getWidth() - S (8)) / 3.3f); pTools = whole.removeFromRight (rw); whole.removeFromRight (S (8)); pSource = whole.removeFromTop ((whole.getHeight() - S (8)) * 0.55f); whole.removeFromTop (S (8)); pPattern = whole;
    auto headOf = [&] (juce::Rectangle<float>& r) { auto h = r.removeFromTop (S (38)); rules.push_back ({ r.getX(), h.getBottom() - 1, r.getWidth(), 1 }); return h.reduced (m, S (3)); };
    auto left = [&] (juce::Rectangle<float>& row, juce::Component& c, float w) { put (c, row.removeFromLeft (std::min (w, row.getWidth()))); row.removeFromLeft (gap); }; auto lword = [&] (juce::Rectangle<float>& row, const juce::String& t) { const float w = wW (t, 13.5f); word (t, row.removeFromLeft (w), bright(), 13.5f); row.removeFromLeft (S (3)); };
    {
        auto r = pSource; auto h = headOf (r); right (h, playBreakBtn, (float) P::keyW (T, "PLAY BREAK", 13.5f) + S (6)); sourceHead = h; r.removeFromTop (S (5)); auto row = r.removeFromTop (H).reduced (m, 0); right (row, keepBtn); right (row, fitBtn);
        lword (row, "CUT"); left (row, cutBtn, liveTab() && row.getWidth() < S (560) ? S (78) : S (98)); left (row, detectBtn, keyW (detectBtn)); row.removeFromLeft (S (3)); const juce::String barsWord = liveTab() && row.getWidth() < S (560) ? "BARS" : "SOURCE BARS"; const float rest = wW (barsWord, 13.5f) + S (3) + S (50) + gap + S (96); left (row, sens, juce::jlimit (liveTab() ? S (106) : S (110), S (190), row.getWidth() - rest - S (16))); row.removeFromLeft (S (4)); lword (row, barsWord); left (row, barsBtn, S (50)); bpm.modernLabelW = wW ("BPM", 13) + S (4); left (row, bpm, bpm.modernLabelW + S (54));
        strip = {}; if (liveTab())   // (PW.20: what is auditioned, and the two levels)
        {
            strip = r.removeFromBottom (S (37)); rules.push_back ({ strip.getX(), strip.getY(), strip.getWidth(), 1 }); auto q = strip.reduced (m, S (3)); word ("AUDITION", q.removeFromLeft (wW ("AUDITION", 13.5f)), T.accent, 13.5f); q.removeFromLeft (S (3)); for (auto& b : auditionBtn) left (q, b, keyW (b)); const float dw = S (76); put (trimBtn, q.removeFromRight (dw)); q.removeFromRight (S (3)); const float tw = wW ("MIX TRIM", 13.5f); word ("MIX TRIM", q.removeFromRight (tw), muted(), 13.5f); q.removeFromRight (S (5)); put (breakLevelBtn, q.removeFromRight (dw)); q.removeFromRight (S (3)); word ("BREAK", q.removeFromRight (wW ("BREAK", 13.5f)), muted(), 13.5f);
        }
        r.removeFromTop (S (5)); auto foot = r.removeFromBottom (S (38)).reduced (m, S (3)); wave = r.reduced (m, 0); right (foot, deleteBtn); right (foot, addBtn); foot.removeFromRight (S (4)); right (foot, zoomIn, H); zoomAt = foot.removeFromRight (S (34)); foot.removeFromRight (gap); right (foot, zoomOut, H); legend = foot;
    }
    {
        auto r = pPattern; auto h = headOf (r); right (h, stopBtn); right (h, previewBtn); h.removeFromRight (S (4)); right (h, mixBtn); right (h, dryBtn); peakAt = h.removeFromRight (S (104)); patternHead = h; r.removeFromTop (S (5)); auto row = r.removeFromTop (H).reduced (m, 0);
        lword (row, "BARS"); left (row, patBarsBtn, S (50)); lword (row, "STYLE"); left (row, styleBtn, S (142)); for (auto* b : { &writeBtn, &mutateBtn, &rerollBtn, &copyBtn, &pasteBtn }) left (row, *b, keyW (*b));
        auto foot = r.removeFromBottom (S (40)); rules.push_back ({ foot.getX(), foot.getY(), foot.getWidth(), 1 }); foot = foot.reduced (m, S (4)); right (foot, variationsBtn); right (foot, phraseBtn); right (foot, makeBtn); right (foot, chopBtn); lword (foot, "TIMING"); left (foot, timingBtn, S (102)); lword (foot, "TRACK"); left (foot, trackBtn, S (54));
        flow = {}; if (liveTab() && r.getHeight() > S (150)) { flow = r.removeFromBottom (S (52)).reduced (m, 0); r.removeFromBottom (S (4)); }
        hintArea = r.removeFromBottom (S (22)).reduced (m, 0); steps = r.reduced (m, S (5)); barW = S (46);
    }
    // ---- the tabs
    auto whole2 = pTools; toolsHead = headOf (whole2); whole2 = whole2.reduced (m, S (7)); const size_t w0 = words.size(), r0 = rules.size(); float k1 = 1.0f;
    // (laid out at its full size first; a tab that is taller than the window's room is laid out again, its rows closer and lower)
    for (int pass = 0; pass < 2; ++pass)
    {
    words.resize (w0); rules.resize (r0); tiles.clear(); auto S = [&T, k1] (float v) { return T.s (v) * k1; }; auto W = [&T] (float v) { return T.s (v); }; const float H = S (31), gap = S (5); auto r = pass == 0 ? whole2.withHeight (W (4000)) : whole2; auto keys = [&] (juce::Rectangle<float> row, std::vector<juce::Component*> c) { const float w = (row.getWidth() - gap * (float) (c.size() - 1)) / (float) c.size(); for (auto* x : c) { put (*x, row.removeFromLeft (w)); row.removeFromLeft (gap); } };
    keys (r.removeFromTop (W (31)), { &tabs[0], &tabs[1], &tabs[2], &tabs[3] }); r.removeFromTop (W (7)); info = {}; slotBox = slotHead = slotWave = {}; card.fill ({}); if (! liveTab()) { info = r.removeFromTop (W (52)); r.removeFromTop (W (7)); } const float fixed = liveTab() ? W (38) : W (97); graph = {}; about = {};
    auto setting = [&] (const juce::String& t, juce::Component& c, float w, juce::Colour col) { auto row = r.removeFromTop (S (36)); rules.push_back ({ row.getX(), row.getBottom() - 1, row.getWidth(), 1 }); put (c, row.removeFromRight (w).withSizeKeepingCentre (w, S (29))); if (t.isNotEmpty()) word (t, row, col, 13.5f); };
    auto slider = [&] (PixSlider& s) { auto row = r.removeFromTop (S (36)); rules.push_back ({ row.getX(), row.getBottom() - 1, row.getWidth(), 1 }); put (s, row.reduced (0, S (4))); };
    if (tab == Slice)
    {
        auto box = info.reduced (W (7), W (9)); put (prevBtn, box.removeFromLeft (W (34))); put (nextBtn, box.removeFromRight (W (34)));
        auto row = r.removeFromTop (H); right (row, hearBtn); left (row, kindBtn, W (94)); left (row, reverseBtn, keyW (reverseBtn)); left (row, lockBtn, (float) P::keyW (T, "LOCKED", 13.5f) + S (2)); r.removeFromTop (S (7));
        const float th = S (104), tw = (r.getWidth() - gap * 2) / 3;
        for (int k = 0; k < kDials; ++k) { const juce::Rectangle<float> b (r.getX() + (float) (k % 3) * (tw + gap), r.getY() + (float) (k / 3) * (th + gap), tw, th); tiles.push_back (b); dial[k]->dialLimit = S (58); put (*dial[k], b.reduced (S (3), S (4))); } r.removeFromTop (th * 3 + gap * 2 + S (2));
        setting ("LENGTH", lengthBtn, W (104), muted()); setting ("KEEP TIME", keepTimeBtn, W (54), muted()); r.removeFromTop (S (7)); row = r.removeFromTop (H); for (auto* b : { &toAllBtn, &resetBtn, &resetAllBtn }) left (row, *b, keyW (*b)); r.removeFromTop (gap); keys (r.removeFromTop (H), { &keepSlicesBtn, &saveNewBtn });
        r.removeFromTop (S (5)); about = r;
    }
    else if (tab == GrooveTab)
    {
        auto row = r.removeFromTop (H); right (row, grooveResetBtn); put (takeBtn, row); r.removeFromTop (S (7)); graph = r.removeFromTop (S (148)); r.removeFromTop (S (3)); setting ("GROOVE", grooveFromBtn, W (190), muted()); slider (grooveAmount); setting ("TARGET", targetBtn, W (170), muted()); setting ("TIMING", grooveTimeBtn, W (54), muted()); setting ("VOLUME", grooveVolBtn, W (54), muted());
        r.removeFromTop (S (8)); row = r.removeFromTop (H); right (row, grooveSaveBtn); put (grooveApplyBtn, row); r.removeFromTop (S (5)); about = r;
    }
    else if (liveTab())
    {
        auto row = r.removeFromTop (H); put (matchedBtn, row.removeFromRight (keyW (matchedBtn))); row.removeFromRight (gap); put (oneShotsBtn, row.removeFromRight (keyW (oneShotsBtn))); word ("LAYER MODE", row, muted(), 13.5f); r.removeFromTop (S (6));
        const float cw = (r.getWidth() - gap) / 2, ch = S (88); auto cards = r.removeFromTop (ch * 2 + gap); r.removeFromTop (S (6));
        for (int k = 0; k < kLayerSlots; ++k)
        {
            card[(size_t) k] = { cards.getX() + (float) (k % 2) * (cw + gap), cards.getY() + (float) (k / 2) * (ch + gap), cw, ch }; auto b = card[(size_t) k].reduced (W (7), S (6)); const float kh = S (27); auto up = b.removeFromTop (kh), low = b.removeFromBottom (kh); put (slotSolo[k], up.removeFromRight (W (28))); up.removeFromRight (W (4)); put (slotMute[k], up.removeFromRight (W (28))); put (slotClear[k], low.removeFromRight (W (28))); low.removeFromRight (W (4)); put (slotBrowse[k], low.removeFromRight (keyW (slotBrowse[k])));
        }
        const float y0 = r.getY(); slotHead = r.removeFromTop (S (35)); { auto h = slotHead.reduced (W (7), S (4)); put (slotResetBtn, h.removeFromRight (keyW (slotResetBtn))); h.removeFromRight (gap); put (soloHitBtn, h.removeFromRight (keyW (soloHitBtn))); }
        auto in = [&] (float h) { return r.removeFromTop (h).reduced (W (7), 0); }; r.removeFromTop (S (5)); slotWave = in (S (76)); r.removeFromTop (S (5)); row = in (H); { const float third = (row.getWidth() - gap * 2) / 3.2f; slotStart.modernLabelW = wW ("START %", 13) + W (3); slotEnd.modernLabelW = wW ("END %", 13) + W (3); put (slotStart, row.removeFromLeft (third)); row.removeFromLeft (gap); put (slotEnd, row.removeFromLeft (third)); row.removeFromLeft (gap); const float w = wW ("MODE", 13.5f); word ("MODE", row.removeFromLeft (w), muted(), 13.5f); row.removeFromLeft (W (3)); put (shotBtn, row); }
        const float dh = S (88), dw = (r.getWidth() - W (14) - gap * 6) / 7; auto titled = [&] (const juce::String& t, juce::Rectangle<float> a) { const float w = wW (t, 13); word (t, a.withWidth (w), muted(), 13); rules.push_back ({ a.getX() + w + W (4), a.getCentreY(), std::max (0.0f, a.getWidth() - w - W (4)), 1 }); }; auto knob = [&] (int k, juce::Rectangle<float>& q) { const auto b = q.removeFromLeft (dw); q.removeFromLeft (gap); tiles.push_back (b); slotKnob[k]->dialLimit = S (50); put (*slotKnob[k], b.reduced (W (2), S (3))); };
        auto t = in (S (20)); titled ("LEVEL & TUNING", t.removeFromLeft (dw * 4 + gap * 3)); t.removeFromLeft (gap); titled ("FILTER & ALIGN", t); row = in (dh); for (int k = 0; k < 7; ++k) knob (k, row);
        t = in (S (20)); titled ("AMP ENVELOPE", t.withWidth (dw * 4 + gap * 3)); row = in (dh); for (int k = 7; k < 11; ++k) knob (k, row); { const float h3 = (row.getHeight() - S (6)) / 3; const float w = std::max (wW ("FILTER", 13), wW ("VELOCITY", 13)) + W (3); auto one = row.removeFromTop (h3); word ("FILTER", one.removeFromLeft (w), muted(), 13); put (slotFilterBtn, one); row.removeFromTop (S (3)); one = row.removeFromTop (h3); word ("VELOCITY", one.removeFromLeft (w), muted(), 13); put (velocityBtn, one); row.removeFromTop (S (3)); put (polarityBtn, row); }
        t = in (S (21)); word ("S IS FOR LISTENING ONLY. EVERYTHING ELSE IS HEARD IN THE SONG AT ONCE", t, muted(), 12.5f); slotBox = { slotHead.getX(), y0, slotHead.getWidth(), r.getY() - y0 }; r.removeFromTop (S (6));
        row = r.removeFromTop (H); put (clearSolosBtn, row.removeFromRight (keyW (clearSolosBtn))); row.removeFromRight (gap); put (liveSaveBtn, row.removeFromRight (keyW (liveSaveBtn))); row.removeFromRight (gap); put (hearAllBtn, row); r.removeFromTop (S (5)); about = r;
    }
    else if (tab == Layer)
    {
        { auto row0 = r.removeFromTop (H); put (matchedBtn, row0.removeFromRight (keyW (matchedBtn))); row0.removeFromRight (gap); put (oneShotsBtn, row0.removeFromRight (keyW (oneShotsBtn))); r.removeFromTop (S (6)); }
        word ("LAYER INSTRUMENT", r.removeFromTop (S (22)), muted(), 13.5f); put (layerBtn, r.removeFromTop (H)); r.removeFromTop (S (8)); const float tw = (r.getWidth() - gap * 2) / 3; auto row = r.removeFromTop (S (106)); const auto b = row.removeFromLeft (tw); tiles.push_back (b); layerLevel.dialLimit = S (58); put (layerLevel, b.reduced (S (3), S (4)));
        r.removeFromTop (S (8)); word ("LAYER THESE HITS", r.removeFromTop (S (24)), muted(), 14); static const char* const n[] = { "KICK", "SNARE", "HAT", "OTHER" }; for (int k = 0; k < 4; ++k) setting (n[k], layerKind[k], W (54), kindColour ((HitKind) k)); r.removeFromTop (S (8)); keys (r.removeFromTop (H), { &hearLayerBtn, &layerSaveBtn }); r.removeFromTop (S (5)); about = r;
    }
    else
    {
        for (int k = 0; k < kLabTools; k += 2) { keys (r.removeFromTop (H), { &toolBtn[k], &toolBtn[k + 1] }); r.removeFromTop (gap); } r.removeFromTop (S (2)); const auto& a = labToolAsk (cur.tool);
        for (int k = 0; k < 2; ++k) if (askAmount[k].isVisible()) slider (askAmount[k]); for (int k = 0; k < 2; ++k) if (askChoice[k].isVisible()) setting (a.name[2 + k], askChoice[k], W (190), muted());
        r.removeFromTop (S (8)); auto row = r.removeFromTop (H); right (row, revertBtn); put (applyBtn, row); r.removeFromTop (S (12)); word ("FOR WRITE BEAT, MUTATE AND RE-ROLL BAR", r.removeFromTop (S (22)), muted(), 12.5f); slider (wild); r.removeFromTop (S (5)); about = r;
    }
    if (pass == 0) { const float used = W (4000) - r.getHeight(); if (used <= whole2.getHeight()) { about.setHeight (std::max (0.0f, whole2.getBottom() - about.getY())); break; } k1 = std::max (0.6f, (whole2.getHeight() - fixed) / (used - fixed) - 0.004f); }
    }
}

void BreakPage::paintWave (juce::Graphics& g)
{
    const auto& T = modern::live(); auto S = [&T] (float v) { return T.s (v); }; P::field (g, wave.expanded (1), T); const auto& in = source(); juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (wave.toNearestInt());
    if (cur.slices.empty()) { modern::paint::text (g, "NO SAMPLE - PICK AN INSTRUMENT WITH A BREAK IN IT, OR LOAD ONE", wave, T.label (P::css (15)), muted(), juce::Justification::centred); return; }
    const int n = (int) cur.slices.size(); const double len = (double) in.data.size(), perLine = len / std::max (1.0, labBpm (in, cur) * len / labRate (in) / 15.0); const float mid = wave.getCentreY() + S (6), half = wave.getHeight() * 0.5f - S (14);
    // the 1/16s of its bars, behind
    if (perLine / len / viewSpan() * wave.getWidth() > 4) for (int l = 0; l * perLine < len; ++l) { const float x = wave.getX() + (float) ((l * perLine / len - viewFrom) / viewSpan()) * wave.getWidth(); if (x < wave.getX() || x > wave.getRight()) continue; g.setColour (P::col::of (0x577482).withAlpha (l % 4 == 0 ? 0.42f : 0.17f)); g.fillRect (x, wave.getY() + S (20), 1.0f, wave.getHeight()); }
    for (int i = 0; i < n; ++i)
    {
        const float a = markerX (i), b = i + 1 < n ? markerX (i + 1) : wave.getX() + (float) ((1.0 - viewFrom) / viewSpan()) * wave.getWidth(); if (b < wave.getX() || a > wave.getRight()) continue; const auto c = kindColour (curKinds[(size_t) i]); const bool sel = i == selectedMarker;
        g.setColour (c.withAlpha (sel ? 0.22f : 0.07f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (a, wave.getY(), b, wave.getBottom())); g.setColour (sel ? T.accent : c.withAlpha (0.53f)); g.fillRect (a - (sel ? S (1) : 0), wave.getY(), sel ? std::max (2.0f, S (2.4f)) : std::max (1.0f, S (1)), wave.getHeight());
    }
    // the wave, each slice in its kind's colour
    const int px = std::max (2, (int) wave.getWidth()); int s = std::max (0, sliceAt (wave.getX())); for (int x = 0; x < px; ++x)
    {
        const double f = viewFrom + viewSpan() * x / px, t = viewFrom + viewSpan() * (x + 1) / px; const size_t a = (size_t) (f * len), b = std::min (in.data.size(), std::max (a + 1, (size_t) (t * len))); while (s + 1 < n && (size_t) cur.slices[(size_t) s + 1].at <= a) ++s; int lo = 0, hi = 0; const size_t hop = std::max<size_t> (1, (b - a) / 96);
        for (size_t i = a; i < b; i += hop) { int v = in.data[i]; if (! in.dataR.empty() && i < in.dataR.size()) v = (v + in.dataR[i]) / 2; lo = std::min (lo, v); hi = std::max (hi, v); } g.setColour (kindColour (curKinds[(size_t) s]).withAlpha (s == selectedMarker ? 0.95f : 0.75f)); g.fillRect (wave.getX() + (float) x, mid - (float) hi / 32768.0f * half, 1.0f, std::max (1.0f, (float) (hi - lo) / 32768.0f * half));
    }
    const auto f = T.label (P::css (13)); for (int i = 0; i < n; ++i)
    {
        const float a = markerX (i), b = i + 1 < n ? markerX (i + 1) : wave.getRight(); const auto c = kindColour (curKinds[(size_t) i]); const auto& h = cur.slices[(size_t) i]; if (b < wave.getX() || a > wave.getRight()) continue; juce::String t = two (i + 1) + " " + juce::String::charToString ((juce::juce_wchar) hitLetter (curKinds[(size_t) i])); const float room = b - a - S (7);
        if (juce::GlyphArrangement::getStringWidth (f, t) > room) t = two (i + 1); if (juce::GlyphArrangement::getStringWidth (f, t) <= room) modern::paint::text (g, t, { a + S (5), wave.getY() + S (2), room + S (4), S (18) }, f, c, juce::Justification::centredLeft);
        // locked: a bar over it; with settings of its own: a dot
        if (h.lock) { g.setColour (c); g.fillRect (a, wave.getY(), std::max (S (3), b - a), S (3)); } if (! h.plain()) { g.setColour (c); g.fillEllipse (a + S (5), wave.getY() + S (22), S (6), S (6)); }
    }
    // where it plays
    const int pos = playPos(); double at = -1; if (pos >= 0 && hearing == Hearing::Slice) { const int i = selectedMarker; at = cur.slices[(size_t) i].at + pos; if (i + 1 < n && at > cur.slices[(size_t) i + 1].at) at = -1; }
    else if (pos >= 0 && hearing == Hearing::Break && (int) playedPoints.size() == n) { int i = 0; while (i + 1 < n && playedPoints[(size_t) i + 1] <= pos) ++i; at = cur.slices[(size_t) i].at + (pos - playedPoints[(size_t) i]); if (i + 1 < n) at = std::min (at, (double) cur.slices[(size_t) i + 1].at); }
    if (at >= 0 && at < len) { g.setColour (bright()); g.fillRect (wave.getX() + (float) ((at / len - viewFrom) / viewSpan()) * wave.getWidth() - S (1), wave.getY(), std::max (2.0f, S (2)), wave.getHeight()); }
}

void BreakPage::paintSteps (juce::Graphics& g)
{
    const auto& T = modern::live(); auto S = [&T] (float v) { return T.s (v); }; if (cur.slices.empty()) return; const int ns = (int) cur.slices.size(), pos = playPos(); int now = -1; if (hearing == Hearing::Pattern && pos >= 0 && hearLines > 0) { const int len = previewLength(); if (len > 0) now = (int) ((juce::int64) ((pos + turned) % len) * hearLines / len); }
    const auto big = T.mono (P::css (14)), small = T.label (P::css (11.5f)), tag = T.mono (P::css (12));
    for (int l = 0; l < cur.patternLines(); ++l)
    {
        const auto r = stepRect (l); const auto& c = cur.pattern[(size_t) l]; const bool hit = c.note > 0 && c.note <= kNoteMax;
        if (l % 16 == 0) { const juce::Rectangle<float> b (steps.getX(), r.getY(), barW, r.getHeight()); const bool on = l / 16 == bar; if (on) { g.setColour (T.accent); g.drawRoundedRectangle (b.reduced (0.5f), S (3), std::max (1.0f, S (1.2f))); } modern::paint::text (g, "BAR " + juce::String (l / 16 + 1), b, tag, on ? T.accent : muted(), juce::Justification::centred); }
        const int k = hit ? sliceForNote (c.note, ns) : -1; const auto col = k >= 0 ? kindColour (curKinds[(size_t) k]) : muted(); int level = 64, late = 0; for (auto [x, p] : { std::pair<int, int> { c.cmd, c.param }, { c.cmd2, c.param2 } }) { if (x == 0x0C) level = std::min (p, 64); if (x == cmdLetter ('M')) late = p < 0x80 ? p : -(p - 0x80); }
        g.setColour (P::col::of (0x111821)); g.fillRoundedRectangle (r, S (3)); if (hit) { g.setColour (col.withAlpha (0.07f + 0.13f * (float) level / 64)); g.fillRoundedRectangle (r, S (3)); } if (l == now) { g.setColour (T.accent.withAlpha (0.28f)); g.fillRoundedRectangle (r, S (3)); }
        g.setColour (l == step ? T.accent : hit ? col.withAlpha (0.55f) : P::col::of (0x2e3e4a)); g.drawRoundedRectangle (r.reduced (0.5f), S (3), l == step ? std::max (1.0f, S (1.5f)) : 1.0f); if (l % 4 == 0 && l != step) { g.setColour (P::col::of (0x72838b).withAlpha (0.55f)); g.fillRect (r.getX(), r.getY() + S (2), S (2), r.getHeight() - S (4)); }
        if (! hit) { const bool other = ! c.isEmpty(); modern::paint::text (g, c.note == kNoteOff ? "OFF" : other ? "FX" : juce::String::fromUTF8 ("\xc2\xb7"), r, other ? small : big, other ? muted() : P::col::of (0x50616e), juce::Justification::centred); continue; }
        auto box = r.reduced (0, S (1)); const bool tall = r.getHeight() > S (29); auto up = tall ? box.removeFromTop (box.getHeight() * 0.56f) : box.removeFromLeft (box.getWidth() * 0.45f); modern::paint::text (g, juce::String::charToString ((juce::juce_wchar) hitLetter (curKinds[(size_t) k])), up, big, col.withMultipliedAlpha (level < 64 ? 0.55f + 0.45f * (float) level / 64 : 1.0f), juce::Justification::centred); modern::paint::text (g, two (k + 1), box, small, bright(), juce::Justification::centred);
        // off its line: a small mark as far along as it is late (from the right when it is early); anything else it does: a dot
        if (std::abs (late) >= 4) { g.setColour (col); g.fillRect (late > 0 ? r.getX() + r.getWidth() * (float) late / 128 : r.getRight() - r.getWidth() * (float) -late / 128, r.getBottom() - S (5), S (3), S (4)); }
        for (auto [x, p] : { std::pair<int, int> { c.cmd, c.param }, { c.cmd2, c.param2 } }) if ((x != 0 || p != 0) && x != 0x0C && x != cmdLetter ('M')) { g.setColour (T.amber); g.fillEllipse (r.getRight() - S (8), r.getY() + S (3), S (5), S (5)); break; }
    }
}

void BreakPage::paintGroove (juce::Graphics& g)
{
    const auto& T = modern::live(); auto S = [&T] (float v) { return T.s (v); }; P::field (g, graph, T); if (! cur.grooveTaken) { modern::paint::text (g, "GET GROOVE, OR PICK ONE FROM THE LIST", graph, T.label (P::css (13.5f)), muted(), juce::Justification::centred); return; }
    auto r = graph.reduced (S (6), S (5)); const auto f = T.label (P::css (11.5f)); auto foot = r.removeFromBottom (S (17)); const float w = r.getWidth() / 16; int most = 20; for (auto v : cur.groove.late) most = std::max (most, (int) v);
    for (int k = 0; k < 16; ++k)
    {
        const int v = cur.groove.late[(size_t) k], shown = juce::roundToInt ((float) v * (float) cur.grooveAmount / 100); auto col = r.withX (r.getX() + w * (float) k).withWidth (w); modern::paint::text (g, juce::String::toHexString ((k + 1) % 16 == 0 ? 16 : k + 1).toUpperCase(), foot.withX (col.getX()).withWidth (w), f, muted(), juce::Justification::centred);
        modern::paint::text (g, juce::String (shown), col.removeFromTop (S (15)), f, bright(), juce::Justification::centred); col.removeFromTop (S (2)); const bool heard = ((cur.groove.heard >> k) & 1) != 0 || cur.groove.heard == 0; auto bar1 = col.withSizeKeepingCentre (std::min (S (15), w - S (3)), col.getHeight()); const float h = std::max (S (3), bar1.getHeight() * (float) shown / (float) most); g.setColour (T.accent.withAlpha (cur.grooveTiming ? heard ? 0.95f : 0.45f : 0.22f)); g.fillRoundedRectangle (bar1.removeFromBottom (h), S (2));
        if (cur.grooveVolume) { const float a = juce::jmap ((float) cur.groove.accent[(size_t) k], 0.0f, 130.0f, 0.0f, 1.0f); g.setColour (P::col::of (0xe6a46d)); g.fillRect (col.getX() + S (1), col.getBottom() - col.getHeight() * std::min (1.0f, a), w - S (2), S (2)); }
    }
}

void BreakPage::paint (juce::Graphics& g)
{
    const auto& T = modern::live(); auto S = [&T] (float v) { return T.s (v); }; g.fillAll (P::col::of (0x151a22)); take(); const int ins = instrument(), n = (int) cur.slices.size(); const auto& in = proc.song.instruments[(size_t) ins];
    auto text = [&] (const juce::String& t, juce::Rectangle<float> r, float px, juce::Colour c, juce::Justification j = juce::Justification::centredLeft) { const auto f = T.label (P::css (px)); const float w = juce::GlyphArrangement::getStringWidth (f, t); modern::paint::text (g, t, r, w > r.getWidth() && w > 1 ? f.withHorizontalScale (std::max (0.7f, r.getWidth() / w)) : f, c, j); return std::min (w, r.getWidth()); };
    const auto head = T.accent; { auto r = title; const float w = text ("BREAK LAB", r, 21, head); text ("INSTRUMENT " + juce::String::toHexString (ins + 1).toUpperCase().paddedLeft ('0', 2) + dot() + "YOUR SAMPLE STAYS AS IT IS", r.withTrimmedLeft (w + S (10)), 13.5f, muted()); }
    for (const auto& p : { pSource, pPattern, pTools }) P::panel (g, p, T); g.setColour (P::col::of (0x3a4e5b)); for (const auto& r : rules) g.fillRect (r); for (const auto& t : tiles) { g.setColour (P::col::of (0x111821).withAlpha (0.45f)); g.fillRoundedRectangle (t, S (4)); g.setColour (P::col::of (0x354650)); g.drawRoundedRectangle (t.reduced (0.5f), S (4), 1.0f); }
    { auto r = sourceHead; const juce::String c = n == 0 ? juce::String() : juce::String (n) + (n == 1 ? " SLICE" : " SLICES"); const float cw = P::wordsW (T, c, 14) + S (8); text (c, r.removeFromRight (cw).withTrimmedRight (S (6)), 14, muted(), juce::Justification::centredRight); const float w = text ("SOURCE", r, 16, head); text (insName (ins), r.withTrimmedLeft (w + S (10)), 15, bright()); }
    { const int blk = proc.song.safeBlock (proc.editorState.block); auto r = patternHead; const float w = text ("PATTERN PREVIEW", r, 16, head); const bool there = feeding && hearing == Hearing::Pattern && proc.player.isPlaying(); text (there && fedShared >= 0 ? "HEARD THROUGH TRACK " + juce::String (fedShared + 1) + ": IT PLAYS THIS TOO" : there ? "ON TRACK " + juce::String (fedTrack + 1) + " IN PLACE OF ITS NOTES" : "BLOCK " + juce::String (blk).paddedLeft ('0', 3) + dot() + "TRACK " + juce::String (proc.editorState.track + 1), r.withTrimmedLeft (w + S (10)), 14.5f, there ? T.amber : muted()); }
    { auto r = toolsHead; text (n > 0 ? juce::String (selectedMarker + 1) + " / " + juce::String (n) : juce::String(), r.removeFromRight (S (60)), 14, muted(), juce::Justification::centredRight); text ("SLICE & BREAK TOOLS", r, 16, head); }
    for (const auto& w : words) text (w.text, w.at, w.px, w.colour, w.just); text (juce::String (zoom) + juce::String::fromUTF8 ("\xc3\x97"), zoomAt, 14, bright(), juce::Justification::centred);
    { auto r = legend; for (int k = 0; k < 4; ++k) { const juce::String t = hitName ((HitKind) k); const float w = P::wordsW (T, t, 13) + S (26); if (r.getWidth() < w) break; auto b = r.removeFromLeft (w); g.setColour (kindColour ((HitKind) k)); g.fillRoundedRectangle (b.removeFromLeft (S (10)).withSizeKeepingCentre (S (10), S (10)), S (2)); text (t, b.withTrimmedLeft (S (5)), 13, bright()); } }
    paintWave (g); paintSteps (g); {
        // (a LENGTH that the tempo or the slice's own size has put out of reach is said, never passed over)
        juce::String warn; for (int k = 0; k < n && warn.isEmpty(); ++k) { const int i = (selectedMarker + k) % n, l = cur.slices[(size_t) i].length; if (l > 0) if (const auto why = lengthText (i, l); why.isNotEmpty()) warn = "SLICE " + two (i + 1) + ": " + labLength (l).name + " " + why + " (HEARD AT " + (labStretch (source(), cur, i).used < 100 ? "25%)" : "2000%)"); } if (warn.isEmpty()) warn = placedText;
        text (n == 0 ? juce::String() : warn.isNotEmpty() ? warn : stepText (step), hintArea, 12.5f, warn.isNotEmpty() ? T.amber : muted());
    }
    // the tab's own box, and what it does in a few words
    { const bool over = peak > 1.0f; auto q = peakAt; if (peak > 0.0f && n > 0) text ("PEAK " + juce::String (peakDb(), 1) + " dB", q, 13.5f, over ? T.amber : muted(), juce::Justification::centredRight); }   // (PW.20: amber over 0 dB - nothing is turned down for you)
    if (liveTab()) { paintLayers (g); return; }
    P::field (g, info, T); auto box = info.reduced (S (10), S (5)); auto two2 = [&] (const juce::String& a, const juce::String& b, juce::Colour c) { text (a, box.removeFromTop (box.getHeight() * 0.56f), 19, c); text (b, box, 13.5f, muted()); }; juce::String t;
    if (n == 0) two2 ("NO SAMPLE", in.isPlugin() ? "THIS INSTRUMENT IS A SYNTH OR PLUG-IN" : "LOAD A BREAK INTO THIS INSTRUMENT", muted());
    else if (tab == Slice) { box = info.reduced (S (48), S (5)); const auto& h = cur.slices[(size_t) selectedMarker]; const auto note = juce::String (noteName ((uint8_t) noteForSlice (selectedMarker, n))); two2 ("SLICE " + two (selectedMarker + 1) + dot() + hitName (curKinds[(size_t) selectedMarker]), juce::String (juce::roundToInt (h.at * 1000.0 / labRate (source()))) + " MS" + dot() + note + (h.lock ? dot() + "LOCKED" : juce::String()), kindColour (curKinds[(size_t) selectedMarker])); t = "What you set here is only heard here. KEEP SLICES puts the markers on the instrument; SAVE NEW makes a new instrument of the break as you hear it."; }
    else if (tab == GrooveTab) { two2 ("EXTRACT GROOVE", "HOW LATE EACH 1/16 OF A BAR IS, IN % OF A LINE", bright()); t = cur.grooveAll ? "ALL TRACKS changes the notes of every track in this block. It says how many first, and UNDO brings them back." : "The preview takes the break's feel: its notes move by commands. The block's length and its lines stay as they are."; }
    else if (tab == Layer) { two2 ("DRUM LAYER", "KICK TO KICK, SNARE TO SNARE", bright()); t = "One sample goes under every hit chosen here. A sliced break goes hit by hit: its kicks under these kicks, in turn. SAVE NEW makes the two one instrument."; }
    else { two2 ("EDIT PATTERN", "CHANGES THE PREVIEW, NEVER THE SAMPLE", bright()); t = "Everything stays ordinary notes. Double-click a step to put the picked slice there, right-click to clear it."; }
    if (about.getHeight() > S (30)) { juce::AttributedString a; a.setWordWrap (juce::AttributedString::byWord); a.setJustification (juce::Justification::topLeft); a.append (t, T.label (P::css (13)), muted()); juce::TextLayout l; l.createLayout (a, about.getWidth()); if (l.getHeight() <= about.getHeight()) l.draw (g, about); }
    if (tab == GrooveTab) paintGroove (g);
}
} // namespace prv::ui
