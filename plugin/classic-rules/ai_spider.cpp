// ai-spider: the spiders of Act II and III (AI Arach, D2R think 0x5b4980) think as in 1.06b D2Game 0x6fd2a280.
//
// They creep until a roll of aip3 (every think; D2R once in 21) or something in melee rouses them, then run in. Hurt below aip5
// they spin webs, keep away until above aip4 and come back. aip1 and aip3-5 must be 1.06b's AIParam 1 and 3-5.
// 1.09d is the same.
#include "ai.h"

namespace {

using namespace ai;

Think g_spider = nullptr;

enum SpiderState : int32_t { SpiderCreep = 0, SpiderHurt = 1, SpiderHunt = 2 };

void SpiderThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_spider(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "spider");
    int32_t& state = c->Memory(0);
    int32_t& roused = c->Memory(1);
    const int32_t life = move.lifePercent(unit);
    const auto runIn = [&]() noexcept { move.runIn(game, unit, c->target, 0); };
    if (state == SpiderHurt) {
        roused = 0;
        if (life <= c->Aip(4)) {
            if (c->contact != 0 && Chance(unit, c->Aip(1) - 25)) {
                move.attack(game, unit, A1, c->target);
            } else if (c->dist > 7 && !move.inMelee(unit)) {
                state = SpiderCreep;
                move.circle(game, unit, c->target, 12, 0);
            } else {
                move.flee(game, unit, c->target, 4, 0);
            }
        } else if (Chance(unit, c->Aip(3))) {
            state = SpiderHunt;
            runIn();
        } else {
            state = SpiderCreep;
            move.circle(game, unit, c->target, 6, 0);
        }
        return;
    }
    if (c->contact != 0) {
        state = SpiderHunt;
        if (Chance(unit, c->Aip(1))) {
            move.attack(game, unit, A1, c->target);
        } else if (life < c->Aip(5)) {
            constexpr int32_t stateSpinning = 0x16;
            state = SpiderHurt;
            if (move.hasState(unit, stateSpinning) == 0) {
                move.cast(game, unit, A2, c->Skill(1), nullptr, 0, 0, 0);
            } else {
                move.flee(game, unit, c->target, 8, 0);
            }
        } else if (Chance(unit, c->Aip(3))) {
            move.circle(game, unit, c->target, 4, 0);
        } else {
            move.idle(game, unit, 15);
        }
        return;
    }
    if (move.inMelee(unit) || roused == 1 || Chance(unit, c->Aip(3))) {
        roused = 1;
        runIn();
    } else if (Chance(unit, 20)) {
        move.wander(game, unit, 6);
    } else {
        move.idle(game, unit, 15);
    }
}

}  // namespace

void InstallAiSpider(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
    Hook(context, 0x5b4980, entry, SpiderThink, &g_spider, "spiders", report, size);
}
