// Twisted Tracker - (Production Workflow item 45) an image on the clipboard (the Mac): whatever image the pasteboard holds, as PNG
#import <Cocoa/Cocoa.h>
#include "../ClipboardImage.h"

namespace prv
{
std::vector<unsigned char> clipboardImagePng()
{
    std::vector<unsigned char> out;
    @autoreleasepool
    {
        NSPasteboard* pb = [NSPasteboard generalPasteboard];
        if (! [NSImage canInitWithPasteboard: pb]) return out;
        NSImage* image = [[NSImage alloc] initWithPasteboard: pb];
        if (image == nil) return out;
        NSData* tiff = [image TIFFRepresentation];
        NSBitmapImageRep* rep = tiff != nil ? [NSBitmapImageRep imageRepWithData: tiff] : nil;
        NSData* png = rep != nil ? [rep representationUsingType: NSBitmapImageFileTypePNG properties: @{}] : nil;
        if (png != nil) { const auto* b = static_cast<const unsigned char*> ([png bytes]); out.assign (b, b + [png length]); }
       #if ! __has_feature(objc_arc)
        [image release];
       #endif
    }
    return out;
}

bool clipboardImageSupported() { return true; }
}
