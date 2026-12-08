#!/usr/bin/env python3
"""End-to-end hard-drive installation verifier for satos-install.

1. Creates a fresh sparse qcow2 disk (12G).
2. Boots the satOS live ISO with the blank disk attached as /dev/vda.
3. Runs `sudo /usr/local/sbin/satos-install --target /dev/vda --yes --hostname satos-disk`.
4. Shuts down, DETACHES the live ISO completely, and boots ONLY from the installed qcow2 disk
   (optionally under UEFI OVMF for amd64, or Legacy BIOS).
5. Verifies the installed system boots to SSH + Win32 satos-shell.exe, confirms `is_live == 0`
   and ext4 root on /dev/vda*, and captures a screenshot of the installed desktop.
"""

import argparse
import json
import os
import shutil
import signal
import subprocess
import sys
import time

# Reuse helpers from sibling test-iso-qemu.py
import importlib.util

_HERE = os.path.dirname(os.path.abspath(__file__))
_SPEC = importlib.util.spec_from_file_location("test_iso", os.path.join(_HERE, "test-iso-qemu.py"))
_MOD = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(_MOD)


def start_qemu(arch, out_dir, ssh_port, vnc, disk, iso=None, uefi=False, serial_name="serial.log"):
    qmp_sock = os.path.join(out_dir, "qmp.sock")
    serial_log = os.path.join(out_dir, serial_name)
    if os.path.exists(qmp_sock):
        os.unlink(qmp_sock)

    qemu_bin = "qemu-system-x86_64" if arch == "amd64" else "qemu-system-i386"
    machine = "q35" if uefi else "pc"
    cmd = [
        qemu_bin,
        "-name", f"satos-inst-{arch}",
        "-machine", machine,
        "-m", "2048",
        "-smp", "2",
        "-vga", "std",
        "-drive", f"file={disk},format=qcow2,if=virtio",
        "-netdev", f"user,id=net0,hostfwd=tcp:127.0.0.1:{ssh_port}-:22",
        "-device", "e1000,netdev=net0",
        "-vnc", f"127.0.0.1{vnc}",
        "-qmp", f"unix:{qmp_sock},server=on,wait=off",
        "-serial", f"file:{serial_log}",
        "-display", "none",
    ]
    if iso:
        cmd.extend(["-cdrom", iso])
        if not uefi:
            cmd.extend(["-boot", "order=d"])
    else:
        if not uefi:
            cmd.extend(["-boot", "order=c"])
    if uefi:
        ovmf_code = "/usr/share/OVMF/OVMF_CODE_4M.fd"
        ovmf_vars = os.path.join(out_dir, "OVMF_VARS.fd")
        if not os.path.exists(ovmf_vars):
            shutil.copyfile("/usr/share/OVMF/OVMF_VARS_4M.fd", ovmf_vars)
        cmd.extend([
            "-drive", f"if=pflash,format=raw,readonly=on,file={ovmf_code}",
            "-drive", f"if=pflash,format=raw,file={ovmf_vars}",
        ])
    if os.path.exists("/dev/kvm"):
        cmd.extend(["-enable-kvm", "-cpu", "host"])

    proc = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    return proc, qmp_sock


def stop_qemu(proc, qmp_sock):
    try:
        if os.path.exists(qmp_sock):
            _MOD.qmp_cmd(qmp_sock, "quit")
    except Exception:
        pass
    try:
        proc.wait(timeout=8)
    except Exception:
        proc.send_signal(signal.SIGKILL)


