#include <stdio.h>
#include <string.h>

#include "bridge_client.h"

int main(int argc, char **argv) {
    char cmd[1024] = "";
    char esc[1280];
    char body[1400];
    char resp[4096];
    char out[3800];
    int i;

    if (argc < 2) {
        fprintf(stderr, "Usage: linux <command> [args...]\n");
        return 2;
    }

    for (i = 1; i < argc; i++) {
        if (i > 1) strncat(cmd, " ", sizeof(cmd) - strlen(cmd) - 1);
        strncat(cmd, argv[i], sizeof(cmd) - strlen(cmd) - 1);
    }

    if (!bridge_init()) {
        fprintf(stderr, "linux.exe: failed to initialize Winsock\n");
        return 1;
    }

    bridge_json_escape(cmd, esc, sizeof(esc));
    _snprintf(body, sizeof(body) - 1, "\"command\":\"%s\",\"capture\":true", esc);
    body[sizeof(body) - 1] = '\0';

    if (!bridge_request("exec", body, resp, sizeof(resp))) {
        fprintf(stderr, "linux.exe: satos-bridge is unreachable\n");
        bridge_cleanup();
        return 1;
    }

    if (bridge_json_get_str(resp, "output", out, sizeof(out)) && out[0]) {
        fputs(out, stdout);
        if (out[strlen(out) - 1] != '\n') putchar('\n');
    }

    bridge_cleanup();
    return 0;
}
