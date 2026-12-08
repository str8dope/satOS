#!/usr/bin/env python3
"""satOS Linux <-> Win32 Hybrid Bridge Daemon (v0.3).

Loopback-only, per-session 0600 token-authenticated IPC bridging Win32 desktop
components to X11 EWMH, .desktop apps, PulseAudio/ALSA, xrandr multi-monitor,
NetworkManager Wi-Fi, BlueZ Bluetooth, battery telemetry, str8do.pe Radio,
Recycle Bin Trash, satos-install wizard, satos-store catalog, and satos-update.
"""

import argparse
import glob
import importlib.machinery
import importlib.util
import json
import os
import platform
import re
import secrets
import shutil
import socket
import socketserver
import subprocess
import sys
import threading
import time
import urllib.request


SHELL_TITLES = {"satOS Desktop", "satOS Taskbar", "satOS StartMenu", "satOS SubMenu", "satOS Volume"}
DEFAULT_PORT = 47320

_RADIO_LOCK = threading.Lock()
_RADIO_PROC = None
_RADIO_NOW = ""
_RADIO_STREAM_URL = ""
_RADIO_LAST_FETCH = 0.0
_WINE_VER_CACHE = None

_INST_LOCK = threading.Lock()
_INST_PROC = None
_INST_LOG = "/tmp/satos-gui-install.log"


def run_cmd(args, timeout=3.0):
    try:
        res = subprocess.run(
            args,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            timeout=timeout,
            check=False,
        )
        return res.returncode, res.stdout, res.stderr
    except Exception as exc:
        return 1, "", str(exc)


def load_theme_module():
    candidates = [
        os.path.join(os.path.dirname(os.path.abspath(__file__)), "satos-theme"),
        "/usr/local/bin/satos-theme",
    ]
    for p in candidates:
        if os.path.isfile(p):
            loader = importlib.machinery.SourceFileLoader("satos_theme_mod", p)
            spec = importlib.util.spec_from_loader("satos_theme_mod", loader)
            mod = importlib.util.module_from_spec(spec)
            loader.exec_module(mod)
            return mod
    return None


