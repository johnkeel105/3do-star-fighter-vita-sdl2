#!/usr/bin/env python3
"""Build the LiveArea art for the Star Fighter Vita VPK.

Sources: the game's own menu backdrops in SF_Resources/Images
(Menu0.png = station + red star + planet, Menu1.png = ship vs planet).
All outputs are 8-bit indexed (palette) PNGs -- plain 24-bit RGB fails
install with 0x8010113D (see the Vita Porting Guide, docs/livearea.md).

Outputs (all under vita/sce_sys/):
  icon0.png   128x128   red-star crop of Menu0
  pic0.png    960x544   Menu1, aspect-cropped, "STAR FIGHTER" title
  livearea/contents/bg.png       840x500  Menu0, aspect-cropped, no title
  livearea/contents/startup.png  280x158  Menu1, aspect-cropped, title

Quantize: PIL MEDIANCUT + Floyd-Steinberg, 256 colours, then strip to
IHDR / PLTE / IDAT / IEND (Pillow's indexed save already does that).
"""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
IMG = ROOT / "SF_Resources" / "Images"
OUT = Path(__file__).resolve().parent / "sce_sys"


def aspect_crop(im, tw, th):
    """Centre-crop to the target aspect ratio, then resize."""
    sw, sh = im.size
    target = tw / th
    if sw / sh > target:  # too wide: crop width
        nw = int(sh * target)
        x0 = (sw - nw) // 2
        im = im.crop((x0, 0, x0 + nw, sh))
    else:  # too tall: crop height
        nh = int(sw / target)
        y0 = (sh - nh) // 2
        im = im.crop((0, y0, sw, y0 + nh))
    return im.resize((tw, th), Image.LANCZOS)


def font(size):
    for path in (
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",
    ):
        try:
            return ImageFont.truetype(path, size)
        except OSError:
            continue
    return ImageFont.load_default()


def title_text(im, text, size, pos, anchor="la"):
    d = ImageDraw.Draw(im)
    f = font(size)
    x, y = pos
    # shadow, then white text
    d.text((x + 2, y + 2), text, font=f, fill=(0, 0, 0), anchor=anchor)
    d.text((x, y), text, font=f, fill=(255, 255, 255), anchor=anchor)


def quantize(im, path):
    q = im.convert("RGB").quantize(
        colors=256, method=Image.Quantize.MEDIANCUT,
        dither=Image.Dither.FLOYDSTEINBERG)
    q.save(path)
    back = Image.open(path)
    assert back.mode == "P" and back.size == im.size, (path, back.mode, back.size)
    print(f"{path.name}: {back.size} mode={back.mode}")


def main():
    menu0 = Image.open(IMG / "Menu0.png").convert("RGB")
    menu1 = Image.open(IMG / "Menu1.png").convert("RGB")

    # icon0: red star, right side of Menu0 (star centre ~ (260, 130)).
    icon = menu0.crop((192, 66, 320, 194)).resize((128, 128), Image.LANCZOS)
    quantize(icon, OUT / "icon0.png")

    # pic0: Menu1 full scene, title bottom-left (clear of the ship's nose).
    pic0 = aspect_crop(menu1, 960, 544)
    title_text(pic0, "STAR FIGHTER", 44, (36, 544 - 78))
    quantize(pic0, OUT / "pic0.png")

    # bg: Menu0, no title (the a3 gate covers the centre).
    bg = aspect_crop(menu0, 840, 500)
    quantize(bg, OUT / "livearea" / "contents" / "bg.png")

    # startup: Menu1, title top-centre (firmware Start control occupies
    # the bottom ~40 px, keep lettering out of that band).
    startup = aspect_crop(menu1, 280, 158)
    title_text(startup, "STAR FIGHTER", 17, (140, 10), anchor="ma")
    quantize(startup, OUT / "livearea" / "contents" / "startup.png")


if __name__ == "__main__":
    main()
