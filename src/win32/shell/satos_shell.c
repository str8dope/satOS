#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_client.h"
#include "satos_brand.h"
#include "satos_theme.h"

#define TASKBAR_HEIGHT      34
#define TIMER_POLL_ID       1001
#define TIMER_STRUT_ID      1002
#define TIMER_DESK_SCAN_ID  1003
#define MAX_TASK_WINDOWS    24
#define MAX_LINUX_APPS      20
#define MAX_DESKTOP_ITEMS   48

#define IDM_DESK_OPEN       2000
#define IDM_DESK_EXPLORER   2001
#define IDM_DESK_TERMINAL   2002
#define IDM_DESK_RUN        2003
#define IDM_DESK_NEW_DIR    2004
#define IDM_DESK_NEW_TXT    2005
#define IDM_DESK_REFRESH    2006
#define IDM_DESK_DELETE     2007
#define IDM_DESK_RENAME     2008
#define IDM_DESK_EMPTY_BIN  2009
#define IDM_DESK_RESET_POS  2010
#define IDM_DESK_THEME      2011
#define IDM_DESK_CONTROL    2012
#define IDM_DESK_ABOUT      2013

#define IDM_WIN_FOCUS       2101
#define IDM_WIN_MINIMIZE    2102
#define IDM_WIN_CLOSE       2103

#define IDC_RENAME_EDIT     2201

typedef struct {
    const char *label;
    int icon_kind;
    int is_linux;
    int is_url;
    int live_only;
    int is_trash;
    const char *target;
} BuiltinIcon;

static const BuiltinIcon g_builtin_icons[] = {
    { "My Computer",      0,  0, 0, 0, 0, "explorer.exe /root,C:\\" },
    { "Recycle Bin",      14, 1, 0, 0, 1, "pcmanfm \"$HOME/.local/share/Trash/files\"" },
    { "Software Center",  16, 0, 0, 0, 0, "C:\\satOS\\satos-store.exe" },
    { "MSN Gaming Zone",  1,  1, 0, 0, 0, "/usr/local/bin/satos-zone-launcher" },
    { "str8do.pe",        2,  0, 1, 0, 0, "https://str8do.pe/" },
    { "str8do.pe Radio",  8,  0, 1, 0, 0, "https://str8do.pe/radio" },
    { "str8do.pe TV",     9,  0, 1, 0, 0, "https://str8do.pe/tv" },
    { "sat.do",           3,  0, 1, 0, 0, "https://sat.do/" },
    { "Paint",            4,  0, 0, 0, 0, "C:\\satOS\\reactos\\mspaint.exe" },
    { "Linux Terminal",   5,  1, 0, 0, 0, "xterm -title \"satOS Terminal\"" },
    { "Control Panel",    6,  0, 0, 0, 0, "C:\\satOS\\satos-control.exe" },
    { "Install satOS",    7,  0, 0, 1, 0, "C:\\satOS\\satos-setup.exe" }
};
#define NUM_BUILTIN_ICONS ((int)(sizeof(g_builtin_icons) / sizeof(g_builtin_icons[0])))

typedef struct {
    char label[96];
    char target[MAX_PATH];
    int icon_kind;
    int is_linux;
    int is_url;
    int is_dynamic;
    int is_dir;
    int is_trash;
    int px;
    int py;
    int has_pos;
    HICON hicon;
} DesktopItem;

typedef enum {
    ACT_NONE = 0,
    ACT_WIN32,
    ACT_LINUX,
    ACT_URL,
    ACT_SUBMENU,
    ACT_SEP,
    ACT_THEME_TOGGLE,
    ACT_REBOOT,
    ACT_SHUTDOWN
} MenuActionKind;

typedef struct {
    const char *label;
    MenuActionKind kind;
    const char *arg;
    int sub_id;
} MenuEntry;

static const MenuEntry g_start_main[] = {
    { "sat.do Ecosystem",   ACT_SUBMENU, NULL, 1 },
    { "Win32 Programs",     ACT_SUBMENU, NULL, 2 },
    { "Linux Applications", ACT_SUBMENU, NULL, 3 },
    { "Settings",           ACT_SUBMENU, NULL, 4 },
    { "",                   ACT_SEP,     NULL, 0 },
    { "Software Center",    ACT_WIN32,   "C:\\satOS\\satos-store.exe", 0 },
    { "Run...",             ACT_WIN32,   "C:\\satOS\\satos-run.exe", 0 },
    { "About satOS",        ACT_WIN32,   "C:\\satOS\\satos-about.exe", 0 },
    { "",                   ACT_SEP,     NULL, 0 },
    { "Reboot",             ACT_REBOOT,  NULL, 0 },
    { "Shut Down...",       ACT_SHUTDOWN,NULL, 0 }
};
#define NUM_START_MAIN ((int)(sizeof(g_start_main) / sizeof(g_start_main[0])))

static const MenuEntry g_sub_satdo[] = {
    { "sat.do Platform",      ACT_URL,   "https://sat.do/", 0 },
    { "sat.do Live Status",   ACT_URL,   "https://status.sat.do/", 0 },
    { "str8do.pe Music",      ACT_URL,   "https://str8do.pe/", 0 },
    { "str8do.pe Radio",      ACT_URL,   "https://str8do.pe/radio", 0 },
    { "str8do.pe TV",         ACT_URL,   "https://str8do.pe/tv", 0 },
    { "MSN Gaming Zone",      ACT_LINUX, "/usr/local/bin/satos-zone-launcher", 0 }
};

static const MenuEntry g_sub_win32[] = {
    { "File Explorer",        ACT_WIN32, "explorer.exe /root,C:\\", 0 },
    { "Wine File Manager",    ACT_WIN32, "winefile.exe", 0 },
    { "Paint (ReactOS)",      ACT_WIN32, "C:\\satOS\\reactos\\mspaint.exe", 0 },
    { "Notepad",              ACT_WIN32, "C:\\satOS\\reactos\\notepad.exe", 0 },
    { "WordPad",              ACT_WIN32, "C:\\satOS\\reactos\\wordpad.exe", 0 },
    { "Calculator",           ACT_WIN32, "C:\\satOS\\reactos\\calc.exe", 0 },
    { "Task Manager",         ACT_WIN32, "C:\\satOS\\reactos\\taskmgr.exe", 0 },
    { "Solitaire",            ACT_WIN32, "C:\\satOS\\reactos\\sol.exe", 0 },
    { "Minesweeper",          ACT_WIN32, "C:\\satOS\\reactos\\winmine.exe", 0 },
    { "Command Prompt (cmd)", ACT_WIN32, "cmd.exe", 0 },
    { "Registry Editor",      ACT_WIN32, "regedit.exe", 0 },
    { "Wine Configuration",   ACT_WIN32, "winecfg.exe", 0 }
};

static const MenuEntry g_sub_settings[] = {
    { "satOS Control Panel",         ACT_WIN32,        "C:\\satOS\\satos-control.exe", 0 },
    { "Wi-Fi & Bluetooth Settings",  ACT_WIN32,        "C:\\satOS\\satos-control.exe", 0 },
    { "Toggle Classic / Crimson",    ACT_THEME_TOGGLE, NULL, 0 },
    { "Install satOS to Hard Drive", ACT_WIN32,        "C:\\satOS\\satos-setup.exe", 0 }
};

static HINSTANCE g_hinst = NULL;
static HWND g_hwnd_desktop = NULL;
static HWND g_hwnd_taskbar = NULL;
static HWND g_hwnd_start = NULL;
static HWND g_hwnd_sub = NULL;
static HWND g_hwnd_vol = NULL;
static HWND g_hwnd_rename = NULL;
static WNDPROC g_orig_edit_proc = NULL;

