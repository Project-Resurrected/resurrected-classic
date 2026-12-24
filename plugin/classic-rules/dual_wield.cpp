// dualwield: two melee weapons swing at the swinging hand's own rate plus 10, as in 1.06b.
//
// 1.06b D2Common 0x6fdd6aa0: a Barbarian's rate counts only the weapon that swings (the other hand's stat list is off), and
// when both hands hold a melee weapon (item type 45) it adds 10.
// D2R 0x350b40 has the swinging hand's rate in r15d (0x34bf60 leaves only that weapon on), then replaces it with the average
// of both hands' rates. Hook site from Resurrected 09, whose 1.09d rule is another one.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // mov eax,[rbp-0x30] / add eax,[rbp-0x2c] / cdq / sub eax,edx / sar eax,1 / mov r15d,eax -> add r15d,10 / nop
    {0x3513ff, "average of both hands", 14, {0x8b, 0x45, 0xd0, 0x03, 0x45, 0xd4, 0x99, 0x2b, 0xc2, 0xd1, 0xf8, 0x44, 0x8b, 0xf8},
     {0x41, 0x83, 0xc7, 0x0a, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90}},
};

}  // namespace

void InstallDualWield(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: two melee weapons swing at the swinging weapon's rate + 10");
    }
}
