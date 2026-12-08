#!/bin/bash
# fetch-themes.sh: Fetch & cache authentic Windows 7 Aero, Vista, XP, 95/98, and 10
# XFCE4/GTK/xfwm4 pixmap themes, icon packs, cursors, classic wallpapers, and real icons:
#   - xRUS47x/Aero-Glass-XFCE4 (CC0): Windows 7 Aero Glass GTK3 + xfwm4 + panel/WhiskerMenu + picom
#   - B00merang-Project/Windows-7, Windows-Vista, Windows-XP, Windows-10-Dark (GPL-3.0)
#   - B00merang-Artwork/Windows-7, Windows-XP, Windows-10-Dark (real Windows icon packs)
#   - grassmunk/Chicago95 (GPL-3.0/MIT): Win95/98/2000 GTK/xfwm4/Icons/Cursors/Wallpapers
#   - Real icons from ReactOS DLLs, str8do.pe/favicon.ico, and official zonesetup.exe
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
    "$OUT_DIR/wallpapers" "$OUT_DIR/win32-icons" "$OUT_DIR/eco-icons" "$OUT_DIR/pixmaps"

fetch_extract() {
    local url="$1"
    local tar_name="$2"
    local dir_name="$3"
    local tar_path="$TCACHE/$tar_name"
    local ext_dir="$TCACHE/$dir_name"
    if [ ! -s "$tar_path" ]; then
        echo "Downloading $url ..."
        curl -fsSL --retry 3 -o "$tar_path.part" "$url"
        mv -f "$tar_path.part" "$tar_path"
    fi
    if [ ! -d "$ext_dir" ] || [ -z "$(ls -A "$ext_dir" 2>/dev/null || true)" ]; then
        rm -rf "$ext_dir" && mkdir -p "$ext_dir"
        tar -xzf "$tar_path" -C "$ext_dir" --strip-components=1
    fi
}

# 1. B00merang Windows 7 & Windows Vista GTK + xfwm4 themes
fetch_extract "https://codeload.github.com/B00merang-Project/Windows-7/tar.gz/refs/heads/master" "b00merang-win7.tar.gz" "extract-win7"
rm -rf "$OUT_DIR/themes/Windows-7" && mkdir -p "$OUT_DIR/themes/Windows-7"
cp -rf "$TCACHE/extract-win7/"* "$OUT_DIR/themes/Windows-7/"

fetch_extract "https://codeload.github.com/B00merang-Project/Windows-Vista/tar.gz/refs/heads/master" "b00merang-vista.tar.gz" "extract-vista"
rm -rf "$OUT_DIR/themes/Windows-Vista" && mkdir -p "$OUT_DIR/themes/Windows-Vista"
cp -rf "$TCACHE/extract-vista/"* "$OUT_DIR/themes/Windows-Vista/"

# 2. B00merang Windows XP GTK + xfwm4 pixmap themes (Luna, Homestead, Metallic, Royale, Royale Dark, Zune)
fetch_extract "https://codeload.github.com/B00merang-Project/Windows-XP/tar.gz/refs/heads/master" "b00merang-winxp.tar.gz" "extract-winxp"
for t in "Windows XP Luna" "Windows XP Homestead" "Windows XP Metallic" "Windows XP Royale" "Windows XP Royale Dark" "Windows XP Zune"; do
    if [ -d "$TCACHE/extract-winxp/$t" ]; then
        rm -rf "$OUT_DIR/themes/$t"
        cp -rf "$TCACHE/extract-winxp/$t" "$OUT_DIR/themes/$t"
    fi
done

# 3. B00merang Windows 10 Dark GTK + xfwm4
fetch_extract "https://codeload.github.com/B00merang-Project/Windows-10-Dark/tar.gz/refs/heads/master" "b00merang-win10dark.tar.gz" "extract-win10dark"
rm -rf "$OUT_DIR/themes/Windows-10-Dark" && mkdir -p "$OUT_DIR/themes/Windows-10-Dark"
cp -rf "$TCACHE/extract-win10dark/"* "$OUT_DIR/themes/Windows-10-Dark/"

