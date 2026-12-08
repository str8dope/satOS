# satOS

**satOS 0.2.0 (Orbit)** is a clean-room Win32/Linux operating system inspired by the [loss32](https://loss32.org/) architecture: a stable Debian Linux kernel and hardware foundation paired with Wine, Mesa 3D/Vulkan, and ReactOS userland components so the desktop environment itself is a classic Win32 desktop where `.exe` binaries and native Linux applications coexist seamlessly.

## Editions

| Edition | Base | Kernel | Wine Layer | Boot Modes | Best For |
|---|---|---|---|---|---|
| `satOS 0.2 amd64` | Debian 13 (`trixie`) | `linux-image-amd64` | WineHQ Stable + multiarch `i386` WoW64 + Mesa 3D/Vulkan | Legacy BIOS + UEFI x64 | Modern x86_64 PCs and VMs; runs 64-bit, 32-bit, and Win16 `.exe`s |
| `satOS 0.2 i386` | Debian 12 (`bookworm`) | `linux-image-686-pae` | WineHQ Stable native 32-bit `i386` + Mesa 3D/Vulkan | Legacy BIOS + UEFI IA32 | Legacy 32-bit x86 PCs and retro Win32/Win16 compatibility (Debian 13 dropped standalone `i386` kernels) |

## Architecture

1. **Linux Substrate & 3D/Hardware Stack**: Minimal Debian live/installable rootfs, `live-boot` squashfs image, NetworkManager + Wi-Fi (`wpasupplicant`/`iw`), `firmware-linux-free`, PulseAudio/ALSA, Mesa OpenGL/Vulkan (`amd64` + `i386`), `winetricks`, `cabextract`, `mpv`, Plymouth boot splash, Xorg + Openbox (plus optional `labwc` Wayland session on `amd64`), and `systemd-binfmt` PE (`MZ`) registration.
2. **Win32 Desktop Shell (`src/win32/`)**:
   - `satos-shell.exe`: Native Win32 Classic 3D-bevel desktop with dynamic `~/Desktop` enumeration and embedded `.exe` icon extraction (`ExtractIconExA`), right-click file/folder creation & deletion, docked taskbar (`_NET_WM_STRUT_PARTIAL`), cascading Start menu, live hybrid window switcher (`[W]` + `[L]`), live `str8do.pe` Radio tray widget, interactive vertical volume slider popup, and laptop battery badge.
   - `satos-run.exe`: Classic Win32 `Run...` dialog supporting Win32 paths, Linux commands (`linux:<cmd>` or `/...`), `zone:` links, and URLs.
   - `satos-about.exe`: Classic `winver`-style `About satOS` system dialog.
   - `satos-control.exe`: satOS Control Panel (Classic/Crimson themes, `xrandr` resolutions, audio & `str8do.pe` Radio controls, NetworkManager Wi-Fi scanner/connector, sat.do/Zone launchers, disk installer).
   - `linux.exe`: Installed to `C:\Windows\system32\linux.exe` so Win32 scripts and `cmd.exe` can invoke native Linux commands.
3. **ReactOS 0.4.15 Userland (`build/fetch-reactos.sh`)**: `mspaint.exe`, `calc.exe`, `notepad.exe`, `wordpad.exe`, `taskmgr.exe`, `sol.exe`, `spider.exe`, `cards.dll`, `winmine.exe`, `charmap.exe`, `ros-cmd.exe`.
4. **Linux <-> Win32 Hybrid Bridge (`src/bridge/`)**:
   - `satos-bridge.py`: Loopback-only, per-session-token-authenticated IPC daemon linking `satos-shell.exe` to X11 EWMH windows, `.desktop` launchers, PulseAudio/ALSA volume, NetworkManager Wi-Fi, battery telemetry, `str8do.pe` Radio playback, and ACPI power.
   - `satos-run`, `satos-eco`, and `satos-zone-launcher`: First-class integration with `sat.do`, `status.sat.do`, `str8do.pe` (Music, Radio, TV), and MSN Gaming Zone (`zone.com.do` signed installer + `zone:` URL protocol wiring across XDG and Wine).
5. **Disk Installer (`src/installer/satos-install`)**: Installs a live satOS ISO onto a target disk (GPT BIOS+UEFI removable on `amd64`, MBR BIOS on `i386`) interactively or unattended (`--target /dev/vda --yes`).

## Build & Verify

```bash
# Build Win32 apps locally & run unit tests
make win32 test

# Build bootable ISOs in Docker (zero host pollution)
make iso-amd64
make iso-i386

# Live BIOS + UEFI E2E verification in QEMU/KVM
python3 vm/test-iso-qemu.py --iso out/satos-0.2.0-amd64.iso --arch amd64 --out out/test-amd64-bios
python3 vm/test-iso-qemu.py --iso out/satos-0.2.0-amd64.iso --arch amd64 --uefi --out out/test-amd64-uefi
python3 vm/test-iso-qemu.py --iso out/satos-0.2.0-i386.iso  --arch i386  --out out/test-i386-bios

# End-to-end disk install + boot from installed qcow2 disk
python3 vm/test-install-qemu.py --iso out/satos-0.2.0-amd64.iso --arch amd64 --uefi-boot --out out/install-amd64
python3 vm/test-install-qemu.py --iso out/satos-0.2.0-i386.iso  --arch i386  --out out/install-i386
```

## Flashing to USB

```bash
sudo dd if=satos-0.2.0-amd64.iso of=/dev/sdX bs=4M status=progress oflag=sync
```

On Windows, write with Rufus (DD Image mode) or copy directly to a Ventoy USB drive. Default live login: `satos` / `satos` (auto-logs in to the Win32 desktop on TTY1).
