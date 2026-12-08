#!/usr/bin/env python3
"""import-win-assets.py: Stage genuine local Microsoft Windows assets for satOS ISO builds.

Run on a licensed Windows host (default C:\\Windows) to collect fonts, wallpapers,
system sounds, and convert genuine Windows Aero .cur cursors into X11 Xcursor files
into an untracked local directory (e.g. --out win-assets, then copy to homelab
/mnt/backup/satos/win-assets and pass --win-assets /win-assets to build-iso.sh).

These files are NEVER committed to the public satOS git repository.
"""

import argparse
import os
import shutil
import struct
import sys


XCUR_TYPE_IMAGE = 0xFFFD0002

# Map Windows Aero .cur filenames -> primary X11 cursor name + symlink aliases
AERO_CURSOR_MAP = [
    ("aero_arrow.cur",    "left_ptr",            ["default", "arrow", "top_left_arrow"]),
    ("aero_link.cur",     "hand2",               ["pointer", "hand1", "pointing_hand", "link"]),
    ("aero_busy_l.cur",   "watch",               ["wait"]),
    ("aero_working_l.cur","left_ptr_watch",      ["progress", "half-busy"]),
    ("aero_ew.cur",       "sb_h_double_arrow",   ["ew-resize", "col-resize", "size_hor", "h_double_arrow", "left_side", "right_side"]),
    ("aero_ns.cur",       "sb_v_double_arrow",   ["ns-resize", "row-resize", "size_ver", "v_double_arrow", "top_side", "bottom_side"]),
    ("aero_nwse.cur",     "bd_double_arrow",     ["nwse-resize", "size_fdiag", "top_left_corner", "bottom_right_corner"]),
    ("aero_nesw.cur",     "fd_double_arrow",     ["nesw-resize", "size_bdiag", "top_right_corner", "bottom_left_corner"]),
    ("aero_move.cur",     "fleur",               ["all-scroll", "move", "size_all"]),
    ("aero_unavail.cur",  "not-allowed",         ["crossed_circle", "no-drop", "forbidden"]),
    ("aero_helpsel.cur",  "question_arrow",      ["help", "whats_this"]),
    ("aero_prec.cur",     "crosshair",           ["cross", "tcross"]),
    ("aero_pen.cur",      "pencil",              ["draft_small"]),
    ("aero_up.cur",       "center_ptr",          ["up_arrow"]),
    ("beam_r.cur",        "xterm",               ["text", "ibeam"]),
]

FONT_ALLOW = [
    "segoeui.ttf", "segoeuib.ttf", "segoeuii.ttf", "segoeuil.ttf", "segoeuisl.ttf", "segoeuiz.ttf",
    "seguisb.ttf", "seguisbi.ttf", "seguisym.ttf",
    "tahoma.ttf", "tahomabd.ttf",
    "micross.ttf",
    "consola.ttf", "consolab.ttf", "consolai.ttf", "consolaz.ttf",
    "arial.ttf", "arialbd.ttf", "ariali.ttf", "arialbi.ttf",
    "verdana.ttf", "verdanab.ttf", "verdanai.ttf", "verdanaz.ttf",
    "trebuc.ttf", "trebucbd.ttf", "trebucit.ttf", "trebucbi.ttf",
    "marlett.ttf",
]

SOUND_ALLOW = [
    "Windows Logon.wav",
    "Windows Logon Sound.wav",
    "Windows Startup.wav",
    "Windows Recycle.wav",
    "Windows Notify.wav",
    "Windows Notify System Generic.wav",
    "Windows Critical Stop.wav",
    "Windows Exclamation.wav",
    "Windows Ding.wav",
    "Windows Background.wav",
]