# 4. Chicago95 (Win95/98/2000 GTK + xfwm4 + Icons + Cursors + Classic Wallpapers)
fetch_extract "https://codeload.github.com/grassmunk/Chicago95/tar.gz/refs/heads/master" "chicago95.tar.gz" "extract-c95"
rm -rf "$OUT_DIR/themes/Chicago95" "$OUT_DIR/icons/Chicago95" "$OUT_DIR/cursors/Chicago95_Standard_Cursors"
cp -rf "$TCACHE/extract-c95/Theme/Chicago95" "$OUT_DIR/themes/Chicago95"
cp -rf "$TCACHE/extract-c95/Icons/Chicago95" "$OUT_DIR/icons/Chicago95"
cp -rf "$TCACHE/extract-c95/Cursors/Chicago95_Standard_Cursors" "$OUT_DIR/cursors/Chicago95_Standard_Cursors"

# Copy classic Win95/98 tiled wallpapers (keep original PNGs for XFCE AND BMPs for Wine)
cp -f "$TCACHE/extract-c95/Extras/Backgrounds/Wallpaper/"*.png "$OUT_DIR/wallpapers/" 2>/dev/null || true

# 5. B00merang-Artwork icon packs (Windows-7, Windows-XP, Windows-10-Dark)
fetch_extract "https://codeload.github.com/B00merang-Artwork/Windows-7/tar.gz/refs/heads/master" "art-win7.tar.gz" "extract-art-win7"
rm -rf "$OUT_DIR/icons/Windows-7" && mkdir -p "$OUT_DIR/icons/Windows-7"
cp -rf "$TCACHE/extract-art-win7/"* "$OUT_DIR/icons/Windows-7/"
if [ -f "$OUT_DIR/icons/Windows-7/extras/start-here/win2-7.png" ]; then
    cp -f "$OUT_DIR/icons/Windows-7/extras/start-here/win2-7.png" "$OUT_DIR/pixmaps/win7-start-orb.png"
fi
if [ -f "$OUT_DIR/icons/Windows-7/extras/start-here/win2-7classic.png" ]; then
    cp -f "$OUT_DIR/icons/Windows-7/extras/start-here/win2-7classic.png" "$OUT_DIR/pixmaps/win-classic-flag.png"
fi

fetch_extract "https://codeload.github.com/B00merang-Artwork/Windows-XP/tar.gz/refs/heads/master" "art-winxp.tar.gz" "extract-art-winxp"
rm -rf "$OUT_DIR/icons/Windows-XP" && mkdir -p "$OUT_DIR/icons/Windows-XP"
cp -rf "$TCACHE/extract-art-winxp/"* "$OUT_DIR/icons/Windows-XP/"

fetch_extract "https://codeload.github.com/B00merang-Artwork/Windows-10-Dark/tar.gz/refs/heads/master" "art-win10dark.tar.gz" "extract-art-win10dark"
rm -rf "$OUT_DIR/icons/Windows-10-Dark" && mkdir -p "$OUT_DIR/icons/Windows-10-Dark"
cp -rf "$TCACHE/extract-art-win10dark/"* "$OUT_DIR/icons/Windows-10-Dark/"

# Trim non-XFCE desktop targets (gnome-shell, gtk-4.0, metacity, unity, plank) and 256/512px icons for retro slimness
rm -rf "$OUT_DIR/themes/Aero-Glass-XFCE4"
for td in "$OUT_DIR/themes/"*; do
    [ -d "$td" ] || continue
    rm -rf "$td/gnome-shell" "$td/gtk-4.0" "$td/metacity-1" "$td/unity" "$td/plank" "$td/openbox-3" "$td/xfce-notify-4.0"
    if [ -d "$td/cinnamon" ]; then
        find "$td/cinnamon" -mindepth 1 ! -name "panel.png" -exec rm -rf {} + 2>/dev/null || true
    fi
done
rm -rf "$OUT_DIR/icons/Windows-10-Dark/256x256" "$OUT_DIR/icons/Windows-10-Dark/512x512" "$OUT_DIR/icons/Windows-7/extras"

# 7. Real ecosystem icons (str8do.pe favicon.ico + official MSN Gaming Zone icon from zonesetup.exe)
if [ ! -s "$TCACHE/str8dope.ico" ]; then
    curl -fsSL --retry 2 -o "$TCACHE/str8dope.ico" "https://str8do.pe/favicon.ico" || true
fi
if [ -s "$TCACHE/str8dope.ico" ]; then
    cp -f "$TCACHE/str8dope.ico" "$OUT_DIR/eco-icons/str8dope.ico"
