#!/bin/bash
# build-iso.sh: Reproducible bootable ISO builder for satOS 0.5 (amd64 and i386).
# Run inside satos-builder Docker container with --privileged:
#   /src/build/build-iso.sh --arch amd64 --work /work [--win-assets /win-assets]
#   /src/build/build-iso.sh --arch i386  --work /work [--win-assets /win-assets]
set -euo pipefail

ARCH="amd64"
WORK="/work"
SRC="/src"
WIN_ASSETS=""
VERSION="0.5.1"
CODENAME="aero"
REPACK=0
FAST_COMPRESS=0

while [ $# -gt 0 ]; do
    case "$1" in
        --arch)          ARCH="$2"; shift 2 ;;
        --work)          WORK="$2"; shift 2 ;;
        --src)           SRC="$2"; shift 2 ;;
        --win-assets)    WIN_ASSETS="$2"; shift 2 ;;
        --version)       VERSION="$2"; shift 2 ;;
        --repack)        REPACK=1; shift ;;
        --fast-compress) FAST_COMPRESS=1; shift ;;
        *) echo "Unknown argument: $1" >&2; exit 2 ;;
    esac
done

# Auto-detect mounted /win-assets if --win-assets was not explicitly set
if [ -z "$WIN_ASSETS" ] && [ -d /win-assets ]; then
    WIN_ASSETS="/win-assets"
fi

case "$ARCH" in
    amd64)
        DEBIAN_SUITE="trixie"
        KERNEL_PKG="linux-image-amd64"
        EXTRA_ARCH_PKGS="grub-efi-amd64-bin labwc"
        GNUTLS_PKG="libgnutls30t64"
        ;;
    i386)
        DEBIAN_SUITE="bookworm"
        KERNEL_PKG="linux-image-686-pae"
        EXTRA_ARCH_PKGS=""
        GNUTLS_PKG="libgnutls30"
        ;;
    *)
        echo "Unsupported --arch '$ARCH' (expected amd64 or i386)" >&2
        exit 2
        ;;
esac

STAGE="$WORK/stage-$ARCH"
ROOTFS="$STAGE/rootfs"
ISO_DIR="$STAGE/iso"
CACHE="$WORK/cache"
ISO_OUT="$WORK/satos-${VERSION}-${ARCH}.iso"

mkdir -p "$STAGE" "$CACHE/apt-$ARCH" "$WORK"

cleanup_mounts() {
    set +e
    for m in dev/pts dev proc sys; do
        if mountpoint -q "$ROOTFS/$m" 2>/dev/null; then
            umount -lf "$ROOTFS/$m" 2>/dev/null
        fi
    done
}
trap cleanup_mounts EXIT

echo "=== [1/7] Fetching ReactOS 0.4.15 userland, icon libs, .msstyles, fonts & sounds ==="
bash "$SRC/build/fetch-reactos.sh" --cache "$CACHE" --out "$STAGE/reactos"

echo "=== [2/7] Fetching authentic Windows 7 Aero, Vista, XP & Win95 XFCE themes & icon packs ==="
bash "$SRC/build/fetch-themes.sh" --cache "$CACHE" --reactos "$STAGE/reactos" --out "$STAGE/themes"

echo "=== [3/7] Building satOS Win32 companion tools with COMCTL32 v6 manifests & real icons ==="
WIN32_BUILD="$STAGE/win32-src"
rm -rf "$WIN32_BUILD"
cp -a "$SRC/src/win32" "$WIN32_BUILD"
make -C "$WIN32_BUILD" ICON_DIR="$STAGE/themes/win32-icons" clean all
mkdir -p "$STAGE/win32"
cp -f "$WIN32_BUILD/bin/"*.exe "$STAGE/win32/"
ls -la "$STAGE/win32/"
python3 "$SRC/src/branding/generate_assets.py" --out "$STAGE/assets" --verify

if [ "$REPACK" -eq 1 ] && [ -d "$ROOTFS/usr/bin" ]; then
    echo "=== [4-5/7] Reusing existing Debian $DEBIAN_SUITE ($ARCH) rootfs (--repack) ==="
    rm -rf "$ISO_DIR"
    mkdir -p "$ISO_DIR/live" "$ISO_DIR/boot/grub"
    mount --bind /dev "$ROOTFS/dev"
    mount --bind /dev/pts "$ROOTFS/dev/pts"
    mount -t proc proc "$ROOTFS/proc"
    mount -t sysfs sysfs "$ROOTFS/sys"
