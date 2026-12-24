// block: moving does not lower the chance to block, as in 1.06b.
//
// 1.06b D2Game 0x6fd1ed30: a player with a shield blocks with the shield's chance plus the class value, at most 75, and
// nothing asks whether the player moves. D2R 0x44b930 divides the chance by 3 while a player walks or runs.
// D2R's Classic mode already leaves dexterity out.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch Patches[] = {
    // test eax,eax (is moving) / je keep -> jmp keep
    {0x44b9aa, "a third while moving", 4, {0x85, 0xc0, 0x74, 0x1b}, {0x85, 0xc0, 0xeb, 0x1b}},
};

}  // namespace

void InstallBlock(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, Patches, report, size)) {
        std::snprintf(report, size, "on: full chance to block while moving");
    }
}
