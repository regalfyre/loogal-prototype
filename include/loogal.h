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
#include <stdint.h>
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

typedef struct LoogalImage {
    int width;
    int height;
    int channels;
    unsigned char *pixels;
} LoogalImage;

typedef struct LoogalLNV1 {
    int version;
    int width;
    int height;
    float aspect_ratio;
    float avg_r;
    float avg_g;
    float avg_b;
    float brightness;
    float contrast;
    uint64_t ahash64;
} LoogalLNV1;

typedef struct LoogalLNV1Distance {
    float color_distance;
    float brightness_distance;
    float contrast_distance;
    float aspect_distance;
    int hash_distance;
    float total_score;
} LoogalLNV1Distance;

int loogal_cli_run(int argc, char **argv);

int loogal_paths_where(LoogalContext *ctx);
int loogal_scan_directory(LoogalContext *ctx, const char *root);
int loogal_learn_directory(LoogalContext *ctx, const char *root);

bool loogal_image_type_is_supported(const char *path);
const char *loogal_image_type_label(const char *path);

int loogal_image_decode(const char *path, LoogalImage *out);
void loogal_image_free(LoogalImage *img);
int loogal_image_probe(LoogalContext *ctx, const char *path);

int loogal_lnv1_from_image(const LoogalImage *img, LoogalLNV1 *out);
int loogal_lnv1_probe(LoogalContext *ctx, const char *path);

const char *loogal_signature_lnv1_dir(void);
int loogal_signature_store_lnv1(const char *path, const LoogalLNV1 *sig);
int loogal_signature_store_image_path(const char *path);

int loogal_lnv1_distance(const LoogalLNV1 *a, const LoogalLNV1 *b, LoogalLNV1Distance *out);
int loogal_compare_images(LoogalContext *ctx, const char *path_a, const char *path_b);

int loogal_search_directory(LoogalContext *ctx, const char *target_image, const char *directory);

const char *loogal_last_results_path(void);
int loogal_results_begin(const char *target, const char *directory);
int loogal_results_append(int rank, const char *path, float score, float similarity, int hash_distance);
int loogal_results_end(void);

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
