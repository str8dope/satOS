#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <string.h>

#include "bridge_client.h"
#include "satos_brand.h"
#include "satos_theme.h"

#define IDC_STORE_LIST    401
#define IDC_STORE_INSTALL 402
#define IDC_STORE_LAUNCH  403
#define IDC_STORE_REFRESH 404
#define IDC_STORE_CLOSE   405
#define IDC_STORE_DESC    406
#define IDC_STORE_STATUS  407

#define MAX_STORE_APPS 32

static SatosStoreEntry g_apps[MAX_STORE_APPS];
static int g_app_count = 0;

static HFONT g_font_ui = NULL;
static HFONT g_font_bold = NULL;
static HFONT g_font_title = NULL;
static SatosTheme g_th;
static HICON g_ico = NULL;
static HWND g_lb_apps = NULL;
static HWND g_lbl_desc = NULL;
static HWND g_lbl_status = NULL;

static void update_selection_desc(void) {
    int sel = (int)SendMessageA(g_lb_apps, LB_GETCURSEL, 0, 0);
    if (sel >= 0 && sel < g_app_count) {
        char buf[320];
        _snprintf(buf, sizeof(buf) - 1, "%s  [%s]  (%s)\r\n%s",
                  g_apps[sel].name,
                  g_apps[sel].category,
                  g_apps[sel].installed ? "Installed" : "Available",
                  g_apps[sel].desc);
        buf[sizeof(buf) - 1] = '\0';
        SetWindowTextA(g_lbl_desc, buf);
    }
}

static void refresh_catalog(void) {
    int i;
    SendMessageA(g_lb_apps, LB_RESETCONTENT, 0, 0);
    g_app_count = bridge_store_list(g_apps, MAX_STORE_APPS);
    if (g_app_count <= 0) {
        SendMessageA(g_lb_apps, LB_ADDSTRING, 0, (LPARAM)"(Could not load catalog from satos-bridge)");
        return;
    }
    for (i = 0; i < g_app_count; i++) {
        char line[160];
        _snprintf(line, sizeof(line) - 1, "[%s]  %-24s  (%s)",
                  g_apps[i].installed ? "OK" : "  ",
                  g_apps[i].name,
                  g_apps[i].category);
        line[sizeof(line) - 1] = '\0';
        SendMessageA(g_lb_apps, LB_ADDSTRING, 0, (LPARAM)line);
    }
    SendMessageA(g_lb_apps, LB_SETCURSEL, 0, 0);
    update_selection_desc();
}

static LRESULT CALLBACK store_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        HWND b1, b2, b3, b4;
        g_font_ui = CreateFontA(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");
        g_font_bold = CreateFontA(-12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                  ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");
        g_font_title = CreateFontA(-18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");

        g_lb_apps = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
            14, 68, 504, 196, hwnd, (HMENU)IDC_STORE_LIST, NULL, NULL);

        g_lbl_desc = CreateWindowExA(WS_EX_STATICEDGE, "STATIC", "Select an application to inspect or install.",
            WS_CHILD | WS_VISIBLE, 14, 272, 504, 54, hwnd, (HMENU)IDC_STORE_DESC, NULL, NULL);

        b1 = CreateWindowA("BUTTON", "Install / Setup", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                           14, 336, 128, 28, hwnd, (HMENU)IDC_STORE_INSTALL, NULL, NULL);
        b2 = CreateWindowA("BUTTON", "Launch", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                           150, 336, 98, 28, hwnd, (HMENU)IDC_STORE_LAUNCH, NULL, NULL);
        b3 = CreateWindowA("BUTTON", "Refresh", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                           256, 336, 98, 28, hwnd, (HMENU)IDC_STORE_REFRESH, NULL, NULL);
        b4 = CreateWindowA("BUTTON", "Close", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                           430, 336, 88, 28, hwnd, (HMENU)IDC_STORE_CLOSE, NULL, NULL);

        g_lbl_status = CreateWindowA("STATIC", "Ready - Curated open-source Win32 & Linux catalog",
            WS_CHILD | WS_VISIBLE | SS_SUNKEN, 14, 372, 504, 22, hwnd, (HMENU)IDC_STORE_STATUS, NULL, NULL);

        SendMessageA(g_lb_apps, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
        SendMessageA(g_lbl_desc, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
        SendMessageA(b1, WM_SETFONT, (WPARAM)g_font_bold, TRUE);
        SendMessageA(b2, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
        SendMessageA(b3, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
        SendMessageA(b4, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
        SendMessageA(g_lbl_status, WM_SETFONT, (WPARAM)g_font_ui, TRUE);

        refresh_catalog();
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, hdr, rule;

        GetClientRect(hwnd, &rc);
        hdr.left = 0; hdr.top = 0; hdr.right = rc.right; hdr.bottom = 56;
        satos_fill_gradient_v(hdc, &hdr, g_th.banner_top, g_th.banner_bot);
        if (g_ico) DrawIconEx(hdc, 14, 12, g_ico, 32, 32, 0, NULL, DI_NORMAL);
        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, g_font_title);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutA(hdc, 56, 8, "satOS Software Center", 21);
        SelectObject(hdc, g_font_ui);
        SetTextColor(hdc, RGB(226, 236, 248));
        TextOutA(hdc, 56, 33, "One-click Win32 runtimes, retro gaming, and native Linux apps", 61);
        rule.left = 0; rule.top = 56; rule.right = rc.right; rule.bottom = 58;
        DrawEdge(hdc, &rule, EDGE_ETCHED, BF_TOP);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND:
        if (LOWORD(wp) == IDC_STORE_LIST && HIWORD(wp) == LBN_SELCHANGE) {
            update_selection_desc();
            return 0;
        }
        if (LOWORD(wp) == IDC_STORE_REFRESH) {
            refresh_catalog();
            SetWindowTextA(g_lbl_status, "Catalog refreshed.");
            return 0;
        }
        if (LOWORD(wp) == IDC_STORE_INSTALL || LOWORD(wp) == IDC_STORE_LAUNCH) {
            int sel = (int)SendMessageA(g_lb_apps, LB_GETCURSEL, 0, 0);
            char msg_buf[256] = "";
            const char *act = (LOWORD(wp) == IDC_STORE_INSTALL) ? "install" : "launch";
            if (sel < 0 || sel >= g_app_count) return 0;
            if (bridge_store_action(g_apps[sel].id, act, msg_buf, sizeof(msg_buf))) {
                SetWindowTextA(g_lbl_status, msg_buf[0] ? msg_buf : "Action launched.");
            } else {
                SetWindowTextA(g_lbl_status, msg_buf[0] ? msg_buf : "Action failed.");
            }
            return 0;
        }
        if (LOWORD(wp) == IDC_STORE_CLOSE) {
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
    satos_load_theme(&g_th);
    ExtractIconExA("C:\\satOS\\assets\\ros-appwiz.cpl", -1500, &g_ico, NULL, 1);
    if (!g_ico) g_ico = LoadIconA(hInst, MAKEINTRESOURCEA(1));

    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = store_wnd_proc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconA(hInst, MAKEINTRESOURCEA(1));
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "SATOS_STORE";
    RegisterClassA(&wc);

    hwnd = CreateWindowA("SATOS_STORE", "satOS Software Center",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE,
        160, 95, 540, 434, NULL, NULL, hInst, NULL);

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
