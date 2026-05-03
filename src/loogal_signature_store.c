#include "../include/loogal.h"

const char *loogal_signature_lnv1_dir(void) {
    static char path[4096];
    snprintf(path, sizeof(path), "%s/signatures/lnv1/by_id", loogal_data_dir());
    return path;
}

static unsigned long loogal_signature_path_id(const char *s) {
    unsigned long hash = 1469598103934665603UL;

    if (!s) return hash;

    while (*s) {
        hash ^= (unsigned char)(*s);
        hash *= 1099511628211UL;
        s++;
    }

    return hash;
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

int loogal_signature_store_lnv1(const char *path, const LoogalLNV1 *sig) {
    if (!path || !sig) {
        loogal_log_event("signature_store_error", "missing path or signature", path ? path : "");
        return LOOGAL_ERR;
    }

    if (loogal_ensure_dir(loogal_signature_lnv1_dir()) != LOOGAL_OK) {
        loogal_log_event("signature_store_error", "cannot ensure lnv1 signature directory", loogal_signature_lnv1_dir());
        return LOOGAL_ERR;
    }

    unsigned long id = loogal_signature_path_id(path);

    char out_path[4096];
    int needed = snprintf(out_path, sizeof(out_path), "%s/%lx.json", loogal_signature_lnv1_dir(), id);

    if (needed < 0 || needed >= (int)sizeof(out_path)) {
        fprintf(stderr, "[loogal:signature-error] signature path too long for id: %lx\n", id);
        loogal_log_event("signature_store_error", "signature output path too long", path);
        return LOOGAL_ERR;
    }

    FILE *f = fopen(out_path, "w");
    if (!f) {
        fprintf(stderr, "[loogal:signature-error] cannot write signature: %s\n", out_path);
        loogal_log_event("signature_store_error", "cannot write signature file", out_path);
        return LOOGAL_ERR;
    }

    long ts = (long)time(NULL);

    fprintf(f, "{\"id\":\"%lx\",\"ts\":%ld,\"tool\":\"loogal\",\"kind\":\"lnv1\",\"path\":\"", id, ts);
    loogal_json_escape(f, path);
    fprintf(f, "\",\"version\":%d,\"width\":%d,\"height\":%d,\"aspect_ratio\":%.6f,\"avg_r\":%.3f,\"avg_g\":%.3f,\"avg_b\":%.3f,\"brightness\":%.3f,\"contrast\":%.3f,\"ahash64\":\"%016llx\",\"status\":\"ok\"}\n",
            sig->version,
            sig->width,
            sig->height,
            sig->aspect_ratio,
            sig->avg_r,
            sig->avg_g,
            sig->avg_b,
            sig->brightness,
            sig->contrast,
            (unsigned long long)sig->ahash64);

    fclose(f);

    loogal_log_event("signature_store_ok", "LNV-1 signature stored", out_path);
    return LOOGAL_OK;
}

int loogal_signature_store_image_path(const char *path) {
    if (!path || strlen(path) == 0) {
        loogal_log_event("signature_store_error", "missing image path", "signature_store_image_path");
        return LOOGAL_ERR;
    }

    LoogalImage img;
    if (loogal_image_decode(path, &img) != LOOGAL_OK) {
        loogal_log_event("signature_store_error", "image decode failed before signature store", path);
        return LOOGAL_ERR;
    }

    LoogalLNV1 sig;
    if (loogal_lnv1_from_image(&img, &sig) != LOOGAL_OK) {
        loogal_image_free(&img);
        loogal_log_event("signature_store_error", "LNV-1 creation failed before signature store", path);
        return LOOGAL_ERR;
    }

    int rc = loogal_signature_store_lnv1(path, &sig);

    loogal_image_free(&img);

    if (rc == LOOGAL_OK) {
        loogal_log_event("signature_store_image_ok", "image signature stored", path);
    }

    return rc;
}