fi

if [ ! -s "$TCACHE/zonesetup.exe" ]; then
    curl -fsSL --retry 2 -o "$TCACHE/zonesetup.exe" "http://zone.com.do/zone/datafiles/client/zonesetup.exe" || true
fi

# 8. Extract real .ico resources + convert zone.ico -> zone.png + create 1x1 transparent PNG for WhiskerMenu orb
python3 - "$REACTOS_DIR/iconlibs" "$TCACHE/zonesetup.exe" "$OUT_DIR/win32-icons" "$OUT_DIR/eco-icons" "$OUT_DIR/pixmaps" <<'PY'
import os, struct, sys, zlib

def write_png_rgba(path, w, h, rgba):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    rows = bytearray()
    for y in range(h):
        rows.append(0)
        rows.extend(rgba[y * w * 4 : (y + 1) * w * 4])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(rows), 6)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b""))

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

def ico_to_png(ico_path, png_path):
    if not os.path.isfile(ico_path):
        return False
    data = open(ico_path, "rb").read()
    if len(data) < 22:
        return False
    _, typ, cnt = struct.unpack_from("<HHH", data, 0)
    if typ != 1 or cnt == 0:
        return False
    best = None
    for i in range(cnt):
        bw, bh, _, _, _, bc, sz, off = struct.unpack_from("<BBBBHHII", data, 6 + i * 16)
        w = 256 if bw == 0 else bw
        blob = data[off : off + sz]
        if blob[:8] == b"\x89PNG\r\n\x1a\n":
            open(png_path, "wb").write(blob)
            return True
        if best is None or w > best[0]:
            best = (w, blob)
    if not best:
        return False
    _, blob = best
    hsz, w, dh, _, bpp = struct.unpack_from("<IiiHH", blob, 0)
    h = abs(dh) // 2
    rgba = bytearray(w * h * 4)
    if bpp == 32:
        for y in range(h):
            sy = h - 1 - y
            for x in range(w):
                si = hsz + (sy * w + x) * 4
                b, g, r, a = blob[si:si+4]
                di = (y * w + x) * 4
                rgba[di:di+4] = bytes((r, g, b, a))
    elif bpp in (4, 8):
        nc = 1 << bpp
        pal = hsz
        xor_off = pal + nc * 4
        xstr = ((w * bpp + 31) // 32) * 4
        and_off = xor_off + xstr * h
        astr = ((w + 31) // 32) * 4
        for y in range(h):
            sy = h - 1 - y
            for x in range(w):
                ai = and_off + sy * astr + (x >> 3)
                if ai < len(blob) and (blob[ai] & (0x80 >> (x & 7))):
                    continue
                if bpp == 4:
                    bv = blob[xor_off + sy * xstr + (x >> 1)]
                    idx = (bv >> (4 if (x & 1) == 0 else 0)) & 0xF
                else:
                    idx = blob[xor_off + sy * xstr + x]
                b, g, r = blob[pal + idx*4 : pal + idx*4 + 3]
                di = (y * w + x) * 4
                rgba[di:di+4] = bytes((r, g, b, 255))
    else:
        return False
    write_png_rgba(png_path, w, h, bytes(rgba))
    return True

iconlibs, zonesetup, win32_out, eco_out, pix_out = sys.argv[1:6]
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
zone_ico = os.path.join(eco_out, "zone.ico")
if extract_ico_by_id(zonesetup, None, zone_ico):
    ico_to_png(zone_ico, os.path.join(pix_out, "satos-zone.png"))
    print("Extracted real MSN Gaming Zone icon (.ico + .png) from zonesetup.exe")
ico_to_png(os.path.join(eco_out, "str8dope.ico"), os.path.join(pix_out, "satos-str8dope.png"))
# 1x1 transparent PNG so WhiskerMenu button displays Aero-Glass-XFCE4's real Start Orb CSS cleanly
write_png_rgba(os.path.join(pix_out, "satos-transparent.png"), 1, 1, b"\x00\x00\x00\x00")
print(f"Extracted {ok}/{len(mapping)} ReactOS .ico resources + XFCE pixmaps")
PY

echo "All XFCE Windows themes & icon packs ready in $OUT_DIR:"
ls -la "$OUT_DIR/themes" "$OUT_DIR/icons" "$OUT_DIR/pixmaps"
