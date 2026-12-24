// ai-blunderbore: Blunderbores (AI PinHead, D2R think 0x5b2b10) think as in 1.06b D2Game 0x6fd2d4f0.
//
// Each think in reach rolls aip1, 10 more per difficulty, before it strikes or smites. In D2R the first blow after walking in is
// free. aip1-5 must be 1.06b's AIParam 1-5, and the row must name Smite's sequence. 1.09d is the same.
#include "ai.h"

namespace {

using namespace ai;

Think g_blunderbore = nullptr;

void BlunderboreThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_blunderbore(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Blunderbore");
    if (c->contact == 0) {
        if (Chance(unit, c->Aip(3))) {
            move.approach(game, unit, c->target, 7);
        } else {
            move.idle(game, unit, c->Aip(4));
        }
    } else if (!Chance(unit, c->Aip(1) + c->difficulty * 10)) {
        move.idle(game, unit, c->Aip(2));
    } else if (Chance(unit, c->Aip(5))) {
        move.cast(game, unit, c->SkillMode(1), c->Skill(1), c->target, 0, 0, 0);
    } else {
        move.attack(game, unit, A1, c->target);
    }
}

}  // namespace

void InstallAiBlunderbore(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18};
    Hook(context, 0x5b2b10, entry, BlunderboreThink, &g_blunderbore, "Blunderbores", report, size);
}