def main():
    ap = argparse.ArgumentParser(description="E2E satos-install disk install + installed-disk boot test")
    ap.add_argument("--iso", required=True)
    ap.add_argument("--arch", choices=["amd64", "i386"], required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--disk", default="", help="Optional output qcow2 path (kept if provided)")
    ap.add_argument("--ssh-port", type=int, default=22235)
    ap.add_argument("--vnc", default=":35")
    ap.add_argument("--uefi-boot", action="store_true", help="Verify installed amd64 disk boots under UEFI OVMF")
    args = ap.parse_args()

    os.makedirs(args.out, exist_ok=True)
    disk = args.disk or os.path.join(args.out, f"satos-installed-{args.arch}.qcow2")
    os.makedirs(os.path.dirname(os.path.abspath(disk)), exist_ok=True)
    if os.path.exists(disk):
        os.unlink(disk)

    subprocess.run(["qemu-img", "create", "-f", "qcow2", disk, "12G"], check=True)
    report = {"arch": args.arch, "iso": args.iso, "disk": disk, "uefi_boot": args.uefi_boot, "checks": {}}

    # Phase 1: Boot live ISO with blank /dev/vda and run satos-install
    print(f"[satos-install-test] Phase 1: Booting live {args.arch} ISO and installing to {disk} ...", flush=True)
    proc, qmp_sock = start_qemu(args.arch, args.out, args.ssh_port, args.vnc, disk, iso=args.iso, uefi=False, serial_name="serial-live.log")
    try:
        if not _MOD.wait_for_ssh(args.ssh_port, proc, deadline_sec=180):
            raise RuntimeError("Phase 1: timed out waiting for live ISO SSH")
        rc, out, err = _MOD.ssh_run(
            args.ssh_port,
            "sudo /usr/local/sbin/satos-install --target /dev/vda --yes --hostname satos-disk --user satos --password satos",
            timeout=360,
        )
        report["checks"]["install_rc"] = rc
        report["checks"]["install_out"] = out[-3000:]
        if rc != 0:
            raise RuntimeError(f"satos-install failed rc={rc}: {err}\n{out[-1500:]}")
        # Cleanly flush/poweroff the live guest before detaching ISO
        _MOD.ssh_run(args.ssh_port, "sudo sync", timeout=20)
    finally:
        stop_qemu(proc, qmp_sock)

    time.sleep(2)

    # Phase 2: Boot ONLY from the installed qcow2 disk (NO ISO attached!)
    mode = "UEFI" if args.uefi_boot else "BIOS"
    print(f"[satos-install-test] Phase 2: Booting installed {args.arch} disk ({mode}, ISO detached) ...", flush=True)
    proc2, qmp_sock2 = start_qemu(
        args.arch, args.out, args.ssh_port, args.vnc, disk, iso=None, uefi=args.uefi_boot, serial_name="serial-installed.log"
    )
    try:
        if not _MOD.wait_for_ssh(args.ssh_port, proc2, deadline_sec=180):
            raise RuntimeError(f"Phase 2: installed {args.arch} disk ({mode}) failed to boot to SSH")
        report["checks"]["installed_ssh_boot"] = True

        # Wait for XFCE4 Aero taskbar mapping on installed disk
        mapped = False
        t0 = time.time()
        while time.time() - t0 < 120:
            rc_m, out_m, _ = _MOD.ssh_run(args.ssh_port, "DISPLAY=:0 xdotool search --class xfce4-panel 2>/dev/null || true")
            if rc_m == 0 and any(line.strip().isdigit() for line in out_m.splitlines()):
                mapped = True
                break
            time.sleep(3)
        if not mapped:
            _, log_out, _ = _MOD.ssh_run(args.ssh_port, "tail -n 60 ~/.satos-session.log ~/.startx.log 2>&1 || true")
            report["installed_session_log"] = log_out
            raise RuntimeError("Installed disk did not bring up satOS Taskbar")
        time.sleep(3)

        rc_v, vout, _ = _MOD.ssh_run(
            args.ssh_port,
            "hostname; findmnt -n -o SOURCE,FSTYPE /; [ -d /sys/firmware/efi ] && echo UEFI || echo BIOS; "
            "TOK=$(cat /tmp/satos-bridge.token 2>/dev/null || cat /run/user/1000/satos-bridge.token); "
            "python3 -c \"import json,socket; s=socket.create_connection(('127.0.0.1',47320),2); "
            "s.sendall((json.dumps({'token':'$TOK','cmd':'status'})+'\\n').encode()); print(s.recv(4096).decode().strip())\"",
            timeout=30,
        )
        report["checks"]["installed_verify_out"] = vout
        assert "satos-disk" in vout, f"Expected hostname satos-disk, got: {vout}"
        assert "ext4" in vout and "/dev/vda" in vout, f"Expected ext4 root on /dev/vda, got: {vout}"
        assert '"is_live":0' in vout, f"Expected is_live:0 on installed disk, got: {vout}"
        if args.uefi_boot:
            assert "\nUEFI\n" in vout, f"Expected UEFI boot on installed disk, got: {vout}"

        shot = _MOD.capture_shot(qmp_sock2, args.out, "installed-desktop")
        report["checks"]["installed_screenshot"] = shot
        assert shot["sampled_colors"] >= 5, "Installed desktop screenshot blank"

        # Clean ACPI shutdown so the resulting qcow2 image is completely clean/consistent!
        _MOD.ssh_run(args.ssh_port, "sudo systemctl poweroff", timeout=15)
        try:
            proc2.wait(timeout=30)
        except subprocess.TimeoutExpired:
            stop_qemu(proc2, qmp_sock2)

        report["verdict"] = "PASS"
        print(f"[satos-install-test] PASS ({args.arch}/{mode}): installed disk {disk} booted cleanly to Win32 desktop")
    except Exception as exc:
        report["verdict"] = "FAIL"
        report["error"] = str(exc)
        print(f"[satos-install-test] FAIL ({args.arch}/{mode}): {exc}", file=sys.stderr)
        stop_qemu(proc2, qmp_sock2)
    finally:
        with open(os.path.join(args.out, "install-report.json"), "w", encoding="utf-8") as f:
            json.dump(report, f, indent=2)

    return 0 if report.get("verdict") == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
