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
    assert(names == 325);
    assert(!strcmp(vehicle_identity(0x8EA8FC103C513F9Aull)->mode, "kick_scooter"));
    assert(!strcmp(vehicle_identity(0x3CBD42C50F146E14ull)->mode, "mobility_scooter"));
    assert(!strcmp(vehicle_identity(0x22E9AE3CD4DC5EFFull)->mode, "jetski"));
    assert(!strcmp(vehicle_identity(0xA2D98D0BFF75BABBull)->mode, "truck"));
    auto plane = vehicle_identity(0xA10BB1F7EDA7D841ull);
    assert(plane && !strcmp(plane->mode, "plane"));
    return 0;
}

