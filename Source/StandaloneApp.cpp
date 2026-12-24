// Paula's Revenge - standalone app with a normal window (macOS and Windows)
//
// Replaces JUCE's default standalone wrapper so the app gets the standard
// title bar: red = quit, yellow = minimise, green = full screen. It also adds
// an app menu (Audio/MIDI Settings, Full Screen, Quit) and makes sure both
// stereo output channels are switched on.
#include <JuceHeader.h>

#if JucePlugin_Build_Standalone && JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP

#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#include "PluginHost.h"
#include "PluginEditor.h"
#include "ui/RenderJob.h"
#include "OutputFollower.h"
#include "Diagnostics.h"

#if JUCE_MAC
 void prvToggleNativeFullScreen (void* nsView);   // Source/mac/FullScreen.mm
#endif

namespace
{
enum CommandIDs
{
    cmdAudioSettings = 0x2001,
    cmdFullScreen    = 0x2002,
    cmdFollowOutput  = 0x2003,
    cmdCapture       = 0x2004,
    cmdSample        = 0x2005,
    cmdNew           = 0x2010,
    cmdLoad          = 0x2011,
    cmdSave          = 0x2012,
    cmdSaveAs        = 0x2013,
    cmdSaveMod       = 0x2014,
    cmdRenderWav     = 0x2015,
    cmdExportSamples = 0x2016,
    cmdNoteOffs      = 0x2020,
    cmdFullVelocity  = 0x2021,
    cmdFollowInstr   = 0x2022,
    cmdSeparation    = 0x2023,
    cmdFollowClock   = 0x2024,
    cmdGrid          = 0x2027,   // (v0.92) the pattern's highlighted lines
    cmdAddTrack      = 0x2028,   // (v0.94) up to 16 tracks
    cmdRemoveTrack   = 0x2029,
    cmdSkin0         = 0x2100,   // .. 0x211f: the SKINs, one each (their own range: nothing else uses it)
    cmdCrt           = 0x2034,
    cmdScopes        = 0x2035,
    cmdPalette       = 0x2036,
    cmdLane          = 0x2037,   // THE ARRANGER (was THE LANE)
    cmdPads          = 0x2038,   // PADS
    cmdSharedFolder  = 0x2030,
    cmdOpenShared    = 0x2031,
    cmdSaveShared    = 0x2032,
    cmdDiagnostics   = 0x2040,
    cmdLogFolder     = 0x2041,
    cmdSongNotes     = 0x2050,   // (Beta 3.1) PF-021
    cmdFeedbackNotes = 0x2051,   // PF-022
    cmdAutosave      = 0x2052    // PF-019
};

// the SKINs' commands
static_assert (prv::ui::Theme::kSkins <= 32, "the skin commands have 32 numbers");
static juce::CommandID skinCmd (int i) { return (juce::CommandID) cmdSkin0 + i; }
static int skinOf (juce::CommandID id)
{
    if (id >= (juce::CommandID) cmdSkin0 && id < (juce::CommandID) cmdSkin0 + prv::ui::Theme::kSkins) return (int) (id - cmdSkin0);
    return -1;
}

// the real audio system for FOLLOW SYSTEM OUTPUT
class AppOutputSystem final : public prv::OutputSystem
{
public:
    AppOutputSystem (juce::StandalonePluginHolder& h) : holder (h) {}

