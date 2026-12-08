# satOS

**satOS** is a clean-room Win32/Linux operating system inspired by the [loss32](https://loss32.org/) architecture: a stable Debian Linux kernel and driver foundation paired with Wine and ReactOS userland components so the desktop environment itself is a classic Win32 desktop where `.exe` binaries and native Linux applications coexist seamlessly.

## Editions

| Edition | Base | Kernel | Wine Layer | Boot Modes | Best For |
|---|---|---|---|---|---|
| `satOS 0.1 amd64` | Debian 13 (`trixie`) | `linux-image-amd64` | WineHQ Stable + multiarch `i386` / WoW64 | Legacy BIOS + UEFI x64 | Modern x86_64 PCs and VMs; runs 64-bit, 32-bit, and Win16 `.exe`s |
| `satOS 0.1 i386` | Debian 12 (`bookworm`) | `linux-image-686-pae` | WineHQ Stable native 32-bit `i386` | Legacy BIOS + UEFI IA32 | Legacy 32-bit x86 PCs and retro Win32/Win16 compatibility (Debian 13 dropped standalone `i386` kernels) |

## Architecture

1. **Linux Substrate**: Minimal Debian live/installable rootfs, `live-boot` squashfs image, NetworkManager, PipeWire/PulseAudio (for Wine `winepulse.drv`), Xorg + minimal Openbox stacking WM (plus optional `labwc` Wayland session on `amd64`), and `systemd-binfmt` PE (`MZ`) registration so `.exe` files run directly from Linux shells and file managers.
2. **Win32 Desktop Shell (`src/win32/`)**:
   - `satos-shell.exe`: Native Win32 Classic 3D-bevel desktop, desktop icons, bottom taskbar (`_NET_WM_STRUT_PARTIAL` docked), Start menu with vertical `satOS 0.1` banner, Quick Launch bar, live hybrid window switcher (lists BOTH Win32 `.exe` windows AND native Linux X11 windows), and system tray with live network/audio/clock.
   - `satos-run.exe`: Classic Win32 `Run...` dialog supporting Win32 paths, Linux commands (`linux:<cmd>` or `/...`), and URLs.
   - `satos-about.exe`: Classic `winver`-style `About satOS` system dialog.
   - `satos-control.exe`: satOS Control Panel (theme switcher, display resolution, audio volume, network info, sat.do ecosystem status, disk installer launcher).
   - `linux.exe`: Installed to `C:\Windows\system32\linux.exe` so Win32 scripts and `cmd.exe` can invoke native Linux commands.
3. **ReactOS Userland (`build/fetch-reactos.sh`)**: Extracts open-source ReactOS 0.4.15 userland apps (`mspaint.exe`, `calc.exe`, `notepad.exe`, `wordpad.exe`, `taskmgr.exe`, `sol.exe`, `winmine.exe`, `charmap.exe`, `cards.dll`) into the satOS Wine prefix.
4. **Linux <-> Win32 Hybrid Bridge (`src/bridge/`)**:
   - `satos-bridge.py`: Loopback-only, per-session-token-authenticated IPC daemon linking `satos-shell.exe` to X11 EWMH windows, desktop `.desktop` launchers, audio volume, network state, clipboard, and clean ACPI power actions.
   - `satos-run`: Linux-to-Wine `.exe`/`.msi`/`.bat`/`.lnk` runner (hooked into `binfmt_misc`).
   - `satos-eco` & `satos-zone-launcher`: First-class integration with `sat.do`, `status.sat.do`, `str8do.pe` (Music, Radio, TV), and MSN Gaming Zone (`zone.com.do` official signed installer + `zone:` URL protocol wiring across Linux XDG and Wine).
5. **Disk Installer (`src/installer/satos-install`)**: Installs a live satOS ISO cleanly onto a target disk (GPT BIOS+UEFI on `amd64`, MBR BIOS on `i386`) with interactive or unattended (`--target /dev/vda --yes`) modes.

## Quickstart

### Build Win32 components locally (MinGW-w64)

```bash
make win32
```

### Run bridge and asset unit tests

```bash
make test
```

### Build bootable ISOs (Docker, zero host pollution)

```bash
# Build builder container
docker build -t satos-builder:latest -f docker/Dockerfile.builder .

# Build amd64 ISO (outputs to ./out/satos-0.1.0-amd64.iso)
docker run --rm --privileged -v "$PWD:/src:ro" -v "$PWD/out:/work" \
    satos-builder:latest /src/build/build-iso.sh --arch amd64 --work /work

# Build i386 ISO (outputs to ./out/satos-0.1.0-i386.iso)
docker run --rm --privileged -v "$PWD:/src:ro" -v "$PWD/out:/work" \
    satos-builder:latest /src/build/build-iso.sh --arch i386 --work /work
```

### Boot and verify in QEMU/KVM

```bash
python3 vm/test-iso-qemu.py --iso out/satos-0.1.0-amd64.iso --arch amd64 --out out/test-amd64
python3 vm/test-iso-qemu.py --iso out/satos-0.1.0-i386.iso  --arch i386  --out out/test-i386
```

## Live Session Credentials

- Default live user: `satos` (password: `satos`, passwordless `sudo` in live mode)
- Auto-login into the Win32 satOS desktop session on TTY1.
