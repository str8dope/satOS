#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <string.h>

#include "bridge_client.h"
#include "satos_brand.h"
#include "satos_theme.h"

#define IDC_THEME_CLASSIC  201
#define IDC_THEME_CRIMSON  202
#define IDC_RES_1024       210
#define IDC_RES_1280       211
#define IDC_RES_1440       212
#define IDC_RES_1920       213
#define IDC_MON_AUTO       214
#define IDC_MON_EXTEND     215
#define IDC_MON_MIRROR     216
#define IDC_VOL_DOWN       220
#define IDC_VOL_MUTE       221
#define IDC_VOL_UP         222
#define IDC_ECO_SATDO      230
#define IDC_ECO_RADIO      231
#define IDC_ECO_TV         232
#define IDC_ECO_ZONE       233
#define IDC_RADIO_TOGGLE   234
#define IDC_WIFI_SCAN      241
#define IDC_WIFI_LIST      242
#define IDC_WIFI_PASS      243
#define IDC_WIFI_CONNECT   244
#define IDC_BT_SCAN        245
#define IDC_UPDATE_CHECK   246
#define IDC_OPEN_STORE     247
#define IDC_INSTALL_DISK   248
#define IDC_CLOSE_BTN      250

#define MAX_WIFI_NETS 24
#define MAX_BT_DEVS   16

static SatosSysStatus g_st;
static SatosWifiEntry g_wifis[MAX_WIFI_NETS];
static int g_wifi_count = 0;
static HFONT g_font_ui = NULL;
static HFONT g_font_bold = NULL;
static HWND g_lbl_status = NULL;
static HWND g_lb_wifi = NULL;
static HWND g_ed_pass = NULL;

static void refresh_status_label(void) {
    char buf[300];
    bridge_get_status(&g_st);
    _snprintf(buf, sizeof(buf) - 1,
        "Net: %s (%s%s%s) | Audio: %s %d%% | Radio: %s | %s",
        g_st.online ? "Online" : "Offline",
        g_st.ip[0] ? g_st.ip : "none",
        g_st.wifi_ssid[0] ? " / " : "",
        g_st.wifi_ssid,
        g_st.muted ? "Muted" : "On",
        g_st.volume,
        g_st.radio_playing ? "Playing" : "Idle",
        g_st.arch[0] ? g_st.arch : "x86");
    buf[sizeof(buf) - 1] = '\0';
    if (g_lbl_status) SetWindowTextA(g_lbl_status, buf);
}

static void scan_wifi_networks(void) {
    int i;
    SendMessageA(g_lb_wifi, LB_RESETCONTENT, 0, 0);
    g_wifi_count = bridge_wifi_list(g_wifis, MAX_WIFI_NETS);
    if (g_wifi_count <= 0) {
        SendMessageA(g_lb_wifi, LB_ADDSTRING, 0, (LPARAM)"(No Wi-Fi adapter or networks detected - wired/VM Ethernet active)");
        return;
    }
    for (i = 0; i < g_wifi_count; i++) {
        char line[160];
        _snprintf(line, sizeof(line) - 1, "%s%s  (%d%%, %s)",
                  g_wifis[i].active ? "* " : "  ",
                  g_wifis[i].ssid,
                  g_wifis[i].signal,
                  g_wifis[i].security[0] ? g_wifis[i].security : "OPEN");
        line[sizeof(line) - 1] = '\0';
        SendMessageA(g_lb_wifi, LB_ADDSTRING, 0, (LPARAM)line);
    }
}

