// Paula's Revenge - (PW-WP3, D5, R04) the installer of the version that is running, kept for archives. The user gives the file once; it is
// VERIFIED only when the whole app inside it - every file, link and name - is the app that is running. Anything else can be kept too, and
// says NOT VERIFIED wherever it is named. Nothing is ever downloaded, and nothing in an installer is ever run.
#pragma once

#include "FileSafe.h"

namespace prv
{
struct Installer
{
    juce::File file;                              // the app's own copy
    juce::String folder;                          // where in the store: a new one for each file kept, so a new one never touches the last
    juce::String name, sha256, version, commit, platform, architecture;
    juce::String signing;                         // what the system says about its signature ("" = nothing known)
    juce::String how;                             // what was compared, in words
    bool verified = false;
    juce::int64 bytes = 0;
    bool valid() const { return file != juce::File() && sha256.isNotEmpty(); }
    juce::var toJson() const;
};
juce::String appVersion();                        // "1.01.0-beta.3.1-pw.6"
juce::String appCommit();
juce::String appPlatform();                       // "macOS", "Windows", "Linux"
juce::String appArchitecture();

juce::File& installerStore();                     // Application Support/Paula's Revenge/Installers (tests point it elsewhere)
juce::File runningApp();                          // the .app (or the program's folder)
Installer storedInstaller (bool checkFile = false);   // the one kept for the version that is running
// looks inside, compares, keeps a checked copy. false: it couldn't be read or kept. An installer that isn't this app is kept only if
// `evenUnverified`, and `out.how` says why it isn't verified
bool addInstaller (const juce::File&, bool evenUnverified, Installer& out, juce::String& why, const StopFn& stop = {});
// (its parts, for the tests) every file under two folders, links and executable bits included, the same? how: how many, or the first difference
// a tool of the system: what it said counts only when it started, ended by itself and answered 0
struct ToolRun { bool started = false, finished = false; int exitCode = -1; juce::String output; bool good() const { return started && finished && exitCode == 0; } };
ToolRun runTool (const juce::StringArray& command, int ms);
std::function<ToolRun (const juce::StringArray& command, int ms)>& installerTools();   // (tests play hdiutil and codesign here)
bool signatureOf (const juce::File& app, juce::String& said);   // the Mac: codesign's own answer, never guessed
bool sameTree (const juce::File& a, const juce::File& b, juce::String& how, const StopFn& stop = {});
} // namespace prv
