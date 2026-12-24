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
    currentPlace = nullptr; instanceAt = nullptr; titleFor = nullptr; onStateChanged = nullptr; canExpand = nullptr; expandPage = nullptr;
    watch.reset();
    releaseEditor();
    host.closeWindowsOf (*this);
    host.removePresenter (*this);
}

bool PluginEditorArea::hasWindow (int place) const
{
    auto* fx = place >= 0 && instanceAt ? instanceAt (place) : nullptr;
    return fx != nullptr && host.windowFor (*fx) != nullptr && ! host.isPutAway (*fx);   // (minimised: its key opens it again)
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
            if (floatingOnly)
            {
                // (M-9) never in the page: the place's window - opened the first time it is shown with a loaded plug-in, and not again
                // once the owner has closed it (OPEN does)
                if (ed != nullptr) releaseEditor();
                if (fx != nullptr && isShowing() && closedByHand.count (place) == 0 && host.windowFor (*fx) == nullptr)
                {
                    detached.insert (place);
                    openWindowFor (place, *fx);
                }
                continue;
            }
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
                    else
                    {
                        // (NEW-040 / NEW-041) too big for the page as it is - just loaded or not, effect or instrument:
                        // unseen for a moment, then (just after, never from inside a layout) the page's expanded view,
                        // else its own window
                        ed->setVisible (false);
                        postTooBig (TooBig::grew);
                    }
                }
            }
        }
        while (again && ++rounds < 4);
    }
    if (before != std::make_tuple (ed.get(), detached, tooBigPlace, declinedTooBig)) changed();
}

void PluginEditorArea::clearTooBig()
{
    tooBigPlace = -1; tooBigFx = nullptr; declinedTooBig = nullptr; tooBigNatural = {}; tooBigResizable = false;
}

void PluginEditorArea::setDetached (int place, bool on)
{
    if (place < 0) return;
    auto* fx = instanceAt ? instanceAt (place) : nullptr;
    if (floatingOnly)
    {
        // (M-9) OPEN: its window (in front, where it was); there is no ATTACH
        if (! on) return;
        closedByHand.erase (place);
        detached.insert (place);
        if (fx != nullptr) openWindowFor (place, *fx);
        changed();
        return;
    }
    if (on)
    {
        detached.insert (place);
            if (place == tooBigPlace) declinedTooBig = nullptr;
        if (fx != nullptr) openWindowFor (place, *fx);   // (the editor in the page goes first: one editor at a time)
    }
    else
    {
        // ATTACH (NEW-041): back in the page if its editor fits - the page's expanded view tried too. If it can't, its
        // window stays (never closed for an editor that can't come in, never left without one) and the page says why
        if (fx != nullptr && ! fitsInPage (*fx, place))
        {
            detached.insert (place);
            tooBigPlace = place; tooBigFx = fx; declinedTooBig = nullptr;
            if (host.windowFor (*fx) == nullptr) openWindowFor (place, *fx);
            changed();
            return;
        }
        detached.erase (place);
        reopen.erase (place);
        if (place == tooBigPlace) clearTooBig();   // (in the page again)
        const bool hadWindow = fx != nullptr && host.windowFor (*fx) != nullptr;
        // (Windows candidate: asked while the plug-in's window - this app's - still exists; once it is gone Windows may already
        // have put another process's window in front, and the answer below would be no)
        const bool appInFront = hadWindow && juce::Process::isForegroundProcess();
        if (hadWindow) host.prepareEmbed (*fx, *this);       // (its window goes)
        refresh();
        // (NEW-043, Test Build 6 run 49193381669, Windows: after ATTACH no component had the keyboard and the app's window was not
        // focused - Windows activates whatever comes next when the window that had the focus is destroyed; macOS hands it back to
        // the app's window by itself.) The window that had it is gone: the app's window takes it back - only when this app is the
        // one in front, so nothing is taken from another app
        auto reclaim = [] (juce::Component* area)
        {
            if (auto* top = area != nullptr ? area->getTopLevelComponent() : nullptr; top != nullptr && top->isOnDesktop() && ! top->hasKeyboardFocus (true))
                top->toFront (true);
        };
        if (appInFront || (hadWindow && juce::Process::isForegroundProcess())) reclaim (this);
       #if JUCE_WINDOWS
        // (Windows candidate 1, run 49276934790: after ATTACH Windows' focus was in a child of the app's window - the embedded
        // editor's own window, a JUCE window class of the plug-in's - while another process's window was in the foreground, so
        // the reclaim above, which asks for this app to be in front, never ran; NEW-043.) The keyboard inside this app goes
        // back to the app's window without bringing anything to the front: SetFocus on this app's own window, which Windows
        // keeps per thread - nothing is taken from another app. Now, and once more when the queued messages have run (the
        // editor's window can take the focus as it is attached). Only right after this ATTACH: a later click into the
        // plug-in's editor keeps its keyboard
        if (hadWindow)
        {
            auto keysBack = [] (juce::Component* area)
            {
                auto* top = area != nullptr ? area->getTopLevelComponent() : nullptr;
                auto* peer = top != nullptr && top->isOnDesktop() && top->isShowing() ? top->getPeer() : nullptr;
                if (peer == nullptr || peer->isFocused()) return;
                peer->grabFocus();
                if (! top->hasKeyboardFocus (true)) top->grabKeyboardFocus();
            };
            keysBack (this);
            juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<juce::Component> (this), keysBack]
            {
                if (sp != nullptr) keysBack (sp.getComponent());
            });
        }
       #endif
        changed();
        return;
    }
    refresh();
    changed();
}