    juce::String systemDefaultOutput() override { return prv::systemDefaultOutputName(); }
    juce::String currentOutput() override
    {
        auto* dev = holder.deviceManager.getCurrentAudioDevice();
        return dev != nullptr ? holder.deviceManager.getAudioDeviceSetup().outputDeviceName : juce::String();
    }
    juce::StringArray outputs() override
    {
        auto* type = holder.deviceManager.getCurrentDeviceTypeObject();
        return type != nullptr ? type->getDeviceNames (false) : juce::StringArray();
    }
    bool switchTo (const juce::String& name) override
    {
        auto& dm = holder.deviceManager;
        auto* proc = dynamic_cast<PaulaProcessor*> (holder.processor.get());
        const bool running = dm.getCurrentAudioDevice() != nullptr && dm.getCurrentAudioDevice()->isPlaying();
        // fade out (10 ms), switch, fade back in: no clicks
        if (proc != nullptr && running) { proc->outputGainTarget = 0.0f; juce::Thread::sleep (25); }
        auto setup = dm.getAudioDeviceSetup();
        setup.outputDeviceName = name;
        setup.useDefaultOutputChannels = false;
        setup.outputChannels.clear();
        setup.outputChannels.setRange (0, 2, true);   // stereo 1+2 (a mono device just gets its one)
        auto err = dm.setAudioDeviceSetup (setup, true);
        if (err.isNotEmpty())
        {
            // its own sample rate / buffer size, if ours aren't possible
            setup.sampleRate = 0; setup.bufferSize = 0;
            err = dm.setAudioDeviceSetup (setup, true);
        }
        if (proc != nullptr) proc->outputGainTarget = 1.0f;
        if (err.isNotEmpty() || dm.getCurrentAudioDevice() == nullptr) return false;
        holder.saveAudioDeviceState();
        return true;
    }

private:
    juce::StandalonePluginHolder& holder;
};

class PaulaApp final : public juce::JUCEApplication,
                       public juce::MenuBarModel,
                       private juce::ChangeListener,
                       private juce::Timer
{
public:
    PaulaApp()
    {
        juce::PropertiesFile::Options o;
        o.applicationName     = "Paula's Revenge";   // (PF-010: the settings file keeps its name, so a renamed application finds the settings it had)
        o.filenameSuffix      = ".settings";
        o.osxLibrarySubFolder = "Application Support";
       #if JUCE_LINUX || JUCE_BSD
        o.folderName          = "~/.config";
       #endif
        appProperties.setStorageParameters (o);   // same file as before, so audio settings carry over
    }

    const juce::String getApplicationName() override    { return juce::CharPointer_UTF8 (JucePlugin_Name); }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    // (a plug-in scan runs in a second copy of the app)
    bool moreThanOneInstanceAllowed() override          { return prv::PluginHost::isScanChild (getCommandLineParameterArray()); }

    // ---------------------------------------------------------------------
    class MainWindow final : public juce::DocumentWindow
    {
    public:
        MainWindow (const juce::String& name, juce::AudioProcessor& processor, juce::PropertySet* settings)
            : DocumentWindow (name, juce::Colours::black, DocumentWindow::allButtons), props (settings)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (processor.createEditorIfNeeded(), true);
            setResizable (true, false);
            if (auto* ed = getContentComponent())
                if (auto* ce = dynamic_cast<juce::AudioProcessorEditor*> (ed))
                    if (auto* c = ce->getConstrainer())
                        setResizeLimits (c->getMinimumWidth(), c->getMinimumHeight(), 8000, 5000);

            const auto saved = props != nullptr ? props->getValue ("windowBounds") : juce::String();
            if (saved.isNotEmpty()) restoreWindowStateFromString (saved);
            else centreWithSize (getWidth(), getHeight());
        }

        ~MainWindow() override
        {
            if (props != nullptr) props->setValue ("windowBounds", getWindowStateAsString());
            clearContentComponent();   // editor goes before the processor
        }

        void closeButtonPressed() override
        {
            // the red button quits the whole app
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        juce::PropertySet* props;
    };

    // ---------------------------------------------------------------------
    void initialise (const juce::String&) override
    {
        if (prv::PluginHost::isScanChild (getCommandLineParameterArray()))
        {
            // looking at one plug-in for the main app, then quit (no window, no audio)
           #if JUCE_MAC
            juce::Process::setDockIconVisible (false);
           #endif
            juce::MessageManager::callAsync ([] { prv::PluginHost::runScanChild (juce::JUCEApplicationBase::getCommandLineParameterArray()); juce::JUCEApplicationBase::quit(); });
            return;
        }
        holder = std::make_unique<juce::StandalonePluginHolder> (appProperties.getUserSettings(), false, juce::String(), nullptr,
                                                                 juce::Array<juce::StandalonePluginHolder::PluginInOuts>(), false);
        ensureStereoOutputs();
        // SAMPLE records the input: JUCE's standalone mutes it by default (feedback); the SAMPLE
        // page has its own MONITOR switch, off to start with
        holder->getMuteInputValue().setValue (false);

        // FOLLOW SYSTEM OUTPUT: headphones in, AirPods on... the sound goes there too
        outputSystem = std::make_unique<AppOutputSystem> (*holder);
        follower = std::make_unique<prv::OutputFollower> (*outputSystem);
        follower->enabled = appProperties.getUserSettings()->getBoolValue ("followMacOutput", true);
        follower->onStatus = [this] (const juce::String& m) { if (auto* ed = editor()) ed->setStatus (m); };
        follower->onEnabledChanged = [this] (bool on)
        {
            appProperties.getUserSettings()->setValue ("followMacOutput", on);
            commands.commandStatusChanged();
        };
        follower->check();
        holder->deviceManager.addChangeListener (this);
        startTimer (500);
        // DIAGNOSTICS: what the log needs from the app
        {
            auto& d = prv::Diagnostics::get();
            d.xruns = [this] { auto* dev = holder != nullptr ? holder->deviceManager.getCurrentAudioDevice() : nullptr; return dev != nullptr ? dev->getXRunCount() : -1; };
            d.describeAudio = [this] { return describeAudio(); };
            d.describeSong = [this]
            {
                auto* proc = holder != nullptr ? dynamic_cast<PaulaProcessor*> (holder->processor.get()) : nullptr;
                if (proc == nullptr) return juce::String();
                int samples = 0, plugs = 0, fx = 0; double mb = 0;
                for (const auto& in : proc->song.instruments)
                {
                    if (in.hasData()) { ++samples; mb += (double) (in.data.size() + in.dataR.size()) * 2 / 1048576.0; }
                    if (in.isPlugin()) ++plugs;
                }
                for (int k = 0; k < prv::kTotalSlots; ++k) if (proc->song.mixer.slot (k).type == prv::FxType::Plugin) ++fx;
                return "'" + juce::String (proc->song.name) + "', " + juce::String (proc->song.numTracks) + " tracks, " + juce::String (samples) + " samples ("
                       + juce::String (mb, 1) + " MB), " + juce::String (plugs) + " plug-in instruments, " + juce::String (fx) + " plug-in effects, "
                       + juce::String (proc->song.tempo) + " BPM";
            };
            d.latencyWarning = [this]
            {
                auto* proc = holder != nullptr ? dynamic_cast<PaulaProcessor*> (holder->processor.get()) : nullptr;
                if (proc == nullptr) return juce::String();
                return juce::String (prv::latencyWarningText (proc->player.latencyOverLimit(), proc->player.latencyOverLimitWorst(), proc->getSampleRate()));
            };
            d.describeRadio = [this]
            {
                auto* proc = holder != nullptr ? dynamic_cast<PaulaProcessor*> (holder->processor.get()) : nullptr;
                if (proc == nullptr || proc->radio.state() == prv::RadioPlayer::State::Stopped) return juce::String ("off");
                const auto s = proc->radio.station();
                return prv::RadioPlayer::stateName (proc->radio.state()) + ": " + s.name + " (" + s.format() + ", " + s.url + "), ran dry "
                       + juce::String (proc->radio.underruns()) + " times";
            };
            d.log ("AUDIO: " + describeAudio());
        }

        commands.registerAllCommandsForTarget (this);
        window = std::make_unique<MainWindow> ("Twisted Tracker", *holder->processor, appProperties.getUserSettings());   // (PF-010: the name shown; the application, its folders and identifiers keep theirs)
        window->addKeyListener (commands.getKeyMappings());
        if (auto* ed = editor()) ed->openAudioSettings = [this] { if (holder != nullptr) holder->showAudioSettingsDialog(); };
        if (auto* ed = editor()) ed->startAutosave();   // (and, after a crash, the offer to recover)
        if (auto* ed = editor())
            ed->addAppCommands = [this] (std::vector<prv::ui::PaletteItem>& out)
            {
                // Cmd+K: the menus' commands too, with their keys
                juce::Array<juce::CommandID> ids;
                for (int cat = 0; cat < commands.getCommandCategories().size(); ++cat)
                    ids.addArray (commands.getCommandsInCategory (commands.getCommandCategories()[cat]));
                for (auto id : ids)
                {
                    if (id == cmdPalette) continue;
                    const auto* ci = commands.getCommandForID (id);
                    if (ci == nullptr || ci->shortName.isEmpty()) continue;
                    juce::String keys;
                    const auto kp = commands.getKeyMappings()->getKeyPressesAssignedToCommand (id);
                    if (! kp.isEmpty()) keys = kp[0].getTextDescriptionWithIcons().toUpperCase().replace ("COMMAND", "CMD");
                    out.push_back ({ ci->shortName.toUpperCase(), keys, "MENU", [this, id] { commands.invokeDirectly (id, true); } });
                }
            };
        window->setVisible (true);

       #if JUCE_MAC
        juce::PopupMenu appleExtras;
        appleExtras.addCommandItem (&commands, cmdAudioSettings);
        appleExtras.addCommandItem (&commands, cmdFollowOutput);
        juce::MenuBarModel::setMacMainMenu (this, &appleExtras);
       #else
        // a menu bar in the window, in big type like the rest of the app
        window->setLookAndFeel (&menuLook);
        window->setMenuBar (this, 30);
       #endif
        setApplicationCommandManagerToWatch (&commands);
    }

    void shutdown() override
    {
        // (CP19 review s2) quit only goes ahead once every render has stopped (systemRequestedQuit). Were one still running here, the
        // processor (whose plug-in host its hosted plug-ins use) can't go under it: the song is saved and the process ends as it is
        if (prv::ui::RenderJob::running() > 0) quitNowLeavingRender();
        stopTimer();
        if (holder != nullptr) holder->deviceManager.removeChangeListener (this);
        follower = nullptr;
        outputSystem = nullptr;
       #if JUCE_MAC
        juce::MenuBarModel::setMacMainMenu (nullptr);
       #else
        if (window != nullptr) { window->setMenuBar (nullptr); window->setLookAndFeel (nullptr); }
       #endif
        if (holder != nullptr) holder->savePluginState();
        if (auto* ed = editor()) ed->endAutosave();   // a clean quit
        window = nullptr;
        prv::ui::RenderJob::collect();   // (CP19 review s2) renders kept after their panels went: destroyed before the processor
        holder = nullptr;
        appProperties.saveIfNeeded();
    }

    void systemRequestedQuit() override
    {
        if (holder != nullptr) holder->savePluginState();
        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents())
        {
            juce::Timer::callAfterDelay (100, [] { if (auto* app = JUCEApplicationBase::getInstance()) app->systemRequestedQuit(); });
            return;
        }
        // (CP19 review s2) a render still running: asked to stop, and the quit waits for it while the app keeps answering (never a
        // frozen window). One that doesn't stop - a plug-in that never comes back from a block - is said by name; quitting again then
        // quits at once, the song saved first (quitNowLeavingRender)
        juce::String say;
        const auto step = quitWait.request (say);
        if (say.isNotEmpty()) if (auto* ed = editor()) ed->setStatus (say);
        if (step == prv::ui::QuitWait::Step::ForceNow) { quitNowLeavingRender(); return; }
        if (step == prv::ui::QuitWait::Step::Wait) { if (! quitPolling) { quitPolling = true; pollQuit(); } return; }
        quit();
    }

