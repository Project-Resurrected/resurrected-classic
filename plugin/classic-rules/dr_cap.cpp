// drcap: a player's physical damage reduction caps at 95%, as in 1.06b.
//
// 1.06b D2Game 0x6fd1c000: a resist with no "maximum" stat takes 75 for it, adds the usual 75 and stops at 95, and stat 36
// (damageresist) is the one with no maximum. No 1.06b item, affix or gem grants the stat, so this alone shows nowhere.
// D2R 0x4523e0 loads 50 for stat 36 at 0x4524d0, but 0x45249c skips the cap when the target is a monster other than a
// mercenary (set at 0x44dfb1); monster_resist.cpp turns it on for them. Hook site from Resurrected 09, whose 1.09d value is 75.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // cmp dword [r14+8],36 / mov eax,50 -> 95 / cmovz ecx,eax
    {0x4524d0, "physical cap", 13, {0x41, 0x83, 0x7e, 0x08, 0x24, 0xb8, 0x32, 0x00, 0x00, 0x00, 0x0f, 0x44, 0xc8},
     {0x41, 0x83, 0x7e, 0x08, 0x24, 0xb8, 0x5f, 0x00, 0x00, 0x00, 0x0f, 0x44, 0xc8}},
};

}  // namespace

void InstallDrCap(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: physical damage reduction caps at 95%%");
    }
}
