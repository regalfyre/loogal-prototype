#include "../include/loogal.h"

static long loogal_run_id_value = 0;

static long loogal_run_id(void) {
    if (loogal_run_id_value == 0) {
        /*
          Parallel-safe V0 run_id:
          seconds timestamp gives time context.
          process id prevents same-second command collisions.
        */
        loogal_run_id_value = ((long)time(NULL) * 100000L) + (long)getpid();
    }

    return loogal_run_id_value;
}

static void loogal_json_escape(FILE *f, const char *s) {
    if (!s) return;

    for (const char *p = s; *p; p++) {
        switch (*p) {
            case '\\':
                fputs("\\\\", f);
                break;
            case '"':
                fputs("\\\"", f);
                break;
            case '\n':
                fputs("\\n", f);
                break;
            case '\r':
                fputs("\\r", f);
                break;
            case '\t':
                fputs("\\t", f);
                break;
            default:
                fputc(*p, f);
                break;
        }
    }
}

int loogal_ensure_dir(const char *path) {
    if (!path || strlen(path) == 0) {
        return LOOGAL_ERR;
    }

    char tmp[4096];
    snprintf(tmp, sizeof(tmp), "%s", path);

    size_t len = strlen(tmp);
    if (len == 0) {
        return LOOGAL_ERR;
    }

    if (tmp[len - 1] == '/') {
        tmp[len - 1] = '\0';
    }

    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';

            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
                fprintf(stderr, "[loogal:mkdir-error] %s: %s\n", tmp, strerror(errno));
                return LOOGAL_ERR;
            }

            *p = '/';
        }
    }

    if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
        fprintf(stderr, "[loogal:mkdir-error] %s: %s\n", tmp, strerror(errno));
        return LOOGAL_ERR;
    }

    return LOOGAL_OK;
}

int loogal_logs_init(void) {
    if (loogal_ensure_dir(loogal_config_dir()) != LOOGAL_OK) {
        fprintf(stderr, "[loogal:error] cannot create config dir: %s\n", loogal_config_dir());
        return LOOGAL_ERR;
    }

    if (loogal_ensure_dir(loogal_data_dir()) != LOOGAL_OK) {
        fprintf(stderr, "[loogal:error] cannot create data dir: %s\n", loogal_data_dir());
        return LOOGAL_ERR;
    }

    if (loogal_ensure_dir(loogal_log_dir()) != LOOGAL_OK) {
        fprintf(stderr, "[loogal:error] cannot create log dir: %s\n", loogal_log_dir());
        return LOOGAL_ERR;
    }

    return LOOGAL_OK;
}

int loogal_log_event(const char *type, const char *summary, const char *detail) {
    char log_path[4096];
    snprintf(log_path, sizeof(log_path), "%s/loogal.jsonl", loogal_log_dir());

    FILE *f = fopen(log_path, "a");
    if (!f) {
        fprintf(stderr, "[loogal:log-error] cannot open log file: %s: %s\n", log_path, strerror(errno));
        return LOOGAL_ERR;
    }

    long ts = (long)time(NULL);
    long rid = loogal_run_id();
    long pid = (long)getpid();

    fprintf(f, "{\"ts\":%ld,\"run_id\":%ld,\"pid\":%ld,\"tool\":\"loogal\",\"type\":\"",
            ts, rid, pid);

    loogal_json_escape(f, type ? type : "unknown");

    fprintf(f, "\",\"summary\":\"");
    loogal_json_escape(f, summary ? summary : "");

    fprintf(f, "\",\"detail\":\"");
    loogal_json_escape(f, detail ? detail : "");

    fprintf(f, "\"}\n");

    fclose(f);

    if (type && strstr(type, "error") != NULL) {
        fprintf(stderr, "[loogal:%s] %s — %s\n",
                type,
                summary ? summary : "",
                detail ? detail : "");
    }

    return LOOGAL_OK;
}
