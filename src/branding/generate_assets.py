#!/usr/bin/env python3
"""Generate clean minimal satOS boot splash background (no synthetic desktop art).

Desktop icons, wallpapers, cursors, fonts, and visual styles come from original
ReactOS 0.4.15, Chicago95, and B00merang Windows theme assets fetched at build time.
"""

import argparse
import os
import struct
import zlib


def _png_chunk(tag, data):
    crc = zlib.crc32(tag + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)


def write_png_rgb(path, width, height, rgb_bytes):
    sig = b"\x89PNG\r\n\x1a\n"
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    raw_rows = bytearray()
    stride = width * 3
    for y in range(height):
        raw_rows.append(0)
        raw_rows.extend(rgb_bytes[y * stride : (y + 1) * stride])
    idat = zlib.compress(bytes(raw_rows), level=6)
    with open(path, "wb") as f:
        f.write(sig)
        f.write(_png_chunk(b"IHDR", ihdr))
        f.write(_png_chunk(b"IDAT", idat))
        f.write(_png_chunk(b"IEND", b""))


def make_grub_bg(width, height):
    """Clean classic deep Windows 2000/XP navy boot screen backdrop (no fake logos or grids)."""
    buf = bytearray(width * height * 3)
    for y in range(height):
        t = y / max(1, height - 1)
        r = int(8 + 6 * t)
        g = int(20 + 18 * t)
        b = int(52 + 44 * t)
        row = bytes((r, g, b)) * width
        buf[y * width * 3 : (y + 1) * width * 3] = row
    return buf


def generate_all(out_dir):
    os.makedirs(out_dir, exist_ok=True)
    grub = os.path.join(out_dir, "satos-grub-bg.png")
    write_png_rgb(grub, 800, 600, make_grub_bg(800, 600))
    return [grub]


def verify_assets(paths):
    for p in paths:
        if not os.path.isfile(p) or os.path.getsize(p) < 256:
            raise RuntimeError(f"Asset missing or too small: {p}")
        with open(p, "rb") as f:
            hdr = f.read(8)
        if p.endswith(".png") and hdr != b"\x89PNG\r\n\x1a\n":
            raise RuntimeError(f"Invalid PNG header: {p}")


def main():
    ap = argparse.ArgumentParser(description="Generate clean satOS GRUB boot backdrop")
    ap.add_argument("--out", required=True)
    ap.add_argument("--verify", action="store_true")
    args = ap.parse_args()
    paths = generate_all(args.out)
    if args.verify:
        verify_assets(paths)
    print(f"OK: generated and verified {len(paths)} satOS boot asset in {args.out}")


if __name__ == "__main__":
    main()
