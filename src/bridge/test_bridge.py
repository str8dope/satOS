#!/usr/bin/env python3
"""Unit and loopback protocol tests for satos-bridge.py (v0.3)."""

import importlib.util
import json
import os
import socket
import tempfile
import threading
import unittest


def load_bridge_module():
    here = os.path.dirname(os.path.abspath(__file__))
    path = os.path.join(here, "satos-bridge.py")
    spec = importlib.util.spec_from_file_location("satos_bridge", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class SatosBridgeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.mod = load_bridge_module()

    def test_desktop_file_parsing(self):
        with tempfile.TemporaryDirectory() as td:
            good = os.path.join(td, "firefox.desktop")
            with open(good, "w", encoding="utf-8") as f:
                f.write("[Desktop Entry]\nType=Application\nName=Firefox ESR\nExec=firefox-esr %u\n")
            hidden = os.path.join(td, "hidden.desktop")
            with open(hidden, "w", encoding="utf-8") as f:
                f.write("[Desktop Entry]\nType=Application\nName=Hidden\nExec=true\nNoDisplay=true\n")
            wine_dup = os.path.join(td, "wine.desktop")
            with open(wine_dup, "w", encoding="utf-8") as f:
                f.write("[Desktop Entry]\nType=Application\nName=Wine Browser\nExec=wine iexplore\n")

            apps = self.mod.list_desktop_apps(search_dirs=[td])
            self.assertEqual(len(apps), 1)
            self.assertEqual(apps[0]["name"], "Firefox ESR")
            self.assertEqual(apps[0]["exec"], "firefox-esr")

    def test_nmcli_wifi_parser(self):
        sample = (
            "no:GuestNet:42:WPA2\n"
            "yes:sat\\:do-5G:91:WPA2 WPA3\n"
            "no::77:WPA2\n"
            "no:GuestNet:35:WPA2\n"
        )
        nets = self.mod.parse_nmcli_wifi(sample)
        self.assertEqual(len(nets), 2)
        self.assertEqual(nets[0]["ssid"], "sat:do-5G")
        self.assertEqual(nets[0]["active"], 1)

    def test_battery_state_parsing(self):
        with tempfile.TemporaryDirectory() as td:
            self.assertEqual(self.mod.get_battery_state(td), (-1, 0))
            bat = os.path.join(td, "BAT0")
            os.makedirs(bat)
            with open(os.path.join(bat, "capacity"), "w", encoding="utf-8") as f:
                f.write("84\n")
            with open(os.path.join(bat, "status"), "w", encoding="utf-8") as f:
                f.write("Charging\n")
            self.assertEqual(self.mod.get_battery_state(td), (84, 1))

    def test_lsblk_disk_parser(self):
        raw = json.dumps(
            {
                "blockdevices": [
                    {"name": "loop0", "size": "1.2G", "model": None, "type": "loop"},
                    {"name": "sr0", "size": "1.7G", "model": "QEMU DVD", "type": "rom"},
                    {"name": "fd0", "size": "4K", "model": None, "type": "disk"},
                    {"name": "vda", "size": "12G", "model": "VirtIO Disk", "type": "disk"},
                    {"name": "nvme0n1", "size": "512G", "model": "Samsung SSD", "type": "disk"},
                ]
            }
        )
        disks = self.mod.parse_lsblk_disks(raw)
        self.assertEqual([d["device"] for d in disks], ["/dev/vda", "/dev/nvme0n1"])

    def test_trash_move_count_and_empty(self):
        with tempfile.TemporaryDirectory() as td:
            desk = os.path.join(td, "Desktop")
            os.makedirs(desk)
            sample = os.path.join(desk, "hello.txt")
            with open(sample, "w", encoding="utf-8") as f:
                f.write("hi")
            self.assertEqual(self.mod.trash_count(td), 0)
            self.assertFalse(self.mod.trash_move_desktop_item("../escape", td))
            self.assertTrue(self.mod.trash_move_desktop_item("hello.txt", td))
            self.assertFalse(os.path.exists(sample))
            self.assertEqual(self.mod.trash_count(td), 1)
            self.assertTrue(self.mod.trash_empty(td))
            self.assertEqual(self.mod.trash_count(td), 0)

    def test_store_catalog_loads(self):
        resp = self.mod.handle_request({"token": "t", "cmd": "store_list"}, "t")
        self.assertTrue(resp["ok"])
        ids = [x["id"] for x in resp["items"]]
        self.assertIn("zone", ids)
        self.assertIn("dosbox", ids)

    def test_windows_themes_and_reg_generation(self):
        resp = self.mod.handle_request({"token": "t", "cmd": "theme_list"}, "t")
        self.assertTrue(resp["ok"])
        ids = [x["id"] for x in resp["items"]]
        for expected in ("win98", "win95", "win2000", "xp-lunar", "lautus", "mizu", "modern-light", "modern-dark", "high-contrast"):
            self.assertIn(expected, ids)
        tm = self.mod.load_theme_module()
        lunar = tm.get_theme_by_id("xp-lunar")
        reg_lunar = tm.build_wine_reg(lunar, "", "solid")
        self.assertIn('"ThemeActive"="1"', reg_lunar)
        self.assertIn("lunar.msstyles", reg_lunar)
        self.assertIn('"Decorated"="Y"', reg_lunar)
        w98 = tm.get_theme_by_id("win98")
        reg_w98 = tm.build_wine_reg(w98, "C:\\windows\\Web\\Wallpaper\\Bubbles.bmp", "tile")
        self.assertIn('"ThemeActive"="0"', reg_w98)
        self.assertIn('"TileWallpaper"="1"', reg_w98)

    def test_wallpaper_list_discovers_bmps(self):
        tm = self.mod.load_theme_module()
        with tempfile.TemporaryDirectory() as td:
            wp_dir = os.path.join(td, "drive_c", "windows", "Web", "Wallpaper")
            os.makedirs(wp_dir)
            with open(os.path.join(wp_dir, "Bubbles.bmp"), "wb") as f:
                f.write(b"BM" + b"\x00" * 128)
            wps = tm.list_wallpapers(prefix=td)
            names = [w["id"] for w in wps]
            self.assertIn("", names)
            self.assertIn("Bubbles.bmp", names)

    def test_auth_and_ping_over_loopback(self):
        token = "testtoken12345678"
        srv = self.mod.BridgeServer(("127.0.0.1", 0), token)
        port = srv.server_address[1]
        t = threading.Thread(target=srv.serve_forever, daemon=True)
        t.start()
        try:
            with socket.create_connection(("127.0.0.1", port), timeout=2) as s:
                s.sendall(b'{"token":"wrong","cmd":"ping"}\n')
                resp = json.loads(s.recv(4096).decode("utf-8"))
                self.assertFalse(resp["ok"])
                self.assertEqual(resp["error"], "unauthorized")

            with socket.create_connection(("127.0.0.1", port), timeout=2) as s:
                s.sendall(json.dumps({"token": token, "cmd": "status"}).encode("utf-8") + b"\n")
                resp = json.loads(s.recv(4096).decode("utf-8"))
                self.assertTrue(resp["ok"])
                self.assertIn("trash_count", resp)
        finally:
            srv.shutdown()
            srv.server_close()

    def test_validation_rejects_bad_inputs(self):
        self.assertFalse(self.mod.handle_request({"token": "t", "cmd": "power", "action": "rm -rf"}, "t")["ok"])
        self.assertFalse(self.mod.handle_request({"token": "t", "cmd": "resolution", "mode": "bad;cmd"}, "t")["ok"])
        self.assertFalse(self.mod.handle_request({"token": "t", "cmd": "monitors", "layout": "evil"}, "t")["ok"])
        self.assertFalse(
            self.mod.handle_request(
                {"token": "t", "cmd": "install_start", "target": "/dev/vda;id", "hostname": "a", "user": "u", "password": "p"},
                "t",
            )["ok"]
        )


if __name__ == "__main__":
    unittest.main()
