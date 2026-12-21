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
    static const struct { uint64_t key; const char *mode; } refined[] = {
        {0xEEBAE6AD3830E800ull, "bus"}, // airbus
        {0x10880FEC5B245C35ull, "airboat"}, // airgator
        {0x3B0670BEA7102573ull, "ambulance"}, // ambulance
        {0x4987C27AFC041E6Dull, "ambulance"}, // ambulance2
        {0x3E44C05A19E2EBBDull, "armored"}, // apc
        {0x56A1339AB42CC155ull, "jetski"}, // azure
        {0xB1AABBE379E6C06Bull, "truck"}, // benson
        {0xDDEF8843112B2F92ull, "truck"}, // biff
        {0xEFBDE46D13A6E565ull, "truck"}, // boxville
        {0xDB4399E43A1C19DEull, "construction"}, // bulldozer
        {0x684A6B97B6B0AC27ull, "bus"}, // bus2
        {0x04183F18C5BB63B7ull, "bus"}, // bus2_dmg
        {0x8B94586263CA99C1ull, "bus"}, // bus2_frag
        {0x7859CDC26928CE2Dull, "golfcart"}, // caddy
        {0xB961DE72C18EDF77ull, "golfcart"}, // caddy2
        {0x49BCB0CD2D5CEE43ull, "bus"}, // coach
        {0xF93024C990FA5BEEull, "construction"}, // crane
        {0xC5D7B9CD1CA9D5DEull, "construction"}, // digger
        {0x14A504B2366C4081ull, "truck"}, // dump
        {0x8EA8FC103C513F9Aull, "kick_scooter"}, // eboost
        {0x9F174535F0776A5Bull, "firetruck"}, // firetruk2
        {0x1E24E10BAA8F013Aull, "construction"}, // forklift
        {0xB59FFDA014CF5C1Aull, "golfcart"}, // golfcarthotrod
        {0xA2D98D0BFF75BABBull, "truck"}, // hauler
        {0x3B2B126772B99471ull, "float"}, // inflatableflamingo
        {0xB65A13C589DAA389ull, "float"}, // inflatabletowring
        {0x590417B30B283C70ull, "kayak"}, // kayak
        {0x3CBD42C50F146E14ull, "mobility_scooter"}, // mobilityscooter
        {0x2E5F37F8732E594Full, "truck"}, // mule
        {0xA4E829B7E368EF47ull, "motor_scooter"}, // nimbe
        {0xD9DFB2A33DCC6CD0ull, "truck"}, // packer
        {0xEFA16C1FC306C197ull, "truck"}, // phantom3
        {0x5CC62112F58B4E42ull, "motor_scooter"}, // ragno
        {0x8FDCF2BD589C7CA0ull, "bus"}, // rentalbus
        {0x833F7939ECB6A4E3ull, "armored"}, // rhino
        {0xA8E5B3B75595F855ull, "truck"}, // rubble
        {0x22E9AE3CD4DC5EFFull, "jetski"}, // seashark
        {0x5C11A6E01395A464ull, "jetski"}, // sedna
        {0xBD6121AD56729DC4ull, "truck"}, // stockade
        {0xE335F1738A073FEBull, "construction"}, // telehandler
        {0x81641535832FBD74ull, "truck"}, // tiptruck
        {0x3F0D910B190DB6FCull, "truck"}, // towtruck
        {0x384976E3228FB145ull, "tractor"}, // tractor2
        {0x37BBC46694970469ull, "truck"}, // wastelander
        {0x7F6580222551992Eull, "wheelchair"}, // wheelchair
    };
    for (const auto &expected : refined) {
        const auto *identity = vehicle_identity(expected.key);
        assert(identity && !strcmp(identity->mode, expected.mode));
    }
    auto plane = vehicle_identity(0xA10BB1F7EDA7D841ull);
    assert(plane && !strcmp(plane->mode, "plane"));
    return 0;
}

