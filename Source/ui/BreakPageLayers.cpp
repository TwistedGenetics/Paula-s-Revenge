// Paula's Revenge - BREAK LAB's live drum layers (PW.20; see BreakPage.h): KICK 1, KICK 2, SNARE 1, SNARE 2, their controls, and what is auditioned. The look is the approved design's
// (docs/design/approved-polar-break-lab-layers-2027-01-01). The engine plays them (engine/DrumLayers.h): a change here is heard in the song at once, and nothing is ever rendered for it
#include "BreakPage.h"
#include "ChoiceBox.h"
#include "Tooltips.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"

namespace prv::ui
{
namespace
{
    namespace P = modern::polar;
    juce::String hex2 (int v) { return juce::String::toHexString (v).toUpperCase().paddedLeft ('0', 2); }
    juce::Colour muted() { return P::col::of (0xa7b6c5); }
    juce::Colour bright() { return P::col::of (0xe8edf1); }
    float turn (float v, float lo, float hi, float step) { return lo + step * std::round ((hi - lo) * juce::jlimit (0.0f, 1.0f, v) / step); }
    struct Dial { const char* name; float lo, hi, step; const char* unit; const char* tip; };
    const Dial kDial[BreakPage::kSlotDials] = {
        { "VOLUME", -60, 6, 0.5f, " dB", "How loud this layer is. All the way down: silent" }, { "COARSE", -24, 24, 1, " st", "Semitones, the layer's own. The song's tempo and pitch commands never move it" }, { "FINE", -100, 100, 1, " ct", "Hundredths of a semitone" }, { "PAN", -100, 100, 1, "", "From where the break is, to the left or right" },
        { "CUTOFF", 20, 20000, 0, "", "Where the FILTER works" }, { "RES", 0, 100, 1, "%", "How much the filter rings there" }, { "ALIGN", kLayerEarliest, kLayerLatest, 0.1f, " ms", "Later (+) or earlier (-) than the hit. Earlier: the whole song is lined up to it; keys you play come that much later" },
        { "ATTACK", 0, 100, 0.1f, " ms", "0: the sample's own first moment, nothing eased in" }, { "DECAY", 0, 1000, 1, " ms", "From full down to SUSTAIN" }, { "SUSTAIN", 0, 100, 1, "%", "Where DECAY ends. 100%: the sample rings as it is" }, { "RELEASE", 0, 500, 1, " ms", "How long it takes to let go: when its hit ends (GATED), or the next hit of this slot comes" } };
    float& field (LayerSlot& l, int k) { switch (k) { case 0: return l.volume; case 2: return l.fine; case 3: return l.pan; case 4: return l.cutoff; case 5: return l.resonance; case 6: return l.align; case 7: return l.attack; case 8: return l.decay; case 9: return l.sustain; default: return l.release; } }
    float numberAt (int k, float v) { const auto& d = kDial[k]; if (k == 4) { const float x = 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, v)); const float st = x < 200 ? 1.0f : x < 2000 ? 10.0f : 100.0f; return juce::jlimit (20.0f, 20000.0f, std::round (x / st) * st); } return std::round (turn (v, d.lo, d.hi, d.step) * 10.0f) / 10.0f; }
    float placeOf (int k, float x) { const auto& d = kDial[k]; return k == 4 ? std::log (x / 20.0f) / std::log (1000.0f) : (x - d.lo) / (d.hi - d.lo); }
    juce::String dbText (float d) { return d <= kLayerSilent ? juce::String ("OFF") : (d > 0 ? "+" : "") + juce::String (d, d == std::floor (d) ? 0 : 1) + " dB"; }
}

