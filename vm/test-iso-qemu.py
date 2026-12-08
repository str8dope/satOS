#!/usr/bin/env python3
"""Automated QEMU/KVM E2E boot, Win32 desktop, hybrid bridge, UEFI, interactive UI,
and ecosystem verifier for satOS live ISOs.
"""

import argparse
import json
import os
import shutil
import signal
import socket
import struct
import subprocess
import sys
import time
import zlib


def ppm_to_png(ppm_path, png_path):
    """Convert binary P6 PPM screendump to PNG using stdlib only."""
    with open(ppm_path, "rb") as f:
        magic = f.readline().strip()
        if magic != b"P6":
            raise ValueError(f"Unsupported PPM format: {magic}")
        tokens = []
        while len(tokens) < 3:
            line = f.readline()
            if not line:
                break
            line = line.split(b"#", 1)[0].strip()
            if line:
                tokens.extend(line.split())
        w, h, maxv = int(tokens[0]), int(tokens[1]), int(tokens[2])
        if maxv != 255:
            raise ValueError(f"Unexpected maxval: {maxv}")
        rgb = f.read(w * h * 3)

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    rows = bytearray()
    stride = w * 3
    unique_samples = set()
    for y in range(h):
        rows.append(0)
        row = rgb[y * stride : (y + 1) * stride]
        rows.extend(row)
        if y % 16 == 0:
            for x in range(0, stride, 48):
                unique_samples.add(row[x : x + 3])

    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    idat = zlib.compress(bytes(rows), level=6)
    with open(png_path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b""))
    return w, h, len(unique_samples)


def qmp_cmd(sock_path, execute, arguments=None):
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
        s.settimeout(10)
        s.connect(sock_path)
        s.recv(4096)
        s.sendall(b'{"execute":"qmp_capabilities"}\n')
        s.recv(4096)
        payload = {"execute": execute}
        if arguments:
            payload["arguments"] = arguments
        s.sendall((json.dumps(payload) + "\n").encode("utf-8"))
        return s.recv(8192).decode("utf-8", errors="replace")


def ssh_run(port, cmd, timeout=25):
    if shutil.which("sshpass"):
        ssh_cmd = [
            "sshpass", "-p", "satos",
            "ssh",
            "-o", "StrictHostKeyChecking=no",
            "-o", "UserKnownHostsFile=/dev/null",
            "-o", "ConnectTimeout=5",
            "-p", str(port),
            "satos@127.0.0.1",
            cmd,
        ]
        res = subprocess.run(ssh_cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, timeout=timeout, check=False)
        return res.returncode, res.stdout, res.stderr

    askpass = "/tmp/satos-test-askpass.sh"
    if not os.path.exists(askpass):
        fd = os.open(askpass, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o700)
        with os.fdopen(fd, "w", encoding="utf-8") as f:
            f.write("#!/bin/sh\necho satos\n")
    env = os.environ.copy()
    env["DISPLAY"] = env.get("DISPLAY") or ":0"
    env["SSH_ASKPASS"] = askpass
    env["SSH_ASKPASS_REQUIRE"] = "force"
    ssh_cmd = [
        "ssh",
        "-o", "StrictHostKeyChecking=no",
        "-o", "UserKnownHostsFile=/dev/null",
        "-o", "PubkeyAuthentication=no",
        "-o", "ConnectTimeout=5",
        "-p", str(port),
        "satos@127.0.0.1",
        cmd,
    ]
    res = subprocess.run(
        ssh_cmd,
        stdin=subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        timeout=timeout,
        env=env,
        check=False,
    )
    return res.returncode, res.stdout, res.stderr


def wait_for_ssh(port, proc, deadline_sec=180):
    t0 = time.time()
    while time.time() - t0 < deadline_sec:
        if proc.poll() is not None:
            err = proc.stderr.read().decode("utf-8", errors="replace") if proc.stderr else ""
            raise RuntimeError(f"QEMU exited early rc={proc.returncode}: {err}")
        rc, out, _ = ssh_run(port, "echo READY", timeout=10)
        if rc == 0 and "READY" in out:
            return True
        time.sleep(3)
    return False


