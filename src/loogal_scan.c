#include "../include/loogal.h"

typedef struct {
    long files;
    long dirs;
    long images;
    long records;
    long signatures;
    long skipped_signatures;
    long errors;
} LoogalScanStats;

static void loogal_scan_walk(const char *root, LoogalScanStats *stats) {
    DIR *dir = opendir(root);

    if (!dir) {
        stats->errors++;
        loogal_log_event("scan_error", "cannot open directory", root);
        return;
    }

    loogal_log_event("scan_enter", "entered directory", root);

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        char path[4096];
        snprintf(path, sizeof(path), "%s/%s", root, entry->d_name);

        struct stat st;
        if (stat(path, &st) != 0) {
            stats->errors++;
            loogal_log_event("scan_error", "cannot stat path", path);
            continue;
        }

        if (S_ISDIR(st.st_mode)) {
            stats->dirs++;
            loogal_log_event("scan_dir", "directory discovered", path);
            loogal_scan_walk(path, stats);
        } else if (S_ISREG(st.st_mode)) {
            stats->files++;

            bool is_image = loogal_image_type_is_supported(path);

            if (is_image) {
                stats->images++;
                loogal_log_event("scan_image", "image discovered", path);
            } else {
                loogal_log_event("scan_file", "file discovered", path);
            }

            if (loogal_records_append_file(path, is_image ? "image" : "file", (long)st.st_size, (long)st.st_mtime, is_image) == LOOGAL_OK) {
                stats->records++;
            } else {
                stats->errors++;
            }

            if (is_image) {
                if (loogal_signature_store_image_path(path) == LOOGAL_OK) {
                    stats->signatures++;
                } else {
                    stats->skipped_signatures++;
                    loogal_log_event("scan_signature_skip", "skipped image signature after decode/signature failure", path);
                }
            }
        }
    }

    closedir(dir);
    loogal_log_event("scan_leave", "left directory", root);
}

int loogal_scan_directory(LoogalContext *ctx, const char *root) {
    if (!root || strlen(root) == 0) {
        fprintf(stderr, "[loogal:error] scan requires a directory\n");
        loogal_log_event("scan_error", "missing directory argument", "scan");
        return LOOGAL_ERR;
    }

    struct stat st;
    if (stat(root, &st) != 0) {
        fprintf(stderr, "[loogal:error] cannot access directory: %s\n", root);
        loogal_log_event("scan_error", "directory does not exist or is inaccessible", root);
        return LOOGAL_ERR;
    }

    if (!S_ISDIR(st.st_mode)) {
        fprintf(stderr, "[loogal:error] not a directory: %s\n", root);
        loogal_log_event("scan_error", "path is not a directory", root);
        return LOOGAL_ERR;
    }

    LoogalScanStats stats = {0};

    loogal_log_event("scan_start", "scan started", root);
    loogal_scan_walk(root, &stats);
    loogal_log_event("scan_stop", "scan completed", root);

    if (!ctx || !ctx->silent) {
        if (ctx && ctx->json) {
            printf("{\"tool\":\"loogal\",\"command\":\"scan\",\"root\":\"%s\",\"files\":%ld,\"dirs\":%ld,\"images\":%ld,\"records\":%ld,\"errors\":%ld}\n",
                   root,
                   stats.files,
                   stats.dirs,
                   stats.images,
                   stats.records,
                   stats.errors);
        } else {
            printf("Loogal scan complete:\n");
            printf("  root:    %s\n", root);
            printf("  files:   %ld\n", stats.files);
            printf("  dirs:    %ld\n", stats.dirs);
            printf("  images:  %ld\n", stats.images);
            printf("  records:    %ld\n", stats.records);
            printf("  signatures:         %ld\n", stats.signatures);
            printf("  skipped_signatures: %ld\n", stats.skipped_signatures);
            printf("  errors:             %ld\n", stats.errors);
        }
    }

    return stats.errors == 0 ? LOOGAL_OK : LOOGAL_ERR;
}
