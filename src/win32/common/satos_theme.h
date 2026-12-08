#ifndef SATOS_THEME_H
#define SATOS_THEME_H

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char id[64];
    char name[96];
    char family[32];       /* "classic", "luna", "modern" */
    char sidebar_label[48];
    char wallpaper[MAX_PATH];
    char wallpaper_mode[16]; /* "solid", "tile", "stretch" */
    COLORREF desktop_bg;
    COLORREF taskbar_top;
    COLORREF taskbar_bot;
    COLORREF start_top;
    COLORREF start_bot;
    COLORREF start_text;
    COLORREF tray_top;
    COLORREF tray_bot;
    COLORREF tray_text;
    COLORREF btn_text;
    COLORREF banner_top;
    COLORREF banner_bot;
    COLORREF menu_bg;
    COLORREF menu_text;
    COLORREF highlight_bg;
    COLORREF highlight_text;
    COLORREF face;
    COLORREF text;
} SatosTheme;

/* Dynamic uxtheme.dll binding so .msstyles visual styles render natively on Wine */
typedef HANDLE HTHEME_DYN;
typedef BOOL (WINAPI *PFN_IsThemeActive)(void);
typedef HTHEME_DYN (WINAPI *PFN_OpenThemeData)(HWND, LPCWSTR);
typedef HRESULT (WINAPI *PFN_CloseThemeData)(HTHEME_DYN);
typedef HRESULT (WINAPI *PFN_DrawThemeBackground)(HTHEME_DYN, HDC, int, int, const RECT *, const RECT *);

typedef struct {
    HMODULE mod;
    PFN_IsThemeActive is_active;
    PFN_OpenThemeData open_data;
    PFN_CloseThemeData close_data;
    PFN_DrawThemeBackground draw_bg;
} SatosUxTheme;

static inline void satos_ux_init(SatosUxTheme *ux) {
    memset(ux, 0, sizeof(*ux));
    ux->mod = LoadLibraryA("uxtheme.dll");
    if (ux->mod) {
        ux->is_active  = (PFN_IsThemeActive)GetProcAddress(ux->mod, "IsThemeActive");
        ux->open_data  = (PFN_OpenThemeData)GetProcAddress(ux->mod, "OpenThemeData");
        ux->close_data = (PFN_CloseThemeData)GetProcAddress(ux->mod, "CloseThemeData");
        ux->draw_bg    = (PFN_DrawThemeBackground)GetProcAddress(ux->mod, "DrawThemeBackground");
    }
}

static inline BOOL satos_ux_active(const SatosUxTheme *ux) {
    return (ux && ux->is_active && ux->open_data && ux->draw_bg && ux->is_active()) ? TRUE : FALSE;
}

static inline COLORREF satos_parse_hex(const char *s, COLORREF fallback) {
    unsigned int r = 0, g = 0, b = 0;
    if (!s) return fallback;
    if (s[0] == '#') s++;
    if (strlen(s) == 6 && sscanf(s, "%02x%02x%02x", &r, &g, &b) == 3) {
        return RGB(r, g, b);
    }
    return fallback;
}

static inline void satos_reg_get_str(HKEY hk, const char *name, char *out, DWORD out_sz, const char *def) {
    DWORD type = 0, sz = out_sz;
    if (!hk || RegQueryValueExA(hk, name, NULL, &type, (LPBYTE)out, &sz) != ERROR_SUCCESS || type != REG_SZ) {
        snprintf(out, out_sz, "%s", def);
    }
}

static inline COLORREF satos_reg_get_hex(HKEY hk, const char *name, COLORREF def) {
    char buf[32] = "";
    satos_reg_get_str(hk, name, buf, sizeof(buf), "");
    return buf[0] ? satos_parse_hex(buf, def) : def;
}

