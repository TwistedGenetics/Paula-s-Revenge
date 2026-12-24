// Twisted Tracker - (Production Workflow item 45) an image on the clipboard: Windows and Linux here (the Mac's: Source/mac/ClipboardImage.mm)
#include <JuceHeader.h>
#include "ClipboardImage.h"
#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

#if ! JUCE_MAC
namespace prv
{
#if JUCE_WINDOWS
namespace
{
    // a packed DIB (BITMAPINFOHEADER, then any masks, then the rows - bottom-up unless the height is negative), 24 or 32 bits a pixel
    juce::Image fromDib (const uint8_t* p, size_t n)
    {
        if (n < sizeof (BITMAPINFOHEADER)) return {};
        BITMAPINFOHEADER h;
        std::memcpy (&h, p, sizeof (h));
        const int w = h.biWidth, rows = std::abs (h.biHeight), bpp = h.biBitCount;
        if (w <= 0 || rows <= 0 || w > 12000 || rows > 12000 || (bpp != 24 && bpp != 32)) return {};
        if (h.biCompression != BI_RGB && h.biCompression != BI_BITFIELDS) return {};
        size_t off = h.biSize + (h.biCompression == BI_BITFIELDS && h.biSize == sizeof (BITMAPINFOHEADER) ? 12 : 0) + (size_t) h.biClrUsed * 4;
        const size_t stride = ((size_t) w * (size_t) bpp / 8 + 3) & ~(size_t) 3;
        if (off + stride * (size_t) rows > n) return {};
        juce::Image img (juce::Image::ARGB, w, rows, false);
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        bool anyAlpha = false;
        for (int y = 0; y < rows && bpp == 32; ++y)
            for (int x = 0; x < w; ++x) anyAlpha = anyAlpha || p[off + (size_t) y * stride + (size_t) x * 4 + 3] != 0;
        for (int y = 0; y < rows; ++y)
        {
            const uint8_t* src = p + off + (size_t) (h.biHeight > 0 ? rows - 1 - y : y) * stride;
            for (int x = 0; x < w; ++x)
            {
                const uint8_t* px = src + (size_t) x * (size_t) (bpp / 8);
                const uint8_t a = bpp == 32 && anyAlpha ? px[3] : 255;
                bd.setPixelColour (x, y, juce::Colour (px[2], px[1], px[0], a));
            }
        }
        return img;
    }
}

std::vector<unsigned char> clipboardImagePng()
{
    juce::MemoryBlock out;
    if (! OpenClipboard (nullptr)) return {};
    const UINT pngFormat = RegisterClipboardFormatW (L"PNG");
    if (HANDLE hp = GetClipboardData (pngFormat))
    {
        if (const void* d = GlobalLock (hp)) { out.append (d, GlobalSize (hp)); GlobalUnlock (hp); }
    }
    if (out.isEmpty())
        if (HANDLE hd = GetClipboardData (CF_DIB))
            if (const auto* d = static_cast<const uint8_t*> (GlobalLock (hd)))
            {
                const auto img = fromDib (d, GlobalSize (hd));
                GlobalUnlock (hd);
                if (img.isValid()) { juce::MemoryOutputStream mo (out, false); juce::PNGImageFormat().writeImageToStream (img, mo); }
            }
    CloseClipboard();
    const auto* b = static_cast<const unsigned char*> (out.getData());
    return std::vector<unsigned char> (b, b + out.getSize());
}

bool clipboardImageSupported() { return true; }
#else
std::vector<unsigned char> clipboardImagePng() { return {}; }
bool clipboardImageSupported() { return false; }
#endif
}
#endif