void BreakPage::setUpLayers()
{
    auto add = [this] (PixButton& b, const juce::String& tip, std::function<void()> fn, bool list = false) { b.getProperties().set ("prvModern", true); b.getProperties().set ("prvKind", 0); if (list) b.getProperties().set ("prvDropdown", true); b.setClickingTogglesState (false); b.setWantsKeyboardFocus (false); b.setMouseClickGrabsKeyboardFocus (false); b.onClick = std::move (fn); if (tip.isNotEmpty()) setTip (&b, tip); addAndMakeVisible (b); };
    add (oneShotsBtn, "Four one-shots of your own under the break's kicks and snares, live: they go wherever its notes go", [this] { oneShots = true; setTab (Layer); }); add (matchedBtn, "One sample or a second break under this one, hit by hit. It becomes part of the sound with SAVE NEW", [this] { oneShots = false; setTab (Layer); });
    for (int s = 0; s < kLayerSlots; ++s)
    {
        const juce::String n (layerSlotName (s));
        add (slotMute[s], n + " off. Its settings stay", [this, s, n] { pickLayer (s); editLayers (n + " M", false, [s] (BreakLayers& l) { l.slot[(size_t) s].on = ! l.slot[(size_t) s].on; }); });
        add (slotSolo[s], "Hear only " + n + " here. The song plays as it did", [this, s] { pickLayer (s); solo[(size_t) s] = ! solo[(size_t) s]; renew = hearing == Hearing::Pattern; renewIn = 1; refresh(); repaint(); });
        add (slotBrowse[s], "Load a sample into " + n + ", or another in its place (its settings stay)", [this, s] { pickLayer (s); if (state().slices.empty()) { status ("LOAD A BREAK INTO THIS INSTRUMENT FIRST"); return; } if (onBrowseLayer) onBrowseLayer (s); });
        add (slotClear[s], "Take the sample out of " + n, [this, s] { clearLayer (s); });
    }
    add (soloHitBtn, "Hear this layer by itself", [this] { playSlot (slotNow); });
    add (slotResetBtn, "This layer's settings as they start. Its sample stays", [this] { const int s = slotNow; editLayers (juce::String (layerSlotName (s)) + " RESET", false, [s] (BreakLayers& l) { l.slot[(size_t) s].resetSettings (s); }); });
    add (shotBtn, "ONE SHOT: it rings through to its END. GATED: it goes when its hit does", [this] { const int s = slotNow; choose (juce::String (layerSlotName (s)) + " PLAYS", { "ONE SHOT: THROUGH TO ITS END", "GATED: AS LONG AS ITS HIT" }, layers().slot[(size_t) s].gated ? 1 : 0, [this, s] (int k) { editLayers (juce::String (layerSlotName (s)) + " MODE", false, [s, k] (BreakLayers& l) { l.slot[(size_t) s].gated = k == 1; }); }); }, true);
    add (slotFilterBtn, "", [this] { const int s = slotNow; choose (juce::String (layerSlotName (s)) + " FILTER", { "OFF", "LP: LOW-PASS", "HP: HIGH-PASS", "BP: BAND-PASS" }, (int) layers().slot[(size_t) s].filter, [this, s] (int k) { editLayers (juce::String (layerSlotName (s)) + " FILTER", false, [s, k] (BreakLayers& l) { l.slot[(size_t) s].filter = (FilterType) k; }); }); }, true);
    add (velocityBtn, "FOLLOW HIT: as loud as its hit is played (Cxx, accents). FIXED: always the same", [this] { const int s = slotNow; choose (juce::String (layerSlotName (s)) + " VELOCITY", { "FOLLOW HIT", "FIXED" }, layers().slot[(size_t) s].follow ? 0 : 1, [this, s] (int k) { editLayers (juce::String (layerSlotName (s)) + " VELOCITY", false, [s, k] (BreakLayers& l) { l.slot[(size_t) s].follow = k == 0; }); }); }, true);
    add (polarityBtn, "Upside down: when two kicks are thinner together than alone, try it", [this] { const int s = slotNow; editLayers (juce::String (layerSlotName (s)) + " POLARITY", false, [s] (BreakLayers& l) { l.slot[(size_t) s].invert = ! l.slot[(size_t) s].invert; }); });
    add (hearAllBtn, "Hear the whole break with its layers, once", [this] { audition = 1; hearing == Hearing::Break ? stopSound() : playBreak(); }); add (liveSaveBtn, "A new instrument: with its layers still live, or baked into its sample", [this] { saveNew(); });
    add (clearSolosBtn, "Every layer is heard again", [this] { solo.fill (false); renew = hearing == Hearing::Pattern; renewIn = 1; refresh(); repaint(); });
    const char* const at[] = { "Hear the break alone", "Hear the break with its layers", "Hear only the picked layer" }; for (int k = 0; k < 3; ++k) add (auditionBtn[k], at[k], [this, k] { audition = k; if (hearing == Hearing::Pattern) { renew = true; renewIn = 1; } refresh(); repaint(); });
    auto levels = [this] (const juce::String& title, const juce::String& what, std::vector<float> v, float BreakLayers::* f) { juce::StringArray n; int now = -1; const float is = layers().*f; for (size_t k = 0; k < v.size(); ++k) { n.add (dbText (v[k])); if (std::abs (v[k] - is) < 0.01f) now = (int) k; } choose (title, n, now, [this, v, f, what] (int k) { editLayers (what, false, [&] (BreakLayers& l) { l.*f = v[(size_t) k]; }); }); };
    add (breakLevelBtn, "The break itself, beside its layers - in the song too", [levels] { levels ("THE BREAK'S LEVEL", "BREAK LEVEL", { 6, 3, 0, -3, -6, -9, -12, -18, -60 }, &BreakLayers::breakDb); }, true); add (trimBtn, "The break and its layers together - in the song too. Nothing is turned down for you: watch PEAK", [levels] { levels ("THE TWO TOGETHER", "MIX TRIM", { 6, 3, 0, -3, -6, -9, -12, -18 }, &BreakLayers::trimDb); }, true);
    add (dryBtn, "Hear it here alone: the break and its layers, without the instrument's effects or the mixer", [this] { throughMix = false; if (hearing == Hearing::Pattern) { renew = true; renewIn = 1; } refresh(); repaint(); });
    add (mixBtn, "Hear it as the song will: the instrument's effects, the track below, its sends, group and the master. While the song plays it goes in time, in place of that track's notes; they come back when it stops", [this] { throughMix = true; if (hearing == Hearing::Pattern) { renew = true; renewIn = 1; } refresh(); repaint(); });
    for (auto* b : { &slotStart, &slotEnd }) { b->noSteppers = true; b->getProperties().set ("prvModern", true); addAndMakeVisible (*b); } setTip (&slotStart, "Where in the sample the layer starts"); setTip (&slotEnd, "Where it ends");
    slotStart.onChange = [this] (int v) { const int s = slotNow; editLayers (juce::String (layerSlotName (s)) + " START", true, [s, v] (BreakLayers& l) { auto& x = l.slot[(size_t) s]; x.start = std::min ((float) v, x.end - 1.0f); }); }; slotEnd.onChange = [this] (int v) { const int s = slotNow; editLayers (juce::String (layerSlotName (s)) + " END", true, [s, v] (BreakLayers& l) { auto& x = l.slot[(size_t) s]; x.end = std::max ((float) v, x.start + 1.0f); }); };
    for (int k = 0; k < kSlotDials; ++k)
    {
        slotKnob[k] = std::make_unique<PixSlider> (kDial[k].name); auto& x = *slotKnob[k]; x.rotary = x.knob = x.nameBelow = true; x.bipolar = k >= 1 && k <= 3; x.getProperties().set ("prvModern", true); auto d = LayerSlot::fresh (0);
        x.defaultValue = k == 1 ? 0.5f : placeOf (k, field (d, k)); x.format = [this, k] (float v) { return slotDialText (k, v); }; x.onChange = [this, k] (float v) { setSlotDial (k, v); }; setTip (&x, kDial[k].tip); addAndMakeVisible (x);
    }
}

