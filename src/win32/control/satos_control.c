#include <windows.h>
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
#define IDC_VOL_DOWN       220
#define IDC_VOL_MUTE       221
#define IDC_VOL_UP         222
#define IDC_ECO_SATDO      230
#define IDC_ECO_RADIO      231
#define IDC_ECO_TV         232
#define IDC_ECO_ZONE       233
#define IDC_INSTALL_DISK   240
#define IDC_CLOSE_BTN      250

static SatosSysStatus g_st;
static HFONT g_font_ui = NULL;
static HFONT g_font_bold = NULL;
static HWND g_lbl_status = NULL;

static void refresh_status_label(void) {
    char buf[256];
    bridge_get_status(&g_st);
    _snprintf(buf, sizeof(buf) - 1,
        "Network: %s (%s)   |   Audio: %s (%d%%)   |   Arch: %s",
        g_st.online ? "Online" : "Offline",
        g_st.ip[0] ? g_st.ip : "none",
        g_st.muted ? "Muted" : "Active",
        g_st.volume,
        g_st.arch[0] ? g_st.arch : "x86");
    buf[sizeof(buf) - 1] = '\0';
    if (g_lbl_status) SetWindowTextA(g_lbl_status, buf);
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
    case WM_CREATE:
        g_font_ui = CreateFontA(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");
        g_font_bold = CreateFontA(-12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                  ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");

        add_group(hwnd, "Appearance / Desktop Theme", 14, 12, 444, 58);
        add_btn(hwnd, "satOS Classic (Teal)", 26, 34, 198, 26, IDC_THEME_CLASSIC);
        add_btn(hwnd, "sat.do Crimson (Dark)", 236, 34, 210, 26, IDC_THEME_CRIMSON);

        add_group(hwnd, "Display Resolution (xrandr)", 14, 78, 444, 58);
        add_btn(hwnd, "1024x768",  26, 100, 98, 26, IDC_RES_1024);
        add_btn(hwnd, "1280x720", 132, 100, 98, 26, IDC_RES_1280);
        add_btn(hwnd, "1440x900", 238, 100, 98, 26, IDC_RES_1440);
        add_btn(hwnd, "1920x1080",344, 100, 102, 26, IDC_RES_1920);

        add_group(hwnd, "Audio Mixer (PipeWire / PulseAudio)", 14, 144, 444, 58);
        add_btn(hwnd, "Volume -10%", 26, 166, 130, 26, IDC_VOL_DOWN);
        add_btn(hwnd, "Toggle Mute", 168, 166, 130, 26, IDC_VOL_MUTE);
        add_btn(hwnd, "Volume +10%", 310, 166, 136, 26, IDC_VOL_UP);

        add_group(hwnd, "sat.do / str8do.pe / MSN Gaming Zone", 14, 210, 444, 62);
        add_btn(hwnd, "sat.do",          26, 232, 92, 26, IDC_ECO_SATDO);
        add_btn(hwnd, "str8do.pe Radio",124, 232, 108, 26, IDC_ECO_RADIO);
        add_btn(hwnd, "str8do.pe TV",   238, 232, 96, 26, IDC_ECO_TV);
        add_btn(hwnd, "Gaming Zone",    340, 232, 106, 26, IDC_ECO_ZONE);

        g_lbl_status = CreateWindowA("STATIC", "Querying satos-bridge...",
            WS_CHILD | WS_VISIBLE | SS_SUNKEN, 14, 282, 444, 24, hwnd, NULL, NULL, NULL);
        SendMessageA(g_lbl_status, WM_SETFONT, (WPARAM)g_font_ui, TRUE);

        add_btn(hwnd, "Install satOS to Hard Drive...", 14, 314, 210, 26, IDC_INSTALL_DISK);
        add_btn(hwnd, "Close", 376, 314, 82, 26, IDC_CLOSE_BTN);

        refresh_status_label();
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_THEME_CLASSIC:
            satos_save_theme_name("classic");
            return 0;
        case IDC_THEME_CRIMSON:
            satos_save_theme_name("crimson");
            return 0;
        case IDC_RES_1024: bridge_set_resolution("1024x768"); return 0;
        case IDC_RES_1280: bridge_set_resolution("1280x720"); return 0;
        case IDC_RES_1440: bridge_set_resolution("1440x900"); return 0;
        case IDC_RES_1920: bridge_set_resolution("1920x1080"); return 0;
        case IDC_VOL_DOWN: bridge_set_volume(-10, 0); refresh_status_label(); return 0;
        case IDC_VOL_MUTE: bridge_set_volume(0, 1); refresh_status_label(); return 0;
        case IDC_VOL_UP:   bridge_set_volume(10, 0); refresh_status_label(); return 0;
        case IDC_ECO_SATDO: bridge_open_url("https://sat.do/"); return 0;
        case IDC_ECO_RADIO: bridge_open_url("https://str8do.pe/radio"); return 0;
        case IDC_ECO_TV:    bridge_open_url("https://str8do.pe/tv"); return 0;
        case IDC_ECO_ZONE:  bridge_exec("/usr/local/bin/satos-zone-launcher"); return 0;
        case IDC_INSTALL_DISK:
            bridge_exec("xterm -title \"Install satOS\" -e sudo /usr/local/sbin/satos-install");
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
        190, 120, 480, 382, NULL, NULL, hInst, NULL);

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
