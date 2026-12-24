// ai-bat: the bat demons of Act II and III (AI BatDemon, D2R think 0x5ac1f0) fly as in 1.06b D2Game 0x6fd31270.
//
// In 1.06b a bat rises, hovers a frame at a time until its target is in reach or a roll sends it in, then circles, attacks or
// flees. It gets no speed bonus when it rises and never counts its hovers; D2R has both. The hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_bat = nullptr;

enum BatState : int32_t { BatStart = 0, BatHover = 1, BatCircle = 2, BatAttack = 3, BatFled = 4 };

void BatThink(Game* game, Unit* unit, Context* c) noexcept {
    if (c == nullptr || c->control == nullptr) {
        g_bat(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "bat demon");
    int32_t& state = c->Memory(0);
    int32_t& fled = c->Memory(1);
    if (state == BatStart || state == BatFled) {
        move.attack(game, unit, S3, nullptr);
        move.delay(game, unit, 8);
        state = BatHover;
        return;
    }
    const int32_t life = move.lifePercent(unit);
    if (state == BatHover) {
        if (move.inMelee(unit) || (c->target != nullptr && !Chance(unit, 80) && (c->dist <= 5 || life >= 50))) {
            move.attack(game, unit, S2, nullptr);
            state = BatCircle;
        } else {
            move.attack(game, unit, S4, nullptr);
            move.delay(game, unit, 1);
        }
        return;
    }
    if (state == BatCircle && c->target != nullptr) {
        if (fled < 20 && life < 35 && Chance(unit, 33)) {
            move.flee(game, unit, c->target, 12, 0);
            state = BatFled;
            ++fled;
            return;
        }
        if (Chance(unit, 25)) {
            move.wander(game, unit, 6);
            return;
        }
        if (c->dist < 8) {
            move.approach(game, unit, c->target, 0);
            state = BatAttack;
            return;
        }
    } else if (state == BatAttack && c->target != nullptr) {
        if (c->contact == 0) {
            move.approach(game, unit, c->target, 0);
            return;
        }
        if (Chance(unit, 50)) {
            move.attack(game, unit, A2, c->target);
            return;
        }
        if (life < 35 && Chance(unit, 33)) {
            move.flee(game, unit, c->target, 12, 0);
            state = BatCircle;
            return;
        }
        if (Chance(unit, 66)) {
            move.attack(game, unit, A1, c->target);
            return;
        }
    }
    move.idle(game, unit, 30);
}

}  // namespace

void InstallAiBat(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x55, 0x56, 0x57, 0x41, 0x54,
                                        0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xec, 0x40};
    Hook(context, 0x5ac1f0, entry, BatThink, &g_bat, "bat demons", report, size);
}
