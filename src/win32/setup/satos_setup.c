#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <string.h>

#include "bridge_client.h"
#include "satos_brand.h"
#include "satos_theme.h"

#define IDC_BTN_BACK     301
#define IDC_BTN_NEXT     302
#define IDC_BTN_CANCEL   303
#define IDC_DISK_LIST    304
#define IDC_DISK_REFRESH 305
#define IDC_ED_HOST      306
#define IDC_ED_USER      307
#define IDC_ED_PASS      308
#define IDC_ED_PASS2     309
#define IDC_LOG_BOX      310
#define TIMER_INST_POLL  311

#define MAX_DISKS 16

static int g_page = 0; /* 0=Welcome, 1=Disk, 2=Account, 3=Installing, 4=Done */
static SatosDiskEntry g_disks[MAX_DISKS];
static int g_disk_count = 0;
static int g_sel_disk = -1;
static int g_inst_pct = 0;
static int g_inst_rc = 0;
static char g_inst_step[128] = "Preparing installation...";
static char g_host[64] = "satos";
static char g_user[64] = "satos";
static char g_pass[64] = "satos";

static HFONT g_font_ui = NULL;
static HFONT g_font_bold = NULL;
static SatosTheme g_th;
static HICON g_ico = NULL;
static HFONT g_font_title = NULL;

static HWND g_btn_back, g_btn_next, g_btn_cancel;
static HWND g_lb_disks, g_btn_ref;
static HWND g_lbl_h, g_ed_h, g_lbl_u, g_ed_u, g_lbl_p, g_ed_p, g_lbl_p2, g_ed_p2;
static HWND g_ed_log;

static void refresh_disks(void) {
    int i;
    SendMessageA(g_lb_disks, LB_RESETCONTENT, 0, 0);
    g_disk_count = bridge_get_disks(g_disks, MAX_DISKS);
    if (g_disk_count <= 0) {
        SendMessageA(g_lb_disks, LB_ADDSTRING, 0, (LPARAM)"(No unmounted target hard drives detected)");
        g_sel_disk = -1;
        return;
    }
    for (i = 0; i < g_disk_count; i++) {
        char line[160];
        _snprintf(line, sizeof(line) - 1, "%s   [%s]   %s",
                  g_disks[i].device, g_disks[i].size, g_disks[i].model[0] ? g_disks[i].model : "Disk");
        line[sizeof(line) - 1] = '\0';
        SendMessageA(g_lb_disks, LB_ADDSTRING, 0, (LPARAM)line);
    }
    SendMessageA(g_lb_disks, LB_SETCURSEL, 0, 0);
    g_sel_disk = 0;
}

