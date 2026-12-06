#!/usr/bin/env python3
# CRANK ENGINE - font pisirici (fontbake)
# GoldSrc VGUI tarzi 1-bit ( keskin ) bitmap font atlaslari uretir.
# Cikti: engine_res/fonts/<ad>.png + engine_res/fonts/crank_fonts.json
import json
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "engine_res", "fonts")
os.makedirs(OUT, exist_ok=True)

FONTS = {
    "small": ("/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf", 11, False, False),
    "ui":    ("/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf", 13, False, False),
    "title": ("/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf", 18, True, False),
    "mono":  ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 13, False, True),
    "huge":  ("/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf", 26, True, False),
}

ASCII_CODES = list(range(32, 127))  # bosluk .. ~  (Turkce harfler motor tarafinda ASCII'e eslenir)

def bake(name, path, px, bold, mono):
    font = ImageFont.truetype(path, px)
    # olculeri topla
    glyphs = {}
    for code in ASCII_CODES:
        ch = chr(code)
        bbox = font.getbbox(ch)
        adv = font.getlength(ch)
        if code == 32:
            glyphs[code] = {"x": 0, "y": 0, "w": 1, "h": 1, "ox": 0, "oy": 0, "adv": round(adv)}
            continue
        w = max(1, bbox[2] - bbox[0] + 1)
        h = max(1, bbox[3] - bbox[1] + 1)
        glyphs[code] = {"x": -1, "y": -1, "w": w, "h": h, "ox": bbox[0], "oy": bbox[1], "adv": round(adv)}
    # atlas boyutu (guc hedefi; gerekirse buyut)
    W, H = 512, 256
    def try_layout(W, H):
        x, y, rowh = 0, 0, 0
        for code in ASCII_CODES:
            g = glyphs[code]
            if x + g["w"] + 1 > W:
                x = 0; y += rowh + 1; rowh = 0
            if y + g["h"] + 1 > H:
                return False
            g["x"] = x; g["y"] = y
            x += g["w"] + 1
            rowh = max(rowh, g["h"])
        return True
    while not try_layout(W, H):
        W *= 2
        if W > 4096: break
        if H < 1024 and W >= 2048: H = 512
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    dr = ImageDraw.Draw(img)
    for code in ASCII_CODES:
        g = glyphs[code]
        if code == 32 or g["x"] < 0:
            continue
        ch = chr(code)
        # 1-bit maske (kayip el emask) -> siyah-beyaz, antialias yok: retro VGUI
        mask = font.getmask(ch, mode="1")
        mw, mh = mask.size
        gw, gh = g["w"], g["h"]
        # maske pikselleri
        mbytes = bytes(mask)  # '1' modu -> 1 bayt/piksel 0 veya 255
        # mask.getbbox kullanmadan dogrudan yazi
        tile = Image.new("RGBA", (gw + 2, gh + 2), (0, 0, 0, 0))
        tdr = ImageDraw.Draw(tile)
        white = 255
        idx = 0
        for yy in range(min(mh, gh)):
            for xx in range(min(mw, gw)):
                v = mbytes[yy * mw + xx] if (yy * mw + xx) < len(mbytes) else 0
                if v >= 128:
                    tdr.point((xx, yy), fill=(255, 255, 255, 255))
        # oy/ox ile yerlestir
        img.alpha_composite(tile, (g["x"], g["y"]))
    img.save(os.path.join(OUT, name + ".png"))
    metrics = {
        "px": px, "lineHeight": int(px * 1.25), "baseY": px // 2,
        "mono": mono, "bold": bold,
        "atlasW": W, "atlasH": H,
        "glyphs": {str(k): v for k, v in glyphs.items()},
    }
    return name, metrics

allm = {}
for name, (path, px, bold, mono) in FONTS.items():
    n, m = bake(name, path, px, bold, mono)
    allm[n] = m
    print(f"pisirildi: {n} ({px}px, atlas {m['atlasW']}x{m['atlasH']})")

with open(os.path.join(OUT, "crank_fonts.json"), "w", encoding="utf-8") as f:
    json.dump({"fonts": allm}, f, indent=1)
print("OK ->", OUT)
