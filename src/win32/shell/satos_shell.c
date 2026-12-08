/*
 * satos_shell.c - Authentic Win32 Desktop, Taskbar, Start Menu & System Tray for satOS 0.4
 *
 * Uses genuine ReactOS icon DLLs (ExtractIconExA), real .ico resources,
 * native Wine uxtheme.dll (.msstyles) rendering, Tahoma 8pt typography,
 * and synchronized Windows 95 / 98 / 2000 / XP / Modern themes.
 */

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "bridge_client.h"
#include "satos_brand.h"
#include "satos_theme.h"

#define TASKBAR_HEIGHT 30
#define ICON_CELL_W    78
#define ICON_CELL_H    76
#define MAX_DESKTOP_ICONS 48
#define MAX_SUB_ITEMS     24

#define TIMER_POLL_WINDOWS 101
#define TIMER_POLL_STATUS  102
#define TIMER_POLL_DESKTOP 103
#define IDC_RENAME_EDIT    601

#define CMD_CTX_OPEN        2001
#define CMD_CTX_RENAME      2002
#define CMD_CTX_DELETE      2003
#define CMD_CTX_EMPTY_TRASH 2004
#define CMD_CTX_THEMES      2005
#define CMD_CTX_REFRESH     2006
#define CMD_CTX_NEW_FOLDER  2007
#define CMD_CTX_NEW_TEXT    2008
#define CMD_CTX_TERMINAL    2009
#define CMD_CTX_STORE       2010

typedef struct {
    char label[64];
    char action_type[16]; /* "wine", "linux", "url", "file", "dir", "trash" */
    char target[MAX_PATH];
    char disk_name[128];
    int icon_slot;        /* SatosIconId */
    HICON custom_icon;
    int pos_x;
    int pos_y;
    int is_dynamic;
} DesktopIcon;

typedef struct {
    char label[64];
    int id;
    int icon_slot;
    int is_sep;
    int has_sub;
} MenuItem;

typedef struct {
    char label[96];
    char type[16];
    char target[256];
    int icon_slot;
} SubMenuItem;

static HINSTANCE g_hinst;
static HWND g_hwnd_desktop = NULL;
static HWND g_hwnd_taskbar = NULL;
static HWND g_hwnd_startmenu = NULL;
static HWND g_hwnd_submenu = NULL;
static HWND g_hwnd_vol = NULL;
static HWND g_hwnd_rename = NULL;

static int g_screen_w = 1024;
static int g_screen_h = 768;

static SatosTheme g_theme;
static SatosUxTheme g_ux;
static SatosIconCache g_icons;
static HBITMAP g_wallpaper = NULL;
static int g_wp_w = 0, g_wp_h = 0;

static HFONT g_font_ui = NULL;
static HFONT g_font_bold = NULL;
static HFONT g_font_banner = NULL;

static SatosWinEntry g_windows[32];
static int g_win_count = 0;
static SatosAppEntry g_linux_apps[24];
static int g_linux_app_count = 0;
static SatosSysStatus g_status;

static DesktopIcon g_dicons[MAX_DESKTOP_ICONS];
static int g_dicon_count = 0;
static int g_selected_icon = -1;
static int g_rename_idx = -1;

static int g_dragging = 0;
static int g_drag_idx = -1;
static int g_drag_moved = 0;
static POINT g_drag_start;
static int g_drag_orig_x = 0, g_drag_orig_y = 0;

static int g_start_open = 0;
static int g_hover_menu = -1;
static int g_hover_sub = -1;
static int g_active_sub_id = 0;
static int g_hover_ql = -1;

static SubMenuItem g_sub_items[MAX_SUB_ITEMS];
static int g_sub_count = 0;

static RECT g_rc_start;
static RECT g_rc_ql[6];
static RECT g_rc_winbtns[32];
static RECT g_rc_tray_net;
static RECT g_rc_tray_vol;
static RECT g_rc_tray_box;

static const MenuItem g_start_items[] = {
    { "Programs",           10, ICO_PROGRAMS, 0, 1 },
    { "Linux Applications", 11, ICO_APP_GENERIC, 0, 1 },
    { "sat.do Ecosystem",   12, ICO_WEB,      0, 1 },
    { "Settings",           13, ICO_CONTROL,  0, 1 },
    { "",                    0, 0,            1, 0 },
    { "Software Center",    18, ICO_STORE,    0, 0 },
    { "Run...",             14, ICO_RUN,      0, 0 },
    { "About satOS",        15, ICO_INFO,     0, 0 },
    { "",                    0, 0,            1, 0 },
    { "Reboot",             16, ICO_REBOOT,   0, 0 },
    { "Shut Down...",       17, ICO_SHUTDOWN, 0, 0 },
};
static const int g_start_count = (int)(sizeof(g_start_items) / sizeof(g_start_items[0]));

static void get_desktop_dir(char *out, size_t sz) {
    const char *up = getenv("USERPROFILE");
    if (up && up[0]) _snprintf(out, sz - 1, "%s\\Desktop", up);
    else _snprintf(out, sz - 1, "C:\\users\\satos\\Desktop");
    out[sz - 1] = '\0';
}

static void get_pos_ini_path(char *out, size_t sz) {
    const char *up = getenv("USERPROFILE");
    if (up && up[0]) _snprintf(out, sz - 1, "%s\\.satos-desktop-pos.ini", up);
    else _snprintf(out, sz - 1, "C:\\users\\satos\\.satos-desktop-pos.ini");
    out[sz - 1] = '\0';
}

static void sanitize_ini_key(const char *label, char *out, size_t sz) {
    size_t i = 0;
    for (; label[i] && i + 1 < sz; i++) {
        char c = label[i];
        out[i] = (isalnum((unsigned char)c) || c == '_' || c == '-' || c == '.') ? c : '_';
    }
    out[i] = '\0';
}

static void save_icon_position(const DesktopIcon *ic) {
    char ini[MAX_PATH], key[96], val[64];
    get_pos_ini_path(ini, sizeof(ini));
    sanitize_ini_key(ic->is_dynamic ? ic->disk_name : ic->label, key, sizeof(key));
    _snprintf(val, sizeof(val) - 1, "%d,%d", ic->pos_x, ic->pos_y);
    val[sizeof(val) - 1] = '\0';
    WritePrivateProfileStringA("Positions", key, val, ini);
}

static int load_icon_position(const DesktopIcon *ic, int *x, int *y) {
    char ini[MAX_PATH], key[96], buf[64] = "";
    int lx = 0, ly = 0;
    get_pos_ini_path(ini, sizeof(ini));
    sanitize_ini_key(ic->is_dynamic ? ic->disk_name : ic->label, key, sizeof(key));
    GetPrivateProfileStringA("Positions", key, "", buf, sizeof(buf), ini);
    if (sscanf(buf, "%d,%d", &lx, &ly) == 2 && lx >= 0 && ly >= 0 && lx < g_screen_w - 32 && ly < g_screen_h - TASKBAR_HEIGHT - 32) {
        *x = lx; *y = ly;
        return 1;
    }
    return 0;
}

static void launch_win32_exe(const char *path, const char *args) {
    ShellExecuteA(NULL, "open", path, args, NULL, SW_SHOWNORMAL);
}