static inline void satos_load_theme(SatosTheme *t) {
    HKEY hk = NULL;
    memset(t, 0, sizeof(*t));
    RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\satOS", 0, KEY_READ, &hk);

    satos_reg_get_str(hk, "Theme", t->id, sizeof(t->id), "win98");
    satos_reg_get_str(hk, "ThemeName", t->name, sizeof(t->name), "Windows 98 Classic");
    satos_reg_get_str(hk, "ThemeFamily", t->family, sizeof(t->family), "classic");
    satos_reg_get_str(hk, "SidebarLabel", t->sidebar_label, sizeof(t->sidebar_label), "satOS 98");
    satos_reg_get_str(hk, "Wallpaper", t->wallpaper, sizeof(t->wallpaper), "");
    satos_reg_get_str(hk, "WallpaperMode", t->wallpaper_mode, sizeof(t->wallpaper_mode), "solid");

    t->desktop_bg     = satos_reg_get_hex(hk, "BgHex",         RGB(0, 128, 128));
    t->taskbar_top    = satos_reg_get_hex(hk, "TaskbarTop",    RGB(192, 192, 192));
    t->taskbar_bot    = satos_reg_get_hex(hk, "TaskbarBot",    RGB(192, 192, 192));
    t->start_top      = satos_reg_get_hex(hk, "StartTop",      RGB(192, 192, 192));
    t->start_bot      = satos_reg_get_hex(hk, "StartBot",      RGB(192, 192, 192));
    t->start_text     = satos_reg_get_hex(hk, "StartText",     RGB(0, 0, 0));
    t->tray_top       = satos_reg_get_hex(hk, "TrayTop",       RGB(192, 192, 192));
    t->tray_bot       = satos_reg_get_hex(hk, "TrayBot",       RGB(192, 192, 192));
    t->tray_text      = satos_reg_get_hex(hk, "TrayText",      RGB(0, 0, 0));
    t->btn_text       = satos_reg_get_hex(hk, "BtnText",       RGB(0, 0, 0));
    t->banner_top     = satos_reg_get_hex(hk, "BannerTop",     RGB(0, 0, 128));
    t->banner_bot     = satos_reg_get_hex(hk, "BannerBot",     RGB(16, 132, 208));
    t->menu_bg        = satos_reg_get_hex(hk, "MenuBg",        RGB(192, 192, 192));
    t->menu_text      = satos_reg_get_hex(hk, "MenuText",      RGB(0, 0, 0));
    t->highlight_bg   = satos_reg_get_hex(hk, "HighlightBg",   RGB(0, 0, 128));
    t->highlight_text = satos_reg_get_hex(hk, "HighlightText", RGB(255, 255, 255));
    t->face           = t->menu_bg;
    t->text           = t->menu_text;

    if (hk) RegCloseKey(hk);
}

static inline void satos_draw_3d_box(HDC hdc, const RECT *rc, BOOL sunken, COLORREF bg) {
    RECT r = *rc;
    HBRUSH br = CreateSolidBrush(bg);
    FillRect(hdc, &r, br);
    DeleteObject(br);
    DrawEdge(hdc, &r, sunken ? EDGE_SUNKEN : EDGE_RAISED, BF_RECT);
}

static inline void satos_fill_gradient_v(HDC hdc, const RECT *rc, COLORREF top, COLORREF bot) {
    int h = rc->bottom - rc->top;
    int i;
    if (h <= 0) return;
    if (top == bot) {
        HBRUSH br = CreateSolidBrush(top);
        FillRect(hdc, rc, br);
        DeleteObject(br);
        return;
    }
    for (i = 0; i < h; i++) {
        int r = GetRValue(top) + ((GetRValue(bot) - GetRValue(top)) * i) / h;
        int g = GetGValue(top) + ((GetGValue(bot) - GetGValue(top)) * i) / h;
        int b = GetBValue(top) + ((GetBValue(bot) - GetBValue(top)) * i) / h;
        RECT line = { rc->left, rc->top + i, rc->right, rc->top + i + 1 };
        HBRUSH br = CreateSolidBrush(RGB(r, g, b));
        FillRect(hdc, &line, br);
        DeleteObject(br);
    }
}

#endif /* SATOS_THEME_H */