    prv::ui::QuitWait quitWait;
    bool quitPolling = false;
    void pollQuit()
    {
        juce::String say;
        const auto step = quitWait.poll (say);
        if (say.isNotEmpty()) if (auto* ed = editor()) ed->setStatus (say);
        if (step == prv::ui::QuitWait::Step::QuitNow) { quitPolling = false; systemRequestedQuit(); return; }
        juce::Timer::callAfterDelay (100, [] { if (auto* app = dynamic_cast<PaulaApp*> (JUCEApplicationBase::getInstance())) app->pollQuit(); });
    }

    // a plug-in in a render that won't come back, and the user quitting again after being told: the song and the app's settings
    // saved, then the process ends without tearing down. Its thread can't be killed safely, and its plug-in, the render's copy of
    // the song and the plug-in host it uses can't be freed while it may still run - ending the process is the only safe way out.
    // The autosave is left as it is, so the next start offers it too
    void quitNowLeavingRender()
    {
        if (holder != nullptr) holder->savePluginState();
        if (holder != nullptr) holder->saveAudioDeviceState();
        appProperties.saveIfNeeded();
        juce::Logger::writeToLog ("PRV: quit with a render thread still in a plug-in - the process ends without tearing down");
        juce::Process::terminate();
    }

    void anotherInstanceStarted (const juce::String& cmd) override
    {
        if (cmd.contains ("--prv-scan")) return;
        if (window != nullptr) window->toFront (true);
    }

