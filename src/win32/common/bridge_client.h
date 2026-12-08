#ifndef SATOS_BRIDGE_CLIENT_H
#define SATOS_BRIDGE_CLIENT_H

#include <stddef.h>

#define SATOS_BRIDGE_DEFAULT_PORT 47320

typedef struct {
    unsigned long xid;
    int active;
    int minimized;
    int is_wine;
    char title[128];
} SatosWinEntry;

typedef struct {
    char name[96];
    char exec_cmd[256];
} SatosAppEntry;

typedef struct {
    char ssid[64];
    int signal;
    char security[32];
    int active;
} SatosWifiEntry;

typedef struct {
    char device[64];
    char size[32];
    char model[64];
} SatosDiskEntry;

typedef struct {
    char id[48];
    char name[64];
    char category[32];
    char desc[160];
    int installed;
} SatosStoreEntry;

typedef struct {
    char mac[32];
    char name[64];
    int connected;
} SatosBtEntry;

typedef struct {
    char id[64];
    char name[96];
    char family[32];
    int has_msstyles;
    int active;
} SatosThemeEntry;

typedef struct {
    char id[96];
    char name[96];
    char mode[16];
    char win_path[260];
} SatosWallpaperEntry;

typedef struct {
    int online;
    int volume;
    int muted;
    int is_live;
    int battery_pct;
    int battery_charging;
    int radio_playing;
    int trash_count;
    char ip[64];
    char wifi_ssid[64];
    char radio_now[96];
    char kernel[64];
    char arch[32];
    char wine_ver[64];
    char hostname[64];
    char mem_info[64];
} SatosSysStatus;

int bridge_init(void);
void bridge_cleanup(void);

int bridge_request(const char *cmd, const char *extra_json_fields, char *out_buf, size_t out_sz);

int bridge_get_windows(SatosWinEntry *items, int max_items);
int bridge_get_apps(SatosAppEntry *items, int max_items);
int bridge_get_status(SatosSysStatus *st);
int bridge_exec(const char *command);
int bridge_open_url(const char *url);
int bridge_window_action(const char *action, unsigned long xid);
int bridge_set_strut(const char *window_title, int bottom_px);
int bridge_set_volume(int delta, int toggle_mute);
int bridge_set_volume_abs(int pct);
int bridge_set_resolution(const char *mode);
int bridge_set_monitors(const char *layout);
int bridge_power(const char *action);
int bridge_wifi_list(SatosWifiEntry *items, int max_items);
int bridge_wifi_connect(const char *ssid, const char *password, char *err_out, size_t err_sz);
int bridge_radio_toggle(void);

/* v0.3: Installer wizard, Software Center, Recycle Bin, Bluetooth, Updates */
int bridge_get_disks(SatosDiskEntry *items, int max_items);
int bridge_install_start(const char *target, const char *hostname, const char *user, const char *password, char *err_out, size_t err_sz);
int bridge_install_status(int *running, int *rc, int *pct, char *step_out, size_t step_sz, char *log_out, size_t log_sz);
int bridge_store_list(SatosStoreEntry *items, int max_items);
int bridge_store_action(const char *app_id, const char *action, char *msg_out, size_t msg_sz);
int bridge_trash_move(const char *filename);
int bridge_trash_empty(void);
int bridge_bt_list(SatosBtEntry *items, int max_items);
int bridge_bt_connect(const char *mac, char *err_out, size_t err_sz);
int bridge_update_check(char *out_msg, size_t out_sz);

/* v0.4: Real Windows Themes (.msstyles / Classic) and Wallpaper selector */
int bridge_theme_list(SatosThemeEntry *items, int max_items);
int bridge_wallpaper_list(SatosWallpaperEntry *items, int max_items);
int bridge_theme_apply(const char *theme_id, const char *wallpaper_win_path, const char *mode, char *msg_out, size_t msg_sz);

void bridge_json_escape(const char *src, char *dst, size_t dst_sz);
int bridge_json_get_str(const char *json, const char *key, char *out, size_t out_sz);
int bridge_json_get_int(const char *json, const char *key, int *out_val);

#endif /* SATOS_BRIDGE_CLIENT_H */
