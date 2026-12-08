#!/usr/bin/env python3
"""Generate deterministic satOS branding assets (wallpapers, GRUB splash, icons).

Uses Pillow if available and falls back to pure-Python uncompressed BMP / PNG
encoders so asset generation works cleanly in minimal build environments.
"""

import argparse
import math
import os
import struct
import zlib


def write_bmp_rgb(path, width, height, rgb_bytes):
    """Write a 24-bit bottom-up Windows BMP (compatible with Wine & GDI LoadImage)."""
    row_stride = width * 3
    pad = (4 - (row_stride % 4)) % 4
    img_size = (row_stride + pad) * height
    file_size = 14 + 40 + img_size

    header = struct.pack("<2sIHHI", b"BM", file_size, 0, 0, 54)
    dib = struct.pack(
        "<IiiHHIIiiII",
        40,
        width,
        height,
        1,
        24,
        0,
        img_size,
        2835,
        2835,
        0,
        0,
    )
    rows = []
    pad_bytes = b"\x00" * pad
    for y in range(height - 1, -1, -1):
        base = y * width * 3
        row = bytearray(row_stride)
        for x in range(width):
            i = base + x * 3
            j = x * 3
            # BMP stores BGR
            row[j] = rgb_bytes[i + 2]
            row[j + 1] = rgb_bytes[i + 1]
            row[j + 2] = rgb_bytes[i]
        rows.append(bytes(row) + pad_bytes)
    with open(path, "wb") as f:
        f.write(header)
        f.write(dib)
        f.write(b"".join(rows))


def _png_chunk(tag, data):
    crc = zlib.crc32(tag + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)


def write_png_rgb(path, width, height, rgb_bytes):
    """Write a standard 8-bit RGB PNG using stdlib zlib."""
    sig = b"\x89PNG\r\n\x1a\n"
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    raw_rows = bytearray()
    stride = width * 3
    for y in range(height):
        raw_rows.append(0)  # filter type None
        raw_rows.extend(rgb_bytes[y * stride : (y + 1) * stride])
    idat = zlib.compress(bytes(raw_rows), level=6)
    with open(path, "wb") as f:
        f.write(sig)
        f.write(_png_chunk(b"IHDR", ihdr))
        f.write(_png_chunk(b"IDAT", idat))
        f.write(_png_chunk(b"IEND", b""))


