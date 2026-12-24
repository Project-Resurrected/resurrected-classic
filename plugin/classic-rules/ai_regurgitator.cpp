// ai-regurgitator: Corpulents (AI Regurgitator, D2R think 0x5b3040) think as in 1.06b D2Game 0x6fd335d0.
//
// On one roll in five it goes to eat a random corpse of its room, or of one that starts within 2; on aip5, of any room within 24.
// 1.06b's search (0x6fd33679, 0x6fd3376e) takes whole rooms: its own filter 0x6fd339d0 tests no distance. A Corpulent that has
// eaten spits at its target and runs. In 1.06b the corpse's id and the count of tries share one field, so it gives up when its
// first walk does not reach the corpse.
// aip1, aip3 and aip5 must be 1.06b's AIParam 1, 3 and 5. 1.09d is the same; the hook site is Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_regurgitator = nullptr;

auto RandomCorpse(Game* game, Unit* unit, int32_t radius) noexcept -> Unit* {
    Unit* corpse = nullptr;
    if (const int32_t count = move.corpses(game, unit, radius, -1, &corpse); count > 0) {
        move.corpses(game, unit, radius, move.roll(unit, static_cast<uint32_t>(count)), &corpse);
    }
    return corpse;
}

void RegurgitatorThink(Game* game, Unit* unit, Context* c) noexcept {
    enum { Free, Walking = 2, Eating, Full, Running };
    if (!Ready(c)) {
        g_regurgitator(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "Corpulent");
    int32_t& state = c->Memory(0);
    int32_t& corpseId = c->Memory(1);
    const auto walkTo = [&](Unit* corpse) noexcept {
        move.closeTo(game, unit, corpse, 1);
        state = Walking;
        corpseId = d2r::At<int32_t>(corpse, d2r::rva::UnitIdField);
    };
    const auto giveUp = [&]() noexcept {
        state = Free;
        move.wander(game, unit, 8);
    };
    if (state == Free) {
        Unit* corpse = RandomCorpse(game, unit, 2);
        if (corpse != nullptr && Chance(unit, 20)) {
            walkTo(corpse);
            return;
        }
    }
    if (Chance(unit, c->Aip(5)) && state == Free) {
        if (Unit* corpse = RandomCorpse(game, unit, 24); corpse != nullptr) {
            walkTo(corpse);
        } else {
            giveUp();
        }
        return;
    }
    switch (state) {
    case Walking: {
        Unit* corpse = move.unitById(game, 1, static_cast<uint32_t>(corpseId));
        if (corpse == nullptr) {
            giveUp();
        } else if (move.distance(unit, corpse) <= 2) {
            state = Eating;
            move.idle(game, unit, 8);
        } else if (corpseId < 6) {
            move.closeTo(game, unit, corpse, 1);
            ++corpseId;
        } else {
            corpseId = 0;
            giveUp();
        }
        return;
    }
    case Eating: {
        constexpr int32_t modeDead = 12;
        Unit* corpse = move.unitById(game, 1, static_cast<uint32_t>(corpseId));
        if (corpse != nullptr && move.mode(corpse) == modeDead) {
            move.cast(game, unit, S1, c->Skill(1), corpse, 0, 0, 0);
            state = Full;
        } else {
            giveUp();
        }
        return;
    }
    case Full:
        if (c->contact == 0) {
            move.attack(game, unit, A2, c->target);
            state = Running;
        } else {
            move.flee(game, unit, c->target, 8, 1);
        }
        return;
    case Running:
        move.flee(game, unit, c->target, 16, 1);
        state = Free;
        return;
    default:
        break;
    }
    if (c->contact != 0 && Chance(unit, c->Aip(1))) {
        move.attack(game, unit, A1, c->target);
    } else if (c->contact == 0 && Chance(unit, c->Aip(3))) {
        move.approach(game, unit, c->target, 0);
    } else {
        state = Free;
        move.idle(game, unit, 8);
    }
}

}  // namespace

void InstallAiRegurgitator(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x48, 0x89, 0x5c, 0x24, 0x20, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56};
    Hook(context, 0x5b3040, entry, RegurgitatorThink, &g_regurgitator, "Corpulents", report, size);
}
