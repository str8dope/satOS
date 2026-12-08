#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_client.h"

static int g_wsa_ready = 0;
static int g_bridge_port = SATOS_BRIDGE_DEFAULT_PORT;
static char g_bridge_token[128] = "";

static void load_token_from_file(const char *path) {
    FILE *f;
    char line[128];
    size_t n;
    if (!path || !path[0]) return;
    f = fopen(path, "rb");
    if (!f) return;
    if (fgets(line, sizeof(line), f)) {
        n = strlen(line);
        while (n > 0 && (line[n - 1] == '\r' || line[n - 1] == '\n' || line[n - 1] == ' ')) {
            line[--n] = '\0';
        }
        strncpy(g_bridge_token, line, sizeof(g_bridge_token) - 1);
        g_bridge_token[sizeof(g_bridge_token) - 1] = '\0';
    }
    fclose(f);
}

static void refresh_bridge_config(void) {
    char buf[256];
    DWORD n;
    n = GetEnvironmentVariableA("SATOS_BRIDGE_PORT", buf, sizeof(buf));
    if (n > 0 && n < sizeof(buf)) {
        int p = atoi(buf);
        if (p > 0 && p < 65536) g_bridge_port = p;
    }
    n = GetEnvironmentVariableA("SATOS_BRIDGE_TOKEN", buf, sizeof(buf));
    if (n > 0 && n < sizeof(g_bridge_token)) {
        strcpy(g_bridge_token, buf);
        return;
    }
    if (g_bridge_token[0] == '\0') {
        n = GetEnvironmentVariableA("SATOS_BRIDGE_TOKEN_FILE", buf, sizeof(buf));
        if (n > 0 && n < sizeof(buf)) {
            load_token_from_file(buf);
        }
    }
    if (g_bridge_token[0] == '\0') {
        load_token_from_file("Z:\\run\\user\\1000\\satos-bridge.token");
    }
    if (g_bridge_token[0] == '\0') {
        load_token_from_file("Z:\\tmp\\satos-bridge.token");
    }
}

int bridge_init(void) {
    WSADATA wsa;
    if (!g_wsa_ready) {
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            return 0;
        }
        g_wsa_ready = 1;
    }
    refresh_bridge_config();
    return 1;
}

void bridge_cleanup(void) {
    if (g_wsa_ready) {
        WSACleanup();
        g_wsa_ready = 0;
    }
}

void bridge_json_escape(const char *src, char *dst, size_t dst_sz) {
    size_t o = 0;
    const unsigned char *p = (const unsigned char *)src;
    if (!dst || dst_sz == 0) return;
    while (*p && o + 2 < dst_sz) {
        if (*p == '"' || *p == '\\') {
            if (o + 3 >= dst_sz) break;
            dst[o++] = '\\';
            dst[o++] = (char)*p;
        } else if (*p == '\n') {
            if (o + 3 >= dst_sz) break;
            dst[o++] = '\\';
            dst[o++] = 'n';
        } else if (*p == '\r') {
            if (o + 3 >= dst_sz) break;
            dst[o++] = '\\';
            dst[o++] = 'r';
        } else if (*p == '\t') {
            if (o + 3 >= dst_sz) break;
            dst[o++] = '\\';
            dst[o++] = 't';
        } else if (*p >= 32 && *p < 127) {
            dst[o++] = (char)*p;
        }
        p++;
    }
    dst[o] = '\0';
}

