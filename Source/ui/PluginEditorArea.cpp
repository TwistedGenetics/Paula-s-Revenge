// Paula's Revenge - (Test Build 4 owner feedback: NEW-037, NEW-038, PG-025) the shared place for a hosted plug-in's own
// editor in a page, and its DETACHed window
#include "PluginEditorArea.h"

namespace prv::ui
{
// on the screen or not - by this area's own visibility or any parent's (a page shown, a view switched, the window
// minimised), and a new window under it: the editor follows at once, by event
struct PluginEditorArea::Watch : juce::ComponentMovementWatcher
{
    explicit Watch (PluginEditorArea& a) : juce::ComponentMovementWatcher (&a), area (a) {}
    void componentMovedOrResized (bool, bool) override {}
    void componentPeerChanged() override { area.refresh(); }
    void componentVisibilityChanged() override { area.refresh(); }
    using juce::ComponentMovementWatcher::componentMovedOrResized;
    using juce::ComponentMovementWatcher::componentVisibilityChanged;
    PluginEditorArea& area;
};

PluginEditorArea::PluginEditorArea (PluginHost& h) : host (h)
{
    setInterceptsMouseClicks (false, true);   // (the page under it gets clicks where there is no editor)
    host.addPresenter (*this);
    watch = std::make_unique<Watch> (*this);
}

PluginEditorArea::~PluginEditorArea() { stop(); }

void PluginEditorArea::stop()
{
    // (the page going, or this area: nothing calls back into the page from here on)
    currentPlace = nullptr; instanceAt = nullptr; titleFor = nullptr; onStateChanged = nullptr;
    watch.reset();
    releaseEditor();
    host.closeWindowsOf (*this);
    host.removePresenter (*this);
}

bool PluginEditorArea::hasWindow (int place) const
{
    auto* fx = place >= 0 && instanceAt ? instanceAt (place) : nullptr;
    return fx != nullptr && host.windowFor (*fx) != nullptr;
}

void PluginEditorArea::refresh()
{
    if (refreshing) { again = true; return; }
    const auto before = std::make_tuple (ed.get(), detached, tooBigPlace, declinedTooBig);
    {
        const juce::ScopedValueSetter<bool> r (refreshing, true);
        int rounds = 0;
        do
        {
            again = false;
            // a place whose plug-in was replaced while its window was open: the window again, for the new plug-in (or the
            // place is attached again if it holds none now)
            if (! reopen.empty())
            {
                const auto places = reopen;
                reopen.clear();
                for (int p : places)
                {
                    auto* f = instanceAt ? instanceAt (p) : nullptr;
                    if (f != nullptr && detached.count (p) > 0) openWindowFor (p, *f);
                    else detached.erase (p);
                }
            }
            const int place = currentPlace ? currentPlace() : -1;
            auto* fx = place >= 0 && instanceAt ? instanceAt (place) : nullptr;
            if (tooBigPlace >= 0 && (instanceAt == nullptr || instanceAt (tooBigPlace) != tooBigFx))
                clearTooBig();   // (that plug-in went: the next one is tried in the page)
            const bool declined = fx != nullptr && fx == declinedTooBig && place == tooBigPlace;
            const bool want = fx != nullptr && isShowing() && ! getLocalBounds().isEmpty() && detached.count (place) == 0 && ! declined;
            if (ed != nullptr && (! want || fx != edFx || place != edPlace)) releaseEditor();
            if (want && ed == nullptr)
            {
                host.prepareEmbed (*fx, *this);   // (its window closes, and no other page keeps an editor of it)
                if (auto e = PluginHost::makeEditor (*fx))
                {
                    ++editorsMade; ++generation;
                    edFx = fx; edPlace = place; fights = 0;
                    natural = { e->getWidth(), e->getHeight() };
                    ed = std::move (e);
                    ed->addKeyListener (&host.keyRouter);   // (keys typed in it reach the app, as from its window)
                    addAndMakeVisible (*ed);
                    ed->addComponentListener (this);         // (its own size changes from now on)
                    if (layoutEditor())
                    {
                        if (place == tooBigPlace) clearTooBig();
                    }
                    else if (fx == freshFx) moveTooBigToWindow();   // (just loaded: in its own window at once)
                    else leaveTooBig();                             // (the page says so; DETACH opens its window)
                }
                if (fx == freshFx) freshFx = nullptr;
            }
            if (place >= 0) { seenPlace = place; seenFx = fx; }
        }
        while (again && ++rounds < 4);
    }
    if (before != std::make_tuple (ed.get(), detached, tooBigPlace, declinedTooBig)) changed();
}

void PluginEditorArea::clearTooBig()
{
    tooBigPlace = -1; tooBigFx = nullptr; declinedTooBig = nullptr; tooBigNatural = {}; tooBigResizable = false;
}

void PluginEditorArea::leaveTooBig()
{
    // too big for the page, and not just loaded: not in the page, and no window opened unasked - the page says so
    if (ed == nullptr || edFx == nullptr) return;
    tooBigPlace = edPlace; tooBigFx = edFx; declinedTooBig = edFx;
    tooBigNatural = natural; tooBigResizable = ed->isResizable();
    releaseEditor();
    changed();
}

void PluginEditorArea::setDetached (int place, bool on)
{
    if (place < 0) return;
    auto* fx = instanceAt ? instanceAt (place) : nullptr;
    if (on)
    {
        detached.insert (place);
            if (place == tooBigPlace) declinedTooBig = nullptr;
        if (fx != nullptr) openWindowFor (place, *fx);   // (the editor in the page goes first: one editor at a time)
    }
    else
    {
        detached.erase (place);
        reopen.erase (place);
        if (place == tooBigPlace) clearTooBig();   // (tried in the page again)
        if (fx != nullptr && host.windowFor (*fx) != nullptr) host.prepareEmbed (*fx, *this);       // (its window goes)
    }
    refresh();
    changed();
}

void PluginEditorArea::openWindowFor (int place, juce::AudioPluginInstance& fx)
{
    host.openWindow (fx, titleFor ? titleFor (place) : juce::String ("PLUG-IN"), this, place);
}

void PluginEditorArea::moveTooBigToWindow()
{
    // too big for the page and it can't be made smaller: in its own window instead
    if (ed == nullptr || edFx == nullptr) return;
    auto* fx = edFx;
    const int place = edPlace;
    tooBigNatural = natural; tooBigResizable = ed->isResizable();
    releaseEditor();
    tooBigPlace = place; tooBigFx = fx; declinedTooBig = nullptr;
    detached.insert (place);
    openWindowFor (place, *fx);
    changed();
}

void PluginEditorArea::postTooBig (bool toWindow)
{
    // (from inside a size change - the editor's own, or the page laying out: handled just after, and only if nothing has
    // changed meanwhile; a stale one is counted and dropped)
    juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<PluginEditorArea> (this), g = generation, toWindow]
    {
        if (sp == nullptr) return;
        if (sp->generation != g) { ++sp->staleCallbacks; return; }
        if (toWindow) sp->moveTooBigToWindow(); else sp->leaveTooBig();
    });
}

