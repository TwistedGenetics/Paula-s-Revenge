// Paula's Revenge - (PW.9 s5) POLAR's colour schemes as files: one palette, one .json, in the app's own folder; read, written, renamed, deleted.
// A palette is only ever taken whole: a file that isn't one, or has a role missing or a colour that isn't a colour, is refused with the reason,
// and the scheme in use stays as it is.
#pragma once
#include "PolarScheme.h"

namespace prv::ui::schemefile
{
juce::File folder();                                                        // (made when the first scheme is saved)
juce::String write (const scheme::Scheme&);                                 // the palette's text
bool read (const juce::String& text, scheme::Scheme& out, juce::String& error);   // out is touched only on success
juce::StringArray saved();                                                  // the names, A-Z
bool load (const juce::String& name, scheme::Scheme& out, juce::String& error);
bool save (const scheme::Scheme&, juce::String& error);                     // (whole or not at all)
bool rename (const juce::String& from, const juce::String& to, juce::String& error);
bool remove (const juce::String& name);
juce::String freeName (const juce::String& wanted);                         // "NAME", "NAME 2" ...
juce::String chosen();  void choose (const juce::String& name);             // the one the app opens with ("" Original POLAR)
scheme::Scheme atStart (juce::String& said);                                // that one; Original POLAR and why, if it can't be read
} // namespace prv::ui::schemefile
