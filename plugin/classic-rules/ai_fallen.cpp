// ai-fallen: Fallen (AI Fallen, D2R event 0x5ae650) run when one dies within 20, as in 1.06b D2Game 0x6fd2f2f0; D2R's reach is 15.
//
// 1.06b halves its distance only when the dead one lies further off in x than in y and quarters it otherwise, so north and south it
// reaches 40. 1.09d and D2R always halve. shortcut: 20 on both axes, hook 0x5968a0's caller if the owner wants the uneven reach.
// The rest is cells: aip1 AIParam 1, aip2 AIParam 3, aip3 AIParam 4, aip4 AIParam 2.
#include "byte_patch.h"

namespace {

constexpr byte_patch::Patch FallenReach[] = {
    {0x5ae7c2, "cmp eax, 15", 3, {0x83, 0xf8, 0x0f}, {0x83, 0xf8, 0x14}},
};

}  // namespace

void InstallAiFallen(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, FallenReach, report, size)) {
        std::snprintf(report, size, "on: Fallen run from a death within 20");
    }
}
