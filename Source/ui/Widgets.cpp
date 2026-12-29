// Paula's Revenge - black & white bevelled widgets
#include "heritage/Heritage.h"
#include "Widgets.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"

namespace prv::ui
{
float Theme::px = 3.0f;
Theme::Skin Theme::skin;

namespace
{
    Theme::Palette chromePal, pagePal;
    juce::Colour C (juce::uint32 v) { return juce::Colour (v); }
}

juce::String Theme::skinName (SkinId id)
{
    switch (id)
    {
        case SkinId::Workbench:    return "WORKBENCH";
        case SkinId::Dark:         return "DARK";
        case SkinId::Kickstart:    return "KICKSTART 1.3";
        case SkinId::HighContrast: return "HIGH CONTRAST";
        case SkinId::Glass:        return "GLASS";
        case SkinId::Modern:       return "MODERN";
        case SkinId::Studio:       return "STUDIO";
        case SkinId::Neon:         return "NEON";
        case SkinId::Hardware:     return "HARDWARE";
        case SkinId::Prism:        return "PRISM";
        case SkinId::BlueWave:     return "BLUEWAVE";
        case SkinId::Paper:        return "PAPER";
        case SkinId::Violet:       return "VIOLET";
        case SkinId::Ember:        return "EMBER";
        case SkinId::Forest:       return "FOREST";
        case SkinId::Prism2:       return "PRISM II";
        case SkinId::Aurora:       return "AURORA";
        case SkinId::Boombox:      return "BOOMBOX";
        case SkinId::DarkII:       return "DARK II";
        case SkinId::GlassII:      return "GLASS II";
        case SkinId::DarkIII:      return "DARK III";
        case SkinId::Mutator:      return "MUTATOR";
        case SkinId::Polar:        return "POLAR";
        case SkinId::MutatorHeritage: return "MUTATOR HERITAGE";
        case SkinId::PolarHeritage:   return "POLAR HERITAGE";
        default:                   return {};
    }
}

void Theme::setSkin (bool dark) { setSkinId (dark ? SkinId::Dark : SkinId::Workbench); }

void Theme::setSkinId (SkinId shownId)
{
    // (Beta 2) the HERITAGE skins are their host's window exactly: build the host, then mark the presentation
    shownId = (SkinId) allowedSkin ((int) shownId);
    scheme::active = shownId == SkinId::Polar && ! scheme::current().original();   // (PW.9: a colour scheme is POLAR's only)
    const SkinId id = hostOf (shownId);
    Skin k;
    k.id = id;
    k.dark = skinIsDark ((int) id);
    const bool smoothSkin = (int) id >= (int) SkinId::Studio;   // (STUDIO and every skin after it)
    k.style = id == SkinId::Glass ? Style::Glass : (id == SkinId::Modern || smoothSkin) ? Style::Flat : Style::Bevel;
    k.smoothType = smoothSkin;
    k.sans = (id == SkinId::Neon || id == SkinId::Ember || id == SkinId::Boombox) ? PixelFont::SpaceGrotesk
           : id == SkinId::Mutator ? PixelFont::Montserrat
           : (id == SkinId::Hardware || id == SkinId::Forest || id == SkinId::Polar) ? PixelFont::BarlowCondensed
           : (id == SkinId::Prism || id == SkinId::Prism2 || id == SkinId::Violet) ? PixelFont::Nunito : PixelFont::Inter;
    k.round = id == SkinId::Aurora ? 6.0f   // (pills: corners as round as the button is tall)
            : id == SkinId::Mutator ? 2.0f : id == SkinId::Polar ? 0.8f
            : id == SkinId::GlassII ? 1.8f : (id == SkinId::DarkII || id == SkinId::DarkIII) ? 1.2f
            : (id == SkinId::Neon || id == SkinId::Violet || id == SkinId::Boombox) ? 2.0f : (id == SkinId::Prism || id == SkinId::Prism2) ? 1.6f
            : (id == SkinId::BlueWave || id == SkinId::Paper) ? 1.2f : (id == SkinId::Hardware || id == SkinId::Forest) ? 0.8f : 0.6f;
    k.gradient = id == SkinId::Neon || id == SkinId::BlueWave || id == SkinId::Forest || id == SkinId::Aurora || id == SkinId::Boombox
              || id == SkinId::DarkII || id == SkinId::GlassII || id == SkinId::DarkIII;
    k.glow = id == SkinId::Neon || id == SkinId::Violet || id == SkinId::GlassII;
    k.gloss = id == SkinId::GlassII;
    k.leds = id == SkinId::Hardware;
    k.noteBars = id == SkinId::Prism;
    k.colourNotes = id == SkinId::Prism2 || id == SkinId::Boombox;
    k.wash = id == SkinId::Aurora || id == SkinId::Boombox || id == SkinId::DarkII || id == SkinId::GlassII || id == SkinId::Polar;
    k.colourNotes = k.colourNotes || id == SkinId::Mutator || id == SkinId::Polar;
    k.knobStyle = id == SkinId::Mutator ? 1 : id == SkinId::Polar ? 2 : 0;
    k.ledTitles = id == SkinId::Mutator;
    k.emboss = k.angledRail = k.edgeGlow = id == SkinId::Polar;
    //                  paper         panel         light         shadow        ink           pressed       faint         hover         edge          pressedInk
    const Palette workbench { C (0xffffffff), C (0xffe6e6e6), C (0xffffffff), C (0xff7a7a7a), C (0xff000000), C (0xffa9bcd9), C (0xff7c7c7c), C (0xffffffff), C (0xff000000), C (0xff000000) };
    // dark blue-black like the dark skin's pattern, cream text: high contrast, nothing white
    const Palette darkPage  { C (0xff0b0f17), C (0xff161c28), C (0xff3c465c), C (0xff020304), C (0xfff4ecd6), C (0xff33415e), C (0xff7d8597), C (0xff222a3a), C (0xff6a7590), C (0xfff4ecd6) };
    // Workbench 1.3's blue, white, black and orange (orange with black on it: chosen, as it was)
    const Palette kick      { C (0xff0055aa), C (0xff0055aa), C (0xffffffff), C (0xff000822), C (0xffffffff), C (0xffff8800), C (0xffa8c8ee), C (0xff1666bb), C (0xff000822), C (0xff000822) };
    // pure black and white; chosen = yellow with black on it
    const Palette hc        { C (0xff000000), C (0xff000000), C (0xffffffff), C (0xff8a8a8a), C (0xffffffff), C (0xffffe000), C (0xffc8c8c8), C (0xff262626), C (0xffffffff), C (0xff000000) };
    // GLASS: deep blue panes with a gloss; pressed glows cyan
    const Palette glass     { C (0xff0c1626), C (0xff1a2b45), C (0xff9cc4f0), C (0xff03070e), C (0xffeaf4ff), C (0xff1f7fc8), C (0xff8aa0bf), C (0xff26406a), C (0xff4f74a8), C (0xffffffff) };
    // MODERN: white and soft grey, thin borders, blue for chosen
    const Palette modern    { C (0xffffffff), C (0xfff2f4f8), C (0xffffffff), C (0xffc9ced8), C (0xff1b2130), C (0xff2f66f0), C (0xff7e8799), C (0xffe6ebf3), C (0xffb8bfcc), C (0xffffffff) };
    // STUDIO: flat greys like a modern DAW, orange for chosen (dark text on it), smooth type
    const Palette studio    { C (0xff0f0f10), C (0xff19191b), C (0xff28282b), C (0xff050505), C (0xffededed), C (0xffffa53d), C (0xffa3a3a3), C (0xff333337), C (0xff070707), C (0xff141414) };
    // NEON: deep navy, rounded, lit from above; chosen glows cyan
    const Palette neon      { C (0xff0a0f1e), C (0xff131b33), C (0xff1e2a4c), C (0xff04070f), C (0xffeaf6ff), C (0xff35d6ff), C (0xff93a7cc), C (0xff2a3a68), C (0xff2c3d6b), C (0xff03131d) };
    // HARDWARE: matte black and rubber grey; chosen lights an LED (the face stays)
    const Palette hardware  { C (0xff0d0d0d), C (0xff181818), C (0xff2a2a2a), C (0xff000000), C (0xfff2ede4), C (0xff5c2216), C (0xffa39d93), C (0xff343434), C (0xff050505), C (0xfff2ede4) };
    // PRISM: slate, soft and rounded; chosen is cyan with dark text
    const Palette prism     { C (0xff0e0f12), C (0xff17181c), C (0xff24262c), C (0xff060708), C (0xffeef0f4), C (0xff3fd6f0), C (0xffaab0bd), C (0xff2f323a), C (0xff0a0b0d), C (0xff14161a) };
    // BLUEWAVE: a wavetable synth's charcoal and slate, bright blue for chosen, orange for modulation
    const Palette bluewave  { C (0xff1b1f24), C (0xff262b33), C (0xff343b46), C (0xff0c0e11), C (0xffe6edf5), C (0xff3fa9f5), C (0xff8c97a6), C (0xff3e4654), C (0xff11141a), C (0xff07131e) };
    // PAPER: light and clean - white panes on soft grey, blue for chosen (white text on it)
    const Palette paperPal  { C (0xfff2f4f7), C (0xffffffff), C (0xffe6eaf0), C (0xffc3c8d1), C (0xff16191f), C (0xff1d4ed8), C (0xff5f6876), C (0xffd9e0ea), C (0xffcfd5de), C (0xffffffff) };
    // VIOLET: dark purple, rounded; chosen glows lilac
    const Palette violet    { C (0xff15121d), C (0xff201b2b), C (0xff2e2740), C (0xff08060c), C (0xfff1ecff), C (0xffa87bff), C (0xff9a90b5), C (0xff3a3152), C (0xff2a2338), C (0xff120c1f) };
    // EMBER: warm charcoal, orange for chosen
    const Palette ember     { C (0xff1c1a18), C (0xff282522), C (0xff37332f), C (0xff0b0a09), C (0xfff3ece4), C (0xffff8a2b), C (0xffa39a90), C (0xff443f3a), C (0xff12100f), C (0xff1a0f05) };
    // FOREST: deep green, lime for chosen
    const Palette forest    { C (0xff111813), C (0xff1a231d), C (0xff263229), C (0xff060907), C (0xffe6f5e9), C (0xff7ee06a), C (0xff8aa391), C (0xff304036), C (0xff0d130f), C (0xff0b1a08) };
    // AURORA: near black, smoky grey panes, pastel mint for chosen (dark text on it)
    const Palette aurora    { C (0xff0f0e14), C (0xff25242c), C (0xff34333d), C (0xff050508), C (0xfff4f2f8), C (0xff7dfc9b), C (0xffa19fb0), C (0xff42414d), C (0xff3a3944), C (0xff0d1a10) };
    // BOOMBOX: an 80s boombox - slate violet panels with a silver rim, hot pink for chosen (dark text on it)
    const Palette boombox   { C (0xff121119), C (0xff1d1c28), C (0xff2e2c3e), C (0xff07070b), C (0xfff4f2fa), C (0xffff4f93), C (0xffaaa7c0), C (0xff3a384e), C (0xff4a4862), C (0xff1a0a14) };
    // DARK II: DARK's cream on blue-black, made modern - smooth type, rounded, lit from above, a soft blue glow behind
    const Palette darkII    { C (0xff0a0e16), C (0xff131a26), C (0xff222c3e), C (0xff020304), C (0xfff4ecd6), C (0xff3b6fd0), C (0xff8a93a6), C (0xff2b3750), C (0xff2a3448), C (0xfff4ecd6) };
    // DARK III: DARK exactly - Workbench's light grey panels and keys round the cream-on-blue-black pattern and
    // pages - made modern: smooth type, rounded keys lit from above, soft grey edges instead of Amiga bevels
    const Palette darkIII   { C (0xffffffff), C (0xffe6e6e6), C (0xfffafafa), C (0xff9a9a9a), C (0xff000000), C (0xffa9bcd9), C (0xff6c6c6c), C (0xfff4f4f4), C (0xffb4b4b4), C (0xff000000) };
    // GLASS II: GLASS made modern - deep blue glass, smooth type, glossy rounded keys that glow when on
    const Palette glassII   { C (0xff060d1a), C (0xff0f1d33), C (0xff1c3352), C (0xff02060c), C (0xffeaf4ff), C (0xff1f8fe0), C (0xff8aa6c8), C (0xff24426a), C (0xff3d6aa0), C (0xff03131f) };
    // MUTATOR: MUTATOR X's own colours - matte black plates and keys, navy screens, colour A green, colour B cyan
    const Palette mutator   { C (0xff0d0d0d), C (0xff151515), C (0xff1c1c1c), C (0xff000000), C (0xfff2f4f3), C (0xff1f3f28), C (0xff9fb0c0), C (0xff242424), C (0xff3a3a3a), C (0xffffffff) };
    // POLAR: gunmetal slate plates, embossed keys, a lit-blue key that's on (white on it)
    const Palette polar     { pc (0xff101721), pc (0xff151a22), pc (0xff2d3440), pc (0xff0b0e13), pc (0xffdce4ee), pc (0xff1a64b8), pc (0xff9aa6b7), pc (0xff343b48), pc (0xff0b0e13), pc (0xffffffff) };
    switch (id)
    {
        case SkinId::Mutator:
            chromePal = mutator; pagePal = mutator;
            k.bg = C (0xff081120); k.text = C (0xfff2f4f3); k.dim = C (0xff5d6b7c); k.stripe = C (0xff0c182b);
            k.band = C (0xff1b3231); k.cursor = C (0xff2f6b45); k.cursorEdge = C (0xff7ee08a); k.rule = C (0xff16243a);
            k.hot = C (0xffff6f61); k.specBar = C (0xff7ee08a);
            k.accentSel = C (0xff7ee08a); k.accentMod = C (0xff3fd0d8); k.accentRec = C (0xffff6f61);
            k.amber = C (0xffffb23f); k.slot = C (0xff1d2c40); k.bezel = C (0xff0b0b0b); k.accentB = C (0xff3fd0d8);
            k.disabledInk = C (0xff5a6470); k.well = C (0xff081120); k.wellTop = C (0xff0e1a2c);
            break;
        case SkinId::Polar:
            chromePal = polar; pagePal = polar;
            k.bg = scheme::as (scheme::Grid, 0xff101721); k.text = pc (0xffdce6ee); k.dim = scheme::as (scheme::RowNum, 0xff6f8ba0); k.stripe = scheme::as (scheme::Beat, 0xff18212b);
            k.band = pc (0xff1d2833); k.cursor = pc (0xff174052); k.cursorEdge = scheme::as (scheme::Accent, 0xff34c2ed); k.rule = pc (0xff263442);   // (PW.7: the approved design's)
            k.hot = pc (0xffff5971); k.specBar = pc (0xff2fc8ff);
            k.accentSel = pc (0xff2fc8ff); k.accentMod = pc (0xffb08dff); k.accentRec = pc (0xffff5c7a);
            k.washA = pc (0xff1a2029); k.washB = pc (0xff1a2029);
            k.amber = pc (0xffffbf4a); k.slot = pc (0xff0e1117); k.bezel = pc (0xff0b0e13); k.accentB = pc (0xff9fe9ff);
            k.disabledInk = pc (0xff5b6574); k.well = pc (0xff171b23); k.wellTop = pc (0xff191d25);
            break;
        case SkinId::DarkII:
            chromePal = darkII; pagePal = darkII;
            k.bg = C (0xff0d121b); k.text = C (0xfff4ecd6); k.dim = C (0xff566074); k.stripe = C (0xff121824);
            k.band = C (0xff26324a); k.cursor = C (0xff334a72); k.cursorEdge = C (0xfff4ecd6); k.rule = C (0xff26304a);
            k.hot = C (0xffff5a4a); k.specBar = C (0xfff4ecd6);
            k.accentSel = C (0xff6aa4ff); k.accentMod = C (0xffffa030); k.accentRec = C (0xffff4a3a);
            k.washA = C (0xff16223c); k.washB = C (0xff0f1a30);
            break;
        case SkinId::DarkIII:
            // (DARK's own colours: the light chrome, the dark pages and pattern)
            chromePal = darkIII; pagePal = darkPage;
            k.bg = C (0xff141a24); k.text = C (0xfff4ecd6); k.dim = C (0xff566074); k.stripe = C (0xff1c2432);
            k.band = C (0xff334058); k.cursor = C (0xff5a6a88); k.cursorEdge = C (0xfff4ecd6); k.rule = C (0xff3a4458);
            k.hot = C (0xffff5a4a); k.specBar = C (0xfff4ecd6);
            k.accentSel = C (0xff6aa4ff); k.accentMod = C (0xffffa030); k.accentRec = C (0xffff4a3a);
            break;
        case SkinId::GlassII:
            chromePal = glassII; pagePal = glassII;
            k.bg = C (0xff050b16); k.text = C (0xffdcecff); k.dim = C (0xff4f6788); k.stripe = C (0xff0a1424);
            k.band = C (0xff17304f); k.cursor = C (0xff175a92); k.cursorEdge = C (0xff7fd4ff); k.rule = C (0xff1d3556);
            k.hot = C (0xffff5c74); k.specBar = C (0xff7fd4ff);
            k.accentSel = C (0xff4fd2ff); k.accentMod = C (0xffffb347); k.accentRec = C (0xffff5c74);
            k.washA = C (0xff0f2e5c); k.washB = C (0xff0a2446);
            break;
        case SkinId::Boombox:
            chromePal = boombox; pagePal = boombox;
            k.bg = C (0xff14131c); k.text = C (0xfff4f2fa); k.dim = C (0xff5a5772); k.stripe = C (0xff1a1924);
            k.band = C (0xff2e2c40); k.cursor = C (0xff5c2a52); k.cursorEdge = C (0xffff4f93); k.rule = C (0xff3a3950);
            k.hot = C (0xffff8a4c); k.specBar = C (0xffff4f93);
            k.accentSel = C (0xffff4f93); k.accentMod = C (0xffff9a4a); k.accentRec = C (0xffff3b3b);
            k.washA = C (0xff2e1a3e); k.washB = C (0xff18203a);
            break;
        case SkinId::Aurora:
            chromePal = aurora; pagePal = aurora;
            k.bg = C (0xff16151c); k.text = C (0xfff2f0f7); k.dim = C (0xff57556a); k.stripe = C (0xff1b1a22);
            k.band = C (0xff2e2c3a); k.cursor = C (0xff2f5a3a); k.cursorEdge = C (0xff7dfc9b); k.rule = C (0xff2c2b35);
            k.hot = C (0xffff8a80); k.specBar = C (0xff7dfc9b);
            k.accentSel = C (0xff7dfc9b); k.accentMod = C (0xfffff27a); k.accentRec = C (0xffff8a80);
            k.washA = C (0xff24102c); k.washB = C (0xff0c1428);
            break;
        case SkinId::BlueWave:
            chromePal = bluewave; pagePal = bluewave;
            k.bg = C (0xff14171b); k.text = C (0xffdbe6f2); k.dim = C (0xff4f5a68); k.stripe = C (0xff191d22);
            k.band = C (0xff2a3340); k.cursor = C (0xff16486b); k.cursorEdge = C (0xff3fa9f5); k.rule = C (0xff2c333d);
            k.hot = C (0xffff6b4a); k.specBar = C (0xff3fa9f5);
            k.accentSel = C (0xff3fa9f5); k.accentMod = C (0xfff5a623); k.accentRec = C (0xffff5468);
            break;
        case SkinId::Paper:
            chromePal = paperPal; pagePal = paperPal;
            k.bg = C (0xffffffff); k.text = C (0xff16191f); k.dim = C (0xff9aa3b0); k.stripe = C (0xfff3f5f8);
            k.band = C (0xffdbe5fb); k.cursor = C (0xffbcd0fa); k.cursorEdge = C (0xff1d4ed8); k.rule = C (0xffd5dae2);
            k.hot = C (0xffdc2626); k.specBar = C (0xff1d4ed8);
            k.accentSel = C (0xff1d4ed8); k.accentMod = C (0xffc2410c); k.accentRec = C (0xffdc2626);
            break;
        case SkinId::Violet:
            chromePal = violet; pagePal = violet;
            k.bg = C (0xff120f19); k.text = C (0xffece6ff); k.dim = C (0xff5b5175); k.stripe = C (0xff18141f);
            k.band = C (0xff2c2440); k.cursor = C (0xff46307a); k.cursorEdge = C (0xffa87bff); k.rule = C (0xff2c2540);
            k.hot = C (0xffff5fa2); k.specBar = C (0xffa87bff);
            k.accentSel = C (0xffa87bff); k.accentMod = C (0xff4fe0c0); k.accentRec = C (0xffff5f7e);
            break;
        case SkinId::Ember:
            chromePal = ember; pagePal = ember;
            k.bg = C (0xff171513); k.text = C (0xfff0e7dc); k.dim = C (0xff6d655c); k.stripe = C (0xff1d1b18);
            k.band = C (0xff3a332b); k.cursor = C (0xff6a3a14); k.cursorEdge = C (0xffff8a2b); k.rule = C (0xff36312c);
            k.hot = C (0xffff5a3c); k.specBar = C (0xffff8a2b);
            k.accentSel = C (0xffff8a2b); k.accentMod = C (0xffffd04a); k.accentRec = C (0xffff4d3d);
            break;
        case SkinId::Forest:
            chromePal = forest; pagePal = forest;
            k.bg = C (0xff0e140f); k.text = C (0xffdcf2df); k.dim = C (0xff4c6352); k.stripe = C (0xff131b15);
            k.band = C (0xff233328); k.cursor = C (0xff2e5a26); k.cursorEdge = C (0xff7ee06a); k.rule = C (0xff223026);
            k.hot = C (0xffff6b5a); k.specBar = C (0xff7ee06a);
            k.accentSel = C (0xff7ee06a); k.accentMod = C (0xffffcf4a); k.accentRec = C (0xffff5a5a);
            break;
        case SkinId::Neon:
            chromePal = neon; pagePal = neon;
            k.bg = C (0xff080d1a); k.text = C (0xffeaf6ff); k.dim = C (0xff56688f); k.stripe = C (0xff0e1527);
            k.band = C (0xff1b2748); k.cursor = C (0xff0f4660); k.cursorEdge = C (0xff35d6ff); k.rule = C (0xff26345e);
            k.hot = C (0xffff4fa3); k.specBar = C (0xff35d6ff);
            k.accentSel = C (0xff35d6ff); k.accentMod = C (0xffb48cff); k.accentRec = C (0xffff4f7a);
            break;
        case SkinId::Hardware:
            chromePal = hardware; pagePal = hardware;
            // the pattern is an amber display
            k.bg = C (0xff0a0908); k.text = C (0xffffb84d); k.dim = C (0xff7a6240); k.stripe = C (0xff131110);
            k.band = C (0xff2c2418); k.cursor = C (0xff5a2814); k.cursorEdge = C (0xffff5a36); k.rule = C (0xff2c2c2c);
            k.hot = C (0xffff5a36); k.specBar = C (0xffff5a36);
            k.accentSel = C (0xffff5a36); k.accentMod = C (0xffffb84d); k.accentRec = C (0xffff2d2d);
            break;
        case SkinId::Prism:
        case SkinId::Prism2:
            chromePal = prism; pagePal = prism;
            k.bg = C (0xff131418); k.text = C (0xffeef0f4); k.dim = C (0xff5c6270); k.stripe = C (0xff18191e);
            k.band = C (0xff2a2c34); k.cursor = C (0xff1d5560); k.cursorEdge = C (0xff3fd6f0); k.rule = C (0xff16171b);
            k.hot = C (0xffff5470); k.specBar = C (0xff3fd6f0);
            k.accentSel = C (0xff3fd6f0); k.accentMod = C (0xffa98bff); k.accentRec = C (0xffff5470);
            break;
        case SkinId::Studio:
            chromePal = studio; pagePal = studio;
            k.bg = C (0xff111112); k.text = C (0xffededed); k.dim = C (0xff666666); k.stripe = C (0xff17171a);
            k.band = C (0xff2c2c30); k.cursor = C (0xff6b4a22); k.cursorEdge = C (0xffffa53d); k.rule = C (0xff2a2a2d);
            k.hot = C (0xffff5a4a); k.specBar = C (0xffffa53d);
            k.accentSel = C (0xffffa53d); k.accentMod = C (0xff5ec8ff); k.accentRec = C (0xffff4d4d);
            break;
        case SkinId::Glass:
            chromePal = glass; pagePal = glass;
            k.bg = C (0xff08111f); k.text = C (0xffdcecff); k.dim = C (0xff5c7496); k.stripe = C (0xff0e1a2d);
            k.band = C (0xff1d3558); k.cursor = C (0xff2a8fd8); k.cursorEdge = C (0xffeaf4ff); k.rule = C (0xff3a5a86);
            k.hot = C (0xffff5c74); k.specBar = C (0xff7fd4ff);
            k.accentSel = C (0xff4fd2ff); k.accentMod = C (0xffffb347); k.accentRec = C (0xffff5c74);
            break;
        case SkinId::Modern:
            chromePal = modern; pagePal = modern;
            k.bg = C (0xffffffff); k.text = C (0xff1b2130); k.dim = C (0xff9aa3b4); k.stripe = C (0xfff6f8fb);
            k.band = C (0xffdde6f7); k.cursor = C (0xffb9cdf7); k.cursorEdge = C (0xff1747c8); k.rule = C (0xffc9ced8);
            k.hot = C (0xffe11d48); k.specBar = C (0xff1747c8);
            k.accentSel = C (0xff1f5bff); k.accentMod = C (0xffe57a00); k.accentRec = C (0xffe11d48);
            break;
        case SkinId::Dark:
            chromePal = workbench; pagePal = darkPage;
            k.bg = C (0xff141a24); k.text = C (0xfff4ecd6); k.dim = C (0xff566074); k.stripe = C (0xff1c2432);
            k.band = C (0xff334058); k.cursor = C (0xff5a6a88); k.cursorEdge = C (0xfff4ecd6); k.rule = C (0xff3a4458);
            k.hot = C (0xffff5a4a); k.specBar = C (0xfff4ecd6);
            k.accentSel = C (0xff6aa4ff); k.accentMod = C (0xffffa030); k.accentRec = C (0xffff4a3a);
            break;
        case SkinId::Kickstart:
            chromePal = kick; pagePal = kick;
            k.bg = C (0xff0055aa); k.text = C (0xffffffff); k.dim = C (0xffa8c8ee); k.stripe = C (0xff004c99);
            k.band = C (0xff1f6bbf); k.cursor = C (0xffff8800); k.cursorEdge = C (0xffffffff); k.rule = C (0xffffffff);
            k.hot = C (0xffff8800); k.specBar = C (0xffffffff);
            k.accentSel = C (0xffffffff); k.accentMod = C (0xffff8800); k.accentRec = C (0xffff4a3a);
            break;
        case SkinId::HighContrast:
            chromePal = hc; pagePal = hc;
            k.bg = C (0xff000000); k.text = C (0xffffffff); k.dim = C (0xffb0b0b0); k.stripe = C (0xff141414);
            k.band = C (0xff3a3a3a); k.cursor = C (0xffffe000); k.cursorEdge = C (0xffffffff); k.rule = C (0xffffffff);
            k.hot = C (0xffff4040); k.specBar = C (0xffffffff);
            k.accentSel = C (0xffffe000); k.accentMod = C (0xffffa030); k.accentRec = C (0xffff4040);
            break;
        default:
            chromePal = workbench; pagePal = workbench;
            k.bg = C (0xffffffff); k.text = C (0xff000000); k.dim = C (0xff8c8c8c); k.stripe = C (0xffefefef);
            k.band = C (0xffc4c4c4); k.cursor = C (0xffb0b0b0); k.cursorEdge = C (0xff000000); k.rule = C (0xff000000);
            k.hot = C (0xffd01818); k.specBar = C (0xff000000);
            k.accentSel = C (0xff2f5fb0); k.accentMod = C (0xffd86a00); k.accentRec = C (0xffd01818);
            break;
    }
    if (id == SkinId::Workbench || id == SkinId::Modern || id == SkinId::Paper)
    {
        const juce::uint32 t[8] = { 0xff00869c, 0xff9c1f94, 0xffb85e00, 0xff2f8010, 0xff1f56c0, 0xffc0301f, 0xff7a6c00, 0xff0a8058 };
        for (int i = 0; i < 8; ++i) k.track[i] = C (t[i]);
    }
    else
    {
        const juce::uint32 t[8] = { 0xff3fd0e6, 0xffe864c8, 0xfff2b23a, 0xff8ad84a, 0xff6aa4ff, 0xffff8466, 0xffe6d84c, 0xff4ee0a6 };
        for (int i = 0; i < 8; ++i) k.track[i] = C (t[i]);
        if (id == SkinId::Kickstart) { k.track[4] = C (0xffc8e0ff); k.track[0] = C (0xff6af0ff); }   // (no blue on blue)
        if (id == SkinId::Aurora)
        {
            // pastels, as in the panes' highlights
            const juce::uint32 v[8] = { 0xff7dfc9b, 0xfffff27a, 0xffc9b3f5, 0xffffb38a, 0xff8fd3ff, 0xffff9fc8, 0xffb8f28a, 0xfff5d0a9 };
            for (int i = 0; i < 8; ++i) k.track[i] = C (v[i]);
        }
        if (id == SkinId::Boombox)
        {
            // the equaliser's bars: orange, pink, magenta, purple, lavender...
            const juce::uint32 v[8] = { 0xffff8a4c, 0xffff4f93, 0xffd65ae0, 0xffa07bff, 0xffc9c4ea, 0xffff6f6f, 0xff8fa0ff, 0xffffc06a };
            for (int i = 0; i < 8; ++i) k.track[i] = C (v[i]);
        }
        if (id == SkinId::Mutator)
        {
            // MUTATOR's theme colours (four lifted to read on the navy screen)
            const juce::uint32 v[8] = { 0xff7ee08a, 0xff3fd0d8, 0xffff8a3d, 0xffff5faa, 0xffffcd3c, 0xffad7bff, 0xffff4fe0, 0xff5b8cff };
            for (int i = 0; i < 8; ++i) k.track[i] = C (v[i]);
        }
        if (id == SkinId::Polar)
        {
            // cool and glowing: cyan, azure, teal, violet, ice, mint, pink, amber
            const juce::uint32 v[8] = { 0xff2fd0ff, 0xff6a9bff, 0xff35e3bd, 0xffb08dff, 0xff9fe9ff, 0xff46e08f, 0xffff6fb8, 0xffffc04a };
            for (int i = 0; i < 8; ++i) k.track[i] = scheme::track (i, v[i]);
        }
        if (id == SkinId::Prism || id == SkinId::Prism2)
        {
            const juce::uint32 v[8] = { 0xffff4fd8, 0xff3fd6f0, 0xffffd23f, 0xff7ee06a, 0xffff8a3d, 0xffa98bff, 0xffff5470, 0xff4ee0a6 };
            for (int i = 0; i < 8; ++i) k.track[i] = C (v[i]);
        }
    }
    for (int i = 8; i < 16; ++i) k.track[i] = k.track[i - 8];   // (tracks 9-16: the same colours as 1-8)
    if (scheme::active) for (int i = 8; i < 16; ++i) k.track[i] = scheme::track (i, k.track[i].getARGB());   // (PW.9: a scheme has sixteen)
    k.id = shownId;
    k.host = id;
    k.presentation = presentationOf (shownId);
    skin = k;
    PixelFont::polar = shownId == SkinId::Polar || shownId == SkinId::PolarHeritage;   // (PW.7: the approved type)
    PixelFont::smooth = k.smoothType;
    PixelFont::sans = k.sans;
    // the chrome colours everything else draws with
    paper = chromePal.paper; panel = chromePal.panel; light = chromePal.light; shadow = chromePal.shadow; ink = chromePal.ink;
    pressed = chromePal.pressed; faint = chromePal.faint;
    stripe = id == SkinId::Workbench || id == SkinId::Dark || id == SkinId::DarkIII ? C (0xffefefef) : k.stripe;
    band = id == SkinId::Workbench || id == SkinId::Dark || id == SkinId::DarkIII ? C (0xffc4c4c4) : k.band;
}

void Theme::bevel (juce::Graphics& g, juce::Rectangle<float> r, bool raised, float t) { bevel (g, r, raised, t, lightPalette()); }
void Theme::panelBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title) { panelBox (g, r, title, lightPalette()); }

