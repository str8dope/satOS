#ifndef SATOS_BRAND_H
#define SATOS_BRAND_H

#include <windows.h>
#include <shellapi.h>
#include <string.h>
#include <ctype.h>

#define SATOS_NAME         "satOS"
#define SATOS_VERSION      "0.4.0"
#define SATOS_CODENAME     "Classic"
#define SATOS_TITLE_SHORT  "satOS 0.4"
#define SATOS_TAGLINE      "Win32/Linux Operating System"

#define WM_SATOS_THEME_CHANGED (WM_APP + 42)
#define WM_SATOS_OPEN_RUN      (WM_APP + 43)

/* Authentic icon slots backed by original ReactOS icon DLLs & real .ico files */
enum SatosIconId {
    ICO_COMPUTER = 0,
    ICO_DOCUMENTS,
    ICO_RECYCLE_EMPTY,
    ICO_RECYCLE_FULL,
    ICO_CONTROL,
    ICO_DISPLAY,
    ICO_STORE,
    ICO_SETUP,
    ICO_ZONE,
    ICO_STR8DOPE,
    ICO_RADIO,
    ICO_TV,
    ICO_WEB,
    ICO_TERMINAL,
    ICO_PAINT,
    ICO_FOLDER,
    ICO_FILE_TXT,
    ICO_APP_GENERIC,
    ICO_PROGRAMS,
    ICO_RUN,
    ICO_INFO,
    ICO_REBOOT,
    ICO_SHUTDOWN,
    ICO_DESKTOP,
    ICO_NET_ON,
    ICO_NET_OFF,
    ICO_VOL_ON,
    ICO_VOL_MUTE,
    ICO_START,
    ICO_CALC,
    ICO_NOTEPAD,
    ICO_SOL,
    ICO_WINMINE,
    ICO_TASKMGR,
    ICO_COUNT
};

typedef struct {
    HICON large_ico[ICO_COUNT];
    HICON small_ico[ICO_COUNT];
} SatosIconCache;

static inline int satos_stristr(const char *hay, const char *needle) {
    size_t nlen = strlen(needle);
    if (!hay || !needle || nlen == 0) return 0;
    for (; *hay; hay++) {
        size_t i = 0;
        while (i < nlen && hay[i] && tolower((unsigned char)hay[i]) == tolower((unsigned char)needle[i])) {
            i++;
        }
        if (i == nlen) return 1;
    }
    return 0;
}

static inline void satos_load_ico_pair(const char *path, int res_id, HICON *out_large, HICON *out_small) {
    HICON hl = NULL, hs = NULL;
    if (path && path[0]) {
        size_t len = strlen(path);
        if (len > 4 && _stricmp(path + len - 4, ".ico") == 0) {
            hl = (HICON)LoadImageA(NULL, path, IMAGE_ICON, 32, 32, LR_LOADFROMFILE);
            hs = (HICON)LoadImageA(NULL, path, IMAGE_ICON, 16, 16, LR_LOADFROMFILE);
        } else {
            ExtractIconExA(path, res_id, &hl, &hs, 1);
        }
    }
    if (hl && !hs) hs = CopyIcon(hl);
    if (hs && !hl) hl = CopyIcon(hs);
    if (hl) *out_large = hl;
    if (hs) *out_small = hs;
}

static inline void satos_load_with_fallback(
    SatosIconCache *c, int slot,
    const char *p1, int id1,
    const char *p2, int id2
) {
    c->large_ico[slot] = NULL;
    c->small_ico[slot] = NULL;
    satos_load_ico_pair(p1, id1, &c->large_ico[slot], &c->small_ico[slot]);
    if (!c->large_ico[slot] && p2) {
        satos_load_ico_pair(p2, id2, &c->large_ico[slot], &c->small_ico[slot]);
    }
    if (!c->large_ico[slot]) {
        c->large_ico[slot] = CopyIcon(LoadIconA(NULL, IDI_APPLICATION));
        c->small_ico[slot] = CopyIcon(LoadIconA(NULL, IDI_APPLICATION));
    }
}