static SatosTheme g_theme;
static HBITMAP g_wallpaper = NULL;
static HFONT g_font_ui = NULL;
static HFONT g_font_bold = NULL;
static HFONT g_font_vert = NULL;

static int g_screen_w = 1024;
static int g_screen_h = 768;
static int g_selected_icon = -1;
static int g_rename_idx = -1;
static int g_drag_idx = -1;
static int g_drag_active = 0;
static int g_drag_start_x = 0, g_drag_start_y = 0;
static int g_drag_off_x = 0, g_drag_off_y = 0;

static int g_start_open = 0;
static int g_vol_open = 0;
static int g_hover_main = -1;
static int g_active_sub = 0;
static int g_hover_sub = -1;
static int g_strut_ticks = 0;

static DesktopItem g_desk_items[MAX_DESKTOP_ITEMS];
static int g_desk_count = 0;

static SatosWinEntry g_wins[MAX_TASK_WINDOWS];
static int g_win_count = 0;
static SatosAppEntry g_linux_apps[MAX_LINUX_APPS];
static int g_linux_app_count = 0;
static SatosSysStatus g_status;

static RECT g_rc_start_btn;
static RECT g_rc_ql[4];
static RECT g_rc_tasks[MAX_TASK_WINDOWS];
static RECT g_rc_radio_btn;
static RECT g_rc_tray_vol;
static RECT g_rc_tray_clock;
static RECT g_rc_vol_track;
static RECT g_rc_vol_mute;
static int g_vol_dragging = 0;

static void close_start_menu(void);
static void close_vol_popup(void);
static void reload_theme_and_wallpaper(void);
static void refresh_desktop_items(void);
static void finish_inline_rename(int commit);

static int is_live_iso(void) {
    if (g_status.is_live) return 1;
    return (GetFileAttributesA("Z:\\run\\live\\medium") != INVALID_FILE_ATTRIBUTES);
}

static void get_user_profile_dir(char *out, size_t sz) {
    DWORD n = GetEnvironmentVariableA("USERPROFILE", out, (DWORD)sz);
    if (n == 0 || n >= sz) {
        strncpy(out, "C:\\users\\satos", sz - 1);
        out[sz - 1] = '\0';
    }
}

static void get_user_desktop_dir(char *out, size_t sz) {
    char prof[MAX_PATH];
    get_user_profile_dir(prof, sizeof(prof));
    _snprintf(out, sz - 1, "%s\\Desktop", prof);
    out[sz - 1] = '\0';
}

static void get_pos_ini_path(char *out, size_t sz) {
    char prof[MAX_PATH];
    get_user_profile_dir(prof, sizeof(prof));
    _snprintf(out, sz - 1, "%s\\.satos-desktop-pos.ini", prof);
    out[sz - 1] = '\0';
}

static int ends_with_ci(const char *s, const char *suf) {
    size_t sl = strlen(s), fl = strlen(suf);
    if (sl < fl) return 0;
    return _stricmp(s + sl - fl, suf) == 0;
}

static void clear_dynamic_icons(void) {
    int i;
    for (i = 0; i < g_desk_count; i++) {
        if (g_desk_items[i].hicon) {
            DestroyIcon(g_desk_items[i].hicon);
            g_desk_items[i].hicon = NULL;
        }
    }
    g_desk_count = 0;
}

static void load_item_saved_pos(DesktopItem *it, const char *ini_path) {
    char val[32] = "";
    int x = -1, y = -1;
    GetPrivateProfileStringA("Positions", it->label, "", val, sizeof(val), ini_path);
    if (val[0] && sscanf(val, "%d,%d", &x, &y) == 2 && x >= 0 && y >= 0) {
        it->px = x;
        it->py = y;
        it->has_pos = 1;
    }
}

static void save_item_pos(const DesktopItem *it) {
    char ini[MAX_PATH], val[32];
    get_pos_ini_path(ini, sizeof(ini));
    _snprintf(val, sizeof(val) - 1, "%d,%d", it->px, it->py);
    val[sizeof(val) - 1] = '\0';
    WritePrivateProfileStringA("Positions", it->label, val, ini);
}

static void refresh_desktop_items(void) {
    int i;
    int live = is_live_iso();
    char desk_dir[MAX_PATH], pat[MAX_PATH], ini[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE hf;

    if (g_rename_idx >= 0) return; /* Do not disturb active inline rename */
    clear_dynamic_icons();
    get_pos_ini_path(ini, sizeof(ini));

    for (i = 0; i < NUM_BUILTIN_ICONS && g_desk_count < MAX_DESKTOP_ITEMS; i++) {
        DesktopItem *it;
        if (g_builtin_icons[i].live_only && !live) continue;
        it = &g_desk_items[g_desk_count++];
        memset(it, 0, sizeof(*it));
        strncpy(it->label, g_builtin_icons[i].label, sizeof(it->label) - 1);
        strncpy(it->target, g_builtin_icons[i].target, sizeof(it->target) - 1);
        it->icon_kind = g_builtin_icons[i].icon_kind;
        it->is_linux = g_builtin_icons[i].is_linux;
        it->is_url = g_builtin_icons[i].is_url;
        it->is_trash = g_builtin_icons[i].is_trash;
        load_item_saved_pos(it, ini);
    }

    get_user_desktop_dir(desk_dir, sizeof(desk_dir));
    _snprintf(pat, sizeof(pat) - 1, "%s\\*", desk_dir);
    pat[sizeof(pat) - 1] = '\0';

    hf = FindFirstFileA(pat, &fd);
    if (hf != INVALID_HANDLE_VALUE) {
        do {
            DesktopItem *it;
            if (fd.cFileName[0] == '.' || _stricmp(fd.cFileName, "desktop.ini") == 0) {
                continue;
            }
            if (g_desk_count >= MAX_DESKTOP_ITEMS) break;
            it = &g_desk_items[g_desk_count++];
            memset(it, 0, sizeof(*it));
            strncpy(it->label, fd.cFileName, sizeof(it->label) - 1);
            _snprintf(it->target, sizeof(it->target) - 1, "%s\\%s", desk_dir, fd.cFileName);
            it->is_dynamic = 1;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                it->is_dir = 1;
                it->icon_kind = 10;
            } else if (ends_with_ci(fd.cFileName, ".exe") || ends_with_ci(fd.cFileName, ".ico")) {
                HICON hbig = NULL;
                it->icon_kind = 11;
                if (ExtractIconExA(it->target, 0, &hbig, NULL, 1) > 0 && hbig) {
                    it->hicon = hbig;
                }
            } else if (ends_with_ci(fd.cFileName, ".sh") || ends_with_ci(fd.cFileName, ".desktop")) {
                it->is_linux = 1;
                it->icon_kind = 5;
            } else {
                it->icon_kind = 12;
            }
            load_item_saved_pos(it, ini);
        } while (FindNextFileA(hf, &fd));
        FindClose(hf);
    }

    if (g_selected_icon >= g_desk_count) g_selected_icon = -1;
    if (g_hwnd_desktop) InvalidateRect(g_hwnd_desktop, NULL, FALSE);
}