static HWND add_btn(HWND parent, const char *txt, int x, int y, int w, int h, int id) {
    HWND b = CreateWindowA("BUTTON", txt, WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                           x, y, w, h, parent, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageA(b, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
    return b;
}

static void add_group(HWND parent, const char *txt, int x, int y, int w, int h) {
    HWND g = CreateWindowA("BUTTON", txt, WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                           x, y, w, h, parent, NULL, NULL, NULL);
    SendMessageA(g, WM_SETFONT, (WPARAM)g_font_bold, TRUE);
}

static LRESULT CALLBACK ctrl_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        HWND lbl;
        g_font_ui = CreateFontA(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");
        g_font_bold = CreateFontA(-12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                  ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");

        add_group(hwnd, "Appearance / Desktop Theme", 14, 10, 480, 52);
        add_btn(hwnd, "satOS Classic (Teal)", 26, 28, 220, 26, IDC_THEME_CLASSIC);
        add_btn(hwnd, "sat.do Crimson (Dark)", 256, 28, 226, 26, IDC_THEME_CRIMSON);

        add_group(hwnd, "Display Resolution && Multi-Monitor (xrandr)", 14, 68, 480, 82);
        add_btn(hwnd, "1024x768",  26, 86, 106, 24, IDC_RES_1024);
        add_btn(hwnd, "1280x720", 140, 86, 106, 24, IDC_RES_1280);
        add_btn(hwnd, "1440x900", 254, 86, 106, 24, IDC_RES_1440);
        add_btn(hwnd, "1920x1080",368, 86, 114, 24, IDC_RES_1920);
        add_btn(hwnd, "Monitors: Auto",   26, 116, 146, 24, IDC_MON_AUTO);
        add_btn(hwnd, "Monitors: Extend",180, 116, 146, 24, IDC_MON_EXTEND);
        add_btn(hwnd, "Monitors: Mirror",334, 116, 148, 24, IDC_MON_MIRROR);

        add_group(hwnd, "Audio Mixer && str8do.pe Radio", 14, 156, 480, 52);
        add_btn(hwnd, "Vol -10%",    26, 174, 96, 26, IDC_VOL_DOWN);
        add_btn(hwnd, "Mute",       128, 174, 82, 26, IDC_VOL_MUTE);
        add_btn(hwnd, "Vol +10%",   216, 174, 96, 26, IDC_VOL_UP);
        add_btn(hwnd, "Play/Pause Radio", 320, 174, 162, 26, IDC_RADIO_TOGGLE);

        add_group(hwnd, "Wi-Fi && Bluetooth (NetworkManager / BlueZ)", 14, 214, 480, 120);
        g_lb_wifi = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
            26, 232, 456, 60, hwnd, (HMENU)IDC_WIFI_LIST, NULL, NULL);
        SendMessageA(g_lb_wifi, WM_SETFONT, (WPARAM)g_font_ui, TRUE);

        lbl = CreateWindowA("STATIC", "Key:", WS_CHILD | WS_VISIBLE, 26, 302, 34, 20, hwnd, NULL, NULL, NULL);
        SendMessageA(lbl, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
        g_ed_pass = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL,
            62, 298, 154, 24, hwnd, (HMENU)IDC_WIFI_PASS, NULL, NULL);
        SendMessageA(g_ed_pass, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
        add_btn(hwnd, "Scan Wi-Fi", 222, 298, 80, 24, IDC_WIFI_SCAN);
        add_btn(hwnd, "Connect",    308, 298, 76, 24, IDC_WIFI_CONNECT);
        add_btn(hwnd, "Bluetooth",  390, 298, 92, 24, IDC_BT_SCAN);

        add_group(hwnd, "sat.do / str8do.pe / Software && Updates", 14, 340, 480, 52);
        add_btn(hwnd, "sat.do",          26, 358, 72, 26, IDC_ECO_SATDO);
        add_btn(hwnd, "Radio/TV",       104, 358, 80, 26, IDC_ECO_RADIO);
        add_btn(hwnd, "Gaming Zone",    190, 358, 94, 26, IDC_ECO_ZONE);
        add_btn(hwnd, "Software",       290, 358, 86, 26, IDC_OPEN_STORE);
        add_btn(hwnd, "Updates",        382, 358, 100, 26, IDC_UPDATE_CHECK);

        g_lbl_status = CreateWindowA("STATIC", "Querying satos-bridge...",
            WS_CHILD | WS_VISIBLE | SS_SUNKEN, 14, 398, 480, 22, hwnd, NULL, NULL, NULL);
        SendMessageA(g_lbl_status, WM_SETFONT, (WPARAM)g_font_ui, TRUE);

        add_btn(hwnd, "Install satOS to Hard Drive...", 14, 428, 224, 26, IDC_INSTALL_DISK);
        add_btn(hwnd, "Close", 410, 428, 84, 26, IDC_CLOSE_BTN);

        refresh_status_label();
        scan_wifi_networks();
        return 0;
    }

    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_THEME_CLASSIC: satos_save_theme_name("classic"); return 0;
        case IDC_THEME_CRIMSON: satos_save_theme_name("crimson"); return 0;
        case IDC_RES_1024: bridge_set_resolution("1024x768"); return 0;
        case IDC_RES_1280: bridge_set_resolution("1280x720"); return 0;
        case IDC_RES_1440: bridge_set_resolution("1440x900"); return 0;
        case IDC_RES_1920: bridge_set_resolution("1920x1080"); return 0;
        case IDC_MON_AUTO:   bridge_set_monitors("auto"); return 0;
        case IDC_MON_EXTEND: bridge_set_monitors("extend"); return 0;
        case IDC_MON_MIRROR: bridge_set_monitors("mirror"); return 0;
        case IDC_VOL_DOWN: bridge_set_volume(-10, 0); refresh_status_label(); return 0;
        case IDC_VOL_MUTE: bridge_set_volume(0, 1); refresh_status_label(); return 0;
        case IDC_VOL_UP:   bridge_set_volume(10, 0); refresh_status_label(); return 0;
        case IDC_RADIO_TOGGLE: bridge_radio_toggle(); refresh_status_label(); return 0;
        case IDC_WIFI_SCAN: scan_wifi_networks(); refresh_status_label(); return 0;
        case IDC_WIFI_CONNECT: {
            int sel = (int)SendMessageA(g_lb_wifi, LB_GETCURSEL, 0, 0);
            char pw[128] = "", err[160] = "";
            if (sel < 0 || sel >= g_wifi_count) {
                MessageBoxA(hwnd, "Select a Wi-Fi network first.", "satOS Wi-Fi", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            GetWindowTextA(g_ed_pass, pw, sizeof(pw));
            if (bridge_wifi_connect(g_wifis[sel].ssid, pw, err, sizeof(err))) {
                MessageBoxA(hwnd, "Connected to Wi-Fi network.", "satOS Wi-Fi", MB_OK | MB_ICONINFORMATION);
                scan_wifi_networks();
                refresh_status_label();
            } else {
                MessageBoxA(hwnd, err[0] ? err : "Failed to connect.", "satOS Wi-Fi", MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case IDC_BT_SCAN: {
            SatosBtEntry devs[MAX_BT_DEVS];
            int n = bridge_bt_list(devs, MAX_BT_DEVS);
            char msg[1024] = "";
            int i;
            if (n <= 0) {
                MessageBoxA(hwnd, "No Bluetooth adapter or paired devices detected.", "satOS Bluetooth", MB_OK | MB_ICONINFORMATION);
            } else {
                for (i = 0; i < n; i++) {
                    char line[128];
                    _snprintf(line, sizeof(line) - 1, "%s  (%s)%s\r\n",
                              devs[i].name, devs[i].mac, devs[i].connected ? " [Connected]" : "");
                    line[sizeof(line) - 1] = '\0';
                    strncat(msg, line, sizeof(msg) - strlen(msg) - 1);
                }
                MessageBoxA(hwnd, msg, "satOS Bluetooth Devices", MB_OK | MB_ICONINFORMATION);
            }
            return 0;
        }
        case IDC_UPDATE_CHECK: {
            char umsg[512] = "";
            bridge_update_check(umsg, sizeof(umsg));
            MessageBoxA(hwnd, umsg[0] ? umsg : "satOS 0.3.0 (Horizon) is up to date.", "satOS Updates", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        case IDC_OPEN_STORE:
            ShellExecuteA(NULL, "open", "C:\\satOS\\satos-store.exe", NULL, NULL, SW_SHOWNORMAL);
            return 0;
        case IDC_ECO_SATDO: bridge_open_url("https://sat.do/"); return 0;
        case IDC_ECO_RADIO: bridge_open_url("https://str8do.pe/radio"); return 0;
        case IDC_ECO_TV:    bridge_open_url("https://str8do.pe/tv"); return 0;
        case IDC_ECO_ZONE:  bridge_exec("/usr/local/bin/satos-zone-launcher"); return 0;
        case IDC_INSTALL_DISK:
            ShellExecuteA(NULL, "open", "C:\\satOS\\satos-setup.exe", NULL, NULL, SW_SHOWNORMAL);
            return 0;
        case IDC_CLOSE_BTN:
            DestroyWindow(hwnd);
            return 0;
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    WNDCLASSA wc;
    HWND hwnd;
    MSG msg;

    (void)hPrev; (void)lpCmd; (void)nShow;
    bridge_init();
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = ctrl_wnd_proc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "SATOS_CTRL_PANEL";
    RegisterClassA(&wc);

    hwnd = CreateWindowA("SATOS_CTRL_PANEL", "satOS Control Panel",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE,
        170, 68, 514, 496, NULL, NULL, hInst, NULL);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    bridge_cleanup();
    return 0;
}
