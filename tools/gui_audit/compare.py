# side-by-side, annotated: the original concept (left) and the running app (right), both 1440x940; numbered markers;
# a legend on white with dark text underneath
import sys
from PIL import Image, ImageDraw, ImageFont
B = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 30)
R = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 26)
H = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 34)
def marker(d, x, y, n):
    r = 24
    d.ellipse((x - r, y - r, x + r, y + r), fill=(255, 214, 0), outline=(0, 0, 0), width=4)
    d.text((x, y), str(n), font=B, fill=(0, 0, 0), anchor="mm")
def compose(left, right, title_l, title_r, marks, legend, out, W=1440, Hh=940):
    a = Image.open(left).convert("RGB").resize((W, Hh), Image.LANCZOS)
    b = Image.open(right).convert("RGB").resize((W, Hh), Image.LANCZOS)
    lines = []
    for n, text in legend:
        # wrap at ~130 characters
        words, cur = text.split(), ""
        first = True
        for w in words:
            if len(cur) + len(w) + 1 > 125: lines.append((n if first else None, cur)); cur = w; first = False
            else: cur = (cur + " " + w).strip()
        lines.append((n if first else None, cur))
    legH = 70 + 40 * len(lines)
    img = Image.new("RGB", (W * 2 + 30, Hh + 60 + legH), (255, 255, 255))
    d = ImageDraw.Draw(img)
    d.text((10, 12), title_l, font=H, fill=(0, 0, 0)); d.text((W + 40, 12), title_r, font=H, fill=(0, 0, 0))
    img.paste(a, (0, 60)); img.paste(b, (W + 30, 60))
    for n, side, fx, fy in marks:
        marker(d, int((0 if side == "L" else W + 30) + fx * W), int(60 + fy * Hh), n)
    y = Hh + 80
    for n, t in lines:
        if n is not None: marker(d, 34, y + 16, n)
        d.text((70, y), t, font=R, fill=(20, 20, 20)); y += 40
    img.save(out, quality=90)
    print(out, img.size)
