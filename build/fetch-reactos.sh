#!/bin/bash
# fetch-reactos.sh: Fetch official ReactOS 0.4.15 LiveCD and extract clean
# open-source Win32 userland binaries for satOS.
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

mkdir -p "$CACHE_DIR/reactos" "$OUT_DIR"
ZIP="$CACHE_DIR/reactos/ReactOS-0.4.15-live.zip"
EXTRACT="$CACHE_DIR/reactos/extracted"

if [ ! -s "$ZIP" ]; then
    echo "Downloading ReactOS 0.4.15 LiveCD..."
    curl -fsSL --retry 3 -o "$ZIP.part" "$REACTOS_URL"
    mv -f "$ZIP.part" "$ZIP"
fi

if [ ! -d "$EXTRACT/reactos/system32" ]; then
    rm -rf "$EXTRACT"
    mkdir -p "$EXTRACT"
    unzip -q -o "$ZIP" -d "$EXTRACT"
    ISO="$(find "$EXTRACT" -maxdepth 2 -name '*.iso' | head -n 1)"
    if [ -z "$ISO" ]; then
        echo "ERROR: No .iso found inside $ZIP" >&2
        exit 1
    fi
    SEVENZ="$(command -v 7z || command -v 7zz || true)"
    if [ -z "$SEVENZ" ]; then
        echo "ERROR: neither 7z nor 7zz found" >&2
        exit 1
    fi
    "$SEVENZ" x -y -o"$EXTRACT" "$ISO" "reactos/system32/*" "reactos/explorer.exe" "reactos/notepad.exe" >/dev/null
fi

WANT=(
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
for spec in "${WANT[@]}"; do
    src_rel="${spec%%:*}"
    dst_name="${spec##*:}"
    if [ -f "$EXTRACT/$src_rel" ] && [ ! -f "$OUT_DIR/$dst_name" ]; then
        cp -f "$EXTRACT/$src_rel" "$OUT_DIR/$dst_name"
        # Verify MZ PE header
        MAGIC="$(head -c 2 "$OUT_DIR/$dst_name" | od -An -tx1 | tr -d ' \n')"
        if [ "$MAGIC" != "4d5a" ]; then
            echo "ERROR: $dst_name is not a valid PE binary (magic=$MAGIC)" >&2
            exit 1
        fi
        COPIED=$((COPIED + 1))
    fi
done

echo "ReactOS userland ready in $OUT_DIR ($COPIED files verified PE):"
ls -la "$OUT_DIR"