static void execute_action(const char *type, const char *target) {
    if (strcmp(type, "wine") == 0) {
        launch_win32_exe(target, NULL);
    } else if (strcmp(type, "linux") == 0) {
        bridge_exec(target);
    } else if (strcmp(type, "url") == 0) {
        bridge_open_url(target);
    } else if (strcmp(type, "file") == 0) {
        const char *ext = strrchr(target, '.');
        if (ext && (_stricmp(ext, ".exe") == 0 || _stricmp(ext, ".msi") == 0 || _stricmp(ext, ".bat") == 0)) {
            launch_win32_exe(target, NULL);
        } else {
            launch_win32_exe("C:\\satOS\\reactos\\notepad.exe", target);
        }
    } else if (strcmp(type, "dir") == 0) {
        char cmd[512];
        _snprintf(cmd, sizeof(cmd) - 1, "pcmanfm \"$HOME/Desktop/%s\"", target);
        cmd[sizeof(cmd) - 1] = '\0';
        bridge_exec(cmd);
    } else if (strcmp(type, "trash") == 0) {
        bridge_exec("mkdir -p \"$HOME/.local/share/Trash/files\" && pcmanfm \"$HOME/.local/share/Trash/files\"");
    }
}

static void reload_wallpaper(void) {
    if (g_wallpaper) { DeleteObject(g_wallpaper); g_wallpaper = NULL; }
    g_wp_w = 0; g_wp_h = 0;
    if (g_theme.wallpaper[0] && _stricmp(g_theme.wallpaper_mode, "solid") != 0) {
        g_wallpaper = (HBITMAP)LoadImageA(NULL, g_theme.wallpaper, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
        if (g_wallpaper) {
            BITMAP bm;
            if (GetObjectA(g_wallpaper, sizeof(bm), &bm)) {
                g_wp_w = bm.bmWidth;
                g_wp_h = bm.bmHeight;
            }
        }
    }
}

static void free_desktop_icons(void) {
    int i;
    for (i = 0; i < g_dicon_count; i++) {
        if (g_dicons[i].custom_icon) {
            DestroyIcon(g_dicons[i].custom_icon);
            g_dicons[i].custom_icon = NULL;
        }
    }
    g_dicon_count = 0;
}

static void add_desktop_icon(const char *label, const char *type, const char *target, int icon_slot, HICON custom, int is_dyn, const char *disk_name) {
    int rows_per_col, col, row, idx;
    DesktopIcon *ic;
    if (g_dicon_count >= MAX_DESKTOP_ICONS) return;
    idx = g_dicon_count++;
    ic = &g_dicons[idx];
    memset(ic, 0, sizeof(*ic));
    _snprintf(ic->label, sizeof(ic->label) - 1, "%s", label);
    _snprintf(ic->action_type, sizeof(ic->action_type) - 1, "%s", type);
    _snprintf(ic->target, sizeof(ic->target) - 1, "%s", target);
    if (disk_name) _snprintf(ic->disk_name, sizeof(ic->disk_name) - 1, "%s", disk_name);
    ic->icon_slot = icon_slot;
    ic->custom_icon = custom;
    ic->is_dynamic = is_dyn;

    rows_per_col = (g_screen_h - TASKBAR_HEIGHT - 20) / ICON_CELL_H;
    if (rows_per_col < 1) rows_per_col = 1;
    col = idx / rows_per_col;
    row = idx % rows_per_col;
    ic->pos_x = 12 + col * (ICON_CELL_W + 6);
    ic->pos_y = 12 + row * ICON_CELL_H;
    load_icon_position(ic, &ic->pos_x, &ic->pos_y);
}

static void populate_desktop_icons(void) {
    char desk_dir[MAX_PATH], pattern[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE hfind;

    free_desktop_icons();

    /* Clean, uncluttered authentic Windows left-column desktop icons */
    add_desktop_icon("My Computer",     "linux", "pcmanfm /",                                      ICO_COMPUTER, NULL, 0, NULL);
    add_desktop_icon("My Documents",    "linux", "pcmanfm \"$HOME/Documents\"",                    ICO_DOCUMENTS, NULL, 0, NULL);
    add_desktop_icon("Recycle Bin",     "trash", "",                                               g_status.trash_count > 0 ? ICO_RECYCLE_FULL : ICO_RECYCLE_EMPTY, NULL, 0, NULL);
    add_desktop_icon("Control Panel",   "wine",  "C:\\satOS\\satos-control.exe",                   ICO_CONTROL, NULL, 0, NULL);
    add_desktop_icon("Software Center", "wine",  "C:\\satOS\\satos-store.exe",                     ICO_STORE, NULL, 0, NULL);
    add_desktop_icon("MSN Gaming Zone", "linux", "/usr/local/bin/satos-zone-launcher",             ICO_ZONE, NULL, 0, NULL);
    if (g_status.is_live) {
        add_desktop_icon("Install satOS", "wine", "C:\\satOS\\satos-setup.exe",                    ICO_SETUP, NULL, 0, NULL);
    }

    /* Dynamically scan ~/Desktop for user files, folders, and Win32 executables */
    get_desktop_dir(desk_dir, sizeof(desk_dir));
    _snprintf(pattern, sizeof(pattern) - 1, "%s\\*", desk_dir);
    pattern[sizeof(pattern) - 1] = '\0';
    hfind = FindFirstFileA(pattern, &fd);
    if (hfind != INVALID_HANDLE_VALUE) {
        do {
            char full[MAX_PATH];
            HICON extracted = NULL;
            if (fd.cFileName[0] == '.') continue;
            _snprintf(full, sizeof(full) - 1, "%s\\%s", desk_dir, fd.cFileName);
            full[sizeof(full) - 1] = '\0';
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                add_desktop_icon(fd.cFileName, "dir", fd.cFileName, ICO_FOLDER, NULL, 1, fd.cFileName);
            } else {
                const char *ext = strrchr(fd.cFileName, '.');
                int slot = ICO_FILE_TXT;
                if (ext && _stricmp(ext, ".exe") == 0) {
                    slot = ICO_APP_GENERIC;
                    ExtractIconExA(full, 0, &extracted, NULL, 1);
                }
                add_desktop_icon(fd.cFileName, "file", full, slot, extracted, 1, fd.cFileName);
            }
        } while (FindNextFileA(hfind, &fd) && g_dicon_count < MAX_DESKTOP_ICONS);
        FindClose(hfind);
    }

    if (g_selected_icon >= g_dicon_count) g_selected_icon = -1;
}

static void close_popups(void) {
    g_start_open = 0;
    g_active_sub_id = 0;
    g_hover_menu = -1;
    g_hover_sub = -1;
    if (g_hwnd_submenu) ShowWindow(g_hwnd_submenu, SW_HIDE);
    if (g_hwnd_startmenu) ShowWindow(g_hwnd_startmenu, SW_HIDE);
    if (g_hwnd_vol) ShowWindow(g_hwnd_vol, SW_HIDE);
    if (g_hwnd_taskbar) InvalidateRect(g_hwnd_taskbar, NULL, FALSE);
}

static void finish_inline_rename(int commit) {
    if (!g_hwnd_rename) return;
    if (commit && g_rename_idx >= 0 && g_rename_idx < g_dicon_count && g_dicons[g_rename_idx].is_dynamic) {
        char new_name[128] = "";
        GetWindowTextA(g_hwnd_rename, new_name, sizeof(new_name));
        if (new_name[0] && strchr(new_name, '/') == NULL && strchr(new_name, '\\') == NULL && strcmp(new_name, g_dicons[g_rename_idx].disk_name) != 0) {
            char desk_dir[MAX_PATH], old_p[MAX_PATH], new_p[MAX_PATH];
            get_desktop_dir(desk_dir, sizeof(desk_dir));
            _snprintf(old_p, sizeof(old_p) - 1, "%s\\%s", desk_dir, g_dicons[g_rename_idx].disk_name);
            _snprintf(new_p, sizeof(new_p) - 1, "%s\\%s", desk_dir, new_name);
            old_p[sizeof(old_p) - 1] = '\0'; new_p[sizeof(new_p) - 1] = '\0';
            if (MoveFileA(old_p, new_p)) {
                populate_desktop_icons();
            }
        }
    }
    DestroyWindow(g_hwnd_rename);
    g_hwnd_rename = NULL;
    g_rename_idx = -1;
    if (g_hwnd_desktop) InvalidateRect(g_hwnd_desktop, NULL, FALSE);
}

static void start_inline_rename(int idx) {
    DesktopIcon *ic;
    if (idx < 0 || idx >= g_dicon_count || !g_dicons[idx].is_dynamic) return;
    finish_inline_rename(0);
    ic = &g_dicons[idx];
    g_rename_idx = idx;
    g_hwnd_rename = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", ic->disk_name,
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_CENTER,
        ic->pos_x - 2, ic->pos_y + 44, ICON_CELL_W + 4, 20,
        g_hwnd_desktop, (HMENU)(INT_PTR)IDC_RENAME_EDIT, g_hinst, NULL
    );
    SendMessageA(g_hwnd_rename, WM_SETFONT, (WPARAM)g_font_ui, TRUE);
    SendMessageA(g_hwnd_rename, EM_SETSEL, 0, -1);
    SetFocus(g_hwnd_rename);
}

