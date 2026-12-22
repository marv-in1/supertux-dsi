#!/usr/bin/env python3
"""XWD -> PNG Konverter (pure Python, nur zlib/struct).
Nuetztlich fuer Emulator-Screenshots vom Xvfb-Display.
Aufruf: xwd2png.py eingabe.xwd ausgabe.png
"""
import sys
import struct
import zlib

FIELD_NAMES = [
    "header_size", "file_version", "pixmap_format", "pixmap_depth",
    "pixmap_width", "pixmap_height", "xoffset", "byte_order",
    "bitmap_unit", "bitmap_bit_order", "bitmap_pad", "bits_per_pixel",
    "bytes_per_line", "visual_class", "red_mask", "green_mask",
    "blue_mask", "bits_per_rgb", "colormap_entries", "ncolors",
    "window_width", "window_height", "window_x", "window_y",
    "window_bdrwidth",
]


def read_xwd(path):
    with open(path, "rb") as f:
        data = f.read()
    # Header: 25 Felder. XWD schreibt sie generell big-endian (network order);
    # zur Sicherheit erkennen wir den Endian per Plausibilitaet (header_size ~ 100-200).
    def hdr(endian):
        vals = struct.unpack_from(endian + "25I", data, 0)
        return dict(zip(FIELD_NAMES, vals))

    be = hdr(">")
    if 60 <= be["header_size"] <= 400 and be["file_version"] == 7:
        h = be
    else:
        h = hdr("<")
        if not (60 <= h["header_size"] <= 400 and h["file_version"] == 7):
            raise ValueError("kein gueltiger XWD-Header")

    off = h["header_size"]
    # Fenstername (NUL-terminiert) ist im header_size enthalten oder folgt:
    # xwd legt header_size = 100 + len(name)+1 (auf 4 gerundet) fest.
    # Farbtabellen-Eintraege:
    off += h["ncolors"] * 12
    w, hgt = h["pixmap_width"], h["pixmap_height"]
    bpp_bits = h["bits_per_pixel"]
    bypp = (bpp_bits + 7) // 8
    bpl = h["bytes_per_line"]
    bo = "little" if h["byte_order"] == 0 else "big"

    rm, gm, bm = h["red_mask"], h["green_mask"], h["blue_mask"]

    def shift(mask):
        s = 0
        while mask and (mask & 1) == 0:
            mask >>= 1
            s += 1
        # Bits zaehlen
        bits = 0
        m = mask
        while m & 1:
            bits += 1
            m >>= 1
        return s, bits

    rs, rbits = shift(rm)
    gs, gbits = shift(gm)
    bs, bbits = shift(bm)

    pixels = bytearray(w * hgt * 3)
    pos = 0
    rowbase = off
    for y in range(hgt):
        row = data[rowbase + y * bpl: rowbase + y * bpl + w * bypp]
        for x in range(w):
            v = int.from_bytes(row[x * bypp:x * bypp + bypp],
                               bo)
            r = ((v >> rs) & ((1 << rbits) - 1))
            g = ((v >> gs) & ((1 << gbits) - 1))
            b = ((v >> bs) & ((1 << bbits) - 1))
            # auf 8 Bit skalieren
            if rbits < 8:
                r = (r << (8 - rbits)) | (r >> (2 * rbits - 8))
            if gbits < 8:
                g = (g << (8 - gbits)) | (g >> (2 * gbits - 8))
            if bbits < 8:
                b = (b << (8 - bbits)) | (b >> (2 * bbits - 8))
            pixels[pos] = r & 0xFF
            pixels[pos + 1] = g & 0xFF
            pixels[pos + 2] = b & 0xFF
            pos += 3
    return w, hgt, bytes(pixels)


def chunk(tag, payload):
    return (struct.pack(">I", len(payload)) + tag + payload +
            struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF))


def write_png(path, w, h, rgb):
    raw = bytearray()
    stride = w * 3
    for y in range(h):
        raw.append(0)  # Filter None
        raw += rgb[y * stride:(y + 1) * stride]
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 6))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        sys.exit(1)
    w, h, rgb = read_xwd(sys.argv[1])
    write_png(sys.argv[2], w, h, rgb)
    print(f"{sys.argv[2]}: {w}x{h}")


if __name__ == "__main__":
    main()