int bridge_request(const char *cmd, const char *extra_json_fields, char *out_buf, size_t out_sz) {
    SOCKET s;
    struct sockaddr_in addr;
    DWORD timeout_ms = 1200;
    char req[2048];
    char tok_esc[256];
    int req_len;
    int sent = 0;
    size_t got = 0;

    if (!g_wsa_ready && !bridge_init()) return 0;
    if (g_bridge_token[0] == '\0') refresh_bridge_config();

    bridge_json_escape(g_bridge_token, tok_esc, sizeof(tok_esc));
    if (extra_json_fields && extra_json_fields[0]) {
        req_len = _snprintf(req, sizeof(req) - 1,
                            "{\"token\":\"%s\",\"cmd\":\"%s\",%s}\n",
                            tok_esc, cmd, extra_json_fields);
    } else {
        req_len = _snprintf(req, sizeof(req) - 1,
                            "{\"token\":\"%s\",\"cmd\":\"%s\"}\n",
                            tok_esc, cmd);
    }
    if (req_len <= 0 || req_len >= (int)sizeof(req)) return 0;
    req[req_len] = '\0';

    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return 0;

    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout_ms, sizeof(timeout_ms));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&timeout_ms, sizeof(timeout_ms));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)g_bridge_port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (connect(s, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        closesocket(s);
        return 0;
    }

    while (sent < req_len) {
        int n = send(s, req + sent, req_len - sent, 0);
        if (n <= 0) {
            closesocket(s);
            return 0;
        }
        sent += n;
    }

    if (out_buf && out_sz > 1) {
        while (got + 1 < out_sz) {
            int n = recv(s, out_buf + got, (int)(out_sz - 1 - got), 0);
            if (n <= 0) break;
            got += (size_t)n;
            if (memchr(out_buf, '\n', got) != NULL) break;
        }
        out_buf[got] = '\0';
    }

    closesocket(s);
    return (got > 0 || !out_buf);
}

static const char *find_json_key(const char *json, const char *key) {
    char pat[96];
    const char *p;
    _snprintf(pat, sizeof(pat) - 1, "\"%s\"", key);
    pat[sizeof(pat) - 1] = '\0';
    p = strstr(json, pat);
    if (!p) return NULL;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == ':') p++;
    return p;
}

int bridge_json_get_str(const char *json, const char *key, char *out, size_t out_sz) {
    const char *p = find_json_key(json, key);
    size_t o = 0;
    if (!p || *p != '"' || !out || out_sz == 0) return 0;
    p++;
    while (*p && *p != '"' && o + 1 < out_sz) {
        if (*p == '\\' && p[1]) {
            p++;
            if (*p == 'n') out[o++] = '\n';
            else if (*p == 't') out[o++] = '\t';
            else out[o++] = *p;
        } else {
            out[o++] = *p;
        }
        p++;
    }
    out[o] = '\0';
    return 1;
}

int bridge_json_get_int(const char *json, const char *key, int *out_val) {
    const char *p = find_json_key(json, key);
    if (!p || !out_val) return 0;
    if (strncmp(p, "true", 4) == 0) {
        *out_val = 1;
        return 1;
    }
    if (strncmp(p, "false", 5) == 0) {
        *out_val = 0;
        return 1;
    }
    *out_val = (int)strtol(p, NULL, 10);
    return 1;
}

static const char *next_object_in_array(const char *p, char *obj_buf, size_t obj_sz) {
    const char *start, *end;
    int depth = 0;
    int in_str = 0;
    size_t len;

    while (*p && *p != '{' && *p != ']') p++;
    if (*p != '{') return NULL;
    start = p;
    while (*p) {
        if (*p == '"' && (p == start || p[-1] != '\\')) {
            in_str = !in_str;
        } else if (!in_str) {
            if (*p == '{') depth++;
            else if (*p == '}') {
                depth--;
                if (depth == 0) {
                    end = p + 1;
                    len = (size_t)(end - start);
                    if (len >= obj_sz) len = obj_sz - 1;
                    memcpy(obj_buf, start, len);
                    obj_buf[len] = '\0';
                    return end;
                }
            }
        }
        p++;
    }
    return NULL;
}

