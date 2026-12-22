#!/usr/bin/env python3
"""Konvertiert alle SuperTux-Bilder nach .stx (RGBA5551, DS-nativ).

Aufruf: convert_images.py <quell-data-dir> <ziel-dir>
  z.B.:  tools/convert_images.py data build/nitro/data

Ergebnis: <ziel-dir>/images/**.stx mit gleichem relativen Pfad.
Format:  "STX1" u16 w u16 h u8 has_alpha u8 pad[3] w*h*u16 LE
         Pixel: Bit15 = Alpha(1=opak), 5 Bit B, 5 Bit G, 5 Bit R
         (BGR555 - die DS-2D-Engine liest B in den hohen Bits).
"""
import os
import sys
from PIL import Image


def convert_one(src, dst):
    im = Image.open(src)
    if im.mode not in ("RGBA", "RGB", "P", "L", "LA"):
        im = im.convert("RGBA")

    if im.mode == "P":
        # Palette-Bilder: Alpha via 'transparency'?
        if "transparency" in im.info:
            im = im.convert("RGBA")
        else:
            im = im.convert("RGB")

    w, h = im.size
    has_alpha = 0
    if im.mode == "RGBA":
        alpha = im.getchannel("A")
        mn, mx = alpha.getextrema()
        if mn < 255:
            has_alpha = 1
            px = list(im.getdata())
        else:
            px = None
            im_rgb = im.convert("RGB")
            px = list(im_rgb.getdata())
    elif im.mode == "LA":
        alpha = im.getchannel("A")
        mn, mx = alpha.getextrema()
        if mn < 255:
            has_alpha = 1
            im_rgba = im.convert("RGBA")
            px = list(im_rgba.getdata())
        else:
            im = im.convert("RGB")
            px = list(im.getdata())
    else:
        if im.mode != "RGB":
            im = im.convert("RGB")
        px = list(im.getdata())

    out = bytearray()
    out += b"STX1"
    out += w.to_bytes(2, "little")
    out += h.to_bytes(2, "little")
    out += bytes([has_alpha, 0, 0, 0])

    if has_alpha:
        for p in px:
            r, g, b, a = p[0], p[1], p[2], p[3]
            v = (0x8000 if a >= 128 else 0) | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)
            out += v.to_bytes(2, "little")
    else:
        for p in px:
            r, g, b = p[0], p[1], p[2]
            v = 0x8000 | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)
            out += v.to_bytes(2, "little")

    os.makedirs(os.path.dirname(dst), exist_ok=True)
    with open(dst, "wb") as f:
        f.write(out)
    return w * h * 2


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        sys.exit(1)
    src_root = os.path.join(sys.argv[1], "images")
    dst_root = os.path.join(sys.argv[2], "images")

    n = 0
    total = 0
    alpha_n = 0
    for dirpath, _dirs, files in os.walk(src_root):
        rel = os.path.relpath(dirpath, src_root)
        for fn in files:
            ext = os.path.splitext(fn)[1].lower()
            if ext not in (".png", ".jpg", ".jpeg", ".gif", ".bmp"):
                continue
            src = os.path.join(dirpath, fn)
            dst = os.path.join(dst_root, rel if rel != "." else "",
                               os.path.splitext(fn)[0] + ".stx")
            size = convert_one(src, dst)
            n += 1
            total += size
            with open(dst, "rb") as f:
                f.seek(8)
                if f.read(1) == b"\x01":
                    alpha_n += 1
    print(f"{n} Bilder konvertiert ({alpha_n} mit Alpha), "
          f"{total/1024/1024:.1f} MB roh (16bpp)")


if __name__ == "__main__":
    main()
