# satOS 0.2.0 (Orbit) Release Notes

## Highlights

- **Dual-Architecture Bootable Hybrid ISOs (Legacy BIOS + UEFI)**:
  - `satos-0.2.0-amd64.iso`: Debian 13 (`trixie`) + Linux `6.12` + WineHQ `11.0` WoW64 (runs 64-bit, 32-bit, and Win16 `.exe` apps) + optional `labwc` Wayland session.
  - `satos-0.2.0-i386.iso`: Debian 12 (`bookworm`) + Linux `6.1` `686-pae` + native 32-bit WineHQ `11.0`.
- **v0.2 Win32 Classic Desktop (`satos-shell.exe`)**:
  - Dynamic `~/Desktop` enumeration with real embedded `.exe`/`.ico` icon extraction (`ExtractIconExA`), right-click `New Folder` / `New Text Document` / `Delete` / `Refresh`.
  - Hybrid bottom taskbar showing both Win32 (`[W]`) and native Linux (`[L]`) windows live via `satos-bridge.py`, plus interactive vertical volume slider popup, laptop battery indicator, and live `str8do.pe` Radio play/pause tray widget (`mpv`).
  - Upgraded `satOS Control Panel` (`satos-control.exe`) with NetworkManager Wi-Fi scanner & connector, theme toggle (`Classic` / `Crimson`), `xrandr` display switcher, audio/radio controls, and disk installer trigger.
- **3D Gaming & Bare-Metal Hardware Stack**:
  - Mesa OpenGL & Vulkan drivers (`amd64` + `i386` multiarch), `winetricks`, `cabextract`, `firmware-linux-free`, `wpasupplicant`/`iw`, `zstd`, and Plymouth boot splash.
- **ReactOS 0.4.15 Open-Source Userland**:
  - `mspaint.exe`, `calc.exe`, `notepad.exe`, `wordpad.exe`, `taskmgr.exe`, `sol.exe`, `spider.exe`, `cards.dll`, `winmine.exe`, `charmap.exe`, `ros-cmd.exe`.
- **Hard-Drive Disk Installer (`satos-install`)**:
  - Interactive or unattended (`--target /dev/vda --yes`) installation to GPT (BIOS + UEFI removable) on `amd64` and MBR (BIOS) on `i386`.

## Flashing to a USB Drive for Physical Hardware

- **Linux / macOS**:
  ```bash
  sudo dd if=satos-0.2.0-amd64.iso of=/dev/sdX bs=4M status=progress oflag=sync
  ```
- **Windows**: Write with [Rufus](https://rufus.ie/) in **DD Image** mode or copy the ISO directly onto a **Ventoy** USB drive.
- Default live credentials: user `satos` / password `satos` (auto-logs in on TTY1 into the Win32 desktop).
