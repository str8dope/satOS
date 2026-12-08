#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>
#include <string.h>

#include "bridge_client.h"
#include "satos_brand.h"

#define IDC_EDIT_CMD   101
#define IDC_BTN_OK     102
#define IDC_BTN_CANCEL 103
#define IDC_BTN_BROWSE 104

static HWND g_edit = NULL;
static HFONT g_font = NULL;
static HICON g_ico = NULL;

static void run_command_line(HWND hwnd) {
    char cmd[512];
    char *p;
    HINSTANCE res;

    GetWindowTextA(g_edit, cmd, sizeof(cmd));
    p = cmd;
    while (*p == ' ' || *p == '\t') p++;
    if (!*p) return;

    if (_strnicmp(p, "http://", 7) == 0 || _strnicmp(p, "https://", 8) == 0) {
        bridge_open_url(p);
        DestroyWindow(hwnd);
        return;
    }
    if (_strnicmp(p, "zone:", 5) == 0) {
        char buf[600];
        _snprintf(buf, sizeof(buf) - 1, "/usr/local/bin/satos-zone-launcher \"%s\"", p);
        buf[sizeof(buf) - 1] = '\0';
        bridge_exec(buf);
        DestroyWindow(hwnd);
        return;
    }
    if (_strnicmp(p, "linux:", 6) == 0) {
        bridge_exec(p + 6);
        DestroyWindow(hwnd);
        return;
    }
    if (p[0] == '/') {
        bridge_exec(p);
        DestroyWindow(hwnd);
        return;
    }

    /* Try native Win32 launch first; fall back to Linux bridge if not found */
    res = ShellExecuteA(hwnd, "open", p, NULL, NULL, SW_SHOWNORMAL);
    if ((INT_PTR)res <= 32) {
        if (!bridge_exec(p)) {
            MessageBoxA(hwnd, "Could not launch the specified Windows or Linux command.", "Run", MB_OK | MB_ICONERROR);
            return;
        }
    }
    DestroyWindow(hwnd);
}

static LRESULT CALLBACK run_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        HWND lbl, okb, cab, brb;
        g_font = CreateFontA(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");

        lbl = CreateWindowA("STATIC",
            "Type a Windows program (.exe), Linux command (linux:cmd or /path), or URL:",
            WS_CHILD | WS_VISIBLE, 56, 14, 314, 34, hwnd, NULL, NULL, NULL);
        SendMessageA(lbl, WM_SETFONT, (WPARAM)g_font, TRUE);

        lbl = CreateWindowA("STATIC", "Open:", WS_CHILD | WS_VISIBLE, 14, 60, 42, 20, hwnd, NULL, NULL, NULL);
        SendMessageA(lbl, WM_SETFONT, (WPARAM)g_font, TRUE);

        g_edit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
            58, 56, 310, 24, hwnd, (HMENU)IDC_EDIT_CMD, NULL, NULL);
        SendMessageA(g_edit, WM_SETFONT, (WPARAM)g_font, TRUE);

        okb = CreateWindowA("BUTTON", "OK", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
            122, 98, 78, 25, hwnd, (HMENU)IDC_BTN_OK, NULL, NULL);
        cab = CreateWindowA("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            206, 98, 78, 25, hwnd, (HMENU)IDC_BTN_CANCEL, NULL, NULL);
        brb = CreateWindowA("BUTTON", "Browse...", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            290, 98, 78, 25, hwnd, (HMENU)IDC_BTN_BROWSE, NULL, NULL);
        SendMessageA(okb, WM_SETFONT, (WPARAM)g_font, TRUE);
        SendMessageA(cab, WM_SETFONT, (WPARAM)g_font, TRUE);
        SendMessageA(brb, WM_SETFONT, (WPARAM)g_font, TRUE);
        SetFocus(g_edit);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (g_ico) DrawIconEx(hdc, 14, 14, g_ico, 32, 32, 0, NULL, DI_NORMAL);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_BTN_OK:
            run_command_line(hwnd);
            return 0;
        case IDC_BTN_CANCEL:
            DestroyWindow(hwnd);
            return 0;
        case IDC_BTN_BROWSE: {
            OPENFILENAMEA ofn;
            char file[MAX_PATH] = "";
            memset(&ofn, 0, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFilter = "Programs (*.exe;*.bat;*.msi)\0*.exe;*.bat;*.msi\0All Files (*.*)\0*.*\0";
            ofn.lpstrFile = file;
            ofn.nMaxFile = sizeof(file);
            ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
            if (GetOpenFileNameA(&ofn)) {
                SetWindowTextA(g_edit, file);
            }
            return 0;
        }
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
    int sh;

    (void)hPrev; (void)lpCmd; (void)nShow;
    InitCommonControls();
    bridge_init();
    ExtractIconExA("C:\\satOS\\assets\\ros-shell32.dll", -177, &g_ico, NULL, 1);
    if (!g_ico) g_ico = LoadIconA(hInst, MAKEINTRESOURCEA(1));

    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = run_wnd_proc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconA(hInst, MAKEINTRESOURCEA(1));
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "SATOS_RUN_DLG";
    RegisterClassA(&wc);

    sh = GetSystemMetrics(SM_CYSCREEN);
    hwnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "SATOS_RUN_DLG", "Run - satOS",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        18, sh - 210, 390, 166, NULL, NULL, hInst, NULL);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN) {
            run_command_line(hwnd);
            continue;
        }
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
            continue;
        }
        if (!IsDialogMessageA(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    bridge_cleanup();
    return 0;
}
