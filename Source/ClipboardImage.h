// Twisted Tracker - (Production Workflow item 45) an image on the system clipboard (a screenshot copied), as PNG bytes: the Mac
// (Source/mac/ClipboardImage.mm: NSPasteboard), Windows (Source/ClipboardImage.cpp: the "PNG" format, else a 24 / 32-bit DIB). Elsewhere
// nothing (JUCE's clipboard holds text only). Message thread.
#pragma once

#include <vector>

namespace prv
{
// (plain bytes, no JUCE types: the Mac's version is Objective-C++ and keeps JUCE's headers out of it)
std::vector<unsigned char> clipboardImagePng();   // empty: no image there (or this computer's clipboard can't give one)
bool clipboardImageSupported();          // false where clipboardImagePng() can never return one (the page says so)
}
