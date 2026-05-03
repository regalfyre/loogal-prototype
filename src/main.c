#include "../include/loogal.h"

int main(int argc, char **argv) {
    if (loogal_logs_init() != LOOGAL_OK) {
        fprintf(stderr, "[loogal:error] failed to initialize logs\n");
        return LOOGAL_ERR;
    }

    const char *cmd = argc > 1 ? argv[1] : "help";
    loogal_log_event("start", "command started", cmd);

    int rc = loogal_cli_run(argc, argv);

    if (rc == LOOGAL_OK) {
        loogal_log_event("stop", "command completed", "success");
    } else {
        loogal_log_event("error", "command failed", "non-zero exit");
    }

    return rc;
}