else
echo "=== [4/7] Bootstrapping Debian $DEBIAN_SUITE ($ARCH) rootfs ==="
cleanup_mounts
rm -rf "$ROOTFS" "$ISO_DIR"
mkdir -p "$ROOTFS" "$ISO_DIR/live" "$ISO_DIR/boot/grub"

debootstrap \
    --arch="$ARCH" \
    --variant=minbase \
    --include=ca-certificates,curl,gnupg,locales,systemd-sysv,sudo,dbus \
    "$DEBIAN_SUITE" "$ROOTFS" http://deb.debian.org/debian

mount --bind /dev "$ROOTFS/dev"
mount --bind /dev/pts "$ROOTFS/dev/pts"
mount -t proc proc "$ROOTFS/proc"
mount -t sysfs sysfs "$ROOTFS/sys"

cp /etc/resolv.conf "$ROOTFS/etc/resolv.conf"

cat > "$ROOTFS/usr/sbin/policy-rc.d" <<'EOF'
#!/bin/sh
exit 101
EOF
chmod +x "$ROOTFS/usr/sbin/policy-rc.d"

cat > "$ROOTFS/etc/apt/sources.list" <<EOF
deb http://deb.debian.org/debian $DEBIAN_SUITE main contrib non-free-firmware
deb http://deb.debian.org/debian $DEBIAN_SUITE-updates main contrib non-free-firmware
deb http://security.debian.org/debian-security $DEBIAN_SUITE-security main contrib non-free-firmware
EOF

