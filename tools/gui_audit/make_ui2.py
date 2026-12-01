# UI-2 evidence: the running application's screenshots beside the accepted UI-1 renders, at all five sizes
#   python3 make_ui2.py <app-shots: folder with 21/ and 22/> <repo>
import sys, shutil, os
from PIL import Image, ImageDraw, ImageFont
shots, repo = sys.argv[1], sys.argv[2]
acc = os.path.join(repo, "docs/gui/accepted/ui1")
out = os.path.join(repo, "docs/gui/ui2")
font = ImageFont.truetype(os.path.join(repo, "Resources/fonts/Montserrat-Medium.ttf"), 30)
for skin, name in (("21", "mutator"), ("22", "polar")):
    for w, h in ((1280, 800), (1440, 940), (1920, 1080), (2560, 1440), (3840, 2160)):
        app = os.path.join(shots, skin, f"size_{w}x{h}.png")
        shutil.copy(app, os.path.join(out, "app", f"{name}_{w}x{h}.png"))
        a = Image.open(os.path.join(acc, f"layout_{name}_{w}x{h}.png")).convert("RGB").resize((w, h))
        b = Image.open(app).convert("RGB")
        k = 1400 / w
        a = a.resize((1400, int(h * k))); b = b.resize((1400, int(h * k)))
        sheet = Image.new("RGB", (2 * 1400 + 30, a.height + 70), "white")   # (a light header: dark text on white)
        sheet.paste(a, (0, 70)); sheet.paste(b, (1430, 70))
        d = ImageDraw.Draw(sheet)
        d.text((10, 18), f"ACCEPTED UI-1 RENDER - {name.upper()} {w}x{h}", fill="#1a1a1a", font=font)
        d.text((1440, 18), f"RUNNING APPLICATION (UI-2) - {name.upper()} {w}x{h}", fill="#1a1a1a", font=font)
        sheet.save(os.path.join(out, "compare", f"{name}_{w}x{h}.jpg"), quality=86)
        print(name, w, h)