const Theme::Palette& Theme::lightPalette() { if (chromePal.ink.isTransparent()) setSkinId (SkinId::Workbench); return chromePal; }
const Theme::Palette& Theme::darkPalette()  { if (pagePal.ink.isTransparent()) setSkinId (SkinId::Workbench); return pagePal; }

const Theme::PanelSkin* Theme::panelSkin (PanelLook l)
{
    static PanelSkin looks[(int) PanelLook::Count];
    static bool made = false;
    if (! made)
    {
        made = true;
        auto C = [] (juce::uint32 v) { return juce::Colour (v); };
        auto pal = [&] (juce::uint32 paper, juce::uint32 panel, juce::uint32 ink, juce::uint32 faint, juce::uint32 pressed, juce::uint32 pressedInk, juce::uint32 edge)
        {
            Palette p;
            p.paper = C (paper); p.panel = C (panel); p.ink = C (ink); p.faint = C (faint); p.pressed = C (pressed); p.pressedInk = C (pressedInk);
            p.edge = C (edge); p.light = C (panel).brighter (0.25f); p.shadow = C (panel).darker (0.6f); p.hover = C (ink).withAlpha (0.10f);
            return p;
        };
        auto stripes = [&] (PanelSkin& k, std::initializer_list<juce::uint32> v) { int i = 0; for (auto x : v) k.stripe[i++] = C (x); };
        {   // CREAM: an off-white early-80s mono - black legends, black knobs with orange pointers, black cheeks
            auto& k = looks[(int) PanelLook::Cream];
            k.pal = pal (0xfffbf7ee, 0xffe2dbca, 0xff141414, 0xff4a4740, 0xff1f6fb2, 0xffffffff, 0xff141414);
            k.face = C (0xffefe9dc); k.face2 = C (0xffe1d9c7); k.sides = 1; k.side = C (0xff2b2b2b); k.side2 = C (0xff3d3d3d);
            k.lcdBg = C (0xff121212); k.lcdInk = C (0xffff7a2a);
            k.knob = C (0xff161616); k.knobHi = C (0xff4a4a4a); k.knobPtr = C (0xffff6a1a); k.knobArc = C (0xff1f6fb2);
            stripes (k, { 0xff1f6fb2, 0xffd23b2f, 0xff2b8a4b, 0xffd18d1f, 0xff1f6fb2 });
        }
        {   // WALNUT: charcoal with wood end cheeks, cream legends, colour-coded sections
            auto& k = looks[(int) PanelLook::Walnut];
            k.pal = pal (0xff111214, 0xff2b2c30, 0xfff6f1e4, 0xffcfc8b6, 0xffe8b23a, 0xff111111, 0xff8f8a7e);
            k.face = C (0xff26272b); k.face2 = C (0xff1b1c1f); k.sides = 1; k.side = C (0xff5a3419); k.side2 = C (0xff8a5530);
            k.lcdBg = C (0xff0e1a10); k.lcdInk = C (0xff86f586);
            k.knob = C (0xff121214); k.knobHi = C (0xff5d5d62); k.knobPtr = C (0xfff6f1e4); k.knobArc = C (0xffe8b23a);
            stripes (k, { 0xffe2622c, 0xffe8b23a, 0xff3fa7d6, 0xff9ccc52, 0xffd94c74 });
        }
        {   // MEMBRANE: the mid-80s digital look - warm beige, flat printed switches, a green LCD
            auto& k = looks[(int) PanelLook::Membrane];
            k.pal = pal (0xfff3ecdc, 0xffcbc1ad, 0xff241f17, 0xff4f4535, 0xffc4432f, 0xffffffff, 0xff241f17);
            k.face = C (0xffd8cfbd); k.face2 = C (0xffc8bea9);
            k.lcdBg = C (0xffa9c48a); k.lcdInk = C (0xff1a2610);
            k.knob = C (0xff2a251e); k.knobHi = C (0xff5a5145); k.knobPtr = C (0xfff2ead8); k.knobArc = C (0xffc4432f);
            stripes (k, { 0xffc4432f, 0xff2f7d6d, 0xffb87a12, 0xff3d5a9e, 0xff7a3f7a });
        }
        {   // SAMPLER: an 80s rack sampler's light grey, blue lines, a green LCD, rack ears
            auto& k = looks[(int) PanelLook::Sampler];
            k.pal = pal (0xfff6f6f0, 0xffcdcdc4, 0xff14171b, 0xff3a4047, 0xff204896, 0xffffffff, 0xff204896);
            k.face = C (0xffdcdcd4); k.face2 = C (0xffcfcfc6); k.sides = 2; k.side = C (0xffbdbdb4); k.side2 = C (0xffa9a9a0);
            k.lcdBg = C (0xff93b98a); k.lcdInk = C (0xff122011);
            k.knob = C (0xff1c1f23); k.knobHi = C (0xff5c6168); k.knobPtr = C (0xfff2f2ec); k.knobArc = C (0xff204896);
            stripes (k, { 0xff204896, 0xff204896, 0xffc23a2b, 0xff204896, 0xff204896 });
        }
        {   // RACK: brushed aluminium, black legends, silver knobs, an amber display, rack ears
            auto& k = looks[(int) PanelLook::Rack];
            k.pal = pal (0xfff2f3f4, 0xffc3c6ca, 0xff111213, 0xff33363b, 0xff1d1f23, 0xffffb238, 0xff111213);
            k.face = C (0xffcfd2d6); k.face2 = C (0xffbfc2c6); k.sides = 2; k.side = C (0xffaaaeb3); k.side2 = C (0xff92969b); k.brushed = true;
            k.lcdBg = C (0xff1b1206); k.lcdInk = C (0xffffb238);
            k.knob = C (0xff9a9ea4); k.knobHi = C (0xfff4f5f6); k.knobPtr = C (0xff111213); k.knobArc = C (0xff1d1f23);
            stripes (k, { 0xff111213, 0xff111213, 0xff111213, 0xff111213, 0xff111213 });
        }
        // (the keys: their faces)
        looks[(int) PanelLook::Cream].pal.light = C (0xfff8f3e6);
        looks[(int) PanelLook::Walnut].pal.light = C (0xff3b3c41);
        looks[(int) PanelLook::Membrane].pal.light = C (0xffece5d4);
        looks[(int) PanelLook::Sampler].pal.light = C (0xffedede5);
        looks[(int) PanelLook::Rack].pal.light = C (0xffe4e6e9);
        for (auto* k : { &looks[(int) PanelLook::Cream], &looks[(int) PanelLook::Walnut], &looks[(int) PanelLook::Membrane], &looks[(int) PanelLook::Sampler], &looks[(int) PanelLook::Rack] })
            k->pal.hover = k->pal.light.overlaidWith (k->pal.ink.withAlpha (0.10f));
        // (v1.01 II) the hardware look: sections, scales, displays
        {
            auto& k = looks[(int) PanelLook::Cream];
            k.face = C (0xfff3eee3); k.face2 = C (0xffe2dbca);
            k.titleStyle = 0; k.scale = C (0xff2a2620); k.barInk = C (0xffffffff); k.display = 1;
            k.knob = C (0xff1c1c1f); k.knobHi = C (0xff5e5e62); k.knobPtr = C (0xffff7a2a); k.knobArc = C (0xffc8401c);
            stripes (k, { 0xff1f5f9e, 0xffc8401c, 0xff2b7a45, 0xff5a5246, 0xff1f5f9e });
        }
        {
            auto& k = looks[(int) PanelLook::Walnut];
            k.face = C (0xff2a2b2f); k.face2 = C (0xff1b1c1f);
            k.titleStyle = 0; k.scale = C (0xffd8d2c4); k.barInk = C (0xffffffff); k.display = 0;
            k.knob = C (0xff1c1c1f); k.knobHi = C (0xff5e5e62); k.knobPtr = C (0xfff6f1e4); k.knobArc = C (0xffe6a33a);
            stripes (k, { 0xff9a4a3a, 0xff3d7a8c, 0xffc07a3a, 0xff8a5a9c, 0xff6a8c3a });
        }
        {
            auto& k = looks[(int) PanelLook::Membrane];
            k.face = C (0xffd9d0be); k.face2 = C (0xffc7bda8);
            k.titleStyle = 0; k.scale = C (0xff2a241b); k.barInk = C (0xffffffff); k.display = 2;
            k.knob = C (0xff1c1915); k.knobHi = C (0xff5a5145); k.knobPtr = C (0xfff2ead8); k.knobArc = C (0xffc4432f);
            stripes (k, { 0xff2f7d6d, 0xffc4432f, 0xff3d5a9e, 0xffb87a12, 0xff7a3f7a });
        }
        {
            auto& k = looks[(int) PanelLook::Sampler];
            k.titleStyle = 1; k.scale = C (0xff2e3238); k.barInk = C (0xff2b5fbf); k.display = 2;
            k.knob = C (0xffb9bdc3); k.knobHi = C (0xffffffff); k.knobPtr = C (0xff1c3f8c); k.knobArc = C (0xff2b5fbf);
            stripes (k, { 0xff2b5fbf, 0xff2b5fbf, 0xff2b5fbf, 0xff2b5fbf, 0xff2b5fbf });
        }
        {
            auto& k = looks[(int) PanelLook::Rack];
            k.titleStyle = 1; k.scale = C (0xff1e2024); k.barInk = C (0xff121314); k.display = 1;
            k.knob = C (0xff1c1c1f); k.knobHi = C (0xff5e5e62); k.knobPtr = C (0xffffb238); k.knobArc = C (0xffc86a00);
            stripes (k, { 0xff121314, 0xff121314, 0xff121314, 0xff121314, 0xff121314 });
        }
        {   // DRUM WOOD (808 A): charcoal-brown between wood cheeks, cream caps; teal, sage, mustard and ivory voices
            auto& k = looks[(int) PanelLook::DrumWood];
            k = looks[(int) PanelLook::Walnut];
            k.face = C (0xff3a332d); k.face2 = C (0xff26211d);
            k.pal.panel = C (0xff2f2924); k.pal.paper = C (0xff15120f);
            k.knob = C (0xffd9cfb8); k.knobHi = C (0xfffffaf0); k.knobPtr = C (0xff1a1712); k.knobArc = C (0xffd8a52a); k.scale = C (0xffcfc8b6);
            k.display = 1; k.titleStyle = 0; k.barInk = C (0xff1a1712);
            stripes (k, { 0xff1f9c8c, 0xff7aa860, 0xffd8a52a, 0xfff1ead6, 0xff1f9c8c });
        }
        {   // DRUM CREAM (909 B): a cream rhythm unit, silver caps, blue name plates, ivory pads
            auto& k = looks[(int) PanelLook::DrumCream];
            k = looks[(int) PanelLook::Cream];
            k.knob = C (0xffb9bdc3); k.knobHi = C (0xffffffff); k.knobPtr = C (0xff111111); k.knobArc = C (0xff2a74c4);
            k.display = 2; k.titleStyle = 0; k.barInk = C (0xffffffff); k.sides = 0;
            stripes (k, { 0xff2a74c4, 0xff2a74c4, 0xff2a74c4, 0xff2a74c4, 0xff2a74c4 });
        }
        {   // DRUM BLACK (808 B): a cream rhythm unit between black cheeks, black caps with orange pointers, dark name
            // plates; blue, red, mustard and green voices; an amber display
            auto& k = looks[(int) PanelLook::DrumBlack];
            k = looks[(int) PanelLook::Cream];
            k.face = C (0xffefe9dc); k.face2 = C (0xffdfd8c6); k.sides = 1; k.side = C (0xff1c1c1f); k.side2 = C (0xff3a3a3e);
            k.knob = C (0xff1c1c1f); k.knobHi = C (0xff5e5e62); k.knobPtr = C (0xffff7a2a); k.knobArc = C (0xffc8401c); k.scale = C (0xff2a2620);
            k.display = 1; k.titleStyle = 0; k.barInk = C (0xffffffff);
            stripes (k, { 0xff2a74c4, 0xffc8281c, 0xffd8a52a, 0xff2b8a4b, 0xffc8401c });
        }
    }
    return l == PanelLook::None || l >= PanelLook::Count ? nullptr : &looks[(int) l];
}