void PluginEditorArea::releaseEditor()
{
    if (ed == nullptr) { edFx = nullptr; edPlace = -1; return; }
    ++generation;
    auto e = std::move (ed);
    auto* fx = edFx;
    edFx = nullptr; edPlace = -1;
    e->removeComponentListener (this);
    e->removeKeyListener (&host.keyRouter);
    removeChildComponent (e.get());
    if (fx != nullptr) fx->editorBeingDeleted (e.get());
    e.reset();   // (its plug-in stays exactly as it is: settings, sound, automation)
}

bool PluginEditorArea::layoutEditor()
{
    if (ed == nullptr || getLocalBounds().isEmpty()) return true;
    const juce::ScopedValueSetter<bool> l (laying, true);
    const auto area = getLocalBounds();
    const int nw = std::max (1, natural.x), nh = std::max (1, natural.y);
    ed->setTransform ({});
    if (nw <= area.getWidth() && nh <= area.getHeight())
    {
        if (ed->getWidth() != nw || ed->getHeight() != nh) ed->setSize (nw, nh);   // its own size
    }
    else
    {
        const float sc = std::min ((float) area.getWidth() / (float) nw, (float) area.getHeight() / (float) nh);
        if (dynamic_cast<juce::GenericAudioProcessorEditor*> (ed.get()) != nullptr)
        {
            // the generic editor (a plug-in without its own): the app's own drawing, scaled as a whole
            if (ed->getWidth() != nw || ed->getHeight() != nh) ed->setSize (nw, nh);
            ed->setTopLeftPosition (0, 0);
            ed->setTransform (juce::AffineTransform::scale (sc).translated (((float) area.getWidth() - (float) nw * sc) * 0.5f,
                                                                           ((float) area.getHeight() - (float) nh * sc) * 0.5f));
            return true;
        }
        // a hosted editor: made smaller by the plug-in itself, in proportion, when it can be resized (it may answer
        // with a size of its own: what it chose is kept if it fits)
        if (ed->isResizable()) ed->setSize (std::max (1, (int) std::floor ((float) nw * sc)), std::max (1, (int) std::floor ((float) nh * sc)));
        if (ed->getWidth() > area.getWidth() || ed->getHeight() > area.getHeight()) return false;
    }
    ed->setTopLeftPosition (area.getCentreX() - ed->getWidth() / 2, area.getCentreY() - ed->getHeight() / 2);
    return true;
}