def play_system_sound(name):
    if not re.match(r"^[A-Za-z0-9_-]+$", name or ""):
        return False
    for base in ("/opt/satos/media", os.path.expanduser("~/.wine/drive_c/windows/Media")):
        wav = os.path.join(base, f"{name}.wav")
        if os.path.isfile(wav):
            player = shutil.which("paplay") or shutil.which("aplay")
            if player:
                subprocess.Popen([player, wav], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
                return True
    return False


def load_store_module():
    candidates = [
        os.path.join(os.path.dirname(os.path.abspath(__file__)), "satos-store"),
        "/usr/local/bin/satos-store",
    ]
    for p in candidates:
        if os.path.isfile(p):
            loader = importlib.machinery.SourceFileLoader("satos_store_mod", p)
            spec = importlib.util.spec_from_loader("satos_store_mod", loader)
            mod = importlib.util.module_from_spec(spec)
            loader.exec_module(mod)
            return mod
    return None


def parse_xprop_string(raw):
    m = re.search(r'=\s*"(.*)"', raw)
    return m.group(1) if m else ""


def parse_desktop_file(path):
    in_entry = False
    name = ""
    exec_cmd = ""
    entry_type = ""
    no_display = False
    hidden = False
    terminal = False

    try:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            for raw in f:
                line = raw.strip()
                if not line or line.startswith("#"):
                    continue
                if line.startswith("["):
                    in_entry = line == "[Desktop Entry]"
                    continue
                if not in_entry or "=" not in line:
                    continue
                k, v = line.split("=", 1)
                k, v = k.strip(), v.strip()
                if k == "Type":
                    entry_type = v
                elif k == "Name" and not name:
                    name = v
                elif k == "Exec" and not exec_cmd:
                    exec_cmd = v
                elif k == "NoDisplay" and v.lower() == "true":
                    no_display = True
                elif k == "Hidden" and v.lower() == "true":
                    hidden = True
                elif k == "Terminal" and v.lower() == "true":
                    terminal = True
    except OSError:
        return None

    if entry_type != "Application" or no_display or hidden or not name or not exec_cmd:
        return None
    cleaned = re.sub(r"\s+%[a-zA-Z]", "", exec_cmd).strip()
    if not cleaned:
        return None
    if terminal and "xterm" not in cleaned:
        cleaned = f"xterm -e {cleaned}"
    return {"name": name[:80], "exec": cleaned[:240]}


def list_desktop_apps(search_dirs=None, limit=20):
    if search_dirs is None:
        search_dirs = [
            "/usr/share/applications",
            "/usr/local/share/applications",
            os.path.expanduser("~/.local/share/applications"),
        ]
    seen = set()
    items = []
    for d in search_dirs:
        if not os.path.isdir(d):
            continue
        for p in sorted(glob.glob(os.path.join(d, "*.desktop"))):
            entry = parse_desktop_file(p)
            if not entry:
                continue
            low = entry["name"].lower()
            if low in seen or low.startswith("wine"):
                continue
            seen.add(low)
            items.append(entry)
    items.sort(key=lambda x: x["name"].lower())
    return items[:limit]


def list_ewmh_windows():
    rc, out, _ = run_cmd(["xprop", "-root", "_NET_CLIENT_LIST"])
    if rc != 0 or "#" not in out:
        return []
    xids = [tok.strip().rstrip(",") for tok in out.split("#", 1)[1].split(",") if tok.strip()]

    active_xid = 0
    rc_a, out_a, _ = run_cmd(["xprop", "-root", "_NET_ACTIVE_WINDOW"])
    if rc_a == 0 and "#" in out_a:
        try:
            active_xid = int(out_a.split("#", 1)[1].strip().split(",")[0], 16)
        except ValueError:
            active_xid = 0

    items = []
    for xid_hex in xids:
        try:
            xid = int(xid_hex, 16)
        except ValueError:
            continue
        if xid == 0:
            continue
        rc_w, prop_out, _ = run_cmd(
            ["xprop", "-id", hex(xid), "_NET_WM_NAME", "WM_NAME", "WM_CLASS", "_NET_WM_STATE", "_NET_WM_WINDOW_TYPE"]
        )
        if rc_w != 0:
            continue
        if "_NET_WM_WINDOW_TYPE_DOCK" in prop_out or "_NET_WM_WINDOW_TYPE_DESKTOP" in prop_out:
            continue
        if "_NET_WM_STATE_SKIP_TASKBAR" in prop_out:
            continue

        title = ""
        wm_class = ""
        minimized = 1 if "_NET_WM_STATE_HIDDEN" in prop_out else 0
        for line in prop_out.splitlines():
            if line.startswith("_NET_WM_NAME") and not title:
                title = parse_xprop_string(line)
            elif line.startswith("WM_NAME") and not title:
                title = parse_xprop_string(line)
            elif line.startswith("WM_CLASS"):
                wm_class = line
        if not title or title in SHELL_TITLES:
            continue

        cl = wm_class.lower()
        is_wine = 1 if (".exe" in cl or '"wine"' in cl or "wine" in cl) else 0
        items.append(
            {
                "xid": xid,
                "active": 1 if xid == active_xid else 0,
                "minimized": minimized,
                "is_wine": is_wine,
                "title": title[:120],
            }
        )
    return items


def find_xid_by_title(title):
    rc, out, _ = run_cmd(["xdotool", "search", "--name", f"^{re.escape(title)}$"])
    if rc == 0:
        for line in out.splitlines():
            line = line.strip()
            if line.isdigit():
                return int(line)
    rc, out, _ = run_cmd(["xprop", "-root", "_NET_CLIENT_LIST"])
    if rc == 0 and "#" in out:
        for tok in out.split("#", 1)[1].split(","):
            tok = tok.strip()
            if not tok:
                continue
            try:
                xid = int(tok, 16)
            except ValueError:
                continue
            rc_n, no, _ = run_cmd(["xprop", "-id", hex(xid), "WM_NAME", "_NET_WM_NAME"])
            if rc_n == 0 and f'"{title}"' in no:
                return xid
    return 0


def set_taskbar_strut(title, bottom_px):
    desk_xid = find_xid_by_title("satOS Desktop")
    if desk_xid:
        run_cmd([
            "xprop", "-id", hex(desk_xid),
            "-f", "_NET_WM_WINDOW_TYPE", "32a",
            "-set", "_NET_WM_WINDOW_TYPE", "_NET_WM_WINDOW_TYPE_DESKTOP",
        ])

    xid = find_xid_by_title(title)
    if not xid:
        return False

    screen_w = 1024
    rc, out, _ = run_cmd(["xrandr", "--current"])
    if rc == 0:
        m = re.search(r"current\s+(\d+)\s+x\s+(\d+)", out)
        if m:
            screen_w = int(m.group(1))

    hx = hex(xid)
    run_cmd(["xprop", "-id", hx, "-f", "_NET_WM_WINDOW_TYPE", "32a", "-set", "_NET_WM_WINDOW_TYPE", "_NET_WM_WINDOW_TYPE_DOCK"])
    strut = f"0, 0, 0, {int(bottom_px)}, 0, 0, 0, 0, 0, 0, 0, {max(639, screen_w - 1)}"
    rc_s, _, _ = run_cmd(["xprop", "-id", hx, "-f", "_NET_WM_STRUT_PARTIAL", "32c", "-set", "_NET_WM_STRUT_PARTIAL", strut])
    run_cmd(["xprop", "-id", hx, "-f", "_NET_WM_STRUT", "32c", "-set", "_NET_WM_STRUT", f"0, 0, 0, {int(bottom_px)}"])
    return rc_s == 0


def get_audio_state():
    vol = 80
    muted = 0
    if shutil.which("pactl"):
        rc_v, out_v, _ = run_cmd(["pactl", "get-sink-volume", "@DEFAULT_SINK@"], timeout=0.5)
        if rc_v == 0:
            m = re.search(r"(\d+)%", out_v)
            if m:
                vol = min(100, int(m.group(1)))
            rc_m, out_m, _ = run_cmd(["pactl", "get-sink-mute", "@DEFAULT_SINK@"], timeout=0.5)
            if rc_m == 0 and "yes" in out_m.lower():
                muted = 1
            return vol, muted

    if shutil.which("amixer"):
        rc_a, out_a, _ = run_cmd(["amixer", "get", "Master"], timeout=0.5)
        if rc_a == 0:
            m = re.search(r"\[(\d+)%\]", out_a)
            if m:
                vol = min(100, int(m.group(1)))
            if "[off]" in out_a:
                muted = 1
    return vol, muted


def adjust_audio(delta=0, toggle_mute=False, set_pct=None):
    if set_pct is not None:
        pct = max(0, min(100, int(set_pct)))
        if shutil.which("pactl"):
            run_cmd(["pactl", "set-sink-mute", "@DEFAULT_SINK@", "0"], timeout=1.0)
            run_cmd(["pactl", "set-sink-volume", "@DEFAULT_SINK@", f"{pct}%"], timeout=1.0)
            return True
        if shutil.which("amixer"):
            run_cmd(["amixer", "set", "Master", "unmute"], timeout=1.0)
            run_cmd(["amixer", "set", "Master", f"{pct}%"], timeout=1.0)
            return True
        return False

    if shutil.which("pactl"):
        if toggle_mute:
            run_cmd(["pactl", "set-sink-mute", "@DEFAULT_SINK@", "toggle"], timeout=1.0)
        if delta != 0:
            sign = "+" if delta > 0 else "-"
            run_cmd(["pactl", "set-sink-volume", "@DEFAULT_SINK@", f"{sign}{abs(int(delta))}%"], timeout=1.0)
        return True
    if shutil.which("amixer"):
        if toggle_mute:
            run_cmd(["amixer", "set", "Master", "toggle"], timeout=1.0)
        if delta != 0:
            op = f"{abs(int(delta))}%+" if delta > 0 else f"{abs(int(delta))}%-"
            run_cmd(["amixer", "set", "Master", op], timeout=1.0)
        return True
    return False


def get_battery_state(power_dir="/sys/class/power_supply"):
    if not os.path.isdir(power_dir):
        return -1, 0
    for bat in sorted(glob.glob(os.path.join(power_dir, "BAT*"))):
        cap_f = os.path.join(bat, "capacity")
        st_f = os.path.join(bat, "status")
        if not os.path.isfile(cap_f):
            continue
        try:
            with open(cap_f, "r", encoding="utf-8") as cf:
                pct = int(cf.read().strip())
            st = ""
            if os.path.isfile(st_f):
                with open(st_f, "r", encoding="utf-8") as sf:
                    st = sf.read().strip().lower()
            return max(0, min(100, pct)), 1 if st == "charging" else 0
        except (OSError, ValueError):
            continue
    return -1, 0


def parse_nmcli_wifi(raw_text):
    seen = set()
    items = []
    for line in raw_text.splitlines():
        if not line.strip():
            continue
        parts = re.split(r"(?<!\\):", line)
        if len(parts) < 4:
            continue
        active = 1 if parts[0].strip().lower() in ("yes", "*") else 0
        ssid = parts[1].replace("\\:", ":").strip()
        if not ssid or ssid in seen:
            continue
        seen.add(ssid)
        try:
            sig = int(parts[2].strip())
        except ValueError:
            sig = 0
        sec = parts[3].strip() or "OPEN"
        items.append({"ssid": ssid[:60], "signal": sig, "security": sec[:28], "active": active})
    items.sort(key=lambda x: (-x["active"], -x["signal"], x["ssid"].lower()))
    return items


def list_wifi_networks():
    if not shutil.which("nmcli"):
        return []
    rc, out, _ = run_cmd(["nmcli", "-t", "-f", "ACTIVE,SSID,SIGNAL,SECURITY", "dev", "wifi", "list"], timeout=8.0)
    return parse_nmcli_wifi(out) if rc == 0 else []


def get_active_wifi_ssid():
    if not shutil.which("nmcli"):
        return ""
    rc, out, _ = run_cmd(["nmcli", "-t", "-f", "TYPE,STATE,CONNECTION", "dev", "status"], timeout=0.5)
    if rc != 0:
        return ""
    for line in out.splitlines():
        parts = line.split(":", 2)
        if len(parts) == 3 and parts[0] == "wifi" and parts[1] == "connected":
            return parts[2].strip()[:60]
    return ""


def connect_wifi(ssid, password=""):
    if not shutil.which("nmcli"):
        return False, "nmcli not available"
    ssid = ssid.strip()
    if not ssid:
        return False, "SSID is empty"
    cmd = ["nmcli", "dev", "wifi", "connect", ssid]
    if password:
        cmd.extend(["password", password])
    rc, out, err = run_cmd(cmd, timeout=20.0)
    if rc == 0:
        return True, out.strip()
    return False, (err or out or "Wi-Fi connection failed").strip()[:140]


def list_bt_devices():
    if not shutil.which("bluetoothctl"):
        return []
    rc, out, _ = run_cmd(["bluetoothctl", "devices"], timeout=2.0)
    if rc != 0:
        return []
    items = []
    for line in out.splitlines():
        m = re.match(r"Device\s+([0-9A-Fa-f:]{17})\s+(.*)", line.strip())
        if not m:
            continue
        mac, name = m.group(1), m.group(2).strip()
        rc_i, info, _ = run_cmd(["bluetoothctl", "info", mac], timeout=1.5)
        conn = 1 if (rc_i == 0 and "Connected: yes" in info) else 0
        items.append({"mac": mac, "name": name[:60], "connected": conn})
    return items


def connect_bt(mac):
    if not re.match(r"^[0-9A-Fa-f:]{17}$", mac):
        return False, "Invalid Bluetooth MAC"
    if not shutil.which("bluetoothctl"):
        return False, "bluetoothctl unavailable"
    rc, out, err = run_cmd(["bluetoothctl", "connect", mac], timeout=10.0)
    return (rc == 0), (err or out).strip()[:140]


def get_trash_dir(home=None):
    base = home or os.path.expanduser("~")
    return os.path.join(base, ".local", "share", "Trash", "files")


def trash_count(home=None):
    td = get_trash_dir(home)
    if not os.path.isdir(td):
        return 0
    try:
        return len([x for x in os.listdir(td) if not x.startswith(".")])
    except OSError:
        return 0


def trash_move_desktop_item(name, home=None):
    if not name or "/" in name or "\\" in name or name in (".", ".."):
        return False
    base = home or os.path.expanduser("~")
    src = os.path.join(base, "Desktop", name)
    if not os.path.exists(src):
        return False
    td = get_trash_dir(base)
    os.makedirs(td, exist_ok=True)
    dst = os.path.join(td, name)
    if os.path.exists(dst):
        dst = os.path.join(td, f"{int(time.time())}-{name}")
    shutil.move(src, dst)
    return True


def trash_empty(home=None):
    td = get_trash_dir(home)
    if not os.path.isdir(td):
        return True
    for entry in os.listdir(td):
        p = os.path.join(td, entry)
        try:
            if os.path.isdir(p) and not os.path.islink(p):
                shutil.rmtree(p)
            else:
                os.unlink(p)
        except OSError:
            pass
    return True


def parse_lsblk_disks(raw_json):
    try:
        data = json.loads(raw_json)
    except json.JSONDecodeError:
        return []
    items = []
    for dev in data.get("blockdevices", []):
        if dev.get("type") != "disk":
            continue
        name = str(dev.get("name", ""))
        if not name or name.startswith("fd") or name.startswith("loop") or name.startswith("sr") or name.startswith("zram"):
            continue
        path = f"/dev/{name}" if not name.startswith("/dev/") else name
        size = str(dev.get("size") or "")
        model = str(dev.get("model") or "Disk").strip()
        items.append({"device": path, "size": size[:28], "model": model[:60]})
    return items


def list_install_disks():
    rc, out, _ = run_cmd(["lsblk", "-J", "-d", "-o", "NAME,SIZE,MODEL,TYPE"], timeout=3.0)
    if rc != 0:
        return []
    return parse_lsblk_disks(out)


def start_gui_install(target, hostname, user, password):
    global _INST_PROC
    if not re.match(r"^/dev/[a-zA-Z0-9_-]+$", target):
        return False, "Invalid target block device"
    if not re.match(r"^[a-zA-Z0-9][a-zA-Z0-9-]{0,31}$", hostname):
        return False, "Invalid hostname"
    if not re.match(r"^[a-z_][a-z0-9_-]{0,31}$", user):
        return False, "Invalid username (lowercase letters/digits)"
    if not password:
        return False, "Password required"

    with _INST_LOCK:
        if _INST_PROC is not None and _INST_PROC.poll() is None:
            return False, "Installation already in progress"
        logf = open(_INST_LOG, "w", encoding="utf-8")
        _INST_PROC = subprocess.Popen(
            [
                "sudo", "-n", "/usr/local/sbin/satos-install",
                "--target", target,
                "--yes",
                "--hostname", hostname,
                "--user", user,
                "--password", password,
            ],
            stdout=logf,
            stderr=subprocess.STDOUT,
            start_new_session=True,
        )
    return True, "started"


def get_gui_install_status():
    with _INST_LOCK:
        proc = _INST_PROC
    running = 1 if (proc is not None and proc.poll() is None) else 0
    rc = 0 if proc is None else (0 if running else int(proc.returncode or 0))
    txt = ""
    if os.path.isfile(_INST_LOG):
        try:
            with open(_INST_LOG, "r", encoding="utf-8", errors="replace") as f:
                txt = f.read()[-2400:]
        except OSError:
            pass

    pct = 10
    step = "Starting satos-install..."
    for marker, p, label in [
        ("[1/5]", 18, "Step 1/5: Partitioning target drive..."),
        ("[2/5]", 45, "Step 2/5: Extracting satOS filesystem..."),
        ("[3/5]", 70, "Step 3/5: Writing /etc/fstab and user settings..."),
        ("[4/5]", 85, "Step 4/5: Installing GRUB bootloader..."),
        ("[5/5]", 96, "Step 5/5: Syncing and finalizing..."),
        ("installation complete", 100, "satOS installation complete!"),
    ]:
        if marker in txt:
            pct = p
            step = label
    if not running and rc == 0 and txt:
        pct = 100
    return {"ok": True, "running": running, "rc": rc, "pct": pct, "step": step, "log": txt}


def _fetch_radio_metadata():
    global _RADIO_NOW, _RADIO_STREAM_URL, _RADIO_LAST_FETCH
    now = time.time()
    if now - _RADIO_LAST_FETCH < 30.0:
        return
    _RADIO_LAST_FETCH = now
    try:
        req = urllib.request.Request("https://api.str8do.pe/radio/stations", headers={"User-Agent": "satOS/0.3"})
        with urllib.request.urlopen(req, timeout=3) as r:
            data = json.loads(r.read().decode("utf-8", errors="replace"))
        stations = data.get("data", []) if isinstance(data, dict) else []
        if stations:
            sid = stations[0].get("id")
            if sid is not None:
                req2 = urllib.request.Request(
                    f"https://api.str8do.pe/radio/stations/{sid}/now", headers={"User-Agent": "satOS/0.3"}
                )
                with urllib.request.urlopen(req2, timeout=3) as r2:
                    nd = json.loads(r2.read().decode("utf-8", errors="replace"))
                trk = nd.get("track") or nd.get("data") or {}
                tid = trk.get("id") or nd.get("track_id")
                title = trk.get("title") or stations[0].get("name") or "str8do.pe Radio"
                if tid:
                    _RADIO_NOW = str(title)[:80]
                    _RADIO_STREAM_URL = f"https://api.str8do.pe/v1/tracks/{tid}/stream"
                    return
    except Exception:
        pass

    try:
        req = urllib.request.Request(
            "https://api.str8do.pe/v1/tracks/trending?limit=1", headers={"User-Agent": "satOS/0.3"}
        )
        with urllib.request.urlopen(req, timeout=3) as r:
            data = json.loads(r.read().decode("utf-8", errors="replace"))
        tracks = data.get("data", []) if isinstance(data, dict) else []
        if tracks:
            tid = tracks[0].get("id")
            title = tracks[0].get("title") or "str8do.pe"
            if tid:
                _RADIO_NOW = str(title)[:80]
                _RADIO_STREAM_URL = f"https://api.str8do.pe/v1/tracks/{tid}/stream"
                return
    except Exception:
        pass


def get_radio_state():
    global _RADIO_PROC
    with _RADIO_LOCK:
        playing = 1 if (_RADIO_PROC is not None and _RADIO_PROC.poll() is None) else 0
        if not playing:
            _RADIO_PROC = None
        now_txt = _RADIO_NOW
    return playing, now_txt


def toggle_radio():
    global _RADIO_PROC
    with _RADIO_LOCK:
        if _RADIO_PROC is not None and _RADIO_PROC.poll() is None:
            _RADIO_PROC.terminate()
            _RADIO_PROC = None
            return True, 0
    _fetch_radio_metadata()
    with _RADIO_LOCK:
        url = _RADIO_STREAM_URL
        if url and shutil.which("mpg123"):
            _RADIO_PROC = subprocess.Popen(
                ["mpg123", "-q", "--loop", "-1", url],
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                start_new_session=True,
            )
            return True, 1
        if url and shutil.which("mpv"):
            _RADIO_PROC = subprocess.Popen(
                ["mpv", "--no-video", "--really-quiet", "--loop=inf", url],
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                start_new_session=True,
            )
            return True, 1
    open_url("https://str8do.pe/radio")
    return True, 0


def get_network_state():
    ip = ""
    online = 0
    rc, out, _ = run_cmd(["ip", "-4", "-o", "addr", "show", "scope", "global"], timeout=1.0)
    if rc == 0:
        for line in out.splitlines():
            m = re.search(r"inet\s+(\d+\.\d+\.\d+\.\d+)", line)
            if m:
                ip = m.group(1)
                online = 1
                break
    return online, ip


def get_mem_info():
    total_kb = 0
    avail_kb = 0
    try:
        with open("/proc/meminfo", "r", encoding="utf-8") as f:
            for line in f:
                if line.startswith("MemTotal:"):
                    total_kb = int(line.split()[1])
                elif line.startswith("MemAvailable:"):
                    avail_kb = int(line.split()[1])
    except OSError:
        return "unknown"
    if total_kb <= 0:
        return "unknown"
    used_mb = max(0, (total_kb - avail_kb) // 1024)
    total_mb = total_kb // 1024
    return f"{used_mb} MB / {total_mb} MB"


def get_wine_version():
    global _WINE_VER_CACHE
    if _WINE_VER_CACHE is not None:
        return _WINE_VER_CACHE
    if shutil.which("wine"):
        rc, out, _ = run_cmd(["wine", "--version"], timeout=5.0)
        if rc == 0 and out.strip():
            _WINE_VER_CACHE = out.strip()
            return _WINE_VER_CACHE
    _WINE_VER_CACHE = "Wine"
    return _WINE_VER_CACHE


def get_system_status():
    online, ip = get_network_state()
    vol, muted = get_audio_state()
    bat_pct, bat_chg = get_battery_state()
    radio_playing, radio_now = get_radio_state()
    if online and not radio_now and (time.time() - _RADIO_LAST_FETCH >= 30.0):
        threading.Thread(target=_fetch_radio_metadata, daemon=True).start()
    return {
        "ok": True,
        "online": online,
        "ip": ip,
        "wifi_ssid": get_active_wifi_ssid() if online else "",
        "volume": vol,
        "muted": muted,
        "battery_pct": bat_pct,
        "battery_charging": bat_chg,
        "radio_playing": radio_playing,
        "radio_now": radio_now,
        "trash_count": trash_count(),
        "is_live": 1 if os.path.isdir("/run/live/medium") else 0,
        "kernel": platform.release(),
        "arch": platform.machine(),
        "wine": get_wine_version(),
        "hostname": socket.gethostname(),
        "mem": get_mem_info(),
    }


def open_url(url):
    if url.lower().startswith("zone:"):
        subprocess.Popen(["/usr/local/bin/satos-zone-launcher", url], start_new_session=True)
        return True
    if not (url.lower().startswith("http://") or url.lower().startswith("https://")):
        return False
    browser = shutil.which("firefox-esr") or shutil.which("firefox") or shutil.which("xdg-open")
    if not browser:
        return False
    subprocess.Popen([browser, url], start_new_session=True)
    return True


def set_resolution(mode):
    if not re.match(r"^\d{3,4}x\d{3,4}$", mode):
        return False
    rc, out, _ = run_cmd(["xrandr", "--current"])
    if rc != 0:
        return False
    output = None
    for line in out.splitlines():
        if " connected" in line:
            output = line.split()[0]
            break
    if not output:
        return False
    rc2, _, _ = run_cmd(["xrandr", "--output", output, "--mode", mode])
    if rc2 == 0:
        set_taskbar_strut("satOS Taskbar", 34)
    return rc2 == 0


def set_monitors(layout):
    if layout not in ("auto", "extend", "mirror"):
        return False
    rc, out, _ = run_cmd(["xrandr", "--current"])
    if rc != 0:
        return False
    outs = [line.split()[0] for line in out.splitlines() if " connected" in line]
    if not outs:
        return False
    if layout == "auto" or len(outs) == 1:
        rc2, _, _ = run_cmd(["xrandr", "--auto"])
        return rc2 == 0
    cmd = ["xrandr", "--output", outs[0], "--auto"]
    for extra in outs[1:]:
        if layout == "extend":
            cmd.extend(["--output", extra, "--auto", "--right-of", outs[0]])
        else:
            cmd.extend(["--output", extra, "--auto", "--same-as", outs[0]])
    rc2, _, _ = run_cmd(cmd)
    if rc2 == 0:
        set_taskbar_strut("satOS Taskbar", 34)
    return rc2 == 0


def handle_request(req, expected_token):
    if not isinstance(req, dict):
        return {"ok": False, "error": "invalid_request"}
    if expected_token and req.get("token") != expected_token:
        return {"ok": False, "error": "unauthorized"}

    cmd = req.get("cmd", "")
    if cmd == "ping":
        return {"ok": True, "pong": True}
    if cmd == "windows":
        return {"ok": True, "items": list_ewmh_windows()}
    if cmd == "apps":
        return {"ok": True, "items": list_desktop_apps()}
    if cmd == "status":
        return get_system_status()
    if cmd == "set_strut":
        return {"ok": set_taskbar_strut(req.get("title", "satOS Taskbar"), int(req.get("bottom", 34)))}

    if cmd == "window_action":
        action = req.get("action", "")
        xid = int(req.get("xid", 0))
        if xid <= 0:
            return {"ok": False, "error": "bad_xid"}
        hx = hex(xid)
        if action == "focus":
            return {"ok": run_cmd(["wmctrl", "-i", "-a", hx])[0] == 0}
        if action == "minimize":
            return {"ok": run_cmd(["xdotool", "windowminimize", str(xid)])[0] == 0}
        if action == "close":
            return {"ok": run_cmd(["wmctrl", "-i", "-c", hx])[0] == 0}
        return {"ok": False, "error": "unknown_action"}

    if cmd == "open_url":
        return {"ok": open_url(str(req.get("url", "")))}

    if cmd == "exec":
        command = str(req.get("command", "")).strip()
        if not command:
            return {"ok": False, "error": "empty_command"}
        if req.get("capture"):
            try:
                res = subprocess.run(
                    ["/bin/bash", "-lc", command],
                    stdout=subprocess.PIPE,
                    stderr=subprocess.STDOUT,
                    text=True,
                    timeout=15,
                    check=False,
                )
                return {"ok": True, "rc": res.returncode, "output": res.stdout[:3200]}
            except Exception as exc:
                return {"ok": False, "error": str(exc)}
        subprocess.Popen(["/bin/bash", "-lc", command], start_new_session=True)
        return {"ok": True}

    if cmd == "volume":
        set_pct = req.get("set")
        ok = adjust_audio(
            delta=int(req.get("delta", 0)),
            toggle_mute=bool(req.get("toggle_mute", False)),
            set_pct=int(set_pct) if set_pct is not None else None,
        )
        vol, muted = get_audio_state()
        return {"ok": ok, "volume": vol, "muted": muted}

    if cmd == "wifi_list":
        return {"ok": True, "items": list_wifi_networks()}
    if cmd == "wifi_connect":
        ok, msg = connect_wifi(str(req.get("ssid", "")), str(req.get("password", "")))
        return {"ok": ok, "error": "" if ok else msg}
    if cmd == "bt_list":
        return {"ok": True, "items": list_bt_devices()}
    if cmd == "bt_connect":
        ok, msg = connect_bt(str(req.get("mac", "")))
        return {"ok": ok, "error": "" if ok else msg}
    if cmd == "radio_toggle":
        ok, playing = toggle_radio()
        return {"ok": ok, "radio_playing": playing}
    if cmd == "resolution":
        return {"ok": set_resolution(str(req.get("mode", "")))}
    if cmd == "monitors":
        return {"ok": set_monitors(str(req.get("layout", "")))}
    if cmd == "trash_move":
        return {"ok": trash_move_desktop_item(str(req.get("name", "")))}
    if cmd == "trash_empty":
        ok = trash_empty()
        if ok:
            play_system_sound("ReactOS_Recycle")
        return {"ok": ok}
    if cmd == "theme_list":
        tm = load_theme_module()
        if not tm:
            return {"ok": False, "items": []}
        cur = tm.get_current_state().get("theme_id", "win7-aero")
        items = [
            {
                "id": t["id"],
                "name": t["name"],
                "family": t.get("era", t.get("family", "")),
                "has_msstyles": 1 if t.get("wine_msstyles", t.get("msstyles", "")) else 0,
                "active": 1 if t["id"] == cur else 0,
            }
            for t in tm.all_themes()
        ]
        return {"ok": True, "items": items}
    if cmd == "theme_get":
        tm = load_theme_module()
        if not tm:
            return {"ok": False}
        st = tm.get_current_state()
        st["ok"] = True
        return st
    if cmd == "theme_apply":
        tm = load_theme_module()
        if not tm:
            return {"ok": False, "message": "satos-theme module unavailable"}
        tid = str(req.get("id", "")).strip()
        wp = req.get("wallpaper", None)
        mode = req.get("mode", None)
        restart = bool(req.get("restart", True))
        ok, msg = tm.apply_theme(tid, wallpaper=wp, mode=mode or None, restart_shell=restart)
        return {"ok": ok, "message": msg}
    if cmd == "wallpaper_list":
        tm = load_theme_module()
        return {"ok": tm is not None, "items": tm.list_wallpapers() if tm else []}
    if cmd == "sound_play":
        return {"ok": play_system_sound(str(req.get("name", "")))}
    if cmd == "disks":
        return {"ok": True, "items": list_install_disks()}
    if cmd == "install_start":
        ok, msg = start_gui_install(
            str(req.get("target", "")),
            str(req.get("hostname", "satos")),
            str(req.get("user", "satos")),
            str(req.get("password", "")),
        )
        return {"ok": ok, "error": "" if ok else msg}
    if cmd == "install_status":
        return get_gui_install_status()
    if cmd == "store_list":
        sm = load_store_module()
        return {"ok": sm is not None, "items": sm.list_catalog() if sm else []}
    if cmd == "store_action":
        sm = load_store_module()
        if not sm:
            return {"ok": False, "message": "satos-store module unavailable"}
        ok, msg = sm.run_action(str(req.get("id", "")), str(req.get("action", "install")))
        return {"ok": ok, "message": msg}
    if cmd == "update_check":
        rc, out, _ = run_cmd(["/usr/local/bin/satos-update", "--check"], timeout=6.0)
        return {"ok": rc == 0, "message": out.strip()[:480]}

    if cmd == "power":
        action = req.get("action", "")
        if action not in ("reboot", "poweroff"):
            return {"ok": False, "error": "invalid_power_action"}
        subprocess.Popen(
            ["/bin/bash", "-c", f"systemctl {action} || sudo -n systemctl {action} || sudo -n {action}"],
            start_new_session=True,
        )
        return {"ok": True}

    return {"ok": False, "error": "unknown_cmd"}


class BridgeServer(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True

    def __init__(self, server_address, token):
        self.expected_token = token
        super().__init__(server_address, BridgeHandler)


class BridgeHandler(socketserver.StreamRequestHandler):
    def handle(self):
        raw = self.rfile.readline(8192)
        if not raw:
            return
        try:
            req = json.loads(raw.decode("utf-8", errors="replace"))
        except json.JSONDecodeError:
            resp = {"ok": False, "error": "bad_json"}
        else:
            resp = handle_request(req, self.server.expected_token)
        payload = (json.dumps(resp, separators=(",", ":")) + "\n").encode("utf-8")
        self.wfile.write(payload)


def write_token_file(path, token):
    if not path:
        return
    try:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
        with os.fdopen(fd, "w", encoding="utf-8") as f:
            f.write(token + "\n")
    except OSError:
        pass


def main():
    ap = argparse.ArgumentParser(description="satOS Linux-Win32 hybrid bridge daemon")
    ap.add_argument("--port", type=int, default=int(os.environ.get("SATOS_BRIDGE_PORT", DEFAULT_PORT)))
    ap.add_argument("--token-file", default="")
    args = ap.parse_args()

    token = os.environ.get("SATOS_BRIDGE_TOKEN") or secrets.token_hex(16)
    xdg_run = os.environ.get("XDG_RUNTIME_DIR", "")
    if args.token_file:
        write_token_file(args.token_file, token)
    if xdg_run:
        write_token_file(os.path.join(xdg_run, "satos-bridge.token"), token)
    write_token_file("/tmp/satos-bridge.token", token)

    server = BridgeServer(("127.0.0.1", args.port), token)
    print(f"satos-bridge listening on 127.0.0.1:{args.port}", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
