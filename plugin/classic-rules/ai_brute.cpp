// ai-brute: Brutes and Yetis (AI Brute, D2R think 0x5acc20) think as in 1.06b D2Game 0x6fd28400.
//
// One whose blow does not come waits 15 frames; D2R rolls again and circles instead. The weaker it is, the faster it runs in.
// aip1-3 must be 1.06b's AIParam 1-3 (75, 0, 0). 1.09d is the same.
#include "ai.h"

namespace {

using namespace ai;

Think g_brute = nullptr;

void BruteThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_brute(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Brute");
    if (c->contact == 0) {
        move.speed(unit, 0, 100 - std::clamp(move.lifePercent(unit), 40, 100), 0);
        move.runIn(game, unit, c->target, 7);
    } else if (Chance(unit, c->Aip(1))) {
        move.attack(game, unit, Chance(unit, c->Aip(2)) ? A2 : A1, c->target);
    } else if (Chance(unit, c->Aip(3))) {
        move.circle(game, unit, c->target, 4, 0);
    } else {
        move.idle(game, unit, 15);
    }
}

}  // namespace

void InstallAiBrute(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18};
    Hook(context, 0x5acc20, entry, BruteThink, &g_brute, "Brutes", report, size);
}
