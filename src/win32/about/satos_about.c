#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "bridge_client.h"
#include "satos_brand.h"
#include "satos_theme.h"

#define IDC_ABOUT_OK 101

static SatosSysStatus g_st;
static HFONT g_font_ui = NULL;
static HFONT g_font_big = NULL;

static LRESULT CALLBACK about_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        HWND okb;
        g_font_ui = CreateFontA(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");
        g_font_big = CreateFontA(-22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                 ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");
        okb = CreateWindowA("BUTTON", "OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                            336, 228, 76, 25, hwnd, (HMENU)IDC_ABOUT_OK, NULL, NULL);
        SendMessageA(okb, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, hdr, body;
        char info[1024];

        GetClientRect(hwnd, &rc);
        hdr.left = 0; hdr.top = 0; hdr.right = rc.right; hdr.bottom = 72;
        satos_fill_gradient_v(hdc, &hdr, RGB(14, 20, 34), RGB(26, 44, 72));
        satos_draw_emblem(hdc, 18, 16, 40);

        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, g_font_big);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutA(hdc, 72, 14, "satOS 0.3 (Horizon)", 19);

        SelectObject(hdc, g_font_ui);
        SetTextColor(hdc, RGB(210, 224, 240));
        TextOutA(hdc, 72, 44, SATOS_TAGLINE, (int)strlen(SATOS_TAGLINE));

        /* Crimson accent rule */
        {
            RECT rule = { 0, 72, rc.right, 75 };
            HBRUSH br = CreateSolidBrush(RGB(231, 30, 37));
            FillRect(hdc, &rule, br);
            DeleteObject(br);
        }

        _snprintf(info, sizeof(info) - 1,
            "Clean-room Win32/Linux operating system inspired by loss32.\r\n"
            "Powered by Linux + Debian + Wine + ReactOS userland.\r\n\r\n"
            "Host:     %s (%s)\r\n"
            "Kernel:   %s\r\n"
            "Arch:     %s\r\n"
            "Wine:     %s\r\n"
            "Memory:   %s\r\n\r\n"
            "Ecosystem: https://sat.do  |  https://str8do.pe  |  zone.com.do",
            g_st.hostname[0] ? g_st.hostname : "satos",
            g_st.ip[0] ? g_st.ip : "offline",
            g_st.kernel[0] ? g_st.kernel : "Linux",
            g_st.arch[0] ? g_st.arch : "x86",
            g_st.wine_ver[0] ? g_st.wine_ver : "Wine",
            g_st.mem_info[0] ? g_st.mem_info : "unknown");
        info[sizeof(info) - 1] = '\0';

        body.left = 18; body.top = 86; body.right = rc.right - 18; body.bottom = 220;
        SetTextColor(hdc, RGB(0, 0, 0));
        DrawTextA(hdc, info, -1, &body, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND:
        if (LOWORD(wp) == IDC_ABOUT_OK) {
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
    bridge_get_status(&g_st);

    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = about_wnd_proc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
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
    bridge_cleanup();
    return 0;
}
