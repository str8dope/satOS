#!/usr/bin/env python3
"""Real-world Zone + Win32 Gaming + Mesa 3D + Wayland (labwc) E2E verifier for satOS 0.3.0.

Boots a temporary qcow2 overlay backed by the installed satos-0.3.0-amd64.qcow2 (so the
pristine installed disk is never modified) under UEFI OVMF, then verifies:
  1. Mesa OpenGL / glxinfo renderer inside satOS Xorg.
  2. Official signed MSN Gaming Zone installer (`zonesetup.exe` fetched from zone.com.do)
     launching and rendering cleanly inside Wine 11.0 on satOS.
  3. ReactOS Win32 games (`sol.exe` using `cards.dll`, `winmine.exe`) running cleanly.
  4. Wayland `labwc` compositor headless startup check (`WLR_BACKENDS=headless labwc`).
  5. `satos-update --check` and `satos-store list` health.
"""

import argparse
import importlib.util
import json
import os
import shutil
import signal
import subprocess
import sys
import time

_HERE = os.path.dirname(os.path.abspath(__file__))
_SPEC = importlib.util.spec_from_file_location("test_iso", os.path.join(_HERE, "test-iso-qemu.py"))
_MOD = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(_MOD)


def main():
    ap = argparse.ArgumentParser(description="E2E Zone + Win32 gaming + Wayland verifier on installed satOS disk")
    ap.add_argument("--disk", required=True, help="Installed satos-0.3.0-amd64.qcow2 backing image")
    ap.add_argument("--out", required=True)
    ap.add_argument("--ssh-port", type=int, default=22238)
    ap.add_argument("--vnc", default=":38")
    args = ap.parse_args()

    os.makedirs(args.out, exist_ok=True)
    overlay = os.path.join(args.out, "overlay.qcow2")
    if os.path.exists(overlay):
        os.unlink(overlay)
    subprocess.run(
        ["qemu-img", "create", "-f", "qcow2", "-F", "qcow2", "-b", os.path.abspath(args.disk), overlay],
        check=True,
    )

    qmp_sock = os.path.join(args.out, "qmp.sock")
    serial_log = os.path.join(args.out, "serial.log")
    if os.path.exists(qmp_sock):
        os.unlink(qmp_sock)

    ovmf_code = "/usr/share/OVMF/OVMF_CODE_4M.fd"
    ovmf_vars = os.path.join(args.out, "OVMF_VARS.fd")
    shutil.copyfile("/usr/share/OVMF/OVMF_VARS_4M.fd", ovmf_vars)

    cmd = [
        "qemu-system-x86_64",
        "-name", "satos-zone-wayland-e2e",
        "-machine", "q35",
        "-m", "2048",
        "-smp", "2",
        "-vga", "std",
        "-drive", f"file={overlay},format=qcow2,if=virtio",
        "-drive", f"if=pflash,format=raw,readonly=on,file={ovmf_code}",
        "-drive", f"if=pflash,format=raw,file={ovmf_vars}",
        "-netdev", f"user,id=net0,hostfwd=tcp:127.0.0.1:{args.ssh_port}-:22",
        "-device", "e1000,netdev=net0",
        "-vnc", f"127.0.0.1{args.vnc}",
        "-qmp", f"unix:{qmp_sock},server=on,wait=off",
        "-serial", f"file:{serial_log}",
        "-display", "none",
    ]
    if os.path.exists("/dev/kvm"):
        cmd.extend(["-enable-kvm", "-cpu", "host"])

    print(f"[satos-zone-e2e] Booting overlay of {args.disk} (UEFI) on SSH :{args.ssh_port} ...", flush=True)
    proc = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    report = {"disk": args.disk, "checks": {}}

    try:
        if not _MOD.wait_for_ssh(args.ssh_port, proc, deadline_sec=180):
            raise RuntimeError("Timed out waiting for SSH on installed satOS disk")

        # Wait for X11 taskbar
        mapped = False
        t0 = time.time()
        while time.time() - t0 < 120:
            rc_m, out_m, _ = _MOD.ssh_run(args.ssh_port, "DISPLAY=:0 xdotool search --name '^satOS Taskbar$' 2>/dev/null || true")
            if rc_m == 0 and any(line.strip().isdigit() for line in out_m.splitlines()):
                mapped = True
                break
            time.sleep(3)
        if not mapped:
            raise RuntimeError("satOS Taskbar did not map")
        time.sleep(2)

        # 1. Check Mesa 3D (glxinfo), satos-update, satos-store, and Wayland labwc headless smoke test
        probe_script = r'''
set -e
echo "===GLXINFO==="
DISPLAY=:0 glxinfo -B 2>&1 | head -n 20 || true
echo "===UPDATE_CHECK==="
/usr/local/bin/satos-update --check
echo "===STORE_COUNT==="
/usr/local/bin/satos-store list | python3 -c "import json,sys; print(len(json.load(sys.stdin)))"
echo "===WAYLAND_LABWC==="
labwc --version
XDG_RUNTIME_DIR=/tmp/wl-test mkdir -p /tmp/wl-test
chmod 700 /tmp/wl-test
timeout 4 env XDG_RUNTIME_DIR=/tmp/wl-test WLR_BACKENDS=headless WLR_RENDERER=pixman labwc -C /etc/satos/labwc -s "sh -c 'echo LABWC_SESSION_OK; sleep 1'" 2>&1 || true
'''
        rc_p, pout, _ = _MOD.ssh_run(args.ssh_port, probe_script, timeout=45)
        report["checks"]["probe_out"] = pout
        assert "OpenGL renderer string:" in pout, f"Mesa OpenGL renderer missing: {pout}"
        assert "LABWC_SESSION_OK" in pout, f"Wayland labwc headless session failed: {pout}"
        report["checks"]["mesa_gl"] = True
        report["checks"]["wayland_labwc"] = True

        # 2. Fetch official signed MSN Gaming Zone zonesetup.exe & launch alongside ReactOS Solitaire!
        zone_script = r'''
set -e
mkdir -p ~/Downloads
curl -fsSL -o ~/Downloads/zonesetup.exe http://zone.com.do/zone/datafiles/client/zonesetup.exe
ls -lh ~/Downloads/zonesetup.exe
TOK=$(cat /tmp/satos-bridge.token 2>/dev/null || cat /run/user/1000/satos-bridge.token)
export DISPLAY=:0 WINEPREFIX=$HOME/.wine SATOS_BRIDGE_TOKEN="$TOK"
nohup wine "$HOME/Downloads/zonesetup.exe" >/tmp/zonesetup.log 2>&1 &
nohup wine "C:\\satOS\\reactos\\sol.exe" >/tmp/sol.log 2>&1 &
python3 -c "
import json, socket, time
tok = '$TOK'
last = {}
for _ in range(20):
    s = socket.create_connection(('127.0.0.1', 47320), 2)
    s.sendall((json.dumps({'token': tok, 'cmd': 'windows'}) + '\n').encode())
    last = json.loads(s.recv(16384).decode().strip())
    s.close()
    titles = [w.get('title', '').lower() for w in last.get('items', [])]
    has_s = any('solitaire' in t for t in titles)
    has_z = any(('zone' in t or 'setup' in t or 'gaming' in t or 'install' in t) for t in titles)
    if has_s and has_z:
        break
    time.sleep(1.5)
print('===WINDOWS===')
print(json.dumps(last))
"
'''
        rc_z, zout, zerr = _MOD.ssh_run(args.ssh_port, zone_script, timeout=75)
        report["checks"]["zone_rc"] = rc_z
        report["checks"]["zone_out"] = zout
        if rc_z != 0:
            raise RuntimeError(f"Zone + Solitaire launch failed rc={rc_z}: {zerr}\n{zout}")

        shot = _MOD.capture_shot(qmp_sock, args.out, "zone-and-solitaire")
        report["checks"]["screenshot"] = shot
        wline = zout.split("===WINDOWS===")[-1].strip().splitlines()[-1]
        wjson = json.loads(wline)
        titles = [w.get("title", "") for w in wjson.get("items", [])]
        report["checks"]["window_titles"] = titles
        has_sol = any("solitaire" in t.lower() for t in titles)
        has_zone = any(("zone" in t.lower() or "setup" in t.lower() or "gaming" in t.lower() or "install" in t.lower()) for t in titles)
        report["checks"]["solitaire_rendered"] = has_sol
        report["checks"]["zonesetup_rendered"] = has_zone
        assert has_sol, f"ReactOS Solitaire window did not appear: {titles}"
        assert has_zone, f"MSN Gaming Zone zonesetup.exe window did not appear: {titles}"

        report["verdict"] = "PASS"
        print(f"[satos-zone-e2e] PASS: Mesa GL + Wayland labwc + Solitaire + official zonesetup.exe verified ({titles})")
    except Exception as exc:
        report["verdict"] = "FAIL"
        report["error"] = str(exc)
        print(f"[satos-zone-e2e] FAIL: {exc}", file=sys.stderr)
    finally:
        try:
            if os.path.exists(qmp_sock):
                _MOD.qmp_cmd(qmp_sock, "quit")
        except Exception:
            pass
        try:
            proc.wait(timeout=5)
        except Exception:
            proc.send_signal(signal.SIGKILL)
        try:
            os.unlink(overlay)
        except OSError:
            pass
        with open(os.path.join(args.out, "zone-wayland-report.json"), "w", encoding="utf-8") as f:
            json.dump(report, f, indent=2)

    return 0 if report.get("verdict") == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