static void add_sub(const char *label, const char *type, const char *target, int icon_slot) {
    if (g_sub_count >= MAX_SUB_ITEMS) return;
    _snprintf(g_sub_items[g_sub_count].label, sizeof(g_sub_items[g_sub_count].label) - 1, "%s", label);
    _snprintf(g_sub_items[g_sub_count].type, sizeof(g_sub_items[g_sub_count].type) - 1, "%s", type);
    _snprintf(g_sub_items[g_sub_count].target, sizeof(g_sub_items[g_sub_count].target) - 1, "%s", target);
    g_sub_items[g_sub_count].icon_slot = icon_slot;
    g_sub_count++;
}

static void open_submenu_for(int menu_id, int item_y_screen) {
    int i, sub_h, sub_y, sub_w = 216;
    g_sub_count = 0;
    g_active_sub_id = menu_id;
    g_hover_sub = -1;

    if (menu_id == 10) {
        add_sub("Paint",            "wine",  "C:\\satOS\\reactos\\mspaint.exe", ICO_PAINT);
        add_sub("Calculator",       "wine",  "C:\\satOS\\reactos\\calc.exe",    ICO_CALC);
        add_sub("Notepad",          "wine",  "C:\\satOS\\reactos\\notepad.exe", ICO_NOTEPAD);
        add_sub("WordPad",          "wine",  "C:\\satOS\\reactos\\wordpad.exe", ICO_NOTEPAD);
        add_sub("Solitaire",        "wine",  "C:\\satOS\\reactos\\sol.exe",     ICO_SOL);
        add_sub("Spider Solitaire", "wine",  "C:\\satOS\\reactos\\spider.exe",  ICO_SOL);
        add_sub("Minesweeper",      "wine",  "C:\\satOS\\reactos\\winmine.exe", ICO_WINMINE);
        add_sub("Character Map",    "wine",  "C:\\satOS\\reactos\\charmap.exe", ICO_FILE_TXT);
        add_sub("Task Manager",     "wine",  "C:\\satOS\\reactos\\taskmgr.exe", ICO_TASKMGR);
        add_sub("Command Prompt",   "wine",  "C:\\satOS\\reactos\\ros-cmd.exe", ICO_TERMINAL);
    } else if (menu_id == 11) {
        if (g_linux_app_count == 0) {
            g_linux_app_count = bridge_get_apps(g_linux_apps, 20);
        }
        add_sub("Linux Terminal",   "linux", "xterm -title \"satOS Terminal\"", ICO_TERMINAL);
        add_sub("File Manager",     "linux", "pcmanfm",                         ICO_FOLDER);
        add_sub("Firefox Browser",  "linux", "firefox-esr",                     ICO_WEB);
        for (i = 0; i < g_linux_app_count && g_sub_count < MAX_SUB_ITEMS; i++) {
            add_sub(g_linux_apps[i].name, "linux", g_linux_apps[i].exec_cmd, ICO_APP_GENERIC);
        }
    } else if (menu_id == 12) {
        add_sub("MSN Gaming Zone",  "linux", "/usr/local/bin/satos-zone-launcher", ICO_ZONE);
        add_sub("str8do.pe Music",  "url",   "https://str8do.pe/",                 ICO_STR8DOPE);
        add_sub("str8do.pe Radio",  "url",   "https://str8do.pe/radio",            ICO_RADIO);
        add_sub("str8do.pe TV",     "url",   "https://str8do.pe/tv",               ICO_TV);
        add_sub("sat.do Portal",    "url",   "https://sat.do/",                    ICO_WEB);
        add_sub("sat.do Status",    "url",   "https://status.sat.do/",             ICO_INFO);
    } else if (menu_id == 13) {
        add_sub("Themes & Display...", "wine", "C:\\satOS\\satos-control.exe",     ICO_DISPLAY);
        add_sub("Control Panel",       "wine", "C:\\satOS\\satos-control.exe",     ICO_CONTROL);
        add_sub("Software Center",     "wine", "C:\\satOS\\satos-store.exe",       ICO_STORE);
        add_sub("Install satOS...",    "wine", "C:\\satOS\\satos-setup.exe",       ICO_SETUP);
        add_sub("Wine Configuration",  "wine", "winecfg.exe",                      ICO_RUN);
    } else {
        ShowWindow(g_hwnd_submenu, SW_HIDE);
        return;
    }

    sub_h = g_sub_count * 24 + 8;
    sub_y = item_y_screen;
    if (sub_y + sub_h > g_screen_h - TASKBAR_HEIGHT) {
        sub_y = g_screen_h - TASKBAR_HEIGHT - sub_h;
    }
    if (sub_y < 4) sub_y = 4;
    SetWindowPos(g_hwnd_submenu, HWND_TOPMOST, 224, sub_y, sub_w, sub_h, SWP_SHOWWINDOW);
    InvalidateRect(g_hwnd_submenu, NULL, FALSE);
}

static void toggle_start_menu(void) {
    if (g_start_open) {
        close_popups();
        return;
    }
    close_popups();
    g_start_open = 1;
    {
        int i, h = 8;
        for (i = 0; i < g_start_count; i++) h += g_start_items[i].is_sep ? 9 : 26;
        SetWindowPos(g_hwnd_startmenu, HWND_TOPMOST, 2, g_screen_h - TASKBAR_HEIGHT - h, 222, h, SWP_SHOWWINDOW);
        SetForegroundWindow(g_hwnd_startmenu);
    }
    InvalidateRect(g_hwnd_startmenu, NULL, FALSE);
    InvalidateRect(g_hwnd_taskbar, NULL, FALSE);
}

static void toggle_volume_popup(void) {
    if (IsWindowVisible(g_hwnd_vol)) {
        ShowWindow(g_hwnd_vol, SW_HIDE);
        return;
    }
    close_popups();
    SetWindowPos(g_hwnd_vol, HWND_TOPMOST, g_screen_w - 104, g_screen_h - TASKBAR_HEIGHT - 168, 96, 166, SWP_SHOWWINDOW);
    SetForegroundWindow(g_hwnd_vol);
    InvalidateRect(g_hwnd_vol, NULL, FALSE);
}

