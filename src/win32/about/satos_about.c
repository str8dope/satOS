#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <string.h>

#include "bridge_client.h"
#include "satos_brand.h"
#include "satos_theme.h"

#define IDC_ABOUT_OK 101

static SatosSysStatus g_st;
static SatosTheme g_th;
static HICON g_ico = NULL;
static HFONT g_font_ui = NULL;
static HFONT g_font_big = NULL;

static LRESULT CALLBACK about_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        HWND okb;
        g_font_ui = satos_create_ui_font(-11, FW_NORMAL);
        g_font_big = satos_create_ui_font(-20, FW_BOLD);
        okb = CreateWindowA("BUTTON", "OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                            336, 228, 76, 25, hwnd, (HMENU)IDC_ABOUT_OK, NULL, NULL);
        SendMessageA(okb, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, hdr, body, rule;
        char info[1024];

        GetClientRect(hwnd, &rc);
        hdr.left = 0; hdr.top = 0; hdr.right = rc.right; hdr.bottom = 68;
        satos_fill_gradient_v(hdc, &hdr, g_th.banner_top, g_th.banner_bot);
        if (g_ico) DrawIconEx(hdc, 18, 18, g_ico, 32, 32, 0, NULL, DI_NORMAL);

        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, g_font_big);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutA(hdc, 64, 14, "satOS 0.4", 9);

        SelectObject(hdc, g_font_ui);
        SetTextColor(hdc, RGB(230, 238, 250));
        TextOutA(hdc, 64, 42, "Win32 / Linux Operating System (Debian + Wine + ReactOS)", 56);

        rule.left = 0; rule.top = 68; rule.right = rc.right; rule.bottom = 70;
        DrawEdge(hdc, &rule, EDGE_ETCHED, BF_TOP);

        _snprintf(info, sizeof(info) - 1,
            "Active Theme:  %s\r\n"
            "Host:          %s (%s)\r\n"
            "Kernel:        %s\r\n"
            "Architecture:  %s\r\n"
            "Wine Engine:   %s\r\n"
            "Memory:        %s\r\n\r\n"
            "Original open-source assets: ReactOS 0.4.15, Chicago95, B00merang.\r\n"
            "Ecosystem: https://sat.do  |  https://str8do.pe  |  zone.com.do",
            g_th.name[0] ? g_th.name : "Windows 98 Classic",
            g_st.hostname[0] ? g_st.hostname : "satos",
            g_st.ip[0] ? g_st.ip : "offline",
            g_st.kernel[0] ? g_st.kernel : "Linux",
            g_st.arch[0] ? g_st.arch : "x86",
            g_st.wine_ver[0] ? g_st.wine_ver : "Wine",
            g_st.mem_info[0] ? g_st.mem_info : "unknown");
        info[sizeof(info) - 1] = '\0';

        body.left = 18; body.top = 82; body.right = rc.right - 18; body.bottom = 220;
        SetTextColor(hdc, GetSysColor(COLOR_BTNTEXT));
        DrawTextA(hdc, info, -1, &body, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND:
        if (LOWORD(wp) == IDC_ABOUT_OK) { DestroyWindow(hwnd); return 0; }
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
    bridge_get_status(&g_st);
    satos_load_theme(&g_th);
    ExtractIconExA("C:\\satOS\\assets\\ros-shell32.dll", -16, &g_ico, NULL, 1);
    if (!g_ico) g_ico = LoadIconA(hInst, MAKEINTRESOURCEA(1));

    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = about_wnd_proc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconA(hInst, MAKEINTRESOURCEA(1));
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "SATOS_ABOUT_DLG";
    RegisterClassA(&wc);

    hwnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "SATOS_ABOUT_DLG", "About satOS",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        220, 160, 434, 294, NULL, NULL, hInst, NULL);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && (msg.wParam == VK_ESCAPE || msg.wParam == VK_RETURN)) {
            DestroyWindow(hwnd);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    if (g_ico) DestroyIcon(g_ico);
    bridge_cleanup();
    return 0;
}
