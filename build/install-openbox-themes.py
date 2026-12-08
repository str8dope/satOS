#!/usr/bin/env python3
"""Generate authentic Windows Openbox-3 themes paired with Chicago95 pixel-art .xbm glyphs.

Installs matching Openbox themes under <themes-dir> for every satOS Windows theme:
  - satOS-Win98, satOS-Win2000, satOS-RainyDay, satOS-Spruce, satOS-HighContrast
  - satOS-XP-Luna, satOS-XP-Olive, satOS-XP-Silver, satOS-Lautus, satOS-Mizu, satOS-Modern-Light
(Chicago95 and Windows-10-Dark Openbox-3 themes are installed directly from upstream.)
"""

import argparse
import os
import shutil


THEMES = {
    "satOS-Win98": {
        "border_w": 3, "border_active": "#C0C0C0", "border_inactive": "#C0C0C0",
        "title_bg": "flat gradient horizontal", "title_c1": "#000080", "title_c2": "#1084D0", "title_txt": "#FFFFFF",
        "ititle_bg": "flat gradient horizontal", "ititle_c1": "#808080", "ititle_c2": "#B5B5B5", "ititle_txt": "#C0C0C0",
        "btn_bg": "raised bevel1 solid", "btn_c": "#C0C0C0", "btn_img": "#000000", "btn_pressed": "#B0B0B0",
        "close_c": "#C0C0C0", "close_img": "#000000",
        "menu_bg": "#C0C0C0", "menu_txt": "#000000", "menu_hi": "#000080", "menu_hi_txt": "#FFFFFF",
    },
    "satOS-Win2000": {
        "border_w": 3, "border_active": "#D4D0C8", "border_inactive": "#D4D0C8",
        "title_bg": "flat gradient horizontal", "title_c1": "#0A246A", "title_c2": "#A6CAF0", "title_txt": "#FFFFFF",
        "ititle_bg": "flat gradient horizontal", "ititle_c1": "#808080", "ititle_c2": "#C0C0C0", "ititle_txt": "#D4D0C8",
        "btn_bg": "raised bevel1 solid", "btn_c": "#D4D0C8", "btn_img": "#000000", "btn_pressed": "#BDB9B0",
        "close_c": "#D4D0C8", "close_img": "#000000",
        "menu_bg": "#D4D0C8", "menu_txt": "#000000", "menu_hi": "#0A246A", "menu_hi_txt": "#FFFFFF",
    },
    "satOS-XP-Luna": {
        "border_w": 3, "border_active": "#0054E3", "border_inactive": "#7A96DF",
        "title_bg": "raised gradient vertical", "title_c1": "#3D95FF", "title_c2": "#0054E3", "title_txt": "#FFFFFF",
        "ititle_bg": "raised gradient vertical", "ititle_c1": "#9DB9EB", "ititle_c2": "#7A96DF", "ititle_txt": "#D8E4F8",
        "btn_bg": "raised gradient vertical", "btn_c": "#3D8BFF", "btn_img": "#FFFFFF", "btn_pressed": "#1B56C4",
        "close_c": "#E04B35", "close_img": "#FFFFFF",
        "menu_bg": "#FFFFFF", "menu_txt": "#000000", "menu_hi": "#316AC5", "menu_hi_txt": "#FFFFFF",
    },
    "satOS-XP-Olive": {
        "border_w": 3, "border_active": "#8BA169", "border_inactive": "#B5BE9C",
        "title_bg": "raised gradient vertical", "title_c1": "#B6C793", "title_c2": "#8BA169", "title_txt": "#FFFFFF",
        "ititle_bg": "raised gradient vertical", "ititle_c1": "#D0D6BE", "ititle_c2": "#B5BE9C", "ititle_txt": "#F2F4EC",
        "btn_bg": "raised gradient vertical", "btn_c": "#A9BD86", "btn_img": "#FFFFFF", "btn_pressed": "#7A9058",
        "close_c": "#D86238", "close_img": "#FFFFFF",
        "menu_bg": "#FFFFFF", "menu_txt": "#000000", "menu_hi": "#93A070", "menu_hi_txt": "#FFFFFF",
    },
    "satOS-XP-Silver": {
        "border_w": 3, "border_active": "#787C8E", "border_inactive": "#BCBEC9",
        "title_bg": "raised gradient vertical", "title_c1": "#E8EAF2", "title_c2": "#A8ACBE", "title_txt": "#000000",
        "ititle_bg": "raised gradient vertical", "ititle_c1": "#F0F1F6", "ititle_c2": "#CFD1DC", "ititle_txt": "#666674",
        "btn_bg": "raised gradient vertical", "btn_c": "#D5D8E4", "btn_img": "#222228", "btn_pressed": "#A6AAB9",
        "close_c": "#D64C3A", "close_img": "#FFFFFF",
        "menu_bg": "#FFFFFF", "menu_txt": "#000000", "menu_hi": "#7A809C", "menu_hi_txt": "#FFFFFF",
    },
    "satOS-Lautus": {
        "border_w": 2, "border_active": "#24282E", "border_inactive": "#52565C",
        "title_bg": "raised gradient vertical", "title_c1": "#484D56", "title_c2": "#1D2024", "title_txt": "#FFFFFF",
        "ititle_bg": "flat gradient vertical", "ititle_c1": "#60646A", "ititle_c2": "#484B50", "ititle_txt": "#CCCCCC",
        "btn_bg": "raised solid", "btn_c": "#3E434B", "btn_img": "#FFFFFF", "btn_pressed": "#262A30",
        "close_c": "#B83B3B", "close_img": "#FFFFFF",
        "menu_bg": "#EFEFF3", "menu_txt": "#000000", "menu_hi": "#345480", "menu_hi_txt": "#FFFFFF",
    },
    "satOS-Mizu": {
        "border_w": 2, "border_active": "#21578D", "border_inactive": "#B8C4D0",
        "title_bg": "flat solid", "title_c1": "#FFFFFF", "title_c2": "#FFFFFF", "title_txt": "#000000",
        "ititle_bg": "flat solid", "ititle_c1": "#F0F0F0", "ititle_c2": "#F0F0F0", "ititle_txt": "#707070",
        "btn_bg": "flat solid", "btn_c": "#F2F5F9", "btn_img": "#21578D", "btn_pressed": "#D6E4F2",
        "close_c": "#E81123", "close_img": "#FFFFFF",
        "menu_bg": "#FFFFFF", "menu_txt": "#000000", "menu_hi": "#21578D", "menu_hi_txt": "#FFFFFF",
    },
    "satOS-Modern-Light": {
        "border_w": 1, "border_active": "#0078D7", "border_inactive": "#AAAAAA",
        "title_bg": "flat solid", "title_c1": "#FFFFFF", "title_c2": "#FFFFFF", "title_txt": "#000000",
        "ititle_bg": "flat solid", "ititle_c1": "#F2F2F2", "ititle_c2": "#F2F2F2", "ititle_txt": "#777777",
        "btn_bg": "flat solid", "btn_c": "#FFFFFF", "btn_img": "#000000", "btn_pressed": "#E0E0E0",
        "close_c": "#E81123", "close_img": "#FFFFFF",
        "menu_bg": "#F4F4F4", "menu_txt": "#000000", "menu_hi": "#0078D7", "menu_hi_txt": "#FFFFFF",
    },
    "satOS-RainyDay": {
        "border_w": 3, "border_active": "#8399B1", "border_inactive": "#8399B1",
        "title_bg": "flat gradient horizontal", "title_c1": "#4F657D", "title_c2": "#8399B1", "title_txt": "#FFFFFF",
        "ititle_bg": "flat gradient horizontal", "ititle_c1": "#808080", "ititle_c2": "#B0B8C0", "ititle_txt": "#D2DAE2",
        "btn_bg": "raised bevel1 solid", "btn_c": "#8399B1", "btn_img": "#000000", "btn_pressed": "#6D839B",
        "close_c": "#8399B1", "close_img": "#000000",
        "menu_bg": "#8399B1", "menu_txt": "#000000", "menu_hi": "#4F657D", "menu_hi_txt": "#FFFFFF",
    },
    "satOS-Spruce": {
        "border_w": 3, "border_active": "#A4C8B4", "border_inactive": "#A4C8B4",
        "title_bg": "flat gradient horizontal", "title_c1": "#589070", "title_c2": "#A4C8B4", "title_txt": "#FFFFFF",
        "ititle_bg": "flat gradient horizontal", "ititle_c1": "#789080", "ititle_c2": "#A8BCB0", "ititle_txt": "#E0ECE4",
        "btn_bg": "raised bevel1 solid", "btn_c": "#A4C8B4", "btn_img": "#000000", "btn_pressed": "#8CB29C",
        "close_c": "#A4C8B4", "close_img": "#000000",
        "menu_bg": "#A4C8B4", "menu_txt": "#000000", "menu_hi": "#589070", "menu_hi_txt": "#FFFFFF",
    },
    "satOS-HighContrast": {
        "border_w": 3, "border_active": "#FFFFFF", "border_inactive": "#808080",
        "title_bg": "flat solid", "title_c1": "#0000FF", "title_c2": "#0000FF", "title_txt": "#FFFFFF",
        "ititle_bg": "flat solid", "ititle_c1": "#008000", "ititle_c2": "#008000", "ititle_txt": "#FFFFFF",
        "btn_bg": "flat solid border", "btn_c": "#000000", "btn_img": "#FFFFFF", "btn_pressed": "#008000",
        "close_c": "#000000", "close_img": "#FFFFFF",
        "menu_bg": "#000000", "menu_txt": "#FFFFFF", "menu_hi": "#008000", "menu_hi_txt": "#FFFFFF",
    },
}


