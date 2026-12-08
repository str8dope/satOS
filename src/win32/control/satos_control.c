/*
 * satos_control.c - Authentic Windows Themes, Display Properties & Control Panel for satOS 0.4
 */

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <stdio.h>
#include <string.h>

#include "bridge_client.h"
#include "satos_brand.h"
#include "satos_theme.h"

#define IDC_CMB_THEME    101
#define IDC_CMB_WALL     102
#define IDC_BTN_APPLY    103
#define IDC_RES_1024     110
#define IDC_RES_1280     111
#define IDC_RES_1440     112
#define IDC_RES_1920     113
#define IDC_MON_AUTO     114
#define IDC_MON_EXTEND   115
#define IDC_MON_MIRROR   116
#define IDC_VOL_DOWN     120
#define IDC_VOL_MUTE     121
#define IDC_VOL_UP       122
#define IDC_RADIO_TOG    123
#define IDC_WIFI_LIST    130
#define IDC_WIFI_PASS    131
#define IDC_WIFI_SCAN    132
#define IDC_WIFI_CONN    133
#define IDC_BT_SCAN      134
#define IDC_ECO_SAT      140
#define IDC_ECO_STR8     141
#define IDC_ECO_ZONE     142
#define IDC_BTN_STORE    143
#define IDC_BTN_UPDATE   144
#define IDC_BTN_INSTALL  150
#define IDC_BTN_CLOSE    151
#define IDC_LBL_STATUS   160

static HFONT g_font = NULL;
static HFONT g_font_b = NULL;
static HWND g_cmb_theme = NULL;
static HWND g_cmb_wall = NULL;
static HWND g_lbl_status = NULL;
static HWND g_wifi_list = NULL;
static HWND g_wifi_pass = NULL;

static SatosThemeEntry g_themes[32];
static int g_theme_count = 0;
static SatosWallpaperEntry g_walls[48];
static int g_wall_count = 0;
static SatosWifiEntry g_wifis[24];
static int g_wifi_count = 0;
static SatosBtEntry g_bts[16];
static int g_bt_count = 0;

static void refresh_status(void) {
    SatosSysStatus st;
    char buf[320];
    if (!bridge_get_status(&st)) {
        SetWindowTextA(g_lbl_status, "Bridge: offline");
        return;
    }
    _snprintf(buf, sizeof(buf) - 1,
        "Net: %s (%s) | Audio: %s %d%% | Radio: %s | %s",
        st.online ? "Online" : "Offline",
        st.wifi_ssid[0] ? st.wifi_ssid : (st.ip[0] ? st.ip : "no link"),
        st.muted ? "Muted" : "On",
        st.volume,
        st.radio_playing ? "Playing" : "Idle",
        st.arch[0] ? st.arch : "x86");
    buf[sizeof(buf) - 1] = '\0';
    SetWindowTextA(g_lbl_status, buf);
}

static void refresh_themes_and_wallpapers(void) {
    int i, active_idx = 0, wp_idx = 0;
    SatosTheme cur;
    satos_load_theme(&cur);

    SendMessageA(g_cmb_theme, CB_RESETCONTENT, 0, 0);
    g_theme_count = bridge_theme_list(g_themes, 32);
    for (i = 0; i < g_theme_count; i++) {
        char label[128];
        _snprintf(label, sizeof(label) - 1, "%s%s",
                  g_themes[i].name,
                  g_themes[i].has_msstyles ? " [.msstyles]" : "");
        label[sizeof(label) - 1] = '\0';
        SendMessageA(g_cmb_theme, CB_ADDSTRING, 0, (LPARAM)label);
        if (g_themes[i].active || _stricmp(g_themes[i].id, cur.id) == 0) active_idx = i;
    }
    if (g_theme_count > 0) SendMessageA(g_cmb_theme, CB_SETCURSEL, (WPARAM)active_idx, 0);

    SendMessageA(g_cmb_wall, CB_RESETCONTENT, 0, 0);
    g_wall_count = bridge_wallpaper_list(g_walls, 48);
    for (i = 0; i < g_wall_count; i++) {
        SendMessageA(g_cmb_wall, CB_ADDSTRING, 0, (LPARAM)g_walls[i].name);
        if (cur.wallpaper[0] && _stricmp(g_walls[i].win_path, cur.wallpaper) == 0) wp_idx = i;
    }
    if (g_wall_count > 0) SendMessageA(g_cmb_wall, CB_SETCURSEL, (WPARAM)wp_idx, 0);
}

