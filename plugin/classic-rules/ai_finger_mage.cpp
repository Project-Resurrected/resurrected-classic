// ai-finger-mage: Gropers, Stranglers and Storm Casters (AI FingerMage, D2R think 0x5af7e0) think as in 1.06b D2Game 0x6fd33360.
//
// They walk up to 6, throw their spiders from there and strike in reach. One without a leader runs below aip4 life, five steps in
// its whole life. aip1-4 must be 1.06b's AIParam 1-4. 1.09d is the same; the hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_fingerMage = nullptr;

void FingerMageThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_fingerMage(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "finger mage");
    int32_t& running = c->Memory(0);
    int32_t& steps = c->Memory(1);
    const int32_t life = move.lifePercent(unit);
    const auto cast = [&]() noexcept { move.cast(game, unit, S1, c->Skill(1), c->target, 0, 0, 0); };
    if (move.inMelee(unit)) {
        running = 0;
        if (c->contact != 0) {
            move.attack(game, unit, A1, c->target);
            return;
        }
        if (c->dist < 6) {
            cast();
            return;
        }
    }
    if (running == 1) {
        if (life > c->Aip(3) || Chance(unit, 25) || steps >= 5) {
            running = 0;
        } else if (c->dist < 14) {
            move.speed(unit, 0, c->RunBonus(), 0);
            move.flee(game, unit, c->target, 14, 0);
            ++steps;
            return;
        }
        move.idle(game, unit, 15);
        return;
    }
    if (move.owner(unit) == nullptr && life < c->Aip(4)) {
        running = 1;
        move.flee(game, unit, c->target, 9, 0);
    } else if (c->contact != 0) {
        if (Chance(unit, c->Aip(1))) {
            move.attack(game, unit, A1, c->target);
        } else {
            move.circle(game, unit, c->target, 5, 0);
        }
    } else if (c->dist > 5) {
        move.approach(game, unit, c->target, 7);
    } else if (Chance(unit, c->Aip(2))) {
        cast();
    } else if (constexpr int32_t stateCaught = 0x54; move.hasState(c->target, stateCaught) != 0) {
        move.approach(game, unit, c->target, 0);
    } else {
        move.idle(game, unit, 12);
    }
}

}  // namespace

void InstallAiFingerMage(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
    Hook(context, 0x5af7e0, entry, FingerMageThink, &g_fingerMage, "finger mages", report, size);
}
