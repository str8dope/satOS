# satOS 0.5.0 Release Notes

**Codename:** Aero
**Release Type:** Real Windows 7 Aero / Vista / XP / Classic XFCE4 Desktop & Original Windows Asset Importer
**Architectures:** `amd64` (Debian 13 `trixie`, BIOS + UEFI) and `i386` (Debian 12 `bookworm`, BIOS)

## What's New in 0.5.0
- **Retired Custom C Shell & 24-Button Control Panel**: Replaced our custom-drawn shell and control form with a real XFCE4 Windows desktop stack (`xfwm4` real pixmap borders, `picom` XRender Aero translucency & soft shadows, `xfce4-panel` + `Whisker Menu`, `xfdesktop` with real icons & Trash, `Thunar` Explorer, `nm-applet`, `xfce4-pulseaudio-plugin`, `blueman`, and real icon-grid `xfce4-settings-manager` Control Panel).
- **Windows 7 Aero Glass Default + 12 Authentic Windows Themes (`satos-theme` + `satos-theme-gui`)**:
  - **Windows 7 Aero Glass** *(default)*: `B00merang-Project/Windows-7` diagonal-shimmer sky-blue Aero Glass `xfwm4` borders (patched via `build/fix-win7-xfwm4.py` for crisp black-on-white-glow title text & window icons), glossy 4-color Windows 7 Start Orb, 40px translucent Aero Superbar, two-column Aero Start Menu, Show Desktop glass peek bar, `picom` XRender compositing & shadows, `B00merang-Artwork/Windows-7` icons.
  - **Windows Vista Aero** & **Windows 7 Basic**
  - **Windows XP (6 variants)**: *Luna (Blue)*, *Olive Green (Homestead)*, *Silver (Metallic)*, *Royale*, *Royale Noir*, and *Zune* using real `B00merang-Project/Windows-XP` pixmap `xfwm4` borders + `B00merang-Artwork/Windows-XP` icons + Wine `.msstyles`.
  - **Windows 98 Classic** & **Windows 2000 Professional**: `Chicago95` real pixmap `xfwm4`, GTK, Win95 icons, Win95 cursors, and 12 classic tiled wallpapers.
  - **Windows 10 Dark**: `B00merang Windows-10-Dark` + `modern.msstyles` Dark.
- **Local Original Windows Asset Importer (`build/import-win-assets.py`)**:
  - Imports genuine Microsoft Windows fonts (`Segoe UI`, `Tahoma`, `Microsoft Sans Serif`, `Consolas`, `Arial`, `Verdana`, `Marlett`), original wallpapers (`img0.jpg`, `img19.jpg`, `ThemeA..D`), original `.wav` system sounds, and converts genuine Microsoft `aero_*.cur` cursors directly into X11 `Xcursor` files at build time (strictly outside git).
- **Full Win32 + Linux Compatibility Preserved**: Wine 11.0 (`amd64` WoW64 & `i386`), ReactOS 0.4.15 userland (`Paint`, `Solitaire`, `Spider`, `Minesweeper`, `Calculator`, `Notepad`, `WordPad`, `Task Manager`, `Command Prompt` right in Start Menu), `binfmt_misc`, `linux.exe`, live MSN Gaming Zone (`zone:` protocol + real icon), Software Center, GUI Installer (`satos-setup.exe`), Mesa 3D/Vulkan, and bare-metal `non-free-firmware`.

## Release Artifacts
- `satos-0.5.0-amd64.iso` -- Hybrid BIOS + UEFI bootable Live + Installer ISO
- `satos-0.5.0-i386.iso` -- 32-bit PAE BIOS bootable Live + Installer ISO
- `SHA256SUMS` -- Cryptographic checksums

## Live Credentials
- Live user: `satos` / `satos` (auto-login on `tty1`, passwordless `sudo`)
- Root: `root` / `satos`
