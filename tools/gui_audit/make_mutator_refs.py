#!/usr/bin/env python3
"""MUTATOR modernisation: visual references for review (checkpoint 8, review s10). Nothing in the app changes.

    python3 tools/gui_audit/make_mutator_refs.py <outDir>

Inputs are the checkpoint 7 renders of the app as it is (tools/gui_audit, Linux headless, 1440 x 940):
    docs/engineering/evidence/beta3_1_cp7_2026-12-10/pg020/after_mutator_1440x940_main.jpg
    docs/engineering/evidence/beta3_1_cp7_2026-12-10/pg020/after_polar_1440x940_main.jpg
Outputs:
    mutator_vs_polar_r2_annotated.png   both renders side by side, the differences numbered M1-M7 (MUTATOR_MODERNISATION_SPEC.md)
    mutator_option_b_mockup.png         a PIXEL MOCK-UP composited from the MUTATOR render (not a render of code): option B -
                                        the output row folded into the toolbar and the title row, as POLAR revision 2 does,
                                        and the height it frees given to the pattern and the instrument list
"""
import os
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.join(os.path.dirname(__file__), "..", "..")
EV = os.path.join(ROOT, "docs/engineering/evidence/beta3_1_cp7_2026-12-10/pg020")
FONTS = os.path.join(ROOT, "Resources/fonts")
BOLD = os.path.join(FONTS, "Montserrat-Bold.ttf")
MONO = os.path.join(FONTS, "JetBrainsMono-Bold.ttf")
CALLOUT = (255, 212, 0)      # high-contrast yellow on the dark skins, black text
INK = (0, 0, 0)


def font(path, size):
    return ImageFont.truetype(path, size)


def tag(d, x, y, text, size=26):
    f = font(BOLD, size)
    w = d.textlength(text, font=f)
    d.rounded_rectangle([x, y, x + w + 16, y + size + 12], radius=6, fill=CALLOUT, outline=INK, width=2)
    d.text((x + 8, y + 4), text, font=f, fill=INK)


def box(d, r, label, lx=None, ly=None):
    d.rectangle(r, outline=CALLOUT, width=4)
    tag(d, lx if lx is not None else r[0] + 4, ly if ly is not None else r[1] - 40, label)


# the regions (1440 x 940 renders), MUTATOR and POLAR revision 2
M = {
    "M1": (4, 784, 1436, 882),     # output row: AUDIO, L / R meters, SEP, VOL
    "M2": (4, 884, 1044, 936),     # bottom toolbar (no RADIO)
    "M3": (456, 106, 1120, 150),   # transport values with - / + keys
    "M4": (536, 56, 1246, 102),    # top row: SAVE MOD, RENDER WAV, MORE
    "M5": (14, 164, 592, 194),     # section header: dot, left aligned
    "M6": (604, 160, 1432, 662),   # pattern: rows 004-022 visible
    "M7": (694, 170, 1394, 232),   # track names, mixed case
}
P = {
    "M1": (996, 56, 1436, 104),    # master level and meter in the title rows; AUDIO in the toolbar
    "M2": (4, 886, 1300, 936),     # toolbar with AUDIO and RADIO
    "M3": (440, 106, 1000, 150),   # values as wells
    "M4": (536, 56, 890, 104),
    "M5": (14, 166, 592, 198),     # centred caps header with rules
    "M6": (604, 160, 1432, 762),   # pattern: rows 000-023 visible
    "M7": (694, 170, 1394, 232),
}
LEGEND = [
    ("M1", "Output row: MUTATOR gives AUDIO, meters, SEP and VOL two rows; POLAR r2: AUDIO in the toolbar, level in the title"),
    ("M2", "Bottom toolbar: POLAR r2 has AUDIO first and RADIO as a permanent key (PG-016); MUTATOR has neither"),
    ("M3", "Transport values: MUTATOR - / + keys either side (large targets); POLAR r2 single wells"),
    ("M4", "Top row: MUTATOR shows SAVE MOD, RENDER WAV and MORE; POLAR r2 keeps them in the menu"),
    ("M5", "Section headers: MUTATOR's status dot, left aligned (identity, kept); POLAR r2 centred caps with rules"),
    ("M6", "Pattern height: MUTATOR shows 19 rows, POLAR r2 24 at the same window size"),
    ("M7", "Track names: MUTATOR mixed case (Montserrat), POLAR r2 caps (Barlow) - identity, kept"),
]