// ---------------------------------------------------------------- what they are
BreakLayers BreakPage::layers() const { const auto& l = proc.song.instruments[(size_t) instrument()].layers; return l != nullptr ? *l : BreakLayers {}; }
void BreakPage::editLayers (const juce::String& what, bool merge, const std::function<void (BreakLayers&)>& fn)
{
    const auto& src = source(); if (cur.slices.empty()) { status ("INSTRUMENT " + hex2 (instrument() + 1) + " HAS NO SAMPLE - LOAD A BREAK FIRST"); return; } const int ins = instrument(); const auto was = layers(); auto next = was; fn (next);
    if (! next.any() && ! was.any()) { status ("NO SAMPLE IN ANY LAYER YET - BROWSE LOADS ONE"); refresh(); return; } next.hits = layerHits (src, cur.points(), curKinds);
    Instrument held; held.data.assign (1, 0); setLayers (held, next); auto made = held.layers; if (made != nullptr) { auto q = std::make_shared<BreakLayers> (*made); q->frames = (int) src.data.size(); made = std::move (q); if (*made == was) { refresh(); return; } }
    proc.history.instrument (ins, "BREAK LAB: " + what, merge); proc.withLock ([&] { std::swap (proc.song.instruments[(size_t) ins].layers, made); });
    if (hearing == Hearing::Pattern || (hear != nullptr)) { renew = hearing == Hearing::Pattern; renewIn = 6; } changed (! merge);
}
bool BreakPage::loadLayer (int s, int ins, const Instrument& made, const juce::File& from)
{
    if (ins != instrument() || state().slices.empty()) { status ("NOT LOADED: INSTRUMENT " + hex2 (ins + 1) + " IS NO LONGER THE ONE IN BREAK LAB"); return false; } auto one = made; one.sourcePath = PaulaProcessor::portablePath (from); auto smp = layerSample (one); if (smp == nullptr) { status ("THERE IS NO SOUND IN " + from.getFileName().toUpperCase()); return false; }
    const bool other = layers().slot[(size_t) s].sample != nullptr; slotNow = s; oneShots = true; tab = Layer; editLayers (juce::String (layerSlotName (s)) + (other ? " REPLACE" : " LOAD"), false, [&] (BreakLayers& l) { l.slot[(size_t) s].sample = smp; l.slot[(size_t) s].on = true; });
    int n = 0; for (auto k : curKinds) n += k == layerSlotKind (s); const juce::String kind = layerSlotKind (s) == HitKind::Kick ? "KICK" : "SNARE"; status (from.getFileName().toUpperCase() + " IS " + layerSlotName (s) + (n == 0 ? ": BUT NO SLICE IS A " + kind + " - RIGHT-CLICK ONE IN THE WAVE TO SAY SO" : ": UNDER " + juce::String (n) + " " + kind + (n == 1 ? "" : "S") + " OF THE BREAK, WHEREVER THEY ARE PLAYED")); return true;
}
void BreakPage::clearLayer (int s) { pickLayer (s); if (layers().slot[(size_t) s].sample == nullptr) { status (juce::String (layerSlotName (s)) + " IS EMPTY"); return; } solo[(size_t) s] = false; editLayers (juce::String (layerSlotName (s)) + " CLEAR", false, [s] (BreakLayers& l) { l.slot[(size_t) s].sample = nullptr; }); status (juce::String (layerSlotName (s)) + " IS EMPTY - UNDO BRINGS IT BACK"); }
void BreakPage::pickLayer (int s) { slotNow = juce::jlimit (0, kLayerSlots - 1, s); refresh(); repaint(); }
float BreakPage::slotDial (int k) { auto l = layers().slot[(size_t) slotNow]; return k == 1 ? (float) (l.coarse + 24) / 48.0f : placeOf (k, field (l, k)); }
void BreakPage::setSlotDial (int k, float v) { const int s = slotNow; const float x = numberAt (k, v); editLayers (juce::String (layerSlotName (s)) + " " + kDial[k].name, true, [=] (BreakLayers& l) { auto& t = l.slot[(size_t) s]; if (k == 1) t.coarse = (int) x; else field (t, k) = x; }); }
juce::String BreakPage::slotDialText (int k, float v)
{
    const float x = numberAt (k, v); if (k == 3) return x == 0 ? juce::String ("C") : juce::String (juce::roundToInt (std::abs (x))) + (x < 0 ? " L" : " R"); if (k == 4) return x >= 1000 ? juce::String (x / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (x)) + " Hz"; if (k == 0) return dbText (x);
    return (x > 0 && (k == 1 || k == 2 || k == 6) ? "+" : "") + juce::String (x, x == std::floor (x) ? 0 : 1) + kDial[k].unit;
}