void PluginEditorArea::resized()
{
    if (ed == nullptr)
    {
        // laid out (the first time, or bigger): the editor can come in now - one that didn't fit is tried again once
        // the page has room for it
        if (declinedTooBig != nullptr && (tooBigResizable || (getWidth() >= tooBigNatural.x && getHeight() >= tooBigNatural.y)))
            declinedTooBig = nullptr;
        refresh();
        return;
    }
    if (! layoutEditor()) postTooBig (false);   // (the page got smaller than the editor: the page says so)
}

void PluginEditorArea::componentMovedOrResized (juce::Component& c, bool, bool wasResized)
{
    if (&c != ed.get() || laying || ! wasResized) return;
    // the editor resized itself (its view arrived, the plug-in changed its size, its own resize corner): that is its
    // size now; laid out again, centred
    natural = { c.getWidth(), c.getHeight() };
    const bool fits = layoutEditor();
    // (a plug-in answering every size given with another one: after a few in a row, it is shown in its window)
    fights = (c.getWidth() != natural.x || c.getHeight() != natural.y) ? fights + 1 : 0;
    if (! fits || fights > 6) postTooBig (true);   // (it grew past the page: in its window)
}

void PluginEditorArea::componentBeingDeleted (juce::Component& c)
{
    // (never expected - the editor is this area's - but if the plug-in deleted it, nothing here points at it)
    if (&c == ed.get()) { ed.release(); edFx = nullptr; edPlace = -1; ++generation; }
}

// ---- PluginHost::Presenter
void PluginEditorArea::releaseEditorFor (juce::AudioPluginInstance& fx)
{
    if (holdsEditorFor (fx)) releaseEditor();
}

void PluginEditorArea::windowClosed (juce::AudioPluginInstance& fx, int place)
{
    // its window closed by hand: back in the page (or, too big for the page, the page says so and DETACH opens it again)
    detached.erase (place);
    reopen.erase (place);
    if (place == tooBigPlace && &fx == tooBigFx) declinedTooBig = &fx;   // (not opened again unasked: the page says it's too big)
    refresh();
    changed();
}

void PluginEditorArea::windowLost (int place)
{
    if (detached.count (place) > 0) reopen.insert (place);   // (its plug-in went: the window again for the one replacing it)
}

void PluginEditorArea::detachRequested (juce::AudioPluginInstance& fx)
{
    if (holdsEditorFor (fx)) setDetached (edPlace, true);
}

void PluginEditorArea::instancesChanged (bool newSong)
{
    if (newSong)
    {
        // (another song: every place attached, the old song's windows gone with its plug-ins)
        detached.clear(); reopen.clear();
        clearTooBig();
        freshFx = nullptr; seenPlace = -1; seenFx = nullptr;
        changed();
    }
    else if (currentPlace && instanceAt)
    {
        // a plug-in just loaded (or replaced, or finished loading in the background) in the place shown: if its editor
        // is too big for the page it opens in its own window at once (else, as when the page is entered, the page says so)
        const int place = currentPlace();
        auto* fx = place >= 0 ? instanceAt (place) : nullptr;
        if (fx != nullptr && place == seenPlace && fx != seenFx) freshFx = fx;
    }
    refresh();
    changed();   // (the page says what is loading, loaded or failed)
}
} // namespace prv::ui