echo "=== [5/7] Installing slim retro Linux kernel, XFCE4 Aero desktop, picom, WineHQ 11.0 (WoW64), audio & apps ==="
mkdir -p "$ROOTFS/etc/dpkg/dpkg.cfg.d"
cat > "$ROOTFS/etc/dpkg/dpkg.cfg.d/01-satos-nodoc" <<'DEOF'
path-exclude=/usr/share/doc/*
path-include=/usr/share/doc/*/copyright
path-exclude=/usr/share/man/*
path-exclude=/usr/share/info/*
path-exclude=/usr/share/groff/*
path-exclude=/usr/share/lintian/*
path-exclude=/usr/share/locale/*
path-include=/usr/share/locale/en*
path-include=/usr/share/locale/locale.alias
DEOF

chroot "$ROOTFS" /bin/bash -euo pipefail -c "
export DEBIAN_FRONTEND=noninteractive
echo 'en_US.UTF-8 UTF-8' > /etc/locale.gen
locale-gen

mkdir -pm755 /etc/apt/keyrings
curl -fsSL -o /etc/apt/keyrings/winehq-archive.key https://dl.winehq.org/wine-builds/winehq.key
cat > /etc/apt/sources.list.d/winehq.sources <<WEOF
Types: deb
URIs: https://dl.winehq.org/wine-builds/debian
Suites: $DEBIAN_SUITE
Components: main
Signed-By: /etc/apt/keyrings/winehq-archive.key
WEOF

apt-get update
apt-get install -y --no-install-recommends \
    $KERNEL_PKG \
    live-boot \
    initramfs-tools \
    udev \
    kmod \
    systemd-timesyncd \
    iproute2 \
    iputils-ping \
    network-manager \
    network-manager-gnome \
    openssh-server \
    parted \
    dosfstools \
    e2fsprogs \
    rsync \
    squashfs-tools \
    grub-common \
    grub2-common \
    grub-pc-bin \
    $EXTRA_ARCH_PKGS \
    libgl1-mesa-dri \
    mesa-utils \
    firmware-linux-free \
    firmware-realtek \
    wpasupplicant \
    iw \
    rfkill \
    acpi \
    cabextract \
    mpg123 \
    xorg \
    xserver-xorg-video-fbdev \
    xserver-xorg-video-vesa \
    xserver-xorg-input-all \
    xinit \
    dbus-x11 \
    xfce4-session \
    xfwm4 \
    xfce4-panel \
    xfce4-whiskermenu-plugin \
    xfdesktop4 \
    thunar \
    thunar-volman \
    gvfs \
    xfce4-settings \
    xfce4-terminal \
    xfce4-pulseaudio-plugin \
    xfce4-power-manager \
    xfce4-notifyd \
    picom \
    gtk2-engines-murrine \
    gtk2-engines-pixbuf \
    librsvg2-common \
    python3-gi \
    gir1.2-gtk-3.0 \
    x11-utils \
    x11-xserver-utils \
    wmctrl \
    xdotool \
    xterm \
    fonts-dejavu-core \
    fonts-liberation \
    pulseaudio \
    pulseaudio-utils \
    alsa-utils \
    firefox-esr \
    xdg-utils \
    python3 \
    wget \
    file \
    nano \
    less \
    procps \
    libfreetype6 \
    libfontconfig1 \
    libgl1 \
    $GNUTLS_PKG \
    libxcursor1 \
    libxcomposite1 \
    libxrandr2 \
    libxrender1 \
    libxi6 \
    libxinerama1 \
    libxfixes3 \
    libxxf86vm1

if [ '$ARCH' = 'amd64' ]; then
    # Pure 64-bit Wine 11.0 WoW64: install wine-stable-amd64 + extract only i386-windows PE DLLs (zero 32-bit Linux libs!)
    apt-get install -y --no-install-recommends wine-stable-amd64
    mkdir -p /tmp/winedebs
    dpkg --add-architecture i386
    apt-get update
    (cd /tmp/winedebs && apt-get download winehq-stable wine-stable wine-stable-i386:i386)
    dpkg-deb -x /tmp/winedebs/wine-stable_*_amd64.deb /
    dpkg-deb -x /tmp/winedebs/winehq-stable_*_amd64.deb /
    dpkg-deb --fsys-tarfile /tmp/winedebs/wine-stable-i386_*_i386.deb | tar -xf - -C / ./opt/wine-stable/lib/wine/i386-windows
    rm -rf /tmp/winedebs
    dpkg --remove-architecture i386
    apt-get update
else
    apt-get install -y --no-install-recommends winehq-stable
fi
"
fi

# Strip DWARF .debug_* symbols from WineHQ PE DLLs/EXEs & remove static compiler .a/.def archives (~75% Wine shrinkage, zero runtime loss!)
echo "Stripping WineHQ PE debug symbols, static .a/.def libs & dev tools ..."
du -sh "$ROOTFS/opt/wine-stable" || true
rm -rf "$ROOTFS/opt/wine-stable/include" "$ROOTFS/opt/wine-stable/share/man" \
       "$ROOTFS/opt/wine-stable/lib/wine/i386-windows/winedbg.exe" \
       "$ROOTFS/opt/wine-stable/lib/wine/x86_64-windows/winedbg.exe"
find "$ROOTFS/opt/wine-stable/lib/wine" -type f \( -name '*.a' -o -name '*.def' \) -delete 2>/dev/null || true
for tool in widl winebuild winedump winegcc wineg++ winecpp winemaker wmc wrc function_grep.pl; do
    rm -f "$ROOTFS/opt/wine-stable/bin/$tool" "$ROOTFS/usr/bin/$tool"
done
if [ -d "$ROOTFS/opt/wine-stable/lib/wine/x86_64-windows" ] && command -v x86_64-w64-mingw32-strip >/dev/null 2>&1; then
    find "$ROOTFS/opt/wine-stable/lib/wine/x86_64-windows" -type f \
        \( -name '*.dll' -o -name '*.exe' -o -name '*.drv' -o -name '*.sys' -o -name '*.ocx' -o -name '*.cpl' -o -name '*.acm' -o -name '*.ax' -o -name '*.ds' \) \
        -print0 | xargs -0 -r -n 1 -P 6 x86_64-w64-mingw32-strip --strip-debug 2>/dev/null || true
fi
if [ -d "$ROOTFS/opt/wine-stable/lib/wine/i386-windows" ] && command -v i686-w64-mingw32-strip >/dev/null 2>&1; then
    find "$ROOTFS/opt/wine-stable/lib/wine/i386-windows" -type f \
        \( -name '*.dll' -o -name '*.exe' -o -name '*.drv' -o -name '*.sys' -o -name '*.ocx' -o -name '*.cpl' -o -name '*.acm' -o -name '*.ax' -o -name '*.ds' \) \
        -print0 | xargs -0 -r -n 1 -P 6 i686-w64-mingw32-strip --strip-debug 2>/dev/null || true
fi
du -sh "$ROOTFS/opt/wine-stable" || true

echo "=== [6/7] Installing satOS userland, original Windows themes/assets, XFCE4 Aero config & live setup ==="
rm -f "$ROOTFS/etc/os-release" "$ROOTFS/usr/lib/os-release"
sed -e "s|@SATOS_VERSION@|$VERSION|g" \
    -e "s|@SATOS_CODENAME@|$CODENAME|g" \
    -e "s|@SATOS_ARCH@|$ARCH|g" \
    -e "s|@DEBIAN_SUITE@|$DEBIAN_SUITE|g" \
    "$SRC/src/branding/os-release.in" > "$ROOTFS/usr/lib/os-release"
ln -sf ../usr/lib/os-release "$ROOTFS/etc/os-release"
mkdir -p "$ROOTFS/etc/modules-load.d" "$ROOTFS/etc/default"
echo "binfmt_misc" > "$ROOTFS/etc/modules-load.d/satos-binfmt.conf"
cat > "$ROOTFS/etc/default/grub" <<'GEOF'
GRUB_DEFAULT=0
GRUB_TIMEOUT=3
GRUB_DISTRIBUTOR="satOS"
GRUB_CMDLINE_LINUX_DEFAULT="quiet console=tty0 console=ttyS0,115200n8"
GRUB_CMDLINE_LINUX=""
GRUB_BACKGROUND="/boot/grub/satos-grub-bg.png"
GEOF
echo "satos" > "$ROOTFS/etc/hostname"
cat > "$ROOTFS/etc/hosts" <<'EOF'
127.0.0.1 localhost
127.0.1.1 satos
::1 localhost ip6-localhost ip6-loopback
EOF
cat > "$ROOTFS/etc/issue" <<EOF
satOS $VERSION ($CODENAME / $ARCH) - Win32/Linux Operating System (\n \l)

EOF
cat > "$ROOTFS/etc/motd" <<EOF
Welcome to satOS $VERSION ($CODENAME / $ARCH)
Win32/Linux Operating System - Windows 7 Aero / XP / Classic + Wine + Linux
Run Windows apps natively: satos-run <app.exe> (or ./app.exe via binfmt_misc)
EOF

# Payloads in /opt/satos and standard Linux theme/icon/font/wallpaper directories (symlinks avoid duplicating fonts/wallpapers)
mkdir -p "$ROOTFS/opt/satos/win32" "$ROOTFS/opt/satos/reactos" "$ROOTFS/opt/satos/assets" \
         "$ROOTFS/opt/satos/msstyles" "$ROOTFS/opt/satos/media" \
         "$ROOTFS/usr/share/fonts/truetype/satos-win" \
         "$ROOTFS/usr/share/wallpapers/satos" \
         "$ROOTFS/usr/share/themes" "$ROOTFS/usr/share/icons" "$ROOTFS/usr/share/pixmaps"
rm -rf "$ROOTFS/opt/satos/fonts" "$ROOTFS/opt/satos/wallpapers"
ln -s /usr/share/fonts/truetype/satos-win "$ROOTFS/opt/satos/fonts"
ln -s /usr/share/wallpapers/satos "$ROOTFS/opt/satos/wallpapers"

cp -f "$STAGE/win32/"*.exe "$ROOTFS/opt/satos/win32/"
cp -f "$STAGE/reactos/"*.exe "$STAGE/reactos/"*.dll "$ROOTFS/opt/satos/reactos/" 2>/dev/null || true
cp -f "$STAGE/reactos/iconlibs/"* "$ROOTFS/opt/satos/assets/" 2>/dev/null || true
cp -f "$STAGE/themes/eco-icons/"* "$ROOTFS/opt/satos/assets/" 2>/dev/null || true
cp -f "$STAGE/assets/"* "$ROOTFS/opt/satos/assets/" 2>/dev/null || true
cp -rf "$STAGE/reactos/themes/"* "$ROOTFS/opt/satos/msstyles/" 2>/dev/null || true
cp -f "$STAGE/reactos/fonts/"*.ttf "$ROOTFS/usr/share/fonts/truetype/satos-win/" 2>/dev/null || true
cp -f "$STAGE/reactos/wallpapers/"*.bmp "$ROOTFS/usr/share/wallpapers/satos/" 2>/dev/null || true
cp -f "$STAGE/themes/wallpapers/"* "$ROOTFS/usr/share/wallpapers/satos/" 2>/dev/null || true
cp -f "$STAGE/reactos/media/"*.wav "$ROOTFS/opt/satos/media/" 2>/dev/null || true
cp -f "$STAGE/themes/pixmaps/"* "$ROOTFS/usr/share/pixmaps/" 2>/dev/null || true

# Authentic open-source Windows 7 Aero, Vista, XP, Win95 & Win10 XFCE themes & icon packs
rm -rf "$ROOTFS/usr/share/themes/Aero-Glass-XFCE4" "$ROOTFS/usr/share/icons/Chicago95"
cp -rf "$STAGE/themes/themes/"* "$ROOTFS/usr/share/themes/" 2>/dev/null || true
cp -rf "$STAGE/themes/icons/"* "$ROOTFS/usr/share/icons/" 2>/dev/null || true
cp -rf "$STAGE/themes/cursors/"* "$ROOTFS/usr/share/icons/" 2>/dev/null || true
python3 "$SRC/build/fix-win7-xfwm4.py" "$ROOTFS/usr/share/themes/Windows-7/xfwm4"

# Optional genuine local Windows assets (--win-assets /win-assets, never stored in git)
if [ -n "$WIN_ASSETS" ] && [ -d "$WIN_ASSETS" ]; then
    echo "Importing genuine local Windows assets from $WIN_ASSETS ..."
    if [ -d "$WIN_ASSETS/fonts" ]; then
        cp -f "$WIN_ASSETS/fonts/"*.ttf "$ROOTFS/usr/share/fonts/truetype/satos-win/" 2>/dev/null || true
    fi
    if [ -d "$WIN_ASSETS/wallpapers" ]; then
        cp -f "$WIN_ASSETS/wallpapers/"* "$ROOTFS/usr/share/wallpapers/satos/" 2>/dev/null || true
    fi
    if [ -d "$WIN_ASSETS/media" ]; then
        cp -f "$WIN_ASSETS/media/"*.wav "$ROOTFS/opt/satos/media/" 2>/dev/null || true
    fi
    if [ -d "$WIN_ASSETS/cursors" ]; then
        cp -rf "$WIN_ASSETS/cursors/"* "$ROOTFS/usr/share/icons/" 2>/dev/null || true
    fi
    if [ -d "$WIN_ASSETS/msstyles" ]; then
        cp -rf "$WIN_ASSETS/msstyles/"* "$ROOTFS/opt/satos/msstyles/" 2>/dev/null || true
    fi
fi

# Standalone winetricks script (avoids Debian's winetricks pulling duplicate 725 MB libwine!)
if [ ! -s "$CACHE/winetricks" ]; then
    curl -fsSL --retry 3 -o "$CACHE/winetricks.part" "https://raw.githubusercontent.com/Winetricks/winetricks/master/src/winetricks" || true
    [ -s "$CACHE/winetricks.part" ] && mv -f "$CACHE/winetricks.part" "$CACHE/winetricks"
fi
mkdir -p "$ROOTFS/usr/local/bin"
if [ -s "$CACHE/winetricks" ]; then
    install -m 0755 "$CACHE/winetricks" "$ROOTFS/usr/local/bin/winetricks"
fi

# Bridge, theme engine, Personalization GUI, launchers, session scripts, installer
mkdir -p "$ROOTFS/usr/local/lib/satos" "$ROOTFS/usr/local/bin" "$ROOTFS/usr/local/sbin"
install -m 0755 "$SRC/src/bridge/satos-bridge.py"        "$ROOTFS/usr/local/lib/satos/satos-bridge.py"
install -m 0755 "$SRC/src/bridge/satos-run"              "$ROOTFS/usr/local/bin/satos-run"
install -m 0755 "$SRC/src/bridge/satos-eco"              "$ROOTFS/usr/local/bin/satos-eco"
install -m 0755 "$SRC/src/bridge/satos-store"            "$ROOTFS/usr/local/bin/satos-store"
install -m 0755 "$SRC/src/bridge/satos-theme"            "$ROOTFS/usr/local/bin/satos-theme"
install -m 0755 "$SRC/src/bridge/satos-theme-gui"        "$ROOTFS/usr/local/bin/satos-theme-gui"
install -m 0755 "$SRC/src/bridge/satos-update"           "$ROOTFS/usr/local/bin/satos-update"
install -m 0755 "$SRC/src/bridge/satos-zone-launcher"    "$ROOTFS/usr/local/bin/satos-zone-launcher"
install -m 0755 "$SRC/src/session/satos-wine-init"       "$ROOTFS/usr/local/bin/satos-wine-init"
install -m 0755 "$SRC/src/session/satos-session"         "$ROOTFS/usr/local/bin/satos-session"
install -m 0755 "$SRC/src/session/satos-wayland-session" "$ROOTFS/usr/local/bin/satos-wayland-session"
install -m 0755 "$SRC/src/installer/satos-install"       "$ROOTFS/usr/local/sbin/satos-install"
ln -sf /usr/local/bin/satos-run "$ROOTFS/usr/local/bin/winexec"

# XFCE4 Aero Glass default profile, picom, Labwc, binfmt_misc & .desktop entries
mkdir -p "$ROOTFS/etc/satos/xfce4" "$ROOTFS/etc/satos/labwc" "$ROOTFS/usr/share/applications" "$ROOTFS/usr/lib/binfmt.d"
install -m 0644 "$SRC/src/session/xfce4/xfce4-panel.xml"   "$ROOTFS/etc/satos/xfce4/xfce4-panel.xml"
install -m 0644 "$SRC/src/session/xfce4/whiskermenu-1.rc"  "$ROOTFS/etc/satos/xfce4/whiskermenu-1.rc"
install -m 0644 "$SRC/src/session/xfce4/xfwm4.xml"         "$ROOTFS/etc/satos/xfce4/xfwm4.xml"
install -m 0644 "$SRC/src/session/xfce4/xsettings.xml"     "$ROOTFS/etc/satos/xfce4/xsettings.xml"
install -m 0644 "$SRC/src/session/xfce4/xfce4-desktop.xml" "$ROOTFS/etc/satos/xfce4/xfce4-desktop.xml"
install -m 0644 "$SRC/src/session/picom-aero.conf"         "$ROOTFS/etc/satos/picom-aero.conf"
install -m 0644 "$SRC/src/session/labwc-rc.xml"            "$ROOTFS/etc/satos/labwc/rc.xml"
install -m 0644 "$SRC/src/session/satos-win32.conf"        "$ROOTFS/usr/lib/binfmt.d/satos-win32.conf"
bash "$SRC/src/session/install-desktop-entries.sh" "$ROOTFS/usr/share/applications"

# Create live user, autologin on tty1, SSH access, rebuild icon/font caches, and pre-warm Wine
chroot "$ROOTFS" /bin/bash -euo pipefail -c '
if ! id -u satos >/dev/null 2>&1; then
    useradd -m -s /bin/bash -G sudo,audio,video,netdev,plugdev satos
fi
echo "satos:satos" | chpasswd
echo "root:satos" | chpasswd
echo "satos ALL=(ALL) NOPASSWD:ALL" > /etc/sudoers.d/90-satos-live
chmod 0440 /etc/sudoers.d/90-satos-live

mkdir -p /etc/systemd/system/getty@tty1.service.d
cat > /etc/systemd/system/getty@tty1.service.d/autologin.conf <<GEOF
[Service]
ExecStart=
ExecStart=-/sbin/agetty --autologin satos --noclear %I \$TERM
GEOF

cat > /home/satos/.bash_profile <<PEOF
if [ -z "\${DISPLAY:-}" ] && [ "\$(tty 2>/dev/null)" = "/dev/tty1" ]; then
    exec startx /usr/local/bin/satos-session -- -keeptty > "\$HOME/.startx.log" 2>&1
fi
PEOF
chown satos:satos /home/satos/.bash_profile

cat > /etc/X11/Xwrapper.config <<XEOF
allowed_users=anybody
needs_root_rights=yes
XEOF

mkdir -p /etc/ssh/sshd_config.d
cat > /etc/ssh/sshd_config.d/90-satos-live.conf <<SEOF
PermitRootLogin yes
PasswordAuthentication yes
SEOF
systemctl enable ssh NetworkManager systemd-binfmt || true

# Suppress noisy nm-applet "Connection Established" popup on boot
if [ -d /usr/share/glib-2.0/schemas ]; then
    cat > /usr/share/glib-2.0/schemas/99-satos.gschema.override <<GSOF
[org.gnome.nm-applet]
disable-connected-notifications=true
disable-disconnected-notifications=true
GSOF
    for gcs in /usr/bin/glib-compile-schemas /usr/lib/*/glib-2.0/glib-compile-schemas; do
        [ -x "$gcs" ] && "$gcs" /usr/share/glib-2.0/schemas >/dev/null 2>&1 || true
    done
