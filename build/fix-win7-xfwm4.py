#!/usr/bin/env python3
"""Fix upstream B00merang Windows-7 xfwm4 titlebar slices using pure Python stdlib.

Upstream Windows-7/xfwm4 ships title-1..5 all at 553px width, which pushes title-3 (the text region)
off-screen on standard windows, and omits menu-*.png needed for show_app_icon=true.
This decodes 8-bit RGBA/RGB PNGs with stdlib zlib/struct, crops title-1/2/4/5 to 2px edge slices
and creates 20px menu-*.png slices from title-3, plus writes crisp Windows 7 Aero black-on-white-glow
titlebar text colors into themerc.
"""

import os
import struct
import sys
import zlib


def _paeth(a, b, c):
    p = a + b - c
    pa = abs(p - a)
    pb = abs(p - b)
    pc = abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def read_png(path):
    data = open(path, "rb").read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"Not a PNG: {path}")
    pos = 8
    w = h = bit_depth = color_type = 0
    idat = bytearray()
    while pos < len(data):
        length = struct.unpack(">I", data[pos : pos + 4])[0]
        ctype = data[pos + 4 : pos + 8]
        chunk = data[pos + 8 : pos + 8 + length]
        pos += 12 + length
        if ctype == b"IHDR":
            w, h, bit_depth, color_type, _, _, _ = struct.unpack(">IIBBBBB", chunk)
        elif ctype == b"IDAT":
            idat.extend(chunk)
        elif ctype == b"IEND":
            break
    if bit_depth != 8 or color_type not in (2, 6):
        raise ValueError(f"Unsupported PNG format depth={bit_depth} type={color_type}")
    bpp = 4 if color_type == 6 else 3
    raw = zlib.decompress(bytes(idat))
    stride = w * bpp
    rows = []
    prev = bytearray(stride)
    idx = 0
    for _ in range(h):
        ftype = raw[idx]
        idx += 1
        cur = bytearray(raw[idx : idx + stride])
        idx += stride
        if ftype == 1:
            for i in range(bpp, stride):
                cur[i] = (cur[i] + cur[i - bpp]) & 0xFF
        elif ftype == 2:
            for i in range(stride):
                cur[i] = (cur[i] + prev[i]) & 0xFF
        elif ftype == 3:
            for i in range(stride):
                a = cur[i - bpp] if i >= bpp else 0
                cur[i] = (cur[i] + ((a + prev[i]) >> 1)) & 0xFF
        elif ftype == 4:
            for i in range(stride):
                a = cur[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if i >= bpp else 0
                cur[i] = (cur[i] + _paeth(a, b, c)) & 0xFF
        elif ftype != 0:
            raise ValueError(f"Unsupported PNG filter {ftype}")
        rows.append(bytes(cur))
        prev = cur
    return w, h, color_type, bpp, rows


def write_png(path, w, h, color_type, rows):
    def mk_chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, color_type, 0, 0, 0)
    raw = bytearray()
    for r in rows:
        raw.append(0)
        raw.extend(r)
    idat = zlib.compress(bytes(raw), level=6)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + mk_chunk(b"IHDR", ihdr) + mk_chunk(b"IDAT", idat) + mk_chunk(b"IEND", b""))


def crop_x(rows, bpp, x0, x1):
    return [r[x0 * bpp : x1 * bpp] for r in rows]


def fix_dir(d):
    if not os.path.isdir(d):
        return
    for state in ("active", "inactive"):
        src = os.path.join(d, f"title-3-{state}.png")
        if not os.path.isfile(src):
            continue
        w, h, ctype, bpp, rows = read_png(src)
        lw = min(2, w)
        left_rows = crop_x(rows, bpp, 0, lw)
        right_rows = crop_x(rows, bpp, max(0, w - lw), w)
        for idx in (1, 2):
            write_png(os.path.join(d, f"title-{idx}-{state}.png"), lw, h, ctype, left_rows)
        for idx in (4, 5):
            write_png(os.path.join(d, f"title-{idx}-{state}.png"), lw, h, ctype, right_rows)
        mw = min(20, w)
        menu_rows = crop_x(rows, bpp, 0, mw)
        write_png(os.path.join(d, f"menu-{state}.png"), mw, h, ctype, menu_rows)
        if state == "active":
            write_png(os.path.join(d, "menu-prelight.png"), mw, h, ctype, menu_rows)
            write_png(os.path.join(d, "menu-pressed.png"), mw, h, ctype, menu_rows)

    themerc = os.path.join(d, "themerc")
    with open(themerc, "w", encoding="utf-8", newline="\n") as f:
        f.write(
            "active_text_color=#000000\n"
            "inactive_text_color=#2b3440\n"
            "active_text_shadow_color=#ffffff\n"
            "inactive_text_shadow_color=#ffffff\n"
            "title_shadow_active=true\n"
            "title_shadow_inactive=true\n"
            "button_offset=1\n"
            "button_spacing=0\n"
            "show_app_icon=true\n"
            "full_width_title=true\n"
            "maximized_offset=3\n"
            "title_horizontal_offset=4\n"
            "title_vertical_offset_active=0\n"
            "title_vertical_offset_inactive=0\n"
            "shadow_delta_height=0\n"
            "shadow_delta_width=0\n"
            "shadow_delta_x=0\n"
            "shadow_delta_y=0\n"
            "shadow_opacity=30\n"
        )
    print(f"OK: patched Windows-7 xfwm4 title slices & menu icons in {d}")


if __name__ == "__main__":
    fix_dir(sys.argv[1])
