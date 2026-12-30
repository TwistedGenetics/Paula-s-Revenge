# choppage in Paula's Revenge

Copied from TwistedGenetics/Choppage: `choppage-core` (src, include, third_party/velociloops - public domain)
and `choppage-desktop/Source` (as `desktop/`, files renamed Choppage*.h/.cpp and UI/ → ChopUI/ so they can't
be mixed up with Paula's own). With `PRV_EMBED_CHOPPAGE` the processor is a `juce::AudioPluginInstance`, so
Paula hosts it like a plug-in (its own window, its state saved in the song) without a plug-in file.

## Changed here (PW.14, 30 Dec 2026; reviewed in principle by ChatGPT the same day)
In `Session.h` / `Session.cpp` only, about what is saved and loaded; no sound, slicing or pattern code:
- a break that isn't loaded (still loading, missing, unreadable) is saved as the song had it, word for word (`Slot::unread`);
- `relink()`: a missing break found again, with its own chops. The new path is in a save from that moment. A file that can't be read is not used, and the slot goes back to what it was;
- a file of the same name standing in for a missing one (`Slot::standsFor`) is never saved as the song's own until `acceptStandIn()`;
- a save while another break is loading over a slot no longer writes the new file's name with the last one's slices.
