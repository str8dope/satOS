# satOS

**satOS 0.4.0 (Classic)** is a clean-room Win32/Linux operating system inspired by the [loss32](https://loss32.org/) architecture: a Debian Linux kernel and bare-metal driver foundation paired with Wine 11.0, Mesa 3D/Vulkan, authentic Windows visual themes (`.msstyles` + Classic schemes), and original open-source ReactOS / Chicago95 / B00merang userland assets so `.exe` software and native Linux applications share one unified Windows desktop.

## Editions

| Edition | Base | Kernel | Wine Layer | Boot Modes | Best For |
|---|---|---|---|---|---|
| `satOS 0.4 amd64` | Debian 13 (`trixie`) | `linux-image-amd64` | WineHQ Stable + multiarch `i386` WoW64 + Mesa 3D/Vulkan | Legacy BIOS + UEFI x64 | Modern x86_64 PCs & laptops; runs 64-bit, 32-bit, and Win16 `.exe`s |
| `satOS 0.4 i386` | Debian 12 (`bookworm`) | `linux-image-686-pae` | WineHQ Stable native 32-bit `i386` + Mesa 3D/Vulkan | Legacy BIOS + UEFI IA32 | Legacy 32-bit x86 hardware & retro Win32/Win16 compatibility |

## Authentic Windows Themes & Original Assets

- **13 Built-in Windows Themes (`satos-theme`)** + automatic discovery of user-dropped `.msstyles` in `C:\windows\Resources\Themes\`:
  - **Classic**: Windows 98 Classic (default), Windows 95 Standard, Windows 2000 Professional, Rainy Day, Spruce, High Contrast Black
  - **Real `.msstyles` (Wine `uxtheme.dll`)**: Windows XP Lunar (Blue), Windows XP Olive Green, Windows XP Silver, Windows XP Royale / Lautus, ReactOS Mizu (Aquatic Blue), Windows Modern (Light), Windows Modern (Dark)
- **Original Assets Only**:
  - ReactOS 0.4.15 icon libraries (`shell32.dll`, `explorer.exe`, `netshell.dll`, `mmsys.cpl`, `desk.cpl`, `appwiz.cpl`, `setupapi.dll`), 4 compiled `.msstyles` visual styles, Windows-compatible TrueType fonts (`Tahoma`, `MS Sans Serif`, `Marlett`, `Arial`, `Verdana`, `Courier New`), `Mizu` wallpapers, `.wav` system sounds, and 11 PE apps (`mspaint.exe`, `calc.exe`, `notepad.exe`, `wordpad.exe`, `taskmgr.exe`, `sol.exe`, `spider.exe`, `cards.dll`, `winmine.exe`, `charmap.exe`, `ros-cmd.exe`).
  - `Chicago95` (GPL/MIT) Openbox/GTK2/GTK3 themes, Windows 95 cursors, Linux icon theme, and 12 classic tiled wallpapers (`Bubbles`, `Blue Rivets`, `Black Thatch`, `Carved Stone`, `Waves`, etc.).
  - `B00merang` (GPLv3) Windows XP & Windows 10 Dark GTK/Openbox themes.

## Architecture

1. **Linux Substrate & Bare-Metal Hardware Stack**: Debian live/installable rootfs, `live-boot` squashfs, NetworkManager + Wi-Fi, BlueZ Bluetooth, `non-free-firmware` (`iwlwifi`, `realtek`, `amd-graphics`, `misc-nonfree`), PulseAudio/ALSA, Mesa OpenGL/Vulkan (`amd64` + `i386`), `winetricks`, `mpv`, Xorg + Openbox (plus optional `labwc` Wayland session on `amd64`), and `systemd-binfmt` PE (`MZ`) registration.
2. **Win32 Desktop Shell & Core Apps (`src/win32/`)**: All compiled with `COMCTL32 v6` manifests and real embedded `.ico` resources (`windres`): `satos-shell.exe` (native `uxtheme.dll` + real `ExtractIconExA` desktop/taskbar/tray/Start Menu, Recycle Bin, drag-to-reposition `.ini` layout, `F2` rename), `satos-control.exe` (live Windows Theme & Wallpaper switcher, `xrandr`, audio/Radio, Wi-Fi/Bluetooth, updates), `satos-setup.exe`, `satos-store.exe`, `satos-run.exe`, `satos-about.exe`, and `linux.exe`.
3. **Linux <-> Win32 Hybrid Bridge (`src/bridge/`)**: Loopback token-authenticated `satos-bridge.py`, `satos-theme`, `satos-store`, `satos-update`, `satos-run`, `satos-eco`, and `satos-zone-launcher`.

## Build & Verify

```bash
# Build all 7 Win32 binaries + unit tests
make all

# Build bootable ISOs in Docker (zero host pollution)
make iso-amd64
make iso-i386

# Automated KVM/QEMU verification suite
python3 vm/test-iso-qemu.py --iso out/satos-0.4.0-amd64.iso --arch amd64 --out out/test-amd64-bios
python3 vm/test-iso-qemu.py --iso out/satos-0.4.0-amd64.iso --arch amd64 --uefi --out out/test-amd64-uefi
python3 vm/test-iso-qemu.py --iso out/satos-0.4.0-i386.iso  --arch i386  --out out/test-i386-bios
python3 vm/test-install-qemu.py --iso out/satos-0.4.0-amd64.iso --arch amd64 --uefi-boot --out out/install-amd64
python3 vm/test-install-qemu.py --iso out/satos-0.4.0-i386.iso  --arch i386  --out out/install-i386
python3 vm/test-zone-wayland-e2e.py --disk out/install-amd64/satos-installed-amd64.qcow2 --out out/zone-wayland
```

## Flashing to USB

```bash
sudo dd if=satos-0.4.0-amd64.iso of=/dev/sdX bs=4M status=progress oflag=sync
```

On Windows, write with Rufus (DD Image mode) or copy onto a Ventoy USB drive. Default live login: `satos` / `satos`.
