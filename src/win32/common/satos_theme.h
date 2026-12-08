#ifndef SATOS_THEME_H
#define SATOS_THEME_H

#include <windows.h>
#include <string.h>

typedef struct {
    char name[32];
    COLORREF desktop_bg;
    COLORREF face;
    COLORREF face_light;
    COLORREF face_dark;
    COLORREF text;
    COLORREF highlight_bg;
    COLORREF highlight_text;
    COLORREF banner_top;
    COLORREF banner_bot;
    char wallpaper[MAX_PATH];
} SatosTheme;

static inline void satos_load_theme(SatosTheme *t) {
    HKEY hkey = NULL;
    char val[32] = "classic";
    DWORD sz = sizeof(val);
    DWORD type = 0;

    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\satOS", 0, KEY_READ, &hkey) == ERROR_SUCCESS) {
        if (RegQueryValueExA(hkey, "Theme", NULL, &type, (LPBYTE)val, &sz) != ERROR_SUCCESS || type != REG_SZ) {
            strcpy(val, "classic");
        }
        RegCloseKey(hkey);
    }

    if (_stricmp(val, "crimson") == 0) {
        strcpy(t->name, "crimson");
        t->desktop_bg = RGB(14, 16, 24);
        t->face = RGB(212, 208, 200);
        t->face_light = RGB(255, 255, 255);
        t->face_dark = RGB(128, 128, 128);
        t->text = RGB(0, 0, 0);
        t->highlight_bg = RGB(185, 28, 28);
        t->highlight_text = RGB(255, 255, 255);
        t->banner_top = RGB(24, 24, 32);
        t->banner_bot = RGB(200, 26, 32);
        strcpy(t->wallpaper, "C:\\satOS\\assets\\satos-wallpaper-crimson.bmp");
    } else {
        strcpy(t->name, "classic");
        t->desktop_bg = RGB(0, 92, 98);
        t->face = RGB(212, 208, 200);
        t->face_light = RGB(255, 255, 255);
        t->face_dark = RGB(128, 128, 128);
        t->text = RGB(0, 0, 0);
        t->highlight_bg = RGB(10, 36, 106);
        t->highlight_text = RGB(255, 255, 255);
        t->banner_top = RGB(10, 36, 106);
        t->banner_bot = RGB(28, 92, 168);
        strcpy(t->wallpaper, "C:\\satOS\\assets\\satos-wallpaper-classic.bmp");
    }
}

static inline void satos_save_theme_name(const char *name) {
    HKEY hkey = NULL;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\satOS", 0, NULL, 0, KEY_WRITE, NULL, &hkey, NULL) == ERROR_SUCCESS) {
        RegSetValueExA(hkey, "Theme", 0, REG_SZ, (const BYTE *)name, (DWORD)strlen(name) + 1);
        RegCloseKey(hkey);
    }
    PostMessageA(HWND_BROADCAST, WM_SATOS_THEME_CHANGED, 0, 0);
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