static void refresh_wifi_list(void) {
    int i;
    SendMessageA(g_wifi_list, LB_RESETCONTENT, 0, 0);
    g_wifi_count = bridge_wifi_list(g_wifis, 24);
    if (g_wifi_count == 0) {
        SendMessageA(g_wifi_list, LB_ADDSTRING, 0, (LPARAM)"(No Wi-Fi adapter or networks detected - wired/VM Ethernet active)");
        return;
    }
    for (i = 0; i < g_wifi_count; i++) {
        char line[140];
        _snprintf(line, sizeof(line) - 1, "%s%s  (%d%% %s)",
            g_wifis[i].active ? "* " : "  ",
            g_wifis[i].ssid, g_wifis[i].signal,
            g_wifis[i].security[0] ? g_wifis[i].security : "Open");
        line[sizeof(line) - 1] = '\0';
        SendMessageA(g_wifi_list, LB_ADDSTRING, 0, (LPARAM)line);
    }
}

static HWND add_ctrl(HWND parent, const char *cls, const char *txt, DWORD style, DWORD ex, int x, int y, int w, int h, int id, int bold) {
    HWND c = CreateWindowExA(ex, cls, txt, WS_CHILD | WS_VISIBLE | style, x, y, w, h, parent, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)(bold ? g_font_b : g_font), TRUE);
    return c;
}