static void show_page(HWND hwnd, int page) {
    g_page = page;

    ShowWindow(g_lb_disks, (page == 1) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_btn_ref,  (page == 1) ? SW_SHOW : SW_HIDE);

    ShowWindow(g_lbl_h,  (page == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_ed_h,   (page == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_lbl_u,  (page == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_ed_u,   (page == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_lbl_p,  (page == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_ed_p,   (page == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_lbl_p2, (page == 2) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_ed_p2,  (page == 2) ? SW_SHOW : SW_HIDE);

    ShowWindow(g_ed_log, (page == 3 || page == 4) ? SW_SHOW : SW_HIDE);

    EnableWindow(g_btn_back, (page == 1 || page == 2));
    EnableWindow(g_btn_cancel, (page != 3));
    if (page == 0 || page == 1) {
        SetWindowTextA(g_btn_next, "Next >");
        EnableWindow(g_btn_next, TRUE);
    } else if (page == 2) {
        SetWindowTextA(g_btn_next, "Install Now");
        EnableWindow(g_btn_next, TRUE);
    } else if (page == 3) {
        SetWindowTextA(g_btn_next, "Installing...");
        EnableWindow(g_btn_next, FALSE);
    } else {
        SetWindowTextA(g_btn_next, g_inst_rc == 0 ? "Reboot Now" : "Close");
        EnableWindow(g_btn_next, TRUE);
    }

    if (page == 1) refresh_disks();
    InvalidateRect(hwnd, NULL, TRUE);
}

static LRESULT CALLBACK setup_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        g_font_ui = CreateFontA(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");
        g_font_bold = CreateFontA(-12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                  ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");
        g_font_title = CreateFontA(-17, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");

        g_lb_disks = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",
            WS_CHILD | WS_VSCROLL | LBS_NOTIFY, 166, 118, 320, 130, hwnd, (HMENU)IDC_DISK_LIST, NULL, NULL);
        g_btn_ref = CreateWindowA("BUTTON", "Refresh Disks", WS_CHILD,
            166, 256, 112, 24, hwnd, (HMENU)IDC_DISK_REFRESH, NULL, NULL);

        g_lbl_h = CreateWindowA("STATIC", "Computer Name:", WS_CHILD, 166, 114, 112, 20, hwnd, NULL, NULL, NULL);
        g_ed_h  = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", g_host, WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 286, 110, 198, 24, hwnd, (HMENU)IDC_ED_HOST, NULL, NULL);
        g_lbl_u = CreateWindowA("STATIC", "Username:", WS_CHILD, 166, 150, 112, 20, hwnd, NULL, NULL, NULL);
        g_ed_u  = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", g_user, WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 286, 146, 198, 24, hwnd, (HMENU)IDC_ED_USER, NULL, NULL);
        g_lbl_p = CreateWindowA("STATIC", "Password:", WS_CHILD, 166, 186, 112, 20, hwnd, NULL, NULL, NULL);
        g_ed_p  = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", g_pass, WS_CHILD | WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL, 286, 182, 198, 24, hwnd, (HMENU)IDC_ED_PASS, NULL, NULL);
        g_lbl_p2= CreateWindowA("STATIC", "Confirm:", WS_CHILD, 166, 222, 112, 20, hwnd, NULL, NULL, NULL);
        g_ed_p2 = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", g_pass, WS_CHILD | WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL, 286, 218, 198, 24, hwnd, (HMENU)IDC_ED_PASS2, NULL, NULL);

        g_ed_log = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
            WS_CHILD | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
            166, 152, 320, 142, hwnd, (HMENU)IDC_LOG_BOX, NULL, NULL);

        g_btn_back   = CreateWindowA("BUTTON", "< Back",  WS_CHILD | WS_VISIBLE | WS_TABSTOP, 224, 326, 82, 26, hwnd, (HMENU)IDC_BTN_BACK, NULL, NULL);
        g_btn_next   = CreateWindowA("BUTTON", "Next >",  WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 312, 326, 88, 26, hwnd, (HMENU)IDC_BTN_NEXT, NULL, NULL);
        g_btn_cancel = CreateWindowA("BUTTON", "Cancel",  WS_CHILD | WS_VISIBLE | WS_TABSTOP, 408, 326, 78, 26, hwnd, (HMENU)IDC_BTN_CANCEL, NULL, NULL);

        {
            HWND ctrls[] = { g_lb_disks, g_btn_ref, g_lbl_h, g_ed_h, g_lbl_u, g_ed_u,
                             g_lbl_p, g_ed_p, g_lbl_p2, g_ed_p2, g_ed_log,
                             g_btn_back, g_btn_next, g_btn_cancel };
            size_t i;
            for (i = 0; i < sizeof(ctrls) / sizeof(ctrls[0]); i++) {
                SendMessageA(ctrls[i], WM_SETFONT, (WPARAM)g_font_ui, TRUE);
            }
        }
        show_page(hwnd, 0);
        return 0;

    case WM_TIMER:
        if (wp == TIMER_INST_POLL && g_page == 3) {
            int running = 1, rc = 0, pct = g_inst_pct;
            char step[128] = "", log[2048] = "";
            if (bridge_install_status(&running, &rc, &pct, step, sizeof(step), log, sizeof(log))) {
                g_inst_pct = pct;
                if (step[0]) strncpy(g_inst_step, step, sizeof(g_inst_step) - 1);
                if (log[0]) SetWindowTextA(g_ed_log, log);
                if (!running) {
                    KillTimer(hwnd, TIMER_INST_POLL);
                    g_inst_rc = rc;
                    g_inst_pct = (rc == 0) ? 100 : g_inst_pct;
                    show_page(hwnd, 4);
                } else {
                    InvalidateRect(hwnd, NULL, FALSE);
                }
            }
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, side, rule, tr;

        GetClientRect(hwnd, &rc);

        /* Left classic Windows Setup sidebar */
        side.left = 0; side.top = 0; side.right = 150; side.bottom = 312;
        satos_fill_gradient_v(hdc, &side, g_th.banner_top, g_th.banner_bot);
        if (g_ico) DrawIconEx(hdc, 59, 44, g_ico, 32, 32, 0, NULL, DI_NORMAL);
        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, g_font_title);
        SetTextColor(hdc, RGB(255, 255, 255));
        tr.left = 10; tr.top = 92; tr.right = 140; tr.bottom = 120;
        DrawTextA(hdc, "satOS 0.4", -1, &tr, DT_CENTER | DT_SINGLELINE);
        SelectObject(hdc, g_font_ui);
        SetTextColor(hdc, RGB(226, 232, 240));
        tr.top = 124; tr.bottom = 290;
        DrawTextA(hdc, "Setup Wizard\r\n\r\nWin32 / Linux\r\nOperating System", -1, &tr, DT_CENTER | DT_WORDBREAK);

        /* Bottom divider */
        rule.left = 0; rule.top = 312; rule.right = rc.right; rule.bottom = 314;
        DrawEdge(hdc, &rule, EDGE_ETCHED, BF_TOP);

        /* Page header & body text */
        SetTextColor(hdc, GetSysColor(COLOR_BTNTEXT));
        SelectObject(hdc, g_font_title);
        tr.left = 166; tr.top = 18; tr.right = rc.right - 16; tr.bottom = 48;
        if (g_page == 0) {
            DrawTextA(hdc, "Welcome to satOS Setup", -1, &tr, DT_LEFT | DT_SINGLELINE);
            SelectObject(hdc, g_font_ui);
            tr.top = 58; tr.bottom = 295;
            DrawTextA(hdc,
                "This wizard installs satOS 0.4 onto your computer's hard drive.\r\n\r\n"
                "satOS combines a Debian Linux foundation with Wine 11.0, Mesa 3D/Vulkan, "
                "and ReactOS Win32 userland so you can run Windows .exe software and Linux "
                "applications side by side.\r\n\r\n"
                "Supports GPT (UEFI + BIOS) on amd64 and MBR (BIOS) on i386.\r\n\r\n"
                "Click Next to choose a target drive.",
                -1, &tr, DT_LEFT | DT_WORDBREAK);
        } else if (g_page == 1) {
            DrawTextA(hdc, "Select Target Hard Drive", -1, &tr, DT_LEFT | DT_SINGLELINE);
            SelectObject(hdc, g_font_ui);
            tr.top = 52; tr.bottom = 112;
            DrawTextA(hdc,
                "Choose the disk where satOS will be installed.\r\n"
                "WARNING: All existing partitions and data on the selected disk will be erased.",
                -1, &tr, DT_LEFT | DT_WORDBREAK);
        } else if (g_page == 2) {
            DrawTextA(hdc, "Account and Computer Name", -1, &tr, DT_LEFT | DT_SINGLELINE);
            SelectObject(hdc, g_font_ui);
            tr.top = 52; tr.bottom = 102;
            DrawTextA(hdc,
                "Choose a hostname and login credentials for your installed satOS desktop.",
                -1, &tr, DT_LEFT | DT_WORDBREAK);
        } else if (g_page == 3) {
            RECT pb_out = { 166, 114, 486, 138 };
            RECT pb_in = { 169, 117, 169 + ((314 * g_inst_pct) / 100), 135 };
            HBRUSH pbr;
            DrawTextA(hdc, "Installing satOS...", -1, &tr, DT_LEFT | DT_SINGLELINE);
            SelectObject(hdc, g_font_ui);
            tr.top = 56; tr.bottom = 108;
            DrawTextA(hdc, g_inst_step, -1, &tr, DT_LEFT | DT_WORDBREAK);
            satos_draw_3d_box(hdc, &pb_out, TRUE, RGB(255, 255, 255));
            if (g_inst_pct > 0) {
                pbr = CreateSolidBrush(RGB(10, 36, 106));
                FillRect(hdc, &pb_in, pbr);
                DeleteObject(pbr);
            }
        } else {
            DrawTextA(hdc, g_inst_rc == 0 ? "Installation Complete!" : "Installation Failed", -1, &tr, DT_LEFT | DT_SINGLELINE);
            SelectObject(hdc, g_font_ui);
            tr.top = 56; tr.bottom = 142;
            DrawTextA(hdc,
                g_inst_rc == 0
                ? "satOS 0.4 has been installed cleanly to your hard drive.\r\nRemove your installation media and click Reboot Now to boot satOS."
                : "satos-install reported an error. Review the log below.",
                -1, &tr, DT_LEFT | DT_WORDBREAK);
        }

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_DISK_REFRESH:
            refresh_disks();
            return 0;
        case IDC_BTN_BACK:
            if (g_page > 0 && g_page <= 2) show_page(hwnd, g_page - 1);
            return 0;
        case IDC_BTN_CANCEL:
            DestroyWindow(hwnd);
            return 0;
        case IDC_BTN_NEXT:
            if (g_page == 0) {
                show_page(hwnd, 1);
            } else if (g_page == 1) {
                int sel = (int)SendMessageA(g_lb_disks, LB_GETCURSEL, 0, 0);
                if (sel < 0 || sel >= g_disk_count) {
                    MessageBoxA(hwnd, "Please select a valid target disk.", "satOS Setup", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                g_sel_disk = sel;
                show_page(hwnd, 2);
            } else if (g_page == 2) {
                char p2[64] = "", err[192] = "", warn[256];
                GetWindowTextA(g_ed_h, g_host, sizeof(g_host));
                GetWindowTextA(g_ed_u, g_user, sizeof(g_user));
                GetWindowTextA(g_ed_p, g_pass, sizeof(g_pass));
                GetWindowTextA(g_ed_p2, p2, sizeof(p2));
                if (!g_host[0] || !g_user[0] || !g_pass[0]) {
                    MessageBoxA(hwnd, "Hostname, username, and password are required.", "satOS Setup", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                if (strcmp(g_pass, p2) != 0) {
                    MessageBoxA(hwnd, "Passwords do not match.", "satOS Setup", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                _snprintf(warn, sizeof(warn) - 1,
                          "Erase ALL data on %s (%s) and install satOS 0.4?",
                          g_disks[g_sel_disk].device, g_disks[g_sel_disk].size);
                warn[sizeof(warn) - 1] = '\0';
                if (MessageBoxA(hwnd, warn, "Confirm Disk Erase", MB_YESNO | MB_ICONWARNING) != IDYES) {
                    return 0;
                }
                if (!bridge_install_start(g_disks[g_sel_disk].device, g_host, g_user, g_pass, err, sizeof(err))) {
                    MessageBoxA(hwnd, err[0] ? err : "Could not start satos-install.", "satOS Setup", MB_OK | MB_ICONERROR);
                    return 0;
                }
                g_inst_pct = 5;
                strcpy(g_inst_step, "Starting satos-install...");
                show_page(hwnd, 3);
                SetTimer(hwnd, TIMER_INST_POLL, 800, NULL);
            } else if (g_page == 4) {
                if (g_inst_rc == 0) bridge_power("reboot");
                DestroyWindow(hwnd);
            }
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
    ExtractIconExA("C:\\satOS\\assets\\ros-setupapi.dll", -54, &g_ico, NULL, 1);
    if (!g_ico) g_ico = LoadIconA(hInst, MAKEINTRESOURCEA(1));

    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = setup_wnd_proc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconA(hInst, MAKEINTRESOURCEA(1));
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "SATOS_SETUP_WIZ";
    RegisterClassA(&wc);

    hwnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "SATOS_SETUP_WIZ", "satOS Setup Wizard",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        180, 110, 508, 396, NULL, NULL, hInst, NULL);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageA(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    bridge_cleanup();
    return 0;
}