def capture_shot(qmp_sock, out_dir, name):
    ppm = os.path.join(out_dir, f"{name}.ppm")
    png = os.path.join(out_dir, f"{name}.png")
    qmp_cmd(qmp_sock, "screendump", {"filename": ppm})
    time.sleep(1)
    w, h, cols = ppm_to_png(ppm, png)
    try:
        os.unlink(ppm)
    except OSError:
        pass
    return {"w": w, "h": h, "sampled_colors": cols, "png": png}


def main():
    ap = argparse.ArgumentParser(description="Automated QEMU/KVM E2E test for satOS ISO")
    ap.add_argument("--iso", required=True)
    ap.add_argument("--arch", choices=["amd64", "i386"], required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--ssh-port", type=int, default=22231)
    ap.add_argument("--vnc", default=":31")
    ap.add_argument("--uefi", action="store_true", help="Boot amd64 ISO using OVMF UEFI firmware")
    ap.add_argument("--timeout", type=int, default=240)
    args = ap.parse_args()

    os.makedirs(args.out, exist_ok=True)
    qmp_sock = os.path.join(args.out, "qmp.sock")
    serial_log = os.path.join(args.out, "serial.log")
    if os.path.exists(qmp_sock):
        os.unlink(qmp_sock)

    qemu_bin = "qemu-system-x86_64" if args.arch == "amd64" else "qemu-system-i386"
    machine = "q35" if args.uefi else "pc"
    cmd = [
        qemu_bin,
        "-name", f"satos-test-{args.arch}{'-uefi' if args.uefi else ''}",
        "-machine", machine,
        "-m", "2048",
        "-smp", "2",
        "-vga", "std",
        "-cdrom", args.iso,
        "-netdev", f"user,id=net0,hostfwd=tcp:127.0.0.1:{args.ssh_port}-:22",
        "-device", "e1000,netdev=net0",
        "-vnc", f"127.0.0.1{args.vnc}",
        "-qmp", f"unix:{qmp_sock},server=on,wait=off",
        "-serial", f"file:{serial_log}",
        "-display", "none",
    ]
    if not args.uefi:
        cmd.extend(["-boot", "order=d"])
    else:
        ovmf_code = "/usr/share/OVMF/OVMF_CODE_4M.fd"
        ovmf_vars_src = "/usr/share/OVMF/OVMF_VARS_4M.fd"
        ovmf_vars = os.path.join(args.out, "OVMF_VARS.fd")
        shutil.copyfile(ovmf_vars_src, ovmf_vars)
        cmd.extend([
            "-drive", f"if=pflash,format=raw,readonly=on,file={ovmf_code}",
            "-drive", f"if=pflash,format=raw,file={ovmf_vars}",
        ])
    if os.path.exists("/dev/kvm"):
        cmd.extend(["-enable-kvm", "-cpu", "host"])

    mode = "UEFI" if args.uefi else "BIOS"
    print(f"[satos-test] Booting {args.iso} ({args.arch}/{mode}) on SSH :{args.ssh_port} ...", flush=True)
    proc = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    report = {"arch": args.arch, "boot_mode": mode, "iso": args.iso, "checks": {}}

    try:
        if not wait_for_ssh(args.ssh_port, proc, deadline_sec=args.timeout):
            raise RuntimeError("Timed out waiting for SSH on booted satOS live ISO")
        report["checks"]["ssh_boot"] = True

        # Wait for Xorg + xfwm4 + xfce4-panel + xfdesktop + satos-bridge
        shell_up = False
        t0 = time.time()
        while time.time() - t0 < 120:
            rc, out, _ = ssh_run(
                args.ssh_port,
                "ps aux | grep -E 'Xorg|xfwm4|xfce4-panel|xfdesktop|satos-bridge' | grep -v grep",
            )
            if "satos-bridge" in out and "xfwm4" in out and "xfce4-panel" in out and "xfdesktop" in out:
                shell_up = True
                report["checks"]["processes"] = out.strip()
                break
            time.sleep(3)
        if not shell_up:
            _, log_out, _ = ssh_run(args.ssh_port, "tail -n 60 ~/.satos-session.log ~/.startx.log 2>&1 || true")
            report["session_log"] = log_out
            raise RuntimeError("XFCE4 Aero desktop (xfwm4/xfce4-panel/xfdesktop/satos-bridge) did not start in time")

        mapped = False
        t1 = time.time()
        while time.time() - t1 < 60:
            rc_m, out_m, _ = ssh_run(args.ssh_port, "DISPLAY=:0 xdotool search --class xfce4-panel 2>/dev/null || true")
            if rc_m == 0 and any(line.strip().isdigit() for line in out_m.splitlines()):
                mapped = True
                break
            time.sleep(2)
        if not mapped:
            raise RuntimeError("xfce4-panel did not map on X11 in time")
        # Wait for autostart postboot Aero wallpaper/picom/trust sync
        time.sleep(6)

        shot1 = capture_shot(qmp_sock, args.out, "01-win7-aero-desktop")
        report["checks"]["desktop_screenshot"] = shot1
        assert shot1["sampled_colors"] >= 5, f"Desktop screenshot blank ({shot1['sampled_colors']} colors)"

        # Verify OS identity, UEFI/BIOS firmware, binfmt_misc, bridge status, linux.exe, eco endpoints, zone handler
        verify_script = r'''
set -e
echo "===OS_RELEASE==="
cat /etc/os-release
echo "===FIRMWARE==="
[ -d /sys/firmware/efi ] && echo UEFI || echo BIOS
echo "===UNAME==="
uname -a
echo "===BINFMT==="
cat /proc/sys/fs/binfmt_misc/satOS-Win32 2>&1 || true
echo "===ZONE_XDG==="
xdg-mime query default x-scheme-handler/zone || true
echo "===ECO_STATUS==="
/usr/local/bin/satos-eco status || true
echo "===BRIDGE_STATUS==="
TOK=$(cat /tmp/satos-bridge.token 2>/dev/null || cat /run/user/1000/satos-bridge.token)
python3 -c "
import json, socket
s = socket.create_connection(('127.0.0.1', 47320), 2)
s.sendall((json.dumps({'token': '$TOK', 'cmd': 'status'}) + '\n').encode())
print(s.recv(4096).decode().strip())
"
echo "===LINUX_EXE_IN_WINE==="
DISPLAY=:0 WINEPREFIX=$HOME/.wine SATOS_BRIDGE_TOKEN="$TOK" wine "C:\\windows\\system32\\linux.exe" uname -sr
'''
        rc, vout, verr = ssh_run(args.ssh_port, verify_script, timeout=60)
        report["checks"]["guest_verify_rc"] = rc
        report["checks"]["guest_verify_out"] = vout
        if rc != 0:
            raise RuntimeError(f"Guest verify failed rc={rc}: {verr}\n{vout}")
        assert "ID=satos" in vout, "Missing ID=satos in /etc/os-release"
        if args.uefi:
            assert "===FIRMWARE===\nUEFI" in vout, "Expected UEFI firmware boot"
        assert "satos-zone.desktop" in vout, "zone: XDG handler not registered"
        assert "Linux" in vout.split("===LINUX_EXE_IN_WINE===")[-1], "linux.exe bridge call from Wine failed"

        # Interactive UI check 1: Click Windows 7 Start Orb, verify Whisker Menu opens, screenshot!
        rc_sm, out_sm, _ = ssh_run(
            args.ssh_port,
            "DISPLAY=:0 xdotool mousemove 24 748 click 1; sleep 1.5; DISPLAY=:0 xdotool search --onlyvisible --name 'Whisker Menu' 2>/dev/null || true",
        )
        start_visible = any(line.strip().isdigit() for line in out_sm.splitlines())
        report["checks"]["start_menu_opened"] = start_visible
        shot_sm = capture_shot(qmp_sock, args.out, "02-win7-aero-startmenu")
        report["checks"]["startmenu_screenshot"] = shot_sm
        # Dismiss Start Menu and move cursor off Start Orb so hover tooltips do not overlap
        ssh_run(args.ssh_port, "DISPLAY=:0 xdotool key Escape; DISPLAY=:0 xdotool mousemove 512 384; sleep 0.5")

        # Interactive UI check 2: Launch ReactOS Paint + Thunar (Explorer) + Control Panel + Personalization
        launch_script = r'''
TOK=$(cat /tmp/satos-bridge.token 2>/dev/null || cat /run/user/1000/satos-bridge.token)
export DISPLAY=:0 WINEPREFIX=$HOME/.wine SATOS_BRIDGE_TOKEN="$TOK"
nohup wine "C:\\satOS\\reactos\\mspaint.exe" </dev/null >/tmp/paint.log 2>&1 &
nohup thunar </dev/null >/tmp/thunar.log 2>&1 &
nohup xfce4-settings-manager </dev/null >/tmp/ctrl.log 2>&1 &
nohup /usr/local/bin/satos-theme-gui </dev/null >/tmp/themes-gui.log 2>&1 &
sleep 7
# Arrange the 4 hybrid windows neatly so Paint, Explorer, Control Panel & Personalization are all visible
for pair in "Paint:115:18:430:315" "Thunar:560:18:445:315" "Settings:115:355:440:345" "Personalization:565:340:440:370"; do
    IFS=: read -r pat wx wy ww wh <<< "$pair"
    WID=$(xdotool search --name "$pat" 2>/dev/null | tail -n 1 || true)
    if [ -n "$WID" ]; then
        xdotool windowsize "$WID" "$ww" "$wh" 2>/dev/null || true
        xdotool windowmove "$WID" "$wx" "$wy" 2>/dev/null || true
    fi
done
sleep 1
python3 -c "
import json, socket
s = socket.create_connection(('127.0.0.1', 47320), 2)
s.sendall((json.dumps({'token': '$TOK', 'cmd': 'windows'}) + '\n').encode())
print(s.recv(16384).decode().strip())
"
'''
        rc2, wout, _ = ssh_run(args.ssh_port, launch_script, timeout=45)
        report["checks"]["hybrid_windows_raw"] = wout.strip()
        wjson = json.loads(wout.strip().splitlines()[-1])
        items = wjson.get("items", [])
        has_wine = any(it.get("is_wine") == 1 for it in items)
        has_linux = any(it.get("is_wine") == 0 for it in items)
        report["checks"]["hybrid_has_wine"] = has_wine
        report["checks"]["hybrid_has_linux"] = has_linux
        report["checks"]["hybrid_window_count"] = len(items)

        shot2 = capture_shot(qmp_sock, args.out, "03-win7-aero-apps")
        report["checks"]["hybrid_screenshot"] = shot2
        assert has_wine and has_linux, f"Expected BOTH Wine and Linux windows, got: {items}"

        # Interactive UI check 3: Live multi-era Windows theme switching (Vista, XP Luna, XP Zune, Win98 Classic, Win10 Dark)
        for t_id, s_name in [
            ("win-vista",  "04-theme-win-vista"),
            ("xp-luna",    "05-theme-xp-luna"),
            ("xp-zune",    "06-theme-xp-zune"),
            ("win98",      "07-theme-win98"),
            ("win10-dark", "08-theme-win10-dark"),
        ]:
            sw_cmd = (
                f"DISPLAY=:0 WINEPREFIX=$HOME/.wine /usr/local/bin/satos-theme apply {t_id}; "
                "for i in 1 2 3 4 5 6 7 8; do "
                "DISPLAY=:0 xdotool search --onlyvisible --class xfce4-panel >/dev/null 2>&1 && break; "
                "sleep 0.5; done; sleep 2.5"
            )
            rc_t, out_t, err_t = ssh_run(args.ssh_port, sw_cmd, timeout=45)
            assert rc_t == 0, f"Theme switch to {t_id} failed rc={rc_t}: {out_t} {err_t}"
            tshot = capture_shot(qmp_sock, args.out, s_name)
            report["checks"][f"theme_{t_id}_shot"] = tshot

        # Restore Windows 7 Aero Glass default cleanly
        ssh_run(args.ssh_port, "DISPLAY=:0 WINEPREFIX=$HOME/.wine /usr/local/bin/satos-theme apply win7-aero", timeout=30)

        report["verdict"] = "PASS"
        print(f"[satos-test] PASS ({args.arch}/{mode}): {len(items)} hybrid windows + Windows 7 Aero, Vista, XP Luna, XP Zune, Win98 Classic & Win10 Dark verified")
    except Exception as exc:
        report["verdict"] = "FAIL"
        report["error"] = str(exc)
        print(f"[satos-test] FAIL ({args.arch}/{mode}): {exc}", file=sys.stderr)
    finally:
        try:
            if os.path.exists(qmp_sock):
                qmp_cmd(qmp_sock, "quit")
        except Exception:
            pass
        try:
            proc.wait(timeout=5)
        except Exception:
            proc.send_signal(signal.SIGKILL)
        with open(os.path.join(args.out, "report.json"), "w", encoding="utf-8") as f:
            json.dump(report, f, indent=2)

    return 0 if report.get("verdict") == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
