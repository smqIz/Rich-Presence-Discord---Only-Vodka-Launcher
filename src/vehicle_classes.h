#pragma once

/* GTA vehicle class IDs. An unknown class must never be guessed. */
static const char *presence_vehicle_class_mode(int vehicle_class) {
    switch (vehicle_class) {
    case 8: return "motorcycle";
    case 13: return "bicycle";
    case 14: return "boat";
    case 15: return "helicopter";
    case 16: return "plane";
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
    case 9: case 10: case 11: case 12: case 17: case 18: case 19:
    case 20: case 22: return "driving";
    default: return 0;
    }
}
