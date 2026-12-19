/* Coordinate lookup for community landmarks. Coordinates are game metres. */
#include <stdlib.h>
#include "landmarks.h"

static wchar_t position_file[MAX_PATH];
static int parse_coordinate(const wchar_t *text, double *value) {
    wchar_t *end;
    if (!text[0]) return 0;
    double v = wcstod(text, &end);
    if (end == text || *end || !(v >= -16384 && v <= 16384)) return 0;
    *value = v; return 1;
}
static const Landmark *nearest_landmark(double x, double y, double radius) {
    size_t count = sizeof landmarks / sizeof landmarks[0], lo = 0, hi = count;
    if (!(radius > 0 && radius <= 500)) return NULL;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (landmarks[mid].x < x - radius) lo = mid + 1;
        else hi = mid;
    }
    const Landmark *best = NULL;
    double best_distance = radius * radius;
    for (size_t i = lo; i < count && landmarks[i].x <= x + radius; ++i) {
        double dx = landmarks[i].x - x, dy = landmarks[i].y - y;
        double distance = dx * dx + dy * dy;
        if (distance <= best_distance && (!best || distance < best_distance)) {
            best = &landmarks[i]; best_distance = distance;
        }
    }
    return best;
}
static const Landmark *position_landmark(void) {
    wchar_t xs[64], ys[64];
    double x, y;
    WIN32_FILE_ATTRIBUTE_DATA attributes;
    FILETIME now;
    ULARGE_INTEGER current, modified;
    if (!GetFileAttributesExW(position_file, GetFileExInfoStandard, &attributes)) return NULL;
    GetSystemTimeAsFileTime(&now);
    current.LowPart = now.dwLowDateTime; current.HighPart = now.dwHighDateTime;
    modified.LowPart = attributes.ftLastWriteTime.dwLowDateTime;
    modified.HighPart = attributes.ftLastWriteTime.dwHighDateTime;
    if (current.QuadPart < modified.QuadPart ||
        current.QuadPart - modified.QuadPart > 300000000ULL) return NULL;
    GetPrivateProfileStringW(L"position", L"x", L"", xs, 64, position_file);
    GetPrivateProfileStringW(L"position", L"y", L"", ys, 64, position_file);
    if (!parse_coordinate(xs, &x) || !parse_coordinate(ys, &y)) return NULL;
    return nearest_landmark(x, y, 60);
}
