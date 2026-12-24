// ai-high-council: the High Council (AI HighPriest, D2R think 0x5be300) thinks as in 1.06b D2Game 0x6fd2b4b0.
//
// Below 99% life a member stops on aip2 to cast: a Hydra five tiles short of the target, or a heal for the most hurt ally at 75%
// or less. Below aip4 life he runs away, five times at most. D2R casts and heals on timers at any life.
// aip1-4 must be 1.06b's AIParam 1-4. 1.09d is the same; the hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_highCouncil = nullptr;

// 1.06b's search callback 0x6fd2b740: the most hurt ally within 30
auto MostHurt(Game*, Unit* self, Unit* candidate, Search* out) noexcept -> Unit* {
    if (move.unitType(candidate) == 1 && move.friendly(self, candidate) != 0 && move.targetable(candidate) != 0 &&
        !move.dead(candidate) && move.distance(self, candidate) < 30) {
        if (const int32_t life = move.lifePercent(candidate); life <= 75) {
            KeepNearest(out, candidate, life);
        }
    }
    return nullptr;
}

void HighCouncilThink(Game* game, Unit* unit, Context* c) noexcept {
    enum { Calm, Regrouped, Casting };
    int32_t* memory = c == nullptr || c->control == nullptr ? nullptr : &c->Memory(0);
    if (!Ready(c)) {
        g_highCouncil(game, unit, c);
        if (memory != nullptr) {
            memory[0] = memory[1] = 0;  // D2R keeps a timer there
        }
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "High Council");
    int32_t& state = memory[0];
    int32_t& retreats = memory[1];
    const int32_t life = move.lifePercent(unit);
    if (state == Casting) {
        if (c->contact != 0) {
            move.flee(game, unit, c->target, 6, 1);
            return;
        }
        state = Calm;
        const int32_t roll = move.roll(unit, 100);
        Search hurt;
        if (roll < 40) {
            int32_t x = 0, y = 0;
            move.position(c->target, &x, &y);
            move.cast(game, unit, S1, c->Skill(1), c->target, x - 5, y - 5, 0);
            return;
        }
        if (roll < 80) {
            move.search(game, unit, &hurt, MostHurt, SearchNear);
        }
        if (hurt.found != nullptr) {
            move.cast(game, unit, S1, c->Skill(2), hurt.found, 0, 0, 0);
        } else {
            move.idle(game, unit, 12);
        }
        return;
    }
    if (c->contact != 0) {
        if (state == Calm && Chance(unit, c->Aip(1))) {
            move.attack(game, unit, A1, c->target);
            return;
        }
        if (state == Regrouped || Chance(unit, c->Aip(3))) {
            move.attack(game, unit, S1, c->target);
            state = Calm;
            return;
        }
    }
    if (Chance(unit, c->Aip(2)) && life < 99) {
        state = Casting;
        move.idle(game, unit, 8);
    } else if (life < c->Aip(4) && retreats < 5) {
        state = Regrouped;
        move.flee(game, unit, c->target, 6, 1);
        move.delay(game, unit, 32);
        ++retreats;
    } else if (c->contact != 0) {
        state = Regrouped;
        move.idle(game, unit, 12);
    } else if (state == Calm) {
        move.approach(game, unit, c->target, 7);
    } else {
        state = Calm;
        move.wander(game, unit, 12);
    }
}

}  // namespace

void InstallAiHighCouncil(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x20, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
    Hook(context, 0x5be300, entry, HighCouncilThink, &g_highCouncil, "the High Council", report, size);
}
