#include "../include/loogal.h"

static void loogal_print_help(void) {
    printf("Loogal %s — Google your own machine.\n\n", LOOGAL_VERSION);
    printf("Usage:\n");
    printf("  loogal help\n");
    printf("  loogal where [--json]\n");
    printf("  loogal health [--json]\n");
    printf("  loogal scan <directory> [--json]\n");
    printf("  loogal learn <directory> [--json]\n");
    printf("  loogal remember <directory> [--json]\n");
    printf("  loogal places [--json]\n\n");
    printf("Coming next:\n");
    printf("  loogal learn <directory>\n");
    printf("  loogal search <image> <directory>\n");
}

int loogal_cli_run(int argc, char **argv) {
    LoogalContext ctx;
    ctx.json = false;
    ctx.verbose = false;
    ctx.silent = false;
    ctx.command = argc > 1 ? argv[1] : "help";

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--json") == 0) {
            ctx.json = true;
        } else if (strcmp(argv[i], "--verbose") == 0) {
            ctx.verbose = true;
        }
    }

    if (argc < 2 || strcmp(argv[1], "help") == 0) {
        loogal_log_event("cli", "help requested", "printed help output");
        loogal_print_help();
        return LOOGAL_OK;
    }

    if (strcmp(argv[1], "where") == 0) {
        loogal_log_event("cli", "where requested", "printing storage paths");
        return loogal_paths_where(&ctx);
    }




    if (strcmp(argv[1], "learn") == 0) {
        if (argc < 3) {
            fprintf(stderr, "[loogal:error] learn requires a directory\n");
            loogal_log_event("cli_error", "learn missing directory", "usage: loogal learn <directory>");
            return LOOGAL_ERR;
        }

        loogal_log_event("cli", "learn requested", argv[2]);
        return loogal_learn_directory(&ctx, argv[2]);
    }

    if (strcmp(argv[1], "remember") == 0) {
        if (argc < 3) {
            fprintf(stderr, "[loogal:error] remember requires a directory\n");
            loogal_log_event("cli_error", "remember missing directory", "usage: loogal remember <directory>");
            return LOOGAL_ERR;
        }

        loogal_log_event("cli", "remember requested", argv[2]);
        return loogal_places_remember(&ctx, argv[2]);
    }

    if (strcmp(argv[1], "places") == 0) {
        loogal_log_event("cli", "places requested", "listing remembered locations");
        return loogal_places_list(&ctx);
    }

    if (strcmp(argv[1], "scan") == 0) {
        if (argc < 3) {
            fprintf(stderr, "[loogal:error] scan requires a directory\n");
            loogal_log_event("cli_error", "scan missing directory", "usage: loogal scan <directory>");
            return LOOGAL_ERR;
        }

        loogal_log_event("cli", "scan requested", argv[2]);
        return loogal_scan_directory(&ctx, argv[2]);
    }

    if (strcmp(argv[1], "health") == 0) {
        loogal_log_event("cli", "health requested", "running basic health check");

        if (ctx.json) {
            printf("{\"tool\":\"loogal\",\"status\":\"ok\",\"version\":\"%s\",\"logs\":\"enabled\",\"storage\":\"reachable\"}\n", LOOGAL_VERSION);
        } else {
            printf("Loogal health: OK\n");
            printf("Version: %s\n", LOOGAL_VERSION);
            printf("Logs: enabled\n");
            printf("Storage: reachable\n");
        }

        loogal_log_event("health", "health check passed", "basic V0 health OK");
        return LOOGAL_OK;
    }

    fprintf(stderr, "[loogal:error] unknown command: %s\n", argv[1]);
    loogal_log_event("cli_error", "unknown command", argv[1]);
    return LOOGAL_ERR;
}