    // --------------------------------------------------------------- menus
    // File + View: on the Mac in the menu bar at the top of the screen (the app menu keeps
    // Audio/MIDI Settings, Follow, Quit too), on a PC in the window
    juce::StringArray getMenuBarNames() override { return { "File", "View", "Help" }; }

    juce::PopupMenu getMenuForIndex (int, const juce::String& name) override
    {
        juce::PopupMenu m;
        if (name == "File")
        {
            m.addCommandItem (&commands, cmdNew);
            m.addCommandItem (&commands, cmdLoad);
            m.addCommandItem (&commands, cmdSave);
            m.addCommandItem (&commands, cmdSaveAs);
            m.addCommandItem (&commands, cmdAutosave);
            m.addCommandItem (&commands, cmdSongNotes);
            m.addSeparator();
            m.addCommandItem (&commands, cmdSaveMod);
            m.addCommandItem (&commands, cmdRenderWav);
            m.addCommandItem (&commands, cmdExportSamples);
            m.addSeparator();
            m.addCommandItem (&commands, cmdOpenShared);
            m.addCommandItem (&commands, cmdSaveShared);
            m.addCommandItem (&commands, cmdSharedFolder);
            m.addSeparator();
            m.addCommandItem (&commands, cmdAudioSettings);
           #if ! JUCE_MAC
            m.addCommandItem (&commands, cmdFollowOutput);
            m.addSeparator();
            m.addCommandItem (&commands, juce::StandardApplicationCommandIDs::quit);
           #endif
            return m;
        }
        if (name == "Help")
        {
            m.addCommandItem (&commands, cmdFeedbackNotes);
            m.addSeparator();
            m.addCommandItem (&commands, cmdDiagnostics);
            m.addCommandItem (&commands, cmdLogFolder);
            return m;
        }
        m.addCommandItem (&commands, cmdCapture);
        m.addCommandItem (&commands, cmdSample);
        m.addSeparator();
        m.addCommandItem (&commands, cmdNoteOffs);
        m.addCommandItem (&commands, cmdFullVelocity);
        m.addCommandItem (&commands, cmdFollowInstr);
        m.addCommandItem (&commands, cmdGrid);
        m.addSeparator();
        m.addCommandItem (&commands, cmdAddTrack);
        m.addCommandItem (&commands, cmdRemoveTrack);
        m.addCommandItem (&commands, cmdSeparation);
        m.addCommandItem (&commands, cmdFollowClock);
        m.addSeparator();
        {
            juce::PopupMenu sk;
            for (int i = 0; i < prv::ui::Theme::kSkins; ++i) sk.addCommandItem (&commands, skinCmd (i));
            sk.addSeparator();
            sk.addCommandItem (&commands, cmdCrt);
            m.addSubMenu ("Skin", sk);
        }
        m.addCommandItem (&commands, cmdScopes);
        m.addCommandItem (&commands, cmdLane);
        m.addCommandItem (&commands, cmdPads);
        m.addCommandItem (&commands, cmdPalette);
        m.addSeparator();
        m.addCommandItem (&commands, cmdFullScreen);
       #if JUCE_MAC
        m.addCommandItem (&commands, cmdFollowOutput);
       #endif
        return m;
    }

    void menuItemSelected (int, int) override {}

