#ifndef LOOGAL_H
#define LOOGAL_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>
#include <dirent.h>

#define LOOGAL_VERSION "0.0.1"
#define LOOGAL_TOOL "loogal"

#define LOOGAL_OK 0
#define LOOGAL_ERR 1

typedef struct {
    bool json;
    bool verbose;
    bool silent;
    const char *command;
} LoogalContext;

int loogal_cli_run(int argc, char **argv);

int loogal_paths_where(LoogalContext *ctx);
int loogal_scan_directory(LoogalContext *ctx, const char *root);
int loogal_learn_directory(LoogalContext *ctx, const char *root);

bool loogal_image_type_is_supported(const char *path);
const char *loogal_image_type_label(const char *path);

int loogal_records_append_file(const char *path, const char *kind, long size, long mtime, bool is_image);
const char *loogal_records_path(void);
const char *loogal_records_dir(void);

const char *loogal_places_path(void);
const char *loogal_places_dir(void);
int loogal_places_remember(LoogalContext *ctx, const char *path);
int loogal_places_list(LoogalContext *ctx);

int loogal_logs_init(void);
int loogal_log_event(const char *type, const char *summary, const char *detail);
int loogal_ensure_dir(const char *path);

const char *loogal_config_dir(void);
const char *loogal_data_dir(void);
const char *loogal_log_dir(void);

#endif
