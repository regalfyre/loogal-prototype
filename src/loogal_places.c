#include "../include/loogal.h"

const char *loogal_places_path(void) {
    static char path[4096];
    snprintf(path, sizeof(path), "%s/places.jsonl", loogal_data_dir());
    return path;
}

const char *loogal_places_dir(void) {
    static char path[4096];
    snprintf(path, sizeof(path), "%s/places/by_id", loogal_data_dir());
    return path;
}

static void loogal_json_escape(FILE *f, const char *s) {
    if (!s) return;

    for (const char *p = s; *p; p++) {
        switch (*p) {
            case '\\': fputs("\\\\", f); break;
            case '"':  fputs("\\\"", f); break;
            case '\n': fputs("\\n", f); break;
            case '\r': fputs("\\r", f); break;
            case '\t': fputs("\\t", f); break;
            default:   fputc(*p, f); break;
        }
    }
}

static unsigned long loogal_place_id(const char *s) {
    unsigned long hash = 1469598103934665603UL;

    if (!s) return hash;

    while (*s) {
        hash ^= (unsigned char)(*s);
        hash *= 1099511628211UL;
        s++;
    }

    return hash;
}

static int loogal_write_place_json(FILE *f, unsigned long id, const char *path) {
    long ts = (long)time(NULL);

    fprintf(f, "{\"id\":\"%lx\",\"ts\":%ld,\"tool\":\"loogal\",\"path\":\"", id, ts);
    loogal_json_escape(f, path);
    fprintf(f, "\",\"kind\":\"directory\",\"enabled\":true}\n");

    return LOOGAL_OK;
}

static int loogal_places_write_current(unsigned long id, const char *path) {
    if (loogal_ensure_dir(loogal_places_dir()) != LOOGAL_OK) {
        loogal_log_event("places_error", "cannot ensure current places directory", loogal_places_dir());
        return LOOGAL_ERR;
    }

    char current_path[4096];
    int needed = snprintf(current_path, sizeof(current_path), "%s/%lx.json", loogal_places_dir(), id);

    if (needed < 0 || needed >= (int)sizeof(current_path)) {
        fprintf(stderr, "[loogal:places-error] current place path too long for id: %lx\n", id);
        loogal_log_event("places_error", "current place path too long", path);
        return LOOGAL_ERR;
    }

    FILE *f = fopen(current_path, "w");
    if (!f) {
        fprintf(stderr, "[loogal:places-error] cannot write current place: %s\n", current_path);
        loogal_log_event("places_error", "cannot write current place", current_path);
        return LOOGAL_ERR;
    }

    loogal_write_place_json(f, id, path);
    fclose(f);

    loogal_log_event("places_current_upsert", "current place upserted", current_path);
    return LOOGAL_OK;
}

static int loogal_places_append_history(unsigned long id, const char *path) {
    FILE *f = fopen(loogal_places_path(), "a");
    if (!f) {
        fprintf(stderr, "[loogal:places-error] cannot open places history file: %s\n", loogal_places_path());
        loogal_log_event("places_error", "cannot open places history file", loogal_places_path());
        return LOOGAL_ERR;
    }

    loogal_write_place_json(f, id, path);
    fclose(f);

    loogal_log_event("places_history_append", "place history appended", path);
    return LOOGAL_OK;
}

int loogal_places_remember(LoogalContext *ctx, const char *path) {
    if (!path || strlen(path) == 0) {
        fprintf(stderr, "[loogal:error] remember requires a directory\n");
        loogal_log_event("places_error", "missing directory argument", "remember");
        return LOOGAL_ERR;
    }

    struct stat st;
    if (stat(path, &st) != 0) {
        fprintf(stderr, "[loogal:error] cannot access place: %s\n", path);
        loogal_log_event("places_error", "cannot access place", path);
        return LOOGAL_ERR;
    }

    if (!S_ISDIR(st.st_mode)) {
        fprintf(stderr, "[loogal:error] place is not a directory: %s\n", path);
        loogal_log_event("places_error", "place is not a directory", path);
        return LOOGAL_ERR;
    }

    if (loogal_ensure_dir(loogal_data_dir()) != LOOGAL_OK) {
        loogal_log_event("places_error", "cannot ensure data directory", loogal_data_dir());
        return LOOGAL_ERR;
    }

    unsigned long id = loogal_place_id(path);

    int current_rc = loogal_places_write_current(id, path);
    int history_rc = loogal_places_append_history(id, path);

    if (current_rc != LOOGAL_OK || history_rc != LOOGAL_OK) {
        loogal_log_event("places_error", "place write partially failed", path);
        return LOOGAL_ERR;
    }

    if (!ctx || !ctx->silent) {
        if (ctx && ctx->json) {
            printf("{\"tool\":\"loogal\",\"command\":\"remember\",\"id\":\"%lx\",\"path\":\"", id);
            loogal_json_escape(stdout, path);
            printf("\",\"status\":\"remembered\"}\n");
        } else {
            printf("Loogal remembered place:\n");
            printf("  id:   %lx\n", id);
            printf("  path: %s\n", path);
        }
    }

    loogal_log_event("places_remember", "place remembered", path);
    return LOOGAL_OK;
}

int loogal_places_list(LoogalContext *ctx) {
    DIR *dir = opendir(loogal_places_dir());

    if (!dir) {
        if (ctx && ctx->json) {
            printf("{\"tool\":\"loogal\",\"command\":\"places\",\"count\":0,\"places\":[]}\n");
        } else {
            printf("Loogal places:\n");
            printf("  none remembered yet\n");
        }

        loogal_log_event("places_list", "listed current places", "none");
        return LOOGAL_OK;
    }

    struct dirent *entry;
    long count = 0;

    if (ctx && ctx->json) {
        printf("{\"tool\":\"loogal\",\"command\":\"places\",\"places\":[");
    } else {
        printf("Loogal places:\n");
    }

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.') {
            continue;
        }

        char path[4096];
        int needed = snprintf(path, sizeof(path), "%s/%s", loogal_places_dir(), entry->d_name);

        if (needed < 0 || needed >= (int)sizeof(path)) {
            loogal_log_event("places_error", "place file path too long while listing", entry->d_name);
            continue;
        }

        FILE *f = fopen(path, "r");
        if (!f) {
            loogal_log_event("places_error", "cannot open current place while listing", path);
            continue;
        }

        char line[8192];
        if (!fgets(line, sizeof(line), f)) {
            fclose(f);
            loogal_log_event("places_error", "empty current place file", path);
            continue;
        }

        fclose(f);

        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[len - 1] = '\0';
            len--;
        }

        if (ctx && ctx->json) {
            if (count > 0) printf(",");
            printf("%s", line);
        } else {
            printf("  %ld. %s\n", count + 1, line);
        }

        count++;
    }

    closedir(dir);

    if (ctx && ctx->json) {
        printf("],\"count\":%ld}\n", count);
    } else if (count == 0) {
        printf("  none remembered yet\n");
    }

    loogal_log_event("places_list", "listed current places", loogal_places_dir());
    return LOOGAL_OK;
}
