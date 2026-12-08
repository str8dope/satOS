#!/bin/bash
# fetch-themes.sh: Fetch & cache open-source authentic Windows themes, cursors,
# GTK/Openbox skins, tiled wallpapers, and real ecosystem icons:
#   - grassmunk/Chicago95 (GPL-3.0/MIT): Win95 Openbox + GTK + Cursors + Icons + Wallpapers
#   - B00merang-Project/Windows-XP (GPL-3.0): XP Luna/Homestead/Metallic/Royale/Zune GTK themes
#   - B00merang-Project/Windows-10-Dark (GPL-3.0): Dark GTK + Openbox theme
#   - Real icons from ReactOS icon DLLs, str8do.pe/favicon.ico, and official zonesetup.exe
set -euo pipefail

CACHE_DIR=""
REACTOS_DIR=""
OUT_DIR=""

while [ $# -gt 0 ]; do
    case "$1" in
        --cache)   CACHE_DIR="$2"; shift 2 ;;
        --reactos) REACTOS_DIR="$2"; shift 2 ;;
        --out)     OUT_DIR="$2"; shift 2 ;;
        *) echo "Unknown arg: $1" >&2; exit 2 ;;
    esac
done

if [ -z "$CACHE_DIR" ] || [ -z "$OUT_DIR" ]; then
    echo "Usage: fetch-themes.sh --cache <dir> --reactos <dir> --out <dir>" >&2
    exit 2
fi

TCACHE="$CACHE_DIR/themes"
mkdir -p "$TCACHE" "$OUT_DIR/themes" "$OUT_DIR/icons" "$OUT_DIR/cursors" \
    "$OUT_DIR/wallpapers" "$OUT_DIR/win32-icons" "$OUT_DIR/eco-icons"

fetch_tar() {
    local url="$1"
    local dst="$2"
    if [ ! -s "$dst" ]; then
        echo "Downloading $url ..."
        curl -fsSL --retry 3 -o "$dst.part" "$url"
        mv -f "$dst.part" "$dst"
    fi
}

# 1. Chicago95 (Win95 Openbox, GTK2/3, Cursors, Icons, Classic Wallpapers)
C95_TAR="$TCACHE/chicago95.tar.gz"
fetch_tar "https://codeload.github.com/grassmunk/Chicago95/tar.gz/refs/heads/master" "$C95_TAR"
C95_TMP="$TCACHE/extract-c95"
if [ ! -d "$C95_TMP/Theme/Chicago95" ]; then
    rm -rf "$C95_TMP" && mkdir -p "$C95_TMP"
    tar -xzf "$C95_TAR" -C "$C95_TMP" --strip-components=1
fi
cp -rf "$C95_TMP/Theme/Chicago95" "$OUT_DIR/themes/Chicago95"
cp -rf "$C95_TMP/Icons/Chicago95" "$OUT_DIR/icons/Chicago95"
cp -rf "$C95_TMP/Cursors/Chicago95_Standard_Cursors" "$OUT_DIR/cursors/Chicago95_Standard_Cursors"

# Copy classic Win95/98 tiled wallpapers (PNG -> 24-bit BMP via pure-Python stdlib)
python3 - "$C95_TMP/Extras/Backgrounds/Wallpaper" "$OUT_DIR/wallpapers" <<'PY'
import glob, os, struct, sys, zlib

def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    return a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)