static LRESULT CALLBACK ctrl_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        g_font = satos_create_ui_font(-11, FW_NORMAL);
        g_font_b = satos_create_ui_font(-11, FW_BOLD);

        /* 1. Windows Themes (.msstyles / Classic) & Wallpapers */
        add_ctrl(hwnd, "BUTTON", "Windows Theme && Desktop Background", BS_GROUPBOX, 0, 12, 10, 492, 92, 0, 1);
        add_ctrl(hwnd, "STATIC", "Theme:", 0, 0, 24, 34, 62, 18, 0, 0);
        g_cmb_theme = add_ctrl(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 0, 90, 30, 300, 260, IDC_CMB_THEME, 0);
        add_ctrl(hwnd, "BUTTON", "Apply Theme", WS_TABSTOP | BS_DEFPUSHBUTTON, 0, 398, 29, 94, 24, IDC_BTN_APPLY, 1);

        add_ctrl(hwnd, "STATIC", "Wallpaper:", 0, 0, 24, 66, 62, 18, 0, 0);
        g_cmb_wall = add_ctrl(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 0, 90, 62, 300, 260, IDC_CMB_WALL, 0);
        add_ctrl(hwnd, "STATIC", "(Original assets)", 0, 0, 398, 66, 98, 18, 0, 0);

        /* 2. Display Resolution & Multi-Monitor */
        add_ctrl(hwnd, "BUTTON", "Display Resolution && Multi-Monitor (xrandr)", BS_GROUPBOX, 0, 12, 110, 492, 82, 0, 1);
        add_ctrl(hwnd, "BUTTON", "1024x768", WS_TABSTOP, 0, 24, 130, 110, 24, IDC_RES_1024, 0);
        add_ctrl(hwnd, "BUTTON", "1280x720", WS_TABSTOP, 0, 142, 130, 110, 24, IDC_RES_1280, 0);
        add_ctrl(hwnd, "BUTTON", "1440x900", WS_TABSTOP, 0, 260, 130, 110, 24, IDC_RES_1440, 0);
        add_ctrl(hwnd, "BUTTON", "1920x1080", WS_TABSTOP, 0, 378, 130, 114, 24, IDC_RES_1920, 0);
        add_ctrl(hwnd, "BUTTON", "Monitors: Auto", WS_TABSTOP, 0, 24, 160, 148, 24, IDC_MON_AUTO, 0);
        add_ctrl(hwnd, "BUTTON", "Monitors: Extend", WS_TABSTOP, 0, 182, 160, 148, 24, IDC_MON_EXTEND, 0);
        add_ctrl(hwnd, "BUTTON", "Monitors: Mirror", WS_TABSTOP, 0, 340, 160, 152, 24, IDC_MON_MIRROR, 0);

        /* 3. Audio & Radio */
        add_ctrl(hwnd, "BUTTON", "Audio Mixer && str8do.pe Radio", BS_GROUPBOX, 0, 12, 198, 492, 54, 0, 1);
        add_ctrl(hwnd, "BUTTON", "Vol -10%", WS_TABSTOP, 0, 24, 218, 96, 24, IDC_VOL_DOWN, 0);
        add_ctrl(hwnd, "BUTTON", "Mute", WS_TABSTOP, 0, 128, 218, 86, 24, IDC_VOL_MUTE, 0);
        add_ctrl(hwnd, "BUTTON", "Vol +10%", WS_TABSTOP, 0, 222, 218, 96, 24, IDC_VOL_UP, 0);
        add_ctrl(hwnd, "BUTTON", "Play/Pause Radio", WS_TABSTOP, 0, 326, 218, 166, 24, IDC_RADIO_TOG, 0);

        /* 4. Wi-Fi & Bluetooth */
        add_ctrl(hwnd, "BUTTON", "Wi-Fi && Bluetooth (NetworkManager / BlueZ)", BS_GROUPBOX, 0, 12, 258, 492, 112, 0, 1);
        g_wifi_list = add_ctrl(hwnd, "LISTBOX", "", LBS_NOTIFY | WS_VSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, 24, 276, 468, 56, IDC_WIFI_LIST, 0);
        add_ctrl(hwnd, "STATIC", "Key:", 0, 0, 24, 340, 32, 18, 0, 0);
        g_wifi_pass = add_ctrl(hwnd, "EDIT", "", ES_PASSWORD | ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, 58, 338, 152, 22, IDC_WIFI_PASS, 0);
        add_ctrl(hwnd, "BUTTON", "Scan Wi-Fi", WS_TABSTOP, 0, 218, 337, 86, 24, IDC_WIFI_SCAN, 0);
        add_ctrl(hwnd, "BUTTON", "Connect", WS_TABSTOP, 0, 310, 337, 82, 24, IDC_WIFI_CONN, 0);
        add_ctrl(hwnd, "BUTTON", "Bluetooth", WS_TABSTOP, 0, 398, 337, 94, 24, IDC_BT_SCAN, 0);

        /* 5. Ecosystem, Software Center & Updates */
        add_ctrl(hwnd, "BUTTON", "sat.do / str8do.pe / Software && Updates", BS_GROUPBOX, 0, 12, 376, 492, 54, 0, 1);
        add_ctrl(hwnd, "BUTTON", "sat.do", WS_TABSTOP, 0, 24, 396, 80, 24, IDC_ECO_SAT, 0);
        add_ctrl(hwnd, "BUTTON", "Radio/TV", WS_TABSTOP, 0, 110, 396, 80, 24, IDC_ECO_STR8, 0);
        add_ctrl(hwnd, "BUTTON", "Gaming Zone", WS_TABSTOP, 0, 196, 396, 100, 24, IDC_ECO_ZONE, 0);
        add_ctrl(hwnd, "BUTTON", "Software", WS_TABSTOP, 0, 302, 396, 88, 24, IDC_BTN_STORE, 0);
        add_ctrl(hwnd, "BUTTON", "Updates", WS_TABSTOP, 0, 396, 396, 96, 24, IDC_BTN_UPDATE, 0);

        /* Status & bottom actions */
        g_lbl_status = add_ctrl(hwnd, "STATIC", "Loading status...", SS_SUNKEN, 0, 12, 438, 492, 22, IDC_LBL_STATUS, 0);
        add_ctrl(hwnd, "BUTTON", "Install satOS to Hard Drive...", WS_TABSTOP, 0, 12, 468, 224, 26, IDC_BTN_INSTALL, 0);
        add_ctrl(hwnd, "BUTTON", "Close", WS_TABSTOP, 0, 412, 468, 92, 26, IDC_BTN_CLOSE, 0);

        refresh_themes_and_wallpapers();
        refresh_status();
        refresh_wifi_list();
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_BTN_APPLY: {
            int ti = (int)SendMessageA(g_cmb_theme, CB_GETCURSEL, 0, 0);
            int wi = (int)SendMessageA(g_cmb_wall, CB_GETCURSEL, 0, 0);
            const char *tid = (ti >= 0 && ti < g_theme_count) ? g_themes[ti].id : "win98";
            const char *wpath = (wi >= 0 && wi < g_wall_count) ? g_walls[wi].win_path : "";
            const char *wmode = (wi >= 0 && wi < g_wall_count) ? g_walls[wi].mode : "solid";
            char msg_buf[256] = "";
            SetWindowTextA(g_lbl_status, "Applying Windows theme (Wine .msstyles + Openbox + GTK + Desktop)...");
            UpdateWindow(g_lbl_status);
            if (bridge_theme_apply(tid, wpath, wmode, msg_buf, sizeof(msg_buf))) {
                SetWindowTextA(g_lbl_status, msg_buf[0] ? msg_buf : "Windows theme applied.");
            } else {
                MessageBoxA(hwnd, msg_buf[0] ? msg_buf : "Failed to apply theme.", "Windows Themes", MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case IDC_RES_1024: bridge_set_resolution("1024x768"); return 0;
        case IDC_RES_1280: bridge_set_resolution("1280x720"); return 0;
        case IDC_RES_1440: bridge_set_resolution("1440x900"); return 0;
        case IDC_RES_1920: bridge_set_resolution("1920x1080"); return 0;
        case IDC_MON_AUTO:   bridge_set_monitors("auto");   refresh_status(); return 0;
        case IDC_MON_EXTEND: bridge_set_monitors("extend"); refresh_status(); return 0;
        case IDC_MON_MIRROR: bridge_set_monitors("mirror"); refresh_status(); return 0;
        case IDC_VOL_DOWN: bridge_set_volume(-10, 0); refresh_status(); return 0;
        case IDC_VOL_MUTE: bridge_set_volume(0, 1);   refresh_status(); return 0;
        case IDC_VOL_UP:   bridge_set_volume(10, 0);  refresh_status(); return 0;
        case IDC_RADIO_TOG: bridge_radio_toggle();    refresh_status(); return 0;
        case IDC_WIFI_SCAN: refresh_wifi_list();      refresh_status(); return 0;
        case IDC_WIFI_CONN: {
            int sel = (int)SendMessageA(g_wifi_list, LB_GETCURSEL, 0, 0);
            char pass[128] = "", err[160] = "";
            if (sel < 0 || sel >= g_wifi_count) {
                MessageBoxA(hwnd, "Select a Wi-Fi network from the list first.", "Wi-Fi", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            GetWindowTextA(g_wifi_pass, pass, sizeof(pass));
            if (bridge_wifi_connect(g_wifis[sel].ssid, pass, err, sizeof(err))) {
                MessageBoxA(hwnd, "Connected to Wi-Fi network.", "Wi-Fi", MB_OK | MB_ICONINFORMATION);
                refresh_status();
                refresh_wifi_list();
            } else {
                MessageBoxA(hwnd, err[0] ? err : "Failed to connect to Wi-Fi network.", "Wi-Fi Error", MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case IDC_BT_SCAN: {
            char msg_buf[1024] = "";
            int i;
            g_bt_count = bridge_bt_list(g_bts, 16);
            if (g_bt_count == 0) {
                MessageBoxA(hwnd, "No paired Bluetooth devices found (BlueZ ready on bare metal).", "Bluetooth", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            for (i = 0; i < g_bt_count; i++) {
                char line[128];
                _snprintf(line, sizeof(line) - 1, "%s [%s] %s\r\n", g_bts[i].name, g_bts[i].mac, g_bts[i].connected ? "(Connected)" : "");
                line[sizeof(line) - 1] = '\0';
                strncat(msg_buf, line, sizeof(msg_buf) - strlen(msg_buf) - 1);
            }
            MessageBoxA(hwnd, msg_buf, "Bluetooth Devices (BlueZ)", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        case IDC_ECO_SAT:  bridge_open_url("https://sat.do/"); return 0;
        case IDC_ECO_STR8: bridge_open_url("https://str8do.pe/radio"); return 0;
        case IDC_ECO_ZONE: bridge_exec("/usr/local/bin/satos-zone-launcher"); return 0;
        case IDC_BTN_STORE:
            ShellExecuteA(NULL, "open", "C:\\satOS\\satos-store.exe", NULL, NULL, SW_SHOWNORMAL);
            return 0;
        case IDC_BTN_UPDATE: {
            char umsg[512] = "";
            bridge_update_check(umsg, sizeof(umsg));
            MessageBoxA(hwnd, umsg[0] ? umsg : "satOS 0.4.0 is up to date.", "satOS Updates", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        case IDC_BTN_INSTALL:
            ShellExecuteA(NULL, "open", "C:\\satOS\\satos-setup.exe", NULL, NULL, SW_SHOWNORMAL);
            return 0;
        case IDC_BTN_CLOSE:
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

    InitCommonControls();
    bridge_init();

    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = ctrl_wnd_proc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconA(hInst, MAKEINTRESOURCEA(1));
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "SATOS_CONTROL_DLG";
    RegisterClassA(&wc);

    hwnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "SATOS_CONTROL_DLG", "satOS Control Panel",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE,
        160, 72, 524, 536, NULL, NULL, hInst, NULL);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageA(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    bridge_cleanup();
    return 0;
}
