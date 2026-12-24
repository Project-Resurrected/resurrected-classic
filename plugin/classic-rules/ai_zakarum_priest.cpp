// ai-zakarum-priest: Sextons, Cantors, Heirophants (AI ZakarumPriest, D2R think 0x5b9cc0) think as in 1.06b D2Game 0x6fd2b100.
//
// In reach a priest only strikes or circles; below 33% life he teleports past his target, every other think. Away from it he heals
// a Zealot or priest at 60% life or less, casts one Blizzard and then lightning until a lightning roll comes round. D2R casts in
// reach too, on timers. aip1-3 must be 1.06b's AIParam 1-3. 1.09d teleports on a timer. The hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_zakarumPriest = nullptr;

// 1.06b's search callback 0x6fd2b420: the last hurt Zealot or priest within 36
auto HurtZealot(Game*, Unit* self, Unit* candidate, Search* out) noexcept -> Unit* {
    constexpr int32_t firstZealot = 235, lastPriest = 241;
    if (candidate != self && move.unitType(candidate) == 1 && move.friendly(self, candidate) != 0 && move.targetable(candidate) != 0 &&
        move.classId(candidate) >= firstZealot && move.classId(candidate) <= lastPriest && !move.dead(candidate) &&
        move.lifePercent(candidate) <= 60 && move.distance(self, candidate) < 36) {
        out->found = candidate;
    }
    return nullptr;
}

void ZakarumPriestThink(Game* game, Unit* unit, Context* c) noexcept {
    int32_t* memory = c == nullptr || c->control == nullptr ? nullptr : &c->Memory(0);
    if (!Ready(c)) {
        g_zakarumPriest(game, unit, c);
        if (memory != nullptr) {
            memory[0] = memory[2] = 0;  // D2R keeps its timers there
        }
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Zakarum priest");
    int32_t& teleported = memory[0];
    int32_t& blizzard = memory[2];
    const int32_t life = move.lifePercent(unit);
    const auto cast = [&](int slot, Unit* at) noexcept { move.cast(game, unit, S1, c->Skill(slot), at, 0, 0, 0); };
    if ((move.inMelee(unit) || c->contact != 0) && life < 33 && teleported == 0) {
        teleported = 1;
        int32_t x = 0, y = 0, tx = 0, ty = 0;
        move.position(unit, &x, &y);
        move.position(c->target, &tx, &ty);
        const int32_t times = c->contact != 0 ? 4 : 1;
        tx += (tx - x) * times;
        ty += (ty - y) * times;
        if (move.canUse(game, unit, c->Skill(3), nullptr, tx, ty) != 0) {
            move.cast(game, unit, S1, c->Skill(3), nullptr, tx, ty, 0);
            return;
        }
    }
    teleported = 0;
    const int32_t chance = c->Aip(1) + (life > 0 && life < 100 ? (100 - life) >> 3 : 0);
    if (c->contact != 0) {
        if (Chance(unit, chance)) {
            move.attack(game, unit, A1, c->target);
        } else {
            move.circle(game, unit, c->target, 4, 0);
        }
        return;
    }
    Search hurt;
    move.search(game, unit, &hurt, HurtZealot, SearchNear);
    if (hurt.found != nullptr && Chance(unit, 25)) {
        cast(1, hurt.found);
        return;
    }
    if (move.clearLine(unit, c->target) == 0) {
        if (Chance(unit, chance) && Chance(unit, c->Aip(2))) {
            cast(4, c->target);
            return;
        }
    } else if (Chance(unit, chance)) {
        if (blizzard == 0 && Chance(unit, c->Aip(2))) {
            cast(4, c->target);
            blizzard = 1;
            return;
        }
        blizzard = 0;
        if (Chance(unit, c->Aip(3))) {
            cast(2, c->target);
        } else {
            move.idle(game, unit, 12);
        }
        return;
    }
    if (Chance(unit, 30)) {
        move.circle(game, unit, c->target, 4, 0);
    } else {
        move.idle(game, unit, 20);
    }
}

}  // namespace

void InstallAiZakarumPriest(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x20, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
    Hook(context, 0x5b9cc0, entry, ZakarumPriestThink, &g_zakarumPriest, "Zakarum priests", report, size);
}
