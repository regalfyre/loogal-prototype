#include "../include/loogal.h"

static float loogal_absf(float x) {
    return x < 0.0f ? -x : x;
}

static int loogal_popcount64(uint64_t x) {
    int count = 0;

    while (x) {
        count += (int)(x & 1ULL);
        x >>= 1;
    }

    return count;
}

static float loogal_sqrt_approx(float x) {
    if (x <= 0.0f) return 0.0f;

    float guess = x > 1.0f ? x : 1.0f;

    for (int i = 0; i < 12; i++) {
        guess = 0.5f * (guess + (x / guess));
    }

    return guess;
}

int loogal_lnv1_distance(const LoogalLNV1 *a, const LoogalLNV1 *b, LoogalLNV1Distance *out) {
    if (!a || !b || !out) {
        loogal_log_event("distance_error", "missing signature input", "lnv1 distance");
        return LOOGAL_ERR;
    }

    memset(out, 0, sizeof(*out));

    float dr = a->avg_r - b->avg_r;
    float dg = a->avg_g - b->avg_g;
    float db = a->avg_b - b->avg_b;

    out->color_distance = loogal_sqrt_approx((dr * dr) + (dg * dg) + (db * db)) / 441.67295f;
    out->brightness_distance = loogal_absf(a->brightness - b->brightness) / 255.0f;
    out->contrast_distance = loogal_absf(a->contrast - b->contrast) / 65025.0f;
    out->aspect_distance = loogal_absf(a->aspect_ratio - b->aspect_ratio);

    if (out->aspect_distance > 1.0f) {
        out->aspect_distance = 1.0f;
    }

    out->hash_distance = loogal_popcount64(a->ahash64 ^ b->ahash64);

    float hash_norm = (float)out->hash_distance / 64.0f;

    /*
      V0 weighted distance:
      Lower score = more similar.
      This is intentionally simple and explainable.
    */
    out->total_score =
        (0.35f * hash_norm) +
        (0.25f * out->color_distance) +
        (0.15f * out->brightness_distance) +
        (0.15f * out->contrast_distance) +
        (0.10f * out->aspect_distance);

    loogal_log_event("distance_ok", "LNV-1 distance computed", "signature comparison complete");
    return LOOGAL_OK;
}

static int loogal_signature_from_path(const char *path, LoogalLNV1 *sig) {
    LoogalImage img;

    if (loogal_image_decode(path, &img) != LOOGAL_OK) {
        loogal_log_event("distance_error", "decode failed during compare", path);
        return LOOGAL_ERR;
    }

    int rc = loogal_lnv1_from_image(&img, sig);
    loogal_image_free(&img);

    if (rc != LOOGAL_OK) {
        loogal_log_event("distance_error", "signature creation failed during compare", path);
        return LOOGAL_ERR;
    }

    return LOOGAL_OK;
}

int loogal_compare_images(LoogalContext *ctx, const char *path_a, const char *path_b) {
    if (!path_a || !path_b) {
        fprintf(stderr, "[loogal:error] compare requires two image paths\n");
        loogal_log_event("compare_error", "missing image path", "compare");
        return LOOGAL_ERR;
    }

    loogal_log_event("compare_start", "compare started", path_a);

    LoogalLNV1 a;
    LoogalLNV1 b;

    if (loogal_signature_from_path(path_a, &a) != LOOGAL_OK) {
        loogal_log_event("compare_error", "failed to build first signature", path_a);
        return LOOGAL_ERR;
    }

    if (loogal_signature_from_path(path_b, &b) != LOOGAL_OK) {
        loogal_log_event("compare_error", "failed to build second signature", path_b);
        return LOOGAL_ERR;
    }

    LoogalLNV1Distance d;

    if (loogal_lnv1_distance(&a, &b, &d) != LOOGAL_OK) {
        loogal_log_event("compare_error", "distance calculation failed", "compare");
        return LOOGAL_ERR;
    }

    float similarity = 1.0f - d.total_score;

    if (similarity < 0.0f) similarity = 0.0f;
    if (similarity > 1.0f) similarity = 1.0f;

    if (ctx && ctx->json) {
        printf("{\"tool\":\"loogal\",\"command\":\"compare\",\"a\":\"%s\",\"b\":\"%s\",\"score\":%.6f,\"similarity\":%.6f,\"hash_distance\":%d,\"color_distance\":%.6f,\"brightness_distance\":%.6f,\"contrast_distance\":%.6f,\"aspect_distance\":%.6f,\"status\":\"ok\"}\n",
               path_a,
               path_b,
               d.total_score,
               similarity,
               d.hash_distance,
               d.color_distance,
               d.brightness_distance,
               d.contrast_distance,
               d.aspect_distance);
    } else {
        printf("Loogal LNV-1 comparison:\n");
        printf("  a:                   %s\n", path_a);
        printf("  b:                   %s\n", path_b);
        printf("  score:               %.6f\n", d.total_score);
        printf("  similarity:          %.6f\n", similarity);
        printf("  hash_distance:       %d / 64\n", d.hash_distance);
        printf("  color_distance:      %.6f\n", d.color_distance);
        printf("  brightness_distance: %.6f\n", d.brightness_distance);
        printf("  contrast_distance:   %.6f\n", d.contrast_distance);
        printf("  aspect_distance:     %.6f\n", d.aspect_distance);
        printf("  status:              ok\n");
    }

    loogal_log_event("compare_stop", "compare completed", path_b);
    return LOOGAL_OK;
}
