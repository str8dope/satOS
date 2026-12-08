#ifndef SATOS_BRAND_H
#define SATOS_BRAND_H

#include <windows.h>

#define SATOS_NAME         "satOS"
#define SATOS_VERSION      "0.3.0"
#define SATOS_CODENAME     "Horizon"
#define SATOS_TITLE_SHORT  "satOS 0.3"
#define SATOS_TAGLINE      "Win32/Linux Operating System - sat.do"

#define WM_SATOS_THEME_CHANGED (WM_APP + 42)
#define WM_SATOS_OPEN_RUN      (WM_APP + 43)

static inline void satos_draw_emblem(HDC hdc, int x, int y, int sz) {
    int half = sz / 2;
    int gap = (sz >= 24) ? 2 : 1;
    COLORREF c_tl = RGB(231, 30, 37);   /* sat.do crimson */
    COLORREF c_tr = RGB(0, 174, 239);   /* cyan */
    COLORREF c_bl = RGB(245, 196, 0);   /* gold */
    COLORREF c_br = RGB(34, 197, 94);   /* emerald */
    RECT r;
    HBRUSH br;

    r.left = x; r.top = y; r.right = x + half - gap / 2; r.bottom = y + half - gap / 2;
    br = CreateSolidBrush(c_tl); FillRect(hdc, &r, br); DeleteObject(br);

    r.left = x + half + (gap + 1) / 2; r.top = y; r.right = x + sz; r.bottom = y + half - gap / 2;
    br = CreateSolidBrush(c_tr); FillRect(hdc, &r, br); DeleteObject(br);

    r.left = x; r.top = y + half + (gap + 1) / 2; r.right = x + half - gap / 2; r.bottom = y + sz;
    br = CreateSolidBrush(c_bl); FillRect(hdc, &r, br); DeleteObject(br);

    r.left = x + half + (gap + 1) / 2; r.top = y + half + (gap + 1) / 2; r.right = x + sz; r.bottom = y + sz;
    br = CreateSolidBrush(c_br); FillRect(hdc, &r, br); DeleteObject(br);
}

