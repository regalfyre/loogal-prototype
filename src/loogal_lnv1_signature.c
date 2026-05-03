#include "../include/loogal.h"

static float loogal_luma(unsigned char r, unsigned char g, unsigned char b) {
    return (0.299f * (float)r) + (0.587f * (float)g) + (0.114f * (float)b);
}

int loogal_lnv1_from_image(const LoogalImage *img, LoogalLNV1 *out) {
    if (!img || !out || !img->pixels || img->width <= 0 || img->height <= 0 || img->channels < 4) {
        loogal_log_event("lnv1_error", "invalid image for signature", "missing pixels or bad dimensions");
        return LOOGAL_ERR;
    }

    memset(out, 0, sizeof(*out));

    out->version = 1;
    out->width = img->width;
    out->height = img->height;
    out->aspect_ratio = img->height != 0 ? ((float)img->width / (float)img->height) : 0.0f;

    long pixel_count = (long)img->width * (long)img->height;

    double sum_r = 0.0;
    double sum_g = 0.0;
    double sum_b = 0.0;
    double sum_luma = 0.0;
    double sum_luma_sq = 0.0;

    for (long i = 0; i < pixel_count; i++) {
        long idx = i * 4;

        unsigned char r = img->pixels[idx + 0];
        unsigned char g = img->pixels[idx + 1];
        unsigned char b = img->pixels[idx + 2];

        float y = loogal_luma(r, g, b);

        sum_r += r;
        sum_g += g;
        sum_b += b;
        sum_luma += y;
        sum_luma_sq += ((double)y * (double)y);
    }

    double inv = pixel_count > 0 ? (1.0 / (double)pixel_count) : 0.0;
    double mean_luma = sum_luma * inv;
    double variance = (sum_luma_sq * inv) - (mean_luma * mean_luma);

    if (variance < 0.0) {
        variance = 0.0;
    }

    out->avg_r = (float)(sum_r * inv);
    out->avg_g = (float)(sum_g * inv);
    out->avg_b = (float)(sum_b * inv);
    out->brightness = (float)mean_luma;
    out->contrast = (float)variance;

    /*
      V0 aHash:
      sample an 8x8 grid, compute average luminance, set bit if cell >= grid average.
    */
    float cells[64];
    double cell_sum = 0.0;

    for (int gy = 0; gy < 8; gy++) {
        for (int gx = 0; gx < 8; gx++) {
            int x0 = (gx * img->width) / 8;
            int x1 = ((gx + 1) * img->width) / 8;
            int y0 = (gy * img->height) / 8;
            int y1 = ((gy + 1) * img->height) / 8;

            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            if (x1 > img->width) x1 = img->width;
            if (y1 > img->height) y1 = img->height;

            double local_sum = 0.0;
            long local_count = 0;

            for (int y = y0; y < y1; y++) {
                for (int x = x0; x < x1; x++) {
                    long idx = (((long)y * img->width) + x) * 4;

                    unsigned char r = img->pixels[idx + 0];
                    unsigned char g = img->pixels[idx + 1];
                    unsigned char b = img->pixels[idx + 2];

                    local_sum += loogal_luma(r, g, b);
                    local_count++;
                }
            }

            float cell = local_count > 0 ? (float)(local_sum / (double)local_count) : 0.0f;
            int ci = (gy * 8) + gx;
            cells[ci] = cell;
            cell_sum += cell;
        }
    }

    float cell_avg = (float)(cell_sum / 64.0);
    uint64_t hash = 0;

    for (int i = 0; i < 64; i++) {
        if (cells[i] >= cell_avg) {
            hash |= ((uint64_t)1 << i);
        }
    }

    out->ahash64 = hash;

    loogal_log_event("lnv1_ok", "LNV-1 signature created", "image vector ready");
    return LOOGAL_OK;
}

int loogal_lnv1_probe(LoogalContext *ctx, const char *path) {
    if (!path || strlen(path) == 0) {
        fprintf(stderr, "[loogal:error] lnv1 requires an image path\n");
        loogal_log_event("lnv1_error", "missing image path", "lnv1");
        return LOOGAL_ERR;
    }

    LoogalImage img;
    if (loogal_image_decode(path, &img) != LOOGAL_OK) {
        loogal_log_event("lnv1_error", "decode failed before signature", path);
        return LOOGAL_ERR;
    }

    LoogalLNV1 sig;
    if (loogal_lnv1_from_image(&img, &sig) != LOOGAL_OK) {
        loogal_image_free(&img);
        loogal_log_event("lnv1_error", "signature failed", path);
        return LOOGAL_ERR;
    }

    if (ctx && ctx->json) {
        printf("{\"tool\":\"loogal\",\"command\":\"lnv1\",\"path\":\"%s\",\"version\":%d,\"width\":%d,\"height\":%d,\"aspect_ratio\":%.6f,\"avg_r\":%.3f,\"avg_g\":%.3f,\"avg_b\":%.3f,\"brightness\":%.3f,\"contrast\":%.3f,\"ahash64\":\"%016llx\",\"status\":\"ok\"}\n",
               path,
               sig.version,
               sig.width,
               sig.height,
               sig.aspect_ratio,
               sig.avg_r,
               sig.avg_g,
               sig.avg_b,
               sig.brightness,
               sig.contrast,
               (unsigned long long)sig.ahash64);
    } else {
        printf("Loogal LNV-1 signature:\n");
        printf("  path:         %s\n", path);
        printf("  version:      %d\n", sig.version);
        printf("  size:         %dx%d\n", sig.width, sig.height);
        printf("  aspect:       %.6f\n", sig.aspect_ratio);
        printf("  avg_rgb:      %.3f, %.3f, %.3f\n", sig.avg_r, sig.avg_g, sig.avg_b);
        printf("  brightness:   %.3f\n", sig.brightness);
        printf("  contrast:     %.3f\n", sig.contrast);
        printf("  ahash64:      %016llx\n", (unsigned long long)sig.ahash64);
        printf("  status:       ok\n");
    }

    loogal_image_free(&img);
    loogal_log_event("lnv1_probe_ok", "LNV-1 probe completed", path);
    return LOOGAL_OK;
}
