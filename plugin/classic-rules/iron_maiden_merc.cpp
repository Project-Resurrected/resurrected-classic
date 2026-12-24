// mercmaiden: Iron Maiden returns its full amount to a cursed mercenary, as in 1.06b.
//
// 1.06b D2Game 0x6fd43c20 returns ln56 percent and divides it by 10 only for unit type 0, a player. D2R's event function
// 0x55b7e0 uses calc1 (the full ln56) for monsters, and calc2 and calc3 (a tenth here) for players and also for
// hirelings. The branch for hirelings goes, so they take calc1.
#include "byte_patch.h"

namespace iron_maiden_merc {

constexpr byte_patch::Patch Sites[] = {
    // mov rcx,rdi / call isHireling / test eax,eax / jne to calc2 -> two nops
    {0x55b94a, "hireling branch", 12,
     {0x48, 0x8b, 0xcf, 0xe8, 0xee, 0x38, 0xe5, 0xff, 0x85, 0xc0, 0x75, 0x79},
     {0x48, 0x8b, 0xcf, 0xe8, 0xee, 0x38, 0xe5, 0xff, 0x85, 0xc0, 0x90, 0x90}},
};

}  // namespace iron_maiden_merc

void InstallIronMaidenMerc(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, iron_maiden_merc::Sites, report, size)) {
        std::snprintf(report, size, "on: Iron Maiden returns its full amount to mercenaries");
    }
}
