# satOS 0.3.0 (Horizon) Release Notes

## Highlights

- **Classic Win32 GUI Installer Wizard (`satos-setup.exe`)**:
  - 5-step Windows 98/2000-style installer wizard: Welcome -> Target Drive Picker (`lsblk`) -> Hostname & User Account -> Live Progress Bar & Log -> Reboot Now.
  - Installs GPT (BIOS + UEFI removable) on `amd64` and MBR (BIOS) on `i386` via `satos-install`.
- **satOS Software Center (`satos-store.exe` + `satos-store`)**:
  - One-click Win32 app catalog for MSN Gaming Zone, DirectX 9 / corefonts (`winetricks`), DOSBox, RetroArch, VLC, Audacity, GIMP, Geany, 7-Zip, and LibreOffice.
- **Daily-Driver Win32 Desktop (`satos-shell.exe`)**:
  - Recycle Bin with empty/full desktop icons, move-to-Trash (`~/.local/share/Trash/files`), and `Empty Recycle Bin`.
  - Drag-to-reposition desktop icons with persistent positions (`~/.satos-desktop-pos.ini`) + `Reset Icon Layout`.
  - Inline `F2` / right-click Rename on desktop files and folders.
  - Dynamic `~/Desktop` scanning with embedded `.exe`/`.ico` icon extraction (`ExtractIconExA`).
  - Hybrid taskbar tracking both Win32 (`[W]`) and Linux (`[L]`) windows, interactive vertical volume slider, laptop battery indicator, and live `str8do.pe` Radio tray widget.
- **Bare-Metal Hardware & Gaming Completeness**:
  - Added `firmware-iwlwifi`, `firmware-realtek`, `firmware-amd-graphics`, `firmware-misc-nonfree`, `bluez`, and `mesa-utils` alongside Mesa OpenGL/Vulkan (`amd64` + `i386` multiarch), `winetricks`, `cabextract`, `mpv`, and Plymouth.
  - Upgraded `satOS Control Panel` (`satos-control.exe`) with NetworkManager Wi-Fi, BlueZ Bluetooth scanner, Multi-Monitor (`Auto` / `Extend` / `Mirror`) `xrandr` controls, and OTA Update checker (`satos-update`).
- **Verified E2E on Real KVM/QEMU**:
  - Verified Legacy BIOS, UEFI (OVMF), GPT/UEFI + MBR/BIOS hard-drive installation, `labwc` Wayland compositor on `amd64`, Mesa OpenGL (`glxinfo`), official signed MSN Gaming Zone `zonesetup.exe`, and ReactOS `sol.exe` + `mspaint.exe` inside Wine 11.0.

## Flashing to a USB Drive

- **Linux / macOS**:
  ```bash
  sudo dd if=satos-0.3.0-amd64.iso of=/dev/sdX bs=4M status=progress oflag=sync
  ```
- **Windows**: Write with Rufus (DD Image mode) or copy onto a Ventoy USB stick.
- Default live credentials: user `satos` / password `satos` (auto-logs in on TTY1 into the Win32 desktop).