const Theme::PanelSkin* Theme::panelSkinFor (const juce::Component& c)
{
    for (auto* p = &c; p != nullptr; p = p->getParentComponent())
        if (const auto* v = p->getProperties().getVarPointer ("prvPanel")) return panelSkin ((PanelLook) (int) *v);
    return nullptr;
}

const Theme::Palette& Theme::palFor (const juce::Component& c)
{
    if (const auto* ps = panelSkinFor (c)) return ps->pal;
    if (! skin.dark) return lightPalette();
    for (auto* p = &c; p != nullptr; p = p->getParentComponent())
        if (p->getProperties().contains ("prvDarkPage")) return darkPalette();
    return lightPalette();
}

void Theme::bevel (juce::Graphics& g, juce::Rectangle<float> r, bool raised, float t, const Palette& P)
{
    // (whole screen pixels: crisp at any size)
    t = std::max (1.0f / deviceScale, snap (t));
    r = juce::Rectangle<float> (snap (r.getX()), snap (r.getY()), snap (r.getWidth()), snap (r.getHeight()));
    const float hair = 1.0f / deviceScale;
    if (PixelFont::polar) { g.setColour (juce::Colour (raised ? 0xff465561 : 0xff3f4857)); g.drawRoundedRectangle (r.reduced (hair * 0.5f), std::min (modern::live().s (3), r.getHeight() * 0.5f), hair); return; }
    if (skin.custom() && ! raised)
    {
        // MUTATOR / POLAR: a sunken thing is a screen / a well (its face drawn by whoever filled it: just the edges)
        if (skin.ledTitles) { g.setColour (juce::Colour (0xff2b2b2b)); g.drawRoundedRectangle (r, std::min (px * 1.2f, r.getHeight() * 0.5f), hair); }
        else
        {
            g.setColour (juce::Colour (0xff0a0c10)); g.drawRoundedRectangle (r, std::min (px * 0.8f, r.getHeight() * 0.5f), hair);
            g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRect (r.getX() + px, r.getBottom() + hair, r.getWidth() - px * 2, hair);
        }
        const float sh = std::min (r.getHeight() * 0.35f, px * 1.6f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.4f), 0, r.getY() + hair, juce::Colours::transparentBlack, 0, r.getY() + sh, false));
        g.fillRect (r.getX() + hair, r.getY() + hair, r.getWidth() - hair * 2, sh);
        return;
    }
    if (skin.smoothType)
    {
        // smooth skins: raised things are just their face; sunken ones get a dark hairline (rounded if the skin is)
        if (! raised)
        {
            g.setColour (skin.glow ? P.edge : P.shadow);
            if (skin.round > 1.0f) g.drawRoundedRectangle (r, std::min (skin.round * px, r.getHeight() * 0.5f), hair);
            else g.drawRect (r, hair);
        }
        return;
    }
    if (skin.style == Style::Flat)
    {
        // MODERN: no bevels - a thin border, a touch darker under raised things (a soft drop)
        g.setColour (P.edge);
        g.drawRect (r, hair);
        if (raised)
        {
            g.setColour (P.shadow.withAlpha (0.55f));
            g.fillRect (r.getX() + hair, r.getBottom(), r.getWidth() - hair, hair);
        }
        return;
    }
    if (skin.style == Style::Glass)
    {
        // GLASS: a gloss over the top (strong on small things like buttons, a soft sheen on big panes),
        // a bright rim along the top, and sunken things lit from inside with a shadow under their top edge
        const float h = r.getHeight();
        const bool small = h < px * 24;
        if (raised)
        {
            const float gh = small ? h * 0.5f : std::min (h * 0.5f, px * 40);
            juce::ColourGradient gloss (juce::Colours::white.withAlpha (small ? 0.40f : 0.16f), 0, r.getY(),
                                        juce::Colours::white.withAlpha (small ? 0.10f : 0.02f), 0, r.getY() + gh, false);
            g.setGradientFill (gloss);
            g.fillRect (r.withHeight (gh));
            juce::ColourGradient low (juce::Colours::transparentBlack, 0, r.getY() + h * 0.55f, juce::Colours::black.withAlpha (small ? 0.22f : 0.12f), 0, r.getBottom(), false);
            g.setGradientFill (low);
            g.fillRect (r.withTrimmedTop (h * 0.55f));
            g.setColour (P.light.withAlpha (0.85f));
            g.fillRect (r.getX() + t, r.getY(), r.getWidth() - t * 2, t);           // (the rim)
            g.setColour (P.light.withAlpha (0.25f));
            g.fillRect (r.getX(), r.getY(), t, r.getHeight());
        }
        else
        {
            const float sh = std::min (h * 0.5f, px * 4);
            juce::ColourGradient in (juce::Colours::black.withAlpha (0.45f), 0, r.getY(), juce::Colours::transparentBlack, 0, r.getY() + sh, false);
            g.setGradientFill (in);
            g.fillRect (r.withHeight (sh));
            g.setColour (P.light.withAlpha (0.35f));
            g.fillRect (r.getX(), r.getBottom() - hair, r.getWidth(), hair);         // (light caught on the bottom lip)
        }
        g.setColour (P.edge.withAlpha (0.9f));
        g.drawRect (r.expanded (hair), hair);
        return;
    }
    const auto tl = raised ? P.light : P.shadow;
    const auto br = raised ? P.shadow : P.light;
    g.setColour (tl);
    g.fillRect (r.getX(), r.getY(), r.getWidth(), t);
    g.fillRect (r.getX(), r.getY(), t, r.getHeight());
    g.setColour (br);
    g.fillRect (r.getX(), r.getBottom() - t, r.getWidth(), t);
    g.fillRect (r.getRight() - t, r.getY(), t, r.getHeight());
    g.setColour (P.edge);
    g.drawRect (r.expanded (1.0f / deviceScale), 1.0f / deviceScale);
}

void Theme::paintBackground (juce::Graphics& g, juce::Rectangle<int> area)
{
    if (! skin.wash) { g.setColour (paper); g.fillRect (area); return; }
    // a soft wash: deep purple top left, navy to the right, near black below - made once for the size, then just drawn
    static juce::Image img;
    static juce::Rectangle<int> made;
    static juce::uint32 madeFor = 0;
    const float sc = std::max (1.0f, deviceScale);
    const auto key = skin.washA.getARGB() ^ (skin.washB.getARGB() << 1) ^ skin.bg.getARGB();
    if (img.isNull() || made != area || madeFor != key)
    {
        const int w = std::max (1, (int) std::ceil (area.getWidth() * sc)), h = std::max (1, (int) std::ceil (area.getHeight() * sc));
        img = juce::Image (juce::Image::RGB, w, h, false);
        juce::Graphics ig (img);
        ig.setColour (paper);
        ig.fillAll();
        juce::ColourGradient a (skin.washA, 0.0f, 0.0f, skin.washA.withAlpha (0.0f), (float) w * 0.7f, (float) h * 0.9f, true);
        ig.setGradientFill (a); ig.fillAll();
        juce::ColourGradient b (skin.washB, (float) w, 0.0f, skin.washB.withAlpha (0.0f), (float) w * 0.25f, (float) h * 0.8f, true);
        ig.setGradientFill (b); ig.fillAll();
        made = area; madeFor = key;
    }
    // (made at the screen's own size, so it's a straight copy - only the part being repainted)
    if (sc == 1.0f) g.drawImageAt (img, area.getX(), area.getY());
    else g.drawImageTransformed (img, juce::AffineTransform::scale (1.0f / sc).translated ((float) area.getX(), (float) area.getY()));
}

// ---------------------------------------------------------------- (v1.01) MUTATOR and POLAR's materials
void Theme::softGlow (juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour c, float size, float alpha)
{
    const int rings = 6;
    for (int k = rings; k >= 1; --k)
    {
        const float t = (float) k / (float) rings;
        g.setColour (c.withAlpha (alpha * (1.0f - t) * 0.35f));
        g.fillRoundedRectangle (r.expanded (size * t), radius + size * t);
    }
}

void Theme::customWell (juce::Graphics& g, juce::Rectangle<float> r, float rad)
{
    const float hair = 1.0f / deviceScale;
    const auto& K = skin;
    if (K.ledTitles)
    {
        // MUTATOR: a navy screen, a touch lighter at the top, in a dark bezel with a shadow inside its top
        g.setGradientFill (juce::ColourGradient (K.wellTop, 0, r.getY(), K.well, 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colour (0xff2b2b2b));
        g.drawRoundedRectangle (r.reduced (hair * 0.5f), rad, hair);
    }
    else
    {
        // POLAR: a sunken well - a hard dark edge, a shadow under its top lip, light caught along its foot
        g.setColour (K.wellTop);
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colour (0xff0a0c10));
        g.drawRoundedRectangle (r.reduced (hair * 0.5f), rad, hair);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRect (r.getX() + rad, r.getBottom() + hair, r.getWidth() - rad * 2, hair);
    }
    const float sh = std::min (r.getHeight() * 0.4f, px * 2.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.45f), 0, r.getY(), juce::Colours::transparentBlack, 0, r.getY() + sh, false));
    g.fillRoundedRectangle (r.withHeight (sh + rad).reduced (hair, hair), rad);
}

void Theme::customPlate (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title)
{
    const auto& K = skin;
    const float hair = 1.0f / deviceScale;
    if (PixelFont::polar)
    {
        // (PW.7) the approved module: its heading centred between two fading rules
        const auto& T = modern::live();
        modern::polar::module (g, r, T);
        if (title.isNotEmpty()) modern::polar::moduleHeading (g, r.withHeight (px * 11).reduced (T.s (9), 0), T, title.toUpperCase());
        return;
    }
    if (K.ledTitles)
    {
        // MUTATOR: glass-black, lighter at the top, a dark rim, a lit line along the top from colour A to colour B,
        // the title after a lit LED
        const float rad = std::min (px * 2.3f, r.getHeight() * 0.5f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r.translated (0, px * 0.7f), rad);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1b1b1b), 0, r.getY(), juce::Colour (0xff111111), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colour (0xff262626));
        g.drawRoundedRectangle (r.reduced (hair * 0.5f), rad, hair);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillRect (r.getX() + rad, r.getY() + hair * 2, r.getWidth() - rad * 2, hair);
        juce::ColourGradient lit (K.accentSel.withAlpha (0.0f), r.getX() + rad, 0, K.accentB.withAlpha (0.0f), r.getRight() - rad, 0, false);
        lit.addColour (0.12, K.accentSel.withAlpha (0.8f));
        lit.addColour (0.88, K.accentB.withAlpha (0.8f));
        g.setGradientFill (lit);
        g.fillRect (r.getX() + rad, r.getY(), r.getWidth() - rad * 2, hair);
        if (title.isNotEmpty())
        {
            const float h = PixelFont::textHeight (px) + px * 2;
            auto bar = r.withHeight (h).reduced (px * 2.5f, 0);
            const float d = px * 3.6f;
            const juce::Rectangle<float> led (bar.getX(), bar.getCentreY() - d * 0.5f + px * 0.3f, d, d);
            for (int k = 4; k >= 1; --k)
            {
                g.setColour (K.accentSel.withAlpha (0.10f * (float) (5 - k)));
                g.fillEllipse (led.expanded (px * 0.45f * (float) k));
            }
            g.setGradientFill (juce::ColourGradient (juce::Colours::white, led.getCentreX() - d * 0.15f, led.getCentreY() - d * 0.2f,
                                                     K.accentSel.darker (0.5f), led.getRight(), led.getBottom(), true));
            g.fillEllipse (led);
            PixelFont::drawLeft (g, title.toUpperCase(), bar.withTrimmedLeft (d + px * 2.5f), px, K.text);
        }
        return;
    }
    // POLAR: lit from above, a hard dark edge, a highlight inside the top, a dark line inside the foot, a shadow under
    const float rad = std::min (px * 1.3f, r.getHeight() * 0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0, px * 0.8f).expanded (hair), rad);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c323e), 0, r.getY(), juce::Colour (0xff20252f), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setColour (juce::Colour (0xff0b0e13));
    g.drawRoundedRectangle (r.reduced (hair * 0.5f), rad, hair);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.fillRect (r.getX() + rad, r.getY() + hair, r.getWidth() - rad * 2, hair);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (r.getX() + rad, r.getBottom() - hair * 2, r.getWidth() - rad * 2, hair);
    if (title.isNotEmpty())
    {
        // the title centred, a hairline either side fading out
        const float h = PixelFont::textHeight (px) + px * 2;
        auto bar = r.withHeight (h).reduced (px * 2, 0);
        const auto t = title.toUpperCase();
        const float tw = PixelFont::labelWidth (t, px) + px * 4;
        const float y = Theme::snap (bar.getCentreY());
        const float w = std::min (px * 30.0f, (bar.getWidth() - tw) * 0.5f - px * 2);
        if (w > px * 3)
        {
            g.setGradientFill (juce::ColourGradient (K.text.withAlpha (0.0f), bar.getCentreX() - tw * 0.5f - w, 0, K.text.withAlpha (0.35f), bar.getCentreX() - tw * 0.5f, 0, false));
            g.fillRect (bar.getCentreX() - tw * 0.5f - w, y, w, hair);
            g.setGradientFill (juce::ColourGradient (K.text.withAlpha (0.35f), bar.getCentreX() + tw * 0.5f, 0, K.text.withAlpha (0.0f), bar.getCentreX() + tw * 0.5f + w, 0, false));
            g.fillRect (bar.getCentreX() + tw * 0.5f, y, w, hair);
        }
        PixelFont::drawCentred (g, t, bar, px, K.text);
    }
}

void Theme::customKey (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool down, bool over, juce::Colour accent, bool angled)
{
    const auto& K = skin;
    const float hair = 1.0f / deviceScale;
    const bool rec = accent == K.accentRec, mod = accent == K.accentMod;
    if (K.ledTitles)
    {
        // MUTATOR: black keys lit from above with a sheen and a grey rim; on = a dark green face (blue-green for
        // modulation, dark red for recording) with a lit rim and a soft glow
        const float rad = std::min (px * 2.0f, r.getHeight() * 0.5f);
        if (on)
        {
            const auto rim = rec ? K.accentRec : mod ? K.accentMod : K.accentSel;
            softGlow (g, r, rad, rim, px * 1.6f, 0.55f);
            const juce::Colour top = rec ? juce::Colour (0xff4a1d1a) : mod ? juce::Colour (0xff17393d) : juce::Colour (0xff24482d);
            const juce::Colour bot = rec ? juce::Colour (0xff2a1210) : mod ? juce::Colour (0xff102a2e) : juce::Colour (0xff11261a);
            g.setGradientFill (juce::ColourGradient (down ? bot : top, 0, r.getY(), bot, 0, r.getBottom(), false));
            g.fillRoundedRectangle (r, rad);
            g.setColour (rim);
            g.drawRoundedRectangle (r.reduced (0.75f), rad, std::max (1.5f, px * 0.5f));
            return;
        }
        juce::ColourGradient cg (juce::Colour (down ? 0xff181818 : over ? 0xff313131 : 0xff2a2a2a), 0, r.getY(), juce::Colour (0xff161616), 0, r.getBottom(), false);
        cg.addColour (0.45, juce::Colour (down ? 0xff161616 : over ? 0xff222222 : 0xff1c1c1c));
        g.setGradientFill (cg);
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colours::white.withAlpha (down ? 0.02f : 0.06f));
        g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.45f).reduced (hair), rad);
        g.setColour (juce::Colour (0xff3a3a3a));
        g.drawRoundedRectangle (r.reduced (hair * 0.5f), rad, hair);
        return;
    }
    // POLAR: embossed slate keys; on = the lit-blue face with a cyan glow (red for recording)
    const float rad = std::min (px * 1.0f, r.getHeight() * 0.5f);
    const float slant = angled ? std::min (px * 3.3f, r.getWidth() * 0.2f) : 0.0f;
    juce::Path face;
    if (angled)
    {
        face.startNewSubPath (r.getX() + slant, r.getY());
        face.lineTo (r.getRight(), r.getY());
        face.lineTo (r.getRight() - slant, r.getBottom());
        face.lineTo (r.getX(), r.getBottom());
        face.closeSubPath();
        face = face.createPathWithRoundedCorners (rad);
    }
    else face.addRoundedRectangle (r, rad);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillPath (face, juce::AffineTransform::translation (0, px * 0.6f));
    if (on)
    {
        const auto glowC = rec ? K.accentRec : K.accentSel;
        if (! angled) softGlow (g, r, rad, glowC, px * 3.5f, 0.65f);
        else
            for (int k = 5; k >= 1; --k)
            {
                g.setColour (glowC.withAlpha (0.07f * (float) (6 - k)));
                g.fillPath (face, juce::AffineTransform::scale (1.0f + 0.012f * k, 1.0f + 0.10f * k, r.getCentreX(), r.getCentreY()));
            }
        juce::ColourGradient cg (rec ? juce::Colour (0xffe2506d) : juce::Colour (0xff2f8fe0), 0, r.getY(),
                                 rec ? juce::Colour (0xffa8304a) : juce::Colour (0xff14508f), 0, r.getBottom(), false);
        if (! rec) cg.addColour (0.5, juce::Colour (0xff1a64b8));
        g.setGradientFill (cg);
        g.fillPath (face);
        if (angled)
        {
            // a short glowing ice line along its foot
            const float w = r.getWidth() * 0.6f;
            const float lh = std::max (hair, px * 0.35f);   // (right on the foot: clear of the label)
            g.setColour (K.accentB.withAlpha (0.35f));
            g.fillRect (r.getCentreX() - w * 0.5f, r.getBottom() - lh * 2.5f, w, lh * 2.5f);
            g.setColour (K.accentB);
            g.fillRect (r.getCentreX() - w * 0.5f, r.getBottom() - lh, w, lh);
        }
    }
    else
    {
        juce::ColourGradient cg (juce::Colour (down ? 0xff262c37 : over ? 0xff434b5a : 0xff3a4250), 0, r.getY(), juce::Colour (0xff262c37), 0, r.getBottom(), false);
        cg.addColour (0.5, juce::Colour (down ? 0xff242a34 : over ? 0xff353d4a : 0xff2d3440));
        g.setGradientFill (cg);
        g.fillPath (face);
    }
    g.setColour (juce::Colour (0xff0d1015));
    g.strokePath (face, juce::PathStrokeType (hair));
    if (! angled)
    {
        g.setColour (juce::Colours::white.withAlpha (on ? 0.22f : 0.10f));
        g.fillRect (r.getX() + rad, r.getY() + hair, r.getWidth() - rad * 2, hair);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRect (r.getX() + rad, r.getBottom() - hair * 2, r.getWidth() - rad * 2, hair);
    }
}