static void show_desktop_context_menu(HWND hwnd, int sx, int sy, int hit_idx) {
    HMENU hm = CreatePopupMenu();
    int cmd;
    if (hit_idx >= 0) {
        AppendMenuA(hm, MF_STRING, CMD_CTX_OPEN, "Open");
        if (strcmp(g_dicons[hit_idx].action_type, "trash") == 0) {
            AppendMenuA(hm, MF_SEPARATOR, 0, NULL);
            AppendMenuA(hm, MF_STRING | (g_status.trash_count == 0 ? MF_GRAYED : 0), CMD_CTX_EMPTY_TRASH, "Empty Recycle Bin");
        } else if (g_dicons[hit_idx].is_dynamic) {
            AppendMenuA(hm, MF_SEPARATOR, 0, NULL);
            AppendMenuA(hm, MF_STRING, CMD_CTX_RENAME, "Rename\tF2");
            AppendMenuA(hm, MF_STRING, CMD_CTX_DELETE, "Delete to Recycle Bin");
        }
    } else {
        AppendMenuA(hm, MF_STRING, CMD_CTX_REFRESH, "Refresh");
        AppendMenuA(hm, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hm, MF_STRING, CMD_CTX_NEW_FOLDER, "New Folder");
        AppendMenuA(hm, MF_STRING, CMD_CTX_NEW_TEXT, "New Text Document");
        AppendMenuA(hm, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hm, MF_STRING, CMD_CTX_TERMINAL, "Open Command Prompt");
        AppendMenuA(hm, MF_STRING, CMD_CTX_STORE, "Software Center");
        AppendMenuA(hm, MF_SEPARATOR, 0, NULL);
        AppendMenuA(hm, MF_STRING, CMD_CTX_THEMES, "Properties (Windows Themes)...");
    }

    SetForegroundWindow(hwnd);
    cmd = TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, sx, sy, 0, hwnd, NULL);
    DestroyMenu(hm);

    if (cmd == CMD_CTX_OPEN && hit_idx >= 0) {
        execute_action(g_dicons[hit_idx].action_type, g_dicons[hit_idx].target);
    } else if (cmd == CMD_CTX_RENAME && hit_idx >= 0) {
        start_inline_rename(hit_idx);
    } else if (cmd == CMD_CTX_DELETE && hit_idx >= 0 && g_dicons[hit_idx].is_dynamic) {
        if (bridge_trash_move(g_dicons[hit_idx].disk_name)) {
            bridge_get_status(&g_status);
            populate_desktop_icons();
            InvalidateRect(hwnd, NULL, FALSE);
        }
    } else if (cmd == CMD_CTX_EMPTY_TRASH) {
        if (bridge_trash_empty()) {
            bridge_get_status(&g_status);
            populate_desktop_icons();
            InvalidateRect(hwnd, NULL, FALSE);
        }
    } else if (cmd == CMD_CTX_THEMES) {
        launch_win32_exe("C:\\satOS\\satos-control.exe", NULL);
    } else if (cmd == CMD_CTX_STORE) {
        launch_win32_exe("C:\\satOS\\satos-store.exe", NULL);
    } else if (cmd == CMD_CTX_REFRESH) {
        bridge_get_status(&g_status);
        populate_desktop_icons();
        InvalidateRect(hwnd, NULL, FALSE);
    } else if (cmd == CMD_CTX_NEW_FOLDER) {
        char d[MAX_PATH], p[MAX_PATH];
        get_desktop_dir(d, sizeof(d));
        _snprintf(p, sizeof(p) - 1, "%s\\New Folder", d);
        p[sizeof(p) - 1] = '\0';
        CreateDirectoryA(p, NULL);
        populate_desktop_icons();
        InvalidateRect(hwnd, NULL, FALSE);
    } else if (cmd == CMD_CTX_NEW_TEXT) {
        char d[MAX_PATH], p[MAX_PATH];
        HANDLE hf;
        get_desktop_dir(d, sizeof(d));
        _snprintf(p, sizeof(p) - 1, "%s\\New Document.txt", d);
        p[sizeof(p) - 1] = '\0';
        hf = CreateFileA(p, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hf != INVALID_HANDLE_VALUE) CloseHandle(hf);
        populate_desktop_icons();
        InvalidateRect(hwnd, NULL, FALSE);
    } else if (cmd == CMD_CTX_TERMINAL) {
        bridge_exec("xterm -title \"satOS Terminal\"");
    }
}

static int hit_test_desktop_icon(int x, int y) {
    int i;
    for (i = g_dicon_count - 1; i >= 0; i--) {
        RECT r = { g_dicons[i].pos_x, g_dicons[i].pos_y, g_dicons[i].pos_x + ICON_CELL_W, g_dicons[i].pos_y + ICON_CELL_H };
        if (x >= r.left && x < r.right && y >= r.top && y < r.bottom) return i;
    }
    return -1;
}