int bridge_get_windows(SatosWinEntry *items, int max_items) {
    char resp[16384];
    char obj[1024];
    const char *p;
    int count = 0;

    if (!bridge_request("windows", NULL, resp, sizeof(resp))) return 0;
    p = strstr(resp, "\"items\"");
    if (!p) return 0;
    p = strchr(p, '[');
    if (!p) return 0;
    p++;

    while (count < max_items && (p = next_object_in_array(p, obj, sizeof(obj))) != NULL) {
        int xid = 0, active = 0, minimized = 0, is_wine = 0;
        memset(&items[count], 0, sizeof(SatosWinEntry));
        bridge_json_get_int(obj, "xid", &xid);
        bridge_json_get_int(obj, "active", &active);
        bridge_json_get_int(obj, "minimized", &minimized);
        bridge_json_get_int(obj, "is_wine", &is_wine);
        bridge_json_get_str(obj, "title", items[count].title, sizeof(items[count].title));
        items[count].xid = (unsigned long)xid;
        items[count].active = active;
        items[count].minimized = minimized;
        items[count].is_wine = is_wine;
        if (items[count].xid != 0 && items[count].title[0] != '\0') {
            count++;
        }
    }
    return count;
}

int bridge_get_apps(SatosAppEntry *items, int max_items) {
    char resp[16384];
    char obj[1024];
    const char *p;
    int count = 0;

    if (!bridge_request("apps", NULL, resp, sizeof(resp))) return 0;
    p = strstr(resp, "\"items\"");
    if (!p) return 0;
    p = strchr(p, '[');
    if (!p) return 0;
    p++;

    while (count < max_items && (p = next_object_in_array(p, obj, sizeof(obj))) != NULL) {
        memset(&items[count], 0, sizeof(SatosAppEntry));
        bridge_json_get_str(obj, "name", items[count].name, sizeof(items[count].name));
        bridge_json_get_str(obj, "exec", items[count].exec_cmd, sizeof(items[count].exec_cmd));
        if (items[count].name[0] && items[count].exec_cmd[0]) {
            count++;
        }
    }
    return count;
}

int bridge_get_status(SatosSysStatus *st) {
    char resp[4096];
    memset(st, 0, sizeof(*st));
    st->volume = 80;
    st->battery_pct = -1;
    if (!bridge_request("status", NULL, resp, sizeof(resp))) return 0;
    bridge_json_get_int(resp, "online", &st->online);
    bridge_json_get_int(resp, "volume", &st->volume);
    bridge_json_get_int(resp, "muted", &st->muted);
    bridge_json_get_int(resp, "is_live", &st->is_live);
    bridge_json_get_int(resp, "battery_pct", &st->battery_pct);
    bridge_json_get_int(resp, "battery_charging", &st->battery_charging);
    bridge_json_get_int(resp, "radio_playing", &st->radio_playing);
    bridge_json_get_str(resp, "ip", st->ip, sizeof(st->ip));
    bridge_json_get_str(resp, "wifi_ssid", st->wifi_ssid, sizeof(st->wifi_ssid));
    bridge_json_get_str(resp, "radio_now", st->radio_now, sizeof(st->radio_now));
    bridge_json_get_str(resp, "kernel", st->kernel, sizeof(st->kernel));
    bridge_json_get_str(resp, "arch", st->arch, sizeof(st->arch));
    bridge_json_get_str(resp, "wine", st->wine_ver, sizeof(st->wine_ver));
    bridge_json_get_str(resp, "hostname", st->hostname, sizeof(st->hostname));
    bridge_json_get_str(resp, "mem", st->mem_info, sizeof(st->mem_info));
    return 1;
}

int bridge_exec(const char *command) {
    char esc[1024];
    char body[1152];
    char resp[512];
    bridge_json_escape(command, esc, sizeof(esc));
    _snprintf(body, sizeof(body) - 1, "\"command\":\"%s\"", esc);
    body[sizeof(body) - 1] = '\0';
    return bridge_request("exec", body, resp, sizeof(resp));
}

int bridge_open_url(const char *url) {
    char esc[1024];
    char body[1152];
    char resp[512];
    bridge_json_escape(url, esc, sizeof(esc));
    _snprintf(body, sizeof(body) - 1, "\"url\":\"%s\"", esc);
    body[sizeof(body) - 1] = '\0';
    return bridge_request("open_url", body, resp, sizeof(resp));
}

int bridge_window_action(const char *action, unsigned long xid) {
    char body[128];
    char resp[512];
    _snprintf(body, sizeof(body) - 1, "\"action\":\"%s\",\"xid\":%lu", action, xid);
    body[sizeof(body) - 1] = '\0';
    return bridge_request("window_action", body, resp, sizeof(resp));
}