/* Crisp 32x32 procedural classic icons for desktop shortcuts & user files */
static inline void satos_draw_desktop_icon(HDC hdc, int x, int y, int kind) {
    RECT r;
    HBRUSH br;
    HPEN pen, oldp;

    switch (kind) {
    case 0: /* My Computer */
        r.left = x + 3; r.top = y + 2; r.right = x + 29; r.bottom = y + 22;
        br = CreateSolidBrush(RGB(212, 208, 200)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        r.left = x + 6; r.top = y + 5; r.right = x + 26; r.bottom = y + 19;
        br = CreateSolidBrush(RGB(14, 78, 120)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 11; r.top = y + 22; r.right = x + 21; r.bottom = y + 26;
        br = CreateSolidBrush(RGB(160, 160, 160)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 6; r.top = y + 26; r.right = x + 26; r.bottom = y + 30;
        br = CreateSolidBrush(RGB(212, 208, 200)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        break;
    case 1: /* MSN Gaming Zone */
        r.left = x + 2; r.top = y + 2; r.right = x + 30; r.bottom = y + 30;
        br = CreateSolidBrush(RGB(16, 48, 118)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        pen = CreatePen(PS_SOLID, 3, RGB(255, 204, 0));
        oldp = (HPEN)SelectObject(hdc, pen);
        MoveToEx(hdc, x + 8, y + 9, NULL);
        LineTo(hdc, x + 23, y + 9);
        LineTo(hdc, x + 8, y + 23);
        LineTo(hdc, x + 23, y + 23);
        SelectObject(hdc, oldp);
        DeleteObject(pen);
        break;
    case 2: /* str8do.pe Music */
        r.left = x + 2; r.top = y + 2; r.right = x + 30; r.bottom = y + 30;
        br = CreateSolidBrush(RGB(18, 18, 22)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        r.left = x + 5; r.top = y + 5; r.right = x + 27; r.bottom = y + 27;
        br = CreateSolidBrush(RGB(231, 30, 37)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 12; r.top = y + 9; r.right = x + 15; r.bottom = y + 22;
        br = CreateSolidBrush(RGB(255, 255, 255)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 12; r.top = y + 9; r.right = x + 22; r.bottom = y + 12;
        br = CreateSolidBrush(RGB(255, 255, 255)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 9; r.top = y + 19; r.right = x + 15; r.bottom = y + 24;
        br = CreateSolidBrush(RGB(255, 255, 255)); FillRect(hdc, &r, br); DeleteObject(br);
        break;
    case 3: /* sat.do */
        r.left = x + 2; r.top = y + 2; r.right = x + 30; r.bottom = y + 30;
        br = CreateSolidBrush(RGB(16, 22, 34)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        satos_draw_emblem(hdc, x + 6, y + 6, 20);
        break;
    case 4: /* Paint (ReactOS) */
        r.left = x + 3; r.top = y + 3; r.right = x + 29; r.bottom = y + 29;
        br = CreateSolidBrush(RGB(245, 240, 220)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        r.left = x + 7; r.top = y + 7; r.right = x + 14; r.bottom = y + 14;
        br = CreateSolidBrush(RGB(220, 40, 40)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 17; r.top = y + 7; r.right = x + 24; r.bottom = y + 14;
        br = CreateSolidBrush(RGB(40, 120, 220)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 7; r.top = y + 17; r.right = x + 14; r.bottom = y + 24;
        br = CreateSolidBrush(RGB(240, 190, 20)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 17; r.top = y + 17; r.right = x + 24; r.bottom = y + 24;
        br = CreateSolidBrush(RGB(40, 180, 75)); FillRect(hdc, &r, br); DeleteObject(br);
        break;
    case 5: /* Linux Terminal */
        r.left = x + 2; r.top = y + 4; r.right = x + 30; r.bottom = y + 28;
        br = CreateSolidBrush(RGB(14, 18, 20)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_SUNKEN, BF_RECT);
        pen = CreatePen(PS_SOLID, 2, RGB(74, 222, 128));
        oldp = (HPEN)SelectObject(hdc, pen);
        MoveToEx(hdc, x + 7, y + 10, NULL);
        LineTo(hdc, x + 13, y + 15);
        LineTo(hdc, x + 7, y + 20);
        MoveToEx(hdc, x + 16, y + 20, NULL);
        LineTo(hdc, x + 24, y + 20);
        SelectObject(hdc, oldp);
        DeleteObject(pen);
        break;
    case 6: /* Control Panel */
        r.left = x + 3; r.top = y + 3; r.right = x + 29; r.bottom = y + 29;
        br = CreateSolidBrush(RGB(212, 208, 200)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        r.left = x + 7; r.top = y + 8; r.right = x + 25; r.bottom = y + 13;
        br = CreateSolidBrush(RGB(10, 36, 106)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 7; r.top = y + 17; r.right = x + 25; r.bottom = y + 22;
        br = CreateSolidBrush(RGB(231, 30, 37)); FillRect(hdc, &r, br); DeleteObject(br);
        break;
    case 8: /* str8do.pe Radio */
        r.left = x + 2; r.top = y + 4; r.right = x + 30; r.bottom = y + 29;
        br = CreateSolidBrush(RGB(26, 28, 36)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        r.left = x + 5; r.top = y + 8; r.right = x + 27; r.bottom = y + 14;
        br = CreateSolidBrush(RGB(231, 30, 37)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 6; r.top = y + 17; r.right = x + 18; r.bottom = y + 25;
        br = CreateSolidBrush(RGB(96, 104, 118)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 21; r.top = y + 18; r.right = x + 26; r.bottom = y + 23;
        br = CreateSolidBrush(RGB(245, 196, 0)); FillRect(hdc, &r, br); DeleteObject(br);
        break;
    case 9: /* str8do.pe TV */
        r.left = x + 2; r.top = y + 4; r.right = x + 30; r.bottom = y + 27;
        br = CreateSolidBrush(RGB(44, 48, 56)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        r.left = x + 5; r.top = y + 7; r.right = x + 23; r.bottom = y + 23;
        br = CreateSolidBrush(RGB(14, 14, 20)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 7; r.top = y + 10; r.right = x + 21; r.bottom = y + 15;
        br = CreateSolidBrush(RGB(231, 30, 37)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 7; r.top = y + 16; r.right = x + 21; r.bottom = y + 20;
        br = CreateSolidBrush(RGB(0, 174, 239)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 25; r.top = y + 9; r.right = x + 28; r.bottom = y + 12;
        br = CreateSolidBrush(RGB(220, 220, 220)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 25; r.top = y + 14; r.right = x + 28; r.bottom = y + 17;
        br = CreateSolidBrush(RGB(220, 220, 220)); FillRect(hdc, &r, br); DeleteObject(br);
        break;
    case 10: /* User Folder (classic yellow) */
        r.left = x + 3; r.top = y + 5; r.right = x + 15; r.bottom = y + 10;
        br = CreateSolidBrush(RGB(235, 198, 72)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_TOP | BF_LEFT | BF_RIGHT);
        r.left = x + 3; r.top = y + 9; r.right = x + 29; r.bottom = y + 28;
        br = CreateSolidBrush(RGB(246, 212, 92)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        break;
    case 11: /* Generic Win32 .exe Application */
        r.left = x + 3; r.top = y + 4; r.right = x + 29; r.bottom = y + 28;
        br = CreateSolidBrush(RGB(212, 208, 200)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        r.left = x + 5; r.top = y + 6; r.right = x + 27; r.bottom = y + 11;
        br = CreateSolidBrush(RGB(10, 36, 106)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 6; r.top = y + 13; r.right = x + 26; r.bottom = y + 25;
        br = CreateSolidBrush(RGB(255, 255, 255)); FillRect(hdc, &r, br); DeleteObject(br);
        break;
    case 12: /* Document / Text File */
        r.left = x + 5; r.top = y + 3; r.right = x + 27; r.bottom = y + 29;
        br = CreateSolidBrush(RGB(252, 252, 250)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        r.left = x + 9; r.top = y + 9; r.right = x + 23; r.bottom = y + 11;
        br = CreateSolidBrush(RGB(80, 96, 120)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 9; r.top = y + 14; r.right = x + 23; r.bottom = y + 16;
        br = CreateSolidBrush(RGB(120, 130, 145)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 9; r.top = y + 19; r.right = x + 19; r.bottom = y + 21;
        br = CreateSolidBrush(RGB(120, 130, 145)); FillRect(hdc, &r, br); DeleteObject(br);
        break;
    case 14: /* Recycle Bin (Empty) */
    case 15: /* Recycle Bin (Full) */
        r.left = x + 6; r.top = y + 8; r.right = x + 26; r.bottom = y + 29;
        br = CreateSolidBrush(RGB(196, 204, 212)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        r.left = x + 4; r.top = y + 5; r.right = x + 28; r.bottom = y + 9;
        br = CreateSolidBrush(RGB(172, 180, 188)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        if (kind == 15) {
            r.left = x + 9; r.top = y + 2; r.right = x + 22; r.bottom = y + 7;
            br = CreateSolidBrush(RGB(250, 250, 240)); FillRect(hdc, &r, br); DeleteObject(br);
        }
        r.left = x + 10; r.top = y + 12; r.right = x + 13; r.bottom = y + 25;
        br = CreateSolidBrush(RGB(34, 150, 84)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 15; r.top = y + 12; r.right = x + 18; r.bottom = y + 25;
        br = CreateSolidBrush(RGB(34, 150, 84)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 20; r.top = y + 12; r.right = x + 23; r.bottom = y + 25;
        br = CreateSolidBrush(RGB(34, 150, 84)); FillRect(hdc, &r, br); DeleteObject(br);
        break;
    case 16: /* satOS Software Center */
        r.left = x + 4; r.top = y + 8; r.right = x + 28; r.bottom = y + 29;
        br = CreateSolidBrush(RGB(18, 42, 86)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        pen = CreatePen(PS_SOLID, 2, RGB(212, 208, 200));
        oldp = (HPEN)SelectObject(hdc, pen);
        MoveToEx(hdc, x + 11, y + 8, NULL);
        LineTo(hdc, x + 11, y + 3);
        LineTo(hdc, x + 21, y + 3);
        LineTo(hdc, x + 21, y + 8);
        SelectObject(hdc, oldp);
        DeleteObject(pen);
        satos_draw_emblem(hdc, x + 10, y + 13, 12);
        break;
    default: /* Install satOS */
        r.left = x + 3; r.top = y + 3; r.right = x + 29; r.bottom = y + 29;
        br = CreateSolidBrush(RGB(200, 212, 224)); FillRect(hdc, &r, br); DeleteObject(br);
        DrawEdge(hdc, &r, EDGE_RAISED, BF_RECT);
        r.left = x + 8; r.top = y + 8; r.right = x + 24; r.bottom = y + 24;
        br = CreateSolidBrush(RGB(231, 30, 37)); FillRect(hdc, &r, br); DeleteObject(br);
        r.left = x + 13; r.top = y + 13; r.right = x + 19; r.bottom = y + 19;
        br = CreateSolidBrush(RGB(240, 240, 240)); FillRect(hdc, &r, br); DeleteObject(br);
        break;
    }
}

#endif /* SATOS_BRAND_H */