/* ==================== DESKTOP WINDOW ==================== */
static LRESULT CALLBACK DesktopWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        int i;
        GetClientRect(hwnd, &rc);

        if (g_wallpaper && g_wp_w > 0 && g_wp_h > 0) {
            HDC mem = CreateCompatibleDC(hdc);
            HGDIOBJ old = SelectObject(mem, g_wallpaper);
            if (_stricmp(g_theme.wallpaper_mode, "tile") == 0) {
                int y, x;
                for (y = 0; y < rc.bottom; y += g_wp_h) {
                    for (x = 0; x < rc.right; x += g_wp_w) {
                        BitBlt(hdc, x, y, g_wp_w, g_wp_h, mem, 0, 0, SRCCOPY);
                    }
                }
            } else {
                SetStretchBltMode(hdc, HALFTONE);
                StretchBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, g_wp_w, g_wp_h, SRCCOPY);
            }
            SelectObject(mem, old);
            DeleteDC(mem);
        } else {
            HBRUSH bg = CreateSolidBrush(g_theme.desktop_bg);
            FillRect(hdc, &rc, bg);
            DeleteObject(bg);
        }

        SelectObject(hdc, g_font_ui);
        SetBkMode(hdc, TRANSPARENT);
        for (i = 0; i < g_dicon_count; i++) {
            DesktopIcon *ic = &g_dicons[i];
            int cx = ic->pos_x, cy = ic->pos_y;
            RECT lbl = { cx - 2, cy + 44, cx + ICON_CELL_W + 2, cy + ICON_CELL_H };
            HICON hico = ic->custom_icon ? ic->custom_icon : g_icons.large_ico[ic->icon_slot];

            if (hico) {
                DrawIconEx(hdc, cx + (ICON_CELL_W - 32) / 2, cy + 6, hico, 32, 32, 0, NULL, DI_NORMAL);
            }

            if (i == g_selected_icon) {
                HBRUSH hb = CreateSolidBrush(g_theme.highlight_bg);
                RECT box = { cx + 2, cy + 43, cx + ICON_CELL_W - 2, cy + ICON_CELL_H - 1 };
                FillRect(hdc, &box, hb);
                DeleteObject(hb);
                DrawFocusRect(hdc, &box);
                SetTextColor(hdc, g_theme.highlight_text);
                DrawTextA(hdc, ic->label, -1, &lbl, DT_CENTER | DT_WORDBREAK | DT_END_ELLIPSIS | DT_NOPREFIX);
            } else {
                RECT sh = lbl;
                OffsetRect(&sh, 1, 1);
                SetTextColor(hdc, RGB(0, 0, 0));
                DrawTextA(hdc, ic->label, -1, &sh, DT_CENTER | DT_WORDBREAK | DT_END_ELLIPSIS | DT_NOPREFIX);
                SetTextColor(hdc, RGB(255, 255, 255));
                DrawTextA(hdc, ic->label, -1, &lbl, DT_CENTER | DT_WORDBREAK | DT_END_ELLIPSIS | DT_NOPREFIX);
            }
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        int x = (short)LOWORD(lParam), y = (short)HIWORD(lParam);
        int hit = hit_test_desktop_icon(x, y);
        finish_inline_rename(1);
        close_popups();
        g_selected_icon = hit;
        if (hit >= 0) {
            g_dragging = 1;
            g_drag_idx = hit;
            g_drag_moved = 0;
            g_drag_start.x = x;
            g_drag_start.y = y;
            g_drag_orig_x = g_dicons[hit].pos_x;
            g_drag_orig_y = g_dicons[hit].pos_y;
            SetCapture(hwnd);
        }
        SetFocus(hwnd);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (g_dragging && g_drag_idx >= 0 && g_drag_idx < g_dicon_count) {
            int x = (short)LOWORD(lParam), y = (short)HIWORD(lParam);
            int dx = x - g_drag_start.x, dy = y - g_drag_start.y;
            if (abs(dx) > 5 || abs(dy) > 5) g_drag_moved = 1;
            if (g_drag_moved) {
                int nx = g_drag_orig_x + dx, ny = g_drag_orig_y + dy;
                if (nx < 4) nx = 4;
                if (ny < 4) ny = 4;
                if (nx > g_screen_w - ICON_CELL_W) nx = g_screen_w - ICON_CELL_W;
                if (ny > g_screen_h - TASKBAR_HEIGHT - ICON_CELL_H) ny = g_screen_h - TASKBAR_HEIGHT - ICON_CELL_H;
                g_dicons[g_drag_idx].pos_x = nx;
                g_dicons[g_drag_idx].pos_y = ny;
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        if (g_dragging) {
            ReleaseCapture();
            if (g_drag_moved && g_drag_idx >= 0 && g_drag_idx < g_dicon_count) {
                g_dicons[g_drag_idx].pos_x = ((g_dicons[g_drag_idx].pos_x + 6) / 12) * 12;
                g_dicons[g_drag_idx].pos_y = ((g_dicons[g_drag_idx].pos_y + 6) / 12) * 12;
                save_icon_position(&g_dicons[g_drag_idx]);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            g_dragging = 0;
            g_drag_idx = -1;
        }
        return 0;
    }
    case WM_LBUTTONDBLCLK: {
        int hit = hit_test_desktop_icon((short)LOWORD(lParam), (short)HIWORD(lParam));
        finish_inline_rename(1);
        if (hit >= 0) execute_action(g_dicons[hit].action_type, g_dicons[hit].target);
        return 0;
    }
    case WM_RBUTTONUP: {
        int x = (short)LOWORD(lParam), y = (short)HIWORD(lParam);
        int hit = hit_test_desktop_icon(x, y);
        POINT pt = { x, y };
        finish_inline_rename(1);
        close_popups();
        g_selected_icon = hit;
        InvalidateRect(hwnd, NULL, FALSE);
        ClientToScreen(hwnd, &pt);
        show_desktop_context_menu(hwnd, pt.x, pt.y, hit);
        return 0;
    }
    case WM_KEYDOWN: {
        if (wParam == VK_F2 && g_selected_icon >= 0) {
            start_inline_rename(g_selected_icon);
        } else if (wParam == VK_DELETE && g_selected_icon >= 0 && g_dicons[g_selected_icon].is_dynamic) {
            if (bridge_trash_move(g_dicons[g_selected_icon].disk_name)) {
                bridge_get_status(&g_status);
                populate_desktop_icons();
                InvalidateRect(hwnd, NULL, FALSE);
            }
        } else if (wParam == VK_RETURN && g_selected_icon >= 0) {
            execute_action(g_dicons[g_selected_icon].action_type, g_dicons[g_selected_icon].target);
        } else if (wParam == VK_F5) {
            populate_desktop_icons();
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_SATOS_THEME_CHANGED:
        satos_load_theme(&g_theme);
        reload_wallpaper();
        InvalidateRect(g_hwnd_desktop, NULL, FALSE);
        InvalidateRect(g_hwnd_taskbar, NULL, FALSE);
        return 0;
    case WM_DISPLAYCHANGE:
        g_screen_w = GetSystemMetrics(SM_CXSCREEN);
        g_screen_h = GetSystemMetrics(SM_CYSCREEN);
        SetWindowPos(g_hwnd_desktop, HWND_BOTTOM, 0, 0, g_screen_w, g_screen_h - TASKBAR_HEIGHT, SWP_NOACTIVATE);
        SetWindowPos(g_hwnd_taskbar, HWND_TOPMOST, 0, g_screen_h - TASKBAR_HEIGHT, g_screen_w, TASKBAR_HEIGHT, SWP_NOACTIVATE);
        bridge_set_strut("satOS Taskbar", TASKBAR_HEIGHT);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

/* ==================== TASKBAR WINDOW ==================== */
static LRESULT CALLBACK TaskbarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        SetTimer(hwnd, TIMER_POLL_WINDOWS, 900, NULL);
        SetTimer(hwnd, TIMER_POLL_STATUS, 4000, NULL);
        SetTimer(hwnd, TIMER_POLL_DESKTOP, 5000, NULL);
        return 0;
    case WM_TIMER:
        if (wParam == TIMER_POLL_WINDOWS) {
            g_win_count = bridge_get_windows(g_windows, 32);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wParam == TIMER_POLL_STATUS) {
            int prev_trash = g_status.trash_count;
            bridge_get_status(&g_status);
            if (prev_trash != g_status.trash_count) {
                populate_desktop_icons();
                if (g_hwnd_desktop) InvalidateRect(g_hwnd_desktop, NULL, FALSE);
            }
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wParam == TIMER_POLL_DESKTOP) {
            if (!g_dragging && !g_hwnd_rename) {
                populate_desktop_icons();
                if (g_hwnd_desktop) InvalidateRect(g_hwnd_desktop, NULL, FALSE);
            }
        }
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, sep;
        int x, i, tray_w, avail, btn_w;
        int is_classic = (_stricmp(g_theme.family, "classic") == 0);
        int is_luna = (_stricmp(g_theme.family, "luna") == 0);
        int ux_ok = satos_ux_active(&g_ux);
        HTHEME_DYN ht;
        SYSTEMTIME st;
        char clk[32];
        static const int ql_icons[6] = { ICO_DESKTOP, ICO_FOLDER, ICO_TERMINAL, ICO_WEB, ICO_ZONE, ICO_RADIO };

        GetClientRect(hwnd, &rc);

        /* 1. Taskbar background: real uxtheme TaskBar bitmap when .msstyles is active, classic 3D bar otherwise */
        if (ux_ok) {
            ht = g_ux.open_data(hwnd, L"TaskBar");
            if (ht) {
                g_ux.draw_bg(ht, hdc, 1 /* TBP_BACKGROUNDBOTTOM */, 0, &rc, NULL);
                g_ux.close_data(ht);
            } else {
                satos_fill_gradient_v(hdc, &rc, g_theme.taskbar_top, g_theme.taskbar_bot);
            }
        } else {
            satos_fill_gradient_v(hdc, &rc, g_theme.taskbar_top, g_theme.taskbar_bot);
            if (is_classic) {
                HPEN p_hi = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
                HPEN oldp = (HPEN)SelectObject(hdc, p_hi);
                MoveToEx(hdc, 0, 0, NULL); LineTo(hdc, rc.right, 0);
                SelectObject(hdc, oldp); DeleteObject(p_hi);
            }
        }

        /* 2. Start Button: real uxtheme Start::Button / XP pill / classic Win98 raised 3D button */
        if (is_luna) {
            g_rc_start.left = 0; g_rc_start.top = 0; g_rc_start.right = 88; g_rc_start.bottom = rc.bottom;
        } else {
            g_rc_start.left = 3; g_rc_start.top = 3; g_rc_start.right = 76; g_rc_start.bottom = rc.bottom - 3;
        }
        if (ux_ok && is_luna) {
            ht = g_ux.open_data(hwnd, L"Start::Button");
            if (ht) {
                g_ux.draw_bg(ht, hdc, 1, g_start_open ? 3 : 1, &g_rc_start, NULL);
                g_ux.close_data(ht);
            } else {
                satos_fill_gradient_v(hdc, &g_rc_start, g_theme.start_top, g_theme.start_bot);
            }
        } else if (is_classic) {
            satos_draw_3d_box(hdc, &g_rc_start, g_start_open, g_theme.start_top);
        } else {
            satos_fill_gradient_v(hdc, &g_rc_start, g_theme.start_top, g_theme.start_bot);
        }
        DrawIconEx(hdc, g_rc_start.left + 6, (rc.bottom - 16) / 2, g_icons.small_ico[ICO_START], 16, 16, 0, NULL, DI_NORMAL);
        SelectObject(hdc, g_font_bold);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, g_theme.start_text);
        {
            RECT sr = g_rc_start;
            sr.left += 25;
            DrawTextA(hdc, is_luna ? "start" : "Start", -1, &sr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }

        /* Classic vertical 3D gripper separator before Quick Launch */
        x = g_rc_start.right + 6;
        sep.left = x; sep.top = 5; sep.right = x + 3; sep.bottom = rc.bottom - 5;
        DrawEdge(hdc, &sep, EDGE_ETCHED, BF_LEFT);
        x += 6;

        /* 3. Quick Launch: authentic flat 22x22 icon-only buttons (hover raises) */
        for (i = 0; i < 6; i++) {
            g_rc_ql[i].left = x;
            g_rc_ql[i].top = 4;
            g_rc_ql[i].right = x + 22;
            g_rc_ql[i].bottom = rc.bottom - 4;
            if (i == g_hover_ql || (i == 5 && g_status.radio_playing)) {
                DrawEdge(hdc, &g_rc_ql[i], (i == 5 && g_status.radio_playing) ? BDR_SUNKENOUTER : BDR_RAISEDINNER, BF_RECT);
            }
            DrawIconEx(hdc, x + 3, (rc.bottom - 16) / 2, g_icons.small_ico[ql_icons[i]], 16, 16, 0, NULL, DI_NORMAL);
            x += 23;
        }
        x += 3;
        sep.left = x; sep.top = 5; sep.right = x + 3; sep.bottom = rc.bottom - 5;
        DrawEdge(hdc, &sep, EDGE_ETCHED, BF_LEFT);
        x += 7;

        /* 4. System Tray on right (authentic sunken bevel + real network/speaker icons + clock) */
        tray_w = (g_status.battery_pct >= 0) ? 128 : 96;
        g_rc_tray_box.left = rc.right - tray_w - 3;
        g_rc_tray_box.top = is_luna ? 0 : 3;
        g_rc_tray_box.right = rc.right - (is_luna ? 0 : 3);
        g_rc_tray_box.bottom = is_luna ? rc.bottom : rc.bottom - 3;

        if (ux_ok && is_luna) {
            ht = g_ux.open_data(hwnd, L"TrayNotifyHoriz::TrayNotify");
            if (ht) {
                g_ux.draw_bg(ht, hdc, 1, 0, &g_rc_tray_box, NULL);
                g_ux.close_data(ht);
            } else {
                satos_fill_gradient_v(hdc, &g_rc_tray_box, g_theme.tray_top, g_theme.tray_bot);
            }
        } else if (is_classic) {
            satos_draw_3d_box(hdc, &g_rc_tray_box, TRUE, g_theme.tray_top);
        } else {
            satos_fill_gradient_v(hdc, &g_rc_tray_box, g_theme.tray_top, g_theme.tray_bot);
        }

        /* Network 16x16 icon */
        g_rc_tray_net.left = g_rc_tray_box.left + 6;
        g_rc_tray_net.top = (rc.bottom - 16) / 2;
        g_rc_tray_net.right = g_rc_tray_net.left + 16;
        g_rc_tray_net.bottom = g_rc_tray_net.top + 16;
        DrawIconEx(hdc, g_rc_tray_net.left, g_rc_tray_net.top,
                   g_icons.small_ico[g_status.online ? ICO_NET_ON : ICO_NET_OFF],
                   16, 16, 0, NULL, DI_NORMAL);

        /* Volume speaker 16x16 icon */
        g_rc_tray_vol.left = g_rc_tray_net.right + 5;
        g_rc_tray_vol.top = (rc.bottom - 16) / 2;
        g_rc_tray_vol.right = g_rc_tray_vol.left + 16;
        g_rc_tray_vol.bottom = g_rc_tray_vol.top + 16;
        DrawIconEx(hdc, g_rc_tray_vol.left, g_rc_tray_vol.top,
                   g_icons.small_ico[g_status.muted ? ICO_VOL_MUTE : ICO_VOL_ON],
                   16, 16, 0, NULL, DI_NORMAL);

        /* Clock (and laptop battery % if present) */
        GetLocalTime(&st);
        if (g_status.battery_pct >= 0) {
            _snprintf(clk, sizeof(clk) - 1, "%d%% %02d:%02d", g_status.battery_pct, st.wHour, st.wMinute);
        } else {
            _snprintf(clk, sizeof(clk) - 1, "%02d:%02d", st.wHour, st.wMinute);
        }
        clk[sizeof(clk) - 1] = '\0';
        SelectObject(hdc, g_font_ui);
        SetTextColor(hdc, g_theme.tray_text);
        {
            RECT cr = { g_rc_tray_vol.right + 4, g_rc_tray_box.top, g_rc_tray_box.right - 6, g_rc_tray_box.bottom };
            DrawTextA(hdc, clk, -1, &cr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        }

        /* 5. Open Window Buttons (genuine 16x16 app icons, ZERO [W]/[L] coder tags!) */
        avail = g_rc_tray_box.left - x - 6;
        if (g_win_count > 0 && avail > 40) {
            HTHEME_DYN ht_band = ux_ok ? g_ux.open_data(hwnd, L"TaskBand::Toolbar") : NULL;
            btn_w = avail / g_win_count;
            if (btn_w > 164) btn_w = 164;
            if (btn_w < 56) btn_w = 56;
            for (i = 0; i < g_win_count; i++) {
                RECT tr;
                HICON wico;
                g_rc_winbtns[i].left = x;
                g_rc_winbtns[i].top = 3;
                g_rc_winbtns[i].right = x + btn_w - 3;
                g_rc_winbtns[i].bottom = rc.bottom - 3;

                if (ht_band) {
                    g_ux.draw_bg(ht_band, hdc, 1 /* TP_BUTTON */, g_windows[i].active ? 5 : 1, &g_rc_winbtns[i], NULL);
                } else if (is_classic) {
                    COLORREF bf = g_windows[i].active ? RGB(
                        min(255, GetRValue(g_theme.taskbar_top) + 24),
                        min(255, GetGValue(g_theme.taskbar_top) + 24),
                        min(255, GetBValue(g_theme.taskbar_top) + 24)
                    ) : g_theme.taskbar_top;
                    satos_draw_3d_box(hdc, &g_rc_winbtns[i], g_windows[i].active ? TRUE : FALSE, bf);
                } else {
                    COLORREF bg_c = g_windows[i].active ? g_theme.highlight_bg : g_theme.taskbar_bot;
                    HBRUSH br = CreateSolidBrush(bg_c);
                    FillRect(hdc, &g_rc_winbtns[i], br);
                    DeleteObject(br);
                    DrawEdge(hdc, &g_rc_winbtns[i], g_windows[i].active ? BDR_SUNKENOUTER : BDR_RAISEDINNER, BF_RECT);
                }

                wico = satos_icon_for_window(&g_icons, g_windows[i].title);
                if (wico) {
                    DrawIconEx(hdc, g_rc_winbtns[i].left + 5, (rc.bottom - 16) / 2, wico, 16, 16, 0, NULL, DI_NORMAL);
                }
                SelectObject(hdc, g_windows[i].active ? g_font_bold : g_font_ui);
                SetTextColor(hdc, g_theme.btn_text);
                tr = g_rc_winbtns[i];
                tr.left += 24;
                tr.right -= 4;
                DrawTextA(hdc, g_windows[i].title, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                x += btn_w;
            }
            if (ht_band) g_ux.close_data(ht_band);
        }

        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        int i, hql = -1;
        for (i = 0; i < 6; i++) {
            if (PtInRect(&g_rc_ql[i], pt)) { hql = i; break; }
        }
        if (hql != g_hover_ql) {
            g_hover_ql = hql;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        int i;
        if (PtInRect(&g_rc_start, pt)) {
            toggle_start_menu();
            return 0;
        }
        close_popups();
        if (PtInRect(&g_rc_ql[0], pt)) {
            /* Show Desktop: minimize all open windows */
            for (i = 0; i < g_win_count; i++) bridge_window_action("minimize", g_windows[i].xid);
            return 0;
        }
        if (PtInRect(&g_rc_ql[1], pt)) { bridge_exec("pcmanfm"); return 0; }
        if (PtInRect(&g_rc_ql[2], pt)) { bridge_exec("xterm -title \"satOS Terminal\""); return 0; }
        if (PtInRect(&g_rc_ql[3], pt)) { bridge_open_url("https://sat.do/"); return 0; }
        if (PtInRect(&g_rc_ql[4], pt)) { bridge_exec("/usr/local/bin/satos-zone-launcher"); return 0; }
        if (PtInRect(&g_rc_ql[5], pt)) {
            bridge_radio_toggle();
            bridge_get_status(&g_status);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (PtInRect(&g_rc_tray_net, pt)) { launch_win32_exe("C:\\satOS\\satos-control.exe", NULL); return 0; }
        if (PtInRect(&g_rc_tray_vol, pt)) { toggle_volume_popup(); return 0; }

        for (i = 0; i < g_win_count; i++) {
            if (PtInRect(&g_rc_winbtns[i], pt)) {
                bridge_window_action(g_windows[i].active ? "minimize" : "focus", g_windows[i].xid);
                return 0;
            }
        }
        return 0;
    }
    case WM_RBUTTONUP: {
        POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        int i;
        for (i = 0; i < g_win_count; i++) {
            if (PtInRect(&g_rc_winbtns[i], pt)) {
                HMENU hm = CreatePopupMenu();
                int cmd;
                POINT spt = pt;
                ClientToScreen(hwnd, &spt);
                AppendMenuA(hm, MF_STRING, 1, "Restore / Focus");
                AppendMenuA(hm, MF_STRING, 2, "Minimize");
                AppendMenuA(hm, MF_SEPARATOR, 0, NULL);
                AppendMenuA(hm, MF_STRING, 3, "Close");
                SetForegroundWindow(hwnd);
                cmd = TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, spt.x, spt.y, 0, hwnd, NULL);
                DestroyMenu(hm);
                if (cmd == 1) bridge_window_action("focus", g_windows[i].xid);
                else if (cmd == 2) bridge_window_action("minimize", g_windows[i].xid);
                else if (cmd == 3) bridge_window_action("close", g_windows[i].xid);
                return 0;
            }
        }
        return 0;
    }
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

/* ==================== START MENU WINDOW ==================== */
static int startmenu_hit_test(int y, int *out_item_top) {
    int i, cy = 4;
    for (i = 0; i < g_start_count; i++) {
        int h = g_start_items[i].is_sep ? 9 : 26;
        if (y >= cy && y < cy + h) {
            if (out_item_top) *out_item_top = cy;
            return g_start_items[i].is_sep ? -1 : i;
        }
        cy += h;
    }
    return -1;
}

static LRESULT CALLBACK StartMenuWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, bar;
        int i, cy = 4;
        GetClientRect(hwnd, &rc);
        satos_draw_3d_box(hdc, &rc, FALSE, g_theme.menu_bg);

        /* Classic vertical Windows Start Menu gradient sidebar */
        bar.left = 3; bar.top = 3; bar.right = 25; bar.bottom = rc.bottom - 3;
        satos_fill_gradient_v(hdc, &bar, g_theme.banner_top, g_theme.banner_bot);
        SelectObject(hdc, g_font_banner);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutA(hdc, 5, bar.bottom - 10, g_theme.sidebar_label, (int)strlen(g_theme.sidebar_label));

        SelectObject(hdc, g_font_ui);
        for (i = 0; i < g_start_count; i++) {
            if (g_start_items[i].is_sep) {
                RECT s = { 29, cy + 4, rc.right - 5, cy + 6 };
                DrawEdge(hdc, &s, EDGE_ETCHED, BF_TOP);
                cy += 9;
            } else {
                RECT ir = { 27, cy, rc.right - 3, cy + 26 };
                RECT tr = { 54, cy, rc.right - 18, cy + 26 };
                if (i == g_hover_menu) {
                    HBRUSH hb = CreateSolidBrush(g_theme.highlight_bg);
                    FillRect(hdc, &ir, hb);
                    DeleteObject(hb);
                    SetTextColor(hdc, g_theme.highlight_text);
                } else {
                    SetTextColor(hdc, g_theme.menu_text);
                }
                DrawIconEx(hdc, 32, cy + 5, g_icons.small_ico[g_start_items[i].icon_slot], 16, 16, 0, NULL, DI_NORMAL);
                DrawTextA(hdc, g_start_items[i].label, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                if (g_start_items[i].has_sub) {
                    RECT ar = { rc.right - 16, cy, rc.right - 6, cy + 26 };
                    DrawTextA(hdc, ">", -1, &ar, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
                }
                cy += 26;
            }
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        int item_top = 0;
        int idx = startmenu_hit_test((short)HIWORD(lParam), &item_top);
        if (idx != g_hover_menu) {
            g_hover_menu = idx;
            InvalidateRect(hwnd, NULL, FALSE);
            if (idx >= 0 && g_start_items[idx].has_sub) {
                POINT pt = { 0, item_top };
                ClientToScreen(hwnd, &pt);
                open_submenu_for(g_start_items[idx].id, pt.y);
            } else if (idx >= 0) {
                ShowWindow(g_hwnd_submenu, SW_HIDE);
                g_active_sub_id = 0;
            }
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        int idx = startmenu_hit_test((short)HIWORD(lParam), NULL);
        if (idx >= 0 && !g_start_items[idx].has_sub) {
            int id = g_start_items[idx].id;
            close_popups();
            if (id == 14) launch_win32_exe("C:\\satOS\\satos-run.exe", NULL);
            else if (id == 15) launch_win32_exe("C:\\satOS\\satos-about.exe", NULL);
            else if (id == 18) launch_win32_exe("C:\\satOS\\satos-store.exe", NULL);
            else if (id == 16) {
                if (MessageBoxA(NULL, "Restart satOS now?", "Restart Windows", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    bridge_power("reboot");
                }
            } else if (id == 17) {
                if (MessageBoxA(NULL, "Shut down satOS now?", "Shut Down", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    bridge_power("poweroff");
                }
            }
        }
        return 0;
    }
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) close_popups();
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

/* ==================== SUBMENU WINDOW ==================== */
static LRESULT CALLBACK SubMenuWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        int i;
        GetClientRect(hwnd, &rc);
        satos_draw_3d_box(hdc, &rc, FALSE, g_theme.menu_bg);
        SelectObject(hdc, g_font_ui);
        SetBkMode(hdc, TRANSPARENT);
        for (i = 0; i < g_sub_count; i++) {
            RECT ir = { 3, 4 + i * 24, rc.right - 3, 4 + (i + 1) * 24 };
            RECT tr = { 28, ir.top, ir.right - 6, ir.bottom };
            if (i == g_hover_sub) {
                HBRUSH hb = CreateSolidBrush(g_theme.highlight_bg);
                FillRect(hdc, &ir, hb);
                DeleteObject(hb);
                SetTextColor(hdc, g_theme.highlight_text);
            } else {
                SetTextColor(hdc, g_theme.menu_text);
            }
            DrawIconEx(hdc, 7, ir.top + 4, g_icons.small_ico[g_sub_items[i].icon_slot], 16, 16, 0, NULL, DI_NORMAL);
            DrawTextA(hdc, g_sub_items[i].label, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        int idx = ((short)HIWORD(lParam) - 4) / 24;
        if (idx < 0 || idx >= g_sub_count) idx = -1;
        if (idx != g_hover_sub) { g_hover_sub = idx; InvalidateRect(hwnd, NULL, FALSE); }
        return 0;
    }
    case WM_LBUTTONUP: {
        int idx = ((short)HIWORD(lParam) - 4) / 24;
        if (idx >= 0 && idx < g_sub_count) {
            char t[16], tg[256];
            strcpy(t, g_sub_items[idx].type);
            strcpy(tg, g_sub_items[idx].target);
            close_popups();
            execute_action(t, tg);
        }
        return 0;
    }
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

/* ==================== SYSTEM TRAY VOLUME POPUP ==================== */
static LRESULT CALLBACK VolumeWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, track, fill, mute_btn;
        char lbl[32];
        int fill_h;
        GetClientRect(hwnd, &rc);
        satos_draw_3d_box(hdc, &rc, FALSE, g_theme.menu_bg);
        SelectObject(hdc, g_font_bold);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, g_theme.menu_text);
        {
            RECT hr = { 4, 6, rc.right - 4, 22 };
            _snprintf(lbl, sizeof(lbl) - 1, "Vol: %d%%", g_status.volume);
            lbl[sizeof(lbl) - 1] = '\0';
            DrawTextA(hdc, lbl, -1, &hr, DT_CENTER | DT_SINGLELINE);
        }
        track.left = 36; track.top = 26; track.right = 60; track.bottom = 126;
        satos_draw_3d_box(hdc, &track, TRUE, RGB(240, 240, 240));
        fill_h = (g_status.volume * 96) / 100;
        if (fill_h < 0) fill_h = 0;
        if (fill_h > 96) fill_h = 96;
        fill.left = 38; fill.top = 124 - fill_h; fill.right = 58; fill.bottom = 124;
        {
            HBRUSH hb = CreateSolidBrush(g_status.muted ? RGB(140, 140, 140) : g_theme.highlight_bg);
            FillRect(hdc, &fill, hb);
            DeleteObject(hb);
        }
        mute_btn.left = 10; mute_btn.top = 134; mute_btn.right = rc.right - 10; mute_btn.bottom = 158;
        satos_draw_3d_box(hdc, &mute_btn, g_status.muted ? TRUE : FALSE, g_theme.menu_bg);
        SelectObject(hdc, g_font_ui);
        DrawTextA(hdc, g_status.muted ? "Unmute" : "Mute", -1, &mute_btn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        int y = (short)HIWORD(lParam);
        if (y >= 26 && y <= 126) {
            int pct = ((126 - y) * 100) / 100;
            bridge_set_volume_abs(pct);
            bridge_get_status(&g_status);
            InvalidateRect(hwnd, NULL, FALSE);
            InvalidateRect(g_hwnd_taskbar, NULL, FALSE);
        } else if (y >= 134 && y <= 158) {
            bridge_set_volume(0, 1);
            bridge_get_status(&g_status);
            InvalidateRect(hwnd, NULL, FALSE);
            InvalidateRect(g_hwnd_taskbar, NULL, FALSE);
        }
        return 0;
    }
    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE) ShowWindow(hwnd, SW_HIDE);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASSA wc;
    MSG msg;
    (void)hPrev; (void)lpCmdLine; (void)nCmdShow;

    g_hinst = hInst;
    InitCommonControls();
    bridge_init();
    satos_ux_init(&g_ux);
    satos_icons_init(&g_icons);
    satos_load_theme(&g_theme);
    reload_wallpaper();

    g_screen_w = GetSystemMetrics(SM_CXSCREEN);
    g_screen_h = GetSystemMetrics(SM_CYSCREEN);
    if (g_screen_w < 640) g_screen_w = 1024;
    if (g_screen_h < 480) g_screen_h = 768;

    g_font_ui = satos_create_ui_font(-11, FW_NORMAL);
    g_font_bold = satos_create_ui_font(-11, FW_BOLD);
    g_font_banner = CreateFontA(
        -15, 0, 900, 900, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma"
    );

    memset(&g_status, 0, sizeof(g_status));
    g_status.volume = 100;
    g_status.battery_pct = -1;
    bridge_get_status(&g_status);
    g_win_count = bridge_get_windows(g_windows, 32);
    populate_desktop_icons();

    memset(&wc, 0, sizeof(wc));
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = DesktopWndProc;
    wc.lpszClassName = "satOSDesktopClass";
    RegisterClassA(&wc);

    wc.style = 0;
    wc.lpfnWndProc = TaskbarWndProc;
    wc.lpszClassName = "satOSTaskbarClass";
    RegisterClassA(&wc);

    wc.lpfnWndProc = StartMenuWndProc;
    wc.lpszClassName = "satOSStartMenuClass";
    RegisterClassA(&wc);

    wc.lpfnWndProc = SubMenuWndProc;
    wc.lpszClassName = "satOSSubMenuClass";
    RegisterClassA(&wc);

    wc.lpfnWndProc = VolumeWndProc;
    wc.lpszClassName = "satOSVolumeClass";
    RegisterClassA(&wc);

    g_hwnd_desktop = CreateWindowExA(
        WS_EX_TOOLWINDOW, "satOSDesktopClass", "satOS Desktop",
        WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN,
        0, 0, g_screen_w, g_screen_h - TASKBAR_HEIGHT,
        NULL, NULL, hInst, NULL
    );
    g_hwnd_taskbar = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "satOSTaskbarClass", "satOS Taskbar",
        WS_POPUP | WS_VISIBLE,
        0, g_screen_h - TASKBAR_HEIGHT, g_screen_w, TASKBAR_HEIGHT,
        NULL, NULL, hInst, NULL
    );
    g_hwnd_startmenu = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "satOSStartMenuClass", "satOS StartMenu",
        WS_POPUP, 2, 0, 222, 260, NULL, NULL, hInst, NULL
    );
    g_hwnd_submenu = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "satOSSubMenuClass", "satOS SubMenu",
        WS_POPUP, 224, 0, 216, 200, NULL, NULL, hInst, NULL
    );
    g_hwnd_vol = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "satOSVolumeClass", "satOS Volume",
        WS_POPUP, 0, 0, 96, 166, NULL, NULL, hInst, NULL
    );

    ShowWindow(g_hwnd_desktop, SW_SHOW);
    ShowWindow(g_hwnd_taskbar, SW_SHOW);
    UpdateWindow(g_hwnd_desktop);
    UpdateWindow(g_hwnd_taskbar);
    bridge_set_strut("satOS Taskbar", TASKBAR_HEIGHT);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (g_hwnd_rename && msg.hwnd == g_hwnd_rename && msg.message == WM_KEYDOWN) {
            if (msg.wParam == VK_RETURN) { finish_inline_rename(1); continue; }
            if (msg.wParam == VK_ESCAPE) { finish_inline_rename(0); continue; }
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    free_desktop_icons();
    satos_icons_free(&g_icons);
    if (g_wallpaper) DeleteObject(g_wallpaper);
    if (g_font_ui) DeleteObject(g_font_ui);
    if (g_font_bold) DeleteObject(g_font_bold);
    if (g_font_banner) DeleteObject(g_font_banner);
    bridge_cleanup();
    return 0;
}
