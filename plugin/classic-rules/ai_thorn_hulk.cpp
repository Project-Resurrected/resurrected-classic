// ai-thorn-hulk: Thorned Hulks (AI ThornHulk, D2R think 0x5b5880) think as in 1.06b D2Game 0x6fd28510.
//
// A 1.06b hulk that starts its flurry waits one frame and then strikes five times, and may start the next one at once. D2R strikes
// aip6 times and then keeps from another for three blows. aip1-4 must be 1.06b's AIParam 1-4. 1.09d is the same.
#include "ai.h"

namespace {

using namespace ai;

Think g_thornHulk = nullptr;

void ThornHulkThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_thornHulk(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Thorned Hulk");
    int32_t& flurry = c->Memory(0);  // blows left
    if (c->contact == 0) {
        flurry = 0;
        move.runIn(game, unit, c->target, 7);
    } else if (flurry != 0) {
        move.cast(game, unit, A2, c->Skill(1), c->target, 0, 0, 0);
        --flurry;
    } else if (!Chance(unit, c->Aip(1))) {
        if (Chance(unit, c->Aip(3))) {
            move.circle(game, unit, c->target, 4, 0);
        } else {
            move.idle(game, unit, 15);
        }
    } else if (Chance(unit, c->Aip(4))) {
        flurry = 5;
        move.idle(game, unit, 1);
    } else {
        move.attack(game, unit, Chance(unit, c->Aip(2)) ? A2 : A1, c->target);
    }
}

}  // namespace

void InstallAiThornHulk(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18};
    Hook(context, 0x5b5880, entry, ThornHulkThink, &g_thornHulk, "Thorned Hulks", report, size);
}