void Theme::panelBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, const Palette& P)
{
    if (skin.custom() && (P.panel == chromePal.panel || P.panel == pagePal.panel)) { customPlate (g, r, title); return; }   // (MUTATOR / POLAR)
    if (outlined() && (P.panel == chromePal.panel || P.panel == pagePal.panel)) { outlineBox (g, r, title, P); return; }   // (not on a synth's own panel)
    if (skin.smoothType && skin.round > 1.0f)
    {
        // rounded panes (NEON lit from above, with a fine rim)
        const float rad = std::min ({ skin.round * px * 1.5f, px * 4.5f, r.getHeight() * 0.5f });   // (panes: never so round the title meets the curve)
        // (a flat fill: a gradient over a big pane costs a lot to draw at 60 frames a second)
        g.setColour (P.panel);
        g.fillRoundedRectangle (r, rad);
        if (skin.gradient)
        {
            // NEON: a fine rim, lit along the top
            g.setColour (P.edge);
            g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f / deviceScale);
            g.setColour (P.ink.withAlpha (skin.gloss ? 0.22f : 0.10f));
            g.fillRect (r.getX() + rad, r.getY() + 1.0f / deviceScale, r.getWidth() - rad * 2, 1.0f / deviceScale);
            if (skin.gloss)
            {
                // GLASS II: a faint sheen across the top of the pane (one flat fill: cheap)
                g.setColour (juce::Colours::white.withAlpha (0.035f));
                g.fillRoundedRectangle (r.withHeight (std::min (r.getHeight() * 0.35f, px * 30.0f)).reduced (1.0f), rad);
            }
        }
    }
    else
    {
        g.setColour (P.panel);
        g.fillRect (r);
    }
    bevel (g, r, true, std::max (1.0f, px * 0.5f), P);
    if (title.isNotEmpty() && skin.style != Style::Bevel)
    {
        // GLASS / MODERN: the title on its own, left, over an accent line (no Amiga rules)
        const float h = PixelFont::textHeight (px) + px * 2;
        auto bar = r.removeFromTop (h).reduced (px * 2, px * 0.5f);
        PixelFont::drawLeft (g, title, bar, px, P.ink);
        g.setColour (skin.accentSel.withAlpha (skin.style == Style::Glass ? 0.8f : 1.0f));
        g.fillRect (bar.getX(), Theme::snap (bar.getBottom()), std::min (bar.getWidth(), PixelFont::textWidth (title, px) + px * 2), std::max (1.0f / deviceScale, Theme::snap (px * 0.5f)));
    }
    else if (title.isNotEmpty())
    {
        const float h = PixelFont::textHeight (px) + px * 2;
        auto bar = r.removeFromTop (h).reduced (px, px * 0.5f);
        // title strip: thin horizontal rules either side of the title (Amiga-era feel, drawn fresh)
        const float tw = PixelFont::textWidth (title, px) + px * 2;
        g.setColour (P.ink);
        for (float yy = bar.getY() + px; yy < bar.getBottom() - px * 0.5f; yy += px * 2)
        {
            g.fillRect (bar.getX(), yy, bar.getWidth() * 0.5f - tw * 0.5f - px, std::max (1.0f, px * 0.5f));
            g.fillRect (bar.getCentreX() + tw * 0.5f + px, yy, bar.getWidth() * 0.5f - tw * 0.5f - px, std::max (1.0f, px * 0.5f));
        }
        PixelFont::drawCentred (g, title, bar, px, P.ink);
    }
}

bool Theme::outlined()
{
    return skin.smoothType && lightPalette().panel.getPerceivedBrightness() < 0.45f;
}

void Theme::outlineBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, const Palette& P)
{
    if (skin.custom() && (P.panel == chromePal.panel || P.panel == pagePal.panel)) { customPlate (g, r, title); return; }
    const float line = std::max (1.0f / deviceScale, snap (px * 0.5f));
    const float rad = skin.smoothType ? std::min ({ skin.round * px * 1.5f, px * 4.5f, r.getHeight() * 0.5f }) : 0.0f;
    const float t = std::max (line * 2, 2.0f / deviceScale);
    g.setColour (P.panel.brighter (0.06f));
    if (rad > 0) g.fillRoundedRectangle (r, rad); else g.fillRect (r);
    g.setColour (P.ink.withAlpha (0.55f));
    if (rad > 0) g.drawRoundedRectangle (r.reduced (t * 0.5f), rad, t); else g.drawRect (r, t);
    if (title.isNotEmpty())
        PixelFont::drawLeft (g, title, r.withHeight (PixelFont::textHeight (px) + px * 2).reduced (px * 2, px * 0.5f), px, P.ink);
}

// ---------------------------------------------------------------------------
PixButton::PixButton (const juce::String& buttonText, bool toggle) : juce::Button (buttonText)
{
    setClickingTogglesState (toggle);
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

// ---- the pixel icons: 7 x 7, like a character
namespace
{
    const char* const kIcons[][7] = {
        { "", "", "", "", "", "", "" },
        { ".......", "###....", "#..####", "#.....#", "#.....#", "#.....#", "#######" },   // folder
        { "######.", "#.##..#", "#.##..#", "#.....#", "#.###.#", "#.###.#", "#######" },   // disk
        { "####...", "#..##..", "#...##.", "#....#.", "#....#.", "#....#.", "######." },   // page
        { ".#####.", "##...##", "....##.", "...##..", "...##..", ".......", "...##.." },   // ?
        { "..#....", ".##....", "######.", ".##...#", "..#...#", "......#", "..####." },   // undo
        { "....#..", "....##.", ".######", "#...##.", "#...#..", "#......", ".####.." },   // redo
        { ".#...#.", "###..#.", ".#...#.", ".#..###", ".#...#.", ".#...#.", ".#...#." },   // faders
        { "......#", "....#.#", "....#.#", "..#.#.#", "..#.#.#", "#.#.#.#", "#.#.#.#" },   // spectrum
        { "..#....", ".#.#...", ".#..#..", "#....#.", "#.....#", ".......", "#######" },   // envelope
        { "#.....#", ".#...#.", "..#.#..", "...#...", "...#...", "..###..", ".#####." },   // antenna
        { "###....", ".......", "..####.", ".......", "####...", ".......", "...####" },   // arrange
        { "..###..", ".#...#.", "#..#..#", "#..#..#", "#.....#", ".#...#.", "..###.." },   // knob
        { ".###...", "#...#..", "#...#..", "#...#..", ".###...", "....##.", ".....##" },   // search
    };
}

void PixButton::drawIcon (juce::Graphics& g, Icon icon, float x, float y, float px, juce::Colour c)
{
    const auto& rows = kIcons[(int) icon];
    juce::RectangleList<float> cells;
    for (int r = 0; r < 7; ++r)
        for (int k = 0; rows[r][k] != 0; ++k)
            if (rows[r][k] == '#')
            {
                const float x0 = Theme::snap (x + k * px), x1 = Theme::snap (x + (k + 1) * px);
                const float y0 = Theme::snap (y + r * px), y1 = Theme::snap (y + (r + 1) * px);
                cells.addWithoutMerging ({ x0, y0, x1 - x0, y1 - y0 });
            }
    g.setColour (c);
    g.fillRectList (cells);
}

namespace { float pressShift() { return std::max (1.0f, Theme::snap (Theme::px * 0.34f)); } }

// (mixer stage 6) "prvBadge": a short mark in the key's top-right corner - an insert's A (automated) / M (modulated) - on an accent pill,
// big enough to read (at least 11 px), dark type on it for contrast
void PixButton::paintBadge (juce::Graphics& g, juce::Rectangle<float> b) const
{
    if (! getProperties().contains ("prvBadge")) return;
    paintKeyBadge (g, b, getProperties()["prvBadge"].toString(), modern::appliesTo (*this) ? modern::live().accent : Theme::skin.accentMod);
}

void paintKeyBadge (juce::Graphics& g, juce::Rectangle<float> b, const juce::String& text, juce::Colour acc)
{
    if (text.isEmpty()) return;
    const float h = juce::jlimit (13.0f, 24.0f, b.getHeight() * 0.55f);
    const juce::Font f (juce::FontOptions (h * 0.86f, juce::Font::bold));
    const float w = juce::GlyphArrangement::getStringWidth (f, text) + h * 0.6f;
    const auto pill = juce::Rectangle<float> (b.getRight() - w - h * 0.15f, b.getY() + h * 0.12f, w, h);
    g.setColour (acc);
    g.fillRoundedRectangle (pill, h * 0.3f);
    g.setColour (acc.getPerceivedBrightness() > 0.55f ? juce::Colour (0xff1a1a1a) : juce::Colours::white);
    g.setFont (f);
    g.drawText (text, pill, juce::Justification::centred, false);
}

void PixButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    if (modern::appliesTo (*this))
    {
        // (UI-2) MUTATOR / POLAR on the main window: the modern key (or the angled view tab)
        const auto& t = modern::live();
        modern::State st; st.enabled = isEnabled(); st.hover = over; st.pressed = down;
        st.focus = hasKeyboardFocus (false);   // (Feature Update 5: drawn apart from selection)
        const auto u = getButtonText().toUpperCase();
        auto kind = modern::KeyKind::Normal;
        if (getProperties().contains ("prvKind")) kind = (modern::KeyKind) (int) getProperties()["prvKind"];
        else if (u.contains ("REC") || u.contains ("EDIT") || u.contains ("ARM")) kind = modern::KeyKind::Record;
        else if (u.contains ("LEARN") || u.contains ("MODUL") || u.startsWith ("MOD")) kind = modern::KeyKind::Secondary;
        const float th = getProperties().contains ("prvTextH") ? (float) getProperties()["prvTextH"] : 0.0f;
        // "prvShort": a shorter modern label for the same command (LOOP SECT, x2); the retro label is unchanged
        auto text = modern::symbols (getProperties().contains ("prvShort") ? getProperties()["prvShort"].toString() : getButtonText());
        if (getProperties().contains ("prvPlain") && t.polar())
        {
            // (PW.7) the footer's AUDIO: words with a small arrow, no box
            auto r = getLocalBounds().toFloat().reduced (t.s (4), 0);
            const auto ar = r.removeFromRight (t.s (9)); const auto ce = ar.getCentre(); const float q = t.s (2.6f);
            const auto c = st.hover ? modern::polar::col::of (0xbaf3ff) : t.text;
            modern::paint::textFit (g, text, r, t, false, c, juce::Justification::centredLeft, t.s (modern::polar::css (14)));
            juce::Path v; v.startNewSubPath (ce.x - q, ce.y - q * 0.4f); v.lineTo (ce.x, ce.y + q * 0.6f); v.lineTo (ce.x + q, ce.y - q * 0.4f);
            g.setColour (c.withAlpha (0.7f)); g.strokePath (v, juce::PathStrokeType (std::max (1.0f, t.s (1.4f))));
            return;
        }
        if (getProperties().contains ("prvDropdown"))
        {
            modern::paint::dropdown (g, getLocalBounds().toFloat().reduced (t.s (1)), t, text, st);
            return;
        }
        if (text == "-") text = juce::String::fromUTF8 ("\xe2\x88\x92");
        const auto b = getLocalBounds().toFloat().reduced (t.s (1));
        // (UI-4) a key that draws its own face (the drum pads): its decorate draws the modern face itself
        if (decorate && getProperties().contains ("prvOwnFace")) { decorate (g, b, Theme::palFor (*this)); return; }
        // (POLAR Design A R2) "prvRect": the bottom row's keys with straight sides - the key's own lit face when on
        if (getProperties().contains ("prvTab") && getProperties().contains ("prvRect") && t.polar()) modern::paint::key (g, b, t, text, getToggleState(), modern::KeyKind::Normal, st, th);
        else if (getProperties().contains ("prvTab")) modern::paint::tab (g, b, t, text, getToggleState(), st);
        else if (getProperties().contains ("prvLeft") && t.polar())   // (PW.7: a small window's answers: their words from the left)
        {
            modern::paint::key (g, b, t, {}, getToggleState(), kind, st, th);
            modern::paint::textFit (g, text, b.reduced (t.s (10), 0), t, false, getToggleState() || st.hover ? modern::polar::col::of (0xdff7ff) : t.text, juce::Justification::centredLeft, th > 0 ? th : t.s (modern::polar::css (13.5f)));
        }
        else modern::paint::key (g, b, t, text, getToggleState(), kind, st, th);
        paintBadge (g, b);
        return;
    }
    if (! decorate && Theme::panelSkinFor (*this) != nullptr)
        if (const auto* her = heritage::materialOn (*this))
        {
            // (Beta 2) HERITAGE: a key on the synth's panel - moulded, its LED lit when it's on
            heritage::paint::State st; st.enabled = isEnabled(); st.hover = over; st.pressed = down; st.focus = hasKeyboardFocus (false);
            heritage::paint::key (g, getLocalBounds().toFloat().reduced (1.0f), getButtonText(), getToggleState() || down, st, *her, Theme::px);
            return;
        }
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool on = getToggleState() || down;
    const auto& P = Theme::palFor (*this);
    auto label = getButtonText();
    // colour that means something: recording is red, learning / modulating is the mod colour, the rest (pages, views) the selection
    auto accent = onAccent;
    if (accent.isTransparent())
    {
        const auto u = label.toUpperCase();
        accent = (u.contains ("REC") || u.contains ("EDIT") || u.contains ("ARM")) ? Theme::skin.accentRec
               : (u.contains ("LEARN") || u.contains ("MODUL") || u.startsWith ("MOD")) ? Theme::skin.accentMod
               : Theme::skin.accentSel;
        if (Theme::panelSkinFor (*this) != nullptr && accent == Theme::skin.accentSel) accent = P.pressed;   // (a vintage panel: its own colour)
    }
    const bool studio = Theme::skin.smoothType;
    const auto& K = Theme::skin;
    const bool lit = getToggleState() && ! accent.isTransparent();
    const bool ledOn = studio && K.leds && on;
    const bool customKey = K.custom() && Theme::panelSkinFor (*this) == nullptr;
    if (customKey)
    {
        // MUTATOR / POLAR keys (the bottom view bar's keys angled on POLAR)
        Theme::customKey (g, r, lit || (on && ! getToggleState()), down, over, lit ? accent : K.accentSel,
                          K.angledRail && getProperties().contains ("prvViewBar"));
    }
    else if (studio)
    {
        const float rad = std::max (1.0f, Theme::px * K.round);
        if (K.leds)
        {
            // HARDWARE: rubber-grey keys; on lights an LED along the top (pressed darkens the key)
            g.setColour (down ? P.pressed : (over ? P.hover : P.light));
            g.fillRoundedRectangle (r, rad);
            g.setColour (P.shadow.withAlpha (0.6f));
            g.fillRect (r.getX() + rad, r.getBottom() - std::max (1.0f, Theme::px * 0.4f), r.getWidth() - rad * 2, std::max (1.0f, Theme::px * 0.4f));
            if (on)
            {
                const auto led = lit ? accent : K.accentSel;
                const float lh = std::max (2.0f, Theme::px * 0.7f);
                juce::Rectangle<float> strip (r.getX() + Theme::px * 1.5f, r.getY() + Theme::px * 0.8f, r.getWidth() - Theme::px * 3.0f, lh);
                g.setColour (led.withAlpha (0.28f));
                g.fillRoundedRectangle (strip.expanded (Theme::px * 0.6f), lh);
                g.setColour (led);
                g.fillRoundedRectangle (strip, lh * 0.5f);
            }
        }
        else
        {
            // STUDIO / PRISM flat, NEON lit from above and glowing: on = filled with what it means (dark text on it)
            const auto face = on ? (lit ? accent : P.pressed) : (over ? P.hover : P.light);
            auto f = r;
            if (K.glow)
            {
                f = r.reduced (std::max (1.0f, Theme::px * 0.6f));
                if (on)
                    for (int k = 3; k >= 1; --k)
                    {
                        g.setColour (face.withAlpha (0.10f * (float) (4 - k)));
                        g.fillRoundedRectangle (f.expanded ((float) k * std::max (0.5f, Theme::px * 0.25f)), rad + (float) k);
                    }
            }
            g.setColour (K.gradient ? face.darker (on ? 0.06f : 0.14f) : face);
            g.fillRoundedRectangle (f, rad);
            if (K.gradient)
            {
                // lit from above: a lighter top half (two flat fills - a real gradient on every button costs too much)
                g.setColour (face.brighter (on ? 0.22f : 0.16f).withAlpha (0.55f));
                g.fillRoundedRectangle (f.withHeight (f.getHeight() * 0.5f), rad);
            }
            if (K.gloss)
            {
                // GLASS II: a glassy shine over the top half and a bright line along the top edge
                g.setColour (juce::Colours::white.withAlpha (on ? 0.26f : 0.13f));
                g.fillRoundedRectangle (f.withHeight (f.getHeight() * 0.46f).reduced (std::max (1.0f, Theme::px * 0.4f), 0.0f).translated (0.0f, std::max (1.0f, Theme::px * 0.3f)), rad * 0.8f);
                g.setColour (juce::Colours::white.withAlpha (on ? 0.6f : 0.3f));
                g.fillRect (f.getX() + rad, f.getY() + 1.0f / Theme::deviceScale, f.getWidth() - rad * 2, 1.0f / Theme::deviceScale);
            }
            if (K.gradient && ! on)
            {
                // a fine rim catching the light
                g.setColour (P.edge.brighter (0.4f).withAlpha (0.7f));
                g.drawRoundedRectangle (f.reduced (0.5f), rad, 1.0f / Theme::deviceScale);
            }
        }
    }
    else
    {
        g.setColour (on ? P.pressed : (over ? P.hover : P.panel));
        g.fillRect (r);
        Theme::bevel (g, r, ! on, std::max (1.0f, Theme::px * 0.5f), P);
    }
    const float px = Theme::px * textScale;
    if (label.containsChar ('\n'))
    {
        // lines stacked (a tall, narrow button)
        juce::StringArray lines; lines.addLines (label);
        const float lh = px * (PixelFont::kCellH + 3);
        const float sh = on && ! studio ? pressShift() : 0.0f;
        auto area = r.translated (sh, sh);
        float y = area.getCentreY() - lh * (float) lines.size() * 0.5f;
        for (const auto& l : lines)
        {
            PixelFont::drawCentred (g, l, juce::Rectangle<float> (area.getX(), y, area.getWidth(), lh), px, isEnabled() ? (on && ! ledOn ? P.pressedInk : P.ink) : P.faint);
            y += lh;
        }
        return;
    }
    if (decorate) decorate (g, r, P);
    float usePx = px;
    // (the text's own width: the last character's spacing column doesn't count)
    while (usePx > 1.0f && PixelFont::textWidth (label, usePx) - usePx > r.getWidth() - 4) usePx -= 0.5f;
    const auto inkNow = ! isEnabled() ? (customKey ? K.disabledInk : P.faint)
                      : customKey ? (on ? P.pressedInk : P.ink) : (on && ! ledOn ? P.pressedInk : P.ink);
    const float shift = on && ! studio ? pressShift() : 0.0f;
    const float textW = PixelFont::textWidth (label, usePx) - usePx;
    const float iconW = usePx * 9;   // (7 dots and a gap of 2)
    iconShown = icon != Icon::None && usePx == px && textW + iconW <= r.getWidth() - px * 3;
    if (iconShown)
    {
        const float x0 = std::round (r.getCentreX() - (textW + iconW) * 0.5f) + shift;
        const float y0 = std::round (r.getCentreY() - 3.5f * usePx) + shift;
        drawIcon (g, icon, x0, y0, usePx, inkNow);
        PixelFont::drawCentred (g, label, juce::Rectangle<float> (x0 + iconW, r.getY() + shift, textW + usePx, r.getHeight()), usePx, inkNow);
    }
    else PixelFont::drawCentred (g, label, r.translated (shift, shift), usePx, inkNow);
    if (studio) return;   // (the face is the accent)
    if (onAccent.isTransparent() && (Theme::skin.id == Theme::SkinId::Dark || Theme::skin.id == Theme::SkinId::DarkIII) && &P == &Theme::lightPalette())
    {
        // DARK's chrome is the light Workbench chrome: its accents too
        const auto u = label.toUpperCase();
        accent = (u.contains ("REC") || u.contains ("EDIT") || u.contains ("ARM")) ? juce::Colour (0xffd01818)
               : (u.contains ("LEARN") || u.contains ("MODUL") || u.startsWith ("MOD")) ? juce::Colour (0xffd86a00)
               : juce::Colour (0xff2f5fb0);
    }
    if (std::abs (accent.getPerceivedBrightness() - P.pressed.getPerceivedBrightness()) < 0.2f)
        accent = P.pressedInk;                                   // (too close to the pressed face to see)
    if (getToggleState() && ! accent.isTransparent())
    {
        // the accent: a stripe along the foot
        const float h = std::max (2.0f / Theme::deviceScale, Theme::snap (Theme::px * 0.6f));
        g.setColour (accent);
        g.fillRect (r.getX() + Theme::px, r.getBottom() - h - Theme::px * 0.5f, r.getWidth() - Theme::px * 2, h);
    }
}

