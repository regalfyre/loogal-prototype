#include "../include/loogal.h"

#define LOOGAL_SEARCH_MAX_RESULTS 10
#define LOOGAL_SEARCH_MAX_LINE 8192

typedef struct {
    char path[4096];
    float score;
    float similarity;
    int hash_distance;
} LoogalSearchResult;

static bool loogal_json_get_string(const char *line, const char *key, char *out, size_t out_size) {
    if (!line || !key || !out || out_size == 0) return false;

    char pattern[128];
    snprintf(pattern, sizeof(pattern), "\"%s\":\"", key);

    const char *start = strstr(line, pattern);
    if (!start) return false;

    start += strlen(pattern);
    const char *end = strchr(start, '"');
    if (!end) return false;

    size_t len = (size_t)(end - start);
    if (len >= out_size) len = out_size - 1;

    memcpy(out, start, len);
    out[len] = '\0';
    return true;
}

static bool loogal_json_get_float(const char *line, const char *key, float *out) {
    if (!line || !key || !out) return false;

    char pattern[128];
    snprintf(pattern, sizeof(pattern), "\"%s\":", key);

    const char *start = strstr(line, pattern);
    if (!start) return false;

    start += strlen(pattern);
    *out = (float)atof(start);
    return true;
}

static bool loogal_json_get_int(const char *line, const char *key, int *out) {
    if (!line || !key || !out) return false;

    char pattern[128];
    snprintf(pattern, sizeof(pattern), "\"%s\":", key);

    const char *start = strstr(line, pattern);
    if (!start) return false;

    start += strlen(pattern);
    *out = atoi(start);
    return true;
}

static bool loogal_json_get_u64_hex(const char *line, const char *key, uint64_t *out) {
    if (!line || !key || !out) return false;

    char buf[64];
    if (!loogal_json_get_string(line, key, buf, sizeof(buf))) return false;

    *out = (uint64_t)strtoull(buf, NULL, 16);
    return true;
}

static bool loogal_lnv1_from_json_line(const char *line, LoogalLNV1 *sig, char *path_out, size_t path_out_size) {
    if (!line || !sig) return false;

    memset(sig, 0, sizeof(*sig));

    if (!loogal_json_get_string(line, "path", path_out, path_out_size)) return false;
    if (!loogal_json_get_int(line, "version", &sig->version)) return false;
    if (!loogal_json_get_int(line, "width", &sig->width)) return false;
    if (!loogal_json_get_int(line, "height", &sig->height)) return false;
    if (!loogal_json_get_float(line, "aspect_ratio", &sig->aspect_ratio)) return false;
    if (!loogal_json_get_float(line, "avg_r", &sig->avg_r)) return false;
    if (!loogal_json_get_float(line, "avg_g", &sig->avg_g)) return false;
    if (!loogal_json_get_float(line, "avg_b", &sig->avg_b)) return false;
    if (!loogal_json_get_float(line, "brightness", &sig->brightness)) return false;
    if (!loogal_json_get_float(line, "contrast", &sig->contrast)) return false;
    if (!loogal_json_get_u64_hex(line, "ahash64", &sig->ahash64)) return false;

    return true;
}

static void loogal_search_insert_result(LoogalSearchResult *results, int *count, const char *path, LoogalLNV1Distance *dist) {
    if (!results || !count || !path || !dist) return;

    float similarity = 1.0f - dist->total_score;
    if (similarity < 0.0f) similarity = 0.0f;
    if (similarity > 1.0f) similarity = 1.0f;

    int pos = *count;

    if (*count < LOOGAL_SEARCH_MAX_RESULTS) {
        (*count)++;
    } else if (dist->total_score >= results[*count - 1].score) {
        return;
    } else {
        pos = *count - 1;
    }

    while (pos > 0 && results[pos - 1].score > dist->total_score) {
        results[pos] = results[pos - 1];
        pos--;
    }

    snprintf(results[pos].path, sizeof(results[pos].path), "%s", path);
    results[pos].score = dist->total_score;
    results[pos].similarity = similarity;
    results[pos].hash_distance = dist->hash_distance;
}

static int loogal_target_signature(const char *path, LoogalLNV1 *out) {
    LoogalImage img;

    if (loogal_image_decode(path, &img) != LOOGAL_OK) {
        loogal_log_event("search_error", "failed to decode target image", path);
        return LOOGAL_ERR;
    }

    int rc = loogal_lnv1_from_image(&img, out);
    loogal_image_free(&img);

    if (rc != LOOGAL_OK) {
        loogal_log_event("search_error", "failed to create target signature", path);
        return LOOGAL_ERR;
    }

    return LOOGAL_OK;
}