static void launch_win32(const char *cmdline) {
    char buf[512], exe[256];
    const char *args = NULL, *sp;

    if (!cmdline || !cmdline[0]) return;
    strncpy(buf, cmdline, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    sp = strchr(buf, ' ');
    if (sp && (strstr(buf, ".exe ") != NULL)) {
        size_t len = (size_t)(sp - buf);
        if (len >= sizeof(exe)) len = sizeof(exe) - 1;
        memcpy(exe, buf, len);
        exe[len] = '\0';
        args = sp + 1;
    } else {
        strncpy(exe, buf, sizeof(exe) - 1);
        exe[sizeof(exe) - 1] = '\0';
    }

    if (strncmp(exe, "C:\\satOS\\reactos\\", 17) == 0 &&
        GetFileAttributesA(exe) == INVALID_FILE_ATTRIBUTES) {
        const char *base = exe + 17;
        ShellExecuteA(NULL, "open", base, args, NULL, SW_SHOWNORMAL);
        return;
    }

    ShellExecuteA(NULL, "open", exe, args, NULL, SW_SHOWNORMAL);
}

static void execute_action(MenuActionKind kind, const char *arg) {
    close_start_menu();
    switch (kind) {
    case ACT_WIN32:
        launch_win32(arg);
        break;
    case ACT_LINUX:
        if (arg) bridge_exec(arg);
        break;
    case ACT_URL:
        if (arg) bridge_open_url(arg);
        break;
    case ACT_THEME_TOGGLE:
        if (_stricmp(g_theme.name, "crimson") == 0) {
            satos_save_theme_name("classic");
        } else {
            satos_save_theme_name("crimson");
        }
        reload_theme_and_wallpaper();
        break;
    case ACT_REBOOT:
        if (MessageBoxA(g_hwnd_taskbar, "Restart satOS now?", "satOS", MB_YESNO | MB_ICONQUESTION) == IDYES) {
            bridge_power("reboot");
        }
        break;
    case ACT_SHUTDOWN:
        if (MessageBoxA(g_hwnd_taskbar, "Shut down satOS now?", "satOS", MB_YESNO | MB_ICONQUESTION) == IDYES) {
            bridge_power("poweroff");
        }
        break;
    default:
        break;
    }
}

static void reload_theme_and_wallpaper(void) {
    satos_load_theme(&g_theme);
    if (g_wallpaper) {
        DeleteObject(g_wallpaper);
        g_wallpaper = NULL;
    }
    g_wallpaper = (HBITMAP)LoadImageA(NULL, g_theme.wallpaper, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
    if (g_hwnd_desktop) InvalidateRect(g_hwnd_desktop, NULL, TRUE);
    if (g_hwnd_taskbar) InvalidateRect(g_hwnd_taskbar, NULL, TRUE);
}

static void get_icon_rect(int idx, RECT *rc) {
    if (idx >= 0 && idx < g_desk_count && g_desk_items[idx].has_pos) {
        rc->left = g_desk_items[idx].px;
        rc->top = g_desk_items[idx].py;
    } else {
        int cols_per_col = (g_screen_h - TASKBAR_HEIGHT - 44) / 80;
        int col, row;
        if (cols_per_col < 1) cols_per_col = 1;
        col = idx / cols_per_col;
        row = idx % cols_per_col;
        rc->left = 14 + col * 92;
        rc->top = 14 + row * 80;
    }
    rc->right = rc->left + 80;
    rc->bottom = rc->top + 70;
}

static int hit_test_desktop_icon(int mx, int my) {
    int i;
    for (i = g_desk_count - 1; i >= 0; i--) {
        RECT rc;
        get_icon_rect(i, &rc);
        if (mx >= rc.left && mx <= rc.right && my >= rc.top && my <= rc.bottom) {
            return i;
        }
    }
    return -1;
}

static void launch_desktop_icon(int idx) {
    DesktopItem *it;
    if (idx < 0 || idx >= g_desk_count) return;
    it = &g_desk_items[idx];
    if (it->is_url) {
        bridge_open_url(it->target);
    } else if (it->is_dynamic) {
        if (it->is_dir) {
            ShellExecuteA(NULL, "open", "explorer.exe", it->target, NULL, SW_SHOWNORMAL);
        } else if (it->is_linux) {
            char cmd[512];
            _snprintf(cmd, sizeof(cmd) - 1, "xdg-open \"$HOME/Desktop/%s\"", it->label);
            cmd[sizeof(cmd) - 1] = '\0';
            bridge_exec(cmd);
        } else {
            ShellExecuteA(NULL, "open", it->target, NULL, NULL, SW_SHOWNORMAL);
        }
    } else if (it->is_linux) {
        bridge_exec(it->target);
    } else {
        launch_win32(it->target);
    }
}

static void create_desktop_entry(int is_dir) {
    char desk_dir[MAX_PATH], path[MAX_PATH];
    int n;
    get_user_desktop_dir(desk_dir, sizeof(desk_dir));
    CreateDirectoryA(desk_dir, NULL);
    for (n = 1; n < 100; n++) {
        if (is_dir) {
            if (n == 1) _snprintf(path, sizeof(path) - 1, "%s\\New Folder", desk_dir);
            else _snprintf(path, sizeof(path) - 1, "%s\\New Folder (%d)", desk_dir, n);
        } else {
            if (n == 1) _snprintf(path, sizeof(path) - 1, "%s\\New Document.txt", desk_dir);
            else _snprintf(path, sizeof(path) - 1, "%s\\New Document (%d).txt", desk_dir, n);
        }
        path[sizeof(path) - 1] = '\0';
        if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
            if (is_dir) {
                CreateDirectoryA(path, NULL);
            } else {
                FILE *f = fopen(path, "wb");
                if (f) fclose(f);
            }
            break;
        }
    }
    refresh_desktop_items();
}

static LRESULT CALLBACK rename_edit_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_KEYDOWN) {
        if (wp == VK_RETURN) {
            finish_inline_rename(1);
            return 0;
        }
        if (wp == VK_ESCAPE) {
            finish_inline_rename(0);
            return 0;
        }
    } else if (msg == WM_KILLFOCUS) {
        finish_inline_rename(1);
    }
    return CallWindowProcA(g_orig_edit_proc, hwnd, msg, wp, lp);
}

static void start_inline_rename(int idx) {
    RECT rc;
    if (idx < 0 || idx >= g_desk_count || !g_desk_items[idx].is_dynamic) return;
    finish_inline_rename(0);
    get_icon_rect(idx, &rc);
    g_rename_idx = idx;
    g_hwnd_rename = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", g_desk_items[idx].label,
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_CENTER,
        rc.left - 4, rc.top + 38, 88, 22, g_hwnd_desktop, (HMENU)IDC_RENAME_EDIT, g_hinst, NULL);
    SendMessageA(g_hwnd_rename, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
    g_orig_edit_proc = (WNDPROC)SetWindowLongPtrA(g_hwnd_rename, GWLP_WNDPROC, (LONG_PTR)rename_edit_proc);
    SetFocus(g_hwnd_rename);
    SendMessageA(g_hwnd_rename, EM_SETSEL, 0, -1);
}

static void finish_inline_rename(int commit) {
    char new_name[96] = "", desk_dir[MAX_PATH], dst[MAX_PATH];
    int idx = g_rename_idx;
    HWND ed = g_hwnd_rename;
    if (idx < 0 || !ed) return;
    g_rename_idx = -1;
    g_hwnd_rename = NULL;
    if (commit) {
        GetWindowTextA(ed, new_name, sizeof(new_name));
        if (new_name[0] && strcmp(new_name, g_desk_items[idx].label) != 0 &&
            strchr(new_name, '\\') == NULL && strchr(new_name, '/') == NULL) {
            get_user_desktop_dir(desk_dir, sizeof(desk_dir));
            _snprintf(dst, sizeof(dst) - 1, "%s\\%s", desk_dir, new_name);
            dst[sizeof(dst) - 1] = '\0';
            MoveFileA(g_desk_items[idx].target, dst);
        }
    }
    DestroyWindow(ed);
    refresh_desktop_items();
}

static void close_start_menu(void) {
    g_start_open = 0;
    g_hover_main = -1;
    g_active_sub = 0;
    g_hover_sub = -1;
    if (g_hwnd_sub) ShowWindow(g_hwnd_sub, SW_HIDE);
    if (g_hwnd_start) ShowWindow(g_hwnd_start, SW_HIDE);
    if (g_hwnd_taskbar) InvalidateRect(g_hwnd_taskbar, NULL, FALSE);
}