// ---------------------------------------------------------------------------
NumberBox::NumberBox (const juce::String& l, int minV, int maxV, int v) : label (l), lo (minV), hi (maxV), value (v)
{
    addAndMakeVisible (minus);
    addAndMakeVisible (plus);
    minus.setRepeatSpeed (350, 60);
    plus.setRepeatSpeed (350, 60);
    minus.onClick = [this] { setValue (value - 1, true); };
    plus.onClick  = [this] { setValue (value + 1, true); };
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

void NumberBox::setValue (int v, bool notify)
{
    v = juce::jlimit (lo, hi, v);
    if (v == value) { return; }
    value = v;
    repaint();
    if (notify && onChange) onChange (value);
}

float NumberBox::labelWidth (float px) const
{
    return compact ? PixelFont::textWidth (label.trim(), px) + px : px * PixelFont::kCellW * labelChars;
}

int NumberBox::preferredWidth (float px) const
{
    if (compact)
        return (int) std::ceil (labelWidth (px) + px * PixelFont::kCellW * valueChars + px * 3 + 2 * (px * 5 + 7) + px);
    return (int) std::ceil (px * PixelFont::kCellW * (labelChars + valueChars + 1) + 2 * (px * 9) + px * 4);
}

void NumberBox::resized()
{
    if (modern::appliesTo (*this))
    {
        const auto& t = modern::live();
        auto r = getLocalBounds().toFloat();
        r.removeFromLeft (modernLabelW >= 0 ? modernLabelW : juce::GlyphArrangement::getStringWidth (t.label (t.polar() ? modern::polar::css (11) : 16.5f), t.caps (label.trim())) + t.s (t.polar() ? 5 : 12));
        minus.setVisible (! noSteppers); plus.setVisible (! noSteppers);
        if (noSteppers) { minus.setBounds ((int) r.getX(), 0, 0, 0); valueArea = r.reduced (0, t.s (1)); return; }
        const float bw = t.polar() ? std::min (r.getHeight() * 1.0f, r.getWidth() * 0.32f) : r.getHeight() * 0.86f;
        minus.setBounds (r.removeFromLeft (bw).toNearestInt());
        plus.setBounds (r.removeFromRight (bw).toNearestInt());
        valueArea = r.reduced (t.s (t.polar() ? 3 : 5), t.polar() ? t.s (1) : 0.0f);
        return;
    }
    minus.setVisible (true); plus.setVisible (true);
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat();
    r.removeFromLeft (labelWidth (px));
    const float bw = std::min (r.getHeight(), compact ? px * 5 + 7 : px * 9);   // (compact: just room for the - / + at full size)
    minus.setBounds (r.removeFromLeft (bw).toNearestInt());
    plus.setBounds (r.removeFromRight (bw).toNearestInt());
    valueArea = r.reduced (px * 0.5f, 0);
}

void NumberBox::paint (juce::Graphics& g)
{
    if (modern::appliesTo (*this))
    {
        const auto& t = modern::live();
        auto r = getLocalBounds().toFloat();
        const float lw = noSteppers ? valueArea.getX() : (float) minus.getX();
        if (t.polar())
        {
            const float px = noSteppers ? 13.0f : 11.0f, vh = modern::polar::keyTextFor (valueArea, t);
            modern::paint::text (g, t.caps (label.trim()), r.withWidth (lw), t.label (modern::polar::css (px)), isEnabled() ? noSteppers ? modern::polar::col::of (0xa3b0bc) : t.fieldLabel : t.disabledText, juce::Justification::centredLeft);
            modern::polar::field (g, valueArea, t);
            const auto vf = noSteppers ? t.label (modern::polar::css (13)) : t.mono (std::min (vh, valueArea.getHeight() / t.scale * 0.6f));
            auto shown = vf; const juce::String s = format (value); if (const float w = juce::GlyphArrangement::getStringWidth (vf, s), room = valueArea.getWidth() - 3; w > room && room > 3) shown = vf.withHeight (vf.getHeight() * room / w);
            modern::paint::text (g, s, valueArea, shown, isEnabled() ? modern::polar::col::of (0xf3f6f7) : t.disabledText, juce::Justification::centred);
            return;
        }
        modern::paint::text (g, t.caps (label.trim()), r.withWidth (lw), t.label (t.polar() ? 23 : 16.5f), isEnabled() ? t.fieldLabel : t.disabledText, juce::Justification::centredLeft);
        modern::paint::well (g, valueArea, t);
        if (noSteppers)
        {   // (POLAR revision 2) the number stands alone: a clear edge so it reads as a field that can be dragged or typed into
            g.setColour (t.muted.withAlpha (0.55f));
            g.drawRoundedRectangle (valueArea.reduced (0.5f), t.s (t.wellRadius), std::max (1.0f, t.s (1.2f)));
        }
        const float h = std::min (noSteppers ? 22.0f : 26.0f, valueArea.getHeight() / t.scale * 0.72f);
        if (t.polar()) modern::paint::text (g, format (value), valueArea.translated (0, t.s (0.5f)), t.mono (h), t.accent.withAlpha (0.3f), juce::Justification::centred);
        modern::paint::text (g, format (value), valueArea, t.mono (h), isEnabled() ? t.text : t.disabledText, juce::Justification::centred);
        return;
    }
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat();
    const auto& P = Theme::palFor (*this);
    if (Theme::skin.custom() && Theme::panelSkinFor (*this) == nullptr)
    {
        // MUTATOR / POLAR: the label in the muted colour, the number in a screen / well
        PixelFont::drawLeft (g, compact ? label.trim() : label, r.withWidth (labelWidth (px)), px, P.faint);
        Theme::customWell (g, valueArea, std::min (px * (Theme::skin.ledTitles ? 1.6f : 0.8f), valueArea.getHeight() * 0.5f));
        PixelFont::drawCentred (g, format (value), valueArea, px, juce::Colours::white);
        return;
    }
    PixelFont::drawLeft (g, compact ? label.trim() : label, r.withWidth (labelWidth (px)), px, P.ink);
    g.setColour (P.paper);
    g.fillRect (valueArea);
    Theme::bevel (g, valueArea, false, std::max (1.0f, px * 0.5f), P);
    PixelFont::drawCentred (g, format (value), valueArea, px, P.ink);
}

void NumberBox::mouseDown (const juce::MouseEvent& e)
{
    dragStart = value;
    if (onRightClick && e.mods.isPopupMenu()) onRightClick();
}

void NumberBox::mouseDrag (const juce::MouseEvent& e)
{
    if (! valueArea.contains (e.mouseDownPosition)) return;
    if (onRightClick && e.mods.isPopupMenu()) return;   // (a right-click's drag moves nothing)
    // calm: one step per ~4 font pixels of movement; Shift = finer still and single steps
    const bool fine = e.mods.isShiftDown();
    const int pixelsPerStep = std::max (3, juce::roundToInt (Theme::px * (fine ? 8.0f : 4.0f)));
    const int steps = -e.getDistanceFromDragStartY() / pixelsPerStep;
    setValue (dragStart + steps * (! fine && hi - lo > 300 ? 4 : 1), true);
}

void NumberBox::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! allowTyping || ! valueArea.contains (e.position)) return;
    auto* w = new juce::AlertWindow (label.trim(), typeHint.isNotEmpty() ? typeHint : "Type a value (" + juce::String (lo) + " to " + juce::String (hi) + ")", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("v", parse ? format (value) : juce::String (value));
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<NumberBox> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (r != 1 || safe == nullptr) return;
        const auto t = w->getTextEditorContents ("v").trim();
        if (safe->parse) { if (t.containsAnyOf ("0123456789") || t.containsIgnoreCase ("INF")) safe->setValue (safe->parse (t), true); }
        else if (t.containsAnyOf ("0123456789")) safe->setValue (t.getIntValue(), true);
    }), true);
}

void NumberBox::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    WheelSteps steps { wheelAccum, 6.0f };
    const int n = steps (w);
    wheelAccum = steps.accum;
    if (n != 0) setValue (value - n * wheelStep, true);   // wheel up = higher
}

