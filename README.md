# satOS

**satOS 0.3.0 (Horizon)** is a clean-room Win32/Linux operating system inspired by the [loss32](https://loss32.org/) architecture: a Debian Linux kernel and bare-metal driver foundation paired with Wine 11.0, Mesa 3D/Vulkan, and ReactOS userland so the desktop environment itself is a classic Win32 desktop where `.exe` binaries and native Linux applications coexist seamlessly.

## Editions

| Edition | Base | Kernel | Wine Layer | Boot Modes | Best For |
|---|---|---|---|---|---|
| `satOS 0.3 amd64` | Debian 13 (`trixie`) | `linux-image-amd64` | WineHQ Stable + multiarch `i386` WoW64 + Mesa 3D/Vulkan | Legacy BIOS + UEFI x64 | Modern x86_64 PCs & laptops; runs 64-bit, 32-bit, and Win16 `.exe`s |
| `satOS 0.3 i386` | Debian 12 (`bookworm`) | `linux-image-686-pae` | WineHQ Stable native 32-bit `i386` + Mesa 3D/Vulkan | Legacy BIOS + UEFI IA32 | Legacy 32-bit x86 hardware & retro Win32/Win16 compatibility |

## Architecture

1. **Linux Substrate & Bare-Metal Hardware Stack**: Debian live/installable rootfs, `live-boot` squashfs, NetworkManager + Wi-Fi (`wpasupplicant`/`iw`), BlueZ Bluetooth, `firmware-linux-free` + `firmware-iwlwifi` + `firmware-realtek` + `firmware-amd-graphics` + `firmware-misc-nonfree`, PulseAudio/ALSA, Mesa OpenGL/Vulkan (`amd64` + `i386`), `winetricks`, `cabextract`, `mpv`, Plymouth boot splash, Xorg + Openbox (plus optional `labwc` Wayland session on `amd64`), and `systemd-binfmt` PE (`MZ`) registration.
2. **Win32 Desktop Shell & Core Apps (`src/win32/`)**:
   - `satos-shell.exe`: Classic 3D-bevel Win32 desktop with dynamic `~/Desktop` enumeration & `ExtractIconExA` PE icon extraction, Recycle Bin (`~/.local/share/Trash`), drag-to-reposition icon layout persistence, inline `F2` rename, flush-docked taskbar (`_NET_WM_STRUT_PARTIAL`), cascading Start menu, live hybrid window switcher (`[W]` + `[L]`), `str8do.pe` Radio tray widget, vertical volume slider popup, and laptop battery badge.
   - `satos-setup.exe`: 5-step Win32 GUI hard-drive installer wizard backed by `satos-install`.
   - `satos-store.exe`: Win32 Software Center backed by `satos-store` (MSN Gaming Zone, DirectX/winetricks, DOSBox, RetroArch, VLC, Audacity, GIMP, Geany, 7-Zip, LibreOffice).
   - `satos-control.exe`: Control Panel (Classic/Crimson themes, `xrandr` resolution + multi-monitor layout, audio & Radio, NetworkManager Wi-Fi, BlueZ Bluetooth, `satos-update` OTA checker).
   - `satos-run.exe`, `satos-about.exe`, and `C:\windows\system32\linux.exe`.
3. **ReactOS 0.4.15 Open-Source Userland**: `mspaint.exe`, `calc.exe`, `notepad.exe`, `wordpad.exe`, `taskmgr.exe`, `sol.exe`, `spider.exe`, `cards.dll`, `winmine.exe`, `charmap.exe`, `ros-cmd.exe`.
4. **Linux <-> Win32 Hybrid Bridge (`src/bridge/`)**: Loopback token-authenticated `satos-bridge.py`, `satos-run`, `satos-eco`, `satos-store`, `satos-update`, and `satos-zone-launcher`.

## Build & Verify

```bash
# Build all 7 Win32 binaries + branding assets + unit tests
make all

# Build bootable ISOs in Docker (zero host pollution)
make iso-amd64
make iso-i386

# Automated KVM/QEMU verification suite
python3 vm/test-iso-qemu.py --iso out/satos-0.3.0-amd64.iso --arch amd64 --out out/test-amd64-bios
python3 vm/test-iso-qemu.py --iso out/satos-0.3.0-amd64.iso --arch amd64 --uefi --out out/test-amd64-uefi
python3 vm/test-iso-qemu.py --iso out/satos-0.3.0-i386.iso  --arch i386  --out out/test-i386-bios
python3 vm/test-install-qemu.py --iso out/satos-0.3.0-amd64.iso --arch amd64 --uefi-boot --out out/install-amd64
python3 vm/test-install-qemu.py --iso out/satos-0.3.0-i386.iso  --arch i386  --out out/install-i386
python3 vm/test-zone-wayland-e2e.py --disk out/install-amd64/satos-installed-amd64.qcow2 --out out/zone-wayland
```

## Flashing to USB

```bash
sudo dd if=satos-0.3.0-amd64.iso of=/dev/sdX bs=4M status=progress oflag=sync
```

On Windows, write with Rufus (DD Image mode) or copy onto a Ventoy USB drive. Default live login: `satos` / `satos`.