static inline void satos_icons_init(SatosIconCache *c) {
    const char *S32 = "C:\\satOS\\assets\\ros-shell32.dll";
    const char *EXP = "C:\\satOS\\assets\\ros-explorer.exe";
    const char *NET = "C:\\satOS\\assets\\ros-netshell.dll";
    const char *MMS = "C:\\satOS\\assets\\ros-mmsys.cpl";
    const char *DSK = "C:\\satOS\\assets\\ros-desk.cpl";
    const char *APW = "C:\\satOS\\assets\\ros-appwiz.cpl";
    const char *SUP = "C:\\satOS\\assets\\ros-setupapi.dll";
    const char *W32 = "shell32.dll";

    memset(c, 0, sizeof(*c));
    /* Negative numbers in ExtractIconExA address exact Win32 RT_GROUP_ICON resource IDs */
    satos_load_with_fallback(c, ICO_COMPUTER,      S32, -16,   W32, -16);
    satos_load_with_fallback(c, ICO_DOCUMENTS,     S32, -235,  S32, -4);
    satos_load_with_fallback(c, ICO_RECYCLE_EMPTY, S32, -32,   W32, -32);
    satos_load_with_fallback(c, ICO_RECYCLE_FULL,  S32, -33,   W32, -33);
    satos_load_with_fallback(c, ICO_CONTROL,       S32, -22,   W32, -22);
    satos_load_with_fallback(c, ICO_DISPLAY,       DSK, -100,  S32, -35);
    satos_load_with_fallback(c, ICO_STORE,         APW, -1500, S32, -271);
    satos_load_with_fallback(c, ICO_SETUP,         SUP, -54,   S32, -271);
    satos_load_with_fallback(c, ICO_ZONE,          "C:\\satOS\\assets\\zone.ico", 0, MMS, -4361);
    satos_load_with_fallback(c, ICO_STR8DOPE,      "C:\\satOS\\assets\\str8dope.ico", 0, MMS, -3007);
    satos_load_with_fallback(c, ICO_RADIO,         MMS, -3007, S32, -41);
    satos_load_with_fallback(c, ICO_TV,            S32, -224,  MMS, -4364);
    satos_load_with_fallback(c, ICO_WEB,           S32, -14,   EXP, -253);
    satos_load_with_fallback(c, ICO_TERMINAL,      "C:\\satOS\\reactos\\ros-cmd.exe", 0, S32, -3);
    satos_load_with_fallback(c, ICO_PAINT,         "C:\\satOS\\reactos\\mspaint.exe", 0, S32, -250);
    satos_load_with_fallback(c, ICO_FOLDER,        S32, -4,    W32, -4);
    satos_load_with_fallback(c, ICO_FILE_TXT,      S32, -152,  S32, -1);
    satos_load_with_fallback(c, ICO_APP_GENERIC,   S32, -3,    W32, -3);
    satos_load_with_fallback(c, ICO_PROGRAMS,      S32, -20,   W32, -20);
    satos_load_with_fallback(c, ICO_RUN,           S32, -177,  S32, -25);
    satos_load_with_fallback(c, ICO_INFO,          S32, -1001, S32, -24);
    satos_load_with_fallback(c, ICO_REBOOT,        S32, -45,   W32, -45);
    satos_load_with_fallback(c, ICO_SHUTDOWN,      S32, -28,   W32, -28);
    satos_load_with_fallback(c, ICO_DESKTOP,       S32, -35,   W32, -35);
    satos_load_with_fallback(c, ICO_NET_ON,        NET, -109,  S32, -18);
    satos_load_with_fallback(c, ICO_NET_OFF,       NET, -106,  S32, -11);
    satos_load_with_fallback(c, ICO_VOL_ON,        MMS, -3004, S32, -41);
    satos_load_with_fallback(c, ICO_VOL_MUTE,      MMS, -4390, S32, -200);
    satos_load_with_fallback(c, ICO_START,         EXP, -100,  S32, -16);
    satos_load_with_fallback(c, ICO_CALC,          "C:\\satOS\\reactos\\calc.exe", 0, S32, -3);
    satos_load_with_fallback(c, ICO_NOTEPAD,       "C:\\satOS\\reactos\\notepad.exe", 0, S32, -152);
    satos_load_with_fallback(c, ICO_SOL,           "C:\\satOS\\reactos\\sol.exe", 0, MMS, -4361);
    satos_load_with_fallback(c, ICO_WINMINE,       "C:\\satOS\\reactos\\winmine.exe", 0, MMS, -4361);
    satos_load_with_fallback(c, ICO_TASKMGR,       "C:\\satOS\\reactos\\taskmgr.exe", 0, S32, -3);
}

static inline void satos_icons_free(SatosIconCache *c) {
    int i;
    for (i = 0; i < ICO_COUNT; i++) {
        if (c->large_ico[i]) DestroyIcon(c->large_ico[i]);
        if (c->small_ico[i]) DestroyIcon(c->small_ico[i]);
        c->large_ico[i] = NULL;
        c->small_ico[i] = NULL;
    }
}

static inline HICON satos_icon_for_window(const SatosIconCache *c, const char *title) {
    if (satos_stristr(title, "paint")) return c->small_ico[ICO_PAINT];
    if (satos_stristr(title, "solitaire") || satos_stristr(title, "spider")) return c->small_ico[ICO_SOL];
    if (satos_stristr(title, "minesweeper") || satos_stristr(title, "wine mine")) return c->small_ico[ICO_WINMINE];
    if (satos_stristr(title, "calc")) return c->small_ico[ICO_CALC];
    if (satos_stristr(title, "notepad") || satos_stristr(title, "wordpad")) return c->small_ico[ICO_NOTEPAD];
    if (satos_stristr(title, "task manager")) return c->small_ico[ICO_TASKMGR];
    if (satos_stristr(title, "terminal") || satos_stristr(title, "xterm") || satos_stristr(title, "command prompt") || satos_stristr(title, "bash")) return c->small_ico[ICO_TERMINAL];
    if (satos_stristr(title, "firefox") || satos_stristr(title, "mozilla")) return c->small_ico[ICO_WEB];
    if (satos_stristr(title, "pcmanfm") || satos_stristr(title, "file") || satos_stristr(title, "home") || satos_stristr(title, "desktop")) return c->small_ico[ICO_FOLDER];
    if (satos_stristr(title, "control panel") || satos_stristr(title, "display")) return c->small_ico[ICO_DISPLAY];
    if (satos_stristr(title, "software center")) return c->small_ico[ICO_STORE];
    if (satos_stristr(title, "setup")) return c->small_ico[ICO_SETUP];
    if (satos_stristr(title, "gaming zone") || satos_stristr(title, "zone")) return c->small_ico[ICO_ZONE];
    if (satos_stristr(title, "about")) return c->small_ico[ICO_INFO];
    if (satos_stristr(title, "run")) return c->small_ico[ICO_RUN];
    return c->small_ico[ICO_APP_GENERIC];
}

static inline HFONT satos_create_ui_font(int pt_height, int weight) {
    return CreateFontA(
        pt_height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Tahoma"
    );
}

#endif /* SATOS_BRAND_H */