// ---------------------------------------------------------------------------
PixSlider::PixSlider (const juce::String& l) : label (l)
{
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

juce::Rectangle<float> PixSlider::trough() const
{
    if (rangeLook && modern::appliesTo (*this) && modern::live().polar()) { const auto& T = modern::live(); auto r = getLocalBounds().toFloat(); r.removeFromLeft (label.isEmpty() ? T.s (7) : modern::polar::wordsW (T, label.toUpperCase(), 13) + T.s (16)); r.removeFromRight (T.s (46)); return r.expanded (Theme::px, 0); }
    if (modern::appliesTo (*this) && modern::live().polar()) return getLocalBounds().toFloat().reduced (modern::live().s (3) - 0.0f, 0).expanded (Theme::px, 0);   // (PW.7: the whole box)
    if (! knob && ! fader && modern::appliesTo (*this))   // (the painter's slot, plus the px the callers take off)
    {
        auto r = getLocalBounds().toFloat();
        if (! getProperties().contains ("prvModern"))   // (Beta 2: on a page - the label left, the value right, as on every skin)
        {
            r.removeFromLeft (Theme::px * PixelFont::kCellW * labelChars);
            r.removeFromRight (Theme::px * PixelFont::kCellW * valueChars);
        }
        return r.reduced (std::max (0.0f, modern::live().s (10) - Theme::px), 0);
    }
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat();
    r.removeFromLeft (px * PixelFont::kCellW * labelChars);
    r.removeFromRight (px * PixelFont::kCellW * valueChars);
    return r.reduced (px, std::max (px, r.getHeight() * 0.2f));
}

void PixSlider::setValue (float v, bool notify)
{
    v = juce::jlimit (0.0f, 1.0f, v);
    if (std::abs (v - value) < 1e-6f) return;
    value = v;
    repaint();
    if (notify && onChange) onChange (value);
}

juce::StringArray PixSlider::knobLines (const juce::String& label, float width, float px)
{
    // the name in one line if it fits, else two (split at the space that leaves the longer line shortest)
    juce::StringArray out;
    if (PixelFont::labelWidth (label, px) <= width || ! label.containsChar (' ')) { out.add (label); return out; }
    int best = -1; float bestW = 1.0e9f;
    for (int i = 0; i < label.length(); ++i)
        if (label[i] == ' ')
        {
            const float w = std::max (PixelFont::labelWidth (label.substring (0, i), px), PixelFont::labelWidth (label.substring (i + 1), px));
            if (w < bestW) { bestW = w; best = i; }
        }
    out.add (label.substring (0, best)); out.add (label.substring (best + 1));
    return out;
}

float PixSlider::moduleTextH (float dialPixels)
{
    // (MF-006 R2) the name and value under a module knob: 18 units at the concept's medium knob, a little larger with a large
    // dial, never under 17 (big and readable: the owner's direction)
    const float u = dialPixels / std::max (0.01f, modern::live().scale);
    return juce::jlimit (17.0f, 20.0f, 13.6f + u * 0.07f);
}

PixSlider::PolarDial PixSlider::polarDial() const
{
    namespace P = modern::polar;
    const auto& T = modern::live();
    PolarDial o;
    auto r = getLocalBounds().toFloat();
    const float s = T.scale, W = r.getWidth(), H = r.getHeight(), most = P::dialArea (dialLimit > 0 ? dialLimit : P::dialMax()) * s;
    // the words: 14 px (12 where the room is small); a name that doesn't fit goes a little narrower, then on two lines
    float css = 14.0f;
    auto lay = [&]
    {
        o.textH = P::css (css); o.tagH = P::css (std::max (10.0f, css - 2.0f)); o.squeeze = 1.0f; o.lines.clear();
        const auto f = T.label (o.textH); const auto name = T.caps (label);
        const float w = juce::GlyphArrangement::getStringWidth (f, name);
        if (w <= W || w <= 0) { o.lines.add (name); return; }
        if (W / w >= 0.84f) { o.squeeze = W / w; o.lines.add (name); return; }
        auto words = juce::StringArray::fromTokens (name, " ", ""); juce::String a, b; float best = 1e9f;
        for (int k = 1; k < words.size(); ++k)
        {
            const auto x = words.joinIntoString (" ", 0, k), y = words.joinIntoString (" ", k);
            const float m = std::max (juce::GlyphArrangement::getStringWidth (f, x), juce::GlyphArrangement::getStringWidth (f, y));
            if (m < best) { best = m; a = x; b = y; }
        }
        if (a.isEmpty()) { o.lines.add (name); o.squeeze = std::max (0.62f, W / w); return; }
        o.lines.add (a); o.lines.add (b); o.squeeze = juce::jlimit (0.62f, 1.0f, W / best);
    };
    const bool tagged = modTag.isNotEmpty() || automated;
    float d = 0, tagRow = 0;
    for (float c : { 14.0f, 13.0f, 12.0f, 11.0f })
    {
        css = c; lay();
        const float row = css * 1.42f * s; tagRow = css * 1.2f * s;
        const float words = (showValue ? row : 0.0f) + row * (o.lines.size() > 1 ? 1.85f : 1.0f);
        d = std::min ({ most, W, H - words - tagRow - 2.0f * s });
        if (d < 46.0f * s && c <= 12.0f) { tagRow = 0; d = std::min ({ most, W, H - words - 1.0f }); }   // (no line for it: over the dial's open foot)
        if (d >= std::min (most, W) * 0.72f || c <= 11.0f) break;
    }
    d = std::max (10.0f, d);
    const float row = css * 1.42f * s, block = d + 2.0f * s + (showValue ? row : 0.0f) + row * (o.lines.size() > 1 ? 1.85f : 1.0f) + tagRow;
    float y = std::max (0.0f, (H - block) * 0.5f);
    o.dial = { (W - d) * 0.5f, y, d, d }; y += d + (tagRow > 0 ? 2.0f * s : 0.0f);
    if (showValue) { o.value = { 0, y, W, row }; y += row; }
    const float nh = row * (o.lines.size() > 1 ? 1.85f : 1.0f);
    o.name = { 0, y, W, nh }; y += nh;
    if (tagged) o.tag = tagRow > 0 ? juce::Rectangle<float> (0, y - 1.0f, W, tagRow) : juce::Rectangle<float> (0, o.dial.getBottom() - css * 1.05f * s, W, css * 1.1f * s);
    return o;
}

void PixSlider::paintPolarDial (juce::Graphics& g)
{
    namespace P = modern::polar;
    const auto& T = modern::live();
    const auto o = polarDial();
    const bool on = isEnabled();
    modern::State st; st.enabled = on; st.hover = isMouseOverOrDragging(); st.pressed = isMouseButtonDown(); st.focus = hasKeyboardFocus (false);
    P::knob (g, o.dial, T, value, false, steps > 1 ? steps : 0, st);
    const auto mc = modColour.isTransparent() ? T.mod : modColour;
    if (modDepth > 0.0f) P::ring (g, o.dial, T, value, std::min (1.0f, value + modDepth), -1.0f, T.mod);
    if (modLo >= 0.0f) P::ring (g, o.dial, T, modLo, modHi, modNow, on ? mc : mc.withAlpha (0.35f));
    auto fit = [&] (const juce::String& s, float h, float room) { auto f = T.label (h); const float w = juce::GlyphArrangement::getStringWidth (f, s); return w > room && w > 0 ? f.withHorizontalScale (std::max (0.6f, room / w)) : f; };
    if (showValue) { const auto vt = format (value); modern::paint::text (g, vt, o.value, fit (vt, o.textH, o.value.getWidth()), on ? P::col::value : T.disabledText, juce::Justification::centred); }
    const float lh = o.name.getHeight() / (float) std::max (1, o.lines.size()); int k = 0;
    for (const auto& l : o.lines)
        modern::paint::text (g, l, o.name.withY (o.name.getY() + lh * (float) k++).withHeight (lh), T.label (o.textH).withHorizontalScale (o.squeeze), on ? T.text : T.disabledText, juce::Justification::centred);
    if (! o.tag.isEmpty())
    {
        const juce::String s = (automated ? juce::String ("AUTO") : juce::String()) + (automated && modTag.isNotEmpty() ? "  " : "") + modTag;
        const auto f = fit (s, o.tagH, o.tag.getWidth());
        const float w = std::min (o.tag.getWidth(), juce::GlyphArrangement::getStringWidth (f, s)), wa = automated ? juce::GlyphArrangement::getStringWidth (f, modTag.isNotEmpty() ? "AUTO  " : "AUTO") : 0.0f;
        auto a = o.tag.withSizeKeepingCentre (w + 2.0f, o.tag.getHeight());
        if (o.tag.getY() < o.dial.getBottom()) { g.setColour (juce::Colour (0xff1b212b).withAlpha (0.88f)); g.fillRoundedRectangle (a.expanded (2.0f, 0), 2.0f); }
        if (automated) modern::paint::text (g, "AUTO", a.removeFromLeft (wa), f, juce::Colour (0xffffc45c), juce::Justification::centredLeft);
        if (modTag.isNotEmpty()) modern::paint::text (g, modTag, a, f, mc, juce::Justification::centredLeft);
    }
}

void PixSlider::paint (juce::Graphics& g)
{
    if (knob && ! fader && modern::appliesTo (*this) && modern::live().polar()) { paintPolarDial (g); return; }
    if (rotary && nameBelow && modern::appliesTo (*this))
    {
        // (Mac feedback MF-006 R2, the approved PARAMS concept) the dial, then its name, then its value; the value arc in the
        // module's colour with a soft glow over a dark groove, a metal face with a lit pointer; MF-004's modulation arcs as on
        // every knob
        namespace M = modern;
        const auto& T = M::live();
        const float px = Theme::px;
        auto a = getLocalBounds().toFloat();
        const bool on = isEnabled();
        const float maxD = px * dialPx;
        const float th = nameTextH > 0 ? nameTextH : moduleTextH (std::min (maxD, a.getWidth()));
        const float rowH = T.s (th) * 1.3f;
        auto valRow = a.removeFromBottom (rowH);
        auto nameRow = a.removeFromBottom (rowH);
        a.removeFromBottom (T.s (3));
        auto fitText = [&] (const juce::String& s, juce::Font f, float room)
        {
            const float w = juce::GlyphArrangement::getStringWidth (f, s);
            return w > room && w > 0 ? f.withHeight (std::max (f.getHeight() * 0.7f, f.getHeight() * room / w)) : f;
        };
        const auto name = T.caps (label), vt = format (value);
        M::paint::text (g, name, nameRow, fitText (name, T.label (th), nameRow.getWidth()), on ? T.text : T.disabledText, juce::Justification::centred);
        M::paint::text (g, vt, valRow, fitText (vt, T.mono (th * 0.94f), valRow.getWidth()), on ? T.text.withAlpha (0.9f) : T.disabledText, juce::Justification::centred);

        const bool tagged = modTag.isNotEmpty() || automated;
        float d = std::min (maxD, std::max (8.0f, std::min (a.getWidth(), a.getHeight()) - (modLo >= 0.0f ? px * 1.5f : 0.0f))), down = 0.0f;
        if (modLo >= 0.0f)
        {
            // (R01) the thick ring and its marker whole at the top, on a small knob too: a little lower (the ring is open at the foot), then smaller
            auto over = [&] (float dd) { return dd * 0.5f + std::max (4.0f, std::min (px * 1.9f, dd * 0.1f)) * 1.1f - a.getHeight() * 0.5f; };
            down = juce::jlimit (0.0f, px * 1.5f, over (d));
            while (d > 12.0f && over (d) > down) d -= 0.5f;
        }
        if (tagged) paintModTag (g, juce::Rectangle<float> (a.getX(), a.getCentreY() + d * 0.5f - px * 2.0f, a.getWidth(), px * 5.0f));
        const auto knobR = juce::Rectangle<float> (d, d).withCentre (a.getCentre().translated (0, down));
        const float cx = knobR.getCentreX(), cy = knobR.getCentreY();
        const float pi = juce::MathConstants<float>::pi, start = pi * 0.75f, span = pi * 1.5f;
        const float ang = -start + span * juce::jlimit (0.0f, 1.0f, value);
        const float ringW = std::max (2.5f, d * 0.07f), arcR = d * 0.5f - ringW * 1.6f;
        const auto col = on ? arcColour : arcColour.withSaturation (0.25f).withAlpha (0.45f);
        // the groove, then the value's arc lit in the module's colour
        juce::Path groove; groove.addCentredArc (cx, cy, arcR, arcR, 0, -start, -start + span, true);
        g.setColour (juce::Colour (0xff0b0d11)); g.strokePath (groove, juce::PathStrokeType (ringW * 1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xff1d222a)); g.strokePath (groove, juce::PathStrokeType (ringW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float from = bipolar ? 0.0f : -start;
        if (std::abs (ang - from) > 0.001f)
        {
            juce::Path arc; arc.addCentredArc (cx, cy, arcR, arcR, 0, std::min (from, ang), std::max (from, ang), true);
            if (on) M::paint::glowStroke (g, arc, col, ringW, ringW * 1.6f, 0.35f);
            g.setColour (col); g.strokePath (arc, juce::PathStrokeType (ringW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        // MF-004 / the modulator's reach: as on every knob, just outside the ring
        const float outer = arcR + ringW * 1.35f;
        if (modDepth > 0.0f)
        {
            juce::Path mod; mod.addCentredArc (cx, cy, outer, outer, 0, ang, std::min (-start + span, ang + span * modDepth), true);
            g.setColour (T.accent); g.strokePath (mod, juce::PathStrokeType (std::max (1.5f, px * 0.6f)));
        }
        if (modLo >= 0.0f)
        {
            const float mw = std::max (4.0f, std::min (px * 1.9f, d * 0.1f));
            const auto T_mod = modColour.isTransparent() ? T.mod : modColour;
            const float a0 = -start + span * juce::jlimit (0.0f, 1.0f, modLo), a1 = -start + span * juce::jlimit (0.0f, 1.0f, modHi);
            if (a1 - a0 > 0.002f)
            {
                juce::Path range; range.addCentredArc (cx, cy, outer + mw * 0.4f, outer + mw * 0.4f, 0, a0, a1, true);
                g.setColour (T_mod.withAlpha (on ? 0.9f : 0.3f)); g.strokePath (range, juce::PathStrokeType (mw, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
            }
            if (modNow >= 0.0f)
            {
                const float an = -start + span * juce::jlimit (0.0f, 1.0f, modNow);
                const juce::Point<float> pt (cx + std::sin (an) * (outer + mw * 0.4f), cy - std::cos (an) * (outer + mw * 0.4f));
                const float rr = mw * 0.95f;
                g.setColour (juce::Colours::black.withAlpha (0.65f)); g.fillEllipse (pt.x - rr, pt.y - rr, rr * 2, rr * 2);
                g.setColour (on ? T_mod.brighter (0.55f) : T_mod.withAlpha (0.4f)); g.fillEllipse (pt.x - rr * 0.72f, pt.y - rr * 0.72f, rr * 1.44f, rr * 1.44f);
            }
        }
        // the face: a dark metal disc with a lit rim at the top and a darker skirt, a shallow dished centre
        const auto body = juce::Rectangle<float> (d, d).withCentre (knobR.getCentre()).reduced (ringW * 3.1f);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (body.translated (0, d * 0.03f).expanded (d * 0.015f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a515c), cx, body.getY(), juce::Colour (0xff15181d), cx, body.getBottom(), false));
        g.fillEllipse (body);
        const auto face = body.reduced (body.getWidth() * 0.09f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff262b33), cx, face.getY(), juce::Colour (0xff333944), cx, face.getBottom(), false));
        g.fillEllipse (face);
        g.setColour (juce::Colours::white.withAlpha (0.10f)); g.drawEllipse (body.reduced (0.5f), 1.0f);
        g.setColour (juce::Colour (0xff07080a)); g.drawEllipse (body, std::max (1.0f, d * 0.012f));
        // the pointer: a short lit bar near the edge, in the module's colour
        const float r0 = body.getWidth() * 0.22f, r1 = body.getWidth() * 0.44f;
        const juce::Point<float> p0 (cx + std::sin (ang) * r0, cy - std::cos (ang) * r0), p1 (cx + std::sin (ang) * r1, cy - std::cos (ang) * r1);
        juce::Path ptr; ptr.startNewSubPath (p0); ptr.lineTo (p1);
        const float pw = std::max (2.0f, d * 0.055f);
        if (on) M::paint::glowStroke (g, ptr, col, pw, pw * 1.5f, 0.4f);
        g.setColour (on ? col.brighter (0.35f) : col);
        g.strokePath (ptr, juce::PathStrokeType (pw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        return;
    }
    if (rotary && modern::appliesTo (*this))
    {
        namespace M = modern;
        const auto& T = M::live();
        const float px = Theme::px;
        auto a = getLocalBounds().toFloat();
        const float nameH = std::min (a.getHeight() * 0.24f, px * 8.0f);   // (Test Build 6, WP4: px * 8 on every effect's cell, at either dial size)
        // (Mac feedback MF-006) a name or value wider than its place is set a little smaller to fit (never cut); otherwise as before
        auto fitFont = [&] (const juce::String& t, float h, float room)
        {
            auto f = T.mono (h);
            const float w = juce::GlyphArrangement::getStringWidth (f, t);
            return w > room && w > 0 ? T.mono (std::max (px * 3.5f, h * room / w)) : f;
        };
        const auto nameRow = a.removeFromTop (nameH);
        M::paint::text (g, label, nameRow, fitFont (label, nameH * 0.78f, nameRow.getWidth() - px), isEnabled() ? T.text : T.disabledText, juce::Justification::centred);
        auto valBox = a.removeFromBottom (nameH * 1.15f).reduced (a.getWidth() * 0.14f, 0);
        M::paint::well (g, valBox, T);
        const auto vt = format (value);
        M::paint::text (g, vt, valBox, fitFont (vt, nameH * 0.74f, valBox.getWidth() - px), isEnabled() ? T.text : T.disabledText, juce::Justification::centred);
        a.removeFromBottom (px * 1.5f);
        if (modTag.isNotEmpty() || automated) paintModTag (g, a.removeFromBottom (px * 5.0f));   // (PW.6: what moves it)
        // (Test Build 6, WP4 / PG-027) the dial at dialPx units at most: a big cell no longer makes a big knob
        const float d = std::min (px * dialPx, std::max (8.0f, std::min (a.getWidth(), a.getHeight()) * 0.9f));
        const auto knobR = juce::Rectangle<float> (d, d).withCentre (a.getCentre());
        const float pi = juce::MathConstants<float>::pi, start = pi * 0.75f, span = pi * 1.5f;
        const float ang = -start + span * juce::jlimit (0.0f, 1.0f, value);
        const float arcR = d * 0.5f - px * 0.6f, th = std::max (2.0f, d * 0.085f);
        const juce::PathStrokeType stroke (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        juce::Path track; track.addCentredArc (knobR.getCentreX(), knobR.getCentreY(), arcR, arcR, 0, -start, -start + span, true);
        g.setColour (juce::Colour (0xff15171b)); g.strokePath (track, stroke);
        const float from = bipolar ? 0.0f : -start;
        const auto magenta = juce::Colour (0xffe8268f);
        if (std::abs (ang - from) > 0.001f)
        {
            juce::Path arc; arc.addCentredArc (knobR.getCentreX(), knobR.getCentreY(), arcR, arcR, 0, std::min (from, ang), std::max (from, ang), true);
            g.setColour (isEnabled() ? magenta : magenta.withAlpha (0.35f)); g.strokePath (arc, stroke);
        }
        if (modDepth > 0.0f)
        {
            const float mr = d * 0.5f + px * 0.8f;
            juce::Path mod; mod.addCentredArc (knobR.getCentreX(), knobR.getCentreY(), mr, mr, 0, ang, std::min (-start + span, ang + span * modDepth), true);
            g.setColour (T.accent); g.strokePath (mod, juce::PathStrokeType (std::max (1.5f, px * 0.6f)));
        }
        // (Mac feedback MF-004) live modulation: the routes' reach as a coloured arc round the dial - up, down or both ways from the
        // knob's own value, every source together - and where the control actually is now (modNow: the engine's value, after
        // automation, modulation and the clamp) as a marker riding on it. The pointer and the magenta arc stay the knob's own
        // value: what you set, never written by the animation. No range (automation alone): the marker only
        if (modLo >= 0.0f)
        {
            const float mw = std::max (4.0f, std::min (px * 1.9f, d * 0.12f)), mr = d * 0.5f + mw * 0.65f;
            const auto mc = modColour.isTransparent() ? T.mod : modColour;
            const float a0 = -start + span * juce::jlimit (0.0f, 1.0f, modLo), a1 = -start + span * juce::jlimit (0.0f, 1.0f, modHi);
            const float cx = knobR.getCentreX(), cy = knobR.getCentreY();
            if (a1 - a0 > 0.002f)
            {
                juce::Path range; range.addCentredArc (cx, cy, mr, mr, 0, a0, a1, true);
                g.setColour (mc.withAlpha (isEnabled() ? 0.9f : 0.3f));
                g.strokePath (range, juce::PathStrokeType (mw, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
            }
            if (modNow >= 0.0f)
            {
                const float an = -start + span * juce::jlimit (0.0f, 1.0f, modNow);
                const juce::Point<float> pt (cx + std::sin (an) * mr, cy - std::cos (an) * mr);
                const float rr = mw * 0.95f;
                g.setColour (juce::Colours::black.withAlpha (0.65f)); g.fillEllipse (pt.x - rr, pt.y - rr, rr * 2, rr * 2);
                g.setColour (isEnabled() ? mc.brighter (0.55f) : mc.withAlpha (0.4f));
                g.fillEllipse (pt.x - rr * 0.72f, pt.y - rr * 0.72f, rr * 1.44f, rr * 1.44f);
            }
        }
        const auto body = knobR.reduced (th * 1.6f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b3f47), body.getCentreX(), body.getY(), juce::Colour (0xff1c1e23), body.getCentreX(), body.getBottom(), false));
        g.fillEllipse (body);
        g.setColour (juce::Colour (0xff0d0e10)); g.drawEllipse (body, std::max (1.0f, px * 0.4f));
        const float pr = body.getWidth() * 0.42f;
        const auto c = body.getCentre();
        const auto tip = c + juce::Point<float> (std::sin (ang) * pr, -std::cos (ang) * pr);
        g.setColour (juce::Colours::white.withAlpha (isEnabled() ? 0.92f : 0.4f));
        g.drawLine (juce::Line<float> (c + (tip - c) * 0.45f, tip), std::max (1.5f, px * 0.7f));
        return;
    }
    if (! knob && ! fader && modern::appliesTo (*this) && modern::live().polar())
    {
        // (PW.7) a setting on a line of its own: its name and value in a box, the amount along the box's foot (as the mixer's sends and PAN)
        namespace P = modern::polar; const auto& T = modern::live();
        if (rangeLook)
        {
            const auto t = trough().reduced (Theme::px, 0); const auto f = T.label (P::css (13)); const bool en = isEnabled();
            modern::paint::text (g, label.toUpperCase(), getLocalBounds().toFloat(), f, en ? T.text : T.disabledText, juce::Justification::centredLeft);
            modern::paint::text (g, format (value), getLocalBounds().toFloat(), f, en ? P::col::value : T.disabledText, juce::Justification::centredRight);
            const float h = std::max (4.0f, T.s (7)), x = t.getX() + t.getWidth() * juce::jlimit (0.0f, 1.0f, value);
            const auto line = t.withSizeKeepingCentre (t.getWidth(), h);
            g.setColour (P::col::of (0x3b3b3b)); g.fillRoundedRectangle (line, h * 0.5f); g.setColour (P::col::of (0x858585)); g.drawRoundedRectangle (line.reduced (0.5f), h * 0.5f, 1.0f);
            const auto c = P::col::of (0xb291f5).withMultipliedAlpha (en ? 1.0f : 0.4f);
            g.setColour (c); g.fillRoundedRectangle (line.withRight (std::max (line.getX() + h, x)), h * 0.5f);
            g.fillEllipse (juce::Rectangle<float> (T.s (16), T.s (16)).withCentre ({ x, t.getCentreY() }));
            return;
        }
        const auto r = getLocalBounds().toFloat().reduced (0.5f, 1.0f);
        P::field (g, r, T, false);
        if (isMouseOverOrDragging() && isEnabled()) { g.setColour (P::col::of (0x77b8cf)); g.drawRoundedRectangle (r.reduced (0.5f), T.s (3), 1.0f); }
        const auto in = r.reduced (T.s (3), T.s (2)); const float h = std::max (2.0f, T.s (2.5f));
        const auto line = in.withTop (in.getBottom() - h);
        const float at = line.getX() + line.getWidth() * juce::jlimit (0.0f, 1.0f, value), from = bipolar ? line.getCentreX() : line.getX();
        g.setColour (P::col::of (0x3dc6f2).withAlpha (isEnabled() ? 0.95f : 0.35f)); g.fillRect (std::min (from, at), line.getY(), std::max (1.0f, std::abs (at - from)), h);
        if (modLo >= 0.0f)
        {
            const auto mc = modColour.isTransparent() ? T.mod : modColour;
            g.setColour (mc); g.fillRect (line.getX() + line.getWidth() * modLo, line.getY() - h - 1.0f, std::max (2.0f, line.getWidth() * (modHi - modLo)), h);
            if (modNow >= 0.0f) { g.setColour (juce::Colours::white); g.fillRect (line.getX() + line.getWidth() * juce::jlimit (0.0f, 1.0f, modNow) - 1.0f, line.getY() - h - 2.0f, 2.0f, h + 2.0f); }
        }
        const auto f = T.label (std::min (P::css (12), r.getHeight() / T.scale * 0.66f));
        auto a = r.reduced (T.s (6), 0).withTrimmedBottom (T.s (2));
        const auto vt = format (value), nm = label.toUpperCase(); const float vw = juce::GlyphArrangement::getStringWidth (f, vt), nw = juce::GlyphArrangement::getStringWidth (f, nm), room = a.getWidth() - T.s (5);
        const auto ff = vw + nw > room && room > 0 ? f.withHorizontalScale (std::max (0.62f, room / (vw + nw))) : f;
        modern::paint::text (g, vt, a, ff, isEnabled() ? P::col::value : T.disabledText, nm.isEmpty() ? juce::Justification::centred : juce::Justification::centredRight);
        if (nm.isNotEmpty()) modern::paint::text (g, nm, a, ff, isEnabled() ? T.text : T.disabledText, juce::Justification::centredLeft);
        return;
    }
    if (! knob && ! fader && modern::appliesTo (*this))
    {
        modern::State st; st.enabled = isEnabled(); st.hover = isMouseOverOrDragging(); st.pressed = isMouseButtonDown();
        const auto& T = modern::live();
        auto r = getLocalBounds().toFloat();
        if (! getProperties().contains ("prvModern"))
        {
            // (Beta 2) a slider on a page (the mixer's effects, editors): its name left, its value right, the slider between -
            // the same proportions as the retro skins', so nothing it said is lost
            const float pxl = Theme::px;
            auto lab = r.removeFromLeft (pxl * PixelFont::kCellW * labelChars);
            auto val = r.removeFromRight (pxl * PixelFont::kCellW * valueChars);
            const auto lf = T.labelLight (std::min (r.getHeight() * 0.62f, pxl * 7.0f));
            juce::String name = T.caps (label);
            while (name.length() > 3 && juce::GlyphArrangement::getStringWidth (lf, name) > lab.getWidth() - pxl) name = name.dropLastCharacters (1);
            modern::paint::text (g, name, lab, lf, isEnabled() ? T.muted : T.disabledText, juce::Justification::centredLeft, T.letterSpacing);
            auto vf = T.mono (std::min (r.getHeight() * 0.62f, pxl * 7.0f));
            const auto vt = format (value);
            const float vw = juce::GlyphArrangement::getStringWidth (vf, vt);
            if (vw > val.getWidth() - pxl) vf = T.mono (std::max (pxl * 4.0f, vf.getHeight() * (val.getWidth() - pxl) / vw));
            modern::paint::text (g, vt, val, vf, isEnabled() ? T.accent : T.disabledText, juce::Justification::centredRight);
        }
        modern::paint::hslider (g, r.reduced (T.s (10), 0), T, value, st);
        return;
    }
    const float px = Theme::px;
    if (fader && modern::appliesTo (*this))
    {
        // (UI-4) a fader on a modern synth page: the design system's channel and cap (no dB scale: these aren't levels in dB),
        // the modulation's live position as a dot beside it, the name under it - in the same rows as before
        const auto& T = modern::live();
        auto r = getLocalBounds().toFloat();
        const auto lines = knobLines (label, r.getWidth(), px);
        auto names = r.removeFromBottom (px * 9.5f * (float) lines.size());
        modern::State st; st.enabled = isEnabled(); st.hover = isMouseOverOrDragging(); st.pressed = isMouseButtonDown();
        const float w = std::min (r.getWidth(), px * 14.0f);
        const auto channel = r.withSizeKeepingCentre (w, r.getHeight()).reduced (0, px);
        modern::paint::fader (g, channel, T, value, -1.0f, st, false);
        if (modLo >= 0.0f)
            modern::paint::led (g, { channel.getRight() + px * 2.5f, channel.getBottom() - channel.getHeight() * modNow }, px * 2.2f, T, true, T.mod);
        for (const auto& line : lines)
            modern::paint::text (g, T.caps (line), names.removeFromTop (px * 9.5f), T.label (px * 7.0f),
                                 isEnabled() ? T.text : T.disabledText, juce::Justification::centred, T.letterSpacing);
        return;
    }
    if (fader && heritage::materialOn (*this) != nullptr && Theme::panelSkinFor (*this) != nullptr)
    {
        // (Beta 2) HERITAGE: the synth's own slider, drawn in its materials; the name under it in the panel's type
        const auto& M = *heritage::materialOn (*this);
        auto r = getLocalBounds().toFloat();
        const auto lines = knobLines (label, r.getWidth(), px);
        auto names = r.removeFromBottom (px * 9.5f * (float) lines.size());
        heritage::paint::State st; st.enabled = isEnabled(); st.hover = isMouseOverOrDragging(); st.pressed = isMouseButtonDown();
        st.focus = hasKeyboardFocus (false);
        heritage::paint::fader (g, r, value, capFace, capHi, pointer, modLo >= 0.0f ? modNow : -1.0f, st, M, px);
        for (const auto& line : lines)
            heritage::paint::legendText (g, line, names.removeFromTop (px * 9.5f), isEnabled() ? M.ink : M.quiet, px * 8.4f);
        return;
    }
    if (fader)
    {
        // a fader (v1.01 II): its slot, a printed scale either side (0, 5, 10 numbered), the cap; the name under it
        auto r = getLocalBounds().toFloat();
        const auto& P = Theme::palFor (*this);
        const auto* ps = Theme::panelSkinFor (*this);
        PixelFont::PanelType type;
        const auto lines = knobLines (label, r.getWidth(), px);
        auto names = r.removeFromBottom (px * 9.5f * (float) lines.size());
        const float capH = px * 6.0f, capW = std::min (r.getWidth() * 0.5f, px * 10.0f);
        const float top = r.getY() + capH * 0.5f + px, bot = r.getBottom() - capH * 0.5f - px * 2;
        const float cx = r.getCentreX();
        const auto sc = ps != nullptr && ! ps->scale.isTransparent() ? ps->scale : P.ink.withAlpha (0.7f);
        g.setColour (sc);
        for (int k = 0; k <= 10; ++k)
        {
            const float y = bot - (bot - top) * (float) k / 10.0f;
            const float len = k % 5 == 0 ? px * 3.0f : px * 2.0f;
            g.fillRect (cx - capW * 0.5f - px - len, y - px * 0.25f, len, std::max (1.0f, px * (k % 5 == 0 ? 0.6f : 0.4f)));
            g.fillRect (cx + capW * 0.5f + px, y - px * 0.25f, len, std::max (1.0f, px * (k % 5 == 0 ? 0.6f : 0.4f)));
            if (k % 5 == 0 && r.getWidth() > capW + px * 16)
            {
                g.setFont (PixelFont::face (PixelFont::BarlowCondensed, px * 4.2f));
                g.drawText (juce::String (k), juce::Rectangle<float> (cx - capW * 0.5f - px * 11, y - px * 2.5f, px * 6, px * 5), juce::Justification::centredRight);
            }
        }
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (cx - px * 1.2f, top - px, px * 2.4f, bot - top + px * 2, px * 1.2f);
        const float y = bot - (bot - top) * value;
        const juce::Rectangle<float> cap (cx - capW * 0.5f, y - capH * 0.5f, capW, capH);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (cap.translated (0, px * 0.8f), px);
        const auto face = ! capFace.isTransparent() ? capFace : ps != nullptr ? ps->knob : P.ink;
        const auto hi = ! capHi.isTransparent() ? capHi : ps != nullptr ? ps->knobHi : P.faint;
        g.setGradientFill (juce::ColourGradient (hi, cap.getX(), cap.getY(), face, cap.getX(), cap.getBottom(), false));
        g.fillRoundedRectangle (cap, px);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawRoundedRectangle (cap, px, std::max (1.0f, px * 0.3f));
        g.setColour (! pointer.isTransparent() ? pointer : ps != nullptr ? ps->knobPtr : P.paper);
        g.fillRect (cap.getX() + px, cap.getCentreY() - px * 0.4f, cap.getWidth() - px * 2, px * 0.8f);
        if (modLo >= 0.0f)
        {
            g.setColour (Theme::skin.accentMod);
            g.fillEllipse (cx + capW * 0.5f + px * 4.5f, bot - (bot - top) * modNow - px, px * 2, px * 2);
        }
        for (const auto& line : lines)
            PixelFont::drawCentred (g, line, names.removeFromTop (px * 9.5f), px, P.ink);
        return;
    }
    if (knob && modern::appliesTo (*this))
    {
        // (UI-4) a knob on a modern synth page: the design system's knob (value arc, stepped ticks, the modulation range and
        // its live position), the value under it in the mono face and the name under that - in the same rows as before, so
        // the page's layout, hit areas and drag behaviour are unchanged
        const auto& T = modern::live();
        auto r = getLocalBounds().toFloat();
        const float d = std::min (r.getWidth() - px, px * dialPx);
        const juce::Rectangle<float> dial (r.getCentreX() - d * 0.5f, r.getY() + px * 0.5f, d, d);
        modern::State st; st.enabled = isEnabled(); st.hover = isMouseOverOrDragging(); st.pressed = isMouseButtonDown();
        st.focus = hasKeyboardFocus (false);
        // (PW.6) the thick ring outside the dial: the dial gives it its room while something moves the control
        const bool ring = modLo >= 0.0f && T.polar();
        modern::paint::knob (g, ring ? dial.reduced (d * 0.1f) : dial, T, value, false, ring ? -1.0f : modLo, ! ring && modLo >= 0.0f ? modHi : -1.0f, ! ring && modLo >= 0.0f ? modNow : -1.0f,
                             steps > 1 ? steps : 0, st);
        if (ring)
        {
            const float pi = juce::MathConstants<float>::pi, a0 = -pi * 0.75f, span = pi * 1.5f, mw = std::max (3.5f, d * 0.1f), mr = d * 0.5f - mw * 0.5f;
            const auto c = dial.getCentre(); const auto mc = (modColour.isTransparent() ? T.mod : modColour);
            const float lo = a0 + span * juce::jlimit (0.0f, 1.0f, modLo), hi = a0 + span * juce::jlimit (0.0f, 1.0f, modHi);
            juce::Path groove; groove.addCentredArc (c.x, c.y, mr, mr, 0, a0, a0 + span, true);
            g.setColour (juce::Colour (0xff11161c)); g.strokePath (groove, juce::PathStrokeType (mw));
            if (hi - lo > 0.002f) { juce::Path p; p.addCentredArc (c.x, c.y, mr, mr, 0, lo, hi, true); g.setColour (mc.withAlpha (isEnabled() ? 0.92f : 0.35f)); g.strokePath (p, juce::PathStrokeType (mw)); }
            if (modNow >= 0.0f)
            {
                const float an = a0 + span * juce::jlimit (0.0f, 1.0f, modNow), rr = mw * 0.8f;
                const juce::Point<float> pt (c.x + std::sin (an) * mr, c.y - std::cos (an) * mr);
                g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillEllipse (pt.x - rr, pt.y - rr, rr * 2, rr * 2);
                g.setColour (juce::Colour (0xfff2eaff)); g.fillEllipse (pt.x - rr * 0.72f, pt.y - rr * 0.72f, rr * 1.44f, rr * 1.44f);
            }
        }
        if (T.polar() && (modTag.isNotEmpty() || automated)) paintModTag (g, juce::Rectangle<float> (r.getX(), dial.getBottom() - px * 4.0f, r.getWidth(), px * 5.0f));
        auto below = r.withTrimmedTop (d + px * 1.5f);
        if (showValue)
            modern::paint::text (g, format (value), below.removeFromTop (px * 9), T.mono (px * 7.0f),
                                 isEnabled() ? T.accent : T.disabledText, juce::Justification::centred);
        for (const auto& line : knobLines (label, r.getWidth(), px))
            modern::paint::text (g, T.caps (line), below.removeFromTop (px * 9.5f), T.label (px * 7.0f),
                                 isEnabled() ? T.text : T.disabledText, juce::Justification::centred, T.letterSpacing);
        return;
    }
    if (knob)
    {
        // a knob (v1.01 II): a printed scale round it (ticks, the numbers 0 - 10 when there's room), a ridged skirt, the
        // cap lit from the top left with its pointer; the value under it, the name under that
        auto r = getLocalBounds().toFloat();
        const auto& P = Theme::palFor (*this);
        const auto* ps = Theme::panelSkinFor (*this);
        if (ps != nullptr)
            if (const auto* her = heritage::materialOn (*this))
            {
                // (Beta 2) HERITAGE: the synth's own knob in its materials; the value in the display face, the name in the
                // panel's type, both larger than before - in the same rows, so layout, hit areas and dragging are unchanged
                const float d = std::min (r.getWidth() - px, px * dialPx);
                const juce::Rectangle<float> dial (r.getCentreX() - d * 0.5f, r.getY() + px * 0.5f, d, d);
                heritage::paint::State st; st.enabled = isEnabled(); st.hover = isMouseOverOrDragging(); st.pressed = isMouseButtonDown();
                st.focus = hasKeyboardFocus (false);
                heritage::paint::knob (g, dial, value, steps, capFace, capHi, pointer, modLo, modLo >= 0.0f ? modHi : -1.0f,
                                       modLo >= 0.0f ? modNow : -1.0f, st, *her, px);
                auto below = r.withTrimmedTop (d + px * 1.5f);
                if (showValue) heritage::paint::valueText (g, format (value), below.removeFromTop (px * 9), isEnabled() ? her->print : her->quiet, px * 7.2f);
                for (const auto& line : knobLines (label, r.getWidth(), px))
                    heritage::paint::legendText (g, line, below.removeFromTop (px * 9.5f), isEnabled() ? her->ink : her->quiet, px * 8.6f);
                return;
            }
        if (ps == nullptr && Theme::skin.custom())
        {
            // MUTATOR's lit encoder (a clear cap glowing colour A with the value, grip ridges, the value arc, no pointer)
            // or POLAR's dome (a dark dome in a sunken ring, a thin cyan arc, a glowing dot on the rim)
            const auto& K = Theme::skin;
            const float d = std::min (r.getWidth() - px, px * dialPx);
            const juce::Rectangle<float> dial (r.getCentreX() - d * 0.5f, r.getY() + px * 0.5f, d, d);
            const auto c = dial.getCentre();
            const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;   // (from 7 o'clock, clockwise; 0 = 12)
            const float av = a0 + (a1 - a0) * value;
            const float R = d * 0.5f - px * 0.5f;
            auto arc = [&] (float from, float to, float rad, float w, juce::Colour col)
            {
                juce::Path p;
                p.addCentredArc (c.x, c.y, rad, rad, 0.0f, from, to, true);
                g.setColour (col);
                g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            };
            if (K.ledTitles)
            {
                const float w = std::max (2.0f, R * 0.13f);
                arc (a0, a1, R - w * 0.5f, w, K.slot);
                const float from = a0;
                if (std::abs (av - from) > 0.01f)
                {
                    arc (std::min (from, av), std::max (from, av), R - w * 0.5f, w * 2.2f, K.accentSel.withAlpha (0.18f));
                    arc (std::min (from, av), std::max (from, av), R - w * 0.5f, w, K.accentSel);
                    arc (std::min (from, av), std::max (from, av), R - w * 0.5f, std::max (1.0f, w * 0.35f), juce::Colours::white.withAlpha (0.7f));
                }
                const float cr = R * 0.70f;
                g.setColour (juce::Colours::black.withAlpha (0.6f));
                g.fillEllipse (c.x - cr, c.y - cr + px * 0.6f, cr * 2, cr * 2);
                g.setColour (juce::Colour (0xff101010));
                g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
                const float glow = 0.30f + 0.65f * value;
                g.setGradientFill (juce::ColourGradient (K.accentSel.withAlpha (0.95f * glow), c.x, c.y, K.accentSel.withAlpha (0.0f), c.x + cr, c.y, true));
                g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
                g.setColour (juce::Colours::white.withAlpha (0.10f));
                for (int k = 0; k < 48; ++k)
                {
                    const float a = (float) k * juce::MathConstants<float>::twoPi / 48.0f;
                    g.drawLine (c.x + std::sin (a) * cr * 0.83f, c.y - std::cos (a) * cr * 0.83f, c.x + std::sin (a) * cr * 0.98f, c.y - std::cos (a) * cr * 0.98f, 1.0f);
                }
                const float sr = cr * 0.28f;
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.9f * glow), c.x, c.y, K.accentSel.withAlpha (0.15f), c.x + sr, c.y, true));
                g.fillEllipse (c.x - sr, c.y - sr, sr * 2, sr * 2);
                g.setColour (juce::Colours::white.withAlpha (0.10f));
                g.fillEllipse (c.x - cr * 0.7f, c.y - cr * 0.92f, cr * 1.4f, cr * 0.7f);
                if (modLo >= 0.0f)
                {
                    const float m0 = a0 + (a1 - a0) * modLo, m1 = a0 + (a1 - a0) * modHi, mn = a0 + (a1 - a0) * modNow;
                    arc (m0, std::max (m0 + 0.01f, m1), R + px * 0.6f, std::max (1.5f, px * 0.5f), K.accentMod);
                    g.setColour (K.accentMod);
                    g.fillEllipse (c.x + std::sin (mn) * (R + px * 0.6f) - px, c.y - std::cos (mn) * (R + px * 0.6f) - px, px * 2, px * 2);
                }
            }
            else
            {
                // the sunken ring, three tick dots, the cyan arc in the ring, the dome, the dot on its rim
                g.setColour (juce::Colour (0xff0e1117));
                g.fillEllipse (c.x - R, c.y - R, R * 2, R * 2);
                const float w = std::max (1.5f, R * 0.07f);
                const float from = a0;
                if (std::abs (av - from) > 0.01f)
                {
                    arc (std::min (from, av), std::max (from, av), R - w * 1.5f, w * 3.0f, K.accentSel.withAlpha (0.2f));
                    arc (std::min (from, av), std::max (from, av), R - w * 1.5f, w, K.accentSel);
                }
                g.setColour (K.dim);
                for (float a : { a0, (a0 + a1) * 0.5f, a1 })
                    g.fillEllipse (c.x + std::sin (a) * (R + px * 1.2f) - px * 0.45f, c.y - std::cos (a) * (R + px * 1.2f) - px * 0.45f, px * 0.9f, px * 0.9f);
                const float dr = R * 0.74f;
                juce::ColourGradient dg (juce::Colour (0xff4a5262), c.x - dr * 0.3f, c.y - dr * 0.4f, juce::Colour (0xff15181e), c.x + dr, c.y + dr, true);
                dg.addColour (0.5, juce::Colour (0xff2a3039));
                g.setGradientFill (dg);
                g.fillEllipse (c.x - dr, c.y - dr, dr * 2, dr * 2);
                g.setColour (juce::Colour (0xff0b0e13));
                g.drawEllipse (c.x - dr, c.y - dr, dr * 2, dr * 2, std::max (1.0f, px * 0.5f));
                const float dx = c.x + std::sin (av) * dr * 0.78f, dy = c.y - std::cos (av) * dr * 0.78f;
                g.setColour (K.accentSel.withAlpha (0.35f));
                g.fillEllipse (dx - px * 1.3f, dy - px * 1.3f, px * 2.6f, px * 2.6f);
                g.setColour (juce::Colour (0xffe6faff));
                g.fillEllipse (dx - px * 0.6f, dy - px * 0.6f, px * 1.2f, px * 1.2f);
                if (modLo >= 0.0f)
                {
                    const float m0 = a0 + (a1 - a0) * modLo, m1 = a0 + (a1 - a0) * modHi;
                    arc (m0, std::max (m0 + 0.01f, m1), R + px * 0.5f, std::max (1.0f, px * 0.4f), K.accentMod);
                }
            }
            auto below = r.withTrimmedTop (d + px * 1.5f);
            if (showValue) PixelFont::drawCentred (g, format (value), below.removeFromTop (px * 9), px, P.faint);
            for (const auto& line : knobLines (label, r.getWidth(), px))
                PixelFont::drawCentred (g, line, below.removeFromTop (px * 9.5f), px, P.ink);
            return;
        }
        PixelFont::PanelType type;
        const float d = std::min (r.getWidth() - px, px * dialPx);
        const juce::Rectangle<float> dial (r.getCentreX() - d * 0.5f, r.getY() + px * 0.5f, d, d);
        const auto c = dial.getCentre();
        const float a0 = juce::MathConstants<float>::pi * 0.75f, a1 = juce::MathConstants<float>::pi * 2.25f;
        const float av = a0 + (a1 - a0) * value;
        const float fh = std::max (d * 0.1f, 8.0f);
        const bool numbers = d >= 64.0f;
        const float rn = d * 0.5f - fh * 0.5f;
        const float ro = numbers ? d * 0.385f : d * 0.47f;
        const auto sc = ps != nullptr && ! ps->scale.isTransparent() ? ps->scale : P.ink.withAlpha (0.7f);
        const int marks = steps > 1 && steps <= 12 ? steps - 1 : 10;
        for (int k = 0; k <= marks; ++k)
        {
            const float a = a0 + (a1 - a0) * (float) k / (float) marks;
            const bool major = steps > 1 || k % 5 == 0;
            const float ri = ro - (major ? d * 0.065f : d * 0.04f);
            g.setColour (sc);
            g.drawLine (c.x + std::cos (a) * ri, c.y + std::sin (a) * ri, c.x + std::cos (a) * ro, c.y + std::sin (a) * ro, std::max (1.0f, d * (major ? 0.028f : 0.02f)));
            if (numbers && steps <= 1 && k % 2 == 0)
            {
                g.setFont (PixelFont::face (PixelFont::BarlowCondensed, fh));
                g.drawText (juce::String (k), juce::Rectangle<float> (c.x + std::cos (a) * rn - fh, c.y + std::sin (a) * rn - fh * 0.55f, fh * 2, fh * 1.1f), juce::Justification::centred);
            }
        }
        const float rs = ro - d * 0.09f, rc = rs * 0.76f;
        // the skirt: dark, ridged, a shadow under it
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillEllipse (c.x - rs, c.y - rs + d * 0.03f, rs * 2, rs * 2);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a3e), c.x, c.y - rs, juce::Colour (0xff0a0a0b), c.x, c.y + rs, false));
        g.fillEllipse (c.x - rs, c.y - rs, rs * 2, rs * 2);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        for (int k = 0; k < 36; ++k)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) k / 36.0f + av;
            g.drawLine (c.x + std::cos (a) * rc * 1.03f, c.y + std::sin (a) * rc * 1.03f, c.x + std::cos (a) * rs * 0.98f, c.y + std::sin (a) * rs * 0.98f, std::max (1.0f, d * 0.012f));
        }
        // the cap
        const auto face = ! capFace.isTransparent() ? capFace : ps != nullptr ? ps->knob : P.ink;
        const auto hi = ! capHi.isTransparent() ? capHi : ps != nullptr ? ps->knobHi : P.faint;
        juce::ColourGradient cg (hi, c.x - rc * 0.35f, c.y - rc * 0.45f, face, c.x + rc, c.y + rc, true);
        cg.addColour (0.55, face);
        cg.addColour (1.0, face.darker (0.7f));
        g.setGradientFill (cg);
        g.fillEllipse (c.x - rc, c.y - rc, rc * 2, rc * 2);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawEllipse (c.x - rc, c.y - rc, rc * 2, rc * 2, std::max (1.0f, d * 0.015f));
        // the pointer: across the cap to the skirt's edge
        g.setColour (! pointer.isTransparent() ? pointer : ps != nullptr ? ps->knobPtr : P.paper);
        g.drawLine (c.x + std::cos (av) * rc * 0.15f, c.y + std::sin (av) * rc * 0.15f, c.x + std::cos (av) * rs * 0.96f, c.y + std::sin (av) * rs * 0.96f, std::max (2.0f, d * 0.06f));
        if (modLo >= 0.0f)
        {
            // modulated: where it is now, a dot in the modulation colour on the scale
            const float an = a0 + (a1 - a0) * modNow;
            g.setColour (Theme::skin.accentMod);
            g.fillEllipse (c.x + std::cos (an) * ro - px * 1.4f, c.y + std::sin (an) * ro - px * 1.4f, px * 2.8f, px * 2.8f);
        }
        // the value under it, the name under that (never cut: up to two lines)
        auto below = r.withTrimmedTop (d + px * 1.5f);
        if (showValue) PixelFont::drawCentred (g, format (value), below.removeFromTop (px * 9), px, ps != nullptr && ! ps->scale.isTransparent() ? ps->scale : P.faint);
        for (const auto& line : knobLines (label, r.getWidth(), px))
            PixelFont::drawCentred (g, line, below.removeFromTop (px * 9.5f), px, P.ink);
        return;
    }
    auto r = getLocalBounds().toFloat();
    const auto& P = Theme::palFor (*this);
    if (Theme::skin.custom() && Theme::panelSkinFor (*this) == nullptr)
    {
        // MUTATOR: a navy slot, the fill colour A to B with a glow, a white round thumb.
        // POLAR: a thin dark slot, the fill blue to cyan with a glow, a metal thumb with a glowing line set in it
        const auto& K = Theme::skin;
        PixelFont::drawLeft (g, label, r, px, P.faint);
        auto t = trough();
        const bool mut = K.ledTitles;
        const float sh = mut ? std::max (3.0f, px * 2.6f) : std::max (2.0f, px * 1.3f);
        const juce::Rectangle<float> slot (t.getX() + px, t.getCentreY() - sh * 0.5f, t.getWidth() - px * 2, sh);
        g.setColour (mut ? K.slot : juce::Colour (0xff07090c));
        g.fillRoundedRectangle (slot, sh * 0.5f);
        const float xv = slot.getX() + slot.getWidth() * value;
        const auto c0 = mut ? K.accentSel : juce::Colour (0xff1a7fd6), c1 = mut ? K.accentB : juce::Colour (0xff36d0ff);
        if (value > 0.0f)
        {
            auto fill = slot.withRight (xv);
            Theme::softGlow (g, fill, sh * 0.5f, c1, px * 1.2f, 0.45f);
            g.setGradientFill (juce::ColourGradient (c0, slot.getX(), 0, c1, std::max (slot.getX() + 1.0f, xv), 0, false));
            g.fillRoundedRectangle (fill, sh * 0.5f);
        }
        if (modLo >= 0.0f)
        {
            g.setColour (K.accentMod.withAlpha (0.8f));
            g.fillRect (juce::Rectangle<float> (slot.getX() + slot.getWidth() * modLo, slot.getBottom() + px * 0.6f, std::max (px, slot.getWidth() * (modHi - modLo)), px * 0.8f));
            g.fillEllipse (slot.getX() + slot.getWidth() * modNow - px, slot.getBottom() + px * 0.2f, px * 2, px * 2);
        }
        if (mut)
        {
            const float d = std::min (px * 5.3f, (float) getHeight() - 2.0f);
            const juce::Rectangle<float> thumb (xv - d * 0.5f, slot.getCentreY() - d * 0.5f, d, d);
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillEllipse (thumb.translated (0, px * 0.5f));
            g.setGradientFill (juce::ColourGradient (juce::Colours::white, thumb.getCentreX(), thumb.getY(), juce::Colour (0xffd8dde2), thumb.getCentreX(), thumb.getBottom(), false));
            g.fillEllipse (thumb);
        }
        else
        {
            const float tw = std::max (4.0f, px * 4.0f), th = std::min (px * 8.6f, (float) getHeight() - 2.0f);
            const juce::Rectangle<float> thumb (xv - tw * 0.5f, slot.getCentreY() - th * 0.5f, tw, th);
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillRoundedRectangle (thumb.translated (0, px * 0.5f), px * 0.6f);
            juce::ColourGradient mg (juce::Colour (0xffc9ced6), thumb.getX(), 0, juce::Colour (0xff7d8591), thumb.getRight(), 0, false);
            mg.addColour (0.45, juce::Colour (0xffeef1f5));
            g.setGradientFill (mg);
            g.fillRoundedRectangle (thumb, px * 0.6f);
            g.setColour (juce::Colour (0xff0b0e13));
            g.drawRoundedRectangle (thumb, px * 0.6f, 1.0f / Theme::deviceScale);
            const juce::Rectangle<float> line (thumb.getCentreX() - std::max (1.0f, px * 0.35f), thumb.getY() + th * 0.2f, std::max (2.0f, px * 0.7f), th * 0.6f);
            Theme::softGlow (g, line, 1.0f, K.accentSel, px * 1.2f, 0.6f);
            g.setColour (K.accentSel);
            g.fillRect (line);
        }
        PixelFont::drawLeft (g, format (value), r.withLeft (t.getRight() + px * 2), px, P.ink);
        return;
    }
    PixelFont::drawLeft (g, label, r, px, P.ink);
    auto t = trough();
    g.setColour (P.paper);
    g.fillRect (t);
    Theme::bevel (g, t, false, std::max (1.0f, px * 0.5f), P);
    auto fill = t.reduced (px).withWidth ((t.getWidth() - px * 2) * value);
    g.setColour (P.ink);
    g.fillRect (fill);
    if (modLo >= 0.0f)
    {
        // modulated: an orange band for its range along the bottom, and a line where it is now
        const juce::Colour accent = Theme::skin.accentMod;
        auto in = t.reduced (px);
        const float x0 = in.getX() + in.getWidth() * modLo, x1 = in.getX() + in.getWidth() * modHi;
        g.setColour (accent);
        g.fillRect (juce::Rectangle<float> (x0, in.getBottom() - px * 2.5f, std::max (px, x1 - x0), px * 2.5f));
        const float xn = in.getX() + in.getWidth() * modNow;
        g.setColour (juce::Colours::black);
        g.fillRect (juce::Rectangle<float> (xn - px * 1.5f, in.getY(), px * 3.0f, in.getHeight()));
        g.setColour (accent);
        g.fillRect (juce::Rectangle<float> (xn - px * 0.75f, in.getY(), px * 1.5f, in.getHeight()));
    }
    PixelFont::drawLeft (g, format (value), r.withLeft (t.getRight() + px * 2), px, P.ink);
}

