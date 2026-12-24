// ai-panther-woman: the cat women with claws (AI PantherWoman, D2R think 0x5b2900) think as in 1.06b D2Game 0x6fd2caf0.
//
// Out of reach one runs in on aip1, circles on aip5, or runs to the nearest of its own kind further than aip3. D2R reads other
// chances and measures the last distance differently. aip1-5 must be 1.06b's AIParam 1-5. 1.09d is the same; the hook site is
// Resurrected 09's.
#include "ai.h"

namespace {

using namespace ai;

Think g_pantherWoman = nullptr;

auto PantherWomanKin(Game*, Unit* self, Unit* candidate, Search* out) noexcept -> Unit* {
    if (candidate != self && move.unitType(candidate) == 1 && move.classId(candidate) == move.classId(self) && !move.dead(candidate)) {
        KeepNearest(out, candidate, move.distance(self, candidate));
    }
    return nullptr;
}

void PantherWomanThink(Game* game, Unit* unit, Context* c) noexcept {
    if (!Ready(c)) {
        g_pantherWoman(game, unit, c);
        return;
    }
    static std::atomic<uint32_t> count;
    Ran(count, "panther woman");
    if (c->contact != 0) {
        if (Chance(unit, c->Aip(2))) {
            move.attack(game, unit, A1, c->target);
        } else {
            move.idle(game, unit, c->Aip(4));
        }
        return;
    }
    if (Chance(unit, c->Aip(1))) {
        move.speed(unit, 0, 75, 0);
        move.runIn(game, unit, c->target, 7);
        return;
    }
    if (Chance(unit, c->Aip(5))) {
        move.circle(game, unit, c->target, 3, 0);
        return;
    }
    Search kin;
    move.search(game, unit, &kin, PantherWomanKin, SearchNear);
    if (kin.found != nullptr && kin.dist > c->Aip(3)) {
        move.speed(unit, 0, 75, 0);
        move.approach(game, unit, kin.found, 7);
    } else {
        move.idle(game, unit, c->Aip(4));
    }
}

}  // namespace

void InstallAiPantherWoman(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    static constexpr uint8_t entry[] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56,
                                        0x41, 0x57, 0x48, 0x81, 0xec, 0xb0, 0x00, 0x00, 0x00};
    Hook(context, 0x5b2900, entry, PantherWomanThink, &g_pantherWoman, "panther women", report, size);
}