def write_themerc(dst_dir, spec, xbm_src_dir):
    ob3 = os.path.join(dst_dir, "openbox-3")
    os.makedirs(ob3, exist_ok=True)
    # Reuse genuine Chicago95 pixel-art .xbm window button glyphs when available
    if xbm_src_dir and os.path.isdir(xbm_src_dir):
        for fn in os.listdir(xbm_src_dir):
            if fn.endswith(".xbm"):
                shutil.copyfile(os.path.join(xbm_src_dir, fn), os.path.join(ob3, fn))

    rc = f"""# Auto-generated Windows Openbox-3 theme for satOS
border.width: {spec['border_w']}
padding.width: 3
padding.height: 3
window.handle.width: 0
window.client.padding.width: 0
window.client.padding.height: 0
window.label.text.justify: left

window.active.border.color: {spec['border_active']}
window.inactive.border.color: {spec['border_inactive']}

window.active.title.bg: {spec['title_bg']}
window.active.title.bg.color: {spec['title_c1']}
window.active.title.bg.colorTo: {spec['title_c2']}
window.active.title.separator.color: {spec['border_active']}
window.active.label.bg: parentrelative
window.active.label.text.color: {spec['title_txt']}

window.inactive.title.bg: {spec['ititle_bg']}
window.inactive.title.bg.color: {spec['ititle_c1']}
window.inactive.title.bg.colorTo: {spec['ititle_c2']}
window.inactive.title.separator.color: {spec['border_inactive']}
window.inactive.label.bg: parentrelative
window.inactive.label.text.color: {spec['ititle_txt']}

window.active.button.unpressed.bg: {spec['btn_bg']}
window.active.button.unpressed.bg.color: {spec['btn_c']}
window.active.button.unpressed.bg.border.color: #404040
window.active.button.unpressed.image.color: {spec['btn_img']}

window.active.button.hover.bg: {spec['btn_bg']}
window.active.button.hover.bg.color: {spec['btn_c']}
window.active.button.hover.bg.border.color: #202020
window.active.button.hover.image.color: {spec['btn_img']}

window.active.button.pressed.bg: sunken solid
window.active.button.pressed.bg.color: {spec['btn_pressed']}
window.active.button.pressed.image.color: {spec['btn_img']}

window.active.button.close.unpressed.bg: {spec['btn_bg']}
window.active.button.close.unpressed.bg.color: {spec['close_c']}
window.active.button.close.unpressed.image.color: {spec['close_img']}

window.active.button.close.hover.bg: {spec['btn_bg']}
window.active.button.close.hover.bg.color: {spec['close_c']}
window.active.button.close.hover.image.color: {spec['close_img']}

window.inactive.button.unpressed.bg: {spec['btn_bg']}
window.inactive.button.unpressed.bg.color: {spec['btn_c']}
window.inactive.button.unpressed.image.color: #666666

menu.border.width: 1
menu.border.color: #404040
menu.title.bg: flat solid
menu.title.bg.color: {spec['title_c1']}
menu.title.text.color: {spec['title_txt']}
menu.items.bg: flat solid
menu.items.bg.color: {spec['menu_bg']}
menu.items.text.color: {spec['menu_txt']}
menu.items.active.bg: flat solid
menu.items.active.bg.color: {spec['menu_hi']}
menu.items.active.text.color: {spec['menu_hi_txt']}
menu.separator.color: #808080
"""
    with open(os.path.join(ob3, "themerc"), "w", encoding="utf-8") as f:
        f.write(rc)


def main():
    ap = argparse.ArgumentParser(description="Install satOS Windows Openbox-3 themes")
    ap.add_argument("--themes-dir", required=True)
    ap.add_argument("--xbm-src", default="")
    args = ap.parse_args()
    os.makedirs(args.themes_dir, exist_ok=True)
    for name, spec in THEMES.items():
        write_themerc(os.path.join(args.themes_dir, name), spec, args.xbm_src)
    print(f"Installed {len(THEMES)} Windows Openbox-3 themes into {args.themes_dir}")


if __name__ == "__main__":
    main()
