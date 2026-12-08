# satOS 0.4.0 Release Notes

**Codename:** Classic
**Release Type:** Authentic Windows Themes & Original Assets Overhaul
**Architectures:** `amd64` (Debian 13 `trixie`, BIOS + UEFI) and `i386` (Debian 12 `bookworm`, BIOS)

## What's New in 0.4.0
- **100% Original Open-Source Assets (Zero Procedural Icons or Fake Watermarks)**:
  - Removed all synthetic GDI box icons, generated grid wallpapers, fake orbital watermarks, and `[W]`/`[L]` taskbar tags.
  - Bundled original ReactOS 0.4.15 icon libraries (`ros-shell32.dll`, `ros-explorer.exe`, `ros-netshell.dll`, `ros-mmsys.cpl`, `ros-desk.cpl`, `ros-appwiz.cpl`, `ros-setupapi.dll`, `ros-sysdm.cpl`), genuine ReactOS `.ico` resources compiled into every `satos-*.exe` via `windres` (no Wine red wineglass icons), plus real `str8do.pe/favicon.ico` and official MSN Gaming Zone icon extracted from `zonesetup.exe`.
  - Bundled genuine Windows-compatible TrueType fonts from ReactOS (`Tahoma`, `Tahoma Bold`, `MS Sans Serif`, `Marlett`, `Arial`, `Verdana`, `Courier New`, `Times New Roman`, `Trebuchet MS`) for both Wine and Linux/Openbox/GTK.
  - Bundled original ReactOS system sounds (`ReactOS_LogOn.wav`, `ReactOS_Recycle.wav`, `ReactOS_Notify.wav`, `ReactOS_Critical_Stop.wav`).
- **Authentic Windows Theme Engine (`satos-theme`) & Live Switching**:
  - **13 built-in Windows themes**:
    - Classic: *Windows 98 Classic* (default), *Windows 95 Standard*, *Windows 2000 Professional*, *Rainy Day*, *Spruce*, *High Contrast Black*
    - Real compiled `.msstyles` via native Wine `uxtheme.dll`: *Windows XP Lunar (Blue)*, *Windows XP Olive Green*, *Windows XP Silver*, *Windows XP Royale / Lautus*, *ReactOS Mizu (Aquatic Blue)*, *Windows Modern (Light)*, *Windows Modern (Dark)*
  - **Drop-in custom `.msstyles` support**: drop any Windows XP `.msstyles` into `C:\windows\Resources\Themes\<Name>\` and satOS discovers and applies it automatically.
  - **Synchronized Linux + Win32 Chrome**: `Chicago95` (GPL/MIT) Openbox/GTK2/GTK3 themes, Windows 95 cursors, Linux icon theme, and 12 classic tiled wallpapers (`Bubbles`, `Blue Rivets`, `Black Thatch`, `Carved Stone`, `Waves`, etc.), plus `B00merang` (GPLv3) Windows XP & Windows 10 Dark themes, and official ReactOS `Mizu` wallpapers.
  - **Native `COMCTL32 v6` Manifests + `uxtheme.dll` Shell Drawing**: Every satOS Win32 app embeds a v6 Common Controls manifest so Wine's `uxtheme.dll` themes all controls natively, and `satos-shell.exe` renders `TaskBar`, `Start::Button`, `TaskBand::Toolbar`, and `TrayNotify` directly via `uxtheme.dll`.
  - **Display Properties & Control Panel Theme/Wallpaper Picker**: Switch themes and wallpapers live with one click, no reboot required.

## Release Artifacts
- `satos-0.4.0-amd64.iso` -- Hybrid BIOS + UEFI bootable Live + Installer ISO
- `satos-0.4.0-i386.iso` -- 32-bit PAE BIOS bootable Live + Installer ISO
- `SHA256SUMS` -- Cryptographic checksums for all artifacts

## Live Credentials
- Live user: `satos` / `satos` (auto-login on `tty1`, passwordless `sudo`)
- Root: `root` / `satos`

## Verification Matrix (KVM/QEMU E2E)
- `satos-0.4.0-amd64.iso` live BIOS & UEFI (OVMF): Windows 98 Classic default desktop, Start Menu, Control Panel, Software Center, Setup Wizard, Recycle Bin, plus live switching to XP Lunar, Mizu, and Modern Dark visually verified.
- `satos-0.4.0-i386.iso` live BIOS & MBR disk install+boot (`ISO` detached).
- `satos-0.4.0-amd64.iso` GPT+UEFI disk install+boot (`ISO` detached) + Mesa 3D, `labwc` Wayland, ReactOS Solitaire, and live MSN Gaming Zone (`zonesetup.exe`) verified.
