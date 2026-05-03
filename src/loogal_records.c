#include "../include/loogal.h"

const char *loogal_records_path(void) {
    static char path[4096];
    snprintf(path, sizeof(path), "%s/records.jsonl", loogal_data_dir());
    return path;
}

const char *loogal_records_dir(void) {
    static char path[4096];
    snprintf(path, sizeof(path), "%s/records/by_id", loogal_data_dir());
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

static unsigned long loogal_simple_path_id(const char *s) {
    unsigned long hash = 1469598103934665603UL;

    if (!s) return hash;

    while (*s) {
        hash ^= (unsigned char)(*s);
        hash *= 1099511628211UL;
        s++;
    }

    return hash;
}

static int loogal_write_record_json(FILE *f, unsigned long id, const char *path, const char *kind, long size, long mtime, bool is_image) {
    long ts = (long)time(NULL);

    fprintf(f, "{\"id\":\"%lx\",\"ts\":%ld,\"tool\":\"loogal\",\"path\":\"", id, ts);
    loogal_json_escape(f, path);
    fprintf(f, "\",\"kind\":\"");
    loogal_json_escape(f, kind ? kind : "file");
    fprintf(f, "\",\"size\":%ld,\"mtime\":%ld,\"is_image\":%s}\n",
            size,
            mtime,
            is_image ? "true" : "false");

    return LOOGAL_OK;
}

static int loogal_records_write_current(unsigned long id, const char *path, const char *kind, long size, long mtime, bool is_image) {
    if (loogal_ensure_dir(loogal_records_dir()) != LOOGAL_OK) {
        loogal_log_event("records_error", "cannot ensure current records directory", loogal_records_dir());
        return LOOGAL_ERR;
    }

    char current_path[4096];
    int needed = snprintf(current_path, sizeof(current_path), "%s/%lx.json", loogal_records_dir(), id);

    if (needed < 0 || needed >= (int)sizeof(current_path)) {
        fprintf(stderr, "[loogal:records-error] current record path too long for id: %lx\n", id);
        loogal_log_event("records_error", "current record path too long", path);
        return LOOGAL_ERR;
    }

    FILE *f = fopen(current_path, "w");
    if (!f) {
        fprintf(stderr, "[loogal:records-error] cannot write current record: %s\n", current_path);
        loogal_log_event("records_error", "cannot write current record", current_path);
        return LOOGAL_ERR;
    }

    loogal_write_record_json(f, id, path, kind, size, mtime, is_image);
    fclose(f);

    loogal_log_event("records_current_upsert", "current record upserted", current_path);
    return LOOGAL_OK;
}

static int loogal_records_append_history(unsigned long id, const char *path, const char *kind, long size, long mtime, bool is_image) {
    FILE *f = fopen(loogal_records_path(), "a");
    if (!f) {
        fprintf(stderr, "[loogal:records-error] cannot open history records file: %s\n", loogal_records_path());
        loogal_log_event("records_error", "cannot open history records file", loogal_records_path());
        return LOOGAL_ERR;
    }

    loogal_write_record_json(f, id, path, kind, size, mtime, is_image);
    fclose(f);

    loogal_log_event("records_history_append", "history record appended", path);
    return LOOGAL_OK;
}

int loogal_records_append_file(const char *path, const char *kind, long size, long mtime, bool is_image) {
    if (!path || strlen(path) == 0) {
        loogal_log_event("records_error", "missing path", "cannot append record");
        return LOOGAL_ERR;
    }

    if (loogal_ensure_dir(loogal_data_dir()) != LOOGAL_OK) {
        loogal_log_event("records_error", "cannot ensure data directory", loogal_data_dir());
        return LOOGAL_ERR;
    }

    unsigned long id = loogal_simple_path_id(path);

    int current_rc = loogal_records_write_current(id, path, kind, size, mtime, is_image);
    int history_rc = loogal_records_append_history(id, path, kind, size, mtime, is_image);

    if (current_rc != LOOGAL_OK || history_rc != LOOGAL_OK) {
        loogal_log_event("records_error", "record write partially failed", path);
        return LOOGAL_ERR;
    }

    loogal_log_event("records_append", "record stored", path);
    return LOOGAL_OK;
}