bool PluginEditorArea::fitsInPage (juce::AudioPluginInstance& fx, int place)
{
    // its editor as it is now - in its window (the owner may have resized it there), else as last seen in the page
    juce::Point<int> size;
    bool scalable = false;
    if (auto* w = host.windowFor (fx))
        if (auto* we = dynamic_cast<juce::AudioProcessorEditor*> (w->getContentComponent()))
        {
            size = { we->getWidth(), we->getHeight() };
            scalable = we->isResizable() || dynamic_cast<juce::GenericAudioProcessorEditor*> (we) != nullptr;
        }
    if (size.x <= 0 && place == tooBigPlace && &fx == tooBigFx) { size = tooBigNatural; scalable = tooBigResizable; }
    // (one that can be made smaller, or of a size not known: tried in the page - if it doesn't fit there, the same rule)
    auto fits = [&] { return scalable || size.x <= 0 || getLocalBounds().isEmpty() || (size.x <= getWidth() && size.y <= getHeight()); };
    if (fits()) return true;
    if (! canExpand || ! expandPage || ! canExpand()) return false;
    ++expandTries;
    { const juce::ScopedValueSetter<bool> x (expanding, true); expandPage (true); }
    if (fits()) return true;
    { const juce::ScopedValueSetter<bool> x (expanding, true); expandPage (false); }   // (no help: the page exactly as before)
    return false;
}

bool PluginEditorArea::tryExpanded()
{
    // the embedded editor doesn't fit the page as it is: the page's expanded view (EXPAND lights), if it has one and isn't
    // in it; still too big there, the page exactly as before
    if (ed == nullptr || ! canExpand || ! expandPage || ! canExpand()) return false;
    ++expandTries;
    { const juce::ScopedValueSetter<bool> x (expanding, true); expandPage (true); }
    if (ed != nullptr && layoutEditor()) { changed(); return true; }
    { const juce::ScopedValueSetter<bool> x (expanding, true); expandPage (false); }
    return false;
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

void PluginEditorArea::postTooBig (TooBig why)
{
    // (from inside a refresh or a size change - the editor's own, or the page laying out: handled just after, and only if
    // nothing has changed meanwhile; a stale one is counted and dropped). The same rule every time: in the page if it fits
    // now; else (unless the page itself got smaller, or the plug-in keeps answering sizes with others) the page's expanded
    // view; else its own window
    juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<PluginEditorArea> (this), g = generation, why]
    {
        if (sp == nullptr) return;
        if (sp->generation != g || sp->ed == nullptr) { ++sp->staleCallbacks; return; }
        if (why != TooBig::fights && sp->layoutEditor()) { sp->changed(); return; }
        if (why == TooBig::grew && sp->tryExpanded()) return;
        sp->moveTooBigToWindow();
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
            ed->setVisible (true);
            return true;
        }
        // a hosted editor: made smaller by the plug-in itself, in proportion, when it can be resized (it may answer
        // with a size of its own: what it chose is kept if it fits)
        if (ed->isResizable()) ed->setSize (std::max (1, (int) std::floor ((float) nw * sc)), std::max (1, (int) std::floor ((float) nh * sc)));
        if (ed->getWidth() > area.getWidth() || ed->getHeight() > area.getHeight()) return false;
    }
    ed->setTopLeftPosition (area.getCentreX() - ed->getWidth() / 2, area.getCentreY() - ed->getHeight() / 2);
    ed->setVisible (true);   // (one waiting for its decision while too big: shown once it fits)
    return true;
}

void PluginEditorArea::resized()
{
    if (expanding) return;   // (this area trying the page's expanded view: it lays the editor out itself)
    if (ed == nullptr)
    {
        // laid out (the first time, or bigger): the editor can come in now - one that didn't fit is tried again once
        // the page has room for it
        if (declinedTooBig != nullptr && (tooBigResizable || (getWidth() >= tooBigNatural.x && getHeight() >= tooBigNatural.y)))
            declinedTooBig = nullptr;
        refresh();
        return;
    }
    if (! layoutEditor()) { ed->setVisible (false); postTooBig (TooBig::pageSmaller); }   // (the page got smaller than the editor: its window)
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
    if (! fits) { ed->setVisible (false); postTooBig (TooBig::grew); }   // (it grew past the page: expanded view, else its window)
    else if (fights > 6) postTooBig (TooBig::fights);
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
    if (floatingOnly)
    {
        // (M-9) closed by hand: closed - nothing comes into the page; OPEN brings it back where it was
        closedByHand.insert (place);
        changed();
        return;
    }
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
        detached.clear(); reopen.clear(); closedByHand.clear();
        clearTooBig();
        changed();
    }
    // (a plug-in loaded, replaced or finished loading in the background: its editor by the one rule - NEW-040: the
    // instrument page, which has no editor place before its first plug-in, no longer misses a just-loaded one)
    refresh();
    changed();   // (the page says what is loading, loaded or failed)
}
} // namespace prv::ui