int loogal_search_directory(LoogalContext *ctx, const char *target_image, const char *directory) {
    if (!target_image || !directory) {
        fprintf(stderr, "[loogal:error] search requires target image and directory\n");
        loogal_log_event("search_error", "missing search arguments", "search");
        return LOOGAL_ERR;
    }

    loogal_log_event("search_start", "search started", target_image);

    /*
      Fast V0 rule:
      Search should use existing signature memory first.
      Only learn the directory if no stored signatures exist for that root.
    */
    bool has_existing_signatures = false;

    DIR *pre_dir = opendir(loogal_signature_lnv1_dir());
    if (pre_dir) {
        struct dirent *pre_entry;

        while ((pre_entry = readdir(pre_dir)) != NULL) {
            if (pre_entry->d_name[0] == '.') {
                continue;
            }

            char pre_sig_path[4096];
            int pre_needed = snprintf(pre_sig_path, sizeof(pre_sig_path), "%s/%s", loogal_signature_lnv1_dir(), pre_entry->d_name);

            if (pre_needed < 0 || pre_needed >= (int)sizeof(pre_sig_path)) {
                continue;
            }

            FILE *pre_f = fopen(pre_sig_path, "r");
            if (!pre_f) {
                continue;
            }

            char pre_line[LOOGAL_SEARCH_MAX_LINE];
            if (fgets(pre_line, sizeof(pre_line), pre_f)) {
                char pre_candidate_path[4096];

                if (loogal_json_get_string(pre_line, "path", pre_candidate_path, sizeof(pre_candidate_path))) {
                    if (strncmp(pre_candidate_path, directory, strlen(directory)) == 0) {
                        has_existing_signatures = true;
                        fclose(pre_f);
                        break;
                    }
                }
            }

            fclose(pre_f);
        }

        closedir(pre_dir);
    }

    if (!has_existing_signatures) {
        loogal_log_event("search_learn_needed", "no signatures found for directory; learning first", directory);

        LoogalContext inner = {0};
        inner.json = false;
        inner.verbose = ctx ? ctx->verbose : false;
        inner.silent = true;
        inner.command = "search_inner_learn";

        if (loogal_learn_directory(&inner, directory) != LOOGAL_OK) {
            loogal_log_event("search_error", "learn failed before search", directory);
            return LOOGAL_ERR;
        }
    } else {
        loogal_log_event("search_fast_path", "using existing signatures", directory);
    }

    LoogalLNV1 target_sig;
    if (loogal_target_signature(target_image, &target_sig) != LOOGAL_OK) {
        loogal_log_event("search_error", "target signature failed", target_image);
        return LOOGAL_ERR;
    }

    DIR *dir = opendir(loogal_signature_lnv1_dir());
    if (!dir) {
        fprintf(stderr, "[loogal:error] cannot open signature directory: %s\n", loogal_signature_lnv1_dir());
        loogal_log_event("search_error", "cannot open signature directory", loogal_signature_lnv1_dir());
        return LOOGAL_ERR;
    }

    LoogalSearchResult results[LOOGAL_SEARCH_MAX_RESULTS];
    memset(results, 0, sizeof(results));

    int result_count = 0;
    long candidates = 0;
    long skipped = 0;

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.') {
            continue;
        }

        char sig_path[4096];
        int needed = snprintf(sig_path, sizeof(sig_path), "%s/%s", loogal_signature_lnv1_dir(), entry->d_name);

        if (needed < 0 || needed >= (int)sizeof(sig_path)) {
            skipped++;
            loogal_log_event("search_skip", "signature path too long", entry->d_name);
            continue;
        }

        FILE *f = fopen(sig_path, "r");
        if (!f) {
            skipped++;
            loogal_log_event("search_skip", "cannot open signature file", sig_path);
            continue;
        }

        char line[LOOGAL_SEARCH_MAX_LINE];
        if (!fgets(line, sizeof(line), f)) {
            fclose(f);
            skipped++;
            loogal_log_event("search_skip", "empty signature file", sig_path);
            continue;
        }

        fclose(f);

        LoogalLNV1 candidate_sig;
        char candidate_path[4096];

        if (!loogal_lnv1_from_json_line(line, &candidate_sig, candidate_path, sizeof(candidate_path))) {
            skipped++;
            loogal_log_event("search_skip", "cannot parse signature file", sig_path);
            continue;
        }

        /*
          V0 directory filter:
          only compare candidates whose stored path begins with requested directory.
        */
        if (strncmp(candidate_path, directory, strlen(directory)) != 0) {
            continue;
        }

        LoogalLNV1Distance dist;
        if (loogal_lnv1_distance(&target_sig, &candidate_sig, &dist) != LOOGAL_OK) {
            skipped++;
            loogal_log_event("search_skip", "distance failed for candidate", candidate_path);
            continue;
        }

        candidates++;
        loogal_search_insert_result(results, &result_count, candidate_path, &dist);
    }

    closedir(dir);

    if (ctx && ctx->json) {
        printf("{\"tool\":\"loogal\",\"command\":\"search\",\"target\":\"%s\",\"directory\":\"%s\",\"candidates\":%ld,\"returned\":%d,\"results\":[",
               target_image,
               directory,
               candidates,
               result_count);

        for (int i = 0; i < result_count; i++) {
            if (i > 0) printf(",");
            printf("{\"rank\":%d,\"path\":\"%s\",\"score\":%.6f,\"similarity\":%.6f,\"hash_distance\":%d}",
                   i + 1,
                   results[i].path,
                   results[i].score,
                   results[i].similarity,
                   results[i].hash_distance);
        }

        printf("],\"status\":\"ok\"}\n");
    } else {
        printf("Loogal search results:\n");
        printf("  target:     %s\n", target_image);
        printf("  directory:  %s\n", directory);
        printf("  candidates: %ld\n", candidates);
        printf("  returned:   %d\n\n", result_count);

        for (int i = 0; i < result_count; i++) {
            printf("  %d. %s\n", i + 1, results[i].path);
            printf("     score: %.6f  similarity: %.6f  hash: %d/64\n",
                   results[i].score,
                   results[i].similarity,
                   results[i].hash_distance);
        }
    }

    loogal_results_begin(target_image, directory);

    for (int i = 0; i < result_count; i++) {
        loogal_results_append(i + 1, results[i].path, results[i].score, results[i].similarity, results[i].hash_distance);
    }

    loogal_results_end();

    loogal_log_event("search_stop", "search completed", target_image);
    return LOOGAL_OK;
}