// ---------------------------------------------------------------- what is heard of them
std::shared_ptr<const BreakLayers> BreakPage::heardLayers()
{
    if (audition == 0) return nullptr; auto l = std::make_shared<BreakLayers> (layers()); if (! l->any()) return nullptr; bool alone = false; for (int s = 0; s < kLayerSlots; ++s) alone = alone || (solo[(size_t) s] && l->slot[(size_t) s].sample != nullptr);
    for (int s = 0; s < kLayerSlots; ++s) { auto& t = l->slot[(size_t) s]; if (audition == 2) t.on = s == slotNow; else if (alone) t.on = solo[(size_t) s]; } if (audition == 2) l->breakDb = kLayerSilent; l->hits = layerHits (source(), cur.points(), curKinds); return l;
}
void BreakPage::songTempo (int& tempo, int& speed) const { const bool on = proc.player.isPlaying(); tempo = on ? proc.player.uiTempo.load() : proc.song.tempo; speed = on ? proc.player.uiSpeed.load() : proc.song.speed; }
void BreakPage::stopHeard() { if (feeding) proc.stopFeed(); else { auto old = proc.stopPreview(); } feeding = false; hearing = Hearing::None; }

// ---------------------------------------------------------------- how it looks
void BreakPage::refreshLayers()
{
    const auto l = layers(); const bool some = ! cur.slices.empty(), any = l.any(); const auto& t = l.slot[(size_t) slotNow]; const bool has = t.sample != nullptr; auto on = [] (PixButton& b, bool v) { b.setToggleState (v, juce::dontSendNotification); }; auto say = [] (PixButton& b, const juce::String& x) { if (b.getButtonText() != x) b.setButtonText (x); }; auto able = [] (juce::Component& c, bool v) { if (c.isEnabled() != v) c.setEnabled (v); };
    on (oneShotsBtn, oneShots); on (matchedBtn, ! oneShots); able (oneShotsBtn, true); able (matchedBtn, true); bool anySolo = false;
    for (int s = 0; s < kLayerSlots; ++s) { const bool h = l.slot[(size_t) s].sample != nullptr; on (slotMute[s], h && ! l.slot[(size_t) s].on); on (slotSolo[s], h && solo[(size_t) s]); able (slotMute[s], h); able (slotSolo[s], h); able (slotClear[s], h); able (slotBrowse[s], some); anySolo = anySolo || (h && solo[(size_t) s]); }
    for (auto* c : std::initializer_list<juce::Component*> { &soloHitBtn, &slotResetBtn, &shotBtn, &slotFilterBtn, &velocityBtn, &polarityBtn, &slotStart, &slotEnd }) able (*c, has); say (shotBtn, t.gated ? "GATED" : "ONE SHOT"); const char* const f[] = { "OFF", "LP", "HP", "BP" }; say (slotFilterBtn, f[std::min (3, (int) t.filter)]); say (velocityBtn, t.follow ? "FOLLOW HIT" : "FIXED"); on (polarityBtn, t.invert);
    if (! slotStart.isMouseButtonDown()) slotStart.setValue (juce::roundToInt (t.start)); if (! slotEnd.isMouseButtonDown()) slotEnd.setValue (juce::roundToInt (t.end));
    for (int k = 0; k < kSlotDials; ++k) { auto& x = *slotKnob[k]; if (x.ownColour != slotColour (slotNow)) { x.ownColour = slotColour (slotNow); x.repaint(); } able (x, has && ! ((k == 4 || k == 5) && t.filter == FilterType::Off)); if (! x.isMouseButtonDown()) { x.defaultValue = k == 0 ? placeOf (0, LayerSlot::fresh (slotNow).volume) : x.defaultValue; x.setValue (slotDial (k)); } }
    able (hearAllBtn, some); on (hearAllBtn, hearing == Hearing::Break); able (liveSaveBtn, some); on (liveSaveBtn, any); able (clearSolosBtn, anySolo); for (int k = 0; k < 3; ++k) { on (auditionBtn[k], audition == k); able (auditionBtn[k], some && (k == 0 || any)); } say (breakLevelBtn, dbText (l.breakDb)); say (trimBtn, dbText (l.trimDb)); able (breakLevelBtn, any); able (trimBtn, any);
    on (dryBtn, ! throughMix); on (mixBtn, throughMix); able (dryBtn, some); able (mixBtn, some); for (auto& a : auditionBtn) a.setVisible (liveTab()); breakLevelBtn.setVisible (liveTab()); trimBtn.setVisible (liveTab());
}

