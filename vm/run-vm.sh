#!/bin/bash
# run-vm.sh: Launch a satOS ISO or installed qcow2 disk in QEMU/KVM (BIOS or UEFI).
set -euo pipefail

ARCH="amd64"
ISO=""
DISK=""
MEM="2048"
VNC_DISPLAY=":29"
SSH_PORT="22229"
QMP_SOCK=""
SERIAL_LOG=""
UEFI=0
OVMF_VARS_COPY=""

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
        --uefi)   UEFI=1; shift ;;
        *) echo "Unknown arg: $1" >&2; exit 2 ;;
    esac
done

QEMU_BIN="qemu-system-x86_64"
[ "$ARCH" = "i386" ] && QEMU_BIN="qemu-system-i386"

MACHINE="pc"
[ "$UEFI" -eq 1 ] && MACHINE="q35"

ARGS=(
    -name "satos-$ARCH"
    -machine "$MACHINE"
    -m "$MEM"
    -smp 2
    -vga std
    -device usb-ehci
    -device usb-tablet
    -netdev "user,id=net0,hostfwd=tcp:127.0.0.1:${SSH_PORT}-:22"
    -device e1000,netdev=net0
    -vnc "127.0.0.1${VNC_DISPLAY}"
)

if [ -e /dev/kvm ]; then
    ARGS+=(-enable-kvm -cpu host)
else
    ARGS+=(-cpu max)
fi

if [ "$UEFI" -eq 1 ]; then
    OVMF_CODE="/usr/share/OVMF/OVMF_CODE_4M.fd"
    OVMF_VARS="/usr/share/OVMF/OVMF_VARS_4M.fd"
    if [ ! -f "$OVMF_CODE" ]; then
        echo "ERROR: OVMF firmware not found at $OVMF_CODE" >&2
        exit 1
    fi
    OVMF_VARS_COPY="/tmp/satos-ovmf-vars-$$.fd"
    cp -f "$OVMF_VARS" "$OVMF_VARS_COPY"
    ARGS+=(
        -drive "if=pflash,format=raw,readonly=on,file=$OVMF_CODE"
        -drive "if=pflash,format=raw,file=$OVMF_VARS_COPY"
    )
fi

if [ -n "$ISO" ]; then
    ARGS+=(-cdrom "$ISO")
    [ "$UEFI" -eq 0 ] && ARGS+=(-boot order=d)
fi
if [ -n "$DISK" ]; then
    ARGS+=(-drive "file=$DISK,format=qcow2,if=virtio")
    if [ -z "$ISO" ] && [ "$UEFI" -eq 0 ]; then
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