static void close_vol_popup(void) {
    g_vol_open = 0;
    g_vol_dragging = 0;
    if (g_hwnd_vol) ShowWindow(g_hwnd_vol, SW_HIDE);
}

static void open_vol_popup(void) {
    int w = 74, h = 158;
    int x = g_rc_tray_vol.left - 8;
    int y = g_screen_h - TASKBAR_HEIGHT - h - 2;
    if (x + w > g_screen_w - 4) x = g_screen_w - w - 4;
    if (x < 4) x = 4;
    close_start_menu();
    g_vol_open = 1;
    SetWindowPos(g_hwnd_vol, HWND_TOPMOST, x, y, w, h, SWP_SHOWWINDOW);
    ShowWindow(g_hwnd_vol, SW_SHOW);
    SetForegroundWindow(g_hwnd_vol);
    InvalidateRect(g_hwnd_vol, NULL, TRUE);
}

static int get_submenu_count(int sub_id) {
    if (sub_id == 1) return (int)(sizeof(g_sub_satdo) / sizeof(g_sub_satdo[0]));
    if (sub_id == 2) return (int)(sizeof(g_sub_win32) / sizeof(g_sub_win32[0]));
    if (sub_id == 3) return (g_linux_app_count > 0) ? g_linux_app_count : 3;
    if (sub_id == 4) return (int)(sizeof(g_sub_settings) / sizeof(g_sub_settings[0]));
    return 0;
}

static void get_submenu_item(int sub_id, int idx, const char **label, MenuActionKind *kind, const char **arg) {
    static const MenuEntry fallback_linux[3] = {
        { "Web Browser (Firefox)", ACT_LINUX, "firefox-esr https://sat.do/", 0 },
        { "Terminal (xterm)",      ACT_LINUX, "xterm -title \"satOS Terminal\"", 0 },
        { "File Manager",          ACT_LINUX, "pcmanfm", 0 }
    };
    if (sub_id == 1) {
        *label = g_sub_satdo[idx].label; *kind = g_sub_satdo[idx].kind; *arg = g_sub_satdo[idx].arg;
    } else if (sub_id == 2) {
        *label = g_sub_win32[idx].label; *kind = g_sub_win32[idx].kind; *arg = g_sub_win32[idx].arg;
    } else if (sub_id == 3) {
        if (g_linux_app_count > 0) {
            *label = g_linux_apps[idx].name;
            *kind = ACT_LINUX;
            *arg = g_linux_apps[idx].exec_cmd;
        } else {
            *label = fallback_linux[idx].label;
            *kind = fallback_linux[idx].kind;
            *arg = fallback_linux[idx].arg;
        }
    } else {
        *label = g_sub_settings[idx].label; *kind = g_sub_settings[idx].kind; *arg = g_sub_settings[idx].arg;
    }
}

static void open_submenu(int sub_id, int anchor_row_y) {
    int count = get_submenu_count(sub_id);
    int w = 224;
    int h = count * 24 + 8;
    int x = 228;
    int y = anchor_row_y;
    if (y + h > g_screen_h - TASKBAR_HEIGHT) {
        y = g_screen_h - TASKBAR_HEIGHT - h;
    }
    if (y < 4) y = 4;
    g_active_sub = sub_id;
    g_hover_sub = -1;
    SetWindowPos(g_hwnd_sub, HWND_TOPMOST, x, y, w, h, SWP_SHOWWINDOW);
    ShowWindow(g_hwnd_sub, SW_SHOW);
    InvalidateRect(g_hwnd_sub, NULL, TRUE);
}

static void open_start_menu(void) {
    int i, h = 8;
    int w = 228;
    close_vol_popup();
    for (i = 0; i < NUM_START_MAIN; i++) {
        h += (g_start_main[i].kind == ACT_SEP) ? 9 : 28;
    }
    g_linux_app_count = bridge_get_apps(g_linux_apps, MAX_LINUX_APPS);
    g_start_open = 1;
    g_hover_main = -1;
    g_active_sub = 0;
    g_hover_sub = -1;
    SetWindowPos(g_hwnd_start, HWND_TOPMOST, 2, g_screen_h - TASKBAR_HEIGHT - h, w, h, SWP_SHOWWINDOW);
    ShowWindow(g_hwnd_start, SW_SHOW);
    SetForegroundWindow(g_hwnd_start);
    InvalidateRect(g_hwnd_start, NULL, TRUE);
    InvalidateRect(g_hwnd_taskbar, NULL, FALSE);
}

