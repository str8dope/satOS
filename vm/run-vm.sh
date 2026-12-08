#!/bin/bash
# run-vm.sh: Launch a satOS ISO or installed qcow2 disk in QEMU/KVM.
set -euo pipefail

ARCH="amd64"
ISO=""
DISK=""
MEM="2048"
VNC_DISPLAY=":29"
SSH_PORT="22229"
QMP_SOCK=""
SERIAL_LOG=""

while [ $# -gt 0 ]; do
    case "$1" in
        --arch)   ARCH="$2"; shift 2 ;;
        --iso)    ISO="$2"; shift 2 ;;
        --disk)   DISK="$2"; shift 2 ;;
        --mem)    MEM="$2"; shift 2 ;;
        --vnc)    VNC_DISPLAY="$2"; shift 2 ;;
        --ssh)    SSH_PORT="$2"; shift 2 ;;
        --qmp)    QMP_SOCK="$2"; shift 2 ;;
        --serial) SERIAL_LOG="$2"; shift 2 ;;
        *) echo "Unknown arg: $1" >&2; exit 2 ;;
    esac
done

QEMU_BIN="qemu-system-x86_64"
[ "$ARCH" = "i386" ] && QEMU_BIN="qemu-system-i386"

ARGS=(
    -name "satos-$ARCH"
    -machine pc
    -m "$MEM"
    -smp 2
    -vga std
    -device usb-ehci
    -device usb-tablet
    -netdev "user,id=net0,hostfwd=tcp:127.0.0.1:${SSH_PORT}-:22"
    -device virtio-net-pci,netdev=net0
    -vnc "127.0.0.1${VNC_DISPLAY}"
)

if [ -e /dev/kvm ]; then
    ARGS+=(-enable-kvm -cpu host)
else
    ARGS+=(-cpu max)
fi

if [ -n "$ISO" ]; then
    ARGS+=(-cdrom "$ISO" -boot order=d)
fi
if [ -n "$DISK" ]; then
    ARGS+=(-drive "file=$DISK,format=qcow2,if=virtio")
    if [ -z "$ISO" ]; then
        ARGS+=(-boot order=c)
    fi
fi
if [ -n "$QMP_SOCK" ]; then
    ARGS+=(-qmp "unix:$QMP_SOCK,server=on,wait=off")
fi
if [ -n "$SERIAL_LOG" ]; then
    ARGS+=(-serial "file:$SERIAL_LOG")
fi

exec "$QEMU_BIN" "${ARGS[@]}"