    // ------------------------------------------------------------ commands
    void getAllCommands (juce::Array<juce::CommandID>& c) override
    {
        JUCEApplication::getAllCommands (c);   // includes Quit (Cmd+Q)
        c.addArray ({ cmdAudioSettings, cmdFullScreen, cmdFollowOutput, cmdCapture, cmdSample,
                      cmdNew, cmdLoad, cmdSave, cmdSaveAs, cmdSaveMod, cmdRenderWav, cmdExportSamples, cmdNoteOffs, cmdFullVelocity, cmdFollowInstr, cmdSeparation, cmdFollowClock, cmdGrid, cmdAddTrack, cmdRemoveTrack,
                      cmdSharedFolder, cmdOpenShared, cmdSaveShared, cmdDiagnostics, cmdLogFolder, cmdSongNotes, cmdFeedbackNotes, cmdAutosave });
        c.addArray ({ cmdCrt, cmdScopes, cmdPalette, cmdLane, cmdPads });
        for (int i = 0; i < prv::ui::Theme::kSkins; ++i) c.add (skinCmd (i));
    }

    void getCommandInfo (juce::CommandID id, juce::ApplicationCommandInfo& info) override
    {
        if (id == cmdAudioSettings)
        {
            info.setInfo ("Audio/MIDI Settings...", "Choose the audio and MIDI devices", "General", 0);
            info.addDefaultKeypress (',', juce::ModifierKeys::commandModifier);
        }
        else if (id == cmdFullScreen)
        {
            info.setInfo ("Toggle Full Screen", "Switch the window in and out of full screen", "View", 0);
           #if JUCE_MAC
            info.addDefaultKeypress ('f', juce::ModifierKeys::commandModifier | juce::ModifierKeys::ctrlModifier);
           #else
            info.addDefaultKeypress (juce::KeyPress::F11Key, juce::ModifierKeys());   // (Ctrl+F is FOLLOW)
           #endif
        }
        else if (id == cmdCapture)
        {
            info.setInfo ("Capture What I Played", "Put the notes you just played into the pattern", "General", 0);
            info.addDefaultKeypress ('r', juce::ModifierKeys::commandModifier);
        }
        else if (id == cmdSample)
        {
            info.setInfo ("Sample Audio...", "Record audio (the input, or the app's own output) into the instrument", "General", 0);
            info.addDefaultKeypress ('4', juce::ModifierKeys::commandModifier);
        }
        else if (id == cmdNew)    info.setInfo ("New", "Start a new song", "File", 0);
        else if (id == cmdLoad)
        {
            info.setInfo ("Load...", "Load a song or a MOD", "File", 0);
            info.addDefaultKeypress ('o', juce::ModifierKeys::commandModifier);
        }
        else if (id == cmdSave)
        {
            info.setInfo ("Save", "Save the song", "File", 0);
            info.addDefaultKeypress ('s', juce::ModifierKeys::commandModifier);
        }
        else if (id == cmdSaveAs)
        {
            info.setInfo ("Save As...", "Save the song under a new name", "File", 0);
            info.addDefaultKeypress ('s', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier);
        }
        else if (id == cmdSaveMod)       info.setInfo ("Save MOD...", "Save the song as a ProTracker MOD", "File", 0);
        else if (id == cmdRenderWav)     info.setInfo ("Render WAV...", "Render the song (or each track) to WAV", "File", 0);
        else if (id == cmdExportSamples) info.setInfo ("Export Samples...", "Write every sample instrument as a WAV", "File", 0);
        else if (id == cmdNoteOffs)
        {
            info.setInfo ("Record Note-Offs", "Letting go of a key writes OFF (plug-in / MIDI-out instruments)", "View", 0);
            info.setTicked (prv::ui::PatternEditor::recordNoteOffs());
        }
        else if (id == cmdFullVelocity)
        {
            info.setInfo ("Full Velocity", "Ignore the keyboard's velocity: every note at 127", "View", 0);
            auto* proc = holder != nullptr ? dynamic_cast<PaulaProcessor*> (holder->processor.get()) : nullptr;
            info.setTicked (proc != nullptr && proc->fullVelocity.load());
        }
        else if (skinOf (id) >= 0)
        {
            static const char* names[] = { "Workbench", "Dark", "Kickstart 1.3", "High Contrast", "Glass", "Modern", "Studio", "Neon", "Hardware", "Prism", "BlueWave", "Paper", "Violet", "Ember", "Forest", "Prism II", "Aurora", "Boombox", "Dark II", "Glass II", "Dark III", "Mutator", "Polar", "Mutator Heritage", "Polar Heritage" };
            static_assert (std::size (names) == (size_t) prv::ui::Theme::kSkins, "a menu name for every skin");
            info.setInfo (names[skinOf (id)], "The window's colours", "View", 0);
            auto* ed = editor();
            info.setTicked (ed != nullptr && ed->skinId() == skinOf (id));
        }
        else if (id == cmdCrt)
        {
            info.setInfo ("CRT Scanlines", "Scanlines and darker corners, like a monitor of the time", "View", 0);
            auto* ed = editor();
            info.setTicked (ed != nullptr && ed->crtOn());
        }
        else if (id == cmdPalette)
        {
            info.setInfo ("Command Palette...", "Type a few letters of any command, button or page; Enter does it", "View", 0);
            info.addDefaultKeypress ('k', juce::ModifierKeys::commandModifier);
        }
        else if (id == cmdLane)
        {
            info.setInfo ("Arranger", "The whole song as a strip of coloured clips over the pattern; click one to go there", "View", 0);
            auto* ed = editor();
            info.setTicked (ed != nullptr && ed->laneOn());
        }
        else if (id == cmdPads)
        {
            info.setInfo ("Pads", "Sixteen instrument pads beside the pattern", "View", 0);
            auto* ed = editor();
            info.setTicked (ed != nullptr && ed->padsOn());
        }
        else if (id == cmdScopes)
        {
            info.setInfo ("Track Scopes", "Each track's sound as a moving line under its header", "View", 0);
            auto* ed = editor();
            info.setTicked (ed != nullptr && ed->scopesOn());
        }
        else if (id == cmdFollowClock)
        {
            info.setInfo ("Follow MIDI Clock", "Tempo, start, stop and song position from the MIDI input's clock (another app or a drum machine leads)", "View", 0);
            auto* proc = holder != nullptr ? dynamic_cast<PaulaProcessor*> (holder->processor.get()) : nullptr;
            info.setTicked (proc != nullptr && proc->followClock.load());
        }
        else if (id == cmdSharedFolder) info.setInfo ("Shared Folder...", "The synced folder (Dropbox, iCloud Drive, OneDrive) your computers share songs through", "File", 0);
        else if (id == cmdOpenShared)   info.setInfo ("Open from Shared Folder...", "Open a song from the shared folder", "File", 0);
        else if (id == cmdSaveShared)   info.setInfo ("Save to Shared Folder", "Save the song into the shared folder, for your other computer", "File", 0);
        else if (id == cmdDiagnostics)  info.setInfo ("Save Diagnostics Report...", "A text file on the desktop: dropouts, the audio device, the log - to send in", "Help", 0);
        else if (id == cmdLogFolder)    info.setInfo ("Show the Log Folder", "Where the diagnostics log is kept", "Help", 0);
        else if (id == cmdSongNotes)    info.setInfo ("Song Notes...", "Notes about this song, saved with it", "File", 0);
        else if (id == cmdFeedbackNotes) info.setInfo ("Bugs & Requests...", "Numbered bugs, requests and GUI notes with images, kept for every song; copy, or export as text or a ZIP", "Help", 0);
        else if (id == cmdAutosave)
        {
            info.setInfo ("Autosave", "A copy of the song every 2 minutes while it changes, offered back after a crash", "File", 0);
            if (auto* ed = editor()) info.setTicked (ed->autosaveOn());
        }
        else if (id == cmdAddTrack) info.setInfo ("Add a Track", "One more track (up to 16)", "View", 0);
        else if (id == cmdRemoveTrack) info.setInfo ("Take the Last Track Away", "One track fewer (its notes are kept)", "View", 0);
        else if (id == cmdGrid) info.setInfo ("Pattern Grid...", "A highlighted line every 2, 4, 8 or 16 lines (GRID)", "View", 0);
        else if (id == cmdSeparation) info.setInfo ("Stereo Separation...", "How far the Amiga layout spreads the tracks left and right (SEP)", "View", 0);
        else if (id == cmdFollowInstr)
        {
            info.setInfo ("Auto Instrument (AUTO INST)", "On: clicking a note picks its instrument. Off: only a click on its instrument number does", "View", 0);
            info.setTicked (prv::ui::PatternEditor::followInstrument());
        }
        else if (id == cmdFollowOutput)
        {
            info.setInfo ("Follow System Output (Headphones)", "Play through whatever output the computer switches to", "General", 0);
            info.setTicked (follower != nullptr && follower->enabled);
        }
        else JUCEApplication::getCommandInfo (id, info);
    }

