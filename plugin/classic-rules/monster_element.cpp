// monelem: a monster with absolute stats (monstats noRatio) keeps its elemental damage.
//
// 1.06b's monster init, D2Game 0x6fcd3280, reads every number straight from monstats, so the table port sets noRatio.
// D2R's stat builder 0x3a26c0 then writes El1 to El3 min and max to +24h/+28h, the physical slots, while its ratio path
// and the reader 0x588d50 use +2ch/+30h: the elemental damage would be 0. Found by Resurrected 09.
// The level needs no patch: in a Classic game D2R 0x543d2d already takes it from monstats in every difficulty.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // mov [r9+24h],r8d -> +2ch (min) and mov [r9+28h],eax -> +30h (max)
    {0x3a3018, "El1 min", 4, {0x45, 0x89, 0x41, 0x24}, {0x45, 0x89, 0x41, 0x2c}},
    {0x3a3025, "El1 max", 4, {0x41, 0x89, 0x41, 0x28}, {0x41, 0x89, 0x41, 0x30}},
    {0x3a313c, "El2 min", 4, {0x45, 0x89, 0x41, 0x24}, {0x45, 0x89, 0x41, 0x2c}},
    {0x3a3149, "El2 max", 4, {0x41, 0x89, 0x41, 0x28}, {0x41, 0x89, 0x41, 0x30}},
    {0x3a3261, "El3 min", 4, {0x45, 0x89, 0x41, 0x24}, {0x45, 0x89, 0x41, 0x2c}},
    {0x3a326e, "El3 max", 4, {0x41, 0x89, 0x41, 0x28}, {0x41, 0x89, 0x41, 0x30}},
};

}  // namespace

void InstallMonsterElement(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: elemental damage kept with noRatio");
    }
}
