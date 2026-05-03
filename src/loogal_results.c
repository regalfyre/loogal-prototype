#include "../include/loogal.h"

const char *loogal_last_results_path(void) {
    static char path[4096];
    snprintf(path, sizeof(path), "%s/last_results.jsonl", loogal_data_dir());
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

int loogal_results_begin(const char *target, const char *directory) {
    if (loogal_ensure_dir(loogal_data_dir()) != LOOGAL_OK) {
        loogal_log_event("results_error", "cannot ensure data directory", loogal_data_dir());
        return LOOGAL_ERR;
    }

    FILE *f = fopen(loogal_last_results_path(), "w");
    if (!f) {
        fprintf(stderr, "[loogal:results-error] cannot write last results: %s\n", loogal_last_results_path());
        loogal_log_event("results_error", "cannot write last results", loogal_last_results_path());
        return LOOGAL_ERR;
    }

    long ts = (long)time(NULL);

    fprintf(f, "{\"type\":\"header\",\"ts\":%ld,\"tool\":\"loogal\",\"target\":\"", ts);
    loogal_json_escape(f, target ? target : "");
    fprintf(f, "\",\"directory\":\"");
    loogal_json_escape(f, directory ? directory : "");
    fprintf(f, "\"}\n");

    fclose(f);
    loogal_log_event("results_begin", "last results started", target ? target : "");
    return LOOGAL_OK;
}

int loogal_results_append(int rank, const char *path, float score, float similarity, int hash_distance) {
    FILE *f = fopen(loogal_last_results_path(), "a");
    if (!f) {
        fprintf(stderr, "[loogal:results-error] cannot append result: %s\n", loogal_last_results_path());
        loogal_log_event("results_error", "cannot append result", loogal_last_results_path());
        return LOOGAL_ERR;
    }

    fprintf(f, "{\"type\":\"result\",\"rank\":%d,\"path\":\"", rank);
    loogal_json_escape(f, path ? path : "");
    fprintf(f, "\",\"score\":%.6f,\"similarity\":%.6f,\"hash_distance\":%d}\n",
            score,
            similarity,
            hash_distance);

    fclose(f);
    loogal_log_event("results_append", "result stored", path ? path : "");
    return LOOGAL_OK;
}

int loogal_results_end(void) {
    loogal_log_event("results_end", "last results completed", loogal_last_results_path());
    return LOOGAL_OK;
}
