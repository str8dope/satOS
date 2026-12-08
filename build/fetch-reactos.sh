#!/bin/bash
# fetch-reactos.sh: Fetch official ReactOS 0.4.15 LiveCD and extract clean
# open-source Win32 userland binaries, icon libraries, .msstyles visual themes,
# Windows-compatible TrueType fonts, original wallpapers, and system sounds.
set -euo pipefail

CACHE_DIR=""
OUT_DIR=""
REACTOS_URL="https://github.com/reactos/reactos/releases/download/0.4.15-release/ReactOS-0.4.15-release-1-gdbb43bbaeb2-x86-live.zip"

while [ $# -gt 0 ]; do
    case "$1" in
        --cache) CACHE_DIR="$2"; shift 2 ;;
        --out)   OUT_DIR="$2"; shift 2 ;;
        *) echo "Unknown arg: $1" >&2; exit 2 ;;
    esac
done

if [ -z "$CACHE_DIR" ] || [ -z "$OUT_DIR" ]; then
    echo "Usage: fetch-reactos.sh --cache <dir> --out <dir>" >&2
    exit 2
fi

mkdir -p "$CACHE_DIR/reactos" "$OUT_DIR" \
    "$OUT_DIR/iconlibs" "$OUT_DIR/themes" "$OUT_DIR/fonts" "$OUT_DIR/wallpapers" "$OUT_DIR/media"
ZIP="$CACHE_DIR/reactos/ReactOS-0.4.15-live.zip"
EXTRACT="$CACHE_DIR/reactos/extracted"

if [ ! -s "$ZIP" ]; then
    echo "Downloading ReactOS 0.4.15 LiveCD..."
    curl -fsSL --retry 3 -o "$ZIP.part" "$REACTOS_URL"
    mv -f "$ZIP.part" "$ZIP"
fi

if [ ! -d "$EXTRACT/reactos/Resources/Themes" ] || [ ! -d "$EXTRACT/reactos/Fonts" ]; then
    mkdir -p "$EXTRACT"
    ISO="$(find "$EXTRACT" -maxdepth 2 -name '*.iso' 2>/dev/null | head -n 1 || true)"
    if [ -z "$ISO" ]; then
        unzip -q -o "$ZIP" -d "$EXTRACT"
        ISO="$(find "$EXTRACT" -maxdepth 2 -name '*.iso' | head -n 1)"
    fi
    if [ -z "$ISO" ]; then
        echo "ERROR: No .iso found inside $ZIP" >&2
        exit 1
    fi
    SEVENZ="$(command -v 7z || command -v 7zz || true)"
    if [ -z "$SEVENZ" ]; then
        echo "ERROR: neither 7z nor 7zz found" >&2
        exit 1
    fi
    "$SEVENZ" x -y -o"$EXTRACT" "$ISO" \
        "reactos/system32/*" \
        "reactos/explorer.exe" \
        "reactos/notepad.exe" \
        "reactos/Resources/*" \
        "reactos/Fonts/*" \
        "reactos/Web/*" \
        "reactos/media/*" >/dev/null
fi

# 1. Core open-source Win32 userland apps
WANT_APPS=(
    "reactos/system32/mspaint.exe:mspaint.exe"
    "reactos/system32/calc.exe:calc.exe"
    "reactos/system32/notepad.exe:notepad.exe"
    "reactos/notepad.exe:notepad.exe"
    "reactos/system32/wordpad.exe:wordpad.exe"
    "reactos/system32/taskmgr.exe:taskmgr.exe"
    "reactos/system32/sol.exe:sol.exe"
    "reactos/system32/spider.exe:spider.exe"
    "reactos/system32/cards.dll:cards.dll"
    "reactos/system32/winmine.exe:winmine.exe"
    "reactos/system32/charmap.exe:charmap.exe"
    "reactos/system32/cmd.exe:ros-cmd.exe"
)

COPIED=0
for spec in "${WANT_APPS[@]}"; do
    src_rel="${spec%%:*}"
    dst_name="${spec##*:}"
    if [ -f "$EXTRACT/$src_rel" ]; then
        cp -f "$EXTRACT/$src_rel" "$OUT_DIR/$dst_name"
        MAGIC="$(head -c 2 "$OUT_DIR/$dst_name" | od -An -tx1 | tr -d ' \n')"
        if [ "$MAGIC" != "4d5a" ]; then
            echo "ERROR: $dst_name is not a valid PE binary (magic=$MAGIC)" >&2
            exit 1
        fi
        COPIED=$((COPIED + 1))
    fi
done

# 2. Original ReactOS icon resource DLLs/EXEs (prefixed ros-* so they never shadow Wine system32)
WANT_ICONS=(
    "reactos/system32/shell32.dll:ros-shell32.dll"
    "reactos/explorer.exe:ros-explorer.exe"
    "reactos/system32/netshell.dll:ros-netshell.dll"
    "reactos/system32/mmsys.cpl:ros-mmsys.cpl"
    "reactos/system32/desk.cpl:ros-desk.cpl"
    "reactos/system32/appwiz.cpl:ros-appwiz.cpl"
    "reactos/system32/setupapi.dll:ros-setupapi.dll"
    "reactos/system32/sysdm.cpl:ros-sysdm.cpl"
)

ICON_LIBS=0
for spec in "${WANT_ICONS[@]}"; do
    src_rel="${spec%%:*}"
    dst_name="${spec##*:}"
    if [ -f "$EXTRACT/$src_rel" ]; then
        cp -f "$EXTRACT/$src_rel" "$OUT_DIR/iconlibs/$dst_name"
        ICON_LIBS=$((ICON_LIBS + 1))
    fi
done

# 3. Genuine compiled Windows .msstyles visual styles (Lunar, Lautus, Mizu, Modern)
if [ -d "$EXTRACT/reactos/Resources/Themes" ]; then
    cp -rf "$EXTRACT/reactos/Resources/Themes/"* "$OUT_DIR/themes/"
fi

# 4. Authentic Windows-compatible TrueType fonts (Tahoma, MS Sans Serif, Marlett, Arial, Courier, etc.)
if [ -d "$EXTRACT/reactos/Fonts" ]; then
    cp -f "$EXTRACT/reactos/Fonts/"*.ttf "$OUT_DIR/fonts/" 2>/dev/null || true
fi

# 5. Original ReactOS wallpapers and system sounds
if [ -d "$EXTRACT/reactos/Web/Wallpaper" ]; then
    cp -f "$EXTRACT/reactos/Web/Wallpaper/"*.bmp "$OUT_DIR/wallpapers/" 2>/dev/null || true
fi
if [ -d "$EXTRACT/reactos/media" ]; then
    cp -f "$EXTRACT/reactos/media/"*.wav "$OUT_DIR/media/" 2>/dev/null || true
fi

echo "ReactOS 0.4.15 assets ready in $OUT_DIR:"
echo "  Apps: $COPIED PE binaries | Icon DLLs: $ICON_LIBS | Themes: $(find "$OUT_DIR/themes" -name '*.msstyles' | wc -l) .msstyles | Fonts: $(ls "$OUT_DIR/fonts/"*.ttf 2>/dev/null | wc -l) .ttf | Wallpapers: $(ls "$OUT_DIR/wallpapers/"*.bmp 2>/dev/null | wc -l) | Sounds: $(ls "$OUT_DIR/media/"*.wav 2>/dev/null | wc -l)"