static LRESULT CALLBACK desktop_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        SetTimer(hwnd, TIMER_DESK_SCAN_ID, 5000, NULL);
        return 0;

    case WM_TIMER:
        if (wp == TIMER_DESK_SCAN_ID && !g_drag_active) {
            refresh_desktop_items();
        }
        return 0;

    case WM_SATOS_THEME_CHANGED:
        reload_theme_and_wallpaper();
        return 0;

    case WM_DISPLAYCHANGE:
        g_screen_w = GetSystemMetrics(SM_CXSCREEN);
        g_screen_h = GetSystemMetrics(SM_CYSCREEN);
        SetWindowPos(g_hwnd_desktop, HWND_BOTTOM, 0, 0, g_screen_w, g_screen_h - TASKBAR_HEIGHT, SWP_NOACTIVATE);
        SetWindowPos(g_hwnd_taskbar, HWND_TOPMOST, 0, g_screen_h - TASKBAR_HEIGHT, g_screen_w, TASKBAR_HEIGHT, SWP_NOACTIVATE);
        bridge_set_strut("satOS Taskbar", TASKBAR_HEIGHT);
        InvalidateRect(g_hwnd_desktop, NULL, TRUE);
        InvalidateRect(g_hwnd_taskbar, NULL, TRUE);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        int i;

        GetClientRect(hwnd, &rc);
        if (g_wallpaper) {
            BITMAP bm;
            HDC mem = CreateCompatibleDC(hdc);
            HBITMAP old = (HBITMAP)SelectObject(mem, g_wallpaper);
            GetObject(g_wallpaper, sizeof(bm), &bm);
            SetStretchBltMode(hdc, COLORONCOLOR);
            StretchBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);
            SelectObject(mem, old);
            DeleteDC(mem);
        } else {
            satos_fill_gradient_v(hdc, &rc, g_theme.desktop_bg, RGB(10, 26, 40));
        }

        SelectObject(hdc, g_font_ui);
        SetBkMode(hdc, TRANSPARENT);
        for (i = 0; i < g_desk_count; i++) {
            RECT irc, trc;
            int ikind = g_desk_items[i].icon_kind;
            if (g_desk_items[i].is_trash) {
                ikind = (g_status.trash_count > 0) ? 15 : 14;
            }
            get_icon_rect(i, &irc);

            if (i == g_selected_icon) {
                HBRUSH hbr = CreateSolidBrush(g_theme.highlight_bg);
                FillRect(hdc, &irc, hbr);
                DeleteObject(hbr);
                DrawFocusRect(hdc, &irc);
            }

            if (g_desk_items[i].hicon) {
                DrawIconEx(hdc, irc.left + 24, irc.top + 4, g_desk_items[i].hicon, 32, 32, 0, NULL, DI_NORMAL);
            } else {
                satos_draw_desktop_icon(hdc, irc.left + 24, irc.top + 4, ikind);
            }

            trc.left = irc.left + 2;
            trc.top = irc.top + 39;
            trc.right = irc.right - 2;
            trc.bottom = irc.bottom - 2;

            SetTextColor(hdc, RGB(0, 0, 0));
            OffsetRect(&trc, 1, 1);
            DrawTextA(hdc, g_desk_items[i].label, -1, &trc, DT_CENTER | DT_WORDBREAK | DT_END_ELLIPSIS | DT_NOPREFIX);
            OffsetRect(&trc, -1, -1);
            SetTextColor(hdc, RGB(255, 255, 255));
            DrawTextA(hdc, g_desk_items[i].label, -1, &trc, DT_CENTER | DT_WORDBREAK | DT_END_ELLIPSIS | DT_NOPREFIX);
        }

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN: {
        int mx = GET_X_LPARAM(lp), my = GET_Y_LPARAM(lp);
        int hit = hit_test_desktop_icon(mx, my);
        if (g_start_open) close_start_menu();
        if (g_vol_open) close_vol_popup();
        if (g_rename_idx >= 0) finish_inline_rename(1);
        g_selected_icon = hit;
        g_drag_idx = hit;
        g_drag_active = 0;
        g_drag_start_x = mx;
        g_drag_start_y = my;
        if (hit >= 0) {
            RECT rc;
            get_icon_rect(hit, &rc);
            g_drag_off_x = mx - rc.left;
            g_drag_off_y = my - rc.top;
            SetCapture(hwnd);
        }
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }

    case WM_MOUSEMOVE:
        if (g_drag_idx >= 0 && (wp & MK_LBUTTON)) {
            int mx = GET_X_LPARAM(lp), my = GET_Y_LPARAM(lp);
            if (!g_drag_active && (abs(mx - g_drag_start_x) > 6 || abs(my - g_drag_start_y) > 6)) {
                g_drag_active = 1;
            }
            if (g_drag_active) {
                int nx = mx - g_drag_off_x;
                int ny = my - g_drag_off_y;
                if (nx < 4) nx = 4;
                if (ny < 4) ny = 4;
                if (nx > g_screen_w - 84) nx = g_screen_w - 84;
                if (ny > g_screen_h - TASKBAR_HEIGHT - 74) ny = g_screen_h - TASKBAR_HEIGHT - 74;
                g_desk_items[g_drag_idx].px = nx;
                g_desk_items[g_drag_idx].py = ny;
                g_desk_items[g_drag_idx].has_pos = 1;
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;

    case WM_LBUTTONUP:
        if (g_drag_idx >= 0) {
            ReleaseCapture();
            if (g_drag_active) {
                save_item_pos(&g_desk_items[g_drag_idx]);
            }
            g_drag_idx = -1;
            g_drag_active = 0;
        }
        return 0;

    case WM_LBUTTONDBLCLK: {
        int hit = hit_test_desktop_icon(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (hit >= 0) {
            g_selected_icon = hit;
            launch_desktop_icon(hit);
        }
        return 0;
    }

    case WM_RBUTTONUP: {
        POINT pt;
        HMENU hm;
        int cmd, hit;
        if (g_start_open) close_start_menu();
        if (g_vol_open) close_vol_popup();
        if (g_rename_idx >= 0) finish_inline_rename(1);
        hit = hit_test_desktop_icon(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        g_selected_icon = hit;
        InvalidateRect(hwnd, NULL, FALSE);

        GetCursorPos(&pt);
        hm = CreatePopupMenu();
        if (hit >= 0) {
            AppendMenuA(hm, MF_STRING, IDM_DESK_OPEN, "Open");
            if (g_desk_items[hit].is_trash) {
                AppendMenuA(hm, MF_STRING, IDM_DESK_EMPTY_BIN, "Empty Recycle Bin");
            }
            if (g_desk_items[hit].is_dynamic) {
                AppendMenuA(hm, MF_STRING, IDM_DESK_RENAME, "Rename (F2)");
                AppendMenuA(hm, MF_STRING, IDM_DESK_DELETE, "Move to Recycle Bin");
            }
            AppendMenuA(hm, MF_SEPARATOR, 0, NULL);
        }
        AppendMenuA(hm, MF_STRING, IDM_DESK_NEW_DIR,   "New Folder");
        AppendMenuA(hm, MF_STRING, IDM_DESK_NEW_TXT,   "New Text Document");
        AppendMenuA(hm, MF_STRING, IDM_DESK_REFRESH,   "Refresh Desktop");
        AppendMenuA(hm, MF_STRING, IDM_DESK_RESET_POS, "Reset Icon Layout");
        AppendMenuA(hm, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hm, MF_STRING, IDM_DESK_EXPLORER,  "Open File Explorer");
        AppendMenuA(hm, MF_STRING, IDM_DESK_TERMINAL,  "Open Linux Terminal");
        AppendMenuA(hm, MF_STRING, IDM_DESK_RUN,       "Run...");
        AppendMenuA(hm, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hm, MF_STRING, IDM_DESK_THEME,     "Switch Theme (Classic / Crimson)");
        AppendMenuA(hm, MF_STRING, IDM_DESK_CONTROL,   "satOS Control Panel");
        AppendMenuA(hm, MF_STRING, IDM_DESK_ABOUT,     "About satOS");
        cmd = TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
        DestroyMenu(hm);

        if (cmd == IDM_DESK_OPEN && hit >= 0) launch_desktop_icon(hit);
        else if (cmd == IDM_DESK_RENAME && hit >= 0 && g_desk_items[hit].is_dynamic) {
            start_inline_rename(hit);
        }
        else if (cmd == IDM_DESK_EMPTY_BIN) {
            if (MessageBoxA(hwnd, "Permanently empty the Recycle Bin?", "Recycle Bin", MB_YESNO | MB_ICONWARNING) == IDYES) {
                bridge_trash_empty();
                bridge_get_status(&g_status);
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        else if (cmd == IDM_DESK_DELETE && hit >= 0 && g_desk_items[hit].is_dynamic) {
            if (!bridge_trash_move(g_desk_items[hit].label)) {
                if (g_desk_items[hit].is_dir) RemoveDirectoryA(g_desk_items[hit].target);
                else DeleteFileA(g_desk_items[hit].target);
            }
            bridge_get_status(&g_status);
            refresh_desktop_items();
        }
        else if (cmd == IDM_DESK_RESET_POS) {
            char ini[MAX_PATH];
            get_pos_ini_path(ini, sizeof(ini));
            DeleteFileA(ini);
            refresh_desktop_items();
        }
        else if (cmd == IDM_DESK_NEW_DIR) create_desktop_entry(1);
        else if (cmd == IDM_DESK_NEW_TXT) create_desktop_entry(0);
        else if (cmd == IDM_DESK_REFRESH) refresh_desktop_items();
        else if (cmd == IDM_DESK_EXPLORER) launch_win32("explorer.exe /root,C:\\");
        else if (cmd == IDM_DESK_TERMINAL) bridge_exec("xterm -title \"satOS Terminal\"");
        else if (cmd == IDM_DESK_RUN) launch_win32("C:\\satOS\\satos-run.exe");
        else if (cmd == IDM_DESK_THEME) execute_action(ACT_THEME_TOGGLE, NULL);
        else if (cmd == IDM_DESK_CONTROL) launch_win32("C:\\satOS\\satos-control.exe");
        else if (cmd == IDM_DESK_ABOUT) launch_win32("C:\\satOS\\satos-about.exe");
        return 0;
    }

    case WM_KEYDOWN:
        if (wp == VK_RETURN && g_selected_icon >= 0) {
            launch_desktop_icon(g_selected_icon);
            return 0;
        }
        if (wp == VK_F2 && g_selected_icon >= 0 && g_desk_items[g_selected_icon].is_dynamic) {
            start_inline_rename(g_selected_icon);
            return 0;
        }
        if (wp == VK_DELETE && g_selected_icon >= 0 && g_desk_items[g_selected_icon].is_dynamic) {
            bridge_trash_move(g_desk_items[g_selected_icon].label);
            bridge_get_status(&g_status);
            refresh_desktop_items();
            return 0;
        }
        if (wp == VK_F5) {
            refresh_desktop_items();
            return 0;
        }
        break;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK taskbar_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        SetTimer(hwnd, TIMER_POLL_ID, 750, NULL);
        SetTimer(hwnd, TIMER_STRUT_ID, 1500, NULL);
        return 0;

    case WM_TIMER:
        if (wp == TIMER_POLL_ID) {
            int prev_trash = g_status.trash_count;
            g_win_count = bridge_get_windows(g_wins, MAX_TASK_WINDOWS);
            bridge_get_status(&g_status);
            if ((prev_trash > 0) != (g_status.trash_count > 0) && g_hwnd_desktop) {
                InvalidateRect(g_hwnd_desktop, NULL, FALSE);
            }
            InvalidateRect(hwnd, NULL, FALSE);
            if (g_vol_open && g_hwnd_vol) InvalidateRect(g_hwnd_vol, NULL, FALSE);
        } else if (wp == TIMER_STRUT_ID) {
            bridge_set_strut("satOS Taskbar", TASKBAR_HEIGHT);
            g_strut_ticks++;
            if (g_strut_ticks >= 4) {
                KillTimer(hwnd, TIMER_STRUT_ID);
            }
        }
        return 0;

    case WM_HOTKEY:
        if (wp == 1) {
            if (g_start_open) close_start_menu(); else open_start_menu();
        } else if (wp == 2) {
            launch_win32("C:\\satOS\\satos-run.exe");
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, tray, r;
        SYSTEMTIME st;
        char clk[16], vol_txt[24], radio_txt[64], bat_txt[20];
        const char *ql_labels[4] = { "FS", ">_", "WEB", "Z" };
        int has_bat = (g_status.battery_pct >= 0);
        int tray_w = has_bat ? 214 : 156;
        int radio_w = 114;
        int x, i, task_area_w, btn_w;

        GetClientRect(hwnd, &rc);
        {
            HBRUSH br = CreateSolidBrush(g_theme.face);
            FillRect(hdc, &rc, br);
            DeleteObject(br);
            r.left = 0; r.top = 0; r.right = rc.right; r.bottom = 1;
            br = CreateSolidBrush(g_theme.face_light);
            FillRect(hdc, &r, br);
            DeleteObject(br);
        }

        g_rc_start_btn.left = 4;
        g_rc_start_btn.top = 4;
        g_rc_start_btn.right = 86;
        g_rc_start_btn.bottom = rc.bottom - 4;
        satos_draw_3d_box(hdc, &g_rc_start_btn, g_start_open != 0, g_theme.face);
        satos_draw_emblem(hdc, g_rc_start_btn.left + 6, g_rc_start_btn.top + 5, 16);
        SelectObject(hdc, g_font_bold);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, g_theme.text);
        r = g_rc_start_btn;
        r.left += 26;
        DrawTextA(hdc, "satOS", -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        x = g_rc_start_btn.right + 8;
        SelectObject(hdc, g_font_ui);
        for (i = 0; i < 4; i++) {
            g_rc_ql[i].left = x;
            g_rc_ql[i].top = 5;
            g_rc_ql[i].right = x + 28;
            g_rc_ql[i].bottom = rc.bottom - 5;
            satos_draw_3d_box(hdc, &g_rc_ql[i], FALSE, g_theme.face);
            DrawTextA(hdc, ql_labels[i], -1, &g_rc_ql[i], DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            x += 31;
        }
        x += 6;

        tray.left = rc.right - tray_w - 4;
        tray.top = 4;
        tray.right = rc.right - 4;
        tray.bottom = rc.bottom - 4;
        satos_draw_3d_box(hdc, &tray, TRUE, g_theme.face);

        g_rc_radio_btn.left = tray.left - radio_w - 6;
        g_rc_radio_btn.top = 4;
        g_rc_radio_btn.right = tray.left - 6;
        g_rc_radio_btn.bottom = rc.bottom - 4;
        satos_draw_3d_box(hdc, &g_rc_radio_btn, g_status.radio_playing != 0,
                          g_status.radio_playing ? RGB(236, 224, 224) : g_theme.face);
        {
            RECT rdot = { g_rc_radio_btn.left + 6, g_rc_radio_btn.top + 9, g_rc_radio_btn.left + 12, g_rc_radio_btn.top + 15 };
            HBRUSH rbr = CreateSolidBrush(g_status.radio_playing ? RGB(231, 30, 37) : RGB(120, 120, 128));
            FillRect(hdc, &rdot, rbr);
            DeleteObject(rbr);
            if (g_status.radio_now[0]) {
                _snprintf(radio_txt, sizeof(radio_txt) - 1, "%s %s",
                          g_status.radio_playing ? "||" : ">", g_status.radio_now);
            } else {
                strcpy(radio_txt, g_status.radio_playing ? "|| Radio" : "> str8do.pe");
            }
            radio_txt[sizeof(radio_txt) - 1] = '\0';
            r = g_rc_radio_btn;
            r.left += 16;
            r.right -= 4;
            DrawTextA(hdc, radio_txt, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }

        {
            int tx = tray.left + 6;
            RECT net_dot = { tx, tray.top + 8, tx + 8, tray.top + 16 };
            HBRUSH nbr = CreateSolidBrush(g_status.online ? RGB(34, 197, 94) : RGB(217, 119, 6));
            FillRect(hdc, &net_dot, nbr);
            DeleteObject(nbr);
            r.left = tx + 11; r.top = tray.top; r.right = tx + 40; r.bottom = tray.bottom;
            DrawTextA(hdc, g_status.wifi_ssid[0] ? "WiFi" : (g_status.online ? "NET" : "OFF"),
                      -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            tx += 42;

            if (has_bat) {
                _snprintf(bat_txt, sizeof(bat_txt) - 1, "%s%d%%",
                          g_status.battery_charging ? "C:" : "B:", g_status.battery_pct);
                bat_txt[sizeof(bat_txt) - 1] = '\0';
                r.left = tx; r.top = tray.top; r.right = tx + 54; r.bottom = tray.bottom;
                DrawTextA(hdc, bat_txt, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                tx += 56;
            }

            g_rc_tray_vol.left = tx;
            g_rc_tray_vol.top = tray.top;
            g_rc_tray_vol.right = tx + 54;
            g_rc_tray_vol.bottom = tray.bottom;
            if (g_status.muted) {
                strcpy(vol_txt, "MUTE");
            } else {
                _snprintf(vol_txt, sizeof(vol_txt) - 1, "V:%d%%", g_status.volume);
                vol_txt[sizeof(vol_txt) - 1] = '\0';
            }
            DrawTextA(hdc, vol_txt, -1, &g_rc_tray_vol, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            tx += 56;

            GetLocalTime(&st);
            _snprintf(clk, sizeof(clk) - 1, "%02d:%02d", st.wHour, st.wMinute);
            clk[sizeof(clk) - 1] = '\0';
            g_rc_tray_clock.left = tx;
            g_rc_tray_clock.top = tray.top;
            g_rc_tray_clock.right = tray.right - 4;
            g_rc_tray_clock.bottom = tray.bottom;
            DrawTextA(hdc, clk, -1, &g_rc_tray_clock, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        task_area_w = g_rc_radio_btn.left - x - 6;
        if (g_win_count > 0 && task_area_w > 40) {
            btn_w = task_area_w / g_win_count;
            if (btn_w > 164) btn_w = 164;
            if (btn_w < 54) btn_w = 54;
            for (i = 0; i < g_win_count; i++) {
                char label[144];
                if (x + btn_w > g_rc_radio_btn.left - 4) {
                    memset(&g_rc_tasks[i], 0, sizeof(RECT));
                    continue;
                }
                g_rc_tasks[i].left = x;
                g_rc_tasks[i].top = 4;
                g_rc_tasks[i].right = x + btn_w - 3;
                g_rc_tasks[i].bottom = rc.bottom - 4;
                satos_draw_3d_box(hdc, &g_rc_tasks[i], g_wins[i].active != 0,
                                  g_wins[i].active ? RGB(230, 228, 222) : g_theme.face);
                SelectObject(hdc, g_wins[i].active ? g_font_bold : g_font_ui);
                _snprintf(label, sizeof(label) - 1, "%s %s",
                          g_wins[i].is_wine ? "[W]" : "[L]", g_wins[i].title);
                label[sizeof(label) - 1] = '\0';
                r = g_rc_tasks[i];
                r.left += 5;
                r.right -= 4;
                DrawTextA(hdc, label, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                x += btn_w;
            }
        }

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        int i;
        if (PtInRect(&g_rc_start_btn, pt)) {
            if (g_start_open) close_start_menu(); else open_start_menu();
            return 0;
        }
        if (g_start_open) close_start_menu();

        if (PtInRect(&g_rc_tray_vol, pt)) {
            if (g_vol_open) close_vol_popup(); else open_vol_popup();
            return 0;
        }
        if (g_vol_open) close_vol_popup();

        if (PtInRect(&g_rc_ql[0], pt)) { launch_win32("explorer.exe /root,C:\\"); return 0; }
        if (PtInRect(&g_rc_ql[1], pt)) { bridge_exec("xterm -title \"satOS Terminal\""); return 0; }
        if (PtInRect(&g_rc_ql[2], pt)) { bridge_open_url("https://sat.do/"); return 0; }
        if (PtInRect(&g_rc_ql[3], pt)) { bridge_exec("/usr/local/bin/satos-zone-launcher"); return 0; }

        if (PtInRect(&g_rc_radio_btn, pt)) {
            bridge_radio_toggle();
            bridge_get_status(&g_status);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (PtInRect(&g_rc_tray_clock, pt)) {
            launch_win32("C:\\satOS\\satos-about.exe");
            return 0;
        }

        for (i = 0; i < g_win_count; i++) {
            if (PtInRect(&g_rc_tasks[i], pt)) {
                if (g_wins[i].active && !g_wins[i].minimized) {
                    bridge_window_action("minimize", g_wins[i].xid);
                } else {
                    bridge_window_action("focus", g_wins[i].xid);
                }
                return 0;
            }
        }
        return 0;
    }

    case WM_RBUTTONUP: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        int i;
        if (PtInRect(&g_rc_radio_btn, pt)) {
            bridge_open_url("https://str8do.pe/radio");
            return 0;
        }
        for (i = 0; i < g_win_count; i++) {
            if (PtInRect(&g_rc_tasks[i], pt)) {
                POINT spt;
                HMENU hm = CreatePopupMenu();
                int cmd;
                GetCursorPos(&spt);
                AppendMenuA(hm, MF_STRING, IDM_WIN_FOCUS,    "Restore / Focus");
                AppendMenuA(hm, MF_STRING, IDM_WIN_MINIMIZE, "Minimize");
                AppendMenuA(hm, MF_SEPARATOR, 0, NULL);
                AppendMenuA(hm, MF_STRING, IDM_WIN_CLOSE,    "Close");
                cmd = TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, spt.x, spt.y, 0, hwnd, NULL);
                DestroyMenu(hm);
                if (cmd == IDM_WIN_FOCUS) bridge_window_action("focus", g_wins[i].xid);
                else if (cmd == IDM_WIN_MINIMIZE) bridge_window_action("minimize", g_wins[i].xid);
                else if (cmd == IDM_WIN_CLOSE) bridge_window_action("close", g_wins[i].xid);
                return 0;
            }
        }
        return 0;
    }
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static void apply_vol_from_y(int my) {
    int h = g_rc_vol_track.bottom - g_rc_vol_track.top;
    int pct;
    if (h <= 0) return;
    pct = 100 - ((my - g_rc_vol_track.top) * 100) / h;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    bridge_set_volume_abs(pct);
    g_status.volume = pct;
    g_status.muted = 0;
    InvalidateRect(g_hwnd_vol, NULL, FALSE);
    InvalidateRect(g_hwnd_taskbar, NULL, FALSE);
}

static LRESULT CALLBACK vol_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, r, knob;
        char txt[24];
        int ky;

        GetClientRect(hwnd, &rc);
        satos_draw_3d_box(hdc, &rc, FALSE, g_theme.face);
        SelectObject(hdc, g_font_ui);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, g_theme.text);

        r.left = 4; r.top = 4; r.right = rc.right - 4; r.bottom = 22;
        _snprintf(txt, sizeof(txt) - 1, "Vol %d%%", g_status.volume);
        txt[sizeof(txt) - 1] = '\0';
        DrawTextA(hdc, txt, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        g_rc_vol_track.left = 30;
        g_rc_vol_track.top = 26;
        g_rc_vol_track.right = 44;
        g_rc_vol_track.bottom = 122;
        satos_draw_3d_box(hdc, &g_rc_vol_track, TRUE, RGB(192, 192, 192));

        ky = g_rc_vol_track.bottom - ((g_status.volume * (g_rc_vol_track.bottom - g_rc_vol_track.top)) / 100);
        knob.left = 22; knob.top = ky - 5; knob.right = 52; knob.bottom = ky + 5;
        satos_draw_3d_box(hdc, &knob, FALSE, g_theme.face);

        g_rc_vol_mute.left = 8;
        g_rc_vol_mute.top = 130;
        g_rc_vol_mute.right = rc.right - 8;
        g_rc_vol_mute.bottom = rc.bottom - 6;
        satos_draw_3d_box(hdc, &g_rc_vol_mute, g_status.muted != 0, g_theme.face);
        DrawTextA(hdc, g_status.muted ? "Unmute" : "Mute", -1, &g_rc_vol_mute, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        if (PtInRect(&g_rc_vol_mute, pt)) {
            bridge_set_volume(0, 1);
            bridge_get_status(&g_status);
            InvalidateRect(hwnd, NULL, FALSE);
            InvalidateRect(g_hwnd_taskbar, NULL, FALSE);
            return 0;
        }
        if (pt.y >= g_rc_vol_track.top - 6 && pt.y <= g_rc_vol_track.bottom + 6) {
            g_vol_dragging = 1;
            SetCapture(hwnd);
            apply_vol_from_y(pt.y);
            return 0;
        }
        return 0;
    }

    case WM_MOUSEMOVE:
        if (g_vol_dragging) apply_vol_from_y(GET_Y_LPARAM(lp));
        return 0;

    case WM_LBUTTONUP:
        if (g_vol_dragging) {
            g_vol_dragging = 0;
            ReleaseCapture();
        }
        return 0;

    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) {
            close_vol_popup();
            return 0;
        }
        break;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static int start_row_at_y(int my, int *out_top) {
    int i, y = 4;
    for (i = 0; i < NUM_START_MAIN; i++) {
        int h = (g_start_main[i].kind == ACT_SEP) ? 9 : 28;
        if (my >= y && my < y + h) {
            if (out_top) *out_top = y;
            return (g_start_main[i].kind == ACT_SEP) ? -1 : i;
        }
        y += h;
    }
    return -1;
}

static LRESULT CALLBACK start_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, bar, r;
        int i, y = 4;

        GetClientRect(hwnd, &rc);
        satos_draw_3d_box(hdc, &rc, FALSE, g_theme.face);

        bar.left = 3; bar.top = 3; bar.right = 27; bar.bottom = rc.bottom - 3;
        satos_fill_gradient_v(hdc, &bar, g_theme.banner_top, g_theme.banner_bot);
        SelectObject(hdc, g_font_vert);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutA(hdc, 6, bar.bottom - 10, SATOS_TITLE_SHORT, (int)strlen(SATOS_TITLE_SHORT));

        SelectObject(hdc, g_font_ui);
        for (i = 0; i < NUM_START_MAIN; i++) {
            if (g_start_main[i].kind == ACT_SEP) {
                RECT sep = { 32, y + 4, rc.right - 6, y + 6 };
                DrawEdge(hdc, &sep, EDGE_ETCHED, BF_TOP);
                y += 9;
                continue;
            }
            r.left = 30; r.top = y; r.right = rc.right - 4; r.bottom = y + 28;
            if (i == g_hover_main) {
                HBRUSH br = CreateSolidBrush(g_theme.highlight_bg);
                FillRect(hdc, &r, br);
                DeleteObject(br);
                SetTextColor(hdc, g_theme.highlight_text);
            } else {
                SetTextColor(hdc, g_theme.text);
            }
            {
                RECT tr = r;
                tr.left += 10;
                DrawTextA(hdc, g_start_main[i].label, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                if (g_start_main[i].kind == ACT_SUBMENU) {
                    tr.right -= 8;
                    DrawTextA(hdc, ">", -1, &tr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
                }
            }
            y += 28;
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_MOUSEMOVE: {
        int row_top = 0;
        int row = start_row_at_y(GET_Y_LPARAM(lp), &row_top);
        if (row != g_hover_main) {
            RECT wr;
            g_hover_main = row;
            InvalidateRect(hwnd, NULL, FALSE);
            GetWindowRect(hwnd, &wr);
            if (row >= 0 && g_start_main[row].kind == ACT_SUBMENU) {
                open_submenu(g_start_main[row].sub_id, wr.top + row_top);
            } else {
                g_active_sub = 0;
                ShowWindow(g_hwnd_sub, SW_HIDE);
            }
        }
        return 0;
    }

    case WM_LBUTTONUP: {
        int row_top = 0;
        int row = start_row_at_y(GET_Y_LPARAM(lp), &row_top);
        if (row >= 0) {
            if (g_start_main[row].kind == ACT_SUBMENU) {
                RECT wr;
                GetWindowRect(hwnd, &wr);
                open_submenu(g_start_main[row].sub_id, wr.top + row_top);
            } else {
                execute_action(g_start_main[row].kind, g_start_main[row].arg);
            }
        }
        return 0;
    }

    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) {
            close_start_menu();
            return 0;
        }
        break;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK sub_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, r;
        int count = get_submenu_count(g_active_sub);
        int i;

        GetClientRect(hwnd, &rc);
        satos_draw_3d_box(hdc, &rc, FALSE, g_theme.face);
        SelectObject(hdc, g_font_ui);
        SetBkMode(hdc, TRANSPARENT);
        for (i = 0; i < count; i++) {
            const char *lbl = NULL, *arg = NULL;
            MenuActionKind kind = ACT_NONE;
            get_submenu_item(g_active_sub, i, &lbl, &kind, &arg);
            r.left = 4; r.top = 4 + i * 24; r.right = rc.right - 4; r.bottom = r.top + 24;
            if (i == g_hover_sub) {
                HBRUSH br = CreateSolidBrush(g_theme.highlight_bg);
                FillRect(hdc, &r, br);
                DeleteObject(br);
                SetTextColor(hdc, g_theme.highlight_text);
            } else {
                SetTextColor(hdc, g_theme.text);
            }
            r.left += 8;
            DrawTextA(hdc, lbl ? lbl : "", -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_MOUSEMOVE: {
        int idx = (GET_Y_LPARAM(lp) - 4) / 24;
        int count = get_submenu_count(g_active_sub);
        if (idx < 0 || idx >= count) idx = -1;
        if (idx != g_hover_sub) {
            g_hover_sub = idx;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }

    case WM_LBUTTONUP: {
        int idx = (GET_Y_LPARAM(lp) - 4) / 24;
        int count = get_submenu_count(g_active_sub);
        if (idx >= 0 && idx < count) {
            const char *lbl = NULL, *arg = NULL;
            MenuActionKind kind = ACT_NONE;
            get_submenu_item(g_active_sub, idx, &lbl, &kind, &arg);
            execute_action(kind, arg);
        }
        return 0;
    }
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    WNDCLASSA wc;
    MSG msg;

    (void)hPrev; (void)lpCmd; (void)nShow;
    g_hinst = hInst;
    bridge_init();
    g_screen_w = GetSystemMetrics(SM_CXSCREEN);
    g_screen_h = GetSystemMetrics(SM_CYSCREEN);
    if (g_screen_w < 640) g_screen_w = 1024;
    if (g_screen_h < 480) g_screen_h = 768;

    g_font_ui = CreateFontA(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                            ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");
    g_font_bold = CreateFontA(-12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                              ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");
    g_font_vert = CreateFontA(-15, 0, 900, 900, FW_BOLD, FALSE, FALSE, FALSE,
                              ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma");

    reload_theme_and_wallpaper();
    bridge_get_status(&g_status);
    refresh_desktop_items();

    memset(&wc, 0, sizeof(wc));
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = desktop_wnd_proc;
    wc.lpszClassName = "SATOS_DESKTOP";
    RegisterClassA(&wc);

    wc.style = 0;
    wc.lpfnWndProc = taskbar_wnd_proc;
    wc.lpszClassName = "SATOS_TASKBAR";
    RegisterClassA(&wc);

    wc.lpfnWndProc = start_wnd_proc;
    wc.lpszClassName = "SATOS_STARTMENU";
    RegisterClassA(&wc);

    wc.lpfnWndProc = sub_wnd_proc;
    wc.lpszClassName = "SATOS_SUBMENU";
    RegisterClassA(&wc);

    wc.lpfnWndProc = vol_wnd_proc;
    wc.lpszClassName = "SATOS_VOLPOPUP";
    RegisterClassA(&wc);

    g_hwnd_desktop = CreateWindowExA(
        WS_EX_TOOLWINDOW, "SATOS_DESKTOP", "satOS Desktop",
        WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN,
        0, 0, g_screen_w, g_screen_h - TASKBAR_HEIGHT, NULL, NULL, hInst, NULL);

    g_hwnd_taskbar = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "SATOS_TASKBAR", "satOS Taskbar",
        WS_POPUP | WS_VISIBLE,
        0, g_screen_h - TASKBAR_HEIGHT, g_screen_w, TASKBAR_HEIGHT,
        NULL, NULL, hInst, NULL);

    g_hwnd_start = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "SATOS_STARTMENU", "satOS StartMenu",
        WS_POPUP, 2, g_screen_h - TASKBAR_HEIGHT - 290, 228, 290,
        NULL, NULL, hInst, NULL);

    g_hwnd_sub = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "SATOS_SUBMENU", "satOS SubMenu",
        WS_POPUP, 228, 200, 224, 160,
        NULL, NULL, hInst, NULL);

    g_hwnd_vol = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "SATOS_VOLPOPUP", "satOS Volume",
        WS_POPUP, g_screen_w - 140, g_screen_h - TASKBAR_HEIGHT - 160, 74, 158,
        NULL, NULL, hInst, NULL);

    RegisterHotKey(g_hwnd_taskbar, 1, MOD_CONTROL, VK_ESCAPE);
    RegisterHotKey(g_hwnd_taskbar, 2, MOD_ALT, VK_F2);

    SetWindowPos(g_hwnd_desktop, HWND_BOTTOM, 0, 0, g_screen_w, g_screen_h - TASKBAR_HEIGHT, SWP_NOACTIVATE);
    bridge_set_strut("satOS Taskbar", TASKBAR_HEIGHT);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    clear_dynamic_icons();
    bridge_cleanup();
    return 0;
}