def write_ico_32(path, size, rgba_bytes):
    """Write a single-image 32-bit BGRA Windows .ico file."""
    row_bytes = size * 4
    and_stride = ((size + 31) // 32) * 4
    and_size = and_stride * size
    dib_size = 40 + row_bytes * size + and_size

    icondir = struct.pack("<HHH", 0, 1, 1)
    entry = struct.pack(
        "<BBBBHHII",
        size if size < 256 else 0,
        size if size < 256 else 0,
        0,
        0,
        1,
        32,
        dib_size,
        6 + 16,
    )
    dib = struct.pack(
        "<IiiHHIIiiII",
        40,
        size,
        size * 2,
        1,
        32,
        0,
        row_bytes * size + and_size,
        0,
        0,
        0,
        0,
    )
    xor_rows = bytearray()
    for y in range(size - 1, -1, -1):
        base = y * size * 4
        for x in range(size):
            i = base + x * 4
            r, g, b, a = rgba_bytes[i : i + 4]
            xor_rows.extend((b, g, r, a))
    and_mask = b"\x00" * and_size
    with open(path, "wb") as f:
        f.write(icondir + entry + dib + bytes(xor_rows) + and_mask)


# Simple 5x7 bitmap font for clean crisp watermark labels without external fonts.
FONT_5X7 = {
    " ": ["00000", "00000", "00000", "00000", "00000", "00000", "00000"],
    "0": ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
    "1": ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
    "2": ["01110", "10001", "00001", "00110", "01000", "10000", "11111"],
    "3": ["11110", "00001", "00001", "01110", "00001", "00001", "11110"],
    ".": ["00000", "00000", "00000", "00000", "00000", "01100", "01100"],
    "/": ["00001", "00010", "00010", "00100", "01000", "01000", "10000"],
    "-": ["00000", "00000", "00000", "11111", "00000", "00000", "00000"],
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "D": ["11110", "10001", "10001", "10001", "10001", "10001", "11110"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "I": ["01110", "00100", "00100", "00100", "00100", "00100", "01110"],
    "L": ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    "N": ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    "O": ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    "S": ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    "T": ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    "U": ["10001", "10001", "10001", "10001", "10001", "10001", "01110"],
    "W": ["10001", "10001", "10001", "10101", "10101", "11011", "10001"],
    "X": ["10001", "10001", "01010", "00100", "01010", "10001", "10001"],
    "a": ["00000", "00000", "01110", "00001", "01111", "10001", "01111"],
    "d": ["00001", "00001", "01101", "10011", "10001", "10001", "01111"],
    "i": ["00100", "00000", "01100", "00100", "00100", "00100", "01110"],
    "n": ["00000", "00000", "10110", "11001", "10001", "10001", "10001"],
    "o": ["00000", "00000", "01110", "10001", "10001", "10001", "01110"],
    "s": ["00000", "00000", "01111", "10000", "01110", "00001", "11110"],
    "t": ["01000", "01000", "11110", "01000", "01000", "01001", "00110"],
    "u": ["00000", "00000", "10001", "10001", "10001", "10011", "01101"],
    "x": ["00000", "00000", "10001", "01010", "00100", "01010", "10001"],
}


def draw_pixel(buf, w, h, x, y, color, alpha=1.0):
    if x < 0 or y < 0 or x >= w or y >= h:
        return
    idx = (y * w + x) * 3
    if alpha >= 0.999:
        buf[idx] = color[0]
        buf[idx + 1] = color[1]
        buf[idx + 2] = color[2]
    else:
        inv = 1.0 - alpha
        buf[idx] = int(buf[idx] * inv + color[0] * alpha)
        buf[idx + 1] = int(buf[idx + 1] * inv + color[1] * alpha)
        buf[idx + 2] = int(buf[idx + 2] * inv + color[2] * alpha)


def draw_text(buf, w, h, x0, y0, text, scale, color, alpha=1.0):
    cx = x0
    for ch in text:
        glyph = FONT_5X7.get(ch, FONT_5X7.get(ch.upper(), FONT_5X7[" "]))
        for gy, row in enumerate(glyph):
            for gx, bit in enumerate(row):
                if bit == "1":
                    for sy in range(scale):
                        for sx in range(scale):
                            draw_pixel(
                                buf, w, h, cx + gx * scale + sx, y0 + gy * scale + sy, color, alpha
                            )
        cx += 6 * scale


def draw_emblem(buf, w, h, cx, cy, radius, palette):
    """Draw the satOS four-quadrant orbital emblem."""
    r2 = radius * radius
    gap = max(2, radius // 14)
    q_colors = palette
    for y in range(cy - radius - 4, cy + radius + 5):
        dy = y - cy
        for x in range(cx - radius - 4, cx + radius + 5):
            dx = x - cx
            dist2 = dx * dx + dy * dy
            if dist2 <= r2:
                if abs(dx) < gap or abs(dy) < gap:
                    continue
                if dx < 0 and dy < 0:
                    c = q_colors[0]
                elif dx > 0 and dy < 0:
                    c = q_colors[1]
                elif dx < 0 and dy > 0:
                    c = q_colors[2]
                else:
                    c = q_colors[3]
                # Subtle bevel highlight toward top-left
                shade = 1.0 + 0.12 * (-(dx + dy) / float(radius * 2))
                col = (
                    max(0, min(255, int(c[0] * shade))),
                    max(0, min(255, int(c[1] * shade))),
                    max(0, min(255, int(c[2] * shade))),
                )
                draw_pixel(buf, w, h, x, y, col, 0.95)
            else:
                # Thin tilted orbital ring
                # Rotate by -22 degrees
                ang = -0.38
                rx = dx * math.cos(ang) - dy * math.sin(ang)
                ry = dx * math.sin(ang) + dy * math.cos(ang)
                ring_d = abs((rx / (radius * 1.45)) ** 2 + (ry / (radius * 0.42)) ** 2 - 1.0)
                if ring_d < 0.09 and not (dy < 0 and dist2 < r2 * 1.05):
                    draw_pixel(buf, w, h, x, y, (235, 240, 248), 0.72)


def render_wallpaper(w, h, style="classic"):
    buf = bytearray(w * h * 3)
    if style == "classic":
        top = (0, 92, 98)
        bot = (12, 42, 62)
        grid = (25, 118, 124)
        emblem = ((231, 30, 37), (0, 174, 239), (245, 196, 0), (34, 197, 94))
        text_col = (224, 240, 244)
    elif style == "crimson":
        top = (18, 22, 32)
        bot = (8, 10, 16)
        grid = (48, 20, 26)
        emblem = ((231, 30, 37), (248, 113, 113), (148, 163, 184), (220, 38, 38))
        text_col = (242, 244, 248)
    else:  # grub
        top = (14, 18, 28)
        bot = (6, 8, 14)
        grid = (36, 44, 62)
        emblem = ((231, 30, 37), (0, 174, 239), (245, 196, 0), (34, 197, 94))
        text_col = (235, 240, 248)

    for y in range(h):
        t = y / float(max(1, h - 1))
        r = int(top[0] * (1.0 - t) + bot[0] * t)
        g = int(top[1] * (1.0 - t) + bot[1] * t)
        b = int(top[2] * (1.0 - t) + bot[2] * t)
        row_start = y * w * 3
        is_hgrid = (y % 48) == 0
        for x in range(w):
            idx = row_start + x * 3
            if is_hgrid or (x % 48) == 0:
                buf[idx] = int(r * 0.85 + grid[0] * 0.15)
                buf[idx + 1] = int(g * 0.85 + grid[1] * 0.15)
                buf[idx + 2] = int(b * 0.85 + grid[2] * 0.15)
            else:
                buf[idx] = r
                buf[idx + 1] = g
                buf[idx + 2] = b

    if style == "grub":
        draw_emblem(buf, w, h, w // 2, 140, 56, emblem)
        draw_text(buf, w, h, w // 2 - 90, 224, "satOS 0.1", 3, text_col, 0.95)
        draw_text(buf, w, h, w // 2 - 140, 256, "WIN32/LINUX - SAT.DO", 2, (180, 194, 212), 0.9)
    else:
        draw_emblem(buf, w, h, w - 120, h - 182, 42, emblem)
        draw_text(buf, w, h, w - 186, h - 122, "satOS 0.1", 2, text_col, 0.92)
        draw_text(buf, w, h, w - 196, h - 100, "WIN32/LINUX", 2, text_col, 0.65)
    return buf


def render_icon_rgba(size=32):
    rgba = bytearray(size * size * 4)
    cx = size // 2
    cy = size // 2
    r = size // 2 - 2
    r2 = r * r
    colors = [
        (231, 30, 37, 255),
        (0, 174, 239, 255),
        (245, 196, 0, 255),
        (34, 197, 94, 255),
    ]
    for y in range(size):
        dy = y - cy
        for x in range(size):
            dx = x - cx
            if dx * dx + dy * dy <= r2 and abs(dx) >= 1 and abs(dy) >= 1:
                if dx < 0 and dy < 0:
                    c = colors[0]
                elif dx > 0 and dy < 0:
                    c = colors[1]
                elif dx < 0 and dy > 0:
                    c = colors[2]
                else:
                    c = colors[3]
                idx = (y * size + x) * 4
                rgba[idx : idx + 4] = bytes(c)
    return bytes(rgba)


def main():
    ap = argparse.ArgumentParser(description="Generate satOS branding assets")
    ap.add_argument("--out", required=True, help="Output directory")
    ap.add_argument("--verify", action="store_true", help="Verify generated outputs")
    args = ap.parse_args()

    os.makedirs(args.out, exist_ok=True)
    w, h = 1024, 768

    classic = render_wallpaper(w, h, "classic")
    write_bmp_rgb(os.path.join(args.out, "satos-wallpaper-classic.bmp"), w, h, classic)
    write_png_rgb(os.path.join(args.out, "satos-wallpaper-classic.png"), w, h, classic)

    crimson = render_wallpaper(w, h, "crimson")
    write_bmp_rgb(os.path.join(args.out, "satos-wallpaper-crimson.bmp"), w, h, crimson)
    write_png_rgb(os.path.join(args.out, "satos-wallpaper-crimson.png"), w, h, crimson)

    grub = render_wallpaper(w, h, "grub")
    write_png_rgb(os.path.join(args.out, "satos-grub-bg.png"), w, h, grub)

    ico32 = render_icon_rgba(32)
    write_ico_32(os.path.join(args.out, "satos-logo.ico"), 32, ico32)

    if args.verify:
        expected = [
            "satos-wallpaper-classic.bmp",
            "satos-wallpaper-classic.png",
            "satos-wallpaper-crimson.bmp",
            "satos-wallpaper-crimson.png",
            "satos-grub-bg.png",
            "satos-logo.ico",
        ]
        for name in expected:
            p = os.path.join(args.out, name)
            sz = os.path.getsize(p)
            assert sz > 1024, f"{name} unexpectedly small: {sz}"
        print(f"OK: generated and verified {len(expected)} satOS assets in {args.out}")


if __name__ == "__main__":
    main()
