// bossdeath: the monsters that die with Andariel, Blood Raven (undead only) and Radament do so as far away as in 1.06b.
//
// 1.06b D2Game 0x6fd17c80, called at 0x6fd17e70, 0x6fd17c70 and 0x6fd17e80, and D2R 0x5a8750 are the same routine with the same
// radius of 35, times and conditions. 1.06b's filter keeps dx*dx + dy*dy <= 3 * r * r (D2Common 0x6fdd498e), 60.6 subtiles;
// D2R's keeps <= r * r (0x3b2b98), so 61 there is 1.06b's 35. Both look only in the boss's room and the rooms next to it.
// Izual's 105 stays: it already covers all but the far corners of those rooms.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // lea r8d,[r9+n], r9d is the shortest time: 1, 25 and 40 frames
    {0x5a80da, "Andariel", 4, {0x45, 0x8d, 0x41, 0x22}, {0x45, 0x8d, 0x41, 0x3c}},
    {0x5a810a, "Blood Raven", 4, {0x45, 0x8d, 0x41, 0x0a}, {0x45, 0x8d, 0x41, 0x24}},
    {0x5a8685, "Radament", 4, {0x45, 0x8d, 0x41, 0xfb}, {0x45, 0x8d, 0x41, 0x15}},
};

}  // namespace

void InstallBossDeath(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: monsters up to 61 subtiles away die with Andariel, Blood Raven and Radament");
    }
}
