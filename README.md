# satOS

**satOS 0.5.0 (Aero)** is a clean-room Win32/Linux operating system built on Debian Linux + Wine 11.0 + Mesa 3D/Vulkan + ReactOS 0.4.15 userland + a real **Windows 7 / Vista Aero Glass, Windows XP (Luna/Olive/Silver/Royale/Zune), Windows 98/2000 Classic, and Windows 10 Dark** XFCE4 desktop with real pixmap window frames (`xfwm4`), `picom` Kawase glass blur, native icon-grid Control Panel, and a local build-time original Windows asset importer (`Segoe UI` / `Tahoma` fonts, Windows Aero X11 cursors, original Windows wallpapers, and `.wav` system sounds).

## Editions

| Edition | Base | Kernel | Wine Layer | Boot Modes |
|---|---|---|---|---|
| `satOS 0.5 amd64` | Debian 13 (`trixie`) | `linux-image-amd64` | WineHQ Stable + multiarch `i386` WoW64 + Mesa 3D/Vulkan | Legacy BIOS + UEFI x64 |
| `satOS 0.5 i386` | Debian 12 (`bookworm`) | `linux-image-686-pae` | WineHQ Stable native 32-bit `i386` + Mesa 3D/Vulkan | Legacy BIOS + UEFI IA32 |

## Authentic Windows Eras & Original Assets

Switch live between **12 authentic Windows themes** via **Control Panel -> Windows Themes (Personalization)** (`satos-theme-gui`) or CLI (`satos-theme apply <id>`):
- **Windows 7 Aero Glass** *(default)*: `Aero-Glass-XFCE4` translucent glass borders + `picom` Kawase blur + glossy Start Orb + 40px Superbar + Show Desktop edge + `Windows-7` icons + imported `Segoe UI` & `Windows-Aero-Cursors` + original Windows wallpaper.
- **Windows Vista Aero** & **Windows 7 Basic**
- **Windows XP**: *Luna (Blue)*, *Olive Green (Homestead)*, *Silver (Metallic)*, *Royale*, *Royale Noir*, and *Zune* (`B00merang Windows-XP` real pixmap `xfwm4` + GTK + `Windows-XP` icons + `Tahoma` + ReactOS `lunar`/`lautus` `.msstyles`).
- **Windows 98 Classic** & **Windows 2000 Professional** (`Chicago95` real pixmap `xfwm4` + GTK + Win95 icons + Win95 cursors + 12 classic tiled wallpapers).
- **Windows 10 Dark** (`B00merang Windows-10-Dark` + `modern.msstyles` Dark).

## Local Original Windows Asset Importer (Optional, Kept Out of Git)

On a licensed Windows PC, stage your own fonts (`Segoe UI`, `Tahoma`, `Consolas`, `Arial`, `Marlett`), Aero cursors (converted `.cur` -> X11 `Xcursor`), wallpapers, and `.wav` sounds into an untracked directory and pass `--win-assets` to `build/build-iso.sh`:

```bash
python build/import-win-assets.py --win-dir C:\Windows --out ./win-assets
# Mount ./win-assets into satos-builder at /win-assets during build-iso.sh
```

## Build & Verify

```bash
make all
# Build bootable ISOs in Docker (auto-imports /win-assets when mounted)
docker run --rm --privileged -v "$PWD:/src:ro" -v "$PWD/out:/work" -v "$PWD/win-assets:/win-assets:ro" \
    satos-builder:latest bash /src/build/build-iso.sh --arch amd64 --work /work
```

Default live login: `satos` / `satos`.