def png_to_bmp(png_path, bmp_path):
    raw = open(png_path, "rb").read()
    if raw[:8] != b"\x89PNG\r\n\x1a\n":
        return False
    pos = 8
    w = h = bd = ct = 0
    plte = b""
    idat = bytearray()
    while pos + 8 <= len(raw):
        ln, tag = struct.unpack_from(">I4s", raw, pos)
        chunk = raw[pos + 8 : pos + 8 + ln]
        pos += 12 + ln
        if tag == b"IHDR":
            w, h, bd, ct, comp, filt, inter = struct.unpack(">IIBBBBB", chunk)
            if inter != 0 or comp != 0 or filt != 0:
                return False
        elif tag == b"PLTE":
            plte = chunk
        elif tag == b"IDAT":
            idat.extend(chunk)
        elif tag == b"IEND":
            break
    data = zlib.decompress(bytes(idat))
    bpp_map = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}
    if ct not in bpp_map:
        return False
    ch = bpp_map[ct]
    stride = (w * ch * bd + 7) // 8
    f_bpp = max(1, (ch * bd + 7) // 8)
    recon = []
    prev = bytearray(stride)
    p = 0
    for _ in range(h):
        ft = data[p]; p += 1
        row = bytearray(data[p : p + stride]); p += stride
        if ft == 1:
            for i in range(f_bpp, stride): row[i] = (row[i] + row[i - f_bpp]) & 0xFF
        elif ft == 2:
            for i in range(stride): row[i] = (row[i] + prev[i]) & 0xFF
        elif ft == 3:
            for i in range(stride):
                a = row[i - f_bpp] if i >= f_bpp else 0
                row[i] = (row[i] + ((a + prev[i]) >> 1)) & 0xFF
        elif ft == 4:
            for i in range(stride):
                a = row[i - f_bpp] if i >= f_bpp else 0
                c = prev[i - f_bpp] if i >= f_bpp else 0
                row[i] = (row[i] + paeth(a, prev[i], c)) & 0xFF
        recon.append(bytes(row))
        prev = row

    pad = (4 - (w * 3) % 4) % 4
    pad_b = b"\x00" * pad
    bmp_rows = bytearray()
    for y in range(h - 1, -1, -1):
        row = recon[y]
        out_row = bytearray(w * 3)
        for x in range(w):
            if ct == 2 and bd == 8:
                r, g, b = row[x*3], row[x*3+1], row[x*3+2]
            elif ct == 6 and bd == 8:
                r, g, b = row[x*4], row[x*4+1], row[x*4+2]
            elif ct == 0 and bd == 8:
                r = g = b = row[x]
            elif ct == 4 and bd == 8:
                r = g = b = row[x*2]
            elif ct == 3:
                if bd == 8:
                    idx = row[x]
                elif bd == 4:
                    idx = (row[x >> 1] >> (4 if (x & 1) == 0 else 0)) & 0xF
                elif bd == 2:
                    idx = (row[x >> 2] >> (6 - 2 * (x & 3))) & 0x3
                elif bd == 1:
                    idx = (row[x >> 3] >> (7 - (x & 7))) & 1
                else:
                    idx = 0
                r, g, b = plte[idx*3], plte[idx*3+1], plte[idx*3+2]
            else:
                r = g = b = 128
            out_row[x*3] = b; out_row[x*3+1] = g; out_row[x*3+2] = r
        bmp_rows.extend(out_row)
        bmp_rows.extend(pad_b)
    img_sz = len(bmp_rows)
    hdr = struct.pack("<2sIHHI", b"BM", 54 + img_sz, 0, 0, 54)
    dib = struct.pack("<IiiHHIIiiII", 40, w, h, 1, 24, 0, img_sz, 2835, 2835, 0, 0)
    with open(bmp_path, "wb") as f:
        f.write(hdr + dib + bytes(bmp_rows))
    return True

src_dir, dst_dir = sys.argv[1], sys.argv[2]
converted = 0
for png in sorted(glob.glob(os.path.join(src_dir, "*.png"))):
    base = os.path.splitext(os.path.basename(png))[0]
    if png_to_bmp(png, os.path.join(dst_dir, base + ".bmp")):
        converted += 1
print(f"Converted {converted} classic Windows wallpapers to BMP")
PY

# 2. B00merang Windows XP GTK themes (Luna, Homestead, Metallic, Royale, Royale Dark, Zune)
XP_TAR="$TCACHE/b00merang-winxp.tar.gz"
fetch_tar "https://codeload.github.com/B00merang-Project/Windows-XP/tar.gz/refs/heads/master" "$XP_TAR"
XP_TMP="$TCACHE/extract-winxp"
if [ ! -d "$XP_TMP/Windows XP Luna" ]; then
    rm -rf "$XP_TMP" && mkdir -p "$XP_TMP"
    tar -xzf "$XP_TAR" -C "$XP_TMP" --strip-components=1
fi
for t in "Windows XP Luna" "Windows XP Homestead" "Windows XP Metallic" "Windows XP Royale" "Windows XP Royale Dark" "Windows XP Zune"; do
    if [ -d "$XP_TMP/$t" ]; then
        cp -rf "$XP_TMP/$t" "$OUT_DIR/themes/$t"
    fi
done

# 3. B00merang Windows 10 Dark (GTK + Openbox-3)
W10D_TAR="$TCACHE/b00merang-win10dark.tar.gz"
fetch_tar "https://codeload.github.com/B00merang-Project/Windows-10-Dark/tar.gz/refs/heads/master" "$W10D_TAR"
W10D_TMP="$TCACHE/extract-win10dark"
if [ ! -d "$W10D_TMP/openbox-3" ]; then
    rm -rf "$W10D_TMP" && mkdir -p "$W10D_TMP"
    tar -xzf "$W10D_TAR" -C "$W10D_TMP" --strip-components=1
fi
mkdir -p "$OUT_DIR/themes/Windows-10-Dark"
cp -rf "$W10D_TMP/"* "$OUT_DIR/themes/Windows-10-Dark/"

# 4. Real ecosystem icons (str8do.pe favicon.ico + official MSN Gaming Zone icon from zonesetup.exe)
if [ ! -s "$TCACHE/str8dope.ico" ]; then
    curl -fsSL --retry 2 -o "$TCACHE/str8dope.ico" "https://str8do.pe/favicon.ico" || true
fi
if [ -s "$TCACHE/str8dope.ico" ]; then
    cp -f "$TCACHE/str8dope.ico" "$OUT_DIR/eco-icons/str8dope.ico"
fi

if [ ! -s "$TCACHE/zonesetup.exe" ]; then
    curl -fsSL --retry 2 -o "$TCACHE/zonesetup.exe" "http://zone.com.do/zone/datafiles/client/zonesetup.exe" || true
fi

# 5. Extract standalone .ico files from ReactOS icon DLLs and zonesetup.exe for windres & shell
python3 - "$REACTOS_DIR/iconlibs" "$TCACHE/zonesetup.exe" "$OUT_DIR/win32-icons" "$OUT_DIR/eco-icons" <<'PY'
import os, struct, sys

def extract_ico_by_id(pe_path, target_id, out_ico):
    if not os.path.isfile(pe_path):
        return False
    data = open(pe_path, "rb").read()
    if len(data) < 0x40 or data[:2] != b"MZ":
        return False
    pe_off = struct.unpack_from("<I", data, 0x3C)[0]
    num_sec = struct.unpack_from("<H", data, pe_off + 6)[0]
    opt_sz = struct.unpack_from("<H", data, pe_off + 20)[0]
    sec_off = pe_off + 24 + opt_sz
    rsrc_va = rsrc_raw = 0
    for i in range(num_sec):
        off = sec_off + i * 40
        if data[off:off+8].rstrip(b"\x00") == b".rsrc":
            rsrc_va, _, rsrc_raw = struct.unpack_from("<III", data, off + 12)
            break
    if not rsrc_raw:
        return False
    def read_dir(off):
        n_named, n_id = struct.unpack_from("<HH", data, off + 12)
        res = []
        p = off + 16
        for _ in range(n_named + n_id):
            nid, target = struct.unpack_from("<II", data, p)
            p += 8
            if nid & 0x80000000:
                soff = rsrc_raw + (nid & 0x7FFFFFFF)
                slen = struct.unpack_from("<H", data, soff)[0]
                key = data[soff+2:soff+2+slen*2].decode("utf-16le", errors="replace")
            else:
                key = nid
            res.append((key, bool(target & 0x80000000), rsrc_raw + (target & 0x7FFFFFFF)))
        return res
    types = {}
    for tk, isd, toff in read_dir(rsrc_raw):
        if not isd: continue
        items = {}
        for ik, isd2, ioff in read_dir(toff):
            if isd2:
                for _, isd3, loff in read_dir(ioff):
                    if not isd3:
                        dva, dsz = struct.unpack_from("<II", data, loff)
                        doff = rsrc_raw + (dva - rsrc_va)
                        items[ik] = data[doff:doff+dsz]
                        break
        types[tk] = items
    rt_icon = types.get(3, {})
    rt_grp = types.get(14, {})
    if target_id is None:
        if not rt_grp:
            return False
        target_id = sorted(rt_grp.keys(), key=lambda x: (isinstance(x, str), x))[0]
    g = rt_grp.get(target_id)
    if not g or len(g) < 6:
        return False
    _, typ, cnt = struct.unpack_from("<HHH", g, 0)
    if typ != 1 or cnt == 0:
        return False
    entries = []
    pos = 6
    for _ in range(cnt):
        if pos + 14 > len(g): break
        b = g[pos:pos+12]
        iid = struct.unpack_from("<H", g, pos+12)[0]
        pos += 14
        raw = rt_icon.get(iid)
        if raw:
            entries.append((b, raw))
    if not entries:
        return False
    hdr = struct.pack("<HHH", 0, 1, len(entries))
    dir_off = 6 + 16 * len(entries)
    dirs = bytearray()
    blobs = bytearray()
    for b, raw in entries:
        w, h, cc, resv, pl, bc, _ = struct.unpack("<BBBBHHI", b)
        dirs += struct.pack("<BBBBHHII", w, h, cc, resv, pl, bc, len(raw), dir_off + len(blobs))
        blobs += raw
    with open(out_ico, "wb") as f:
        f.write(hdr + bytes(dirs) + bytes(blobs))
    return True

iconlibs, zonesetup, win32_out, eco_out = sys.argv[1:5]
mapping = [
    ("ros-explorer.exe", 100, os.path.join(win32_out, "shell.ico")),
    ("ros-desk.cpl",     100, os.path.join(win32_out, "control.ico")),
    ("ros-appwiz.cpl",  1500, os.path.join(win32_out, "store.ico")),
    ("ros-setupapi.dll",  54, os.path.join(win32_out, "setup.ico")),
    ("ros-shell32.dll",   16, os.path.join(win32_out, "about.ico")),
    ("ros-shell32.dll",  177, os.path.join(win32_out, "run.ico")),
]
ok = 0
for dll, rid, dst in mapping:
    if extract_ico_by_id(os.path.join(iconlibs, dll), rid, dst):
        ok += 1
if extract_ico_by_id(zonesetup, None, os.path.join(eco_out, "zone.ico")):
    print("Extracted real MSN Gaming Zone icon from zonesetup.exe")
print(f"Extracted {ok}/{len(mapping)} real ReactOS .ico resources for Win32 binaries")
PY

echo "Themes & original assets ready in $OUT_DIR:"
ls -la "$OUT_DIR/themes" "$OUT_DIR/wallpapers" "$OUT_DIR/win32-icons" "$OUT_DIR/eco-icons"
