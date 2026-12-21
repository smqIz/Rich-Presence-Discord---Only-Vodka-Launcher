#include "vehicle_identities.h"
#include <cassert>
#include <cstring>

int main() {
    uint64_t previous = 0;
    size_t names = 0;
    for (const auto &entry : vehicle_identities) {
        assert(entry.key > previous);
        assert(vehicle_identity(entry.key) == &entry);
        assert(entry.mode != nullptr);
        if (entry.name) { assert(entry.name[0]); ++names; }
        previous = entry.key;
    }
    assert(!vehicle_identity(0));
    assert(names == 327);
    auto plane = vehicle_identity(0xA10BB1F7EDA7D841ull);
    assert(plane && !strcmp(plane->mode, "plane"));
    return 0;
}