    bool perform (const InvocationInfo& info) override
    {
        if (info.commandID == cmdAudioSettings) { if (holder != nullptr) holder->showAudioSettingsDialog(); return true; }
        if (info.commandID == cmdFullScreen)    { toggleFullScreen(); return true; }
        if (info.commandID == cmdCapture)       { if (auto* ed = editor()) ed->captureNow(); return true; }
        if (info.commandID == cmdSample)        { if (auto* ed = editor()) ed->toggleSample(); return true; }
        if (auto* ed = editor(); ed != nullptr && skinOf (info.commandID) >= 0)
        {
            ed->setSkin (skinOf (info.commandID));
            commands.commandStatusChanged();
            return true;
        }
        if (auto* ed = editor())
        {
            switch (info.commandID)
            {
                case cmdNew:           ed->newSong(); return true;
                case cmdLoad:          ed->loadSong(); return true;
                case cmdSave:          ed->saveSong(); return true;
                case cmdSaveAs:        ed->saveSongAs(); return true;
                case cmdSaveMod:       ed->exportMod(); return true;
                case cmdRenderWav:     ed->exportWav(); return true;
                case cmdExportSamples: ed->exportSamples(); return true;
                case cmdNoteOffs:      ed->setNoteOffs (! prv::ui::PatternEditor::recordNoteOffs()); commands.commandStatusChanged(); return true;
                case cmdFullVelocity:  ed->setFullVelocity (! ed->fullVelocityOn()); commands.commandStatusChanged(); return true;
                case cmdSeparation:    ed->showSeparationMenu(); return true;
                case cmdFollowClock:   ed->setFollowClock (! ed->followClockOn()); commands.commandStatusChanged(); return true;
                case cmdCrt:           ed->setCrt (! ed->crtOn()); commands.commandStatusChanged(); return true;
                case cmdScopes:        ed->setScopes (! ed->scopesOn()); commands.commandStatusChanged(); return true;
                case cmdPalette:       ed->showPalette(); return true;
                case cmdLane:          ed->setLane (! ed->laneOn()); commands.commandStatusChanged(); return true;
                case cmdPads:          ed->setPads (! ed->padsOn()); commands.commandStatusChanged(); return true;
                case cmdSharedFolder:  ed->chooseSharedFolder(); return true;
                case cmdOpenShared:    ed->openShared(); return true;
                case cmdSaveShared:    ed->saveToShared(); return true;
                case cmdDiagnostics:   ed->saveDiagnostics(); return true;
                case cmdLogFolder:     prv::Diagnostics::get().logFile().revealToUser(); return true;
                case cmdSongNotes:     ed->openNotes (false); return true;
                case cmdFeedbackNotes: ed->openNotes (true); return true;
                case cmdAutosave:      ed->setAutosaveOn (! ed->autosaveOn()); commands.commandStatusChanged(); return true;
                case cmdGrid:          ed->chooseGrid(); return true;
                case cmdAddTrack:      ed->getPattern().setTrackCount (ed->paulaProcessor().song.numTracks + 1); return true;
                case cmdRemoveTrack:   ed->getPattern().setTrackCount (ed->paulaProcessor().song.numTracks - 1); return true;
                case cmdFollowInstr:   ed->setFollowInstrument (! prv::ui::PatternEditor::followInstrument()); commands.commandStatusChanged(); return true;
                default: break;
            }
        }
        if (info.commandID == cmdFollowOutput && follower != nullptr)
        {
            const bool on = ! follower->enabled;
            appProperties.getUserSettings()->setValue ("followMacOutput", on);
            follower->setEnabled (on);
            if (auto* ed = editor()) ed->setStatus (on ? "FOLLOW SYSTEM OUTPUT ON" : "FOLLOW SYSTEM OUTPUT OFF - STAYING ON " + outputSystem->currentOutput().toUpperCase());
            commands.commandStatusChanged();
            return true;
        }
        return JUCEApplication::perform (info);
    }

private:
    // the menu bar and its menus in a large, clear font (a PC: the menus are in the window)
    struct MenuLook final : public juce::LookAndFeel_V4
    {
        MenuLook()
        {
            setColour (juce::PopupMenu::backgroundColourId, juce::Colours::white);
            setColour (juce::PopupMenu::textColourId, juce::Colours::black);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff1a1a1a));
            setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        }
        juce::Font getMenuBarFont (juce::MenuBarComponent&, int, const juce::String&) override { return juce::Font (juce::FontOptions (20.0f, juce::Font::bold)); }
        juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (20.0f)); }
        void drawMenuBarBackground (juce::Graphics& g, int w, int h, bool, juce::MenuBarComponent&) override
        {
            g.fillAll (juce::Colours::white);
            g.setColour (juce::Colours::black);
            g.fillRect (0, h - 1, w, 1);
        }
        void drawMenuBarItem (juce::Graphics& g, int w, int h, int, const juce::String& text, bool over, bool open, bool, juce::MenuBarComponent& bar) override
        {
            if (over || open) { g.fillAll (juce::Colour (0xff1a1a1a)); g.setColour (juce::Colours::white); }
            else g.setColour (juce::Colours::black);
            g.setFont (getMenuBarFont (bar, 0, text));
            g.drawFittedText (text, 0, 0, w, h, juce::Justification::centred, 1);
        }
    };
    MenuLook menuLook;
    juce::ApplicationProperties appProperties;
    std::unique_ptr<juce::StandalonePluginHolder> holder;
    std::unique_ptr<MainWindow> window;
    juce::ApplicationCommandManager commands;
    std::unique_ptr<AppOutputSystem> outputSystem;
    std::unique_ptr<prv::OutputFollower> follower;

    PaulaEditor* editor() const
    {
        return window != nullptr ? dynamic_cast<PaulaEditor*> (window->getContentComponent()) : nullptr;
    }
    // the device changed (the settings window, a device going away...)
    juce::String describeAudio() const
    {
        if (holder == nullptr) return {};
        auto& dm = holder->deviceManager;
        auto* dev = dm.getCurrentAudioDevice();
        if (dev == nullptr) return "NO AUDIO DEVICE OPEN";
        const double rate = dev->getCurrentSampleRate();
        const int block = dev->getCurrentBufferSizeSamples();
        return dev->getTypeName() + ": " + dev->getName() + ", " + juce::String (rate, 0) + " Hz, buffer " + juce::String (block)
               + " samples (" + juce::String (rate > 0 ? block * 1000.0 / rate : 0.0, 1) + " ms), output latency " + juce::String (dev->getOutputLatencyInSamples())
               + ", " + juce::String (dev->getActiveOutputChannels().countNumberOfSetBits()) + " outputs, " + juce::String (dev->getActiveInputChannels().countNumberOfSetBits()) + " inputs";
    }

    // (Production Workflow item 55, VDC) the device's own delay for the play line: its output latency + one buffer (the block rendered
    // now is heard after the one playing). Display only; native validation: the device's figure against a loopback capture
    void publishDeviceLatency()
    {
        auto* proc = holder != nullptr ? dynamic_cast<PaulaProcessor*> (holder->processor.get()) : nullptr;
        if (proc == nullptr) return;
        auto* dev = holder->deviceManager.getCurrentAudioDevice();
        proc->deviceOutLatency.store (dev != nullptr ? std::max (0, dev->getOutputLatencyInSamples()) + std::max (0, dev->getCurrentBufferSizeSamples()) : 0,
                                      std::memory_order_relaxed);
        proc->deviceReportedLatency.store (dev != nullptr ? std::max (0, dev->getOutputLatencyInSamples()) : 0, std::memory_order_relaxed);   // (D16 DIAGNOSTIC)
        proc->deviceBuffer.store (dev != nullptr ? std::max (0, dev->getCurrentBufferSizeSamples()) : 0, std::memory_order_relaxed);
        proc->deviceInLatency.store (dev != nullptr ? std::max (0, dev->getInputLatencyInSamples()) : 0, std::memory_order_relaxed);   // (D16 DIAGNOSTIC)
    }

    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        publishDeviceLatency();
        prv::Diagnostics::get().log ("AUDIO DEVICE CHANGED: " + describeAudio());
        if (follower == nullptr) return;
        follower->deviceChanged();
        juce::MessageManager::callAsync ([this] { if (follower != nullptr) follower->check(); });
    }
    // the system can switch its output at any time: look twice a second (a cheap query)
    void timerCallback() override
    {
        publishDeviceLatency();   // (item 55: a cheap query, twice a second)
        if (follower != nullptr) follower->check();
        // the window's title: the app's name only (Production Workflow item 26, owner 20 Dec 2026 - PG-035): the song and the
        // block no longer in the window's title bar. The song's name, and whether it is saved, stay on the main bar's song box
        // (where the song is named); before, this read "Twisted Tracker - <song> * [BLOCK nnn: NAME]"
        if (window != nullptr && window->getName() != "Twisted Tracker") window->setName ("Twisted Tracker");
    }

    void toggleFullScreen()
    {
        if (window == nullptr) return;
       #if JUCE_MAC
        if (auto* peer = window->getPeer()) { prvToggleNativeFullScreen (peer->getNativeHandle()); return; }
       #endif
        window->setFullScreen (! window->isFullScreen());
    }

    // An old setup could have only one output channel switched on, which puts
    // everything in one ear. Make sure the first two outputs are active unless
    // the user has picked a different pair.
    void ensureStereoOutputs()
    {
        auto& dm = holder->deviceManager;
        auto* dev = dm.getCurrentAudioDevice();
        if (dev == nullptr) return;
        auto setup = dm.getAudioDeviceSetup();
        bool change = false;
        const int outs = dev->getOutputChannelNames().size(), ins = dev->getInputChannelNames().size();
        if (outs >= 2 && setup.outputChannels.countNumberOfSetBits() < 2)
        {
            setup.useDefaultOutputChannels = false;
            setup.outputChannels.clear();
            setup.outputChannels.setRange (0, 2, true);
            change = true;
        }
        // CV out (an ES-9): with more than 2 outputs, all of them on (up to 16), in order, so
        // "output 5" in the app is the interface's output 5; the same for its inputs (AUTO-TUNE)
        if (outs > 2)
        {
            const int want = std::min (outs, prv::kCvOutputs);
            if (setup.outputChannels.countNumberOfSetBits() != want || setup.outputChannels.findNextSetBit (0) != 0)
            {
                setup.useDefaultOutputChannels = false;
                setup.outputChannels.clear();
                setup.outputChannels.setRange (0, want, true);
                change = true;
            }
        }
        if (ins > 2)
        {
            const int want = std::min (ins, prv::kCvOutputs);
            if (setup.inputChannels.countNumberOfSetBits() != want || setup.inputChannels.findNextSetBit (0) != 0)
            {
                setup.useDefaultInputChannels = false;
                setup.inputChannels.clear();
                setup.inputChannels.setRange (0, want, true);
                change = true;
            }
        }
        if (change)
        {
            dm.setAudioDeviceSetup (setup, true);
            holder->saveAudioDeviceState();
        }
    }
};
} // namespace

juce::JUCEApplicationBase* juce_CreateApplication();
juce::JUCEApplicationBase* juce_CreateApplication() { return new PaulaApp(); }

#endif
