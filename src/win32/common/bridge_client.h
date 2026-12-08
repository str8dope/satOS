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
    int online;
    int volume;
    int muted;
    int is_live;
    int battery_pct;
    int battery_charging;
    int radio_playing;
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

/* Low-level request: sends JSON payload (body fields inside {}), returns 1 on success. */
int bridge_request(const char *cmd, const char *extra_json_fields, char *out_buf, size_t out_sz);

/* High-level helpers */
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
int bridge_power(const char *action);
int bridge_wifi_list(SatosWifiEntry *items, int max_items);
int bridge_wifi_connect(const char *ssid, const char *password, char *err_out, size_t err_sz);
int bridge_radio_toggle(void);

/* Helper: JSON-escape src into dst */
void bridge_json_escape(const char *src, char *dst, size_t dst_sz);

/* Helper: extract string or int field from flat JSON object */
int bridge_json_get_str(const char *json, const char *key, char *out, size_t out_sz);
int bridge_json_get_int(const char *json, const char *key, int *out_val);

#endif /* SATOS_BRIDGE_CLIENT_H */
