#!/usr/bin/env python3
"""Fix upstream B00merang Windows-7 xfwm4 titlebar slices so window titles and app icons render.

Upstream Windows-7/xfwm4 ships title-1..5 all at 553px width, which pushes title-3 (the text region)
off-screen on standard windows, and omits menu-*.png needed for show_app_icon=true.
This crops title-1/2/4/5 to 2px edge slices and creates 20px menu-*.png slices from title-3,
plus writes crisp Windows 7 Aero black-on-white-glow titlebar text colors into themerc.
"""

import os
import sys
from PIL import Image


def fix_dir(d):
    if not os.path.isdir(d):
        return
    for state in ("active", "inactive"):
        src = os.path.join(d, f"title-3-{state}.png")
        if not os.path.isfile(src):
            continue
        im = Image.open(src).convert("RGBA")
        w, h = im.size
        left2 = im.crop((0, 0, min(2, w), h))
        right2 = im.crop((max(0, w - 2), 0, w, h))
        for idx in (1, 2):
            left2.save(os.path.join(d, f"title-{idx}-{state}.png"))
        for idx in (4, 5):
            right2.save(os.path.join(d, f"title-{idx}-{state}.png"))
        mw = min(20, w)
        menu = im.crop((0, 0, mw, h))
        menu.save(os.path.join(d, f"menu-{state}.png"))
        if state == "active":
            menu.save(os.path.join(d, "menu-prelight.png"))
            menu.save(os.path.join(d, "menu-pressed.png"))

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
