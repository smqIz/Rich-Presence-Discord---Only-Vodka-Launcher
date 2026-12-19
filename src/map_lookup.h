/* Coordinate lookup for community landmarks. Coordinates are game metres. */
#include <stdlib.h>
#include "landmarks.h"
#include "extra_landmarks.h"
#include "community_landmarks.h"
#include "expanded_landmarks.h"
#include "district_boundaries.h"
#include "street_segments.h"

/* Community road geometry is approximate. Return only nearby named roads. */
static const wchar_t *street_near_uncached(double x, double y, double radius) {
    if (!(x >= -16384 && x <= 16384 && y >= -16384 && y <= 16384 &&
          radius > 0 && radius <= 100)) return NULL;
    const wchar_t *best = NULL;
    double limit = radius * radius;
    for (size_t i = 0; i < sizeof street_segments / sizeof street_segments[0]; ++i) {
        const StreetSegment *s = &street_segments[i];
        if (x < (s->x1 < s->x2 ? s->x1 : s->x2) - radius ||
            x > (s->x1 > s->x2 ? s->x1 : s->x2) + radius ||
            y < (s->y1 < s->y2 ? s->y1 : s->y2) - radius ||
            y > (s->y1 > s->y2 ? s->y1 : s->y2) + radius) continue;
        double dx = s->x2 - s->x1, dy = s->y2 - s->y1;
        double length = dx * dx + dy * dy;
        double t = length ? ((x - s->x1) * dx + (y - s->y1) * dy) / length : 0;
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        double ex = x - (s->x1 + t * dx), ey = y - (s->y1 + t * dy);
        double distance = ex * ex + ey * ey;
        if (distance <= limit && (!best || distance < limit)) {
            best = s->name; limit = distance;
        }
    }
    return best;
}
/* Several views request the same coordinates on each UI tick. Keep exact
   coordinates so a nearby road boundary is never rounded away. */
static const wchar_t *street_near(double x, double y, double radius) {
    static int valid;
    static double last_x, last_y, last_radius;
    static const wchar_t *result;
    if (valid && x == last_x && y == last_y && radius == last_radius) return result;
    result = street_near_uncached(x, y, radius);
    last_x = x; last_y = y; last_radius = radius; valid = 1;
    return result;
}

/* The source outlines are approximate. Test only their land polygons so an
   offshore position is never assigned to the nearest district by distance. */
static int district_ring_contains(const DistrictRing *ring, double x, double y) {
    if (!(x >= ring->minx && x <= ring->maxx && y >= ring->miny && y <= ring->maxy) ||
        ring->count < 3) return 0;
    const DistrictPoint *p = district_points + ring->offset;
    int inside = 0;
    for (size_t i = 0, j = ring->count - 1; i < ring->count; j = i++) {
        double ax = p[j].x, ay = p[j].y, bx = p[i].x, by = p[i].y;
        double cross = (x - ax) * (by - ay) - (y - ay) * (bx - ax);
        if (cross > -0.000001 && cross < 0.000001 &&
            x >= (ax < bx ? ax : bx) && x <= (ax > bx ? ax : bx) &&
            y >= (ay < by ? ay : by) && y <= (ay > by ? ay : by)) return 1;
        if ((ay > y) != (by > y) && x < (bx - ax) * (y - ay) / (by - ay) + ax)
            inside = !inside;
    }
    return inside;
}
static const wchar_t *district_at(double x, double y) {
    for (size_t i = 0; i < sizeof district_rings / sizeof district_rings[0]; ++i)
        if (district_ring_contains(&district_rings[i], x, y)) return district_rings[i].name;
    return NULL;
}

static wchar_t position_file[MAX_PATH];
static int parse_coordinate(const wchar_t *text, double *value) {
    wchar_t *end;
    if (!text[0]) return 0;
    double v = wcstod(text, &end);
    if (end == text || *end || !(v >= -16384 && v <= 16384)) return 0;
    *value = v; return 1;
}
static const Landmark *nearest_in_landmarks(const Landmark *items, size_t count,
                                           double x, double y, double radius) {
    size_t lo = 0, hi = count;
    if (!(radius > 0 && radius <= 500)) return NULL;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (items[mid].x < x - radius) lo = mid + 1;
        else hi = mid;
    }
    const Landmark *best = NULL;
    double best_distance = radius * radius;
    for (size_t i = lo; i < count && items[i].x <= x + radius; ++i) {
        double dx = items[i].x - x, dy = items[i].y - y;
        double distance = dx * dx + dy * dy;
        if (distance <= best_distance && (!best || distance < best_distance)) {
            best = &items[i]; best_distance = distance;
        }
    }
    return best;
}
static const Landmark *nearest_area_landmark(double x, double y, double radius) {
    return nearest_in_landmarks(landmarks, sizeof landmarks / sizeof landmarks[0], x, y, radius);
}
static const Landmark *nearest_landmark(double x, double y, double radius) {
    const Landmark *a = nearest_area_landmark(x, y, radius);
    const Landmark *b = nearest_in_landmarks(extra_landmarks,
        sizeof extra_landmarks / sizeof extra_landmarks[0], x, y, radius);
    const Landmark *c = nearest_in_landmarks(community_landmarks,
        sizeof community_landmarks / sizeof community_landmarks[0], x, y, radius);
    const Landmark *d = nearest_in_landmarks(expanded_landmarks,
        sizeof expanded_landmarks / sizeof expanded_landmarks[0], x, y, radius);
    const Landmark *best = a;
    const Landmark *others[] = {b, c, d};
    for (size_t i = 0; i < sizeof others / sizeof others[0]; ++i) {
        const Landmark *p = others[i];
        if (!p) continue;
        if (!best) { best = p; continue; }
        double dx = p->x - x, dy = p->y - y;
        double bx = best->x - x, by = best->y - y;
        if (dx * dx + dy * dy < bx * bx + by * by) best = p;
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