void PixSlider::setFromX (float x)
{
    auto t = trough().reduced (Theme::px);
    setValue ((x - t.getX()) / std::max (1.0f, t.getWidth()), true);
}

void PixSlider::paintModTag (juce::Graphics& g, juce::Rectangle<float> r)
{
    const auto& T = modern::live();
    const float h = r.getHeight() * 0.98f;
    auto f = T.label (h / T.scale);
    const juce::String s = (automated ? juce::String ("AUTO") : juce::String()) + (automated && modTag.isNotEmpty() ? "  " : "") + modTag;
    const float w = juce::GlyphArrangement::getStringWidth (f, s);
    if (w > r.getWidth() && w > 0) f = T.label (std::max (0.62f * h, h * r.getWidth() / w) / T.scale);
    const float wAuto = automated ? juce::GlyphArrangement::getStringWidth (f, modTag.isNotEmpty() ? "AUTO  " : "AUTO") : 0.0f, all = std::min (r.getWidth(), juce::GlyphArrangement::getStringWidth (f, s));
    auto a = r.withSizeKeepingCentre (all + 4.0f, r.getHeight());
    g.setColour (juce::Colour (0xff1b212b).withAlpha (0.85f)); g.fillRoundedRectangle (a, 2.0f);   // (over the dial's open foot: readable on anything)
    a.reduce (2.0f, 0);
    if (automated) modern::paint::text (g, "AUTO", a.removeFromLeft (wAuto), f, juce::Colour (0xffffc45c), juce::Justification::centredLeft);
    if (modTag.isNotEmpty()) modern::paint::text (g, modTag, a, f, modColour.isTransparent() ? T.mod : modColour, juce::Justification::centredLeft);
}