fi

# Rebuild font and GTK icon caches for Segoe UI / Tahoma and Windows-7 / Windows-XP / Chicago95 icons
fc-cache -f >/dev/null 2>&1 || true
for ic in /usr/share/icons/Windows-7 /usr/share/icons/Windows-XP /usr/share/icons/Chicago95 /usr/share/icons/Windows-10-Dark; do
    [ -d "$ic" ] && gtk-update-icon-cache -f -t "$ic" >/dev/null 2>&1 || true
done

# Use xz compression for initramfs (saves ~15-20 MB directly on the ISO outside squashfs)
mkdir -p /etc/initramfs-tools/conf.d
echo "COMPRESS=xz" > /etc/initramfs-tools/conf.d/satos-xz.conf

# Pre-initialize /home/satos/.wine cleanly from the stripped Wine DLLs so squashfs deduplicates 100% (~0 MB extra!)
rm -rf /home/satos/.wine
su - satos -c "WINEDLLOVERRIDES=\"mscoree,mshtml=\" WINEPREFIX=/home/satos/.wine /usr/local/bin/satos-wine-init" || true
chown -R satos:satos /home/satos/.wine /home/satos/.config /home/satos/.icons /home/satos/.Xresources 2>/dev/null || true

update-initramfs -u -k all
apt-get clean
rm -rf /var/lib/apt/lists/* /tmp/* /var/tmp/* /usr/share/man/* /usr/share/info/* /usr/share/i18n/* /usr/share/icons/AdwaitaLegacy
if [ -d /usr/share/icons/Adwaita ]; then
    find /usr/share/icons/Adwaita -mindepth 1 -maxdepth 1 ! -name "symbolic" ! -name "index.theme" -exec rm -rf {} + 2>/dev/null || true
fi
find /usr/share/doc -type f ! -name copyright -delete 2>/dev/null || true
find /usr/share/locale -mindepth 1 -maxdepth 1 ! -name "en*" ! -name "locale.alias" -exec rm -rf {} + 2>/dev/null || true
'

rm -f "$ROOTFS/usr/sbin/policy-rc.d"
cleanup_mounts

echo "=== [7/7] Packing squashfs and building hybrid BIOS+UEFI ISO ($ISO_OUT) ==="
VMLINUZ="$(ls "$ROOTFS"/boot/vmlinuz-* | sort | tail -n 1)"
INITRD="$(ls "$ROOTFS"/boot/initrd.img-* | sort | tail -n 1)"
cp "$VMLINUZ" "$ISO_DIR/live/vmlinuz"
cp "$INITRD"  "$ISO_DIR/live/initrd.img"

if [ "$FAST_COMPRESS" -eq 1 ]; then
    mksquashfs "$ROOTFS" "$ISO_DIR/live/filesystem.squashfs" -comp gzip -b 1M -noappend
else
    mksquashfs "$ROOTFS" "$ISO_DIR/live/filesystem.squashfs" -comp xz -Xbcj x86 -b 1M -noappend
fi

sed -e "s|@SATOS_VERSION@|$VERSION|g" \
    -e "s|@SATOS_ARCH@|$ARCH|g" \
    "$SRC/src/branding/grub.cfg.in" > "$ISO_DIR/boot/grub/grub.cfg"
cp "$STAGE/assets/satos-grub-bg.png" "$ISO_DIR/boot/grub/satos-grub-bg.png"

rm -f "$ISO_OUT" "$ISO_OUT.sha256"
grub-mkrescue -o "$ISO_OUT" "$ISO_DIR" -- -volid "SATOS_${ARCH^^}"
( cd "$WORK" && sha256sum "$(basename "$ISO_OUT")" > "$(basename "$ISO_OUT").sha256" )

echo "=== BUILD COMPLETE ==="
ls -lh "$ISO_OUT" "$ISO_OUT.sha256"
cat "$ISO_OUT.sha256"
