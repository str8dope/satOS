# satOS 0.5.1 Release Notes

**Codename:** Aero (Retro Slim Edition)
**Release Type:** Aggressive Retro-PC Slimming (~70% Smaller ISOs, CD-R Fit) + Full Windows 7 Aero / XP / Classic XFCE4 Stack
**Architectures:** `amd64` (Debian 13 `trixie`, BIOS + UEFI) and `i386` (Debian 12 `bookworm`, BIOS)

## What's New in 0.5.1 (Retro Slim)
- **Aggressive ~70% ISO Size Reduction (Fits on a 700 MB CD-R!)**:
  - **Stripped Wine 11.0 PE Debug Symbols**: Removed dead DWARF `.debug_*` sections from all WineHQ PE DLLs/EXEs (`x86_64-windows` and `i386-windows`) before `wineboot --init` -- shrinking `/opt/wine-stable` and `~/.wine` by ~75% with zero runtime loss and faster Wine cold boot on retro hardware.
  - **Pure 64-bit Wine 11.0 WoW64 on `amd64`**: Eliminated all 560 MB of duplicate 32-bit `:i386` Linux multiarch libraries (`libllvm19:i386`, `mesa:i386`, `libgtk-3:i386`) while keeping full 32-bit + 64-bit Win32/Win64 execution via Wine 11.0 WoW64 + stripped `i386-windows` PE DLLs.
  - **Eliminated Duplicate Debian `libwine` (725 MB)**: Switched `winetricks` to the standalone upstream script in `/usr/local/bin/winetricks` so Debian's duplicate `wine64`/`libwine` is never installed alongside WineHQ 11.0.
  - **Retro-Focused Lean Packages**: Replaced `mpv` (160 MB ffmpeg/opencv/gdal deps) with `mpg123` (0.5 MB) for `str8do.pe/radio`; dropped Plymouth, `gvfs-backends`, modern Vulkan/RX7000/Wi-Fi7 blobs, and Bluetooth from the base CD (available as 1-click **Hardware Packs** in Software Center).
  - **Clean Assets, Locales & `xz -Xbcj x86` Compression**: Fixed duplicate `Chicago95` icon copy, removed unused `Aero-Glass-XFCE4` & non-XFCE theme targets, symlinked fonts/wallpapers/media into `~/.wine`, stripped foreign locales/docs/manpages (`01-satos-nodoc`), and compressed squashfs with `xz -Xbcj x86`.
- **Zero Visual or Win32 Regressions**: Retains Windows 7 Aero Glass default desktop, two-column Aero Start Menu, all 12 live-switchable Windows themes (Aero, Vista, 6x XP, Win98, Win2000, Win10 Dark), imported Microsoft Windows fonts/wallpapers/cursors/sounds, `firefox-esr`, ReactOS apps, live MSN Gaming Zone (`zonesetup.exe` + `zone:`), Mesa OpenGL, Wayland `labwc`, and GUI disk installer.

## Release Artifacts
- `satos-0.5.1-amd64.iso` -- Hybrid BIOS + UEFI bootable Live + Installer ISO
- `satos-0.5.1-i386.iso` -- 32-bit PAE BIOS bootable Live + Installer ISO (CD-R ready for retro PCs)
- `SHA256SUMS` -- Cryptographic checksums

## Live Credentials
- Live user: `satos` / `satos` (auto-login on `tty1`, passwordless `sudo`)
- Root: `root` / `satos`
