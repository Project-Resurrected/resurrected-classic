// fireburst: the explosion of a dead fire enchanted monster follows its life in Normal, in every difficulty.
//
// 1.06b D2Game 0x6fcdc0e0 reads the first of the three life cells (record +0x180) whatever the difficulty: half of it as
// physical and half as fire damage, times 60 to 100%. D2R 0x49f650 does the same sum with the difficulty's life; the share
// is in difficultylevels (ports/difficulty.py).
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // the difficulty handed to the stat reader 0x3a26c0: mov r9d,ecx -> xor r9d,r9d
    {0x49f7db, "life of Normal", 3, {0x44, 0x8b, 0xc9}, {0x45, 0x33, 0xc9}},
};

}  // namespace

void InstallFireBurst(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: a fire enchanted corpse explodes with its Normal life");
    }
}
