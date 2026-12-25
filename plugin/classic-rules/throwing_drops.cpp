// throwingdrops: throwing knives, axes, javelins and potions drop again.
//
// D2R rolls a treasure class pick again when the item's type is Throwable (itemtypes.txt) and the game is Classic, and gives a
// Long Sword after ten tries (0x441050). 1.06b has no such rule: its classes name these items and they drop (D2Game
// 0x6fcc9f70, 0x6fcd4e90).
#include "sig_patch.h"

namespace {

sig_patch::Entry g_reroll {"throwing items rolled again", "throwingdrops", sig_patch::Kind::Code, 0, 0, "75 55 41 8b d7 b1 01"};

}  // namespace

void InstallThrowingDrops(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    sig_patch::Entry* const entries[] = {&g_reroll};
    const sig_patch::Site sites[] = {{&g_reroll, 2, {0x75, 0x55}, {0xeb, 0x55}}};  // jne -> jmp: as in any other game
    if (sig_patch::Resolve(context->exeBase, entries, report, size) && sig_patch::Apply(*context, sites, report, size)) {
        std::snprintf(report, size, "on: throwing weapons and potions drop");
    }
}
