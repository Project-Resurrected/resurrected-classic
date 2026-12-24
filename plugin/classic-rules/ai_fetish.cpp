// ai-fetish: Rat Men, Fetishes and Flayers with blades (AI Fetish, D2R think 0x5aec30) think as in 1.06b D2Game 0x6fd2b7e0.
//
// They run in, strike four times (longer while the target is under 34% life), run away 14 and come back. When their shaman breathes
// fire or raises one of them they run to that place first. D2R mixes in rolls for each step. 1.09d is the same; the hook site
// is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_fetish = nullptr;

enum FetishState : int32_t { FetishRush = 0, FetishFight = 1, FetishRetreat = 2 };

void FetishThink(Game* game, Unit* unit, Context* c) noexcept {
    if (c == nullptr || c->control == nullptr) {
        g_fetish(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Fetish");
    int32_t& state = c->Memory(0);
    int32_t& blows = c->Memory(1);
    Unit* target = c->target;
    if (target == nullptr) {
        state = FetishRush;
        move.idle(game, unit, 10);
        return;
    }
    const auto rush = [&](Unit* to, int32_t mode) noexcept {
        move.speed(unit, 13, 50, 0);
        move.approach(game, unit, to, mode);
    };
    if (const GroupEvent* event = move.nextEvent(unit); event != nullptr) {
        Unit* about = event->type == EventAlarm || event->type == EventRaising
                          ? move.unitById(game, event->aboutType, event->aboutId) : nullptr;
        if (about != nullptr) {
            state = FetishRush;
            blows = 0;
            rush(about, 0);
        }
        move.dropEvent(game, unit);
        if (about != nullptr) {
            return;
        }
    }
    const int32_t life = move.lifePercent(target);
    if (c->contact != 0 && state != FetishRetreat) {
        if (state == FetishRush) {
            state = FetishFight;
            blows = 0;
        }
        ++blows;
        if (blows < 5 || life < 34) {
            move.attack(game, unit, A1, target);
            return;
        }
        state = FetishRetreat;
    }
    if (state == FetishRush) {
        rush(target, 7);
        return;
    }
    if (state == FetishFight) {
        ++blows;
        if (blows > 4 && life > 33) {
            state = FetishRetreat;
        }
    } else if (state == FetishRetreat) {
        if (c->dist < 13) {
            move.speed(unit, 2, 50, 0);
            if (move.flee(game, unit, target, 14, 1) != 0) {
                return;
            }
        } else if (Chance(unit, 20)) {
            move.circle(game, unit, target, 4, 0);
            return;
        }
        state = FetishRush;
    }
    move.idle(game, unit, 10);
}

}  // namespace

void InstallAiFetish(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x55, 0x56, 0x57, 0x41, 0x54,
                                        0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xec, 0x40};
    Hook(context, 0x5aec30, entry, FetishThink, &g_fetish, "Fetishes", report, size);
}