bool PixSlider::inRing (juce::Point<float> p) const
{
    if (! modern::appliesTo (*this) || ! knob || fader) return false;
    const auto& T = modern::live();
    if (T.polar())
    {
        // (PW.7) the band the drawing puts its ring on: from the face's edge outwards
        if (! rotary && modLo < 0.0f) return false;
        const auto o = polarDial().dial; const float q = p.getDistanceFrom (o.getCentre()), rr = modern::polar::ringRadius (o.getWidth(), T);
        return q >= rr * 0.78f && q <= rr + T.s (8);
    }
    const float px = Theme::px;
    auto a = getLocalBounds().toFloat();
    if (! rotary)   // (PW.6: a synth page's knob - its ring is there once something moves it)
    {
        if (! T.polar() || modLo < 0.0f) return false;
        const float dd = std::min (a.getWidth() - px, px * dialPx), q = p.getDistanceFrom ({ a.getCentreX(), a.getY() + px * 0.5f + dd * 0.5f });
        return q >= dd * 0.36f && q <= dd * 0.5f + px * 2.5f;
    }
    float d;
    if (nameBelow)
    {
        const float maxD = px * dialPx;
        const float th = nameTextH > 0 ? nameTextH : moduleTextH (std::min (maxD, a.getWidth()));
        const float rowH = T.s (th) * 1.3f;
        a.removeFromBottom (rowH * 2.0f + T.s (3));
        d = std::min (maxD, std::max (8.0f, std::min (a.getWidth(), a.getHeight())));
    }
    else
    {
        const float nameH = std::min (a.getHeight() * 0.24f, px * 8.0f);
        a.removeFromTop (nameH);
        a.removeFromBottom (nameH * 1.15f + px * 1.5f);
        if (modTag.isNotEmpty() || automated) a.removeFromBottom (px * 5.0f);
        d = std::min (px * dialPx, std::max (8.0f, std::min (a.getWidth(), a.getHeight()) * 0.9f));
    }
    const float r = p.getDistanceFrom (a.getCentre()), R = d * 0.5f;
    return r >= R * 0.62f && r <= R + px * 3.0f;   // (the ring and just outside it: the reach's arc; inside: the dial)
}

void PixSlider::mouseDown (const juce::MouseEvent& e)
{
    if (onRightClick && e.mods.isPopupMenu()) { rightDown = true; onRightClick(); return; }
    rightDown = false;
    ringDragging = onRingDrag != nullptr && knob && inRing (e.position);   // (MOD-V4 B: the ring - a modulation depth, not the value)
    ringFirst = ringDragging;
    if (ringDragging) return;
    if (onDragStart) onDragStart();
    // a click in the trough jumps there; dragging then moves relative to that, calmly (a knob: it only turns)
    if (! knob && trough().contains (e.position) && ! e.mods.isShiftDown()) setFromX (e.position.x);
    dragStartValue = value;
    DragReadout::show (*this, label + " " + format (value));
}

void PixSlider::mouseDrag (const juce::MouseEvent& e)
{
    if (rightDown) return;
    if (ringDragging)
    {
        const float total = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / (Theme::px * 75.0f) * (e.mods.isShiftDown() ? 0.1f : 1.0f);
        const juce::String said = onRingDrag ? onRingDrag (total, ringFirst) : juce::String();
        if (said.isEmpty() && ringFirst)
        {
            // (no dock source here) the press turns the knob after all
            ringDragging = false;
            if (onDragStart) onDragStart();
            dragStartValue = value;
        }
        else
        {
            ringFirst = false;
            DragReadout::show (*this, said);
            repaint();
            return;
        }
    }
    auto t = trough().reduced (Theme::px);
    const float fine = e.mods.isShiftDown() ? 0.1f : 1.0f;   // Shift: fine
    if (fader)   // (a fader: up and down, its travel the length of the slot)
        setValue (dragStartValue - (float) e.getDistanceFromDragStartY() / std::max (1.0f, (float) getHeight() - Theme::px * 20.0f) * fine, true);
    else if (knob)   // (a knob: up turns it up, as far again sideways; 200 points a full turn)
        setValue (dragStartValue + (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / (Theme::px * (steps > 1 ? 18.0f * (float) std::min (steps, 12) : 75.0f)) * fine, true);
    else
        setValue (dragStartValue + e.getDistanceFromDragStartX() / std::max (1.0f, t.getWidth()) * fine, true);
    DragReadout::show (*this, label + " " + format (value));
}

void PixSlider::mouseUp (const juce::MouseEvent&) { DragReadout::hide(); ringDragging = false; }

void PixSlider::mouseDoubleClick (const juce::MouseEvent&)
{
    if (onDoubleClick) onDoubleClick();
    else setValue (defaultValue, true);
}

void PixSlider::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (wheelScrollsPage) { juce::Component::mouseWheelMove (e, w); return; }
    WheelSteps steps { wheelAccum, 10.0f };
    const int n = steps (w);
    wheelAccum = steps.accum;
    if (n == 0) return;
    if (onDragStart) onDragStart();
    setValue (value - n * (e.mods.isShiftDown() ? 0.002f : 0.01f), true);
}

// ---------------------------------------------------------------------------
bool paintModernFold (juce::Graphics& g, juce::Component& c, const juce::String& title)
{
    if (! modern::appliesTo (c)) return false;
    // a folded panel: the plate's title row alone, a key to open it
    const auto& t = modern::live();
    auto r = c.getLocalBounds().toFloat().reduced (t.polar() ? 0.0f : t.s (2));
    if (t.polar()) modern::polar::panel (g, r, t); else modern::paint::plate (g, r, t, {});
    const auto f = t.polar() ? t.label (modern::polar::css (16)) : t.label (17.5f);
    modern::paint::text (g, juce::String::fromUTF8 ("\xe2\x96\xb8  ") + t.caps (title.substring (0, 1) + title.substring (1).toLowerCase()),
                         r.reduced (t.s (t.polar() ? 9 : 16), 0), f, c.isMouseOver() ? t.text : t.muted, juce::Justification::centredLeft);
    return true;
}

void PixLabel::paint (juce::Graphics& g)
{
    if (modern::appliesTo (*this))
    {
        // (UI-2) the status read-out: right-aligned, muted; long messages step down in size, then end in "..."
        const auto& t = modern::live();
        auto f = t.polar() ? t.label (21) : t.labelLight (16);
        const float minH = f.getHeight() * 0.72f;
        while (f.getHeight() > minH && juce::GlyphArrangement::getStringWidth (f, text) > (float) getWidth()) f = f.withHeight (f.getHeight() * 0.95f);
        g.setColour (colour.isTransparent() ? t.muted : colour);
        if (modernLines > 1)
        {
            // (POLAR Design A R2) in the title row: a long message takes a second line before it is made smaller or cut
            f = (t.polar() ? t.label (modern::polar::css (11)) : t.labelLight (15));
            g.setFont (f);
            g.drawFittedText (text, getLocalBounds(), juce::Justification::centredRight, modernLines, 0.85f);
            return;
        }
        g.setFont (f);
        g.drawText (text, getLocalBounds(), centre ? juce::Justification::centred : juce::Justification::centredRight, true);
        return;
    }
    float px = Theme::px * textScale;
    while (px > 1.5f && PixelFont::textWidth (text, px) > (float) getWidth()) px -= 0.5f;
    const auto c = (colour.isTransparent() || colour == Theme::ink) ? Theme::palFor (*this).ink : colour;   // (the page's text colour)
    if (centre) PixelFont::drawCentred (g, text, getLocalBounds().toFloat(), px, c);
    else        PixelFont::drawLeft (g, text, getLocalBounds().toFloat(), px, c);
}
} // namespace prv::ui

namespace prv::ui
{
// ---------------------------------------------------------------- the drag readout
void DragReadout::show (juce::Component& from, const juce::String& t)
{
    auto* r = instance;
    auto* parent = r != nullptr ? r->getParentComponent() : nullptr;
    if (parent == nullptr || ! parent->isParentOf (&from)) return;
    r->text = t.trim().toUpperCase();
    const float px = Theme::px;
    const int w = (int) std::ceil (PixelFont::textWidth (r->text, px) + px * 4);
    const int h = (int) std::ceil (px * (PixelFont::kCellH + 5));
    const auto area = parent->getLocalArea (&from, from.getLocalBounds());
    int x = area.getCentreX() - w / 2;
    int y = area.getY() - h - (int) px;
    if (y < 0) y = area.getBottom() + (int) px;                    // (no room above: below it)
    x = juce::jlimit (0, std::max (0, parent->getWidth() - w), x);
    y = juce::jlimit (0, std::max (0, parent->getHeight() - h), y);
    r->setBounds (x, y, w, h);
    r->setVisible (true);
    r->toFront (false);
    r->repaint();
}

void DragReadout::hide()
{
    if (instance != nullptr) instance->setVisible (false);
}

void DragReadout::paint (juce::Graphics& g)
{
    const auto& P = Theme::lightPalette();
    auto r = getLocalBounds().toFloat();
    g.setColour (P.ink);
    g.fillRect (r);                                               // (a hard edge, like a Workbench requester)
    r = r.reduced (std::max (1.0f, Theme::snap (Theme::px * 0.5f)));
    g.setColour (P.paper);
    g.fillRect (r);
    PixelFont::drawCentred (g, text, r, Theme::px, P.ink);
}

// ---------------------------------------------------------------------------
LeverSwitch::LeverSwitch (const juce::String& n, juce::StringArray o) : options (std::move (o)), name (n) {}

float LeverSwitch::lineH() const { return Theme::px * 8.5f; }

int LeverSwitch::preferredWidth (float px) const
{
    PixelFont::PanelType type;
    float w = 0;
    for (const auto& o : options) w = std::max (w, PixelFont::labelWidth (o, px));
    return (int) std::ceil (std::max (px * 7 + px * 2 + w, PixelFont::labelWidth (name, px)) + px * 2);
}

int LeverSwitch::preferredHeight (float px) const { return (int) std::ceil (px * 8.5f * (float) options.size() + px * 2 + px * 9.5f); }

juce::Rectangle<float> LeverSwitch::polarKey (int k) const
{
    // its settings one under another, centred where a dial would be, its name where a dial's name is
    const auto& T = modern::live();
    const int n = std::max (1, options.size());
    const float names = T.s (modern::polar::css (14) * 1.18f) * 2.0f, gap = T.s (3), room = (float) getHeight() - names;
    const float kh = juce::jlimit (T.s (15), T.s (26), (room - gap * (float) (n - 1)) / (float) n), w = std::min ((float) getWidth() - T.s (6), T.s (104));
    const float y0 = std::max (0.0f, (room - kh * (float) n - gap * (float) (n - 1)) * 0.5f);
    return { ((float) getWidth() - w) * 0.5f, y0 + (kh + gap) * (float) k, w, kh };
}

int LeverSwitch::pickAt (float y) const
{
    if (modern::appliesTo (*this) && modern::live().polar())
    {
        for (int k = 0; k < options.size(); ++k) if (y < polarKey (k).getBottom() + 1.5f) return k;
        return std::max (0, options.size() - 1);
    }
    return juce::jlimit (0, std::max (0, options.size() - 1), (int) ((y - Theme::px) / lineH()));
}

void LeverSwitch::paint (juce::Graphics& g)
{
    const float px = Theme::px;
    if (modern::appliesTo (*this))
    {
        // (UI-4) on a modern synth page: a vertical segmented selector - one key per setting, the chosen one lit - in the
        // lever's own rows (pickAt is unchanged), the name under it
        const auto& T = modern::live();
        if (T.polar())
        {
            modern::State ps; ps.enabled = isEnabled();
            for (int k = 0; k < options.size(); ++k) { ps.hover = isMouseOver() && polarKey (k).contains (getMouseXYRelative().toFloat()); modern::polar::key (g, polarKey (k), T, options[k].toUpperCase(), k == selected, modern::KeyKind::Normal, ps, 0); }
            const float ny = polarKey (options.size() - 1).getBottom() + T.s (4);
            modern::paint::text (g, name.toUpperCase(), { 0.0f, ny, (float) getWidth(), T.s (20) }, T.label (modern::polar::css (14)), isEnabled() ? T.text : T.disabledText, juce::Justification::centred);
            return;
        }
        const float lh = lineH();
        const auto w = std::min ((float) getWidth() - px * 2, std::max (px * 24.0f, (float) preferredWidth (px)));
        const float x0 = ((float) getWidth() - w) * 0.5f;
        modern::State st; st.enabled = isEnabled(); st.hover = isMouseOver();
        for (int k = 0; k < options.size(); ++k)
        {
            const juce::Rectangle<float> key (x0, px + lh * (float) k, w, lh);
            modern::paint::key (g, key.reduced (0, px * 0.4f), T, T.caps (options[k]), k == selected, modern::KeyKind::Normal, st, px * 6.0f);
        }
        modern::paint::text (g, T.caps (name), { 0.0f, px + lh * (float) options.size() + px, (float) getWidth(), px * 9.5f },
                             T.label (px * 7.0f), T.text, juce::Justification::centred, T.letterSpacing);
        return;
    }
    if (const auto* her = Theme::panelSkinFor (*this) != nullptr ? heritage::materialOn (*this) : nullptr)
    {
        // (Beta 2) HERITAGE: the toggle in its bushing, its settings printed beside it (the one chosen lit), the name under
        const float lh = lineH();
        const int n = std::max (1, options.size());
        const float x0 = (getWidth() - (float) preferredWidth (px)) * 0.5f + px;
        const juce::Rectangle<float> slot (x0, px, px * 6, lh * (float) n);
        heritage::paint::State st; st.enabled = isEnabled(); st.hover = isMouseOver(); st.focus = hasKeyboardFocus (false);
        heritage::paint::lever (g, slot, n, selected, st, *her, px);
        for (int k = 0; k < options.size(); ++k)
        {
            const juce::Rectangle<float> row (slot.getRight() + px * 2, slot.getY() + lh * (float) k, (float) getWidth() - slot.getRight() - px * 2, lh);
            if (k == selected)
            {
                g.setColour (her->led.withAlpha (0.9f));
                g.fillEllipse (row.getX(), row.getCentreY() - px, px * 2, px * 2);
            }
            heritage::paint::legendText (g, options[k], row.withTrimmedLeft (px * 3), k == selected ? her->ink : her->quiet, px * 8.2f,
                                         juce::Justification::centredLeft);
        }
        heritage::paint::legendText (g, name, { 0.0f, slot.getBottom() + px, (float) getWidth(), px * 9.5f }, her->ink, px * 8.6f);
        return;
    }
    const auto& P = Theme::palFor (*this);
    const auto* ps = Theme::panelSkinFor (*this);
    PixelFont::PanelType type;
    const float lh = lineH();
    const int n = std::max (1, options.size());
    const float x0 = (getWidth() - (float) preferredWidth (px)) * 0.5f + px;
    // the slot, then the bat at the setting chosen
    const juce::Rectangle<float> slot (x0, px, px * 6, lh * (float) n);
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (slot, px * 3);
    g.setColour (juce::Colours::white.withAlpha (0.15f));
    g.drawRoundedRectangle (slot, px * 3, std::max (1.0f, px * 0.4f));
    const juce::Rectangle<float> bat (slot.getX() + px, slot.getY() + lh * (float) selected + px * 0.6f, px * 4, lh - px * 1.2f);
    juce::ColourGradient cg (juce::Colour (0xff8d9096), bat.getX(), 0, juce::Colour (0xff6b6e74), bat.getRight(), 0, false);
    cg.addColour (0.4, juce::Colours::white);
    g.setGradientFill (cg);
    g.fillRoundedRectangle (bat, px * 1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (bat, px * 1.5f, std::max (1.0f, px * 0.3f));
    const auto on = ps != nullptr ? ps->knobArc : Theme::skin.custom() ? Theme::skin.accentSel : P.pressed;
    for (int k = 0; k < options.size(); ++k)
        PixelFont::drawLeft (g, options[k], { slot.getRight() + px * 2, slot.getY() + lh * (float) k, (float) getWidth(), lh }, px, k == selected ? on : P.ink);
    PixelFont::drawCentred (g, name, { 0.0f, slot.getBottom() + px, (float) getWidth(), px * 9.5f }, px, P.ink);
}

void LeverSwitch::mouseDown (const juce::MouseEvent& e)
{
    if (onRightClick && e.mods.isPopupMenu()) { onRightClick(); return; }
    const int k = pickAt (e.position.y);
    if (k != selected && onPick) onPick (k);
}

void LeverSwitch::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    const int k = pickAt (e.position.y);
    if (k != selected && onPick) onPick (k);
}

} // namespace prv::ui
