#include "vehicle_identities.h"
#include <cassert>
#include <cstring>

int main() {
    uint64_t previous = 0;
    for (const auto &entry : vehicle_identities) {
        assert(entry.key > previous);
        assert(vehicle_identity(entry.key) == &entry);
        assert(!strchr(entry.name, '"') && !strchr(entry.name, '\\'));
        previous = entry.key;
    }
    assert(!vehicle_identity(0));
    auto plane = vehicle_identity(0xA10BB1F7EDA7D841ull);
    assert(plane && !strcmp(plane->mode, "plane") && !strcmp(plane->name, "Streamer 216-C"));
    return 0;
}
