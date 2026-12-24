// ai-summoner: the Summoner (D2R think 0x5b4d50) thinks as in 1.06b D2Game 0x6fd2da60.
//
// He casts cold on aip1 and fire on aip2, with one more roll in three for the one his target resists less, else Weaken on aip3.
// Cold turns between Frost Nova (nearer than 4) and Glacial Spike, fire between Fire Ball and Fire Wall. D2R weighs distance and
// timers. aip1-3 and aip5 must be 1.06b's AIParam 1-3 and 5. 1.09d is the same; the hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_summoner = nullptr;
std::atomic<bool> g_summonerTurn {false};  // 1.06b's 0x6fd75080: one for cold and fire, and for every game

void SummonerThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_summoner(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Summoner");
    if (c->Memory(0) == 0) {
        move.summonerMet(game, unit, c->target);
        c->Memory(0) = 1;
    }
    if (c->dist < 5 && Chance(unit, c->Aip(5))) {
        move.flee(game, unit, c->target, 6, 0);
    }
    constexpr int32_t statFireResist = 39, statColdResist = 43;
    const bool coldBetter = move.stat(c->target, statFireResist) >= move.stat(c->target, statColdResist);
    int32_t x = 0, y = 0;
    move.position(c->target, &x, &y);
    const auto cast = [&](int slot) noexcept { move.cast(game, unit, SC, c->Skill(slot), c->target, x, y, 0); };
    const auto turn = []() noexcept { return g_summonerTurn = !g_summonerTurn; };
    enum { GlacialSpike = 1, FrostNova, FireBall, FireWall, Weaken };  // the row's Skill1-5
    if (Chance(unit, c->Aip(1)) || (coldBetter && Chance(unit, 33))) {
        cast(turn() && c->dist < 4 ? FrostNova : GlacialSpike);
    } else if (Chance(unit, c->Aip(2)) || (!coldBetter && Chance(unit, 33))) {
        cast(turn() ? FireBall : FireWall);
    } else if (Chance(unit, c->Aip(3))) {
        cast(Weaken);
    } else {
        move.wander(game, unit, 4);
    }
}

}  // namespace

void InstallAiSummoner(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
    Hook(context, 0x5b4d50, entry, SummonerThink, &g_summoner, "the Summoner", report, size);
}
