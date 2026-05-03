#include "../include/loogal.h"

int loogal_learn_directory(LoogalContext *ctx, const char *root) {
    if (!root || strlen(root) == 0) {
        fprintf(stderr, "[loogal:error] learn requires a directory\n");
        loogal_log_event("learn_error", "missing directory argument", "learn");
        return LOOGAL_ERR;
    }

    loogal_log_event("learn_start", "learn started", root);

    LoogalContext inner = {0};
    inner.json = false;
    inner.verbose = ctx ? ctx->verbose : false;
    inner.silent = true;
    inner.command = "learn_inner";

    int remember_rc = loogal_places_remember(&inner, root);
    if (remember_rc != LOOGAL_OK) {
        loogal_log_event("learn_error", "failed to remember learn root", root);
        return LOOGAL_ERR;
    }

    int scan_rc = loogal_scan_directory(&inner, root);
    if (scan_rc != LOOGAL_OK) {
        loogal_log_event("learn_error", "scan failed during learn", root);
        return LOOGAL_ERR;
    }

    loogal_log_event("learn_stop", "learn completed", root);

    if (ctx && ctx->json) {
        printf("{\"tool\":\"loogal\",\"command\":\"learn\",\"root\":\"%s\",\"status\":\"ok\"}\n", root);
    } else {
        printf("Loogal learn complete:\n");
        printf("  root:   %s\n", root);
        printf("  status: ok\n");
    }

    return LOOGAL_OK;
}
