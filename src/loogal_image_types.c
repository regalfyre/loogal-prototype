#include "../include/loogal.h"

static int loogal_ascii_tolower(int c) {
    if (c >= 'A' && c <= 'Z') {
        return c + 32;
    }
    return c;
}

static bool loogal_ext_eq(const char *a, const char *b) {
    if (!a || !b) return false;

    while (*a && *b) {
        if (loogal_ascii_tolower((unsigned char)*a) != loogal_ascii_tolower((unsigned char)*b)) {
            return false;
        }
        a++;
        b++;
    }

    return *a == '\0' && *b == '\0';
}

static const char *loogal_file_ext(const char *path) {
    if (!path) return NULL;

    const char *dot = strrchr(path, '.');
    if (!dot || dot == path) return NULL;

    return dot + 1;
}

bool loogal_image_type_is_supported(const char *path) {
    const char *ext = loogal_file_ext(path);

    if (!ext) {
        loogal_log_event("image_type", "unsupported file without extension", path ? path : "");
        return false;
    }

    bool supported =
        loogal_ext_eq(ext, "png") ||
        loogal_ext_eq(ext, "jpg") ||
        loogal_ext_eq(ext, "jpeg") ||
        loogal_ext_eq(ext, "webp") ||
        loogal_ext_eq(ext, "bmp") ||
        loogal_ext_eq(ext, "gif");

    if (supported) {
        loogal_log_event("image_type", "supported image type", path);
    } else {
        loogal_log_event("image_type", "unsupported image type", path);
    }

    return supported;
}

const char *loogal_image_type_label(const char *path) {
    const char *ext = loogal_file_ext(path);

    if (!ext) return "unknown";

    if (loogal_ext_eq(ext, "png")) return "png";
    if (loogal_ext_eq(ext, "jpg")) return "jpeg";
    if (loogal_ext_eq(ext, "jpeg")) return "jpeg";
    if (loogal_ext_eq(ext, "webp")) return "webp";
    if (loogal_ext_eq(ext, "bmp")) return "bmp";
    if (loogal_ext_eq(ext, "gif")) return "gif";

    return "unknown";
}
