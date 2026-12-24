// ai-maggot-young: young Sand Maggots (AI MaggotLarva, D2R think 0x5b1b50) think as in 1.06b D2Game 0x6fd2d820.
//
// They may bite on every think; D2R makes them wait after each bite. aip1-4 must be 1.06b's AIParam 1-4. 1.09d is the same.
#include "ai.h"

namespace {

using namespace ai;

Think g_maggotYoung = nullptr;

void MaggotYoungThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_maggotYoung(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "young maggot");
    if (c->contact == 0) {
        if (Chance(unit, c->Aip(3))) {
            move.approach(game, unit, c->target, 1);
        } else {
            move.idle(game, unit, c->Aip(4));
        }
    } else if (Chance(unit, c->Aip(1))) {
        move.attack(game, unit, A1, c->target);
    } else {
        move.idle(game, unit, c->Aip(2));
    }
}

}  // namespace

void InstallAiMaggotYoung(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18};
    Hook(context, 0x5b1b50, entry, MaggotYoungThink, &g_maggotYoung, "young maggots", report, size);
}