def annotated(out):
    mut = Image.open(os.path.join(EV, "after_mutator_1440x940_main.jpg")).convert("RGB")
    pol = Image.open(os.path.join(EV, "after_polar_1440x940_main.jpg")).convert("RGB")
    for img, regions in ((mut, M), (pol, P)):
        d = ImageDraw.Draw(img)
        for k, r in regions.items():
            d.rectangle(r, outline=CALLOUT, width=5)
            tag(d, r[0] + 4, r[1] + 4, k, 30)   # (inside its own box, top left: never over another box)
    s = 0.62
    mw, mh = int(1440 * s), int(940 * s)
    sheet = Image.new("RGB", (2 * mw + 60, mh + 130 + 46 * len(LEGEND) + 30), (255, 255, 255))
    d = ImageDraw.Draw(sheet)
    d.text((20, 18), "MUTATOR (today, left) against POLAR revision 2 (approved provisionally, right) - Linux renders, 1440 x 940",
           font=font(BOLD, 30), fill=INK)
    sheet.paste(mut.resize((mw, mh), Image.LANCZOS), (20, 70))
    sheet.paste(pol.resize((mw, mh), Image.LANCZOS), (40 + mw, 70))
    y = mh + 100
    for k, text in LEGEND:
        tag(d, 20, y, k, 24)
        d.text((90, y + 6), text, font=font(BOLD, 24), fill=INK)
        y += 46
    sheet.save(os.path.join(out, "mutator_vs_polar_r2_annotated.png"), optimize=True)


def option_b(out):
    src = Image.open(os.path.join(EV, "after_mutator_1440x940_main.jpg")).convert("RGB")
    W, H = src.size
    gain = 99                                  # the two output rows (y 784-882), as three instrument rows of 33 px
    img = Image.new("RGB", (W, H), src.getpixel((300, 160)))
    img.paste(src.crop((0, 0, W, 784)), (0, 0))
    d = ImageDraw.Draw(img)
    # right side: the pattern panel grows by 'gain'; its bottom edge and the spectrum box move down
    img.paste(src.crop((600, 656, W, 784)), (600, 656 + gain))
    pitch, first = 403.0 / 18.0, 243.5 - 403.0 / 36.0          # rows 004-022: 18 pitches; the top edge of row 004
    edge = lambda k: int(round(first + k * pitch))             # the top edge of the k-th visible row (k = 0: 004)
    a, b = edge (11), edge (15)                                # rows 015-018, copied whole, without the scroll bar
    img.paste(src.crop((604, a, 1392, b)), (604, edge (19)))
    img.paste(src.crop((604, 648, 1392, 656 + gain - (edge (23) - edge (19)) - 8)), (604, edge (23)))   # (the panel's plain bottom under row 026)
    fm = font(MONO, 11)
    for i in range(4):
        y0, y1 = edge (19 + i), edge (20 + i)
        bg = img.getpixel((660, (y0 + y1) // 2))
        d.rectangle([636, y0 + 3, 672, y1 - 3], fill=bg)
        d.text((643, y0 + 5), "%03d" % (23 + i), font=fm, fill=(120, 132, 150))
    # the scroll bar column: plain track over the new height, its down key at the new bottom
    track = src.crop((1392, 460, 1430, 460 + gain))                 # (below the position key: plain track)
    img.paste(track, (1392, 620))
    img.paste(src.crop((1392, 620, 1430, 656)), (1392, 620 + gain))
    # left side: the instrument list grows by three rows (03-05); its controls and its bottom edge move down
    img.paste(src.crop((0, 646, 600, 784)), (0, 646 + gain))
    row = src.crop((26, 612, 572, 645))
    for i, name in enumerate(("03 HAT", "04 STAB", "05 VOX")):
        y = 646 + i * 33
        img.paste(row, (26, y))
        bg = img.getpixel((200, y + 16))
        d.rectangle([34, y + 4, 480, y + 30], fill=bg)
        d.text((40, y + 6), name, font=font(MONO, 18), fill=(222, 228, 236))
    # the bottom toolbar: AUDIO first (MUTATOR's own dropdown), the keys after it, RADIO permanent before MORE
    bar = src.crop((0, 882, W, H))
    img.paste(Image.new("RGB", (W, H - 882), src.getpixel((1100, 920))), (0, 882))
    img.paste(src.crop((8, 790, 218, 832)), (8, 889))
    img.paste(bar.crop((0, 0, 828, H - 882)), (226, 882))            # FOLLOW ... REC AUTO
    rx = 226 + 828 + 6
    img.paste(src.crop((681, 888, 820, 930)), (rx, 888))              # (AUTOMATION's key, relabelled RADIO)
    face = src.getpixel((700, 896))
    d.rectangle([rx + 10, 896, rx + 128, 922], fill=face)
    d.text((rx + 38, 898), "RADIO", font=font(BOLD, 16), fill=(236, 240, 245))
    img.paste(bar.crop((945, 0, 1042, H - 882)), (rx + 145, 882))   # MORE
    # the title row: the master level (VOL) and the L / R meter, compact, where POLAR r2 has them
    meter = src.crop((232, 800, 1436, 822)).resize((260, 9), Image.LANCZOS)
    img.paste(meter, (912, 16)); img.paste(meter, (912, 30))
    d.text((896, 12), "L", font=font(BOLD, 12), fill=(170, 180, 195))
    d.text((896, 26), "R", font=font(BOLD, 12), fill=(170, 180, 195))
    d.text((1186, 14), "VOL 100%", font=font(BOLD, 18), fill=(236, 240, 245))
    tag(d, 1160, 800, "MOCK-UP (option B)", 20)
    img.save(os.path.join(out, "mutator_option_b_mockup.png"), optimize=True)


if __name__ == "__main__":
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    annotated(out)
    option_b(out)
