// ai-frog: frog demons (AI FrogDemon, D2R think 0x5afb80) think as in 1.06b D2Game 0x6fd2a5e0.
//
// A frog surfaces within 32 and then stays up: it spits within 12, closes in or circles, and strikes in reach, all on one roll.
// D2R dives again from 12 on. The dive and the wait under water are D2R's own code, which is 1.06b's.
// aip1 and aip2 must be 1.06b's AIParam 1 and 2; aip8 stays 9 for the wait under water. The hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_frog = nullptr;

void FrogThink(Game* game, Unit* unit, Context* c) noexcept {
    enum { Fresh, Under, Up };
    if (!Ready(c) || c->Memory(2) == Under || (c->Memory(2) == Fresh && c->dist > 32)) {
        g_frog(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "frog demon");
    if (c->Memory(2) == Fresh) {
        if (move.emerge(game, unit) != 0) {
            move.cast(game, unit, S1, c->Skill(2), unit, 0, 0, 0);
            c->Memory(2) = Up;
        } else {
            move.idle(game, unit, 8);
        }
        return;
    }
    const int32_t roll = move.roll(unit, 100);
    if (c->contact == 0) {
        if (c->dist < 12 && roll < c->Aip(2)) {
            move.attack(game, unit, A2, c->target);
        } else if (roll < 66) {
            move.closeTo(game, unit, c->target, 4);
        } else {
            move.circle(game, unit, c->target, 4, 0);
        }
    } else if (roll < c->Aip(1)) {
        move.attack(game, unit, A1, c->target);
    } else if (roll < c->Aip(1) + 20) {
        move.attack(game, unit, A2, c->target);
    } else if (roll < c->Aip(1) + 25) {
        move.circle(game, unit, c->target, 3, 0);
    } else if (roll < c->Aip(1) + 30) {
        move.approach(game, unit, c->target, 0);
    } else {
        move.delay(game, unit, 25);
    }
}

}  // namespace

void InstallAiFrog(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x20};
    Hook(context, 0x5afb80, entry, FrogThink, &g_frog, "frog demons", report, size);
}