int bridge_set_strut(const char *window_title, int bottom_px) {
    char esc[256];
    char body[384];
    char resp[512];
    bridge_json_escape(window_title, esc, sizeof(esc));
    _snprintf(body, sizeof(body) - 1, "\"title\":\"%s\",\"bottom\":%d", esc, bottom_px);
    body[sizeof(body) - 1] = '\0';
    return bridge_request("set_strut", body, resp, sizeof(resp));
}

int bridge_set_volume(int delta, int toggle_mute) {
    char body[128];
    char resp[512];
    _snprintf(body, sizeof(body) - 1, "\"delta\":%d,\"toggle_mute\":%s", delta, toggle_mute ? "true" : "false");
    body[sizeof(body) - 1] = '\0';
    return bridge_request("volume", body, resp, sizeof(resp));
}

int bridge_set_volume_abs(int pct) {
    char body[128];
    char resp[512];
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    _snprintf(body, sizeof(body) - 1, "\"set\":%d", pct);
    body[sizeof(body) - 1] = '\0';
    return bridge_request("volume", body, resp, sizeof(resp));
}

int bridge_set_resolution(const char *mode) {
    char esc[64];
    char body[128];
    char resp[512];
    bridge_json_escape(mode, esc, sizeof(esc));
    _snprintf(body, sizeof(body) - 1, "\"mode\":\"%s\"", esc);
    body[sizeof(body) - 1] = '\0';
    return bridge_request("resolution", body, resp, sizeof(resp));
}

int bridge_power(const char *action) {
    char esc[64];
    char body[128];
    char resp[512];
    bridge_json_escape(action, esc, sizeof(esc));
    _snprintf(body, sizeof(body) - 1, "\"action\":\"%s\"", esc);
    body[sizeof(body) - 1] = '\0';
    return bridge_request("power", body, resp, sizeof(resp));
}

int bridge_wifi_list(SatosWifiEntry *items, int max_items) {
    char resp[16384];
    char obj[512];
    const char *p;
    int count = 0;

    if (!bridge_request("wifi_list", NULL, resp, sizeof(resp))) return 0;
    p = strstr(resp, "\"items\"");
    if (!p) return 0;
    p = strchr(p, '[');
    if (!p) return 0;
    p++;

    while (count < max_items && (p = next_object_in_array(p, obj, sizeof(obj))) != NULL) {
        memset(&items[count], 0, sizeof(SatosWifiEntry));
        bridge_json_get_str(obj, "ssid", items[count].ssid, sizeof(items[count].ssid));
        bridge_json_get_int(obj, "signal", &items[count].signal);
        bridge_json_get_str(obj, "security", items[count].security, sizeof(items[count].security));
        bridge_json_get_int(obj, "active", &items[count].active);
        if (items[count].ssid[0]) count++;
    }
    return count;
}

int bridge_wifi_connect(const char *ssid, const char *password, char *err_out, size_t err_sz) {
    char s_esc[160], p_esc[256], body[512], resp[1024];
    int ok = 0;
    bridge_json_escape(ssid, s_esc, sizeof(s_esc));
    bridge_json_escape(password ? password : "", p_esc, sizeof(p_esc));
    _snprintf(body, sizeof(body) - 1, "\"ssid\":\"%s\",\"password\":\"%s\"", s_esc, p_esc);
    body[sizeof(body) - 1] = '\0';
    if (!bridge_request("wifi_connect", body, resp, sizeof(resp))) {
        if (err_out && err_sz) strncpy(err_out, "satos-bridge unreachable", err_sz - 1);
        return 0;
    }
    bridge_json_get_int(resp, "ok", &ok);
    if (!ok && err_out && err_sz) {
        if (!bridge_json_get_str(resp, "error", err_out, err_sz)) {
            strncpy(err_out, "Connection failed", err_sz - 1);
        }
    }
    return ok != 0;
}

int bridge_radio_toggle(void) {
    char resp[512];
    return bridge_request("radio_toggle", NULL, resp, sizeof(resp));
}
