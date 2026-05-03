#include "../include/loogal.h"

const char *loogal_config_dir(void) {
    static char path[4096];
    const char *home = getenv("HOME");

    if (!home || strlen(home) == 0) {
        snprintf(path, sizeof(path), ".config/loogal");
    } else {
        snprintf(path, sizeof(path), "%s/.config/loogal", home);
    }

    return path;
}

const char *loogal_data_dir(void) {
    static char path[4096];
    const char *home = getenv("HOME");

    if (!home || strlen(home) == 0) {
        snprintf(path, sizeof(path), ".local/share/loogal");
    } else {
        snprintf(path, sizeof(path), "%s/.local/share/loogal", home);
    }

    return path;
}

const char *loogal_log_dir(void) {
    static char path[4096];
    const char *home = getenv("HOME");

    if (!home || strlen(home) == 0) {
        snprintf(path, sizeof(path), ".local/share/loogal/logs");
    } else {
        snprintf(path, sizeof(path), "%s/.local/share/loogal/logs", home);
    }

    return path;
}

int loogal_paths_where(LoogalContext *ctx) {
    if (ctx && ctx->json) {
        printf("{\"tool\":\"loogal\",\"config\":\"%s\",\"data\":\"%s\",\"logs\":\"%s\"}\n",
               loogal_config_dir(),
               loogal_data_dir(),
               loogal_log_dir());
    } else {
        printf("Loogal paths:\n");
        printf("  config: %s\n", loogal_config_dir());
        printf("  data:   %s\n", loogal_data_dir());
        printf("  logs:   %s\n", loogal_log_dir());
    }

    loogal_log_event("where", "reported loogal paths", loogal_data_dir());
    return LOOGAL_OK;
}