def parse_cur_best_frame(cur_path):
    """Parse a Windows .cur file and return (w, h, hotx, hoty, premul_argb_bytes) for best 32x32 frame."""
    data = open(cur_path, "rb").read()
    if len(data) < 22:
        return None
    resv, typ, cnt = struct.unpack_from("<HHH", data, 0)
    if resv != 0 or typ != 2 or cnt == 0:
        return None

    candidates = []
    for i in range(cnt):
        off = 6 + i * 16
        if off + 16 > len(data):
            break
        bw, bh, cc, _, hotx, hoty, sz, doff = struct.unpack_from("<BBBBHHII", data, off)
        w = 256 if bw == 0 else bw
        h = 256 if bh == 0 else bh
        blob = data[doff : doff + sz]
        if len(blob) < 40:
            continue
        # Prefer 32x32 32-bit DIB; skip PNG-compressed frames cleanly
        if blob[:8] == b"\x89PNG\r\n\x1a\n":
            continue
        hdr_sz, dw, dh, planes, bpp = struct.unpack_from("<IiiHH", blob, 0)
        if hdr_sz < 40 or dw <= 0 or abs(dh) < dw:
            continue
        score = (1000 if dw == 32 else (500 if dw == 24 else 100 - abs(dw - 32))) + bpp
        candidates.append((score, dw, abs(dh) // 2, hotx, hoty, bpp, hdr_sz, blob))

    if not candidates:
        return None
    candidates.sort(key=lambda x: x[0], reverse=True)
    _, w, h, hotx, hoty, bpp, hdr_sz, blob = candidates[0]
    if hotx >= w:
        hotx = 0
    if hoty >= h:
        hoty = 0

    pixels = bytearray(w * h * 4)
    if bpp == 32:
        xor_off = hdr_sz
        stride = w * 4
        and_off = xor_off + stride * h
        and_stride = ((w + 31) // 32) * 4
        has_alpha = any(blob[xor_off + y * stride + x * 4 + 3] != 0 for y in range(h) for x in range(w) if xor_off + y * stride + x * 4 + 3 < len(blob))
        for y in range(h):
            sy = h - 1 - y
            for x in range(w):
                si = xor_off + sy * stride + x * 4
                if si + 4 > len(blob):
                    continue
                b, g, r, a = blob[si], blob[si + 1], blob[si + 2], blob[si + 3]
                if not has_alpha:
                    ai = and_off + sy * and_stride + (x >> 3)
                    masked = bool(blob[ai] & (0x80 >> (x & 7))) if ai < len(blob) else False
                    a = 0 if masked else 255
                # Xcursor uses premultiplied BGRA (little-endian ARGB uint32)
                pr = (r * a + 127) // 255
                pg = (g * a + 127) // 255
                pb = (b * a + 127) // 255
                di = (y * w + x) * 4
                pixels[di] = pb
                pixels[di + 1] = pg
                pixels[di + 2] = pr
                pixels[di + 3] = a
    elif bpp in (1, 4, 8):
        ncolors = 1 << bpp
        pal_off = hdr_sz
        xor_off = pal_off + ncolors * 4
        xor_stride = ((w * bpp + 31) // 32) * 4
        and_off = xor_off + xor_stride * h
        and_stride = ((w + 31) // 32) * 4
        for y in range(h):
            sy = h - 1 - y
            for x in range(w):
                ai = and_off + sy * and_stride + (x >> 3)
                masked = bool(blob[ai] & (0x80 >> (x & 7))) if ai < len(blob) else False
                if masked:
                    continue
                if bpp == 1:
                    xi = xor_off + sy * xor_stride + (x >> 3)
                    idx = 1 if (xi < len(blob) and (blob[xi] & (0x80 >> (x & 7)))) else 0
                elif bpp == 4:
                    xi = xor_off + sy * xor_stride + (x >> 1)
                    bval = blob[xi] if xi < len(blob) else 0
                    idx = (bval >> (4 if (x & 1) == 0 else 0)) & 0xF
                else:
                    xi = xor_off + sy * xor_stride + x
                    idx = blob[xi] if xi < len(blob) else 0
                pi = pal_off + idx * 4
                if pi + 3 >= len(blob):
                    continue
                b, g, r = blob[pi], blob[pi + 1], blob[pi + 2]
                di = (y * w + x) * 4
                pixels[di] = b
                pixels[di + 1] = g
                pixels[di + 2] = r
                pixels[di + 3] = 255
    else:
        return None
    return w, h, hotx, hoty, bytes(pixels)


def write_xcursor(out_path, w, h, hotx, hoty, argb_bytes):
    """Write a valid X11 Xcursor file (version 1.0, 1 image chunk)."""
    # Header (16 bytes) + 1 TOC entry (12 bytes) = 28 bytes
    img_offset = 28
    hdr = struct.pack("<4sIII", b"Xcur", 16, 0x00010000, 1)
    toc = struct.pack("<III", XCUR_TYPE_IMAGE, max(w, h), img_offset)
    chunk_hdr = struct.pack(
        "<IIIIIIIII",
        36,               # chunk header size
        XCUR_TYPE_IMAGE,
        max(w, h),        # subtype = nominal size
        1,                # version
        w,
        h,
        hotx,
        hoty,
        0,                # delay
    )
    with open(out_path, "wb") as f:
        f.write(hdr + toc + chunk_hdr + argb_bytes)


def stage_assets(win_dir, out_dir):
    fonts_out = os.path.join(out_dir, "fonts")
    walls_out = os.path.join(out_dir, "wallpapers")
    media_out = os.path.join(out_dir, "media")
    cur_theme = os.path.join(out_dir, "cursors", "Windows-Aero-Cursors")
    cur_dir = os.path.join(cur_theme, "cursors")
    for d in (fonts_out, walls_out, media_out, cur_dir):
        os.makedirs(d, exist_ok=True)

    # 1. Fonts
    fcnt = 0
    wfonts = os.path.join(win_dir, "Fonts")
    if os.path.isdir(wfonts):
        existing = {fn.lower(): fn for fn in os.listdir(wfonts)}
        for want in FONT_ALLOW:
            real = existing.get(want.lower())
            if real:
                shutil.copyfile(os.path.join(wfonts, real), os.path.join(fonts_out, want.lower()))
                fcnt += 1

    # 2. Wallpapers (genuine Windows img0, img19, and ThemeA..D photography)
    wcnt = 0
    wwall = os.path.join(win_dir, "Web", "Wallpaper")
    if os.path.isdir(wwall):
        for root, _, files in os.walk(wwall):
            if "spotlight" in root.lower() or "oem" in root.lower():
                continue
            for fn in sorted(files):
                if fn.lower().endswith((".jpg", ".jpeg", ".png", ".bmp")):
                    shutil.copyfile(os.path.join(root, fn), os.path.join(walls_out, fn))
                    wcnt += 1

    # 3. System sounds
    scnt = 0
    wmedia = os.path.join(win_dir, "Media")
    if os.path.isdir(wmedia):
        for want in SOUND_ALLOW:
            src = os.path.join(wmedia, want)
            if os.path.isfile(src):
                shutil.copyfile(src, os.path.join(media_out, want))
                scnt += 1

    # 4. Genuine Windows Aero cursors -> X11 Xcursor theme
    ccnt = 0
    wcur = os.path.join(win_dir, "Cursors")
    alias_manifest = []
    if os.path.isdir(wcur):
        for cur_file, primary, aliases in AERO_CURSOR_MAP:
            src = os.path.join(wcur, cur_file)
            if not os.path.isfile(src):
                continue
            parsed = parse_cur_best_frame(src)
            if not parsed:
                continue
            w, h, hx, hy, argb = parsed
            write_xcursor(os.path.join(cur_dir, primary), w, h, hx, hy, argb)
            ccnt += 1
            for a in aliases:
                alias_manifest.append(f"{primary}:{a}")
    with open(os.path.join(cur_theme, "index.theme"), "w", encoding="utf-8", newline="\n") as f:
        f.write("[Icon Theme]\nName=Windows Aero\nComment=Imported Windows Aero Cursors\n")
    with open(os.path.join(cur_theme, "aliases.txt"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(alias_manifest) + "\n")

    print(f"Staged genuine Windows assets in {out_dir}:")
    print(f"  Fonts: {fcnt} | Wallpapers: {wcnt} | Sounds: {scnt} | Aero X11 Cursors: {ccnt} (+{len(alias_manifest)} aliases)")


def main():
    ap = argparse.ArgumentParser(description="Stage genuine local Windows assets for satOS build-iso.sh --win-assets")
    ap.add_argument("--win-dir", default="C:\\Windows", help="Path to local Windows directory")
    ap.add_argument("--out", required=True, help="Output staging directory (kept outside git)")
    args = ap.parse_args()
    stage_assets(args.win_dir, args.out)


if __name__ == "__main__":
    sys.exit(main())
