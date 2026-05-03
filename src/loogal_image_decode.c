#include "../include/loogal.h"

#define STB_IMAGE_IMPLEMENTATION
#include "../third_party/stb/stb_image.h"

int loogal_image_decode(const char *path, LoogalImage *out) {
    if (!path || strlen(path) == 0 || !out) {
        loogal_log_event("image_decode_error", "missing image path or output pointer", path ? path : "");
        return LOOGAL_ERR;
    }

    memset(out, 0, sizeof(*out));

    if (!loogal_image_type_is_supported(path)) {
        loogal_log_event("image_decode_skip", "unsupported image type", path);
        return LOOGAL_ERR;
    }

    loogal_log_event("image_decode_start", "decoding image", path);

    int w = 0;
    int h = 0;
    int c = 0;

    unsigned char *pixels = stbi_load(path, &w, &h, &c, 4);

    if (!pixels) {
        fprintf(stderr, "[loogal:image-decode-error] failed to decode image: %s\n", path);
        fprintf(stderr, "[loogal:image-decode-error] reason: %s\n", stbi_failure_reason());
        loogal_log_event("image_decode_error", "failed to decode image", path);
        return LOOGAL_ERR;
    }

    out->width = w;
    out->height = h;
    out->channels = 4;
    out->pixels = pixels;

    loogal_log_event("image_decode_ok", "image decoded", path);
    return LOOGAL_OK;
}

void loogal_image_free(LoogalImage *img) {
    if (!img) return;

    if (img->pixels) {
        stbi_image_free(img->pixels);
        img->pixels = NULL;
    }

    img->width = 0;
    img->height = 0;
    img->channels = 0;
}

int loogal_image_probe(LoogalContext *ctx, const char *path) {
    if (!path || strlen(path) == 0) {
        fprintf(stderr, "[loogal:error] probe requires an image path\n");
        loogal_log_event("image_probe_error", "missing image path", "probe");
        return LOOGAL_ERR;
    }

    LoogalImage img;
    int rc = loogal_image_decode(path, &img);

    if (rc != LOOGAL_OK) {
        loogal_log_event("image_probe_error", "probe failed", path);
        return LOOGAL_ERR;
    }

    if (ctx && ctx->json) {
        printf("{\"tool\":\"loogal\",\"command\":\"probe\",\"path\":\"%s\",\"width\":%d,\"height\":%d,\"channels\":%d,\"status\":\"ok\"}\n",
               path,
               img.width,
               img.height,
               img.channels);
    } else {
        printf("Loogal image probe:\n");
        printf("  path:     %s\n", path);
        printf("  width:    %d\n", img.width);
        printf("  height:   %d\n", img.height);
        printf("  channels: %d\n", img.channels);
        printf("  status:   ok\n");
    }

    loogal_image_free(&img);
    loogal_log_event("image_probe_ok", "probe completed", path);
    return LOOGAL_OK;
}