void BreakPage::paintLayers (juce::Graphics& g)
{
    const auto& T = modern::live(); auto S = [&T] (float v) { return T.s (v); }; const auto l = layers(); const int ins = instrument();
    auto text = [&] (const juce::String& t, juce::Rectangle<float> r, float px, juce::Colour c, juce::Justification j = juce::Justification::centredLeft, bool mono = false) { const auto f = mono ? T.mono (P::css (px)) : T.label (P::css (px)); const float w = juce::GlyphArrangement::getStringWidth (f, t); modern::paint::text (g, t, r, w > r.getWidth() && w > 1 ? f.withHorizontalScale (std::max (0.72f, r.getWidth() / w)) : f, c, j); return std::min (w, r.getWidth()); };
    for (int s = 0; s < kLayerSlots; ++s)
    {
        const auto r = card[(size_t) s]; if (r.isEmpty()) continue; const auto c = slotColour (s); const auto& t = l.slot[(size_t) s]; const bool has = t.sample != nullptr, now = s == slotNow; g.setColour (P::col::of (0x111821)); g.fillRoundedRectangle (r, S (4)); g.setColour (c.withAlpha (now ? 0.11f : 0.0f)); g.fillRoundedRectangle (r, S (4)); g.setColour (now ? c : P::col::of (0x3a4e5b)); g.drawRoundedRectangle (r.reduced (0.5f), S (4), now ? std::max (1.0f, S (1.3f)) : 1.0f); g.setColour (c); g.fillRect (r.getX() + S (2), r.getY(), r.getWidth() - S (4), std::max (2.0f, S (2)));
        auto b = r.reduced (S (8), S (5)); const float a = has && ! t.on ? 0.55f : 1.0f; text (layerSlotName (s), b.withHeight (slotMute[s].getHeight() + (slotMute[s].getY() - b.getY()) * 2).withRight ((float) slotMute[s].getX() - S (4)), 15.5f, c.withMultipliedAlpha (a)); const float y0 = (float) slotMute[s].getBottom(), y1 = (float) slotBrowse[s].getY();
        text (has ? juce::String (t.sample->name) : juce::String ("EMPTY"), { b.getX(), y0, b.getWidth(), y1 - y0 }, 14, has ? bright().withMultipliedAlpha (a) : muted(), juce::Justification::centredLeft); if (has) text (t.on ? dbText (t.volume) : juce::String ("MUTED"), { b.getX(), y1, (float) slotBrowse[s].getX() - b.getX() - S (4), (float) slotBrowse[s].getHeight() }, 13.5f, t.on ? muted() : T.amber);
    }
    const auto& t = l.slot[(size_t) slotNow]; const auto c = slotColour (slotNow); g.setColour (P::col::of (0x3a4e5b)); g.drawRoundedRectangle (slotBox.reduced (0.5f), S (4), 1.0f); { juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (slotHead.toNearestInt()); g.setColour (c.withAlpha (0.09f)); g.fillRoundedRectangle (slotBox, S (4)); } g.setColour (P::col::of (0x3a4e5b)); g.fillRect (slotHead.getX(), slotHead.getBottom() - 1, slotHead.getWidth(), 1.0f);
    { auto h = slotHead.withTrimmedLeft (S (8)).withRight ((float) soloHitBtn.getX() - S (6)); const float w = text (layerSlotName (slotNow), h, 15.5f, c); text (t.sample != nullptr ? juce::String (t.sample->name) : juce::String ("EMPTY"), h.withTrimmedLeft (w + S (9)), 14, bright()); }
    // its sample, where it starts and ends, and the envelope over it
    P::field (g, slotWave, T);
    if (t.sample == nullptr) text ("BROWSE LOADS A ONE-SHOT INTO " + juce::String (layerSlotName (slotNow)), slotWave, 14, muted(), juce::Justification::centred);
    else
    {
        juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (slotWave.toNearestInt()); const auto& d = t.sample->data; const float w = slotWave.getWidth(), h = slotWave.getHeight(), mid = slotWave.getCentreY(), x0 = slotWave.getX() + w * t.start / 100.0f, x1 = slotWave.getX() + w * t.end / 100.0f; const int px = std::max (2, (int) w);
        g.setColour (P::col::of (0x577482).withAlpha (0.25f)); for (int k = 1; k < 8; ++k) g.fillRect (slotWave.getX() + w * (float) k / 8, slotWave.getY(), 1.0f, h); g.setColour (c.withAlpha (0.08f)); g.fillRect (x0, slotWave.getY(), x1 - x0, h);
        for (int x = 0; x < px; ++x) { const size_t a = d.size() * (size_t) x / (size_t) px, b = std::min (d.size(), std::max (a + 1, d.size() * (size_t) (x + 1) / (size_t) px)), hop = std::max<size_t> (1, (b - a) / 64); int lo = 0, hi = 0; for (size_t i = a; i < b; i += hop) { lo = std::min (lo, (int) d[i]); hi = std::max (hi, (int) d[i]); } const float at = slotWave.getX() + (float) x; g.setColour (c.withAlpha (at >= x0 && at <= x1 ? 0.85f : 0.28f)); g.fillRect (at, mid - (float) hi / 32768 * h * 0.44f, 1.0f, std::max (1.0f, (float) (hi - lo) / 32768 * h * 0.44f)); }
        const double ms = (double) d.size() * 1000.0 / t.sample->rate / std::pow (2.0, (t.coarse + t.fine / 100.0) / 12.0); const float per = w / (float) std::max (1.0, ms), top = slotWave.getY() + S (6), low = slotWave.getBottom() - S (4), a = std::min (x1, x0 + t.attack * per), dd = std::min (x1, a + t.decay * per), sy = low - (low - top) * t.sustain / 100.0f, rel = t.end < 100.0f || t.gated ? std::min (t.release * per, (x1 - x0) * 0.5f) : 0.0f;
        juce::Path e; e.startNewSubPath (x0, t.attack > 0 ? low : top); e.lineTo (a, top); const float from = std::max (a, x1 - rel); auto level = [&] (float x) { return x <= dd && dd > a ? top + (sy - top) * (x - a) / (dd - a) : sy; }; if (dd < from) e.lineTo (dd, sy); e.lineTo (from, level (from)); e.lineTo (x1, rel > 0 ? low : level (x1)); g.setColour (T.accent); g.strokePath (e, juce::PathStrokeType (std::max (1.2f, S (1.6f)))); g.fillRect (x0, slotWave.getY(), std::max (1.5f, S (2)), h); g.fillRect (x1 - std::max (1.5f, S (2)), slotWave.getY(), std::max (1.5f, S (2)), h);
        const auto say = juce::String (t.sample->rate / 1000.0, 1) + " kHz" + juce::String::fromUTF8 (" \xc2\xb7 ") + (t.sample->isStereo() ? "STEREO" : "MONO") + juce::String::fromUTF8 (" \xc2\xb7 ") + juce::String (juce::roundToInt (ms)) + " ms"; const auto f = T.label (P::css (12.5f)); const float sw = juce::GlyphArrangement::getStringWidth (f, say) + S (8); const juce::Rectangle<float> tag (slotWave.getRight() - sw - S (4), slotWave.getY() + S (2), sw, S (16)); g.setColour (P::col::of (0x111821).withAlpha (0.85f)); g.fillRect (tag); modern::paint::text (g, say, tag, f, muted(), juce::Justification::centred);
    }
    // the way it goes: one instrument, one track
    if (! flow.isEmpty())
    {
        int n[2] {}; for (int s = 0; s < kLayerSlots; ++s) n[s / 2] += l.slot[(size_t) s].sounds() ? 1 : 0; auto r = flow; const float gap = S (30), w = (r.getWidth() - gap * 2) / 3.4f; auto box = [&] (juce::Rectangle<float> b, const juce::String& a, const juce::String& x, bool lit) { g.setColour (P::col::of (0x111821)); g.fillRoundedRectangle (b, S (3)); g.setColour (lit ? T.accent : P::col::of (0x3a4e5b)); g.drawRoundedRectangle (b.reduced (0.5f), S (3), 1.0f); auto i = b.reduced (S (4), S (4)); text (a, i.removeFromTop (i.getHeight() * 0.52f), 14.5f, T.accent, juce::Justification::centred); text (x, i, 12.5f, muted(), juce::Justification::centred); };
        box (r.removeFromLeft (w), "ORIGINAL", "INSTRUMENT " + hex2 (ins + 1) + "'S SLICES", false); text ("+", r.removeFromLeft (gap), 17, muted(), juce::Justification::centred); box (r.removeFromLeft (w * 1.4f), juce::String (n[0] + n[1]) + (n[0] + n[1] == 1 ? " LIVE LAYER" : " LIVE LAYERS"), "KICKS: " + juce::String (n[0]) + "   SNARES: " + juce::String (n[1]), false); text (juce::String::fromUTF8 ("\xe2\x86\x92"), r.removeFromLeft (gap), 17, muted(), juce::Justification::centred); box (r, "TRACK " + juce::String (proc.editorState.track + 1), "ONE INSTRUMENT, ONE TRACK", true);
    }
}
} // namespace prv::ui
